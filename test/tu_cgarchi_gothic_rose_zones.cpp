#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <limits>
#include <memory>
#include <string>
#include <vector>

#include "clipper2/clipper.h"

#include <cgarchi/architecture_gothic_region.h>
#include <cgarchi/shape_grammar_rose.h>
#include "../src/cgmesh/contour_validation.h"
#include "../src/cgmesh/mesh.h"

using namespace cgarchi;                  // fichier de test de cgarchi seul
using namespace cgarchi::shape_grammar;

// ===========================================================================
//  Rose a zones (rose-zones/v2) derivee par la bibliotheque `rose`
// ===========================================================================
//
// Criteres R4-a, R4-b1, R4-b2, R4-c et R4-j du plan
// (src/cgarchi/docs/rose_r4_plan.md, par. 4), en F0 : fond exterieur en arc,
// ecoincons aveugles, demandes explicitement (les defauts de la grammaire sont
// F1, fond decale et ecoincons ajoures, D-27). Contrat :
// src/cgarchi/docs/rose_zones_contract.md.
// Grammaire embarquee rose-zones/v2, derivee par DeriveRose. Grille G :
// n_int dans {8, 12, 16}, n_ext = 2 n_int, tetes {plein_cintre,
// trilobee_piedroits}, les deux phases.

namespace
{
    constexpr double kPi = 3.14159265358979323846;
    constexpr double kDiskArea = kPi * 100.0 * 100.0;   // A_D, disque canonique
    constexpr int kFinePrecision = 8;                    // grille de 2^-27 pour les Xor de mesure

    const int kInnerCounts[] = {8, 12, 16};
    const char *const kHeads[] = {"plein_cintre", "trilobee_piedroits"};
    const char *const kPhases[] = {"vide_sur_axe", "rayon_sur_axe"};

    struct Case
    {
        int inner = 12;
        const char *head = "trilobee_piedroits";
        const char *phase = "vide_sur_axe";
    };

    // Rose de reference (n_int = 12, C1-P, vide sur l'axe), puis la grille G.
    std::vector<Case> grid()
    {
        std::vector<Case> cases {Case {}};
        for (int n : kInnerCounts)
            for (const char *head : kHeads)
                for (const char *phase : kPhases)
                    cases.push_back(Case {n, head, phase});
        return cases;
    }

    // F0 : fond en arc, ecoincons aveugles ; les autres parametres a leur defaut.
    GrammarParameters arcBottom(GrammarParameters p = {})
    {
        p["fond"] = "arc";
        p["ecoincons"] = "aveugles";
        return p;
    }

    GrammarParameters params(const Case &c)
    {
        return arcBottom({{"n_int", std::to_string(c.inner)},
                          {"n_ext", std::to_string(2 * c.inner)},
                          {"tete", c.head},
                          {"phase", c.phase}});
    }

    std::string label(const Case &c)
    {
        return "n_int = " + std::to_string(c.inner) + ", " + c.head + ", " + c.phase;
    }

    RoseDerivation derive(const GrammarParameters &p)
    {
        return DeriveRose(RoseZonesGrammar(), p);
    }

    std::size_t errorCount(const GothicBuildReport &r)
    {
        std::size_t c = 0;
        for (std::size_t k : r.errorCounts)
            c += k;
        return c;
    }

    std::string errors(const GothicBuildReport &r)
    {
        std::string s;
        for (const GothicDiagnostic &d : r.entries)
            if (d.error)
                s += "[" + std::string(GothicBuildErrorName(static_cast<GothicBuildError>(d.code))) + " '" +
                     d.parameter + "' " + d.message + "] ";
        return s;
    }

    Clipper2Lib::PathD path(const GothicRing &ring)
    {
        Clipper2Lib::PathD p;
        p.reserve(ring.size());
        for (const Vector2d &v : ring)
            p.emplace_back(v.x, v.y);
        return p;
    }

    Clipper2Lib::PathsD paths(const std::vector<GothicRing> &rings)
    {
        Clipper2Lib::PathsD p;
        for (const GothicRing &r : rings)
            p.push_back(path(r));
        return p;
    }

