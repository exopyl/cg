#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <limits>
#include <random>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

#include <cgarchi/architecture_gothic_region.h>
#include <cgarchi/gothic_rose_drawings.h>
#include <cgarchi/gothic_rose_roughness.h>
#include <cgarchi/gothic_rose_roughness_image.h>
#include <cgarchi/shape_grammar_rose.h>
#include <cgarchi/shape_grammar_rose_preset.h>

using namespace cgarchi;                  // fichier de test de cgarchi seul
using namespace cgarchi::shape_grammar;

// ===========================================================================
//  Prereglage `paris-ouest` et confrontation a Samper et Herrera (lot R4-3)
// ===========================================================================
//
// Criteres R4-f, R4-g, R4-h et R4-i du plan (src/cgarchi/docs/rose_r4_plan.md,
// par. 4). Contrat du prereglage : src/cgarchi/docs/rose_zones_contract.md,
// par. 6 et 9. R4-h lit les planches de SH hors du depot, dans le repertoire
// de la variable d'environnement CGARCHI_SH_PLATES_DIR (fig06.png et fig07.png
// de « 2016-A Study of the Roughness of Gothic Rose Windows_planches ») ; le
// test est saute sans elle (QR4-7).

namespace
{
    constexpr double kPi = 3.14159265358979323846;

    std::size_t errorCount(const GothicBuildReport &r)
    {
        std::size_t c = 0;
        for (std::size_t k : r.errorCounts)
            c += k;
        return c;
    }

    std::string diagnostics(const GothicBuildReport &r)
    {
        std::string s;
        for (const GothicDiagnostic &d : r.entries)
            s += std::string(d.error ? "[E " : "[W ") + d.parameter + " : " + d.message + "] ";
        return s;
    }

    RoseDerivation derivePreset(const GrammarParameters &overrides = {})
    {
        const RosePreset &p = RoseParisWestPreset();
        return DeriveRose(EmbeddedRoseGrammar(p.grammar), ApplyRosePreset(p, overrides));
    }

    // Message du refus de LoadRosePreset, vide s'il n'y en a pas.
    std::string loaderRefusal(const std::string &text)
    {
        try
        {
            LoadRosePreset(text, "essai.params");
        }
        catch (const std::invalid_argument &e)
        {
            return e.what();
        }
        return {};
    }

    const std::string kHeader = "nom = essai\ngrammaire = rose-zones/v2\nrestitution = approchee\nsource = S\n";

    // Lobe de tete d'un champ : le sommet le plus eloigne du centre est la cle ;
    // les sommets voisins qui sont sur le cercle circonscrit a la cle et a ses
    // deux voisins (a 1e-9 pres) forment l'arc du lobe ; rayon de Kasa sur cet
    // arc.
    struct HeadLobe
    {
        double key = 0.0;      // distance de la cle au centre de la rose
        double radius = 0.0;   // rayon du lobe de tete
        std::size_t arcVertices = 0;
    };

    bool circumcircle(const Vector2d &a, const Vector2d &b, const Vector2d &c, double &cx, double &cy, double &r)
    {
        const double d = 2.0 * (a.x * (b.y - c.y) + b.x * (c.y - a.y) + c.x * (a.y - b.y));
        if (d == 0.0)
            return false;
        const double a2 = a.x * a.x + a.y * a.y, b2 = b.x * b.x + b.y * b.y, c2 = c.x * c.x + c.y * c.y;
        cx = (a2 * (b.y - c.y) + b2 * (c.y - a.y) + c2 * (a.y - b.y)) / d;
        cy = (a2 * (c.x - b.x) + b2 * (a.x - c.x) + c2 * (b.x - a.x)) / d;
        r = std::hypot(a.x - cx, a.y - cy);
        return true;
    }

    HeadLobe headLobe(const GothicRing &ring)
    {
        const std::size_t n = ring.size();
        std::size_t k = 0;
        for (std::size_t i = 1; i < n; ++i)
            if (std::hypot(ring[i].x, ring[i].y) > std::hypot(ring[k].x, ring[k].y))
                k = i;
        HeadLobe h;
        h.key = std::hypot(ring[k].x, ring[k].y);
        double cx = 0.0, cy = 0.0, r = 0.0;
        if (n < 3 || !circumcircle(ring[(k + n - 1) % n], ring[k], ring[(k + 1) % n], cx, cy, r))
            return h;
        const auto onCircle = [&](std::size_t i) { return std::fabs(std::hypot(ring[i].x - cx, ring[i].y - cy) - r) < 1e-9; };
        std::vector<Vector2d> arc {ring[k]};
        for (std::size_t s = 1; s < n && onCircle((k + s) % n); ++s)
            arc.push_back(ring[(k + s) % n]);
        for (std::size_t s = 1; s < n && onCircle((k + n - s) % n); ++s)
            arc.push_back(ring[(k + n - s) % n]);
        // Kasa : x^2 + y^2 = 2 a x + 2 b y + c, moindres carres (equations normales 3 x 3).
        double m[3][4] = {};
        for (const Vector2d &p : arc)
        {
            const double row[3] = {2.0 * p.x, 2.0 * p.y, 1.0}, rhs = p.x * p.x + p.y * p.y;
            for (int i = 0; i < 3; ++i)
            {
                for (int j = 0; j < 3; ++j)
                    m[i][j] += row[i] * row[j];
                m[i][3] += row[i] * rhs;
            }
        }
        for (int i = 0; i < 3; ++i)
            for (int j = i + 1; j < 3; ++j)
            {
                const double f = m[j][i] / m[i][i];
                for (int c = i; c < 4; ++c)
                    m[j][c] -= f * m[i][c];
            }
        double s[3];
        for (int i = 2; i >= 0; --i)
        {
            s[i] = m[i][3];
            for (int j = i + 1; j < 3; ++j)
                s[i] -= m[i][j] * s[j];
            s[i] /= m[i][i];
        }
        h.radius = std::sqrt(s[2] + s[0] * s[0] + s[1] * s[1]);
        h.arcVertices = arc.size();
        return h;
    }

