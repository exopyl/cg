#include <gtest/gtest.h>

#include <algorithm>
#include <climits>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

#include <cgarchi/gothic_rose.h>

using namespace cgarchi::rose;   // fichier de test de cgarchi seul

// ===========================================================================
//  Rose gothique : geometrie de la roue (lot RG1)
// ===========================================================================
//
// Criteres de RG1 (src/cgarchi/docs/rose_grammar_plan.md, par. 5.1) :
// fleche <= C5 sur chaque arc emis ; compartiment symetrique par reflexion
// d'axe a 1e-12 x diametre, cle a rayon_exterieur ; N(cadre) multiple de n ;
// entrees invalides refusees avant toute primitive. Les trois tetes (plein
// cintre, brisee, trilobee) sont exercees.
//
// Repere canonique (diametre 200). Configuration de reference de
// rose-roue/v2 : oeil 0,1 Oe, membre 0,019 Oe, d'ou un oeil de rayon 20, un
// rayon interieur de 23,8 et un rayon exterieur de 96,2.

namespace
{
    constexpr double kInf = std::numeric_limits<double>::infinity();
    constexpr double kNan = std::numeric_limits<double>::quiet_NaN();
    constexpr double kPi = 3.14159265358979323846;
    constexpr double kDiameterTolerance = 1e-12 * kCanonicalDiameter;
    // Seuil de fleche : C5, a la tolerance de angularSegmentCount (1e-9 relatif sur le nombre de
    // segments, soit 2e-9 sur la fleche, qui varie comme le carre de l'angle).
    constexpr double kSagittaBound = kSagitta * (1.0 + 2.5e-9);

    constexpr double kEye    = 0.1 * kCanonicalDiameter;
    constexpr double kMember = 0.019 * kCanonicalDiameter;
    constexpr double kInner  = kEye + kMember;
    constexpr double kOuter  = kCanonicalRadius - kMember;

    const int kCounts[] = {6, 8, 12, 16, 24};
    const Head kHeads[] = {Head::Round, Head::Pointed, Head::Trefoil};

    std::string headName(Head head)
    {
        return head == Head::Round ? ", plein cintre" : head == Head::Pointed ? ", brisee" : ", trilobee";
    }

    double phaseOf(int n, bool rayOnAxis)
    {
        return rayOnAxis ? 90.0 + 180.0 / n : 90.0;
    }

    const Vector2d &at(const RoseRing &ring, std::size_t i)
    {
        return ring.points[i % ring.points.size()];
    }

    double distance(const Vector2d &a, const Vector2d &b)
    {
        return std::hypot(a.x - b.x, a.y - b.y);
    }

    // Plus grande fleche des segments des arcs de `ring` : r - |c - milieu|.
    // Verifie au passage que chaque sommet d'arc est sur son cercle.
    double maxSagitta(const RoseRing &ring, const std::string &label)
    {
        double worst = 0.0;
        for (const RoseArc &a : ring.arcs)
        {
            for (std::size_t k = 0; k <= a.segments; ++k)
                EXPECT_LE(std::fabs(distance(at(ring, a.first + k), a.center) - a.radius), kDiameterTolerance) << label;
            for (std::size_t k = 0; k < a.segments; ++k)
            {
                const Vector2d &p = at(ring, a.first + k), &q = at(ring, a.first + k + 1);
                const Vector2d mid((p.x + q.x) / 2.0, (p.y + q.y) / 2.0);
                const double s = a.radius - distance(mid, a.center);
                if (s > worst)
                    worst = s;
            }
        }
        return worst;
    }

    double signedArea(const std::vector<Vector2d> &r)
    {
        double a = 0.0;
        for (std::size_t i = 0; i < r.size(); ++i)
        {
            const Vector2d &p = r[i], &q = r[(i + 1) % r.size()];
            a += p.x * q.y - q.x * p.y;
        }
        return a / 2.0;
    }

    double cross(const Vector2d &o, const Vector2d &a, const Vector2d &b)
    {
        return (a.x - o.x) * (b.y - o.y) - (a.y - o.y) * (b.x - o.x);
    }

    // Croisement propre de deux aretes non adjacentes.
    bool selfIntersects(const std::vector<Vector2d> &r)
    {
        const std::size_t n = r.size();
        for (std::size_t i = 0; i < n; ++i)
            for (std::size_t j = i + 2; j < n; ++j)
            {
                if (i == 0 && j == n - 1)
                    continue;
                const Vector2d &a = r[i], &b = r[(i + 1) % n], &c = r[j], &d = r[(j + 1) % n];
                const double d1 = cross(c, d, a), d2 = cross(c, d, b), d3 = cross(a, b, c), d4 = cross(a, b, d);
                if (((d1 > 0) != (d2 > 0)) && ((d3 > 0) != (d4 > 0)) && d1 != 0 && d2 != 0 && d3 != 0 && d4 != 0)
                    return true;
            }
        return false;
    }

    // Distance du point p a la droite (a, b).
    double distanceToLine(const Vector2d &p, const Vector2d &a, const Vector2d &b)
    {
        return std::fabs(cross(a, b, p)) / distance(a, b);
    }

    template <class F>
    std::string refusal(F f)
    {
        try
        {
            f();
        }
        catch (const std::invalid_argument &e)
        {
            return e.what();
        }
        catch (const std::exception &e)
        {
            return std::string("autre exception : ") + e.what();
        }
        return "aucun refus";
    }

    bool refusedByRose(const std::string &what)
    {
        return what.rfind("rose : ", 0) == 0;
    }
}

TEST(TEST_cgarchi_gothic_rose, sagitta_of_every_emitted_arc_is_within_c5)
{
    for (int n : {3, 6, 8, 12, 16, 24, 39})
        for (bool rayOnAxis : {false, true})
        {
            const double phase = phaseOf(n, rayOnAxis);
            const std::string tag = "n = " + std::to_string(n) + (rayOnAxis ? ", rayon sur l'axe" : ", vide sur l'axe");
            EXPECT_LE(maxSagitta(circleRing(kCanonicalRadius, n, phase), "cadre, " + tag), kSagittaBound) << tag;
            EXPECT_LE(maxSagitta(circleRing(kEye, n, phase), "oeil, " + tag), kSagittaBound) << tag;
            for (Head head : kHeads)
            {
                const RoseRing sector = compartment(head, n, kInner, kOuter, kMember);
                const std::string label = tag + headName(head);
                EXPECT_LE(maxSagitta(sector, "secteur, " + label), kSagittaBound) << label;
                EXPECT_LE(maxSagitta(posed(sector, phase + 360.0 * (n - 1) / n), "secteur pose, " + label), kSagittaBound) << label;
            }
        }
}

