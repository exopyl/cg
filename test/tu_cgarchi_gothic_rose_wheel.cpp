#include <gtest/gtest.h>

#include <algorithm>
#include <any>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string>
#include <vector>

#include "clipper2/clipper.h"

#include <cgarchi/architecture_gothic_region.h>
#include <cgarchi/gothic_rose.h>
#include <cgarchi/shape_grammar_rose.h>
#include "../src/cgmesh/contour_validation.h"
#include "../src/cgmesh/mesh.h"

using namespace cgarchi;                  // fichier de test de cgarchi seul
using namespace cgarchi::shape_grammar;

// ===========================================================================
//  Rose a roue derivee par la bibliotheque `rose`
// ===========================================================================
//
// Criteres R1 du contrat (src/cgarchi/docs/rose_grammar_contract.md, par. 9),
// chacun a son point de mesure : region accrochee (calque stone) ou calque
// double (fields). Grammaire embarquee rose-roue/v2, derivee par DeriveRose.

namespace
{
    constexpr double kPi = 3.14159265358979323846;
    constexpr double kDiskArea = kPi * 100.0 * 100.0;   // A_D, disque canonique
    constexpr int kFinePrecision = 8;                    // grille de 2^-27 pour les Xor de mesure

    const int kCounts[] = {6, 8, 12, 16, 24};
    const char *const kPhases[] = {"vide_sur_axe", "rayon_sur_axe"};
    const char *const kHeads[] = {"plein_cintre", "brisee", "trilobee"};
    constexpr double kMemberMinimum = 0.001;   // borne basse de `membre` dans rose-roue/v2 (RC-8)

    rose::Head headOf(const std::string &name)
    {
        if (name == "brisee")
            return rose::Head::Pointed;
        if (name == "trilobee")
            return rose::Head::Trefoil;
        return rose::Head::Round;
    }

    GrammarParameters params(int n, const char *phase, const char *head)
    {
        return {{"n", std::to_string(n)}, {"phase", phase}, {"tete", head}};
    }