    // Rotation de reference, independante de rose::rotated.
    std::vector<GothicRing> turned(const std::vector<GothicRing> &rings, double degrees)
    {
        const double a = degrees * kPi / 180.0, c = std::cos(a), s = std::sin(a);
        std::vector<GothicRing> out;
        for (const GothicRing &r : rings)
        {
            GothicRing t;
            t.reserve(r.size());
            for (const Vector2d &v : r)
                t.push_back(Vector2d(c * v.x - s * v.y, s * v.x + c * v.y));
            out.push_back(std::move(t));
        }
        return out;
    }

    // Reflexion par rapport a l'axe vertical (x -> -x), sens de parcours retabli.
    std::vector<GothicRing> mirrored(const std::vector<GothicRing> &rings)
    {
        std::vector<GothicRing> out;
        for (const GothicRing &r : rings)
        {
            GothicRing t;
            t.reserve(r.size());
            for (auto it = r.rbegin(); it != r.rend(); ++it)
                t.push_back(Vector2d(-it->x, it->y));
            out.push_back(std::move(t));
        }
        return out;
    }

    double xorArea(const std::vector<GothicRing> &a, const std::vector<GothicRing> &b)
    {
        const Clipper2Lib::PathsD x =
            Clipper2Lib::Xor(paths(a), paths(b), Clipper2Lib::FillRule::NonZero, kFinePrecision);
        return std::fabs(Clipper2Lib::Area(x));
    }

    double perimeter(const std::vector<GothicRing> &rings)
    {
        double l = 0.0;
        for (const GothicRing &r : rings)
            for (std::size_t i = 0; i < r.size(); ++i)
            {
                const Vector2d &a = r[i], &b = r[(i + 1) % r.size()];
                l += std::hypot(b.x - a.x, b.y - a.y);
            }
        return l;
    }

    std::vector<GothicRing> fieldRings(const RoseDerivationContext &c)
    {
        std::vector<GothicRing> out;
        for (const RoseField &f : c.fields)
            out.push_back(f.ring);
        return out;
    }

    // Regle pair-impair en double, par demi-droite horizontale. Pas
    // Clipper2Lib::PointInPolygon : son produit vectoriel convertit les
    // differences de coordonnees en entiers (CrossProductSign).
    bool inside(const GothicRing &r, double x, double y)
    {
        bool in = false;
        for (std::size_t i = 0, j = r.size() - 1; i < r.size(); j = i++)
        {
            const Vector2d &a = r[i], &b = r[j];
            if ((a.y > y) != (b.y > y) && x < a.x + (y - a.y) * (b.x - a.x) / (b.y - a.y))
                in = !in;
        }
        return in;
    }

    // Nombre de champs de niveau `level` (tout niveau si < 0) qui contiennent
    // le point (rayon, angle en degres). Les points interroges sont loin de tout
    // bord (au milieu d'un champ ou d'une colonnette de 2,7 unites au moins).
    int fieldsContaining(const RoseDerivationContext &c, double radius, double degrees, int level = -1)
    {
        const double a = degrees * kPi / 180.0;
        const double x = radius * std::cos(a), y = radius * std::sin(a);
        int count = 0;
        for (const RoseField &f : c.fields)
            if ((level < 0 || f.level == level) && inside(f.ring, x, y))
                ++count;
        return count;
    }

    double pointToSegment(const Vector2d &p, const Vector2d &a, const Vector2d &b)
    {
        const double dx = b.x - a.x, dy = b.y - a.y;
        const double len2 = dx * dx + dy * dy;
        double t = len2 > 0.0 ? ((p.x - a.x) * dx + (p.y - a.y) * dy) / len2 : 0.0;
        t = std::clamp(t, 0.0, 1.0);
        return std::hypot(p.x - (a.x + t * dx), p.y - (a.y + t * dy));
    }

    // Plus petite distance entre les sommets de `from` et les aretes de `to`.
    double vertexToEdgeDistance(const std::vector<GothicRing> &from, const std::vector<GothicRing> &to)
    {
        double best = std::numeric_limits<double>::infinity();
        for (const GothicRing &r : from)
            for (const Vector2d &p : r)
                for (const GothicRing &s : to)
                    for (std::size_t i = 0; i < s.size(); ++i)
                        best = std::fmin(best, pointToSegment(p, s[i], s[(i + 1) % s.size()]));
        return best;
    }