    // Chemin unique du repertoire temporaire (suffixe aleatoire : deux TU
    // concurrents n'y partagent pas de fichier), supprime a la destruction.
    struct TemporaryFile
    {
        std::filesystem::path path;

        TemporaryFile(const std::string &stem, const std::string &extension)
        {
            std::random_device device;
            const unsigned long long id = (static_cast<unsigned long long>(device()) << 32) ^ device() ^
                                          static_cast<unsigned long long>(std::chrono::steady_clock::now().time_since_epoch().count());
            path = std::filesystem::temp_directory_path() / (stem + "_" + std::to_string(id) + extension);
        }
        TemporaryFile(const TemporaryFile &) = delete;
        TemporaryFile &operator=(const TemporaryFile &) = delete;
        ~TemporaryFile()
        {
            std::error_code ignored;
            std::filesystem::remove(path, ignored);
        }
    };

    // BMP 24 bits, lignes de bas en haut, chaque ligne completee a 4 octets.
    void writeBmp(const std::filesystem::path &path, int w, int h, const std::vector<std::uint8_t> &rgbTopDown)
    {
        const int stride = (3 * w + 3) / 4 * 4;
        const std::uint32_t size = 54u + static_cast<std::uint32_t>(stride * h);
        std::vector<std::uint8_t> b(size, 0);
        const auto put32 = [&](std::size_t at, std::uint32_t v) {
            for (int i = 0; i < 4; ++i)
                b[at + i] = static_cast<std::uint8_t>(v >> (8 * i));
        };
        b[0] = 'B';
        b[1] = 'M';
        put32(2, size);
        put32(10, 54);
        put32(14, 40);
        put32(18, static_cast<std::uint32_t>(w));
        put32(22, static_cast<std::uint32_t>(h));
        b[26] = 1;
        b[28] = 24;
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
            {
                const std::size_t src = (static_cast<std::size_t>(y) * w + x) * 3;
                const std::size_t dst = 54 + static_cast<std::size_t>(h - 1 - y) * stride + 3 * x;
                b[dst] = rgbTopDown[src + 2];
                b[dst + 1] = rgbTopDown[src + 1];
                b[dst + 2] = rgbTopDown[src];
            }
        std::ofstream(path, std::ios::binary).write(reinterpret_cast<const char *>(b.data()), static_cast<std::streamsize>(b.size()));
    }
} // namespace

// ---------------------------------------------------------------------------
// Prereglage embarque et chargeur
// ---------------------------------------------------------------------------

TEST(TEST_cgarchi_gothic_rose_preset, embedded_preset_is_paris_west_on_rose_zones)
{
    const RosePreset &p = RoseParisWestPreset();
    EXPECT_EQ(p.name, "paris-ouest");
    EXPECT_EQ(p.grammar, "rose-zones/v2");
    EXPECT_EQ(p.restitution, "approchee");
    EXPECT_EQ(RosePresetMention(p), "restitution approch\xC3\xA9" "e");
    ASSERT_EQ(p.sources.size(), 2u);
    EXPECT_EQ(p.sources[0].rfind("Viollet-le-Duc 1866", 0), 0u);
    EXPECT_EQ(p.sources[1].rfind("Samper et Herrera 2016", 0), 0u);
    EXPECT_EQ(EmbeddedRosePreset("paris-ouest"), &p);
    EXPECT_EQ(EmbeddedRosePreset("paris-nord"), nullptr);
    ASSERT_NE(EmbeddedRoseGrammar(p.grammar), nullptr);
    // D-11 : ni l'epaisseur ni la sortie ne sont fixees.
    EXPECT_EQ(p.parameters.count("epaisseur"), 0u);
    EXPECT_EQ(p.parameters.count("sortie"), 0u);
    // F1 (fond decale, ecoincons ajoures ; fond_exterieur sans emploi, Dt-173) ;
    // kappa = 1,06, rho = 0,35 ; oeil 0,078 ; quatre largeurs (QR4-5) ; cles 53 et 96.
    const GrammarParameters expected {{"n_int", "12"},         {"n_ext", "24"},          {"phase", "vide_sur_axe"},
                                      {"tete", "trilobee_piedroits"}, {"lobe", "0.35"},  {"recouvrement", "1.06"},
                                      {"diametre", "9.6"},     {"oeil", "0.078"},        {"anneau_oeil", "0.024"},
                                      {"colonnette", "0.0135"}, {"cle_interieure", "0.265"}, {"arcature", "0.0255"},
                                      {"fond_exterieur", "0.27"}, {"bord", "0.02"},      {"fond", "decale"},
                                      {"ecoincons", "ajoures"}};
    EXPECT_EQ(p.parameters, expected);
}