TEST(TEST_cgarchi_gothic_rose, compartment_is_simple_direct_and_mirror_symmetric_about_its_axis)
{
    for (int n : {3, 6, 8, 12, 16, 24, 39})
        for (Head head : kHeads)
        {
            const RoseRing sector = compartment(head, n, kInner, kOuter, kMember);
            const std::string label = "n = " + std::to_string(n) + headName(head);
            EXPECT_GT(signedArea(sector.points), 0.0) << label;
            EXPECT_FALSE(selfIntersects(sector.points)) << label;

            double worst = 0.0;
            for (const Vector2d &p : sector.points)
            {
                const Vector2d mirror(-p.x, p.y);
                double nearest = kInf;
                for (const Vector2d &q : sector.points)
                    nearest = std::fmin(nearest, distance(mirror, q));
                worst = std::fmax(worst, nearest);
            }
            EXPECT_LE(worst, kDiameterTolerance) << label;

            // Cle de la tete a rayon_exterieur, sommet emis : sommet commun des deux arcs en arc
            // brise, milieu d'un arc a nombre pair de segments en plein cintre et en trilobe.
            double top = 0.0;
            for (const Vector2d &p : sector.points)
                top = std::fmax(top, p.y);
            EXPECT_NEAR(top, kOuter, kDiameterTolerance) << label;
        }
}

TEST(TEST_cgarchi_gothic_rose, frame_and_eye_vertex_counts_are_multiples_of_n_and_aligned_on_the_phase)
{
    for (int n : kCounts)
        for (bool rayOnAxis : {false, true})
            for (double radius : {kCanonicalRadius, kEye})
            {
                const double phase = phaseOf(n, rayOnAxis);
                const RoseRing ring = circleRing(radius, n, phase);
                const std::size_t count = ring.points.size();
                const std::string label = "n = " + std::to_string(n) + ", r = " + std::to_string(radius);
                EXPECT_EQ(count % static_cast<std::size_t>(n), 0u) << label;
                // N est le plus petit multiple de n au moins egal a N(C5), calcule ici par
                // 2 acos(1 - f / r), independamment de gothic_rose.cpp.
                const std::size_t nC5 = std::max<std::size_t>(
                    3, static_cast<std::size_t>(std::ceil(2.0 * kPi / (2.0 * std::acos(1.0 - kSagitta / radius)))));
                EXPECT_GE(count, nC5) << label;
                EXPECT_LT(count - static_cast<std::size_t>(n), nC5) << label;
                EXPECT_NEAR(std::atan2(ring.points[0].y, ring.points[0].x), phase * kPi / 180.0, 1e-12) << label;

                // Invariance par la rotation de 360 / n : le sommet i va sur le sommet i + N / n.
                const RoseRing turned = rotated(ring, 360.0 / n);
                const std::size_t shift = count / static_cast<std::size_t>(n);
                double worst = 0.0;
                for (std::size_t i = 0; i < count; ++i)
                    worst = std::fmax(worst, distance(turned.points[i], ring.points[(i + shift) % count]));
                EXPECT_LE(worst, kDiameterTolerance) << label;
            }
}

TEST(TEST_cgarchi_gothic_rose, invalid_inputs_are_refused_before_any_primitive)
{
    for (double d : {kInf, -kInf, kNan, 0.0, -9.6})
        EXPECT_TRUE(refusedByRose(refusal([d] { scaleOf(d); }))) << d;
    EXPECT_DOUBLE_EQ(scaleOf(9.6), 9.6 / 200.0);

    for (Head head : kHeads)
    {
        for (int n : {-1, 0, 1, 2})
            EXPECT_TRUE(refusedByRose(refusal([head, n] { compartment(head, n, kInner, kOuter, kMember); }))) << n;
        EXPECT_TRUE(refusedByRose(refusal([head] { compartment(head, 12, kInner, kOuter, -0.1); })));
        EXPECT_TRUE(refusedByRose(refusal([head] { compartment(head, 12, kInner, kOuter, kNan); })));
        EXPECT_TRUE(refusedByRose(refusal([head] { compartment(head, 12, kNan, kOuter, kMember); })));
        EXPECT_TRUE(refusedByRose(refusal([head] { compartment(head, 12, kInner, kInf, kMember); })));
        EXPECT_TRUE(refusedByRose(refusal([head] { compartment(head, 12, 0.0, kOuter, kMember); })));
        EXPECT_TRUE(refusedByRose(refusal([head] { compartment(head, 12, kOuter, kInner, kMember); })));
        EXPECT_TRUE(refusedByRose(refusal([head] { compartment(head, 12, kInner, kOuter, kMember, 0.0); })));
        // Tete de largeur sous le minimum de buildArch : refusee par la rose, pas par buildArch.
        const std::string narrow = refusal([head] { compartment(head, INT_MAX, 1e-4, 2e-4, 0.0); });
        EXPECT_TRUE(refusedByRose(narrow)) << narrow;
    }
    EXPECT_TRUE(refusedByRose(refusal([] { roundHeadCircle(2, kInner, kOuter, kMember); })));
    EXPECT_TRUE(refusedByRose(refusal([] { roundHeadCircle(12, kInner, kOuter, kNan); })));
    EXPECT_TRUE(refusedByRose(refusal([] { circleRing(kCanonicalRadius, 0, 90.0); })));
    EXPECT_TRUE(refusedByRose(refusal([] { circleRing(-1.0, 12, 90.0); })));
    EXPECT_TRUE(refusedByRose(refusal([] { circleRing(kCanonicalRadius, 12, kNan); })));
    EXPECT_TRUE(refusedByRose(refusal([] { circleRing(kCanonicalRadius, 12, 90.0, 1e-12); })));
    const RoseRing sector = compartment(Head::Round, 12, kInner, kOuter, kMember);
    EXPECT_TRUE(refusedByRose(refusal([&sector] { posed(sector, kInf); })));
    EXPECT_TRUE(refusedByRose(refusal([&sector] { rotated(sector, kNan); })));
}

