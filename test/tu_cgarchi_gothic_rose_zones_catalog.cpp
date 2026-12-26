#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <cgarchi/architecture_gothic_region.h>
#include <cgarchi/parameterized_gothic_rose.h>
#include <cgarchi/parameterized_gothic_rose_zones.h>
#include <cgarchi/shape_grammar_core_language.h>
#include <cgarchi/shape_grammar_rose.h>
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/mesh_validation.h"

using namespace cgarchi;                  // fichier de test de cgarchi seul
using Rose = cgarchi::ParameterizedGothicRoseZones;

// ===========================================================================
//  Rose gothique a zones au catalogue (ParameterizedGothicRoseZones)
// ===========================================================================
//
// Defauts de l'enveloppe et de la grammaire rose-zones/v2 identiques ; bornes dans
// le domaine de la grammaire ; maillage strict pour chaque tete et chaque zone
// exterieure aux defauts ; effet de chaque reglage ; a chaque borne, maillage strict
// ou erreur nommee, jamais une exception.

namespace
{
    const char *const kHeadNames[] = {"Round", "Pointed", "Trefoil", "Trefoil on jambs"};
    const char *const kZoneNames[] = {"Offset, open", "Offset, blind", "Arc"};

    std::string describe(const Rose::Settings &s)
    {
        char b[512];
        std::snprintf(b, sizeof b,
                      "D %g, n_int %d, phase %d, %s, lobe %g, espacement %g, oeil %g, anneau %g, membre %g, cle %g, "
                      "%s, arcature %g, fond %g, bord %g, extrusion %g",
                      s.diameter, s.innerCount, s.phase, kHeadNames[s.head], s.lobe, s.lobeSpacing, s.eye, s.eyeRing,
                      s.member, s.innerCrown, kZoneNames[s.outerZone], s.arcatureWidth, s.outerFloor, s.borderWidth,
                      s.extrusion);
        return b;
    }

    enum class Outcome { StrictMesh, NamedError, Wrong };

    // Maillage strict : une composante fermee, sans defaut (ValidateMesh), dans le
    // disque de diametre D et entre z = 0 et z = Extrusion, sans LastError ; ou
    // erreur nommee : maillage vide, LastError commencant par le code d'une erreur
    // comptee au rapport.
    Outcome judge(Rose &rose, std::string &why)
    {
        const Rose::Settings &s = rose.GetSettings();
        const Mesh *mesh = rose.GetMesh();
        if (!mesh)
        {
            why = "maillage nul";
            return Outcome::Wrong;
        }
        if (mesh->GetNFaces() == 0)
        {
            for (std::size_t k = 0; k < kGothicBuildErrorCount; ++k)
                if (rose.Report().errorCounts[k] &&
                    rose.LastError().rfind(GothicBuildErrorName(static_cast<GothicBuildError>(k)), 0) == 0)
                    return Outcome::NamedError;
            why = "maillage vide sans erreur nommee par son code : « " + rose.LastError() + " »";
            return Outcome::Wrong;
        }
        if (!rose.LastError().empty())
        {
            why = "maillage non vide avec LastError : " + rose.LastError();
            return Outcome::Wrong;
        }
        MeshValidationOptions options;
        options.expectedComponents = 1u;
        const MeshValidationReport check = ValidateMesh(*mesh, options);
        for (std::size_t k = 0; k < kMeshDefectCount; ++k)
            if (check.counts[k])
            {
                why = std::string("maillage non strict : ") + MeshDefectName(static_cast<MeshDefect>(k)) + " ; " + rose.Warnings();
                return Outcome::Wrong;
            }
        const double radius = s.diameter / 2.0;
        const double reach = std::max({std::fabs(check.bbMin[0]), std::fabs(check.bbMax[0]), std::fabs(check.bbMin[1]),
                                       std::fabs(check.bbMax[1])});
        if (!(reach <= radius * (1.0 + 1e-6) && reach >= radius * 0.99))
        {
            why = "etendue " + std::to_string(reach) + " pour un rayon " + std::to_string(radius);
            return Outcome::Wrong;
        }
        if (!(std::fabs(check.bbMin[2]) <= 1e-6 * s.extrusion && std::fabs(check.bbMax[2] - s.extrusion) <= 1e-6 * s.extrusion))
        {
            why = "z hors de [0, Extrusion]";
            return Outcome::Wrong;
        }
        return Outcome::StrictMesh;
    }