TEST(TEST_cgarchi_gothic_rose_preset, preset_values_are_the_grammar_defaults)
{
    // D-5 et D-27 : la grammaire seule derive la rose de reference ; ses defauts
    // sont les valeurs du prereglage, F1 compris (fond = decale, ecoincons =
    // ajoures).
    const RosePreset &p = RoseParisWestPreset();
    const Instance fromPreset = Instantiate(EmbeddedRoseGrammar(p.grammar), p.parameters);
    const Instance fromDefaults = Instantiate(EmbeddedRoseGrammar(p.grammar), {});
    EXPECT_EQ(fromDefaults.globals.at("fond").string, "decale");
    EXPECT_EQ(fromDefaults.globals.at("ecoincons").string, "ajoures");
    for (const auto &[name, value] : p.parameters)
    {
        ASSERT_EQ(fromDefaults.globals.count(name), 1u) << name;
        const Value &a = fromPreset.globals.at(name), &b = fromDefaults.globals.at(name);
        EXPECT_EQ(a.isString, b.isString) << name;
        EXPECT_EQ(a.number, b.number) << name << " = " << value;
        EXPECT_EQ(a.string, b.string) << name << " = " << value;
    }
}

TEST(TEST_cgarchi_gothic_rose_preset, loader_refusals_are_named_with_their_line)
{
    struct Refusal
    {
        std::string text;
        std::string motif;
    };
    const Refusal refusals[] = {
        {kHeader + "lobe 0.35\n", "essai.params, l. 5 : ligne sans '='"},
        {kHeader + " = 0.35\n", "essai.params, l. 5 : nom vide"},
        {kHeader + "lo be = 0.35\n", "essai.params, l. 5 : nom 'lo be' mal forme"},
        {kHeader + "lobe =\n", "essai.params, l. 5 : valeur vide pour 'lobe'"},
        {kHeader + "lobe = 0.35\nlobe = 0.36\n", "essai.params, l. 6 : cle 'lobe' repetee (deja donnee l. 5)"},
        {kHeader + "nom = autre\n", "essai.params, l. 5 : cle 'nom' repetee (deja donnee l. 1)"},
        {kHeader + "lobe = 0.35 # releve\n", "essai.params, l. 5 : '#' dans la valeur de 'lobe' : pas de commentaire en fin de ligne"},
        {"nom = essai\ngrammaire = g\nrestitution = exacte\nsource = S\n", "essai.params, l. 3 : restitution 'exacte' inconnue"},
        {"grammaire = g\nrestitution = approchee\nsource = S\n", "essai.params : cle 'nom' absente"},
        {"nom = e\nrestitution = approchee\nsource = S\n", "essai.params : cle 'grammaire' absente"},
        {"nom = e\ngrammaire = g\nsource = S\n", "essai.params : cle 'restitution' absente"},
        {"nom = e\ngrammaire = g\nrestitution = approchee\n", "essai.params : aucune source"},
        // Encodage : UTF-8 strict (RFC 3629) et pas de controle C0 hors tabulation et CR, commentaires compris.
        {kHeader + "source = Dictionnaire raisonn\xE9\n", "essai.params, l. 5 : UTF-8 invalide, octet 0xE9 (octet 30 de la ligne)"},
        {"# en-t\xEAte Latin-1\n" + kHeader, "essai.params, l. 1 : UTF-8 invalide, octet 0xEA"},
        {kHeader + "source = tronque \xE2\x82\n", "essai.params, l. 5 : UTF-8 invalide, octet 0xE2"},
        {kHeader + "source = \xC0\xAF\n", "essai.params, l. 5 : UTF-8 invalide, octet 0xC0"},
        {kHeader + "source = \xE0\x80\xAF\n", "essai.params, l. 5 : UTF-8 invalide, octet 0xE0"},
        {kHeader + "source = \xED\xA0\x80\n", "essai.params, l. 5 : UTF-8 invalide, octet 0xED"},
        {kHeader + "source = \xF4\x90\x80\x80\n", "essai.params, l. 5 : UTF-8 invalide, octet 0xF4"},
        {kHeader + "source = \x80\n", "essai.params, l. 5 : UTF-8 invalide, octet 0x80"},
        {kHeader + "source = a\x01z\n", "essai.params, l. 5 : caractere de controle 0x01 (octet 11 de la ligne)"},
        {kHeader + "# \x1B[0m\n", "essai.params, l. 5 : caractere de controle 0x1B"},
        {kHeader + std::string("lobe = 0.35\0\n", 13), "essai.params, l. 5 : caractere de controle 0x00"},
    };
    for (const Refusal &r : refusals)
    {
        const std::string motif = loaderRefusal(r.text);
        EXPECT_EQ(motif.rfind(r.motif, 0), 0u) << "attendu : " << r.motif << "\nlu : " << motif;
    }
}