// Domaine faisable de C2 (contrat, par. 2.1) : sin(180 / n) > membre / (2 rayon_interieur),
// puis naissance de la tete au-dessus du fond.
TEST(TEST_cgarchi_gothic_rose, feasible_domain_of_the_compartment_matches_the_contract)
{
    struct Bound { double eye; int lastFeasible; };
    for (const Bound b : {Bound{0.0, 5}, Bound{0.05, 22}, Bound{0.1, 39}})
    {
        const double inner = b.eye * kCanonicalDiameter + kMember;
        for (Head head : kHeads)
        {
            EXPECT_NO_THROW(compartment(head, b.lastFeasible, inner, kOuter, kMember)) << b.eye;
            const std::string what = refusal([&] { compartment(head, b.lastFeasible + 1, inner, kOuter, kMember); });
            EXPECT_TRUE(refusedByRose(what)) << b.eye << " : " << what;
            EXPECT_NE(what.find("flancs"), std::string::npos) << what;
        }
    }
    for (Head head : kHeads)
    {
        const std::string what = refusal([head] { compartment(head, 12, 0.45 * kCanonicalDiameter, kCanonicalRadius, 0.0); });
        EXPECT_TRUE(refusedByRose(what)) << what;
        EXPECT_NE(what.find("naissance"), std::string::npos) << what;
    }
}

TEST(TEST_cgarchi_gothic_rose, pose_turns_the_sector_axis_to_the_given_angle)
{
    const RoseRing sector = compartment(Head::Pointed, 12, kInner, kOuter, kMember);
    for (double axis : {90.0, 450.0, -270.0})
    {
        const RoseRing same = posed(sector, axis);
        for (std::size_t i = 0; i < sector.points.size(); ++i)
            EXPECT_LE(distance(same.points[i], sector.points[i]), kDiameterTolerance) << axis;
    }
    // Reduction modulo 360 avant la conversion en radians : a 3,6e11 degres, cos et sin d'un
    // angle non reduit (6,3e9 rad) s'ecarteraient de l'ordre de 1e-6 ; tous ces angles sont
    // exacts en double.
    const RoseRing reference = posed(sector, 37.5);
    for (double axis : {37.5 + 360.0, 37.5 - 3.0 * 360.0, 37.5 + 1e9 * 360.0})
    {
        const RoseRing same = posed(sector, axis);
        for (std::size_t i = 0; i < sector.points.size(); ++i)
            EXPECT_LE(distance(same.points[i], reference.points[i]), kDiameterTolerance) << axis;
    }
    RoseRing turned = sector;
    for (int k = 0; k < 12; ++k)
        turned = rotated(turned, 30.0);
    for (std::size_t i = 0; i < sector.points.size(); ++i)
        EXPECT_LE(distance(turned.points[i], sector.points[i]), kDiameterTolerance);

    // Cle du compartiment pose a 0 degre : sur +X, a rayon_exterieur.
    const RoseRing east = posed(sector, 0.0);
    double farthest = 0.0;
    Vector2d key;
    for (const Vector2d &p : east.points)
        if (std::hypot(p.x, p.y) > farthest)
        {
            farthest = std::hypot(p.x, p.y);
            key = p;
        }
    EXPECT_NEAR(key.x, kOuter, kDiameterTolerance);
    EXPECT_NEAR(key.y, 0.0, kDiameterTolerance);
}

// Mesure du compte de sommets a n = 12 (critere R1 (d), point de mesure des
// calques double : cadre, oeil et n compartiments). Seuil d'acceptation 1 500 ;
// la valeur est affichee pour le registre (C5).
TEST(TEST_cgarchi_gothic_rose, vertex_count_of_the_wheel_at_n12)
{
    for (Head head : kHeads)
    {
        const std::size_t frame = circleRing(kCanonicalRadius, 12, 90.0).points.size();
        const std::size_t eye = circleRing(kEye, 12, 90.0).points.size();
        const std::size_t sector = compartment(head, 12, kInner, kOuter, kMember).points.size();
        const std::size_t total = frame + eye + 12 * sector;
        std::printf("[ mesure  ] n = 12, %s : cadre %zu, oeil %zu, compartiment %zu, total %zu\n",
                    headName(head).c_str() + 2, frame, eye, sector, total);
        EXPECT_EQ(total, head == Head::Round ? 564u : head == Head::Pointed ? 516u : 684u);
        EXPECT_LE(total, 1500u);
    }
}

// C1 : redents de la tete trilobee en c1 + (+-R/2, R/2), c1 et R donnes par la forme close de C2
// recalculee ici ; les deux lobes s'y coupent a angle droit (produit scalaire des rayons nul).
TEST(TEST_cgarchi_gothic_rose, trefoil_cusps_are_at_half_radius_and_lobes_cross_at_right_angles)
{
    for (int n : {3, 6, 8, 12, 16, 24, 39})
    {
        const double alpha = kPi / n;
        const double k = kMember / (2.0 * std::cos(alpha));
        const double ys = (kOuter + k) / (1.0 + std::tan(alpha));
        const double R = ys * std::tan(alpha) - k;
        const RoseRing sector = compartment(Head::Trefoil, n, kInner, kOuter, kMember);
        const std::string label = "n = " + std::to_string(n);
        ASSERT_EQ(sector.arcs.size(), 4u) << label;
        const RoseArc &right = sector.arcs[0], &top = sector.arcs[1], &left = sector.arcs[2];
        const Vector2d &cuspRight = at(sector, right.first + right.segments);
        const Vector2d &cuspLeft = at(sector, top.first + top.segments);
        EXPECT_LE(distance(cuspRight, Vector2d(R / 2.0, ys + R / 2.0)), kDiameterTolerance) << label;
        EXPECT_LE(distance(cuspLeft, Vector2d(-R / 2.0, ys + R / 2.0)), kDiameterTolerance) << label;
        EXPECT_EQ(top.first, right.first + right.segments) << label;
        EXPECT_EQ(left.first, top.first + top.segments) << label;
        const auto dot = [](const Vector2d &p, const Vector2d &a, const Vector2d &b) {
            return ((p.x - a.x) * (p.x - b.x) + (p.y - a.y) * (p.y - b.y)) / (distance(p, a) * distance(p, b));
        };
        EXPECT_LE(std::fabs(dot(cuspRight, right.center, top.center)), 1e-12) << label;
        EXPECT_LE(std::fabs(dot(cuspLeft, left.center, top.center)), 1e-12) << label;
    }
}