    void regenerateWith(Rose &rose, const Rose::Settings &s)
    {
        rose.SetSettings(s);
        rose.Regenerate();
    }

    // Memes sommets et memes faces, au bit pres.
    bool sameMesh(const Mesh &a, const Mesh &b)
    {
        if (a.GetNVertices() != b.GetNVertices() || a.GetNFaces() != b.GetNFaces())
            return false;
        for (unsigned v = 0; v < 3 * a.GetNVertices(); ++v)
            if (a.GetVertices()[v] != b.GetVertices()[v])
                return false;
        for (unsigned f = 0; f < a.GetNFaces(); ++f)
        {
            if (a.FaceAt(f)->GetNVertices() != b.FaceAt(f)->GetNVertices())
                return false;
            for (unsigned k = 0; k < a.FaceAt(f)->GetNVertices(); ++k)
                if (a.FaceAt(f)->GetVertex(k) != b.FaceAt(f)->GetVertex(k))
                    return false;
        }
        return true;
    }

    std::size_t fieldsOf(const Rose &rose, shape_grammar::RoseFieldRole role, int level)
    {
        std::size_t n = 0;
        for (const shape_grammar::RoseField &f : rose.Layers().fields)
            n += f.role == role && f.level == level;
        return n;
    }

    // Reglages reels de l'enveloppe : parametre de la grammaire et bornes.
    struct Slider
    {
        const char *name, *key;
        float Rose::Settings::*field;
        float lo, hi;
    };

    const Slider kSliders[] = {
        {"Diameter", "diametre", &Rose::Settings::diameter, Rose::kDiameterMin, Rose::kDiameterMax},
        {"Lobe ratio", "lobe", &Rose::Settings::lobe, Rose::kLobeMin, Rose::kLobeMax},
        {"Lobe spacing", "recouvrement", &Rose::Settings::lobeSpacing, Rose::kLobeSpacingMin, Rose::kLobeSpacingMax},
        {"Eye ratio", "oeil", &Rose::Settings::eye, Rose::kEyeMin, Rose::kEyeMax},
        {"Eye ring", "anneau_oeil", &Rose::Settings::eyeRing, Rose::kWidthMin, Rose::kWidthMax},
        {"Member width", "colonnette", &Rose::Settings::member, Rose::kWidthMin, Rose::kWidthMax},
        {"Inner crown", "cle_interieure", &Rose::Settings::innerCrown, Rose::kInnerCrownMin, Rose::kInnerCrownMax},
        {"Arcature width", "arcature", &Rose::Settings::arcatureWidth, Rose::kWidthMin, Rose::kWidthMax},
        {"Outer floor", "fond_exterieur", &Rose::Settings::outerFloor, Rose::kOuterFloorMin, Rose::kOuterFloorMax},
        {"Border width", "bord", &Rose::Settings::borderWidth, Rose::kWidthMin, Rose::kWidthMax},
        {"Extrusion", "epaisseur", &Rose::Settings::extrusion, Rose::kExtrusionMin, Rose::kExtrusionMax},
    };
}

// Defauts de l'enveloppe : ceux de la grammaire, chaque reel au float pres.
TEST(TEST_cgarchi_gothic_rose_zones_catalog, the_defaults_are_those_of_the_grammar)
{
    using namespace shape_grammar;
    const std::map<std::string, Value> grammar = Instantiate(RoseZonesGrammar(), {}).globals;
    const GrammarParameters given = GothicRoseZonesGrammarParameters({});
    const std::map<std::string, Value> envelope = Instantiate(RoseZonesGrammar(), given).globals;
    EXPECT_EQ(given.size(), 18u);
    for (const auto &[key, text] : given)
    {
        if (key == "sortie")   // region dans la grammaire ; une forme du catalogue rend un maillage
        {
            EXPECT_EQ(text, "maillage");
            continue;
        }
        ASSERT_EQ(grammar.count(key), 1u) << key;
        const Value &a = grammar.at(key), &b = envelope.at(key);
        ASSERT_EQ(a.isString, b.isString) << key;
        if (a.isString)
            EXPECT_EQ(a.string, b.string) << key;
        else
            EXPECT_EQ(static_cast<float>(a.number), static_cast<float>(b.number)) << key;
    }
}

