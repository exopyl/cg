#include <gtest/gtest.h>

#include <any>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>

#include <cgarchi/architecture_gothic_region.h>
#include <cgarchi/gothic_rose.h>
#include <cgarchi/shape_grammar_rose.h>
#include "../src/cgmesh/contour_validation.h"

using namespace cgarchi;                  // fichier de test de cgarchi seul
using namespace cgarchi::shape_grammar;

// ===========================================================================
//  Tete trilobee_piedroits (C1-P) dans la bibliotheque `rose`
// ===========================================================================
//
// Extension de rose.compartiment (src/cgarchi/docs/rose_zones_contract.md, par. 3.1, 3.4, 4.2,
// 5) : valeur trilobee_piedroits, cles `lobe` et `recouvrement` en `ratio`, refus RF-11 et RF-12,
// chute a r < membre / 2. Grammaire d'essai a une couronne, sans oeil, aux valeurs de la zone
// exterieure de la rose ouest de Paris (contrat, par. 9).

namespace
{
    const char *const kWheel = R"(grammar essai-piedroits/v2
uses rose

param n int 3..48 = 24 "compartiments"
param tete enum { plein_cintre, brisee, trilobee, trilobee_piedroits } = trilobee_piedroits "tete"
param lobe real 0..1 = 0.35 "rho"
param recouvrement real 0..2 = 1.06 "kappa"
param membre real 0..0.1 = 0.0135 "largeur des colonnettes"
param fond real 0..0.5 = 0.27 "rayon du fond"
param cle real 0..0.5 = 0.48 "rayon de la cle"

axiom Rose

Rose --> {
    rose.cadre {
        diametre = 9.6 m
        compte = n 1
        phase = 90 deg
    }
    rose.compartiment(tete) {
        compte = n 1
        rayon_interieur = fond ratio
        rayon_exterieur = cle ratio
        membre = membre ratio
        lobe = lobe ratio
        recouvrement = recouvrement ratio
    } -> s
    for k in 0 .. n - 1 : rose.pose(s) {
        angle = 90 + 360 * k / n deg
    }
    rose.pierre
}
)";

    std::string replaced(std::string text, const std::string &from, const std::string &to)
    {
        const std::size_t at = text.find(from);
        if (at == std::string::npos)
            throw std::runtime_error("motif absent : " + from);
        return text.replace(at, from.size(), to);
    }

    std::shared_ptr<const GrammarTree> wheel(const std::string &text = kWheel)
    {
        return LoadRoseGrammar(text, "test:piedroits");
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
            s += "[" + std::string(d.error ? "erreur" : "avertissement") + " '" + d.parameter + "' " + d.message + "] ";
        return s;
    }

    // Motif du refus de terminal rendu par DeriveRose (ConstructionFailed, RC-6).
    std::string failure(const RoseDerivation &d)
    {
        for (const GothicDiagnostic &e : d.layers.report.entries)
            if (e.error && e.code == static_cast<int>(GothicBuildError::ConstructionFailed))
                return e.message;
        return "aucun ConstructionFailed : " + diagnostics(d.layers.report);
    }

    double maxDistance(const GothicRing &a, const GothicRing &b)
    {
        double worst = 0.0;
        for (std::size_t i = 0; i < a.size(); ++i)
            worst = std::fmax(worst, std::hypot(a[i].x - b[i].x, a[i].y - b[i].y));
        return worst;
    }
}

// Le champ pose est le compartiment C1-P de gothic_rose, tourne ; un champ par pose.
TEST(TEST_cgarchi_gothic_rose_trefoil_jambs, the_terminal_poses_the_jamb_trefoil_compartment)
{
    const RoseDerivation d = DeriveRose(wheel(), {});
    ASSERT_EQ(errorCount(d.layers.report), 0u) << diagnostics(d.layers.report);
    EXPECT_EQ(d.layers.report.Count(GothicBuildWarning::FeatureDropped), 0u);
    ASSERT_EQ(d.layers.fields.size(), 24u);
    const rose::RoseRing sector = rose::jambTrefoilCompartment(24, 54.0, 96.0, 2.7, {0.35, 1.06});
    for (int k = 0; k < 24; ++k)
    {
        const RoseField &f = d.layers.fields[static_cast<std::size_t>(k)];
        EXPECT_EQ(f.role, RoseFieldRole::Compartment);
        const rose::RoseRing expected = rose::posed(sector, 90.0 + 360.0 * k / 24);
        ASSERT_EQ(f.ring.size(), expected.points.size()) << k;
        EXPECT_LE(maxDistance(f.ring, expected.points), 1e-12 * rose::kCanonicalDiameter) << k;
    }
}