// Flancs de C2 : deux compartiments voisins, poses a 360 / n l'un de l'autre, sont separes par un
// rayon de pierre de largeur `membre` exactement (flancs paralleles, a membre de distance).
TEST(TEST_cgarchi_gothic_rose, neighbouring_compartments_are_separated_by_one_member_width)
{
    for (int n : {3, 6, 8, 12, 16, 24, 39})
        for (Head head : kHeads)
            for (double member : {kMember, 0.0, 1.0})
            {
                const RoseRing sector = compartment(head, n, kInner, kOuter, member);
                const RoseRing first = posed(sector, 90.0);
                const RoseRing next = posed(sector, 90.0 + 360.0 / n);
                // Flanc gauche de `first` : naissance gauche puis coin bas gauche, de part et
                // d'autre du debut de l'arc de fond ; flanc droit de `next` : sommets 0 et 1.
                const std::size_t bottom = sector.arcs.back().first;
                const Vector2d &a = first.points[bottom - 1], &b = first.points[bottom];
                const std::string label = "n = " + std::to_string(n) + headName(head) +
                                          ", membre = " + std::to_string(member);
                EXPECT_NEAR(distanceToLine(next.points[0], a, b), member, kDiameterTolerance) << label;
                EXPECT_NEAR(distanceToLine(next.points[1], a, b), member, kDiameterTolerance) << label;
            }
}

// ===========================================================================
//  Tete C1-P (trilobee_piedroits), raccord C13, secteur a plusieurs anneaux (lot R4-1)
// ===========================================================================
//
// Criteres R4-d et R4-e (F0) de src/cgarchi/docs/rose_r4_plan.md, par. 4 ; construction :
// rose_zones_contract.md, par. 4.2 ; raccord des lobes non secants : registre C13.
// Zones de la rose ouest de Paris (contrat, par. 9) : exterieure de 54 a 96, interieure de 20,4
// a 53, colonnette 2,7 ; rho = 0,35, kappa = 1,06 (decision D-3 (c)).

namespace
{
    constexpr double kParisMember = 2.7;
    constexpr double kOuterZoneInner = 54.0, kOuterZoneKey = 96.0;
    constexpr double kInnerZoneInner = 20.4, kInnerZoneKey = 53.0;
    const JambTrefoil kParis{0.35, 1.06};

    struct JambCase
    {
        int n;
        double inner, outer;
        JambTrefoil lobes;
    };

    // Deux zones, plusieurs n, kappa de part et d'autre de 1 et a 1.
    std::vector<JambCase> jambCases()
    {
        std::vector<JambCase> cases;
        const JambTrefoil lobes[] = {kParis, {0.35, 0.95}, {0.35, 1.0}, {0.32, 1.21}, {0.36, 1.5}};
        for (const JambTrefoil &l : lobes)
        {
            for (int n : {6, 8, 12, 16, 24, 48})
                cases.push_back({n, kOuterZoneInner, kOuterZoneKey, l});
            for (int n : {4, 6, 8, 12, 16})
                cases.push_back({n, kInnerZoneInner, kInnerZoneKey, l});
        }
        return cases;
    }

    std::string jambLabel(const JambCase &c)
    {
        char s[128];
        std::snprintf(s, sizeof s, "n = %d, zone %g..%g, rho = %g, kappa = %g", c.n, c.inner, c.outer, c.lobes.lobe,
                      c.lobes.overlap);
        return s;
    }

    RoseRing jambRing(const JambCase &c, double member = kParisMember)
    {
        return jambTrefoilCompartment(c.n, c.inner, c.outer, member, c.lobes);
    }

    // Angle en p entre les directions p -> a et p -> b, en radians.
    double angleAt(const Vector2d &p, const Vector2d &a, const Vector2d &b)
    {
        const double ax = a.x - p.x, ay = a.y - p.y, bx = b.x - p.x, by = b.y - p.y;
        return std::atan2(std::fabs(ax * by - ay * bx), ax * bx + ay * by);
    }
}

// R4-d : lobes sur leur cercle (< 1e-9 Oe), lobes lateraux tangents aux flancs (|d - r| < 1e-9 Oe),
// lobe de tete a la cle (< 1e-12 Oe), d / 2r = kappa et r / W = rho a 1e-12. Le flanc est la droite
// x = y tan(alpha) - membre / (2 cos(alpha)), ecrite ici independamment de gothic_rose.cpp.
TEST(TEST_cgarchi_gothic_rose, jamb_trefoil_lobes_lie_on_their_circles_touch_the_flanks_and_reach_the_key)
{
    for (const JambCase &c : jambCases())
    {
        const std::string label = jambLabel(c);
        const RoseRing sector = jambRing(c);
        ASSERT_EQ(sector.arcs.size(), 4u) << label;
        const RoseArc &right = sector.arcs[0], &top = sector.arcs[1], &left = sector.arcs[2];
        const double r = right.radius;
        EXPECT_EQ(top.radius, r) << label;
        EXPECT_EQ(left.radius, r) << label;

        double onCircle = 0.0;
        for (const RoseArc *a : {&right, &top, &left})
            for (std::size_t k = 0; k <= a->segments; ++k)
                onCircle = std::fmax(onCircle, std::fabs(distance(at(sector, a->first + k), a->center) - a->radius));
        EXPECT_LT(onCircle, 1e-9 * kCanonicalDiameter) << label;

        const double alpha = kPi / c.n;
        const double k = kParisMember / (2.0 * std::cos(alpha));
        const Vector2d flankLow(-k, 0.0), flankHigh(100.0 * std::tan(alpha) - k, 100.0);
        const Vector2d leftLow(k, 0.0), leftHigh(-flankHigh.x, flankHigh.y);
        EXPECT_LT(std::fabs(distanceToLine(right.center, flankLow, flankHigh) - r), 1e-9 * kCanonicalDiameter) << label;
        EXPECT_LT(std::fabs(distanceToLine(left.center, leftLow, leftHigh) - r), 1e-9 * kCanonicalDiameter) << label;
        // Le contour quitte chaque flanc au point de tangence T+- : premier sommet du lobe droit,
        // dernier du lobe gauche, sur la droite du flanc.
        EXPECT_LT(distanceToLine(at(sector, right.first), flankLow, flankHigh), 1e-9 * kCanonicalDiameter) << label;
        EXPECT_LT(distanceToLine(at(sector, left.first + left.segments), leftLow, leftHigh), 1e-9 * kCanonicalDiameter)
            << label;
        // Centres lateraux sur la corde de naissance, de part et d'autre de l'axe.
        EXPECT_EQ(right.center.y, left.center.y) << label;
        EXPECT_EQ(right.center.x, -left.center.x) << label;

        EXPECT_EQ(top.center.x, 0.0) << label;
        EXPECT_LT(std::fabs(top.center.y + r - c.outer), 1e-12 * kCanonicalDiameter) << label;
        const Vector2d &key = at(sector, top.first + top.segments / 2);
        EXPECT_LT(distance(key, Vector2d(0.0, c.outer)), 1e-12 * kCanonicalDiameter) << label;
        double highest = 0.0;
        for (const Vector2d &p : sector.points)
            highest = std::fmax(highest, p.y);
        EXPECT_LT(std::fabs(highest - c.outer), 1e-12 * kCanonicalDiameter) << label;

        EXPECT_LT(std::fabs(distance(top.center, right.center) / (2.0 * r) - c.lobes.overlap), 1e-12) << label;
        const double halfWidth = right.center.y * std::tan(alpha) - k;
        EXPECT_LT(std::fabs(r / halfWidth - c.lobes.lobe), 1e-12) << label;
    }
}