TEST(TEST_cgarchi_gothic_rose_zones_catalog, the_default_mesh_is_the_one_of_the_grammar)
{
    Rose rose;
    std::string why;
    EXPECT_EQ(judge(rose, why), Outcome::StrictMesh) << why << rose.LastError();
    EXPECT_TRUE(rose.LastError().empty()) << rose.LastError();
    EXPECT_TRUE(rose.Warnings().empty()) << rose.Warnings();
    EXPECT_EQ(rose.GetName(), "Gothic Rose Zones");

    const shape_grammar::RoseDerivation direct =
        shape_grammar::DeriveRose(shape_grammar::RoseZonesGrammar(), GothicRoseZonesGrammarParameters({}));
    ASSERT_NE(direct.mesh, nullptr);
    EXPECT_TRUE(sameMesh(*rose.GetMesh(), *direct.mesh));

    // Grammaire a ses propres defauts, en double : memes anneaux au pas de la grille
    // de 1/128 pres, les reglages etant des float.
    const shape_grammar::RoseDerivation plain =
        shape_grammar::DeriveRose(shape_grammar::RoseZonesGrammar(), {{"sortie", "maillage"}});
    ASSERT_NE(plain.mesh, nullptr);
    const std::vector<GothicRing> &a = rose.Layers().stone, &b = plain.layers.stone;
    ASSERT_EQ(a.size(), b.size());
    for (std::size_t r = 0; r < a.size(); ++r)
    {
        ASSERT_EQ(a[r].size(), b[r].size()) << r;
        for (std::size_t i = 0; i < a[r].size(); ++i)
        {
            EXPECT_NEAR(a[r][i].x, b[r][i].x, 1.0 / 128) << r << ", " << i;
            EXPECT_NEAR(a[r][i].y, b[r][i].y, 1.0 / 128) << r << ", " << i;
        }
    }
}

// Quinze reglages d'identifiants distincts, aux valeurs des Settings.
TEST(TEST_cgarchi_gothic_rose_zones_catalog, the_parameters_have_distinct_stable_ids)
{
    Rose rose;
    const std::vector<std::string> expected = {
        "Diameter", "Inner count", "Phase", "Head", "Lobe ratio", "Lobe spacing", "Eye ratio", "Eye ring",
        "Member width", "Inner crown", "Outer zone", "Arcature width", "Outer floor", "Border width", "Extrusion"};
    std::vector<std::string> ids;
    for (const Parameter &p : rose.GetParameters())
        ids.push_back(p.Id());
    EXPECT_EQ(ids, expected);
    EXPECT_EQ(std::set<std::string>(ids.begin(), ids.end()).size(), ids.size());

    for (const Slider &slider : kSliders)
    {
        const std::vector<Parameter> parameters = rose.GetParameters();
        const auto p = std::find_if(parameters.begin(), parameters.end(), [&](const Parameter &q) { return q.Id() == slider.name; });
        ASSERT_NE(p, parameters.end()) << slider.name;
        EXPECT_EQ(p->GetFloat(), rose.GetSettings().*slider.field) << slider.name;
        EXPECT_EQ(p->GetMinFloat(), slider.lo) << slider.name;
        EXPECT_EQ(p->GetMaxFloat(), slider.hi) << slider.name;
    }
}