// Topologie de la pierre (critere R4-a, mesure anticipee sur une couronne) : region valide, une
// enveloppe, n trous, a kappa = 1,06 (Paris), aux lobes tangents (kappa = 1, redent d'angle nul,
// Dt-177), secants (0,95) et a la borne haute du parametre (1,5).
TEST(TEST_cgarchi_gothic_rose_trefoil_jambs, stone_region_is_valid_at_paris_and_at_the_overlap_limits)
{
    for (const char *kappa : {"1.06", "1", "0.95", "1.5"})
        for (int n : {12, 24})
        {
            const RoseDerivation d = DeriveRose(wheel(), {{"n", std::to_string(n)}, {"recouvrement", kappa}});
            const std::string where = std::string("kappa = ") + kappa + ", n = " + std::to_string(n);
            ASSERT_EQ(errorCount(d.layers.report), 0u) << where << " : " << diagnostics(d.layers.report);
            const ContourValidationReport check = ValidateContours(gothicRegionToContours(d.layers.stone));
            EXPECT_TRUE(check.IsValid()) << where;
            std::size_t envelopes = 0, holes = 0;
            for (int level : check.nestingLevel)
            {
                envelopes += level == 0;
                holes += level == 1;
            }
            EXPECT_EQ(envelopes, 1u) << where;
            EXPECT_EQ(holes, static_cast<std::size_t>(n)) << where;
            EXPECT_EQ(d.layers.report.Count(GothicBuildWarning::MorphologicalGuard), 0u) << where;
            std::printf("[ mesure  ] %s : pierre %zu sommets, garde %s, %s\n", where.c_str(), d.layers.vertices.stone,
                        d.layers.report.Count(GothicBuildWarning::MorphologicalGuard) ? "appliquee" : "non requise",
                        check.IsValid() ? "valide" : "invalide");
        }
}

namespace
{
    // Region de pierre valide, une enveloppe, n trous, sans garde morphologique.
    void expectStoneWithOneEnvelopeAndNHoles(const RoseDerivation &d, int n, const std::string &where)
    {
        ASSERT_EQ(errorCount(d.layers.report), 0u) << where << " : " << diagnostics(d.layers.report);
        const ContourValidationReport check = ValidateContours(gothicRegionToContours(d.layers.stone));
        EXPECT_TRUE(check.IsValid()) << where;
        std::size_t envelopes = 0, holes = 0;
        for (int level : check.nestingLevel)
        {
            envelopes += level == 0;
            holes += level == 1;
        }
        EXPECT_EQ(envelopes, 1u) << where;
        EXPECT_EQ(holes, static_cast<std::size_t>(n)) << where;
        EXPECT_EQ(d.layers.report.Count(GothicBuildWarning::MorphologicalGuard), 0u) << where;
    }
}

// RF-17 et RF-18 portes par la bibliotheque, sans `require` dans la grammaire : n = 3, lobe 0,2445,
// lobe lateral hors du cercle de la cle (106,71 > 96), refus nomme ; n = 3 dans la zone 20,4..53 a
// (0,3 ; 1,06), et n = 24 a la borne basse admise, pierre valide a une enveloppe et n trous.
TEST(TEST_cgarchi_gothic_rose_trefoil_jambs, lobes_beyond_the_key_or_below_the_bottom_are_refused_and_admitted_ones_are_simple)
{
    const RoseDerivation out = DeriveRose(wheel(), {{"n", "3"}, {"lobe", "0.2445"}});
    EXPECT_EQ(errorCount(out.layers.report), 1u) << diagnostics(out.layers.report);
    const std::string motif = failure(out);
    EXPECT_NE(motif.find("lobe lateral au-dela du rayon exterieur"), std::string::npos) << motif;

    expectStoneWithOneEnvelopeAndNHoles(DeriveRose(wheel(), {{"n", "3"}, {"fond", "0.102"}, {"cle", "0.265"}, {"lobe", "0.3"}}),
                                        3, "n = 3, zone 20,4..53, (0,3 ; 1,06)");

    // Borne basse admise de n = 24, zone 54..96, kappa = 1,06 : bissection sur la bibliotheque.
    double refused = 0.3196, admitted = 0.35;
    for (int i = 0; i < 200 && admitted - refused > 1e-15; ++i)
    {
        const double mid = (refused + admitted) / 2.0;
        try
        {
            rose::jambTrefoilCompartment(24, 54.0, 96.0, 2.7, {mid, 1.06});
            admitted = mid;
        }
        catch (const std::invalid_argument &)
        {
            refused = mid;
        }
    }
    char lobe[32];
    std::snprintf(lobe, sizeof lobe, "%.17g", admitted * (1.0 + 1e-9));
    std::printf("[ mesure  ] n = 24, zone 54..96, kappa = 1,06 : plus petit lobe admis %.15g\n", admitted);
    expectStoneWithOneEnvelopeAndNHoles(DeriveRose(wheel(), {{"lobe", lobe}}), 24, std::string("n = 24, lobe ") + lobe);
}