TEST(TEST_cgarchi_gothic_rose_preset, loader_reads_comments_sources_and_line_endings)
{
    const std::string text = "\xEF\xBB\xBF# entete\r\n  # commentaire indente\r\n\r\n nom  =  essai \r\ngrammaire=rose-zones/v2\r\n"
                             "restitution = approchee\r\nsource = Planche n# 4 = fig. 4\r\nsource = S2\r\nlobe = 0.36\r\n\tbord = 0.021";
    const RosePreset p = LoadRosePreset(text, "essai.params");
    EXPECT_EQ(p.name, "essai");
    EXPECT_EQ(p.grammar, "rose-zones/v2");
    ASSERT_EQ(p.sources.size(), 2u);
    EXPECT_EQ(p.sources[0], "Planche n# 4 = fig. 4");   // D-10 : `#` et `=` admis dans une source
    EXPECT_EQ(p.sources[1], "S2");
    EXPECT_EQ(p.parameters, (GrammarParameters {{"lobe", "0.36"}, {"bord", "0.021"}}));

    // UTF-8 de 2, 3 et 4 octets, bornes comprises (U+0080, U+D7FF, U+E000, U+10FFFF), et tabulation, admis.
    const std::string utf8 = "Viollet-le-Duc, \xC2\x80 \xC3\xA9 \xE2\x80\x94 \xED\x9F\xBF \xEE\x80\x80 \xF0\x9D\x84\x9E \xF4\x8F\xBF\xBF\tfin";
    const RosePreset u = LoadRosePreset("# \xC3\xA9" "dition\n" + kHeader + "source = " + utf8 + "\n", "essai.params");
    ASSERT_EQ(u.sources.size(), 2u);
    EXPECT_EQ(u.sources[1], utf8);
}

TEST(TEST_cgarchi_gothic_rose_preset, parameters_are_validated_by_the_instantiation_with_their_name)
{
    // Contrat par. 6.3 : cle inconnue et valeur mal formee sont des refus de
    // l'instanciation (InvalidParameter, parametre nomme), pas du chargeur.
    struct Case
    {
        std::string line;
        std::string subject;
    };
    for (const Case &c : {Case {"inconnu = 1", "inconnu"}, Case {"lobe = abc", "lobe"}, Case {"lobe = 0.6", "lobe"},
                          Case {"fond = plat", "fond"}})
    {
        const RosePreset p = LoadRosePreset(kHeader + c.line + "\n", "essai.params");
        const RoseDerivation d = DeriveRose(EmbeddedRoseGrammar(p.grammar), p.parameters);
        EXPECT_EQ(d.layers.report.Count(GothicBuildError::InvalidParameter), 1u) << c.line;
        ASSERT_FALSE(d.layers.report.entries.empty()) << c.line;
        EXPECT_EQ(d.layers.report.entries.front().parameter, c.subject) << c.line;
    }
}

TEST(TEST_cgarchi_gothic_rose_preset, command_line_parameters_replace_the_preset)
{
    // D-9 : prereglage d'abord, `--param` ensuite ; les noms remplaces sont rendus.
    const RosePreset &p = RoseParisWestPreset();
    std::vector<std::string> replaced {"reste"};
    const GrammarParameters merged = ApplyRosePreset(p, {{"lobe", "0.36"}, {"epaisseur", "0.5"}, {"bord", "0.021"}}, &replaced);
    EXPECT_EQ(merged.at("lobe"), "0.36");
    EXPECT_EQ(merged.at("bord"), "0.021");
    EXPECT_EQ(merged.at("epaisseur"), "0.5");
    EXPECT_EQ(merged.at("n_int"), "12");
    EXPECT_EQ(replaced, (std::vector<std::string> {"bord", "lobe"}));
    EXPECT_EQ(ApplyRosePreset(p, {}), p.parameters);
}

// ---------------------------------------------------------------------------
// R4-f, R4-g : derivation du prereglage
// ---------------------------------------------------------------------------

TEST(TEST_cgarchi_gothic_rose_preset, preset_derives_without_dropped_feature)
{
    // R4-f : aucun FeatureDropped, aucune erreur ; pierre a 1 + 12 + 24 + 24 trous
    // (R4-a, F1 a ecoincons ajoures).
    const RoseDerivation d = derivePreset();
    EXPECT_EQ(errorCount(d.layers.report), 0u) << diagnostics(d.layers.report);
    EXPECT_EQ(d.layers.report.Count(GothicBuildWarning::FeatureDropped), 0u) << diagnostics(d.layers.report);
    ASSERT_TRUE(d.layers.stoneDone);
    EXPECT_EQ(d.layers.stone.size(), 62u);
}

TEST(TEST_cgarchi_gothic_rose_preset, out_of_domain_witnesses_are_named)
{
    // R4-f, temoins hors domaine : chute du lobe sous membre / 2 (colonnettes de
    // 0,04 Ø, soit 8 unites), pour la tete interieure et la tete de la paire,
    // et chute des ecoincons (tetes dilatees de 8 jointes au-dela de r_cle) ;
    // lobe sous la borne du `require` (0,3 < 0,3205).
    const RoseDerivation dropped = derivePreset({{"colonnette", "0.04"}});
    EXPECT_EQ(errorCount(dropped.layers.report), 0u) << diagnostics(dropped.layers.report);
    std::size_t heads = 0, spandrels = 0;
    for (const GothicDiagnostic &e : dropped.layers.report.entries)
        if (!e.error && e.code == static_cast<int>(GothicBuildWarning::FeatureDropped))
        {
            heads += e.parameter == "tete";
            spandrels += e.parameter == "ecoincons";
        }
    EXPECT_EQ(heads, 2u) << diagnostics(dropped.layers.report);
    EXPECT_EQ(spandrels, 1u) << diagnostics(dropped.layers.report);
    EXPECT_EQ(dropped.layers.report.Count(GothicBuildWarning::FeatureDropped), 3u) << diagnostics(dropped.layers.report);

    const RoseDerivation refused = derivePreset({{"lobe", "0.3"}});
    EXPECT_EQ(refused.layers.report.Count(GothicBuildError::InvalidParameter), 1u) << diagnostics(refused.layers.report);
    ASSERT_FALSE(refused.layers.report.entries.empty());
    EXPECT_EQ(refused.layers.report.entries.front().parameter, "lobe");
}