// Entier et enumerations : bornes ou libelles, et valeur ecrite par le reglage
// (la voie du maker) retrouvee dans le champ de Settings du meme nom.
TEST(TEST_cgarchi_gothic_rose_zones_catalog, integer_and_enum_parameters_write_their_own_setting)
{
    struct Choice
    {
        const char *name;
        int Rose::Settings::*field;
        std::vector<std::string> labels;   // vide : entier
        int value;                         // distincte du defaut et des autres reglages
    };
    const std::vector<Choice> choices = {
        {"Inner count", &Rose::Settings::innerCount, {}, 7},
        {"Phase", &Rose::Settings::phase, {"Void on axis", "Member on axis"}, 1},
        {"Head", &Rose::Settings::head, {"Round", "Pointed", "Trefoil", "Trefoil on jambs"}, 2},
        {"Outer zone", &Rose::Settings::outerZone, {"Offset, open spandrels", "Offset, blind spandrels", "Arc"}, 2}};
    for (const Choice &choice : choices)
    {
        Rose rose;
        std::vector<Parameter> parameters = rose.GetParameters();
        const auto p = std::find_if(parameters.begin(), parameters.end(), [&](const Parameter &q) { return q.Id() == choice.name; });
        ASSERT_NE(p, parameters.end()) << choice.name;
        EXPECT_EQ(p->GetChoices(), choice.labels) << choice.name;
        if (choice.labels.empty())
        {
            EXPECT_EQ(p->GetMinInt(), 3) << choice.name;
            EXPECT_EQ(p->GetMaxInt(), 24) << choice.name;
        }
        p->SetInt(choice.value);
        for (const Choice &other : choices)
        {
            const int expected = other.field == choice.field ? choice.value : Rose::Settings{}.*other.field;
            EXPECT_EQ(rose.GetSettings().*other.field, expected) << choice.name << " -> " << other.name;
        }
    }
}

// n_ext = 2 n_int pour chaque nombre de compartiments, dans les parametres et dans les calques.
TEST(TEST_cgarchi_gothic_rose_zones_catalog, the_outer_zone_counts_twice_the_inner_one)
{
    for (int n = Rose::kInnerCountMin; n <= Rose::kInnerCountMax; ++n)
    {
        Rose::Settings s;
        s.innerCount = n;
        const shape_grammar::GrammarParameters p = GothicRoseZonesGrammarParameters(s);
        EXPECT_EQ(p.at("n_int"), std::to_string(n));
        EXPECT_EQ(p.at("n_ext"), std::to_string(2 * n));
    }
    using shape_grammar::RoseFieldRole;
    for (int n : {6, 12, 16})
    {
        Rose rose;
        Rose::Settings s;
        s.innerCount = n;
        regenerateWith(rose, s);
        ASSERT_TRUE(rose.LastError().empty()) << n << " : " << rose.LastError();
        EXPECT_EQ(fieldsOf(rose, RoseFieldRole::Compartment, 1), static_cast<std::size_t>(n));
        EXPECT_EQ(fieldsOf(rose, RoseFieldRole::Compartment, 2), static_cast<std::size_t>(2 * n));
    }
}

// Chaque reel s'ecrit au max_digits10 et se relit a l'identique ; les choix d'Outer zone
// couvrent `fond` et `ecoincons`.
TEST(TEST_cgarchi_gothic_rose_zones_catalog, settings_are_translated_to_the_grammar)
{
    Rose::Settings s;
    for (const Slider &slider : kSliders)
    {
        const std::string text = GothicRoseZonesGrammarParameters(s).at(slider.key);
        EXPECT_EQ(std::strtod(text.c_str(), nullptr), static_cast<double>(s.*slider.field)) << slider.name << " = " << text;
    }
    const std::pair<const char *, const char *> zones[] = {{"decale", "ajoures"}, {"decale", "aveugles"}, {"arc", "aveugles"}};
    for (int z = 0; z < 3; ++z)
    {
        s.outerZone = z;
        const shape_grammar::GrammarParameters p = GothicRoseZonesGrammarParameters(s);
        EXPECT_EQ(p.at("fond"), zones[z].first);
        EXPECT_EQ(p.at("ecoincons"), zones[z].second);
    }
    const char *const heads[] = {"plein_cintre", "brisee", "trilobee", "trilobee_piedroits"};
    for (int h = 0; h < 4; ++h)
    {
        s.head = h;
        EXPECT_EQ(GothicRoseZonesGrammarParameters(s).at("tete"), heads[h]);
    }
    s.phase = 1;
    EXPECT_EQ(GothicRoseZonesGrammarParameters(s).at("phase"), "rayon_sur_axe");
}