    std::vector<GothicRing> ringsOfLevel(const RoseDerivationContext &c, int level)
    {
        std::vector<GothicRing> out;
        for (const RoseField &f : c.fields)
            if (f.level == level)
                out.push_back(f.ring);
        return out;
    }

    // Enveloppes et trous d'une region valide, comptes par niveau d'imbrication.
    struct Topology
    {
        bool valid = false;
        std::size_t envelopes = 0, holes = 0, rings = 0;
    };

    Topology topology(const std::vector<GothicRing> &stone)
    {
        const ContourValidationReport check = ValidateContours(gothicRegionToContours(stone));
        Topology t;
        t.valid = check.IsValid();
        t.rings = check.nestingLevel.size();
        for (int level : check.nestingLevel)
        {
            t.envelopes += level == 0;
            t.holes += level == 1;
        }
        return t;
    }
}

TEST(TEST_cgarchi_gothic_rose_zones, embedded_grammar_loads_against_the_rose_library)
{
    const std::shared_ptr<const GrammarTree> zones = RoseZonesGrammar();
    ASSERT_NE(zones, nullptr);
    EXPECT_EQ(zones->id, "rose-zones/v2");
    EXPECT_TRUE(UsesRose(*zones));
    EXPECT_EQ(EmbeddedRoseGrammar("rose-zones/v2"), zones);
    EXPECT_EQ(EmbeddedRoseGrammar("rose-roue/v2"), RoseWheelGrammar());
    EXPECT_EQ(EmbeddedRoseGrammar("rose-zones/v3"), nullptr);
    EXPECT_EQ(EmbeddedRoseGrammar(""), nullptr);
}

// R4-a : pierre accrochee valide, une enveloppe, 1 + n_int + n_ext trous (oeil,
// compartiments des deux zones ; ecoincons aveugles), en F0 sur la rose de
// reference et G.
TEST(TEST_cgarchi_gothic_rose_zones, stone_region_is_valid_with_one_envelope_and_one_hole_per_field)
{
    for (const Case &c : grid())
    {
        const RoseDerivation d = derive(params(c));
        const std::string where = label(c);
        ASSERT_EQ(errorCount(d.layers.report), 0u) << where << " : " << errors(d.layers.report);
        EXPECT_EQ(d.layers.report.Count(GothicBuildWarning::RegionInvalid), 0u) << where;
        const Topology t = topology(d.layers.stone);
        const std::size_t holes = 1u + static_cast<std::size_t>(c.inner) + 2u * static_cast<std::size_t>(c.inner);
        EXPECT_TRUE(t.valid) << where;
        EXPECT_EQ(t.envelopes, 1u) << where;
        EXPECT_EQ(t.holes, holes) << where;
        EXPECT_EQ(t.rings, holes + 1u) << where;
    }
}

// R4-a autour des lobes tangents (kappa = 1) : redent secant, d'angle nul, ou
// raccord C13, sur la rose de reference en F0.
TEST(TEST_cgarchi_gothic_rose_zones, stone_stays_valid_for_overlaps_around_tangency)
{
    for (const char *kappa : {"0.99", "0.995", "0.999999", "1", "1.000000000001", "1.000001", "1.005", "1.01"})
    {
        const RoseDerivation d = derive(arcBottom({{"recouvrement", kappa}}));
        const std::string where = std::string("recouvrement = ") + kappa;
        ASSERT_EQ(errorCount(d.layers.report), 0u) << where << " : " << errors(d.layers.report);
        const Topology t = topology(d.layers.stone);
        EXPECT_TRUE(t.valid) << where;
        EXPECT_EQ(t.envelopes, 1u) << where;
        EXPECT_EQ(t.holes, 37u) << where;
    }
}