// C13 : lobes non secants (kappa > 1) joints par les tangentes menees du milieu M des centres ;
// lobes secants (kappa <= 1) joints a leur intersection exterieure. Redent d'angle
// 180 - 2 asin(1 / kappa) au-dela de 1, 180 - 2 asin(kappa) en deca (nul a kappa = 1).
TEST(TEST_cgarchi_gothic_rose, jamb_trefoil_cusp_joins_non_secant_lobes_by_tangents_from_the_midpoint_of_centres)
{
    for (const JambCase &c : jambCases())
    {
        const std::string label = jambLabel(c);
        const RoseRing sector = jambRing(c);
        ASSERT_EQ(sector.arcs.size(), 4u) << label;
        const RoseArc &right = sector.arcs[0], &top = sector.arcs[1], &left = sector.arcs[2];
        const double r = right.radius;
        const Vector2d &lateralEnd = at(sector, right.first + right.segments);
        const Vector2d &topStart = at(sector, top.first);
        const Vector2d &topEnd = at(sector, top.first + top.segments);
        const Vector2d &leftStart = at(sector, left.first);
        const double kappa = c.lobes.overlap;
        // Cote exterieur de (c+, c0) : celui du flanc droit et de la cle, a droite de c+ -> c0.
        const double side = cross(right.center, top.center, lateralEnd);

        if (kappa > 1.0)
        {
            ASSERT_EQ(top.first, right.first + right.segments + 2) << label;
            ASSERT_EQ(left.first, top.first + top.segments + 2) << label;
            const Vector2d middle((right.center.x + top.center.x) / 2.0, (right.center.y + top.center.y) / 2.0);
            const Vector2d &cusp = at(sector, right.first + right.segments + 1);
            EXPECT_LT(distance(cusp, middle), 1e-12 * kCanonicalDiameter) << label;
            const Vector2d &cuspLeft = at(sector, top.first + top.segments + 1);
            EXPECT_LT(distance(cuspLeft, Vector2d(-middle.x, middle.y)), 1e-12 * kCanonicalDiameter) << label;
            // Segments tangents a leur lobe, au point ou le lobe s'arrete.
            EXPECT_LT(std::fabs(distanceToLine(right.center, lateralEnd, cusp) - r), 1e-9 * kCanonicalDiameter) << label;
            EXPECT_LT(std::fabs(distanceToLine(top.center, topStart, cusp) - r), 1e-9 * kCanonicalDiameter) << label;
            EXPECT_LT(std::fabs(distanceToLine(top.center, topEnd, cuspLeft) - r), 1e-9 * kCanonicalDiameter) << label;
            EXPECT_LT(std::fabs(distanceToLine(left.center, leftStart, cuspLeft) - r), 1e-9 * kCanonicalDiameter) << label;
            EXPECT_LT(side, 0.0) << label;
            EXPECT_LT(cross(right.center, top.center, topStart), 0.0) << label;
            EXPECT_NEAR(angleAt(cusp, lateralEnd, topStart), kPi - 2.0 * std::asin(1.0 / kappa), 1e-9) << label;
            // Lobes disjoints : le jeu 2 (kappa - 1) r separe les deux cercles.
            EXPECT_GT(distance(right.center, top.center) - 2.0 * r, 0.0) << label;
        }
        else
        {
            ASSERT_EQ(top.first, right.first + right.segments) << label;
            ASSERT_EQ(left.first, top.first + top.segments) << label;
            EXPECT_LT(std::fabs(distance(lateralEnd, top.center) - r), 1e-12 * kCanonicalDiameter) << label;
            EXPECT_LT(std::fabs(distance(lateralEnd, right.center) - r), 1e-12 * kCanonicalDiameter) << label;
            // Distance signee du redent a la droite des centres ; nulle a kappa = 1, a l'arrondi pres.
            EXPECT_LE(side / distance(right.center, top.center), kDiameterTolerance) << label;
            const double cuspAngle = kPi - 2.0 * std::asin(std::fmin(1.0, kappa));
            const double radii = angleAt(lateralEnd, right.center, top.center);
            EXPECT_NEAR(kPi - radii, cuspAngle, 1e-6) << label;
        }
    }
}