// Aux autres defauts, les douze couples (Head, Outer zone) et les deux phases donnent un
// maillage strict ; Offset, open spandrels ouvre des ecoincons, les deux autres aucun.
TEST(TEST_cgarchi_gothic_rose_zones_catalog, every_head_and_outer_zone_gives_a_strict_mesh)
{
    for (int phase = 0; phase < 2; ++phase)
        for (int head = 0; head < 4; ++head)
            for (int zone = 0; zone < 3; ++zone)
            {
                Rose rose;
                Rose::Settings s;
                s.phase = phase;
                s.head = head;
                s.outerZone = zone;
                regenerateWith(rose, s);
                std::string why;
                EXPECT_EQ(judge(rose, why), Outcome::StrictMesh) << describe(s) << " : " << why << rose.LastError();
                EXPECT_TRUE(rose.Warnings().empty()) << describe(s) << " : " << rose.Warnings();
                const std::size_t spandrels = fieldsOf(rose, shape_grammar::RoseFieldRole::Spandrel, 3);
                EXPECT_EQ(spandrels, zone == 0 ? 24u : 0u) << describe(s);
            }
}

// Chaque reglage change le maillage sur une base ou il agit, et ne le change pas la ou
// l'en-tete le dit sans effet.
TEST(TEST_cgarchi_gothic_rose_zones_catalog, every_setting_has_an_effect_where_it_applies)
{
    using Change = std::function<void(Rose::Settings &)>;
    struct Case { const char *name; Change base, change; bool effect; };
    const Change none = [](Rose::Settings &) {};
    const Change arc = [](Rose::Settings &s) { s.outerZone = 2; };
    const Change round = [](Rose::Settings &s) { s.head = 0; };
    const Case cases[] = {
        {"Diameter", none, [](Rose::Settings &s) { s.diameter = 5.f; }, true},
        {"Inner count", none, [](Rose::Settings &s) { s.innerCount = 10; }, true},
        {"Phase", none, [](Rose::Settings &s) { s.phase = 1; }, true},
        {"Head", none, [](Rose::Settings &s) { s.head = 1; }, true},
        {"Lobe ratio", none, [](Rose::Settings &s) { s.lobe = 0.4f; }, true},
        {"Lobe spacing", none, [](Rose::Settings &s) { s.lobeSpacing = 1.f; }, true},
        {"Eye ratio", none, [](Rose::Settings &s) { s.eye = 0.06f; }, true},
        {"Eye ring", none, [](Rose::Settings &s) { s.eyeRing = 0.03f; }, true},
        {"Member width", none, [](Rose::Settings &s) { s.member = 0.01f; }, true},
        {"Inner crown", none, [](Rose::Settings &s) { s.innerCrown = 0.28f; }, true},
        {"Outer zone, blind", none, [](Rose::Settings &s) { s.outerZone = 1; }, true},
        {"Outer zone, arc", none, arc, true},
        {"Arcature width", none, [](Rose::Settings &s) { s.arcatureWidth = 0.03f; }, true},
        {"Outer floor", arc, [](Rose::Settings &s) { s.outerFloor = 0.3f; }, true},
        {"Border width", none, [](Rose::Settings &s) { s.borderWidth = 0.03f; }, true},
        {"Extrusion", none, [](Rose::Settings &s) { s.extrusion = 0.5f; }, true},
        {"Lobe ratio, Round", round, [](Rose::Settings &s) { s.lobe = 0.4f; }, false},
        {"Lobe spacing, Round", round, [](Rose::Settings &s) { s.lobeSpacing = 1.f; }, false},
        {"Arcature width, Arc", arc, [](Rose::Settings &s) { s.arcatureWidth = 0.03f; }, false},
        {"Outer floor, Offset", none, [](Rose::Settings &s) { s.outerFloor = 0.3f; }, false},
    };
    for (const Case &c : cases)
    {
        Rose before, after;
        Rose::Settings s;
        c.base(s);
        regenerateWith(before, s);
        c.change(s);
        regenerateWith(after, s);
        std::string why;
        ASSERT_EQ(judge(before, why), Outcome::StrictMesh) << c.name << " : " << why << before.LastError();
        ASSERT_EQ(judge(after, why), Outcome::StrictMesh) << c.name << " : " << why << after.LastError();
        EXPECT_EQ(!sameMesh(*before.GetMesh(), *after.GetMesh()), c.effect) << c.name;
    }
}