// RF-11 : trilobee_piedroits sans `lobe` ou sans `recouvrement`, refus nomme de rose.compartiment.
TEST(TEST_cgarchi_gothic_rose_trefoil_jambs, missing_lobe_or_overlap_is_a_named_primitive_refusal)
{
    for (const char *key : {"lobe", "recouvrement"})
    {
        const std::string line = std::string("        ") + key + " = " + key + " ratio\n";
        const auto g = wheel(replaced(kWheel, line, ""));
        try
        {
            std::any context;
            RoseDerivationContext layers;
            context = &layers;
            MeshSink sink;
            Derive(Instantiate(g, {}), sink, context);
            ADD_FAILURE() << key << " absent admis";
        }
        catch (const GrammarError &e)
        {
            EXPECT_EQ(e.Category(), ErrorCategory::Primitive) << key;
            EXPECT_EQ(e.Subject(), "rose.compartiment") << key;
            EXPECT_NE(std::string(e.what()).find(std::string(key) + " requis pour trilobee_piedroits"), std::string::npos)
                << e.what();
        }
        // Les autres tetes ignorent les deux cles.
        const RoseDerivation other = DeriveRose(g, {{"tete", "trilobee"}});
        EXPECT_EQ(errorCount(other.layers.report), 0u) << key << " : " << diagnostics(other.layers.report);
    }
}

// RF-12 : hors domaine, refus nomme de rose.compartiment, motif nommant la cle et la borne ; les
// autres tetes ignorent les cles, meme hors domaine.
TEST(TEST_cgarchi_gothic_rose_trefoil_jambs, out_of_domain_lobes_are_a_named_primitive_refusal)
{
    struct Case { const char *lobe, *overlap, *motif; };
    for (const Case &c : {Case{"0.5", "1.06", "lobe >= cos(180/n) / (1 + cos(180/n)) = 0.49"},
                          Case{"0.3", "1.06", "lobe <= 1 / (2 recouvrement + 1 / cos(180/n)) = 0.31"},
                          Case{"0.35", "0", "recouvrement <= 0"},
                          Case{"0", "1.06", "lobe <= 0"}})
    {
        const RoseDerivation d = DeriveRose(wheel(), {{"lobe", c.lobe}, {"recouvrement", c.overlap}});
        const std::string motif = failure(d);
        EXPECT_EQ(errorCount(d.layers.report), 1u) << diagnostics(d.layers.report);
        EXPECT_NE(motif.find("compartiment"), std::string::npos) << motif;
        EXPECT_NE(motif.find(c.motif), std::string::npos) << motif;
        for (const char *head : {"plein_cintre", "brisee", "trilobee"})
        {
            const RoseDerivation other = DeriveRose(wheel(), {{"lobe", c.lobe}, {"recouvrement", c.overlap}, {"tete", head}});
            EXPECT_EQ(errorCount(other.layers.report), 0u) << head << " : " << diagnostics(other.layers.report);
        }
    }
}

// Chute (contrat par. 4.2, etape 7, comme C1) : r < membre / 2 donne le plein cintre et
// FeatureDropped (`tete`). Cas : membre 0,05 (10 unites), r = 2,43 < 5 ; temoin : Paris.
TEST(TEST_cgarchi_gothic_rose_trefoil_jambs, too_small_lobes_drop_the_jamb_trefoil_for_a_round_head)
{
    const RoseDerivation d = DeriveRose(wheel(), {{"membre", "0.05"}});
    EXPECT_EQ(errorCount(d.layers.report), 0u) << diagnostics(d.layers.report);
    EXPECT_EQ(d.layers.report.Count(GothicBuildWarning::FeatureDropped), 1u) << diagnostics(d.layers.report);
    bool named = false;
    for (const GothicDiagnostic &e : d.layers.report.entries)
        named = named || (!e.error && e.parameter == "tete");
    EXPECT_TRUE(named);
    const double r = rose::jambTrefoilHead(24, 54.0, 96.0, 10.0, {0.35, 1.06}).radius;
    std::printf("[ mesure  ] chute de C1-P, n = 24, membre 10 : rayon de lobe %.4f, seuil membre / 2 = 5\n", r);
    EXPECT_LT(r, 5.0);
    const rose::RoseRing round = rose::posed(rose::compartment(rose::Head::Round, 24, 54.0, 96.0, 10.0), 90.0);
    ASSERT_FALSE(d.layers.fields.empty());
    ASSERT_EQ(d.layers.fields[0].ring.size(), round.points.size());
    EXPECT_LE(maxDistance(d.layers.fields[0].ring, round.points), 1e-12 * rose::kCanonicalDiameter);

    const RoseDerivation witness = DeriveRose(wheel(), {});
    EXPECT_EQ(witness.layers.report.Count(GothicBuildWarning::FeatureDropped), 0u);
}

// Tete inconnue : le motif enumere les quatre tetes.
TEST(TEST_cgarchi_gothic_rose_trefoil_jambs, unknown_head_lists_the_four_heads)
{
    const auto g = wheel(replaced(kWheel, "trilobee_piedroits } = trilobee_piedroits", "trilobee_piedroits, ogive } = ogive"));
    const RoseDerivation d = DeriveRose(g, {});
    const std::string motif = failure(d);
    EXPECT_NE(motif.find("tete \"ogive\" inconnue (plein_cintre, brisee, trilobee, trilobee_piedroits)"), std::string::npos)
        << motif;
}