// C1-P : compartiment simple, direct, symetrique par reflexion d'axe a 1e-12 Oe ; fleche <= C5 sur
// chaque arc, pose comprise.
TEST(TEST_cgarchi_gothic_rose, jamb_trefoil_compartment_is_simple_direct_symmetric_and_within_c5)
{
    for (const JambCase &c : jambCases())
    {
        const std::string label = jambLabel(c);
        const RoseRing sector = jambRing(c);
        EXPECT_GT(signedArea(sector.points), 0.0) << label;
        EXPECT_FALSE(selfIntersects(sector.points)) << label;
        EXPECT_LE(maxSagitta(sector, label), kSagittaBound) << label;
        EXPECT_LE(maxSagitta(posed(sector, 97.5), label), kSagittaBound) << label;
        double worst = 0.0;
        for (const Vector2d &p : sector.points)
        {
            double nearest = kInf;
            for (const Vector2d &q : sector.points)
                nearest = std::fmin(nearest, distance(Vector2d(-p.x, p.y), q));
            worst = std::fmax(worst, nearest);
        }
        EXPECT_LE(worst, kDiameterTolerance) << label;
    }
}

// R4-e (F0) : deux compartiments C1-P voisins sont separes d'un membre exactement (patron du test
// m1 de RG1) ; le flanc va du coin bas au point de tangence du lobe lateral.
TEST(TEST_cgarchi_gothic_rose, neighbouring_jamb_trefoil_compartments_are_separated_by_one_member_width)
{
    for (int n : {6, 8, 12, 16, 24, 48})
        for (double member : {kParisMember, 0.0, 1.0})
        {
            const RoseRing sector = jambTrefoilCompartment(n, kOuterZoneInner, kOuterZoneKey, member, kParis);
            const RoseRing first = posed(sector, 97.5);
            const RoseRing next = posed(sector, 97.5 + 360.0 / n);
            const std::size_t bottom = sector.arcs.back().first;
            const Vector2d &a = first.points[bottom - 1], &b = first.points[bottom];
            const std::string label = "n = " + std::to_string(n) + ", membre = " + std::to_string(member);
            EXPECT_NEAR(distanceToLine(next.points[0], a, b), member, kDiameterTolerance) << label;
            EXPECT_NEAR(distanceToLine(next.points[1], a, b), member, kDiameterTolerance) << label;
        }
}

// Predictions de R4-0 pour la rose ouest de Paris (contrat, par. 4.2 ; d3check.py) : tete
// exterieure r = 3,608, fleche 7,353, y_n = 88,647 ; tete interieure r = 3,749, fleche 7,81,
// y_n = 45,19. Mesure sur les cercles de construction emis ; valeurs affichees pour le journal.
TEST(TEST_cgarchi_gothic_rose, jamb_trefoil_heads_of_paris_west_match_the_predicted_values)
{
    struct Prediction { const char *zone; int n; double inner, key, r, arrow, springing, tolerance; };
    for (const Prediction &p : {Prediction{"exterieure", 24, kOuterZoneInner, kOuterZoneKey, 3.608, 7.353, 88.647, 5e-4},
                                Prediction{"interieure", 12, kInnerZoneInner, kInnerZoneKey, 3.749, 7.81, 45.19, 5e-3}})
    {
        const RoseRing sector = jambTrefoilCompartment(p.n, p.inner, p.key, kParisMember, kParis);
        const double r = sector.arcs[0].radius, springing = sector.arcs[0].center.y;
        double highest = 0.0;
        for (const Vector2d &q : sector.points)
            highest = std::fmax(highest, q.y);
        const double arrow = highest - springing;
        std::printf("[ mesure  ] C1-P, tete %s de Paris (n = %d, cle %g) : r = %.6f, fleche = %.6f, y_n = %.6f, "
                    "%zu sommets\n", p.zone, p.n, p.key, r, arrow, springing, sector.points.size());
        EXPECT_NEAR(r, p.r, p.tolerance) << p.zone;
        EXPECT_NEAR(arrow, p.arrow, p.tolerance) << p.zone;
        EXPECT_NEAR(springing, p.springing, p.tolerance) << p.zone;
    }
}