    std::string label(int n, const char *phase, const char *head)
    {
        return "n = " + std::to_string(n) + ", " + phase + ", " + head;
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
                s += "[" + std::string(GothicBuildErrorName(static_cast<GothicBuildError>(d.code))) + " '" + d.parameter + "' " + d.message + "] ";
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

    // Nombre d'anneaux de `rings` qui contiennent strictement `p` ; -1 si p est sur un bord.
    int containingRings(const std::vector<GothicRing> &rings, double x, double y)
    {
        int count = 0;
        for (const GothicRing &r : rings)
        {
            const Clipper2Lib::PointInPolygonResult in = Clipper2Lib::PointInPolygon(Clipper2Lib::PointD(x, y), path(r));
            if (in == Clipper2Lib::PointInPolygonResult::IsOn)
                return -1;
            count += in == Clipper2Lib::PointInPolygonResult::IsInside;
        }
        return count;
    }

    // Centre de gravite de la surface d'un anneau simple.
    Vector2d centroid(const GothicRing &r)
    {
        double a = 0.0, cx = 0.0, cy = 0.0;
        for (std::size_t i = 0; i < r.size(); ++i)
        {
            const Vector2d &p = r[i], &q = r[(i + 1) % r.size()];
            const double w = p.x * q.y - q.x * p.y;
            a += w;
            cx += (p.x + q.x) * w;
            cy += (p.y + q.y) * w;
        }
        return Vector2d(cx / (3.0 * a), cy / (3.0 * a));
    }

    std::vector<GothicRing> fieldRings(const RoseDerivationContext &c)
    {
        std::vector<GothicRing> out;
        for (const RoseField &f : c.fields)
            out.push_back(f.ring);
        return out;
    }

    // Aire de la difference symetrique entre la reunion de `rings` et sa rotation de 360 / n.
    double rotationXorArea(const std::vector<GothicRing> &rings, int n)
    {
        const Clipper2Lib::PathsD x = Clipper2Lib::Xor(paths(rings), paths(turned(rings, 360.0 / n)),
                                                       Clipper2Lib::FillRule::NonZero, kFinePrecision);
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

    std::string replaced(std::string text, const std::string &from, const std::string &to)
    {
        const std::size_t at = text.find(from);
        if (at == std::string::npos)
            throw std::runtime_error("motif absent : " + from);
        return text.replace(at, from.size(), to);
    }

    std::shared_ptr<const GrammarTree> variant(const std::string &from, const std::string &to)
    {
        return LoadRoseGrammar(replaced(std::string(RoseWheelGrammarText()), from, to), "test:variante");
    }

    // rose-roue/v2 dont le domaine de `membre` commence a 0 : la bibliotheque admet membre >= 0.
    std::shared_ptr<const GrammarTree> memberFromZero()
    {
        const std::string text = std::string(RoseWheelGrammarText());
        const std::string key = "param membre real ";
        const std::size_t at = text.find(key);
        if (at == std::string::npos)
            throw std::runtime_error("parametre membre absent");
        const std::size_t range = at + key.size();
        std::string relaxed = text.substr(0, range) + "0" + text.substr(text.find("..", range));
        const std::string minimum = " ; minimum 0,001 (RC-8)";
        const std::size_t note = relaxed.find(minimum);
        if (note != std::string::npos)
            relaxed.erase(note, minimum.size());
        return LoadRoseGrammar(relaxed, "test:membre-0");
    }

    const char *outcomeName(GothicGuardOutcome o)
    {
        switch (o)
        {
        case GothicGuardOutcome::NotNeeded:       return "NotNeeded";
        case GothicGuardOutcome::Applied:         return "Applied";
        case GothicGuardOutcome::ClosingFallback: return "ClosingFallback";
        case GothicGuardOutcome::Insufficient:    return "Insufficient";
        }
        return "?";
    }
}

// R1 (a) : region accrochee valide, une enveloppe, n + 1 trous (n compartiments et l'oeil).
TEST(TEST_cgarchi_gothic_rose_wheel, stone_region_is_valid_with_one_envelope_and_n_plus_one_holes)
{
    for (int n : kCounts)
        for (const char *phase : kPhases)
            for (const char *head : kHeads)
            {
                const RoseDerivation d = DeriveRose(params(n, phase, head));
                const std::string where = label(n, phase, head);
                ASSERT_EQ(errorCount(d.layers.report), 0u) << where << " : " << errors(d.layers.report);
                const ContourValidationReport check = ValidateContours(gothicRegionToContours(d.layers.stone));
                EXPECT_TRUE(check.IsValid()) << where;
                std::size_t envelopes = 0, holes = 0;
                for (int level : check.nestingLevel)
                {
                    envelopes += level == 0;
                    holes += level == 1;
                }
                EXPECT_EQ(envelopes, 1u) << where;
                EXPECT_EQ(holes, static_cast<std::size_t>(n) + 1) << where;
                EXPECT_EQ(check.nestingLevel.size(), static_cast<std::size_t>(n) + 2) << where;
            }
}

// R1 (b1) : calque double des champs, invariant par la rotation de 360 / n.
TEST(TEST_cgarchi_gothic_rose_wheel, field_layer_is_invariant_by_the_rotation_of_one_sector)
{
    double worst = 0.0;
    for (int n : kCounts)
        for (const char *phase : kPhases)
            for (const char *head : kHeads)
            {
                const RoseDerivation d = DeriveRose(params(n, phase, head));
                ASSERT_EQ(errorCount(d.layers.report), 0u) << label(n, phase, head);
                const double area = rotationXorArea(fieldRings(d.layers), n);
                EXPECT_LT(area, 1e-6 * kDiskArea) << label(n, phase, head);
                worst = std::fmax(worst, area);
            }
    std::printf("[ mesure  ] (b1) plus grande aire de Xor sur les champs : %.3e (seuil %.3e)\n", worst, 1e-6 * kDiskArea);
}

// R1 (b2) : region accrochee, ecart a sa rotation borne par perimetre x pas de grille.
TEST(TEST_cgarchi_gothic_rose_wheel, stone_region_differs_from_its_rotation_by_at_most_one_grid_step_per_length)
{
    double worstRatio = 0.0;
    for (int n : kCounts)
        for (const char *phase : kPhases)
            for (const char *head : kHeads)
            {
                const RoseDerivation d = DeriveRose(params(n, phase, head));
                ASSERT_EQ(errorCount(d.layers.report), 0u) << label(n, phase, head);
                const double area = rotationXorArea(d.layers.stone, n);
                const double bound = perimeter(d.layers.stone) / 128.0;
                EXPECT_LE(area, bound) << label(n, phase, head);
                worstRatio = std::fmax(worstRatio, area / bound);
            }
    std::printf("[ mesure  ] (b2) plus grand rapport aire de Xor / (perimetre / 128) : %.3f\n", worstRatio);
}

// R1 (c1) : parametres refuses a l'instanciation, traduits en InvalidParameter nomme (RC-6),
// sans maillage meme quand la sortie en demande un.
TEST(TEST_cgarchi_gothic_rose_wheel, invalid_parameters_are_reported_by_name)
{
    struct Case { const char *name; const char *value; };
    for (const Case c : {Case{"n", "0"}, Case{"n", "1"}, Case{"n", "2"}, Case{"diametre", "inf"},
                         Case{"diametre", "-inf"}, Case{"diametre", "nan"}})
    {
        const RoseDerivation d = DeriveRose({{c.name, c.value}, {"sortie", "maillage"}});
        const std::string where = std::string(c.name) + " = " + c.value;
        EXPECT_EQ(errorCount(d.layers.report), 1u) << where << " : " << errors(d.layers.report);
        EXPECT_EQ(d.layers.report.Count(GothicBuildError::InvalidParameter), 1u) << where;
        ASSERT_FALSE(d.layers.report.entries.empty()) << where;
        EXPECT_EQ(d.layers.report.entries.back().parameter, c.name) << where;
        EXPECT_EQ(d.mesh, nullptr) << where;
    }
}

// R1 (c2) : membre nul, ou juste sous le minimum, refuse par rose-roue/v2 en InvalidParameter nomme.
TEST(TEST_cgarchi_gothic_rose_wheel, member_below_the_minimum_is_an_invalid_parameter)
{
    char below[32];
    std::snprintf(below, sizeof below, "%.17g", std::nextafter(kMemberMinimum, 0.0));
    for (const std::string value : {std::string("0"), std::string(below)})
    {
        GrammarParameters p = params(12, "vide_sur_axe", "plein_cintre");
        p["membre"] = value;
        p["sortie"] = "maillage";
        const RoseDerivation d = DeriveRose(p);
        EXPECT_EQ(errorCount(d.layers.report), 1u) << value << " : " << errors(d.layers.report);
        EXPECT_EQ(d.layers.report.Count(GothicBuildError::InvalidParameter), 1u) << value;
        ASSERT_FALSE(d.layers.report.entries.empty()) << value;
        EXPECT_EQ(d.layers.report.entries.back().parameter, "membre") << value;
        EXPECT_EQ(d.mesh, nullptr) << value;
    }
    GrammarParameters p = params(12, "vide_sur_axe", "plein_cintre");
    char minimum[32];
    std::snprintf(minimum, sizeof minimum, "%.17g", kMemberMinimum);
    p["membre"] = minimum;
    const RoseDerivation d = DeriveRose(p);
    EXPECT_EQ(errorCount(d.layers.report), 0u) << errors(d.layers.report);
}

// Bibliotheque, membre nul (hors du domaine de rose-roue/v2) : l'issue de la garde est nommee,
// NotNeeded comprise, et RegionRepaired n'apparait jamais.
TEST(TEST_cgarchi_gothic_rose_wheel, zero_member_width_names_the_guard_outcome)
{
    const auto g = memberFromZero();
    for (const char *head : kHeads)
    {
        GrammarParameters p = params(12, "vide_sur_axe", head);
        p["membre"] = "0";
        const RoseDerivation d = DeriveRose(g, p);
        ASSERT_EQ(errorCount(d.layers.report), 0u) << head << " : " << errors(d.layers.report);
        ASSERT_TRUE(d.layers.guard.has_value()) << head;
        const GothicGuardOutcome o = *d.layers.guard;
        const GothicBuildReport &r = d.layers.report;
        EXPECT_EQ(r.Count(GothicBuildWarning::MorphologicalGuard) > 0, o != GothicGuardOutcome::NotNeeded) << head;
        EXPECT_EQ(r.Count(GothicBuildWarning::GuardClosingFallback) > 0, o == GothicGuardOutcome::ClosingFallback) << head;
        EXPECT_EQ(r.Count(GothicBuildWarning::GuardInsufficient) > 0, o == GothicGuardOutcome::Insufficient) << head;
        EXPECT_EQ(r.Count(GothicBuildWarning::RegionRepaired), 0u) << head;
        const ContourValidationReport check = ValidateContours(gothicRegionToContours(d.layers.stone));
        std::printf("[ mesure  ] (c2) membre 0, %s : garde %s, region %s, %zu contours, RegionInvalid %zu\n", head,
                    outcomeName(o), check.IsValid() ? "valide" : "invalide", check.nestingLevel.size(),
                    r.Count(GothicBuildWarning::RegionInvalid));
    }
}

// R1 (d) : sommets des calques double a n = 12, egaux a ceux de la geometrie (gothic_rose.h).
TEST(TEST_cgarchi_gothic_rose_wheel, layer_vertex_count_at_n12)
{
    for (const char *head : kHeads)
    {
        GrammarParameters p = params(12, "vide_sur_axe", head);
        p["sortie"] = "maillage";
        const RoseDerivation d = DeriveRose(p);
        ASSERT_EQ(errorCount(d.layers.report), 0u) << head << " : " << errors(d.layers.report);
        const rose::Head h = headOf(head);
        const std::size_t expected = rose::circleRing(100.0, 12, 90.0).points.size() +
                                     rose::circleRing(20.0, 12, 90.0).points.size() +
                                     12 * rose::compartment(h, 12, 23.8, 96.2, 3.8).points.size();
        std::size_t counted = d.layers.frame.size();
        for (const RoseField &f : d.layers.fields)
            counted += f.ring.size();
        EXPECT_EQ(d.layers.vertices.layers, counted) << head;
        EXPECT_EQ(d.layers.vertices.layers, expected) << head;
        EXPECT_EQ(d.layers.vertices.layers, h == rose::Head::Round ? 564u : h == rose::Head::Pointed ? 516u : 684u) << head;
        EXPECT_LE(d.layers.vertices.layers, 1500u) << head;
        std::printf("[ mesure  ] (d) n = 12, %s : calques %zu (prediction %s), pierre %zu, maillage %zu\n", head,
                    d.layers.vertices.layers,
                    h == rose::Head::Round ? "564" : h == rose::Head::Pointed ? "516" : "684",
                    d.layers.vertices.stone, d.layers.vertices.mesh);
    }
}

// Extrusion (sortie = maillage) : une piece triangulee entre z = 0 et l'epaisseur, a l'echelle
// du diametre (RS-5).
TEST(TEST_cgarchi_gothic_rose_wheel, extrusion_emits_one_triangulated_piece_at_scale)
{
    for (const char *head : kHeads)
    {
        GrammarParameters p = params(12, "rayon_sur_axe", head);
        p["sortie"] = "maillage";
        p["diametre"] = "9.6";
        p["epaisseur"] = "0.3";
        const RoseDerivation d = DeriveRose(p);
        ASSERT_EQ(errorCount(d.layers.report), 0u) << head << " : " << errors(d.layers.report);
        ASSERT_NE(d.mesh, nullptr) << head;
        ASSERT_GT(d.mesh->GetNFaces(), 0u) << head;
        for (unsigned f = 0; f < d.mesh->GetNFaces(); ++f)
            ASSERT_EQ(d.mesh->GetFaceNVertices(f), 3) << head;
        const std::vector<float> &v = d.mesh->GetVertices();
        float xMax = 0.0f, zMin = 1.0f, zMax = -1.0f;
        for (std::size_t i = 0; i + 2 < v.size(); i += 3)
        {
            xMax = std::fmax(xMax, std::fabs(v[i]));
            zMin = std::fmin(zMin, v[i + 2]);
            zMax = std::fmax(zMax, v[i + 2]);
        }
        EXPECT_NEAR(xMax, 4.8f, 1e-4f) << head;
        EXPECT_NEAR(zMin, 0.0f, 1e-6f) << head;
        EXPECT_NEAR(zMax, 0.3f, 1e-6f) << head;
        const RoseDerivation regionOnly = DeriveRose(params(12, "rayon_sur_axe", head));
        EXPECT_EQ(regionOnly.mesh, nullptr) << head;
    }
}

// R3 (c) : pierre et verre partitionnent le cadre accroche (QR-4).
TEST(TEST_cgarchi_gothic_rose_wheel, stone_and_glass_partition_the_snapped_frame)
{
    double worst = 0.0;
    for (int n : kCounts)
        for (const char *head : kHeads)
        {
            const RoseDerivation d = DeriveRose(params(n, "vide_sur_axe", head));
            ASSERT_EQ(errorCount(d.layers.report), 0u) << label(n, "vide_sur_axe", head);
            const double frame = Clipper2Lib::Area(Clipper2Lib::Union(Clipper2Lib::PathsD{path(d.layers.frame)},
                                                                      Clipper2Lib::FillRule::NonZero, kGothicClipperPrecision));
            const double sum = Clipper2Lib::Area(paths(d.layers.stone)) + Clipper2Lib::Area(paths(d.layers.glass));
            const double gap = std::fabs(sum - frame);
            EXPECT_LE(gap, 1e-6 * kDiskArea) << label(n, "vide_sur_axe", head);
            worst = std::fmax(worst, gap / kDiskArea);
        }
    std::printf("[ mesure  ] R3 (c) plus grand ecart relatif |A(pierre) + A(verre) - A(cadre accroche)| / A_D : %.3e\n", worst);
}

// RC-1 : a n = 12, le point (0 ; 100 (r_int + r_ext)) est dans un compartiment en vide_sur_axe,
// dans la pierre en rayon_sur_axe ; le premier compartiment est centre sur phi0.
TEST(TEST_cgarchi_gothic_rose_wheel, phase_puts_a_void_or_a_member_on_the_vertical_axis)
{
    const double y = 100.0 * ((0.1 + 0.019) + (0.5 - 0.019));   // oeil et membre par defaut
    for (const char *head : kHeads)
        for (const char *phase : kPhases)
        {
            const bool voidOnAxis = std::string(phase) == "vide_sur_axe";
            const std::string where = label(12, phase, head);
            const RoseDerivation d = DeriveRose(params(12, phase, head));
            ASSERT_EQ(errorCount(d.layers.report), 0u) << where << " : " << errors(d.layers.report);
            EXPECT_EQ(containingRings(fieldRings(d.layers), 0.0, y), voidOnAxis ? 1 : 0) << where;
            if (!voidOnAxis)
                EXPECT_EQ(containingRings(d.layers.stone, 0.0, y), 1) << where;
            const RoseField *first = nullptr;
            for (const RoseField &f : d.layers.fields)
                if (f.role == RoseFieldRole::Compartment)
                {
                    first = &f;
                    break;
                }
            ASSERT_NE(first, nullptr) << where;
            const Vector2d g = centroid(first->ring);
            const double phi0 = voidOnAxis ? 90.0 : 90.0 + 180.0 / 12;
            EXPECT_NEAR(std::atan2(g.y, g.x) * 180.0 / kPi, phi0, 1e-9) << where;
        }
}

// Lobes de la tete trilobee (C1), calque `champs` : chaque champ de compartiment est le secteur de
// la construction pose a son angle ; chaque sommet d'un lobe est sur le cercle du lobe a
// 1e-9 x diametre ; chaque lobe est tangent interieurement au cercle de tete du plein cintre,
// |d(c1, c2) - (R - r)| < 1e-9 x diametre sur les cercles de construction tournes.
TEST(TEST_cgarchi_gothic_rose_wheel, trefoil_lobes_lie_on_their_circles_and_touch_the_head_circle)
{
    const double tolerance = 1e-9 * rose::kCanonicalDiameter;
    double worstOnCircle = 0.0, worstTangency = 0.0;
    for (int n : kCounts)
        for (const char *phase : kPhases)
        {
            const RoseDerivation d = DeriveRose(params(n, phase, "trilobee"));
            const std::string where = label(n, phase, "trilobee");
            ASSERT_EQ(errorCount(d.layers.report), 0u) << where << " : " << errors(d.layers.report);
            ASSERT_EQ(d.layers.report.Count(GothicBuildWarning::FeatureDropped), 0u) << where;
            const double rInt = 200.0 * (0.1 + 0.019), rExt = 200.0 * (0.5 - 0.019), member = 200.0 * 0.019;
            const rose::RoseRing sector = rose::compartment(rose::Head::Trefoil, n, rInt, rExt, member);
            const rose::RoseCircle head = rose::roundHeadCircle(n, rInt, rExt, member);
            ASSERT_EQ(sector.arcs.size(), 4u) << where;
            const double phi0 = std::string(phase) == "vide_sur_axe" ? 90.0 : 90.0 + 180.0 / n;
            int k = 0;
            for (const RoseField &f : d.layers.fields)
            {
                if (f.role != RoseFieldRole::Compartment)
                    continue;
                const double axis = phi0 + 360.0 * k++ / n;
                const rose::RoseRing posed = rose::posed(sector, axis);
                ASSERT_EQ(f.ring.size(), posed.points.size()) << where;
                const double a = (axis - 90.0) * kPi / 180.0;
                const Vector2d c1(-std::sin(a) * head.center.y, std::cos(a) * head.center.y);
                for (std::size_t lobe = 0; lobe < 3; ++lobe)
                {
                    const rose::RoseArc &arc = posed.arcs[lobe];
                    for (std::size_t j = 0; j <= arc.segments; ++j)
                    {
                        const Vector2d &v = f.ring[(arc.first + j) % f.ring.size()];
                        worstOnCircle = std::fmax(worstOnCircle, std::fabs(std::hypot(v.x - arc.center.x, v.y - arc.center.y) - arc.radius));
                    }
                    const double gap = std::fabs(std::hypot(arc.center.x - c1.x, arc.center.y - c1.y) - (head.radius - arc.radius));
                    worstTangency = std::fmax(worstTangency, gap);
                }
            }
            EXPECT_EQ(k, n) << where;
        }
    EXPECT_LT(worstOnCircle, tolerance);
    EXPECT_LT(worstTangency, tolerance);
    std::printf("[ mesure  ] R1b (a) plus grand ecart d'un sommet de lobe a son cercle : %.3e ; (b) tangence : %.3e (seuil %.1e)\n",
                worstOnCircle, worstTangency, tolerance);
}

// R1b (d) : un lobe de rayon < membre / 2 fait retomber la tete sur le plein cintre, avec un
// FeatureDropped nomme `tete`. Cas : n = 12, oeil 0,1, membre 0,1 ; temoin : valeurs par defaut.
TEST(TEST_cgarchi_gothic_rose_wheel, too_narrow_compartment_drops_the_trefoil_for_a_round_head)
{
    GrammarParameters p = params(12, "vide_sur_axe", "trilobee");
    p["membre"] = "0.1";
    const RoseDerivation d = DeriveRose(p);
    EXPECT_EQ(errorCount(d.layers.report), 0u) << errors(d.layers.report);
    EXPECT_EQ(d.layers.report.Count(GothicBuildWarning::FeatureDropped), 1u);
    bool named = false;
    for (const GothicDiagnostic &e : d.layers.report.entries)
        named = named || (!e.error && e.parameter == "tete");
    EXPECT_TRUE(named);
    const rose::RoseRing round = rose::posed(rose::compartment(rose::Head::Round, 12, 40.0, 80.0, 20.0), 90.0);
    const rose::RoseCircle head = rose::roundHeadCircle(12, 40.0, 80.0, 20.0);
    EXPECT_LT(rose::kTrefoilLobeRatio * head.radius, 10.0);
    const RoseField *first = nullptr;
    for (const RoseField &f : d.layers.fields)
        if (f.role == RoseFieldRole::Compartment)
        {
            first = &f;
            break;
        }
    ASSERT_NE(first, nullptr);
    ASSERT_EQ(first->ring.size(), round.points.size());
    for (std::size_t i = 0; i < round.points.size(); ++i)
        EXPECT_LE(std::hypot(first->ring[i].x - round.points[i].x, first->ring[i].y - round.points[i].y),
                  1e-12 * rose::kCanonicalDiameter) << i;
    std::printf("[ mesure  ] R1b (d) n = 12, membre 0,1 : rayon de lobe %.3f, seuil membre / 2 = 10\n",
                rose::kTrefoilLobeRatio * head.radius);

    const RoseDerivation witness = DeriveRose(params(12, "vide_sur_axe", "trilobee"));
    EXPECT_EQ(witness.layers.report.Count(GothicBuildWarning::FeatureDropped), 0u);

    // Cas limite de la regle : lobe = membre / 2 garde, juste dessous abandonne.
    EXPECT_TRUE(rose::trefoilLobeFits(5.0, 10.0));
    EXPECT_FALSE(rose::trefoilLobeFits(std::nextafter(5.0, 0.0), 10.0));
}

// Cloture (FinishRoseDerivation), due par tout hote : rose.pierre absent -> ConstructionFailed ;
// pierre invalide extrudee -> MeshNotStrict, maillage garde.
TEST(TEST_cgarchi_gothic_rose_wheel, finishing_reports_a_missing_stone_and_an_invalid_extruded_stone)
{
    RoseDerivationContext none;
    EXPECT_FALSE(FinishRoseDerivation(none));
    EXPECT_EQ(none.report.Count(GothicBuildError::ConstructionFailed), 1u);

    RoseDerivationContext regionOnly;
    regionOnly.stoneDone = true;
    EXPECT_FALSE(FinishRoseDerivation(regionOnly));
    EXPECT_EQ(errorCount(regionOnly.report), 0u);

    RoseDerivationContext invalid;
    invalid.stoneDone = invalid.extrusionDone = true;
    invalid.report.Record(GothicBuildWarning::RegionInvalid);
    EXPECT_TRUE(FinishRoseDerivation(invalid));
    EXPECT_EQ(invalid.report.Count(GothicBuildError::MeshNotStrict), 1u);

    GrammarParameters p = params(12, "vide_sur_axe", "plein_cintre");
    p["membre"] = "0";
    p["sortie"] = "maillage";
    const RoseDerivation d = DeriveRose(memberFromZero(), p);
    ASSERT_GT(d.layers.report.Count(GothicBuildWarning::RegionInvalid), 0u);
    EXPECT_EQ(d.layers.report.Count(GothicBuildError::MeshNotStrict), 1u) << errors(d.layers.report);
    EXPECT_NE(d.mesh, nullptr);
}

// Refus nommes (RF-1, RF-4, RF-6, RF-7, RF-9), chacun sur une variante du texte embarque.
TEST(TEST_cgarchi_gothic_rose_wheel, stone_given_twice_is_a_named_primitive_refusal)
{
    const auto g = variant("    rose.pierre\n", "    rose.pierre\n    rose.pierre\n");
    try
    {
        std::any context;
        RoseDerivationContext layers;
        context = &layers;
        MeshSink sink;
        Derive(Instantiate(g, {}), sink, context);
        FAIL() << "rose.pierre repete admis";
    }
    catch (const GrammarError &e)
    {
        EXPECT_EQ(e.Category(), ErrorCategory::Primitive);
        EXPECT_EQ(e.Subject(), "rose.pierre");
        EXPECT_NE(std::string(e.what()).find("deja appele"), std::string::npos) << e.what();
    }
    const RoseDerivation d = DeriveRose(g, {});
    EXPECT_EQ(d.layers.report.Count(GothicBuildError::ConstructionFailed), 1u) << errors(d.layers.report);
}

TEST(TEST_cgarchi_gothic_rose_wheel, missing_stone_is_reported_as_construction_failed)
{
    const RoseDerivation d = DeriveRose(variant("    rose.pierre\n", ""), {});
    EXPECT_EQ(errorCount(d.layers.report), 1u) << errors(d.layers.report);
    EXPECT_EQ(d.layers.report.Count(GothicBuildError::ConstructionFailed), 1u);
    ASSERT_FALSE(d.layers.report.entries.empty());
    EXPECT_EQ(d.layers.report.entries.back().message, "rose.pierre absent");
}

TEST(TEST_cgarchi_gothic_rose_wheel, derivation_without_context_is_a_named_refusal)
{
    try
    {
        MeshSink sink;
        Derive(Instantiate(RoseWheelGrammar(), {}), sink);
        FAIL() << "derivation sans contexte admise";
    }
    catch (const GrammarError &e)
    {
        EXPECT_EQ(e.Category(), ErrorCategory::Primitive);
        EXPECT_EQ(e.Subject(), "rose.cadre");
        EXPECT_NE(std::string(e.what()).find("contexte RoseDerivationContext absent"), std::string::npos) << e.what();
    }
}

TEST(TEST_cgarchi_gothic_rose_wheel, placement_and_calls_after_the_stone_are_refused)
{
    const RoseDerivation placed = DeriveRose(variant("    Oeil\n", "    Oeil @ (1, 0, 0)\n"), {});
    EXPECT_EQ(placed.layers.report.Count(GothicBuildError::ConstructionFailed), 1u) << errors(placed.layers.report);
    EXPECT_NE(errors(placed.layers.report).find("placement non admis"), std::string::npos) << errors(placed.layers.report);

    const RoseDerivation late = DeriveRose(variant("    rose.pierre\n", "    rose.pierre\n    rose.pose(s) {\n        angle = 0 deg\n    }\n"), {});
    EXPECT_EQ(late.layers.report.Count(GothicBuildError::ConstructionFailed), 1u) << errors(late.layers.report);
    EXPECT_NE(errors(late.layers.report).find("rose.pose : appele apres rose.pierre"), std::string::npos) << errors(late.layers.report);
}

// Temps d'une derivation a n = 12 (DeriveRose) et de la meme construction appelee directement ;
// leur difference est le surcout de la grammaire. Lance a la demande.
TEST(TEST_cgarchi_gothic_rose_wheel, DISABLED_time_the_wheel_derivation)
{
    using clock = std::chrono::steady_clock;
    const int runs = 400;
    const GrammarParameters p = params(12, "vide_sur_axe", "plein_cintre");
    std::size_t sink = 0;
    for (int i = 0; i < 20; ++i)
        sink += DeriveRose(p).layers.stone.size();

    const auto t0 = clock::now();
    for (int i = 0; i < runs; ++i)
        sink += DeriveRose(p).layers.stone.size();
    const auto t1 = clock::now();
    for (int i = 0; i < runs; ++i)
    {
        GothicStoneInput input;
        input.frame = rose::circleRing(100.0, 12, 90.0).points;
        input.voids.push_back(rose::circleRing(20.0, 12, 90.0).points);
        const rose::RoseRing sector = rose::compartment(rose::Head::Round, 12, 23.8, 96.2, 3.8);
        for (int k = 0; k < 12; ++k)
            input.voids.push_back(rose::posed(sector, 90.0 + 360.0 * k / 12).points);
        const std::vector<GothicRing> stone = buildGothicStoneRegion(input);
        sink += ValidateContours(gothicRegionToContours(stone)).IsValid();
        Clipper2Lib::PathsD solid = paths(stone);
        sink += Clipper2Lib::Difference(Clipper2Lib::PathsD{path(input.frame)}, solid, Clipper2Lib::FillRule::NonZero,
                                        kGothicClipperPrecision).size();
    }
    const auto t2 = clock::now();
    const double derive = std::chrono::duration<double, std::micro>(t1 - t0).count() / runs;
    const double direct = std::chrono::duration<double, std::micro>(t2 - t1).count() / runs;
    std::printf("[ mesure  ] n = 12 : DeriveRose %.1f us, construction directe %.1f us, surcout %.1f us (%zu)\n", derive,
                direct, derive - direct, sink);
}

// Ecrit les calques des 20 cas (et de la tete trilobee si `tetes` la contient) dans le fichier
// nomme par ROSE_DUMP, a 17 chiffres : comparaison de deux constructions. Lance a la demande.
TEST(TEST_cgarchi_gothic_rose_wheel, DISABLED_dump_layers)
{
    const char *path = std::getenv("ROSE_DUMP");
    ASSERT_NE(path, nullptr) << "ROSE_DUMP non defini";
    const char *heads = std::getenv("ROSE_DUMP_HEADS");
    const std::string list = heads ? heads : "plein_cintre,brisee";
    FILE *f = std::fopen(path, "w");
    ASSERT_NE(f, nullptr);
    const auto ring = [f](const char *name, const GothicRing &r) {
        std::fprintf(f, "%s %zu\n", name, r.size());
        for (const Vector2d &p : r)
            std::fprintf(f, "%.17g %.17g\n", p.x, p.y);
    };
    std::size_t start = 0;
    while (start < list.size())
    {
        const std::size_t end = std::min(list.find(',', start), list.size());
        const std::string head = list.substr(start, end - start);
        start = end + 1;
        for (int n : kCounts)
            for (const char *phase : kPhases)
            {
                const RoseDerivation d = DeriveRose(params(n, phase, head.c_str()));
                std::fprintf(f, "case %s errors %zu calques %zu pierre %zu\n", label(n, phase, head.c_str()).c_str(),
                             errorCount(d.layers.report), d.layers.vertices.layers, d.layers.vertices.stone);
                ring("frame", d.layers.frame);
                for (const RoseField &fl : d.layers.fields)
                    ring("field", fl.ring);
                for (const GothicRing &r : d.layers.stone)
                    ring("stone", r);
                for (const GothicRing &r : d.layers.glass)
                    ring("glass", r);
            }
    }
    std::fclose(f);
}

// Balayage de `membre` par pas de grille (1/128 unite au diametre 200), domaine du parametre
// elargi a 0 : par pas, nombre de cas (3 tetes x 5 n x 2 phases) dont la region n'est pas valide
// avec 1 enveloppe et n + 1 trous, ou dont le rapport a une erreur. Lance a la demande.
TEST(TEST_cgarchi_gothic_rose_wheel, DISABLED_scan_member_minimum)
{
    const auto g = memberFromZero();
    const double step = 1.0 / 128.0 / rose::kCanonicalDiameter;
    int lastFailing = -1;
    for (int k = 0; k <= 64; ++k)
    {
        int failing = 0;
        std::string first;
        for (const char *head : {"plein_cintre", "brisee", "trilobee"})
            for (int n : kCounts)
                for (const char *phase : kPhases)
                {
                    GrammarParameters p = params(n, phase, head);
                    char v[32];
                    std::snprintf(v, sizeof v, "%.17g", k * step);
                    p["membre"] = v;
                    const RoseDerivation d = DeriveRose(g, p);
                    bool ok = errorCount(d.layers.report) == 0;
                    if (ok)
                    {
                        const ContourValidationReport check = ValidateContours(gothicRegionToContours(d.layers.stone));
                        std::size_t envelopes = 0, holes = 0;
                        for (int level : check.nestingLevel)
                        {
                            envelopes += level == 0;
                            holes += level == 1;
                        }
                        ok = check.IsValid() && envelopes == 1 && holes == static_cast<std::size_t>(n) + 1;
                    }
                    if (!ok && first.empty())
                        first = label(n, phase, head);
                    failing += !ok;
                }
        if (failing)
            lastFailing = k;
        if (failing || k % 8 == 0)
            std::printf("[ mesure  ] membre = %2d pas (%.3e) : %d cas sur 30 en defaut%s%s\n", k, k * step, failing,
                        first.empty() ? "" : ", dont ", first.c_str());
    }
    std::printf("[ mesure  ] plus grand pas en defaut : %d\n", lastFailing);
}