// Niveaux (RC-13) : 0 pour l'oeil, 1 pour la zone interieure, 2 pour la zone
// exterieure ; tous les champs sont des vides de role oeil ou compartiment.
TEST(TEST_cgarchi_gothic_rose_zones, fields_carry_their_zone_level)
{
    for (const Case &c : grid())
    {
        const RoseDerivation d = derive(params(c));
        const std::string where = label(c);
        ASSERT_EQ(errorCount(d.layers.report), 0u) << where << " : " << errors(d.layers.report);
        std::size_t perLevel[3] = {0, 0, 0};
        for (const RoseField &f : d.layers.fields)
        {
            ASSERT_GE(f.level, 0) << where;
            ASSERT_LE(f.level, 2) << where;
            ++perLevel[f.level];
            EXPECT_EQ(f.role, f.level == 0 ? RoseFieldRole::Eye : RoseFieldRole::Compartment) << where;
        }
        EXPECT_EQ(perLevel[0], 1u) << where;
        EXPECT_EQ(perLevel[1], static_cast<std::size_t>(c.inner)) << where;
        EXPECT_EQ(perLevel[2], 2u * static_cast<std::size_t>(c.inner)) << where;
    }
}

// R4-b1 : reunion U des champs (double) invariante par la rotation de
// 360 / n_int et par la reflexion d'axe vertical.
TEST(TEST_cgarchi_gothic_rose_zones, field_layer_is_invariant_by_the_inner_rotation_and_the_vertical_mirror)
{
    double worstRotation = 0.0, worstMirror = 0.0;
    for (const Case &c : grid())
    {
        const RoseDerivation d = derive(params(c));
        ASSERT_EQ(errorCount(d.layers.report), 0u) << label(c) << " : " << errors(d.layers.report);
        const std::vector<GothicRing> u = fieldRings(d.layers);
        const double rotation = xorArea(u, turned(u, 360.0 / c.inner));
        const double mirror = xorArea(u, mirrored(u));
        EXPECT_LT(rotation, 1e-6 * kDiskArea) << label(c);
        EXPECT_LT(mirror, 1e-6 * kDiskArea) << label(c);
        worstRotation = std::fmax(worstRotation, rotation);
        worstMirror = std::fmax(worstMirror, mirror);
    }
    std::printf("[ mesure  ] R4-b1 plus grande aire de Xor : rotation %.3e, miroir %.3e (seuil %.3e)\n", worstRotation,
                worstMirror, 1e-6 * kDiskArea);
}

// R4-b2 : pierre accrochee, ecart a sa rotation de 360 / n_int borne par
// perimetre x pas de grille (1/128).
TEST(TEST_cgarchi_gothic_rose_zones, stone_region_differs_from_its_inner_rotation_by_at_most_one_grid_step_per_length)
{
    double worstRatio = 0.0;
    for (const Case &c : grid())
    {
        const RoseDerivation d = derive(params(c));
        ASSERT_EQ(errorCount(d.layers.report), 0u) << label(c) << " : " << errors(d.layers.report);
        const double area = xorArea(d.layers.stone, turned(d.layers.stone, 360.0 / c.inner));
        const double bound = perimeter(d.layers.stone) / 128.0;
        EXPECT_LE(area, bound) << label(c);
        worstRatio = std::fmax(worstRatio, area / bound);
    }
    std::printf("[ mesure  ] R4-b2 plus grand rapport aire de Xor / (perimetre / 128) : %.3f\n", worstRatio);
}

// R4-c : calage des zones aux points de mi-zone, en F0. Defauts : mi-interieure
// (20,4 + 53) / 2 = 36,7 ; mi-exterieure (54 + 96) / 2 = 75. Un compartiment
// interieur sur l'axe (90 deg), une colonnette interieure a 105 deg ; un
// compartiment exterieur a 97,5 deg, des colonnettes exterieures a 90 et
// 105 deg.
TEST(TEST_cgarchi_gothic_rose_zones, zones_are_phased_at_the_mid_zone_points)
{
    const RoseDerivation d = derive(arcBottom());
    ASSERT_EQ(errorCount(d.layers.report), 0u) << errors(d.layers.report);
    const RoseDerivationContext &c = d.layers;
    EXPECT_EQ(fieldsContaining(c, 36.7, 90.0, 1), 1);
    EXPECT_EQ(fieldsContaining(c, 36.7, 90.0), 1);
    EXPECT_EQ(fieldsContaining(c, 36.7, 105.0), 0);
    EXPECT_EQ(fieldsContaining(c, 75.0, 97.5, 2), 1);
    EXPECT_EQ(fieldsContaining(c, 75.0, 97.5), 1);
    EXPECT_EQ(fieldsContaining(c, 75.0, 90.0), 0);
    EXPECT_EQ(fieldsContaining(c, 75.0, 105.0), 0);
}