// RF-12 et refus de C2 pour C1-P : chaque refus commence par "rose : " et nomme sa cle.
TEST(TEST_cgarchi_gothic_rose, jamb_trefoil_out_of_its_domain_is_refused_by_name)
{
    const auto refused = [](int n, double inner, double outer, JambTrefoil lobes) {
        return refusal([=] { jambTrefoilCompartment(n, inner, outer, kParisMember, lobes); });
    };
    const auto expectRefusal = [](const std::string &what, const char *word) {
        EXPECT_TRUE(refusedByRose(what)) << what;
        EXPECT_NE(what.find(word), std::string::npos) << what;
    };
    expectRefusal(refused(24, kOuterZoneInner, kOuterZoneKey, {kNan, 1.06}), "lobe non fini");
    expectRefusal(refused(24, kOuterZoneInner, kOuterZoneKey, {0.35, kInf}), "recouvrement non fini");
    expectRefusal(refused(24, kOuterZoneInner, kOuterZoneKey, {0.0, 1.06}), "lobe <= 0");
    expectRefusal(refused(24, kOuterZoneInner, kOuterZoneKey, {0.35, -1.0}), "recouvrement <= 0");

    // n = 24, kappa = 1,06 : 1 / (2 kappa + 1 / cos alpha) = 0,31962 ; cos alpha / (1 + cos alpha) = 0,49786.
    const double c24 = std::cos(kPi / 24.0);
    const double low = 1.0 / (2.0 * 1.06 + 1.0 / c24), high = c24 / (1.0 + c24);
    expectRefusal(refused(24, kOuterZoneInner, kOuterZoneKey, {low * (1.0 - 1e-9), 1.06}), "lobe de tete sous les lobes lateraux");
    // Juste au-dessus de la borne basse de RF-12, le lobe de tete est au niveau des lobes lateraux,
    // qui sortent du cercle de la cle (RF-17).
    expectRefusal(refused(24, kOuterZoneInner, kOuterZoneKey, {low * (1.0 + 1e-6), 1.06}),
                  "lobe lateral au-dela du rayon exterieur");
    expectRefusal(refused(24, kOuterZoneInner, kOuterZoneKey, {high, 1.06}), "lobes lateraux secants");
    EXPECT_NO_THROW(jambTrefoilCompartment(24, kOuterZoneInner, kOuterZoneKey, kParisMember, {high * (1.0 - 1e-6), 1.06}));

    // RF-17 : lobe lateral hors du cercle de la cle (|c+-| + r = 106,71 > 96 ; 54,87 > 53 ;
    // 96,25 > 96). Les deux derniers cas ont aussi un contour de tete sous le rayon interieur.
    expectRefusal(refused(3, 54.0, 96.0, {0.2445, 1.06}), "lobe lateral au-dela du rayon exterieur");
    expectRefusal(refused(4, 42.096721, 53.0, {0.2856, 1.06}), "lobe lateral au-dela du rayon exterieur");
    expectRefusal(refused(5, 81.781479, 96.0, {0.2403, 1.5}), "lobe lateral au-dela du rayon exterieur");
    // RF-18 : n = 3, cle 53, (0,21 ; 1,5) : |c+-| + r = 52,31 <= 53, point de tangence au-dessus du
    // coin du fond, mais le contour de tete descend a 39,18 de l'origine, sous le fond de rayon 40.
    expectRefusal(refused(3, 40.0, 53.0, {0.21, 1.5}), "contour de la tete sous le rayon interieur");
    EXPECT_NO_THROW(jambTrefoilCompartment(3, 39.0, 53.0, kParisMember, {0.21, 1.5}));

    // n = 3 : domaine vide pour kappa <= 1 sous la borne de la grammaire ; ]0,2427 ; 1/3[ ici a 1,06
    // par RF-12, reduit par RF-17 et RF-18 (test jamb_trefoil_compartment_at_n3_and_at_the_lowest_admitted_lobe_is_simple).
    expectRefusal(refused(3, kInnerZoneInner, kInnerZoneKey, kParis), "lobes lateraux secants");

    // Refus de C2 conserves, dans leur ordre.
    expectRefusal(refused(2, kOuterZoneInner, kOuterZoneKey, kParis), "compte < 3");
    expectRefusal(refused(24, kOuterZoneInner, kOuterZoneKey, {kNan, kNan}), "lobe non fini");
    expectRefusal(refused(24, kNan, kOuterZoneKey, {kNan, 1.06}), "rayon_interieur non fini");
    // n = 12, cle 53 : y_n = 45,19, point de tangence a 44,22. Coin bas a 44,70 (rayon interieur
    // 45,94) : naissance au-dessus du fond, point de tangence dessous ; 45,24 (46,5) : naissance dessous.
    expectRefusal(refused(12, 45.94, kInnerZoneKey, kParis), "point de tangence du lobe lateral");
    expectRefusal(refused(12, 46.5, kInnerZoneKey, kParis), "naissance de la tete sous le fond (oeil");
}

namespace
{
    // Compartiment simple, direct, dans le cercle de la cle ; contour de tete hors du cercle du fond
    // (sommets d'arc a 1e-12 Oe pres).
    void expectSimpleJambRing(const RoseRing &sector, double inner, double key, const std::string &label)
    {
        EXPECT_GT(signedArea(sector.points), 0.0) << label;
        EXPECT_FALSE(selfIntersects(sector.points)) << label;
        double farthest = 0.0, nearestHead = kInf;
        for (const Vector2d &p : sector.points)
            farthest = std::fmax(farthest, std::hypot(p.x, p.y));
        for (std::size_t i = 1; i < sector.arcs.back().first; ++i)
            nearestHead = std::fmin(nearestHead, std::hypot(sector.points[i].x, sector.points[i].y));
        EXPECT_LE(farthest, key + kDiameterTolerance) << label;
        EXPECT_GE(nearestHead, inner - kDiameterTolerance) << label;
    }

    // Plus petit lobe admis a kappa donne, par bissection entre la borne basse de RF-12 (refusee)
    // et `admitted` (admis), jusqu'a 1e-15 pres.
    double lowestAdmittedLobe(int n, double inner, double key, double kappa, double admitted)
    {
        const double c = std::cos(kPi / n);
        double refusedLobe = 1.0 / (2.0 * kappa + 1.0 / c), admittedLobe = admitted;
        for (int i = 0; i < 200 && admittedLobe - refusedLobe > 1e-15; ++i)
        {
            const double mid = (refusedLobe + admittedLobe) / 2.0;
            if (refusal([&] { jambTrefoilCompartment(n, inner, key, kParisMember, {mid, kappa}); }) == "aucun refus")
                admittedLobe = mid;
            else
                refusedLobe = mid;
        }
        return admittedLobe;
    }
}

// RF-17, RF-18 : a n = 3 et a la borne basse admise (lobe lateral tangent interieurement au cercle de
// la cle), le compartiment est simple, dans le cercle de la cle, sa tete hors du cercle du fond.
TEST(TEST_cgarchi_gothic_rose, jamb_trefoil_compartment_at_n3_and_at_the_lowest_admitted_lobe_is_simple)
{
    expectSimpleJambRing(jambTrefoilCompartment(3, kInnerZoneInner, kInnerZoneKey, kParisMember, {0.3, 1.06}),
                         kInnerZoneInner, kInnerZoneKey, "n = 3, (0,3 ; 1,06)");
    expectSimpleJambRing(jambTrefoilCompartment(3, 39.0, 53.0, kParisMember, {0.21, 1.5}), 39.0, 53.0,
                         "n = 3, (0,21 ; 1,5)");

    // `admitted` : un lobe admis au-dessus de la borne cherchee.
    struct Case { int n; double inner, key, kappa, admitted; };
    for (const Case &c : {Case{24, kOuterZoneInner, kOuterZoneKey, 1.06, 0.35}, Case{12, kInnerZoneInner, kInnerZoneKey, 1.06, 0.35},
                          Case{6, kOuterZoneInner, kOuterZoneKey, 0.95, 0.4}, Case{3, kInnerZoneInner, kInnerZoneKey, 1.06, 0.3},
                          Case{48, kOuterZoneInner, kOuterZoneKey, 1.5, 0.3}})
    {
        ASSERT_NO_THROW(jambTrefoilCompartment(c.n, c.inner, c.key, kParisMember, {c.admitted, c.kappa})) << c.n;
        const double rho = lowestAdmittedLobe(c.n, c.inner, c.key, c.kappa, c.admitted);
        char label[128];
        std::snprintf(label, sizeof label, "n = %d, zone %g..%g, kappa = %g, lobe admis le plus petit %.15g", c.n, c.inner,
                      c.key, c.kappa, rho);
        std::printf("[ mesure  ] %s\n", label);
        const std::string below = refusal([&] { jambTrefoilCompartment(c.n, c.inner, c.key, kParisMember, {rho * (1.0 - 1e-12), c.kappa}); });
        EXPECT_NE(below.find("lobe lateral au-dela du rayon exterieur"), std::string::npos) << label << " : " << below;
        const RoseRing sector = jambTrefoilCompartment(c.n, c.inner, c.key, kParisMember, {rho, c.kappa});
        expectSimpleJambRing(sector, c.inner, c.key, label);
        const RoseArc &right = sector.arcs[0];
        EXPECT_NEAR(std::hypot(right.center.x, right.center.y) + right.radius, c.key, 1e-9 * kCanonicalDiameter) << label;
    }
}