TEST(TEST_cgarchi_gothic_rose_preset, derived_heads_match_the_survey)
{
    // R4-g (prediction) sur les champs derives : lobe de tete exterieur 3,3 +/- 0,4
    // (prevu 3,608) ; cles a 53 et 96, +/- 1. Tete interieure rapportee, sans
    // seuil (3,749 prevu contre 2,7 releves : Dt-167).
    const RoseDerivation d = derivePreset();
    ASSERT_TRUE(d.layers.stoneDone) << diagnostics(d.layers.report);
    double rMin[3] = {1e300, 1e300, 1e300}, rMax[3] = {0.0, 0.0, 0.0}, kMin[3] = {1e300, 1e300, 1e300}, kMax[3] = {0.0, 0.0, 0.0};
    std::size_t perLevel[3] = {0, 0, 0};
    for (const RoseField &f : d.layers.fields)
    {
        if (f.level != 1 && f.level != 2)
            continue;
        const HeadLobe h = headLobe(f.ring);
        EXPECT_GE(h.arcVertices, 3u) << "champ " << f.index;
        rMin[f.level] = std::min(rMin[f.level], h.radius);
        rMax[f.level] = std::max(rMax[f.level], h.radius);
        kMin[f.level] = std::min(kMin[f.level], h.key);
        kMax[f.level] = std::max(kMax[f.level], h.key);
        ++perLevel[f.level];
    }
    ASSERT_EQ(perLevel[1], 12u);
    ASSERT_EQ(perLevel[2], 24u);
    std::printf("R4-g : lobe exterieur %.6f .. %.6f (releve 3,3 +/- 0,4) ; interieur %.6f .. %.6f (releve 2,7) ;"
                " cles %.6f .. %.6f et %.6f .. %.6f\n",
                rMin[2], rMax[2], rMin[1], rMax[1], kMin[1], kMax[1], kMin[2], kMax[2]);
    EXPECT_LE(std::fabs(rMin[2] - 3.3), 0.4);
    EXPECT_LE(std::fabs(rMax[2] - 3.3), 0.4);
    EXPECT_LE(std::fabs(kMin[1] - 53.0), 1.0);
    EXPECT_LE(std::fabs(kMax[1] - 53.0), 1.0);
    EXPECT_LE(std::fabs(kMin[2] - 96.0), 1.0);
    EXPECT_LE(std::fabs(kMax[2] - 96.0), 1.0);
}

TEST(TEST_cgarchi_gothic_rose_preset, derived_eye_and_widths_are_the_surveyed_ones)
{
    // Dt-138 (C4-P) et Dt-146 (C8) sur les champs derives, unites canoniques :
    // verre de l'oeil 15,6 ; anneau d'oeil 4,8 (oeil a 20,4) ; colonnettes 2,7
    // entre champs voisins des deux zones ; bord 4 a la cle exterieure. Les
    // ecoincons (niveau 3) ne sont pas mesures ici.
    const RoseDerivation d = derivePreset();
    ASSERT_TRUE(d.layers.stoneDone) << diagnostics(d.layers.report);
    std::vector<const GothicRing *> zone[4];
    double eyeMin = 1e300, eyeMax = 0.0, innerMin = 1e300, outerKey = 0.0;
    for (const RoseField &f : d.layers.fields)
    {
        ASSERT_GE(f.level, 0);
        ASSERT_LE(f.level, 3);
        if (f.level == 3)
            continue;
        zone[f.level].push_back(&f.ring);
        for (const Vector2d &v : f.ring)
        {
            const double r = std::hypot(v.x, v.y);
            if (f.level == 0)
            {
                eyeMin = std::min(eyeMin, r);
                eyeMax = std::max(eyeMax, r);
            }
            else if (f.level == 1)
                innerMin = std::min(innerMin, r);
            else
                outerKey = std::max(outerKey, r);
        }
    }
    ASSERT_EQ(zone[0].size(), 1u);
    const auto segmentDistance = [](const Vector2d &p, const Vector2d &a, const Vector2d &b) {
        const double dx = b.x - a.x, dy = b.y - a.y, l2 = dx * dx + dy * dy;
        const double t = l2 > 0.0 ? std::clamp(((p.x - a.x) * dx + (p.y - a.y) * dy) / l2, 0.0, 1.0) : 0.0;
        return std::hypot(p.x - a.x - t * dx, p.y - a.y - t * dy);
    };
    // Plus petite distance entre deux champs voisins d'une zone (sommets de l'un aux aretes de l'autre).
    const auto gap = [&](const GothicRing &a, const GothicRing &b) {
        double g = 1e300;
        for (int side = 0; side < 2; ++side)
        {
            const GothicRing &from = side == 0 ? a : b, &to = side == 0 ? b : a;
            for (const Vector2d &p : from)
                for (std::size_t i = 0; i < to.size(); ++i)
                    g = std::min(g, segmentDistance(p, to[i], to[(i + 1) % to.size()]));
        }
        return g;
    };
    double columnMin[3] = {1e300, 1e300, 1e300}, columnMax[3] = {0.0, 0.0, 0.0};
    for (int level = 1; level <= 2; ++level)
        for (std::size_t k = 0; k < zone[level].size(); ++k)
        {
            const double g = gap(*zone[level][k], *zone[level][(k + 1) % zone[level].size()]);
            columnMin[level] = std::min(columnMin[level], g);
            columnMax[level] = std::max(columnMax[level], g);
        }
    std::printf("Dt-138, Dt-146 : oeil %.9f .. %.9f ; fond interieur %.9f (anneau %.9f) ; colonnettes %.9f .. %.9f et"
                " %.9f .. %.9f ; bord %.9f\n",
                eyeMin, eyeMax, innerMin, innerMin - eyeMax, columnMin[1], columnMax[1], columnMin[2], columnMax[2],
                100.0 - outerKey);
    EXPECT_NEAR(eyeMin, 15.6, 1e-9);
    EXPECT_NEAR(eyeMax, 15.6, 1e-9);
    EXPECT_NEAR(innerMin - eyeMax, 4.8, 1e-9);
    for (int level = 1; level <= 2; ++level)
    {
        EXPECT_NEAR(columnMin[level], 2.7, 1e-9) << "niveau " << level;
        EXPECT_NEAR(columnMax[level], 2.7, 1e-9) << "niveau " << level;
    }
    EXPECT_NEAR(100.0 - outerKey, 4.0, 1e-9);
}