// Chaque borne, en double, passe le type et le domaine du parametre ; une contrainte entre
// parametres (`require`) peut encore la refuser.
TEST(TEST_cgarchi_gothic_rose_zones_catalog, every_bound_is_inside_the_grammar_domain)
{
    using namespace shape_grammar;
    const auto check = [](const char *name, const Rose::Settings &s) {
        try
        {
            Instantiate(RoseZonesGrammar(), GothicRoseZonesGrammarParameters(s));
        }
        catch (const GrammarError &e)
        {
            EXPECT_EQ(e.Category(), ErrorCategory::Contrainte) << name << " : " << e.what();
        }
    };
    for (const Slider &slider : kSliders)
        for (float v : {slider.lo, slider.hi})
        {
            Rose::Settings s;
            s.*slider.field = v;
            check(slider.name, s);
        }
    for (int n : {Rose::kInnerCountMin, Rose::kInnerCountMax})
    {
        Rose::Settings s;
        s.innerCount = n;
        check("Inner count", s);
    }
}

// Un reglage hors de son intervalle est borne en place par Regenerate.
TEST(TEST_cgarchi_gothic_rose_zones_catalog, regenerate_clamps_the_settings)
{
    for (const Slider &slider : kSliders)
    {
        Rose rose;
        for (const auto &[given, kept] : {std::make_pair(slider.lo - 1.f, slider.lo), std::make_pair(slider.hi + 1.f, slider.hi)})
        {
            Rose::Settings s;
            s.*slider.field = given;
            regenerateWith(rose, s);
            EXPECT_EQ(rose.GetSettings().*slider.field, kept) << slider.name;
        }
    }
    Rose rose;
    Rose::Settings s;
    s.innerCount = 1000;
    s.phase = s.head = s.outerZone = 9;
    regenerateWith(rose, s);
    EXPECT_EQ(rose.GetSettings().innerCount, Rose::kInnerCountMax);
    EXPECT_EQ(rose.GetSettings().phase, 1);
    EXPECT_EQ(rose.GetSettings().head, 3);
    EXPECT_EQ(rose.GetSettings().outerZone, 2);
}

// Chaque borne de chaque curseur, sous chaque tete et chaque zone exterieure : maillage strict
// ou erreur nommee.
TEST(TEST_cgarchi_gothic_rose_zones_catalog, every_bound_gives_a_strict_mesh_or_a_named_error)
{
    int strict = 0, named = 0;
    std::map<std::string, std::string> errors;   // borne -> tetes, zones et premiere erreur
    const auto check = [&](const std::string &label, const Rose::Settings &s) {
        Rose rose;
        ASSERT_NO_THROW(regenerateWith(rose, s)) << describe(s);
        std::string why;
        const Outcome o = judge(rose, why);
        EXPECT_NE(o, Outcome::Wrong) << describe(s) << " : " << why;
        strict += o == Outcome::StrictMesh;
        named += o == Outcome::NamedError;
        if (o == Outcome::NamedError)
        {
            std::string &line = errors[label + " : " + rose.LastError()];
            line += std::string(line.empty() ? "" : " | ") + kHeadNames[s.head] + " / " + kZoneNames[s.outerZone];
        }
    };
    for (int head = 0; head < 4; ++head)
        for (int zone = 0; zone < 3; ++zone)
        {
            Rose::Settings base;
            base.head = head;
            base.outerZone = zone;
            for (const Slider &slider : kSliders)
                for (float v : {slider.lo, slider.hi})
                {
                    Rose::Settings s = base;
                    s.*slider.field = v;
                    char label[64];
                    std::snprintf(label, sizeof label, "%s = %g", slider.name, v);
                    check(label, s);
                }
            for (int n : {Rose::kInnerCountMin, Rose::kInnerCountMax})
            {
                Rose::Settings s = base;
                s.innerCount = n;
                check("Inner count = " + std::to_string(n), s);
            }
        }
    for (const auto &[label, where] : errors)
        std::printf("[ mesure  ] %s [%s]\n", label.c_str(), where.c_str());
    std::printf("[ mesure  ] %d maillages stricts, %d erreurs nommees\n", strict, named);
    EXPECT_GT(strict, 0);
    EXPECT_GT(named, 0);
}