// C13 au voisinage de kappa = 1 : un jeu 2 (kappa - 1) r sous kJambJoinMinGap laisse place au redent
// de la branche secante, sommet commun des deux arcs, sur les deux cercles a 1e-12 Oe ; compartiment
// simple, aucune arete plus courte que 1e-9 Oe.
TEST(TEST_cgarchi_gothic_rose, jamb_trefoil_cusp_just_above_tangency_has_no_degenerate_edge)
{
    // Tete exterieure de Paris a rho = 0,35, r = 3,650 : 1e-15 au-dessus de 1, jeu de 8e-15 < 2e-10,
    // branche secante ; 1e-6 au-dessus, jeu de 7,3e-6, raccord de segments de 5,2e-3.
    struct Expected { double kappa; std::size_t step; };
    for (const Expected &e : {Expected{1.0 + 1e-15, 0}, Expected{1.0 + 1e-6, 2}})
    {
        const RoseRing sector = jambTrefoilCompartment(24, kOuterZoneInner, kOuterZoneKey, kParisMember, {0.35, e.kappa});
        const RoseArc &right = sector.arcs[0], &top = sector.arcs[1];
        EXPECT_EQ(top.first, right.first + right.segments + e.step) << e.kappa - 1.0;
    }

    for (const double kappa : {std::nextafter(1.0, 2.0), 1.0 + 1e-15, 1.0 + 1e-11, 1.0 + 1e-10, 1.0 + 1e-6})
        for (const JambCase &c : jambCases())
        {
            if (c.lobes.overlap != kParis.overlap)
                continue;
            JambCase near = c;
            near.lobes.overlap = kappa;
            char label[160];
            std::snprintf(label, sizeof label, "%s, kappa = 1 + %.3g", jambLabel(c).c_str(), kappa - 1.0);
            const RoseRing sector = jambRing(near);
            const RoseArc &right = sector.arcs[0], &top = sector.arcs[1];
            const double gap = 2.0 * (kappa - 1.0) * right.radius;
            EXPECT_EQ(top.first, right.first + right.segments + (gap >= kJambJoinMinGap ? 2u : 0u)) << label;
            EXPECT_LE(maxSagitta(sector, label), kSagittaBound) << label;
            EXPECT_GT(signedArea(sector.points), 0.0) << label;
            EXPECT_FALSE(selfIntersects(sector.points)) << label;
            double shortest = kInf;
            for (std::size_t i = 0; i < sector.points.size(); ++i)
                shortest = std::fmin(shortest, distance(sector.points[i], at(sector, i + 1)));
            EXPECT_GE(shortest, 1e-9 * kCanonicalDiameter) << label;
        }
}

// Secteur a plusieurs anneaux (rose.secteur, contrat R4 par. 3.3) : chaque anneau pose comme seul,
// dans l'ordre ; refus d'un secteur vide, d'un anneau de moins de 3 sommets, d'un angle non fini.
TEST(TEST_cgarchi_gothic_rose, sector_of_several_rings_is_posed_ring_by_ring_in_order)
{
    RoseSector sector;
    sector.rings.push_back(jambTrefoilCompartment(12, kInnerZoneInner, kInnerZoneKey, kParisMember, kParis));
    sector.rings.push_back(compartment(Head::Pointed, 24, kOuterZoneInner, kOuterZoneKey, kParisMember));
    for (double axis : {90.0, 97.5, -1e5})
    {
        const RoseSector placed = posed(sector, axis);
        ASSERT_EQ(placed.rings.size(), 2u);
        for (std::size_t i = 0; i < 2; ++i)
        {
            const RoseRing alone = posed(sector.rings[i], axis);
            ASSERT_EQ(placed.rings[i].points.size(), alone.points.size()) << i;
            for (std::size_t k = 0; k < alone.points.size(); ++k)
            {
                EXPECT_EQ(placed.rings[i].points[k].x, alone.points[k].x) << i << " " << k;
                EXPECT_EQ(placed.rings[i].points[k].y, alone.points[k].y) << i << " " << k;
            }
            ASSERT_EQ(placed.rings[i].arcs.size(), alone.arcs.size()) << i;
            for (std::size_t k = 0; k < alone.arcs.size(); ++k)
            {
                EXPECT_EQ(placed.rings[i].arcs[k].center.x, alone.arcs[k].center.x) << i << " " << k;
                EXPECT_EQ(placed.rings[i].arcs[k].center.y, alone.arcs[k].center.y) << i << " " << k;
                EXPECT_EQ(placed.rings[i].arcs[k].radius, alone.arcs[k].radius) << i << " " << k;
                EXPECT_EQ(placed.rings[i].arcs[k].first, alone.arcs[k].first) << i << " " << k;
                EXPECT_EQ(placed.rings[i].arcs[k].segments, alone.arcs[k].segments) << i << " " << k;
            }
        }
    }
    const std::string empty = refusal([] { posed(RoseSector{}, 90.0); });
    EXPECT_TRUE(refusedByRose(empty) && empty.find("secteur sans anneau") != std::string::npos) << empty;
    RoseSector thin = sector;
    thin.rings[1].points.resize(2);
    const std::string two = refusal([&thin] { posed(thin, 90.0); });
    EXPECT_TRUE(refusedByRose(two) && two.find("anneau 1 du secteur") != std::string::npos) << two;
    EXPECT_TRUE(refusedByRose(refusal([&sector] { posed(sector, kNan); })));
}