TEST(TEST_cgarchi_gothic_rose_preset, offset_bottom_of_the_preset_is_published)
{
    // R4-g (prediction), fond F1 : sommets des compartiments exterieurs a moins
    // de 70 du centre. Releve : courbe de 52,3 a 56,2, +/- 1. Forme close (plan
    // R4, journal par. 2) : 53,448 au flanc exterieur (Q_R), 58,012 au flanc
    // commun (Q_C, cle interieure 53 + arcature 5,1 a x = 1,35) ; le haut sort de
    // la bande de 0,81, publie sans reglage.
    const RoseDerivation d = derivePreset();
    ASSERT_TRUE(d.layers.stoneDone) << diagnostics(d.layers.report);
    double lo = 1e300, hi = 0.0;
    std::size_t outer = 0;
    for (const RoseField &f : d.layers.fields)
    {
        if (f.level != 2)
            continue;
        ++outer;
        for (const Vector2d &v : f.ring)
        {
            const double r = std::hypot(v.x, v.y);
            if (r < 70.0)
            {
                lo = std::min(lo, r);
                hi = std::max(hi, r);
            }
        }
    }
    ASSERT_EQ(outer, 24u);
    const bool inside = lo >= 52.3 - 1.0 && hi <= 56.2 + 1.0;
    std::printf("R4-g : fond F1 %.6f .. %.6f (releve 52,3 .. 56,2 +/- 1 : %s)\n", lo, hi, inside ? "dedans" : "dehors");
    EXPECT_NEAR(lo, 53.448, 1e-3);
    EXPECT_NEAR(hi, 58.012, 1e-3);
    EXPECT_GE(lo, 52.3 - 1.0);
}

TEST(TEST_cgarchi_gothic_rose_preset, layer_vertex_count_of_the_offset_preset)
{
    // R4-j : sommets des calques du prereglage, 2 160 = cadre 120 + oeil 48
    // + 12 x 42 (C1-P interieure) + 24 x 45 (paires) + 24 x 17 (ecoincons).
    const RoseDerivation d = derivePreset();
    ASSERT_TRUE(d.layers.stoneDone) << diagnostics(d.layers.report);
    std::size_t perLevel[4] = {0, 0, 0, 0};
    for (const RoseField &f : d.layers.fields)
    {
        ASSERT_GE(f.level, 0);
        ASSERT_LE(f.level, 3);
        perLevel[f.level] += f.ring.size();
    }
    std::printf("R4-j : calques %zu sommets (cadre %zu, oeil %zu, interieur %zu, paires %zu, ecoincons %zu), pierre %zu\n",
                d.layers.vertices.layers, d.layers.frame.size(), perLevel[0], perLevel[1], perLevel[2], perLevel[3],
                d.layers.vertices.stone);
    EXPECT_EQ(d.layers.frame.size(), 120u);
    EXPECT_EQ(perLevel[0], 48u);
    EXPECT_EQ(perLevel[1], 12u * 42u);
    EXPECT_EQ(perLevel[2], 24u * 45u);
    EXPECT_EQ(perLevel[3], 24u * 17u);
    EXPECT_EQ(d.layers.vertices.layers, 2160u);
}

// R4-j : temps d'une derivation du prereglage, mediane de 100, seuil 50 ms.
// Lance a la demande.
TEST(TEST_cgarchi_gothic_rose_preset, DISABLED_time_the_offset_preset_derivation)
{
    using clock = std::chrono::steady_clock;
    std::size_t sink = 0;
    for (int i = 0; i < 10; ++i)
        sink += derivePreset().layers.stone.size();
    std::vector<double> ms;
    for (int i = 0; i < 100; ++i)
    {
        const auto t0 = clock::now();
        sink += derivePreset().layers.stone.size();
        ms.push_back(std::chrono::duration<double, std::milli>(clock::now() - t0).count());
    }
    std::sort(ms.begin(), ms.end());
    std::printf("R4-j : paris-ouest (F1) : mediane %.3f ms, min %.3f, max %.3f (%zu)\n", ms[ms.size() / 2], ms.front(),
                ms.back(), sink);
    EXPECT_LT(ms[ms.size() / 2], 50.0);
}