// Une meme instance enchaine une combinaison refusee puis les defauts : l'erreur nomme le
// parametre en cause, et rien n'en reste.
TEST(TEST_cgarchi_gothic_rose_zones_catalog, an_error_then_a_success_leaves_no_trace)
{
    Rose rose;
    Rose::Settings s;
    s.eye = Rose::kEyeMax;   // oeil + anneau au-dela de la cle interieure
    regenerateWith(rose, s);
    std::string why;
    ASSERT_EQ(judge(rose, why), Outcome::NamedError) << why;
    EXPECT_NE(rose.LastError().find("(anneau_oeil)"), std::string::npos) << rose.LastError();
    ASSERT_NE(rose.GetMesh(), nullptr);
    EXPECT_EQ(rose.GetMesh()->GetNFaces(), 0u);

    regenerateWith(rose, {});
    EXPECT_EQ(judge(rose, why), Outcome::StrictMesh) << why;
    EXPECT_TRUE(rose.LastError().empty()) << rose.LastError();
    EXPECT_TRUE(rose.Warnings().empty()) << rose.Warnings();
    EXPECT_FALSE(rose.Report().HasErrors());
    const Rose fresh;
    EXPECT_TRUE(sameMesh(*rose.GetMesh(), *const_cast<Rose &>(fresh).GetMesh()));
}

namespace
{
    class ThrowingRose : public Rose
    {
    protected:
        shape_grammar::RoseDerivation Derive(const shape_grammar::GrammarParameters &) const override
        {
            throw std::logic_error("puits incoherent");
        }
    };

    class EmptyRose : public Rose
    {
    protected:
        shape_grammar::RoseDerivation Derive(const shape_grammar::GrammarParameters &) const override { return {}; }
    };
}

// Les diagnostics viennent de la base commune aux deux roses : exception rapportee, et
// message d'une derivation sans maillage au nom de la grammaire a zones.
TEST(TEST_cgarchi_gothic_rose_zones_catalog, failures_of_the_derivation_are_reported_by_the_common_base)
{
    ThrowingRose throwing;
    EXPECT_NO_THROW(throwing.Regenerate());
    const ParameterizedGothicRoseBase &base = throwing;
    EXPECT_EQ(base.LastError().rfind("construction_failed", 0), 0u) << base.LastError();
    EXPECT_NE(base.LastError().find("exception : puits incoherent"), std::string::npos) << base.LastError();
    EXPECT_EQ(throwing.GetMesh()->GetNFaces(), 0u);

    EmptyRose empty;
    empty.Regenerate();
    EXPECT_EQ(empty.LastError(), "rose-zones/v2 : aucun maillage");

    ParameterizedGothicRose wheel;
    EXPECT_NE(dynamic_cast<const ParameterizedGothicRoseBase *>(static_cast<const IParameterized *>(&wheel)), nullptr);
}

// Temps de Regenerate aux defauts et a Inner count = 24, par tete et par zone exterieure.
// Lance a la demande.
TEST(TEST_cgarchi_gothic_rose_zones_catalog, DISABLED_time_regenerate)
{
    using clock = std::chrono::steady_clock;
    const int runs = 30;
    for (int n : {12, 24})
        for (int head = 0; head < 4; ++head)
            for (int zone = 0; zone < 3; ++zone)
            {
                Rose rose;
                Rose::Settings s;
                s.innerCount = n;
                s.head = head;
                s.outerZone = zone;
                regenerateWith(rose, s);
                const auto t0 = clock::now();
                for (int i = 0; i < runs; ++i)
                    rose.Regenerate();
                const double ms = std::chrono::duration<double, std::milli>(clock::now() - t0).count() / runs;
                std::printf("[ mesure  ] n_int %d, %s, %s : %.3f ms, %u faces %s\n", n, kHeadNames[head], kZoneNames[zone],
                            ms, rose.GetMesh()->GetNFaces(), rose.LastError().c_str());
            }
}
