#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <functional>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "clipper2/clipper.h"

#include <cgarchi/architecture_gothic_region.h>
#include <cgarchi/gothic_rose.h>
#include <cgarchi/shape_grammar_rose.h>
#include "../src/cgmesh/contour_validation.h"

using namespace cgarchi;                  // fichier de test de cgarchi seul
using namespace cgarchi::shape_grammar;

// ===========================================================================
//  Fond decale (F1) et ecoincons ajoures de rose-zones/v2 (lot R4-4)
// ===========================================================================
//
// Criteres R4-a, R4-b1, R4-b2 et R4-e du plan (src/cgarchi/docs/rose_r4_plan.md,
// par. 4) en F1, balayage de Dt-184, refus RF-13 a RF-16 et chute des
// ecoincons. Contrat : src/cgarchi/docs/rose_zones_contract.md, par. 4.3 et
// 4.4 ; geometrie : rose::offsetPair et rose::pairSpandrels (gothic_rose.h).
// Grille G : n_int dans {8, 12, 16}, n_ext = 2 n_int, tetes {plein_cintre,
// trilobee_piedroits}, les deux phases ; ecoincons ajoures puis aveugles.

namespace
{
    constexpr double kPi = 3.14159265358979323846;
    constexpr double kDiskArea = kPi * 100.0 * 100.0;   // A_D, disque canonique
    constexpr int kFinePrecision = 8;                    // grille de 2^-27 pour les Xor de mesure
    constexpr double kWidthTolerance = 1e-12 * rose::kCanonicalDiameter;

    const int kInnerCounts[] = {8, 12, 16};
    const char *const kHeads[] = {"plein_cintre", "trilobee_piedroits"};
    const char *const kPhases[] = {"vide_sur_axe", "rayon_sur_axe"};

    struct Case
    {
        int inner = 12;
        const char *head = "trilobee_piedroits";
        const char *phase = "vide_sur_axe";
        bool open = true;   // ecoincons ajoures
    };

    // Defauts de la grammaire en F1, puis G, ecoincons ajoures puis aveugles.
    std::vector<Case> grid()
    {
        std::vector<Case> cases;
        for (bool open : {true, false})
        {
            cases.push_back(Case {12, "trilobee_piedroits", "vide_sur_axe", open});
            for (int n : kInnerCounts)
                for (const char *head : kHeads)
                    for (const char *phase : kPhases)
                        cases.push_back(Case {n, head, phase, open});
        }
        return cases;
    }

    GrammarParameters params(const Case &c)
    {
        return {{"n_int", std::to_string(c.inner)},
                {"n_ext", std::to_string(2 * c.inner)},
                {"tete", c.head},
                {"phase", c.phase},
                {"fond", "decale"},
                {"ecoincons", c.open ? "ajoures" : "aveugles"}};
    }