// ---------------------------------------------------------------------------
// R4-i : rugosite du prereglage au cadrage de SH (publiee, non bloquante)
// ---------------------------------------------------------------------------

TEST(TEST_cgarchi_gothic_rose_preset, roughness_at_the_sh_framing_is_published)
{
    const RoseDerivation d = derivePreset();
    ASSERT_TRUE(d.layers.stoneDone) << diagnostics(d.layers.report);
    const RoseShFramedRoughness r = MeasureRoseRoughnessShFraming(d.layers);

    // Cadrage (C11) : pierre sur le disque maconne de 100 / 0,884, carre ; verre
    // sur la boite de ses sommets, dans le vide.
    const double drawn = 100.0 / 0.884;   // releve de SH, fig. 6 (plan R4, par. 1.2)
    EXPECT_NEAR(r.stoneWindow.xMax, drawn, 1e-12);
    EXPECT_NEAR(r.stoneWindow.yMin, -drawn, 1e-12);
    EXPECT_EQ(roughness::ImageHeight(r.stoneWindow), roughness::kImageWidth);
    EXPECT_GT(r.glassWindow.xMin, -100.0);
    EXPECT_LT(r.glassWindow.xMax, 100.0);
    EXPECT_GT(r.glassWindow.yMax, 90.0);
    // L'anneau maconne remplit les boites du bord : s5 du dessin plein au
    // cadrage de SH depasse celui du disque canonique.
    const RoseRoughness disk = MeasureRoseRoughness(d.layers);
    EXPECT_GT(r.stone.counts[0], disk.stone.counts[0]);

    // Prediction de R4-4 (journal, par. 2).
    const bool stoneInside = r.stone.ps >= 1.90 && r.stone.ps <= 1.96;
    const bool glassInside = r.glass.ps >= 1.93 && r.glass.ps <= 1.98;
    std::printf("R4-i : pierre Ps %.4f Pr %.4f s = %zu %zu %zu %zu (prediction [1,90 ; 1,96] : %s) ;"
                " verre Ps %.4f Pr %.4f s = %zu %zu %zu %zu (prediction [1,93 ; 1,98] : %s), fenetre %.4f .. %.4f x"
                " %.4f .. %.4f, %d px de haut ; SH : pleines 1,79 / 1,74, vitrees 1,98 / 1,86\n",
                r.stone.ps, r.stone.pr, r.stone.counts[0], r.stone.counts[1], r.stone.counts[2], r.stone.counts[3],
                stoneInside ? "dedans" : "dehors", r.glass.ps, r.glass.pr, r.glass.counts[0], r.glass.counts[1],
                r.glass.counts[2], r.glass.counts[3], glassInside ? "dedans" : "dehors", r.glassWindow.xMin,
                r.glassWindow.xMax, r.glassWindow.yMin, r.glassWindow.yMax, roughness::ImageHeight(r.glassWindow));
    RecordProperty("R4_i_stone_Ps", std::to_string(r.stone.ps));
    RecordProperty("R4_i_glass_Ps", std::to_string(r.glass.ps));

    // Comptes du prereglage en F1 publies au journal (par. 1.25) : temoin de
    // regression de l'emulation sous MSVC Release, pas un seuil de fidelite a SH
    // (R4-i reste non bloquant). Sous GCC, la contraction FMA peut deplacer un
    // pixel de bord et un compte (Dt-149).
    const std::size_t stoneCounts[4] = {732, 2248, 7336, 26304};
    const std::size_t glassCounts[4] = {848, 3236, 11492, 41908};
    for (int k = 0; k < 4; ++k)
    {
        EXPECT_EQ(r.stone.counts[k], stoneCounts[k]) << "pierre, s" << 5 + k;
        EXPECT_EQ(r.glass.counts[k], glassCounts[k]) << "verre, s" << 5 + k;
    }
}

// ---------------------------------------------------------------------------
// Adaptateur image -> Bitmap
// ---------------------------------------------------------------------------