// R4-c sur G : la meme regle, phi_int = 90 (vide_sur_axe) ou 90 + 180 / n_int
// (rayon_sur_axe), phi_ext = phi_int + 180 / n_ext ; colonnettes a mi-chemin.
TEST(TEST_cgarchi_gothic_rose_zones, zones_are_phased_at_the_mid_zone_points_on_the_grid)
{
    for (const Case &c : grid())
    {
        const RoseDerivation d = derive(params(c));
        const std::string where = label(c);
        ASSERT_EQ(errorCount(d.layers.report), 0u) << where << " : " << errors(d.layers.report);
        const double phiInt = std::string(c.phase) == "vide_sur_axe" ? 90.0 : 90.0 + 180.0 / c.inner;
        const double phiExt = phiInt + 180.0 / (2 * c.inner);
        for (int k = 0; k < c.inner; ++k)
        {
            const double a = phiInt + 360.0 * k / c.inner;
            EXPECT_EQ(fieldsContaining(d.layers, 36.7, a, 1), 1) << where << ", interieur " << a;
            EXPECT_EQ(fieldsContaining(d.layers, 36.7, a + 180.0 / c.inner), 0) << where;
        }
        for (int k = 0; k < 2 * c.inner; ++k)
        {
            const double a = phiExt + 360.0 * k / (2 * c.inner);
            EXPECT_EQ(fieldsContaining(d.layers, 75.0, a, 2), 1) << where << ", exterieur " << a;
            EXPECT_EQ(fieldsContaining(d.layers, 75.0, a + 180.0 / (2 * c.inner)), 0) << where;
        }
    }
}

// Arcature laissee par le fond en arc (F0), autres parametres aux defauts :
// plus petite distance entre un champ interieur et un champ exterieur.
// Prediction du contrat
// (par. 4.1, forme close) : 1,172 unite, au coin de la colonnette exterieure
// posee sur l'axe ; tessellation a la fleche C5 (0,04) de part et d'autre.
TEST(TEST_cgarchi_gothic_rose_zones, arc_bottom_leaves_the_predicted_arcature_at_the_defaults)
{
    const RoseDerivation d = derive(arcBottom());
    ASSERT_EQ(errorCount(d.layers.report), 0u) << errors(d.layers.report);
    const std::vector<GothicRing> inner = ringsOfLevel(d.layers, 1), outer = ringsOfLevel(d.layers, 2);
    const double gap = std::fmin(vertexToEdgeDistance(inner, outer), vertexToEdgeDistance(outer, inner));
    std::printf("[ mesure  ] arcature F0 aux defauts : %.4f unite (prediction 1,172)\n", gap);
    EXPECT_NEAR(gap, 1.172, 0.1);
}

// R4-j : sommets des calques en F0, 1 608 = cadre 120 + oeil 48
// + 12 x 42 (C1-P interieure) + 24 x 39 (C1-P exterieure).
TEST(TEST_cgarchi_gothic_rose_zones, layer_vertex_count_of_the_arc_bottom)
{
    const RoseDerivation d = derive(arcBottom());
    ASSERT_EQ(errorCount(d.layers.report), 0u) << errors(d.layers.report);
    std::size_t layers = d.layers.frame.size();
    std::size_t perLevel[3] = {0, 0, 0};
    for (const RoseField &f : d.layers.fields)
    {
        layers += f.ring.size();
        ASSERT_GE(f.level, 0);
        ASSERT_LE(f.level, 2);
        perLevel[f.level] += f.ring.size();
    }
    EXPECT_EQ(d.layers.vertices.layers, layers);
    std::printf("[ mesure  ] F0 : calques %zu sommets (cadre %zu, oeil %zu, interieur %zu, exterieur %zu), "
                "pierre %zu\n",
                d.layers.vertices.layers, d.layers.frame.size(), perLevel[0], perLevel[1], perLevel[2],
                d.layers.vertices.stone);
    EXPECT_EQ(d.layers.frame.size(), 120u);
    EXPECT_EQ(perLevel[0], 48u);
    EXPECT_EQ(perLevel[1], 12u * 42u);
    EXPECT_EQ(perLevel[2], 24u * 39u);
    EXPECT_EQ(d.layers.vertices.layers, 1608u);
}