    std::string label(const Case &c)
    {
        return "n_int = " + std::to_string(c.inner) + ", " + c.head + ", " + c.phase +
               (c.open ? ", ajoures" : ", aveugles");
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

    std::string diagnostics(const GothicBuildReport &r)
    {
        std::string s;
        for (const GothicDiagnostic &d : r.entries)
            s += std::string(d.error ? "[E '" : "[W '") + d.parameter + "' " + d.message + "] ";
        return s;
    }

    Clipper2Lib::PathsD paths(const std::vector<GothicRing> &rings)
    {
        Clipper2Lib::PathsD out;
        for (const GothicRing &r : rings)
        {
            Clipper2Lib::PathD p;
            for (const Vector2d &v : r)
                p.emplace_back(v.x, v.y);
            out.push_back(std::move(p));
        }
        return out;
    }

    // Rotation de reference, independante de rose::rotated.
    std::vector<GothicRing> turned(const std::vector<GothicRing> &rings, double degrees)
    {
        const double a = degrees * kPi / 180.0, c = std::cos(a), s = std::sin(a);
        std::vector<GothicRing> out;
        for (const GothicRing &r : rings)
        {
            GothicRing t;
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
            for (auto it = r.rbegin(); it != r.rend(); ++it)
                t.push_back(Vector2d(-it->x, it->y));
            out.push_back(std::move(t));
        }
        return out;
    }

    double xorArea(const std::vector<GothicRing> &a, const std::vector<GothicRing> &b)
    {
        const Clipper2Lib::PathsD x = Clipper2Lib::Xor(paths(a), paths(b), Clipper2Lib::FillRule::NonZero, kFinePrecision);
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

    // Anneaux des champs ; de niveau `level` seulement si level >= 0.
    std::vector<GothicRing> fieldRings(const RoseDerivationContext &c, int level = -1)
    {
        std::vector<GothicRing> out;
        for (const RoseField &f : c.fields)
            if (level < 0 || f.level == level)
                out.push_back(f.ring);
        return out;
    }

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

    std::size_t fieldsOfLevel(const RoseDerivationContext &c, int level)
    {
        std::size_t n = 0;
        for (const RoseField &f : c.fields)
            n += f.level == level;
        return n;
    }

    double segmentDistance(const Vector2d &p, const Vector2d &a, const Vector2d &b)
    {
        const double dx = b.x - a.x, dy = b.y - a.y, l2 = dx * dx + dy * dy;
        const double t = l2 > 0.0 ? std::clamp(((p.x - a.x) * dx + (p.y - a.y) * dy) / l2, 0.0, 1.0) : 0.0;
        return std::hypot(p.x - a.x - t * dx, p.y - a.y - t * dy);
    }

    double ringDistance(const Vector2d &p, const std::vector<Vector2d> &ring)
    {
        double best = std::numeric_limits<double>::infinity();
        for (std::size_t i = 0; i < ring.size(); ++i)
            best = std::fmin(best, segmentDistance(p, ring[i], ring[(i + 1) % ring.size()]));
        return best;
    }

    // Angle de `from` a `to` dans le sens direct, dans [0, 2 pi).
    double ccwTurn(double from, double to)
    {
        double d = std::fmod(to - from, 2.0 * kPi);
        return d < 0.0 ? d + 2.0 * kPi : d;
    }

    // Compartiment interieur des defauts de rose-zones/v2, unites canoniques :
    // n = 12, fond 20,4 (oeil et anneau), cle 53, membre 2,7.
    rose::CompartmentShape innerOfDefaults(const rose::HeadShape &head, int n = 12)
    {
        rose::CompartmentShape s;
        s.head = head;
        s.count = n;
        s.innerRadius = 20.4;
        s.outerRadius = 53.0;
        s.memberWidth = 2.7;
        return s;
    }

    rose::HeadShape jambs(double lobe = 0.35, double overlap = 1.06)
    {
        rose::HeadShape h;
        h.jambs = true;
        h.lobes.lobe = lobe;
        h.lobes.overlap = overlap;
        return h;
    }

    rose::HeadShape c2(rose::Head head)
    {
        rose::HeadShape h;
        h.head = head;
        return h;
    }

    constexpr double kOuterKey = 96.0;     // 0,5 - bord, bord = 0,02
    constexpr double kArcature = 5.1;      // 0,0255 Ø
    constexpr double kMember = 2.7;        // 0,0135 Ø

    std::string refusal(const std::function<void()> &f)
    {
        try
        {
            f();
        }
        catch (const std::invalid_argument &e)
        {
            return e.what();
        }
        return {};
    }

    const char *const kPairGrammar = R"(grammar essai-couple/v2
uses rose

param n int 3..24 = 12 "compartiments interieurs"
param m int 3..96 = 24 "compte de la paire"
param arcature real 0..0.2 = 0.0255 "arcature"
param cas enum { normal, couple_sur_paire, ecoincon_sur_compartiment } = normal "appel essaye"

axiom Rose

Rose --> {
    rose.cadre {
        diametre = 9.6 m
        compte = m 1
        phase = 90 deg
    }
    rose.compartiment("trilobee_piedroits") {
        compte = n 1
        rayon_interieur = 0.102 ratio
        rayon_exterieur = 0.265 ratio
        membre = 0.0135 ratio
        lobe = 0.35 ratio
        recouvrement = 1.06 ratio
    } -> si
    for k in 0 .. n - 1 : rose.pose(si) {
        angle = 90 + 360 * k / n deg
    }
    Suite
    rose.pierre
}

Suite : cas == "normal" --> {
    rose.couple(si, "trilobee_piedroits") {
        compte = m 1
        rayon_exterieur = 0.48 ratio
        arcature = arcature ratio
        membre = 0.0135 ratio
        lobe = 0.35 ratio
        recouvrement = 1.06 ratio
    } -> sp
    rose.ecoincon(sp) {
        rayon_exterieur = 0.48 ratio
        membre = 0.0135 ratio
    } -> e
    for k in 0 .. n - 1 : rose.pose(sp) {
        angle = 90 + 360 * k / n deg
    }
    for k in 0 .. n - 1 : rose.pose(e) {
        angle = 90 + 360 * k / n deg
    }
}

Suite : cas == "couple_sur_paire" --> {
    rose.couple(si, "trilobee_piedroits") {
        compte = m 1
        rayon_exterieur = 0.48 ratio
        arcature = arcature ratio
        membre = 0.0135 ratio
        lobe = 0.35 ratio
        recouvrement = 1.06 ratio
    } -> sp
    rose.couple(sp, "trilobee_piedroits") {
        compte = m 1
        rayon_exterieur = 0.48 ratio
        arcature = arcature ratio
        membre = 0.0135 ratio
        lobe = 0.35 ratio
        recouvrement = 1.06 ratio
    } -> sq
}

Suite : cas == "ecoincon_sur_compartiment" --> {
    rose.ecoincon(si) {
        rayon_exterieur = 0.48 ratio
        membre = 0.0135 ratio
    } -> e
}
)";

    // Motif du refus de terminal rendu par DeriveRose (ConstructionFailed, RC-6).
    std::string failure(const RoseDerivation &d)
    {
        for (const GothicDiagnostic &e : d.layers.report.entries)
            if (e.error && e.code == static_cast<int>(GothicBuildError::ConstructionFailed))
                return e.message;
        return "aucun ConstructionFailed : " + diagnostics(d.layers.report);
    }
} // namespace

// ---------------------------------------------------------------------------
// Geometrie : rose::offsetPair, rose::pairSpandrels
// ---------------------------------------------------------------------------

// R4-e : sur chaque arc du fond, concentrique a un arc de la tete interieure,
// rayon = rayon de cet arc + arcature (1e-12 Ø), et chaque sommet est a la
// distance arcature de cet arc, mesuree sur la normale (le pied tombe dans
// l'arc). Le redent du fond, ou la normale n'est pas definie, et l'onglet de
// l'arc brise (pied au-dela de la pointe) sont exclus de la mesure ; nulle part
// le fond n'est a moins de arcature du contour tessele de la tete interieure.
TEST(TEST_cgarchi_gothic_rose_offset, bottom_is_at_the_arcature_along_the_normal_of_the_inner_head)
{
    struct HeadCase
    {
        const char *name;
        rose::HeadShape head;
    };
    const HeadCase heads[] = {{"plein_cintre", c2(rose::Head::Round)},
                              {"brisee", c2(rose::Head::Pointed)},
                              {"trilobee", c2(rose::Head::Trefoil)},
                              {"piedroits 0,95", jambs(0.35, 0.95)},
                              {"piedroits 1", jambs(0.35, 1.0)},
                              {"piedroits 1,06", jambs(0.35, 1.06)},
                              {"piedroits 1,21", jambs(0.35, 1.21)}};
    std::size_t measured = 0, excluded = 0;
    double worst = 0.0, nearest = std::numeric_limits<double>::infinity();
    for (int n : kInnerCounts)
        for (const HeadCase &h : heads)
        {
            const std::string where = std::string(h.name) + ", n = " + std::to_string(n);
            const rose::CompartmentShape inner = innerOfDefaults(h.head, n);
            const rose::RoseRing innerRing = rose::compartment(inner);
            const rose::RoseSector pair = rose::offsetPair(inner, jambs(), 2 * n, kOuterKey, kMember, kArcature);
            ASSERT_EQ(pair.rings.size(), 2u) << where;
            std::size_t bottomArcs = 0;
            for (const rose::RoseRing &ring : pair.rings)
            {
                const std::size_t count = ring.points.size();
                for (const rose::RoseArc &a : ring.arcs)
                {
                    const rose::RoseArc *source = nullptr;
                    for (const rose::RoseArc &b : innerRing.arcs)
                        if (std::hypot(a.center.x - b.center.x, a.center.y - b.center.y) <= kWidthTolerance)
                            source = &b;
                    if (!source)
                        continue;
                    ++bottomArcs;
                    EXPECT_NEAR(a.radius, source->radius + kArcature, kWidthTolerance) << where;
                    const Vector2d &s0 = innerRing.points[source->first];
                    const Vector2d &s1 = innerRing.points[(source->first + source->segments) % innerRing.points.size()];
                    const double a0 = std::atan2(s0.y - source->center.y, s0.x - source->center.x);
                    const double span = ccwTurn(a0, std::atan2(s1.y - source->center.y, s1.x - source->center.x));
                    for (std::size_t k = 0; k <= a.segments; ++k)
                    {
                        const Vector2d &p = ring.points[(a.first + k) % count];
                        const double at = ccwTurn(a0, std::atan2(p.y - source->center.y, p.x - source->center.x));
                        if (at > span)
                        {
                            ++excluded;
                            continue;
                        }
                        const double width = std::hypot(p.x - source->center.x, p.y - source->center.y) - source->radius;
                        EXPECT_NEAR(width, kArcature, kWidthTolerance) << where << ", sommet " << (a.first + k) % count;
                        worst = std::fmax(worst, std::fabs(width - kArcature));
                        ++measured;
                    }
                }
                for (const Vector2d &p : ring.points)
                    if (std::hypot(p.x, p.y) < 70.0)
                        nearest = std::fmin(nearest, ringDistance(p, innerRing.points));
            }
            EXPECT_GE(bottomArcs, 2u) << where;
        }
    std::printf("[ mesure  ] R4-e : %zu sommets mesures, ecart max a arcature %.3e (seuil %.3e) ; %zu exclus (onglet) ;"
                " plus petite distance fond - tete tessellee %.12f\n",
                measured, worst, kWidthTolerance, excluded, nearest);
    EXPECT_GE(measured, 100u);
    EXPECT_GE(nearest, kArcature - kWidthTolerance);
}

// Paire des defauts : deux anneaux, miroirs l'un de l'autre par rapport a +Y ;
// coins du fond sur les flancs ; fond de 53,448 a 58,012 (forme close, plan
// R4, journal par. 2) ; chaque compartiment n'est pas symetrique par rapport
// a son propre axe (D_{n_int}, contrat par. 4.3).
TEST(TEST_cgarchi_gothic_rose_offset, pair_of_the_defaults_is_mirrored_and_its_bottom_spans_the_predicted_radii)
{
    const rose::CompartmentShape inner = innerOfDefaults(jambs());
    const rose::RoseSector pair = rose::offsetPair(inner, jambs(), 24, kOuterKey, kMember, kArcature);
    ASSERT_EQ(pair.rings.size(), 2u);
    const std::vector<GothicRing> right {pair.rings[0].points}, left {pair.rings[1].points};
    EXPECT_LT(xorArea(right, mirrored(left)), 1e-9);
    double lo = 1e300, hi = 0.0;
    for (const Vector2d &p : pair.rings[0].points)
        if (std::hypot(p.x, p.y) < 70.0)
        {
            lo = std::fmin(lo, std::hypot(p.x, p.y));
            hi = std::fmax(hi, std::hypot(p.x, p.y));
        }
    std::printf("[ mesure  ] fond F1 des defauts : %.6f .. %.6f (prevu 53,448 .. 58,012) ; sommets %zu, arcs %zu\n", lo, hi,
                pair.rings[0].points.size(), pair.rings[0].arcs.size());
    EXPECT_NEAR(lo, 53.448, 1e-3);
    EXPECT_NEAR(hi, 58.012, 1e-3);
    const std::vector<GothicRing> own = turned(right, 7.5);
    EXPECT_GT(xorArea(own, mirrored(own)), 1.0);
}

// Ecoincons des defauts : deux anneaux, sur l'axe puis a +15 deg, chacun
// symetrique par rapport a son axe ; sommet bas sur l'axe a 92,659 (forme
// close) ; 17 sommets prevus.
TEST(TEST_cgarchi_gothic_rose_offset, spandrels_of_the_defaults_are_symmetric_on_their_column_axis)
{
    const rose::RoseSector s = rose::pairSpandrels(jambs(), 24, kOuterKey, kMember, kOuterKey, kMember);
    ASSERT_EQ(s.rings.size(), 2u);
    const std::vector<GothicRing> onAxis {s.rings[0].points};
    EXPECT_LT(xorArea(onAxis, mirrored(onAxis)), 1e-9);
    EXPECT_LT(xorArea(turned(onAxis, 15.0), {s.rings[1].points}), 1e-9);
    double low = 1e300;
    for (const Vector2d &p : s.rings[0].points)
        low = std::fmin(low, std::hypot(p.x, p.y));
    std::printf("[ mesure  ] ecoincon des defauts : bas %.6f (prevu 92,659), %zu sommets (prevu 17)\n", low,
                s.rings[0].points.size());
    EXPECT_NEAR(s.rings[0].points.front().x, 0.0, 1e-12);
    EXPECT_NEAR(low, 92.659, 1e-3);
    for (const Vector2d &p : s.rings[0].points)
        EXPECT_LE(std::hypot(p.x, p.y), kOuterKey + 1e-9);
}

// Refus nommes et chute de la geometrie F1.
TEST(TEST_cgarchi_gothic_rose_offset, offset_refusals_are_named)
{
    const rose::CompartmentShape inner = innerOfDefaults(jambs());
    const auto pair = [&](int count, double key, double member, double arcature) {
        return refusal([&] { rose::offsetPair(inner, jambs(), count, key, member, arcature); });
    };
    EXPECT_NE(pair(25, kOuterKey, kMember, kArcature).find("compte exterieur 25 different de 2 x compte interieur (12)"),
              std::string::npos);
    EXPECT_NE(pair(24, kOuterKey, kMember, 0.0).find("arcature <= 0"), std::string::npos);
    EXPECT_NE(pair(24, kOuterKey, kMember, std::nan("")).find("arcature"), std::string::npos);
    EXPECT_NE(pair(24, kOuterKey, 3.0, kArcature).find("membre de la paire different"), std::string::npos);
    // RF-15 : fond au niveau des tetes exterieures.
    EXPECT_NE(pair(24, kOuterKey, kMember, 40.0).find("arcature : fond decale au niveau des tetes exterieures"),
              std::string::npos)
        << pair(24, kOuterKey, kMember, 40.0);
    // Refus du compartiment interieur, propages.
    rose::CompartmentShape bad = inner;
    bad.count = 2;
    EXPECT_NE(refusal([&] { rose::offsetPair(bad, jambs(), 4, kOuterKey, kMember, kArcature); }).find("compte < 3"),
              std::string::npos);

    const auto spandrels = [&](double radius, double member) {
        return refusal([&] { rose::pairSpandrels(jambs(), 24, kOuterKey, kMember, radius, member); });
    };
    EXPECT_NE(spandrels(kOuterKey, kMember / 2.0).find("membre de l'ecoincon <= membre / 2"), std::string::npos);
    EXPECT_NE(spandrels(0.0, kMember).find("rayon_exterieur de l'ecoincon <= 0"), std::string::npos);
    EXPECT_NE(spandrels(99.5, kMember).find("n'atteint pas le cercle"), std::string::npos) << spandrels(99.5, kMember);
    // Tetes dilatees qui se rejoignent au-dela du cercle : aucun anneau.
    EXPECT_TRUE(rose::pairSpandrels(jambs(), 24, kOuterKey, kMember, 90.0, kMember).rings.empty());
}

// ---------------------------------------------------------------------------
// rose-zones/v2, fond = decale
// ---------------------------------------------------------------------------

// R4-a en F1 : pierre accrochee valide, une enveloppe ; trous 1 + n_int
// + 2 n_ext avec les ecoincons ajoures, 1 + n_int + n_ext aveugles ; sur les
// defauts et G.
TEST(TEST_cgarchi_gothic_rose_offset, stone_region_is_valid_with_one_hole_per_field)
{
    for (const Case &c : grid())
    {
        const RoseDerivation d = derive(params(c));
        const std::string where = label(c);
        ASSERT_EQ(errorCount(d.layers.report), 0u) << where << " : " << diagnostics(d.layers.report);
        EXPECT_EQ(d.layers.report.Count(GothicBuildWarning::RegionInvalid), 0u) << where;
        EXPECT_EQ(d.layers.report.Count(GothicBuildWarning::FeatureDropped), 0u) << where;
        const Topology t = topology(d.layers.stone);
        const std::size_t n = static_cast<std::size_t>(c.inner);
        const std::size_t holes = 1u + n + 2u * n + (c.open ? 2u * n : 0u);
        EXPECT_TRUE(t.valid) << where;
        EXPECT_EQ(t.envelopes, 1u) << where;
        EXPECT_EQ(t.holes, holes) << where;
        EXPECT_EQ(t.rings, holes + 1u) << where;
    }
}

// Niveaux et roles en F1 : 0 oeil, 1 et 2 compartiments, 3 ecoincons (role
// Spandrel), n_ext ecoincons si ajoures.
TEST(TEST_cgarchi_gothic_rose_offset, fields_carry_their_zone_level_and_role)
{
    for (const Case &c : grid())
    {
        const RoseDerivation d = derive(params(c));
        const std::string where = label(c);
        ASSERT_EQ(errorCount(d.layers.report), 0u) << where << " : " << diagnostics(d.layers.report);
        for (const RoseField &f : d.layers.fields)
        {
            ASSERT_GE(f.level, 0) << where;
            ASSERT_LE(f.level, 3) << where;
            const RoseFieldRole role =
                f.level == 0 ? RoseFieldRole::Eye : f.level == 3 ? RoseFieldRole::Spandrel : RoseFieldRole::Compartment;
            EXPECT_EQ(f.role, role) << where;
        }
        const std::size_t n = static_cast<std::size_t>(c.inner);
        EXPECT_EQ(fieldsOfLevel(d.layers, 0), 1u) << where;
        EXPECT_EQ(fieldsOfLevel(d.layers, 1), n) << where;
        EXPECT_EQ(fieldsOfLevel(d.layers, 2), 2u * n) << where;
        EXPECT_EQ(fieldsOfLevel(d.layers, 3), c.open ? 2u * n : 0u) << where;
    }
}

// R4-b1 en F1 : reunion des champs invariante par la rotation de 360 / n_int
// et par la reflexion d'axe vertical. La rotation de 360 / n_ext n'est pas une
// symetrie de F1 (contrat par. 4.3) : mesuree sur les seuls champs de niveau 2
// (la zone interieure, de n_int compartiments, ne l'admet sous aucun fond),
// au-dessus du seuil. Temoin F0 (fond = arc) : la meme mesure y est sous le
// seuil, niveau 2 en D_{n_ext}.
TEST(TEST_cgarchi_gothic_rose_offset, field_layer_is_invariant_by_the_inner_rotation_and_the_mirror_only)
{
    double worstRotation = 0.0, worstMirror = 0.0, leastOuter = 1e300, worstOuterF0 = 0.0;
    for (const Case &c : grid())
    {
        const RoseDerivation d = derive(params(c));
        ASSERT_EQ(errorCount(d.layers.report), 0u) << label(c) << " : " << diagnostics(d.layers.report);
        const std::vector<GothicRing> u = fieldRings(d.layers);
        const double rotation = xorArea(u, turned(u, 360.0 / c.inner));
        const double mirror = xorArea(u, mirrored(u));
        const std::vector<GothicRing> u2 = fieldRings(d.layers, 2);
        ASSERT_EQ(u2.size(), static_cast<std::size_t>(2 * c.inner)) << label(c);
        const double outer = xorArea(u2, turned(u2, 360.0 / (2 * c.inner)));
        EXPECT_LT(rotation, 1e-6 * kDiskArea) << label(c);
        EXPECT_LT(mirror, 1e-6 * kDiskArea) << label(c);
        EXPECT_GT(outer, 1e-6 * kDiskArea) << label(c);
        worstRotation = std::fmax(worstRotation, rotation);
        worstMirror = std::fmax(worstMirror, mirror);
        leastOuter = std::fmin(leastOuter, outer);

        if (!c.open)
            continue;
        GrammarParameters f0 = params(c);
        f0["fond"] = "arc";
        f0["ecoincons"] = "aveugles";
        const RoseDerivation w = derive(f0);
        ASSERT_EQ(errorCount(w.layers.report), 0u) << label(c) << ", F0 : " << diagnostics(w.layers.report);
        const std::vector<GothicRing> w2 = fieldRings(w.layers, 2);
        ASSERT_EQ(w2.size(), static_cast<std::size_t>(2 * c.inner)) << label(c) << ", F0";
        const double outerF0 = xorArea(w2, turned(w2, 360.0 / (2 * c.inner)));
        EXPECT_LT(outerF0, 1e-6 * kDiskArea) << label(c) << ", F0";
        worstOuterF0 = std::fmax(worstOuterF0, outerF0);
    }
    std::printf("[ mesure  ] R4-b1 F1, plus grande aire de Xor : rotation %.3e, miroir %.3e ; rotation de 360 / n_ext,"
                " niveau 2 : plus petite %.3e en F1, plus grande %.3e en F0 (seuil %.3e)\n",
                worstRotation, worstMirror, leastOuter, worstOuterF0, 1e-6 * kDiskArea);
}

// R4-b2 en F1 : pierre accrochee, ecart a sa rotation de 360 / n_int et a son
// miroir borne par perimetre x pas de grille (1/128).
TEST(TEST_cgarchi_gothic_rose_offset, stone_region_differs_from_its_inner_rotation_and_mirror_by_at_most_one_grid_step_per_length)
{
    double worstRotation = 0.0, worstMirror = 0.0;
    for (const Case &c : grid())
    {
        const RoseDerivation d = derive(params(c));
        ASSERT_EQ(errorCount(d.layers.report), 0u) << label(c) << " : " << diagnostics(d.layers.report);
        const double bound = perimeter(d.layers.stone) / 128.0;
        const double rotation = xorArea(d.layers.stone, turned(d.layers.stone, 360.0 / c.inner));
        const double mirror = xorArea(d.layers.stone, mirrored(d.layers.stone));
        EXPECT_LE(rotation, bound) << label(c);
        EXPECT_LE(mirror, bound) << label(c);
        worstRotation = std::fmax(worstRotation, rotation / bound);
        worstMirror = std::fmax(worstMirror, mirror / bound);
    }
    std::printf("[ mesure  ] R4-b2 F1, plus grand rapport aire de Xor / (perimetre / 128) : rotation %.3f, miroir %.3f\n",
                worstRotation, worstMirror);
}

// Dt-184 : balayage du domaine sur DeriveRose (RoseZonesGrammar ()) en F1,
// ecoincons ajoures. C1-P : n_int x recouvrement x lobe x arcature x
// colonnette ; tetes C2 : n_int x arcature x colonnette. Un cas admis (sans
// erreur) a une pierre valide, une enveloppe, un trou par champ ; un cas refuse
// l'est par une erreur nommee. Comptes d'admis, de refus, de chutes et de
// gardes figes.
TEST(TEST_cgarchi_gothic_rose_offset, domain_sweep_admits_no_invalid_stone)
{
    std::vector<GrammarParameters> cases;
    for (int n : kInnerCounts)
        for (const char *arcature : {"0.02", "0.0255", "0.031"})
            for (const char *column : {"0.011", "0.0135", "0.016"})
            {
                const GrammarParameters base {{"n_int", std::to_string(n)}, {"n_ext", std::to_string(2 * n)},
                                              {"fond", "decale"},           {"ecoincons", "ajoures"},
                                              {"arcature", arcature},       {"colonnette", column}};
                for (const char *kappa : {"0.95", "1", "1.06", "1.21"})
                    for (const char *lobe : {"0.33", "0.35", "0.4"})
                    {
                        GrammarParameters p = base;
                        p["recouvrement"] = kappa;
                        p["lobe"] = lobe;
                        cases.push_back(p);
                    }
                for (const char *head : {"plein_cintre", "brisee", "trilobee"})
                {
                    GrammarParameters p = base;
                    p["tete"] = head;
                    cases.push_back(p);
                }
            }
    std::size_t admitted = 0, refused = 0, dropped = 0, guarded = 0;
    for (const GrammarParameters &p : cases)
    {
        std::string where;
        for (const auto &[k, v] : p)
            where += k + "=" + v + " ";
        const RoseDerivation d = derive(p);
        if (errorCount(d.layers.report) > 0)
        {
            ++refused;
            ASSERT_FALSE(d.layers.report.entries.empty()) << where;
            continue;
        }
        ++admitted;
        dropped += d.layers.report.Count(GothicBuildWarning::FeatureDropped) > 0;
        guarded += d.layers.report.Count(GothicBuildWarning::MorphologicalGuard) > 0;
        EXPECT_EQ(d.layers.report.Count(GothicBuildWarning::RegionInvalid), 0u) << where;
        const Topology t = topology(d.layers.stone);
        EXPECT_TRUE(t.valid) << where;
        EXPECT_EQ(t.envelopes, 1u) << where;
        EXPECT_EQ(t.holes, d.layers.fields.size()) << where << diagnostics(d.layers.report);
    }
    std::printf("[ mesure  ] Dt-184 : %zu cas, %zu admis (%zu avec chute, %zu avec garde), %zu refuses\n", cases.size(),
                admitted, dropped, guarded, refused);
    // Comptes figes (MSVC Release, journal par. 1.25) : un cas qui change de
    // statut est un changement de comportement du domaine.
    EXPECT_EQ(cases.size(), 405u);
    EXPECT_EQ(admitted, 351u);
    EXPECT_EQ(refused, 54u);
    EXPECT_EQ(dropped, 6u);
    EXPECT_EQ(guarded, 0u);
}

// Chute des ecoincons : colonnettes de 0,03 Ø (6 unites) ; les tetes dilatees
// se rejoignent au-dela de r_cle : aucun champ de niveau 3, FeatureDropped
// nomme `ecoincons`, pierre a 1 + n_int + n_ext trous.
TEST(TEST_cgarchi_gothic_rose_offset, spandrels_whose_heads_meet_beyond_the_key_circle_are_dropped)
{
    const RoseDerivation d = derive({{"fond", "decale"}, {"ecoincons", "ajoures"}, {"colonnette", "0.03"}});
    ASSERT_EQ(errorCount(d.layers.report), 0u) << diagnostics(d.layers.report);
    ASSERT_EQ(d.layers.report.Count(GothicBuildWarning::FeatureDropped), 1u) << diagnostics(d.layers.report);
    for (const GothicDiagnostic &e : d.layers.report.entries)
        if (!e.error)
        {
            EXPECT_EQ(e.parameter, "ecoincons");
            EXPECT_NE(e.message.find("ecoincons ajoures abandonnes"), std::string::npos) << e.message;
        }
    EXPECT_EQ(fieldsOfLevel(d.layers, 3), 0u);
    const Topology t = topology(d.layers.stone);
    EXPECT_TRUE(t.valid);
    EXPECT_EQ(t.holes, 37u);
}

// RF-13 a RF-16 sur une grammaire d'essai sans oeil ; l'appel normal derive une
// pierre a 12 + 24 + 24 trous (compartiments, paires, ecoincons).
TEST(TEST_cgarchi_gothic_rose_offset, pair_and_spandrel_refusals_are_named)
{
    const std::shared_ptr<const GrammarTree> g = LoadRoseGrammar(kPairGrammar, "test:couple");
    const RoseDerivation normal = DeriveRose(g, {});
    ASSERT_EQ(errorCount(normal.layers.report), 0u) << diagnostics(normal.layers.report);
    const Topology t = topology(normal.layers.stone);
    EXPECT_TRUE(t.valid);
    EXPECT_EQ(t.holes, 60u);

    struct Refusal
    {
        GrammarParameters parameters;
        std::string motif;
    };
    const Refusal refusals[] = {
        {{{"m", "25"}}, "rose.couple : compte = 25 different de 2 x compte du compartiment interieur (12)"},
        {{{"cas", "couple_sur_paire"}}, "rose.couple : si : secteur qui n'est pas un compartiment"},
        {{{"arcature", "0.2"}}, "rose.couple : rose : arcature : fond decale au niveau des tetes exterieures"},
        {{{"cas", "ecoincon_sur_compartiment"}}, "rose.ecoincon : sp : secteur qui n'est pas une paire"},
    };
    for (const Refusal &r : refusals)
    {
        const RoseDerivation d = DeriveRose(g, r.parameters);
        EXPECT_EQ(errorCount(d.layers.report), 1u) << r.motif << " : " << diagnostics(d.layers.report);
        EXPECT_NE(failure(d).find(r.motif), std::string::npos) << "attendu : " << r.motif << "\nlu : " << failure(d);
        EXPECT_FALSE(d.layers.stoneDone) << r.motif;
    }
}

// Chute des ecoincons moins hauts que l'ouverture de la garde de rose.pierre
// (0,04 unite) : n_int = 16, colonnettes de 0,016 Ø. lobe = 0,33 : hauteur
// 0,011, sous la grille, abandonnes ; la pierre garde un trou par champ.
// lobe = 0,3305 : hauteur 0,050, gardes.
TEST(TEST_cgarchi_gothic_rose_offset, spandrels_lower_than_the_guard_opening_are_dropped)
{
    const GrammarParameters base {{"n_int", "16"}, {"n_ext", "32"}, {"fond", "decale"}, {"ecoincons", "ajoures"},
                                  {"colonnette", "0.016"}};
    GrammarParameters low = base, kept = base;
    low["lobe"] = "0.33";
    kept["lobe"] = "0.3305";

    const RoseDerivation d = derive(low);
    ASSERT_EQ(errorCount(d.layers.report), 0u) << diagnostics(d.layers.report);
    ASSERT_EQ(d.layers.report.Count(GothicBuildWarning::FeatureDropped), 1u) << diagnostics(d.layers.report);
    for (const GothicDiagnostic &e : d.layers.report.entries)
        if (!e.error)
        {
            EXPECT_EQ(e.parameter, "ecoincons");
            EXPECT_NE(e.message.find("ecoincons ajoures abandonnes : hauteur 0.0106"), std::string::npos) << e.message;
        }
    EXPECT_EQ(fieldsOfLevel(d.layers, 3), 0u);
    EXPECT_EQ(topology(d.layers.stone).holes, d.layers.fields.size());

    const RoseDerivation k = derive(kept);
    ASSERT_EQ(errorCount(k.layers.report), 0u) << diagnostics(k.layers.report);
    EXPECT_EQ(k.layers.report.Count(GothicBuildWarning::FeatureDropped), 0u) << diagnostics(k.layers.report);
    EXPECT_EQ(fieldsOfLevel(k.layers, 3), 32u);
    EXPECT_EQ(topology(k.layers.stone).holes, k.layers.fields.size());
}

// Ecoincons dont les tetes dilatees se rejoignent sur le cercle rayon_exterieur,
// a rose::kOffsetTolerance pres : la tete dilatee n'a, de V au cercle, aucune
// piece plus longue que kOffsetTolerance. Vide vide : aucun anneau, sans
// refus ; dans la grammaire, chute nommee `ecoincons`, pierre a 1 + n_int
// + n_ext trous. Deux colonnettes ou V tombe a moins de kOffsetTolerance sous
// le cercle (bissection sur la colonnette, plein cintre et arc brise).
TEST(TEST_cgarchi_gothic_rose_offset, spandrels_whose_heads_meet_on_the_key_circle_are_dropped)
{
    struct EdgeCase
    {
        int inner;
        const char *name;
        rose::Head head;
        const char *column;
    };
    const EdgeCase cases[] = {{12, "plein_cintre", rose::Head::Round, "0.03126483189867575"},
                              {8, "brisee", rose::Head::Pointed, "0.06418997433368351"}};
    for (const EdgeCase &e : cases)
    {
        const std::string where = std::string(e.name) + ", n_int = " + std::to_string(e.inner);
        const double member = std::stod(e.column) * rose::kCanonicalDiameter;
        rose::RoseSector s;
        EXPECT_NO_THROW(s = rose::pairSpandrels(c2(e.head), 2 * e.inner, kOuterKey, member, kOuterKey, member)) << where;
        EXPECT_TRUE(s.rings.empty()) << where;

        const RoseDerivation d = derive({{"n_int", std::to_string(e.inner)},
                                         {"n_ext", std::to_string(2 * e.inner)},
                                         {"tete", e.name},
                                         {"fond", "decale"},
                                         {"ecoincons", "ajoures"},
                                         {"colonnette", e.column}});
        ASSERT_EQ(errorCount(d.layers.report), 0u) << where << " : " << diagnostics(d.layers.report);
        ASSERT_EQ(d.layers.report.Count(GothicBuildWarning::FeatureDropped), 1u) << where << " : "
                                                                                 << diagnostics(d.layers.report);
        for (const GothicDiagnostic &g : d.layers.report.entries)
            if (!g.error)
            {
                EXPECT_EQ(g.parameter, "ecoincons") << where;
                EXPECT_NE(g.message.find("ecoincons ajoures abandonnes"), std::string::npos) << where << " : " << g.message;
            }
        EXPECT_EQ(fieldsOfLevel(d.layers, 3), 0u) << where;
        const Topology t = topology(d.layers.stone);
        EXPECT_TRUE(t.valid) << where;
        EXPECT_EQ(t.envelopes, 1u) << where;
        EXPECT_EQ(t.holes, static_cast<std::size_t>(1 + 3 * e.inner)) << where;
    }
}

namespace
{
    // Element de la tete C1-P exacte : arc (centre, rayon, de a a b dans le sens
    // direct) ou segment [a, b] ; c13 pour un segment de raccord.
    struct HeadElement
    {
        bool arc = false;
        bool c13 = false;
        Vector2d center;
        double radius = 0.0;
        Vector2d a, b;
    };