TEST(TEST_cgarchi_gothic_rose_preset, image_adapter_frames_resamples_and_thresholds)
{
    // 8 x 4, fond blanc ; pixels sombres en (2, 1) et (5, 2) : boite serree de
    // 4 x 2 a partir de (2, 1).
    roughness::GreyImage g;
    g.width = 8;
    g.height = 4;
    g.pixels.assign(32, 255);
    g.pixels[1 * 8 + 2] = 0;
    g.pixels[2 * 8 + 5] = 127;   // sous le seuil
    g.pixels[2 * 8 + 3] = 128;   // au seuil : clair
    const roughness::Bitmap b = roughness::BitmapFromGrey(g, 8);
    ASSERT_EQ(b.width, 8);
    ASSERT_EQ(b.height, 4);   // round (2 x 8 / 4)
    // Plus proche voisin au centre : x lit floor ((x + 0,5) / 2), y lit floor ((y + 0,5) / 2).
    for (int y = 0; y < 4; ++y)
        for (int x = 0; x < 8; ++x)
        {
            const bool expected = (x / 2 == 0 && y / 2 == 0) || (x / 2 == 3 && y / 2 == 1);
            EXPECT_EQ(b.At(x, y), expected) << x << ", " << y;
        }
    EXPECT_THROW(roughness::BitmapFromGrey(roughness::CropGrey(g, 6, 0, 8, 4)), std::invalid_argument);
    EXPECT_THROW(roughness::CropGrey(g, 0, 0, 9, 4), std::invalid_argument);

    // Hauteur = largeur x 2 / 3 ou x 2 / 4 (boite serree 3 x 2 ou 4 x 2, toute sombre),
    // arrondie au pair sur un ,5, au moins 1 : 3 x 2 a 3 et 9 px de large -> 2 et 6 ;
    // 4 x 2 a 1, 3 et 5 px de large -> 0,5 -> 0 puis 1 (minimum), 1,5 -> 2, 2,5 -> 2.
    roughness::GreyImage dark;
    dark.width = 3;
    dark.height = 2;
    dark.pixels.assign(6, 0);
    EXPECT_EQ(roughness::BitmapFromGrey(dark, 3).height, 2);
    EXPECT_EQ(roughness::BitmapFromGrey(dark, 9).height, 6);
    dark.width = 4;
    dark.height = 2;
    dark.pixels.assign(8, 0);
    EXPECT_EQ(roughness::BitmapFromGrey(dark, 1).height, 0 + 1);   // 0,5 -> 0 au pair, puis minimum 1
    EXPECT_EQ(roughness::BitmapFromGrey(dark, 3).height, 2);       // 1,5 -> 2 au pair
    EXPECT_EQ(roughness::BitmapFromGrey(dark, 5).height, 2);       // 2,5 -> 2 au pair
}

TEST(TEST_cgarchi_gothic_rose_preset, image_file_is_decoded_to_the_luma_of_pil)
{
    const TemporaryFile temporary("cgarchi_rose_preset_grey", ".bmp");
    const std::filesystem::path &file = temporary.path;
    // Rouge, vert, bleu, gris 100, blanc, noir : L = (19595 R + 38470 G + 7471 B + 0x8000) >> 16.
    writeBmp(file, 3, 2, {255, 0, 0, 0, 255, 0, 0, 0, 255, 100, 100, 100, 255, 255, 255, 0, 0, 0});
    const roughness::GreyImage g = roughness::LoadGreyImage(file);
    std::filesystem::remove(file);
    ASSERT_EQ(g.width, 3);
    ASSERT_EQ(g.height, 2);
    EXPECT_EQ(g.pixels, (std::vector<std::uint8_t> {76, 150, 29, 100, 255, 0}));
    EXPECT_THROW(roughness::LoadGreyImage(file), std::runtime_error);
}

// ---------------------------------------------------------------------------
// R4-h : l'instrument sur les planches de SH (bloquant ; saute sans elles)
// ---------------------------------------------------------------------------

TEST(TEST_cgarchi_gothic_rose_sh_plates, instrument_reproduces_sh_table_1_on_paris)
{
    const char *dir = std::getenv("CGARCHI_SH_PLATES_DIR");
    if (!dir || !*dir)
        GTEST_SKIP() << "CGARCHI_SH_PLATES_DIR absent : planches de SH hors depot (QR4-7)";

    // Planche, dimensions de la planche, recadrage de la rose de Paris, Ps et Pr
    // de SH (tableau 1), comptes et valeurs du harnais R4-h de R4-0.
    struct Plate
    {
        const char *file;
        int width, height;
        int x0, y0, x1, y1;
        double ps, pr;
        std::size_t counts[4];
        int imageHeight;
        double harnessPs, harnessPr;
    };
    const Plate plates[] = {
        {"fig06.png", 2526, 4196, 930, 2560, 1640, 3270, 1.79, 1.74, {822, 2753, 9010, 30114}, 1021, 1.7772, 1.7296},
        {"fig07.png", 2496, 4094, 900, 2480, 1640, 3200, 1.98, 1.86, {835, 3207, 11092, 40377}, 1023, 1.9759, 1.8577},
    };
    for (const Plate &p : plates)
    {
        const roughness::GreyImage plate = roughness::LoadGreyImage(std::filesystem::u8path(dir) / p.file);
        ASSERT_EQ(plate.width, p.width) << p.file;
        ASSERT_EQ(plate.height, p.height) << p.file;
        const roughness::Bitmap b = roughness::BitmapFromGrey(roughness::CropGrey(plate, p.x0, p.y0, p.x1, p.y1));
        const roughness::Roughness r = roughness::Measure(b);
        std::printf("R4-h %s : %d x %d ; s = %zu %zu %zu %zu ; Ps %.4f (SH %.2f, ecart %+.4f) ; Pr %.4f (SH %.2f, ecart %+.4f)\n",
                    p.file, b.width, b.height, r.counts[0], r.counts[1], r.counts[2], r.counts[3], r.ps, p.ps, r.ps - p.ps,
                    r.pr, p.pr, r.pr - p.pr);
        EXPECT_LE(std::fabs(r.ps - p.ps), 0.02) << p.file;
        EXPECT_LE(std::fabs(r.pr - p.pr), 0.02) << p.file;
        EXPECT_EQ(b.width, roughness::kImageWidth) << p.file;
        EXPECT_EQ(b.height, p.imageHeight) << p.file;
        for (int k = 0; k < 4; ++k)
            EXPECT_EQ(r.counts[k], p.counts[k]) << p.file << ", s" << 5 + k;
        EXPECT_NEAR(r.ps, p.harnessPs, 5e-5) << p.file;
        EXPECT_NEAR(r.pr, p.harnessPr, 5e-5) << p.file;
    }
}