// R4-j : temps d'une derivation en F0, mediane de 100, seuil 50 ms (F1 :
// DISABLED_time_the_offset_preset_derivation). Lance a la demande.
TEST(TEST_cgarchi_gothic_rose_zones, DISABLED_time_the_zones_derivation)
{
    using clock = std::chrono::steady_clock;
    std::size_t sink = 0;
    for (int i = 0; i < 10; ++i)
        sink += derive(arcBottom()).layers.stone.size();
    std::vector<double> ms;
    for (int i = 0; i < 100; ++i)
    {
        const auto t0 = clock::now();
        sink += derive(arcBottom()).layers.stone.size();
        ms.push_back(std::chrono::duration<double, std::milli>(clock::now() - t0).count());
    }
    std::sort(ms.begin(), ms.end());
    std::printf("[ mesure  ] rose-zones/v2, F0 : mediane %.3f ms, min %.3f, max %.3f (%zu)\n", ms[ms.size() / 2],
                ms.front(), ms.back(), sink);
    EXPECT_LT(ms[ms.size() / 2], 50.0);
}

// La sortie maillage extrude la pierre des defauts (F1), puis celle de F0, en
// une piece triangulee.
TEST(TEST_cgarchi_gothic_rose_zones, extrusion_of_the_defaults_is_one_triangulated_piece)
{
    for (const GrammarParameters &p : {GrammarParameters {{"sortie", "maillage"}}, arcBottom({{"sortie", "maillage"}})})
    {
        const RoseDerivation d = derive(p);
        ASSERT_EQ(errorCount(d.layers.report), 0u) << errors(d.layers.report);
        ASSERT_NE(d.mesh, nullptr);
        EXPECT_GT(d.mesh->GetNFaces(), 0u);
        for (unsigned f = 0; f < d.mesh->GetNFaces(); ++f)
            ASSERT_EQ(d.mesh->GetFaceNVertices(f), 3u) << "face " << f;
    }
}

// Fond decale (F1), avec ou sans ecoincons ajoures : derive, extrude en une
// piece triangulee (criteres F1 : tu_cgarchi_gothic_rose_offset.cpp).
// ecoincons = ajoures (defaut) sans fond = decale : refus de la contrainte de
// la grammaire, nomme.
TEST(TEST_cgarchi_gothic_rose_zones, offset_bottom_extrudes_and_open_spandrels_require_it)
{
    for (const GrammarParameters &p :
         {GrammarParameters {{"fond", "decale"}, {"ecoincons", "aveugles"}, {"sortie", "maillage"}},
          GrammarParameters {{"fond", "decale"}, {"ecoincons", "ajoures"}, {"sortie", "maillage"}}})
    {
        const RoseDerivation d = derive(p);
        ASSERT_EQ(errorCount(d.layers.report), 0u) << errors(d.layers.report);
        EXPECT_TRUE(d.layers.stoneDone);
        ASSERT_NE(d.mesh, nullptr);
        EXPECT_GT(d.mesh->GetNFaces(), 0u);
        for (unsigned f = 0; f < d.mesh->GetNFaces(); ++f)
            ASSERT_EQ(d.mesh->GetFaceNVertices(f), 3u) << "face " << f;
    }
    const RoseDerivation open = derive({{"fond", "arc"}});
    EXPECT_EQ(errorCount(open.layers.report), 1u) << errors(open.layers.report);
    EXPECT_EQ(open.layers.report.Count(GothicBuildError::InvalidParameter), 1u);
    ASSERT_FALSE(open.layers.report.entries.empty());
    EXPECT_EQ(open.layers.report.entries.back().parameter, "ecoincons");
}