    double elementDistance(const HeadElement &e, const Vector2d &p)
    {
        if (!e.arc)
            return segmentDistance(p, e.a, e.b);
        const double a0 = std::atan2(e.a.y - e.center.y, e.a.x - e.center.x);
        const double span = ccwTurn(a0, std::atan2(e.b.y - e.center.y, e.b.x - e.center.x));
        const double at = ccwTurn(a0, std::atan2(p.y - e.center.y, p.x - e.center.x));
        if (at <= span)
            return std::fabs(std::hypot(p.x - e.center.x, p.y - e.center.y) - e.radius);
        return std::fmin(std::hypot(p.x - e.a.x, p.y - e.a.y), std::hypot(p.x - e.b.x, p.y - e.b.y));
    }

    // Tete C1-P sans fond d'une couronne de n, cle a key, membre m, dans le
    // repere de son axe (+Y), par la forme close de gothic_rose.h
    // (jambTrefoilHead) et le raccord C13 a kappa > 1 : flanc sous T+, lobe
    // lateral de T+ au point de contact de la tangente menee du milieu M des
    // centres, segments C13 par M, lobe de tete, puis le miroir.
    std::vector<HeadElement> jambHeadElements(int n, double key, double m, double rho, double kappa)
    {
        const double alpha = kPi / n, t = std::tan(alpha), c = std::cos(alpha), s = std::sin(alpha);
        const double k = m / (2.0 * c);
        const double big = std::sqrt((2.0 * kappa * rho) * (2.0 * kappa * rho) - (1.0 - rho / c) * (1.0 - rho / c)) + rho;
        const double yn = (key + big * k) / (1.0 + big * t);
        const double w = yn * t - k, r = rho * w;
        const Vector2d lat(w - r / c, yn), top(0.0, key - r);
        const double d = std::hypot(top.x - lat.x, top.y - lat.y);
        const Vector2d u((top.x - lat.x) / d, (top.y - lat.y) / d), out(u.y, -u.x);
        const double along = 1.0 / kappa, across = std::sqrt(kappa * kappa - 1.0) / kappa;
        const Vector2d lateralEnd(lat.x + r * (along * u.x + across * out.x), lat.y + r * (along * u.y + across * out.y));
        const Vector2d topStart(top.x + r * (-along * u.x + across * out.x), top.y + r * (-along * u.y + across * out.y));
        const Vector2d middle((lat.x + top.x) / 2.0, (lat.y + top.y) / 2.0);
        const Vector2d tangency(lat.x + r * c, lat.y - r * s);
        const Vector2d flankLow((yn / 2.0) * t - k, yn / 2.0);

        HeadElement flank, lateral, c13a, c13b, head;
        flank.a = flankLow;
        flank.b = tangency;
        lateral.arc = true;
        lateral.center = lat;
        lateral.radius = r;
        lateral.a = tangency;
        lateral.b = lateralEnd;
        c13a.c13 = c13b.c13 = true;
        c13a.a = lateralEnd;
        c13a.b = middle;
        c13b.a = middle;
        c13b.b = topStart;
        head.arc = true;
        head.center = top;
        head.radius = r;
        head.a = topStart;
        head.b = Vector2d(-topStart.x, topStart.y);
        std::vector<HeadElement> out2 {flank, lateral, c13a, c13b, head};
        const auto mirror = [](const Vector2d &p) { return Vector2d(-p.x, p.y); };
        for (const HeadElement &e : {flank, lateral, c13a, c13b})
        {
            HeadElement f = e;
            f.center = mirror(e.center);
            f.a = mirror(e.b);   // sens direct conserve
            f.b = mirror(e.a);
            out2.push_back(f);
        }
        return out2;
    }
} // namespace

// Decalage des segments C13 (C16) sur un ecoincon : n_int = 8, C1-P a
// kappa = 1,21, colonnettes de 0,011 Ø, cas du balayage de Dt-184 dont la tete
// dilatee garde des segments C13 decales. Geometrie : chaque sommet de
// l'ecoincon hors du cercle est a la distance membre de la tete C1-P exacte
// la plus proche (forme close independante, 1e-12 Ø), et au moins un sommet a
// pour element le plus proche un segment C13. Grammaire : aucune chute, trous
// 1 + n_int + 2 n_ext.
TEST(TEST_cgarchi_gothic_rose_offset, spandrel_on_c13_joints_is_at_the_member_width_of_the_outer_heads)
{
    const int inner = 8, outer = 16;
    const double rho = 0.35, kappa = 1.21;
    const double member = 0.011 * rose::kCanonicalDiameter;
    const rose::RoseSector s = rose::pairSpandrels(jambs(rho, kappa), outer, kOuterKey, member, kOuterKey, member);
    ASSERT_EQ(s.rings.size(), 2u);

    const std::vector<HeadElement> elements = jambHeadElements(outer, kOuterKey, member, rho, kappa);
    std::size_t measured = 0, nearestC13 = 0;
    double worst = 0.0;
    for (const Vector2d &p : s.rings[0].points)
    {
        if (std::fabs(std::hypot(p.x, p.y) - kOuterKey) <= kWidthTolerance)
            continue;
        double best = std::numeric_limits<double>::infinity(), bestArc = best, bestC13 = best;
        for (int j = 0; j < outer; ++j)
        {
            // Tete d'axe 90 + 180 / outer + 360 j / outer degres, portee sur +Y.
            const double rot = -(180.0 / outer + 360.0 * j / outer) * kPi / 180.0;
            const Vector2d q(std::cos(rot) * p.x - std::sin(rot) * p.y, std::sin(rot) * p.x + std::cos(rot) * p.y);
            for (const HeadElement &e : elements)
            {
                const double dist = elementDistance(e, q);
                best = std::fmin(best, dist);
                if (e.c13)
                    bestC13 = std::fmin(bestC13, dist);
                else
                    bestArc = std::fmin(bestArc, dist);
            }
        }
        EXPECT_NEAR(best, member, kWidthTolerance) << "sommet (" << p.x << ", " << p.y << ")";
        worst = std::fmax(worst, std::fabs(best - member));
        nearestC13 += bestC13 < bestArc - kWidthTolerance;
        ++measured;
    }
    std::printf("[ mesure  ] ecoincon C13 (n_int = 8, kappa = 1,21, colonnette 0,011) : %zu sommets mesures, ecart max a"
                " membre %.3e (seuil %.3e) ; %zu sommets au plus pres d'un segment C13\n",
                measured, worst, kWidthTolerance, nearestC13);
    EXPECT_GE(measured, 3u);
    EXPECT_GE(nearestC13, 1u);

    const RoseDerivation d = derive({{"n_int", std::to_string(inner)},
                                     {"n_ext", std::to_string(outer)},
                                     {"fond", "decale"},
                                     {"ecoincons", "ajoures"},
                                     {"colonnette", "0.011"},
                                     {"recouvrement", "1.21"},
                                     {"lobe", "0.35"}});
    ASSERT_EQ(errorCount(d.layers.report), 0u) << diagnostics(d.layers.report);
    EXPECT_EQ(d.layers.report.Count(GothicBuildWarning::FeatureDropped), 0u) << diagnostics(d.layers.report);
    EXPECT_EQ(fieldsOfLevel(d.layers, 3), static_cast<std::size_t>(outer));
    const Topology t = topology(d.layers.stone);
    EXPECT_TRUE(t.valid);
    EXPECT_EQ(t.envelopes, 1u);
    EXPECT_EQ(t.holes, static_cast<std::size_t>(1 + inner + 2 * outer));
}
