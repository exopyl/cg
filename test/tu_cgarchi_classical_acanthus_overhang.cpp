#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <chrono>
#include <cstring>
#include <functional>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include <cgarchi/classical_acanthus.h>
#include <cgarchi/classical_acanthus_detail.h>
#include <cgarchi/classical_acanthus_template.h>
#include <cgarchi/classical_mesh.h>
#include <cgarchi/classical_orders.h>
#include <cgarchi/classical_profile.h>
#include <cgarchi/parameterized_classical.h>
#include "../src/cgmesh/mesh.h"
#include "acanthus_test_support.h"

using namespace cgarchi;   // fichier de test de cgarchi seul
using namespace cgarchi::classical;

// Debord des becs (lot P, registre AC-94 a AC-97 de classical_orders_implementation.md) : borne aux plans verticaux
// des cornes de l'abaque, saillie par rang interpolee, garde de la borne relachee de la seule saillie demandee,
// domaines, avertissements. Cotes en parties.

namespace
{

constexpr double kPi = 3.14159265358979323846;

const OrderData &Corinthian ()
{
	return ClassicalOrders ().Get (Order::Corinthian);
}

ColumnProfile CorinthianProfile ()
{
	ColumnOptions options;
	options.order = Order::Corinthian;
	return BuildColumnProfile (Corinthian (), options);
}

const char *LevelName (OrnamentDetail d)
{
	return d == OrnamentDetail::Light ? "Light" : "Heavy";
}

struct Ornament
{
	ColumnProfile profile;
	detail::CapitalEnvelope env;
	CapitalOrnament ornament;
};

Ornament MakeOrnament (OrnamentDetail level, double overhang)
{
	Ornament c;
	c.profile = CorinthianProfile ();
	c.env = detail::ReadCapitalEnvelope (Corinthian (), c.profile);
	AcanthusOptions options;
	options.detail = level;
	options.beakOverhang = overhang;
	c.ornament = BuildCorinthianOrnament (Corinthian (), c.profile, options);
	return c;
}

// Ecart au plan des cornes (HornPlaneExcess) sur toutes les pieces du rang.
double RankHornExcess (const Ornament &c, CapitalPieceKind kind)
{
	double excess = -std::numeric_limits<double>::infinity ();
	for (const CapitalPiece &p : c.ornament.pieces)
		if (p.kind == kind)
			excess = std::max (excess, detail::HornPlaneExcess (*c.ornament.mesh, c.env, p.vertexBegin, p.vertexEnd));
	return excess;
}

// Les sommets de la plage `p` sont les memes au bit pres dans les deux ornements.
bool SameVertices (const Ornament &a, const Ornament &b, const CapitalPiece &p)
{
	for (unsigned v = p.vertexBegin; v < p.vertexEnd; ++v)
	{
		float qa[3] {}, qb[3] {};
		a.ornament.mesh->GetVertex (v, qa);
		b.ornament.mesh->GetVertex (v, qb);
		if (std::memcmp (qa, qb, sizeof qa) != 0)
			return false;
	}
	return true;
}

std::string ErrorOf (const std::function<void ()> &f)
{
	try
	{
		f ();
	}
	catch (const std::exception &e)
	{
		return e.what ();
	}
	return {};
}

ClassicalColumnSettings Settings (Order order, int ornaments, float overhang)
{
	ClassicalColumnSettings s;
	s.order = static_cast<int> (order);
	s.capitalOrnaments = ornaments;
	s.beakOverhang = overhang;
	return s;
}

} // namespace

// Registre AC-94 : les plans des cornes sont x = +-a, y = +-a, a = 36 cos (pi/4) (corne de l'arete superieure de
// l'abaque construit A a 36 p, pl. XXV). Controles de l'instrument : un sommet a 0,1 p au-dela du plan x = a, un
// sommet sur la pointe de la corne (ecart nul), un sommet au milieu de la face de l'abaque (au-dedans) ; plage vide :
// -infini ; plage hors du maillage : refus.
TEST (TEST_cgarchi_classical_acanthus_overhang, the_horn_planes_pass_through_the_corners_of_the_abacus)
{
	const ColumnProfile profile = CorinthianProfile ();
	const detail::CapitalEnvelope env = detail::ReadCapitalEnvelope (Corinthian (), profile);
	const double a = detail::HornPlaneHalfSide (env);
	EXPECT_NEAR (a, 36.0 * std::cos (0.25 * kPi), 1e-12);
	EXPECT_NEAR (a, 25.4558, 1e-4);

	const auto at = [&] (double x, double y, double h) { return std::array<double, 3> {x, y, env.foot + h}; };
	const std::vector<std::array<unsigned, 3>> triangles {{0u, 1u, 2u}};
	const auto excess = [&] (const std::vector<std::array<double, 3>> &points) {
		return detail::HornPlaneExcess (*MakeTriangleMesh (points, triangles), env, 0u, 3u);
	};
	EXPECT_NEAR (excess ({at (a + 0.1, 0.0, 20.0), at (a - 1.0, 1.0, 20.0), at (a - 1.0, -1.0, 21.0)}), 0.1, 1e-5);
	EXPECT_NEAR (excess ({at (0.0, -a - 0.1, 20.0), at (1.0, -a + 1.0, 20.0), at (-1.0, -a + 1.0, 21.0)}), 0.1, 1e-5);
	const double r = 36.0, t = 0.25 * kPi;
	EXPECT_NEAR (excess ({at (r * std::cos (t), r * std::sin (t), 40.0), at (0.0, 0.0, 40.0), at (1.0, 0.0, 41.0)}), 0.0, 1e-5);
	EXPECT_NEAR (excess ({at (18.64, 0.0, 40.0), at (0.0, 0.0, 40.0), at (1.0, 0.0, 41.0)}), 18.64 - a, 1e-5);
	const auto probe = MakeTriangleMesh ({at (1.0, 0.0, 1.0), at (0.0, 1.0, 1.0), at (0.0, 0.0, 2.0)}, triangles);
	EXPECT_EQ (detail::HornPlaneExcess (*probe, env, 1u, 1u), -std::numeric_limits<double>::infinity ());
	EXPECT_THROW (detail::HornPlaneExcess (*probe, env, 0u, 4u), std::invalid_argument);
}

// Registre AC-94 et AC-95. Au defaut (0), l'ornement est celui de la saillie de Vignole : BeakShift rend 0 sans
// construire, et l'ornement demande a 0 est celui des options par defaut, au bit pres. A 1 : les huit F sont au jeu
// `margin` des plans des cornes (HornPlaneExcess = -margin, a l'arrondi float pres) ; E, deja au-dela de ces plans au
// defaut, garde sa saillie (BeakShift nul, sommets inchanges) ; les rangs C, D, V, H et G sont inchanges au bit pres ;
// comptes de faces et de sommets inchanges. La garde de la borne des feuilles F est relachee de la saillie demandee
// et d'elle seule (EnvelopeExcess dans ]0, delta]). A 0,5 : saillie moitie de celle de 1 (interpolation lineaire du
// depart du bec), F entre ses poses de 0 et de 1.
TEST (TEST_cgarchi_classical_acanthus_overhang, the_overhang_brings_the_lower_leaves_to_the_horn_planes)
{
	for (const OrnamentDetail level : {OrnamentDetail::Light, OrnamentDetail::Heavy})
	{
		SCOPED_TRACE (LevelName (level));
		const Ornament base = MakeOrnament (level, 0.0);
		const Ornament half = MakeOrnament (level, 0.5);
		const Ornament full = MakeOrnament (level, 1.0);
		const detail::CapitalEnvelope &env = base.env;
		const detail::LeafSpec spec = detail::DefaultLeafSpec (level, detail::LeafStyle::Olive);
		const detail::LeafTemplate &tpl = detail::LeafTemplateOf (detail::LeafStyle::Olive, level);

		{
			Ornament plain;
			plain.profile = CorinthianProfile ();
			AcanthusOptions options;
			options.detail = level;
			plain.ornament = BuildCorinthianOrnament (Corinthian (), plain.profile, options);
			ASSERT_EQ (plain.ornament.mesh->GetNVertices (), base.ornament.mesh->GetNVertices ());
			for (const CapitalPiece &p : base.ornament.pieces)
				EXPECT_TRUE (SameVertices (plain, base, p));
		}
		EXPECT_EQ (detail::BeakShift (env, spec, CapitalPieceKind::LowerLeaf, tpl, 0.0), 0.0);
		EXPECT_EQ (detail::BeakShift (env, spec, CapitalPieceKind::MiddleLeaf, tpl, 0.0), 0.0);

		const double shiftF = detail::BeakShift (env, spec, CapitalPieceKind::LowerLeaf, tpl, 1.0);
		EXPECT_GT (shiftF, 3.0);
		EXPECT_EQ (detail::BeakShift (env, spec, CapitalPieceKind::LowerLeaf, tpl, 0.5), 0.5 * shiftF);
		EXPECT_EQ (detail::BeakShift (env, spec, CapitalPieceKind::MiddleLeaf, tpl, 1.0), 0.0);

		const double f0 = RankHornExcess (base, CapitalPieceKind::LowerLeaf);
		const double f05 = RankHornExcess (half, CapitalPieceKind::LowerLeaf);
		const double f1 = RankHornExcess (full, CapitalPieceKind::LowerLeaf);
		EXPECT_LT (f0, -4.0);
		EXPECT_NEAR (f1, -spec.margin, 2e-5);
		EXPECT_GT (f05, f0);
		EXPECT_LT (f05, f1);
		EXPECT_NEAR (f05, 0.5 * (f0 + f1), 0.1);
		EXPECT_GT (RankHornExcess (base, CapitalPieceKind::MiddleLeaf), 0.0);

		ASSERT_EQ (full.ornament.pieces.size (), base.ornament.pieces.size ());
		ASSERT_EQ (full.ornament.mesh->GetNFaces (), base.ornament.mesh->GetNFaces ());
		for (std::size_t i = 0; i < base.ornament.pieces.size (); ++i)
		{
			const CapitalPiece &p = base.ornament.pieces[i], &q = full.ornament.pieces[i];
			ASSERT_EQ (p.kind, q.kind);
			ASSERT_EQ (p.vertexBegin, q.vertexBegin);
			ASSERT_EQ (p.vertexEnd, q.vertexEnd);
			ASSERT_EQ (p.faceBegin, q.faceBegin);
			ASSERT_EQ (p.faceEnd, q.faceEnd);
			if (p.kind == CapitalPieceKind::LowerLeaf)
			{
				EXPECT_FALSE (SameVertices (base, full, p)) << i;
				const double excess = detail::EnvelopeExcess (*full.ornament.mesh, env, q);
				EXPECT_GT (excess, 0.0) << i;
				EXPECT_LE (excess, shiftF + 1e-4) << i;
				EXPECT_GE (detail::CoreClearance (*full.ornament.mesh, env, q), spec.clearance) << i;
			}
			else
				EXPECT_TRUE (SameVertices (base, full, p)) << i;
		}
	}
}

// Registre AC-95 : avec la saillie delta, le depart du bec avance de delta exactement et la borne des feuilles de la
// porteuse est LeafBoundRadius + delta ; a 0, la porteuse est celle de la pose par defaut. Gardes de LeafBend a 1
// (garde de courbure AC-8 avec sa marge de 0,1 p, jeu au noyau) : tenues sans relachement.
TEST (TEST_cgarchi_classical_acanthus_overhang, the_bound_is_relaxed_by_the_requested_shift_only)
{
	const ColumnProfile profile = CorinthianProfile ();
	const detail::CapitalEnvelope env = detail::ReadCapitalEnvelope (Corinthian (), profile);
	for (const OrnamentDetail level : {OrnamentDetail::Light, OrnamentDetail::Heavy})
	{
		SCOPED_TRACE (LevelName (level));
		const detail::LeafSpec spec = detail::DefaultLeafSpec (level, detail::LeafStyle::Olive);
		const detail::LeafTemplate &tpl = detail::LeafTemplateOf (detail::LeafStyle::Olive, level);
		const CapitalPieceKind kind = CapitalPieceKind::LowerLeaf;
		const detail::LeafPlacement p0 = detail::DefaultLeafPlacement (kind, detail::RankTheta (kind, 0));
		detail::LeafPlacement p1 = p0;
		p1.beakShift = detail::BeakShift (env, spec, kind, tpl, 1.0);
		const detail::LeafBend b0 (env, spec, p0, tpl), b1 (env, spec, p1, tpl);
		EXPECT_EQ (b1.BendStartOffset (), b0.BendStartOffset () + p1.beakShift);
		EXPECT_EQ (b1.BendRadius (), b0.BendRadius ());
		EXPECT_EQ (b1.BendStartHeight (), b0.BendStartHeight ());
		for (const double h : {1.0, 6.0, 10.0, 12.5})
		{
			EXPECT_EQ (b0.BoundRadius (h), env.LeafBoundRadius (h)) << h;
			EXPECT_EQ (b1.BoundRadius (h), env.LeafBoundRadius (h) + p1.beakShift) << h;
		}
		// Plafond bilateral du relief (Free) contre la borne relevee : le bec avance garde son relief.
		const detail::LeafSheet s0 = detail::BuildLeafSheet (env, spec, p0, tpl), s1 = detail::BuildLeafSheet (env, spec, p1, tpl);
		// Somme des H (relief des sommets de la face, gabarit plan) sur le corps (y <= 1) et sur le bec (y > 1).
		const auto relief = [] (const detail::LeafSheet &s, bool beak) {
			double sum = 0.0;
			for (unsigned v = 0; v < s.faceVertices; ++v)
				if ((s.planar[v][1] > 1.0) == beak)
					sum += s.planar[v][2];
			return sum;
		};
		const double beak0 = relief (s0, true), beak1 = relief (s1, true);
		const double body0 = relief (s0, false), body1 = relief (s1, false);
		EXPECT_GT (beak0, 0.0);
		EXPECT_NEAR (beak1 / beak0, 1.0, 0.02);
		// Relief du corps (y <= 1) : le relachement de la borne n'y change rien, meme somme des H au bit pres (registre AC-95).
		EXPECT_EQ (body1, body0);
		const detail::LeafCurvatureMargin margin = b1.CurvatureMargin ();
		EXPECT_GE (margin.margin, 0.1);
		std::printf ("%s : F a 1, saillie %.4f p, marge de courbure %.4f p (u %.3f, y %.4f), a 0 %.4f p ; somme des H du bec "
		             "%.6f / %.6f, du corps %.6f / %.6f (a 1 / a 0)\n",
		             LevelName (level), p1.beakShift, margin.margin, margin.u, margin.y, b0.CurvatureMargin ().margin, beak1, beak0,
		             body1, body0);
	}
}

// Domaines (registre AC-94) : BeakShift refuse un debord hors de [0, 1], NaN ou infini, et un rang autre que F et E ;
// BuildCorinthianOrnament refuse les memes options, avant de rien construire ; LeafBend refuse une saillie negative ou
// non finie, et une saillie en pose explicite (feuilles D). Controles positifs : bornes 0 et 1 acceptees.
TEST (TEST_cgarchi_classical_acanthus_overhang, the_overhang_is_refused_outside_its_domain)
{
	const ColumnProfile profile = CorinthianProfile ();
	const detail::CapitalEnvelope env = detail::ReadCapitalEnvelope (Corinthian (), profile);
	const OrnamentDetail level = OrnamentDetail::Light;
	const detail::LeafSpec spec = detail::DefaultLeafSpec (level, detail::LeafStyle::Olive);
	const detail::LeafTemplate &tpl = detail::LeafTemplateOf (detail::LeafStyle::Olive, level);
	for (const double bad : {-0.1, 1.1, std::nan (""), std::numeric_limits<double>::infinity ()})
	{
		SCOPED_TRACE (bad);
		EXPECT_EQ (ErrorOf ([&] { detail::BeakShift (env, spec, CapitalPieceKind::LowerLeaf, tpl, bad); }),
		           "BeakShift : overhang dans [0, 1] requis");
		AcanthusOptions options;
		options.detail = level;
		options.beakOverhang = bad;
		EXPECT_EQ (ErrorOf ([&] { BuildCorinthianOrnament (Corinthian (), profile, options); }),
		           "BuildCorinthianOrnament : options invalides (beakOverhang hors de [0, 1])");
	}
	EXPECT_EQ (ErrorOf ([&] { detail::BeakShift (env, spec, CapitalPieceKind::Cauliculus, tpl, 0.5); }),
	           "BeakShift : rang F ou E attendu");
	EXPECT_EQ (ErrorOf ([&] { detail::BeakShift (env, spec, CapitalPieceKind::MinorLeaf, tpl, 1.0); }),
	           "BeakShift : rang F ou E attendu");
	EXPECT_EQ (ErrorOf ([&] { detail::BeakShift (env, spec, CapitalPieceKind::LowerLeaf, tpl, 1.0); }), "");

	const CapitalPieceKind kind = CapitalPieceKind::LowerLeaf;
	for (const double bad : {-1e-9, std::nan (""), std::numeric_limits<double>::infinity ()})
	{
		detail::LeafPlacement p = detail::DefaultLeafPlacement (kind, detail::RankTheta (kind, 0));
		p.beakShift = bad;
		EXPECT_EQ (ErrorOf ([&] { detail::LeafBend (env, spec, p, tpl); }),
		           "BuildLeafSheet : pose hors domaine : beakShift fini et >= 0")
		    << bad;
	}
	const detail::LeafPlacement minor = detail::DefaultMinorLeafPlacements (env)[0];
	const detail::LeafSpec minorSpec = detail::DefaultMinorLeafSpec (level, detail::MinorLeafSide::Inner);
	const detail::LeafTemplate &minorTpl = detail::LeafTemplateOf (detail::LeafStyle::OliveMinor, level);
	detail::LeafPlacement shifted = minor;
	shifted.beakShift = 0.5;
	EXPECT_EQ (ErrorOf ([&] { detail::LeafBend (env, minorSpec, shifted, minorTpl); }),
	           "BuildLeafSheet : pose hors domaine : beakShift nul en pose explicite");
	EXPECT_EQ (ErrorOf ([&] { detail::LeafBend (env, minorSpec, minor, minorTpl); }), "");
}

// Registre AC-96 : ecart a Vignole signale quand le debord agit (corinthien de Vignole, Volutes coche, ornement
// demande) ; sinon « sans effet », avec la premiere raison qui s'applique ; aucun avertissement a 0 ; sous un
// avertissement d'auteur, le second suit apres un saut de ligne. Le reglage sans effet ne change pas le maillage.
TEST (TEST_cgarchi_classical_acanthus_overhang, the_overhang_is_reported_as_a_departure_or_as_without_effect)
{
	const std::string departure =
	    "ecart a Vignole : debord des becs (Leaf tip overhang 0.5) : becs des feuilles F avances vers les plans des cornes de "
	    "l'abaque ; sans effet sur les feuilles E, deja au-dela de ces plans";
	const ClassicalColumnSettings acting = Settings (Order::Corinthian, 1, 0.5f);
	EXPECT_EQ (ClassicalColumnWarnings (acting), departure);
	ParameterizedClassicalColumn column;
	column.SetSettings (acting);
	column.Regenerate ();
	ASSERT_EQ (column.LastError (), "");
	EXPECT_EQ (column.Warnings (), departure);

	EXPECT_EQ (ClassicalColumnWarnings (Settings (Order::Corinthian, 1, 0.f)), "");
	EXPECT_EQ (ClassicalColumnWarnings (Settings (Order::Corinthian, 2, 1.f)),
	           "ecart a Vignole : debord des becs (Leaf tip overhang 1) : becs des feuilles F avances vers les plans des cornes "
	           "de l'abaque ; sans effet sur les feuilles E, deja au-dela de ces plans");
	EXPECT_EQ (ClassicalColumnWarnings (Settings (Order::Ionic, 1, 1.f)), "Leaf tip overhang sans effet : ordre non corinthien");
	EXPECT_EQ (ClassicalColumnWarnings (Settings (Order::Corinthian, 0, 1.f)),
	           "Leaf tip overhang sans effet : Capital ornaments None");
	ClassicalColumnSettings noVolutes = Settings (Order::Corinthian, 1, 1.f);
	noVolutes.volutes = false;
	EXPECT_EQ (ClassicalColumnWarnings (noVolutes), "Leaf tip overhang sans effet : Volutes decoche");
	ClassicalColumnSettings scamozzi = Settings (Order::Corinthian, 2, 1.f);
	scamozzi.source = static_cast<int> (OrderSource::Scamozzi);
	EXPECT_EQ (ClassicalColumnWarnings (scamozzi),
	           "scamozzi corinthien : chapiteau construit sans ornement : acanthe non tracee, absente des donnees de la "
	           "source ; Volutes et Capital ornaments sans effet\nLeaf tip overhang sans effet : acanthe absente des donnees "
	           "de la source");
	ClassicalColumnSettings nan = acting;
	nan.beakOverhang = std::numeric_limits<float>::quiet_NaN ();
	EXPECT_EQ (ClassicalColumnWarnings (nan), "");

	for (const ClassicalColumnSettings &idle : {Settings (Order::Ionic, 1, 1.f), Settings (Order::Corinthian, 0, 1.f), noVolutes})
	{
		ClassicalColumnSettings reference = idle;
		reference.beakOverhang = 0.f;
		const std::unique_ptr<Mesh> a = BuildClassicalColumnMesh (idle), b = BuildClassicalColumnMesh (reference);
		ASSERT_EQ (a->GetNVertices (), b->GetNVertices ());
		EXPECT_EQ (a->GetVertices (), b->GetVertices ());
	}
}

// Instrument, hors suite (--gtest_also_run_disabled_tests) : mesures du lot P a 0, 0,5 et 1, par niveau. Par rang
// (F, E, C, D, V, H, G) : ecart au plan des cornes, debord de l'arete superieure de A, EnvelopeExcess (borne du
// rang), CoreClearance ; jours F0-F1, F0-E0, F0-E1, C0-F0 (PieceGap) ; marge de courbure de F et E ;
// VisibleBellFraction (|y| <= 10, h 1 a 23) ; saillie de F.
TEST (TEST_cgarchi_classical_acanthus_overhang, DISABLED_overhang_measures)
{
	const CapitalPieceKind kinds[] = {CapitalPieceKind::LowerLeaf, CapitalPieceKind::MiddleLeaf, CapitalPieceKind::Cauliculus,
	                                  CapitalPieceKind::MinorLeaf, CapitalPieceKind::Volute,     CapitalPieceKind::Helix,
	                                  CapitalPieceKind::Fleuron};
	const char *const names[] = {"F", "E", "C", "D", "V", "H", "G"};
	for (const OrnamentDetail level : {OrnamentDetail::Light, OrnamentDetail::Heavy})
		for (const double overhang : {0.0, 0.5, 1.0})
		{
			const Ornament c = MakeOrnament (level, overhang);
			const Mesh &mesh = *c.ornament.mesh;
			const std::vector<CapitalPiece> &P = c.ornament.pieces;
			const detail::LeafSpec spec = detail::DefaultLeafSpec (level, detail::LeafStyle::Olive);
			const detail::LeafTemplate &tpl = detail::LeafTemplateOf (detail::LeafStyle::Olive, level);
			std::printf ("%s %.1f\n", LevelName (level), overhang);
			for (int r = 0; r < 7; ++r)
			{
				constexpr double kInf = std::numeric_limits<double>::infinity ();
				double horn = -kInf, outline = -kInf, excess = -kInf, core = kInf;
				for (const CapitalPiece &p : P)
				{
					if (p.kind != kinds[r])
						continue;
					horn = std::max (horn, detail::HornPlaneExcess (mesh, c.env, p.vertexBegin, p.vertexEnd));
					excess = std::max (excess, detail::EnvelopeExcess (mesh, c.env, p));
					core = std::min (core, detail::CoreClearance (mesh, c.env, p));
					for (unsigned v = p.vertexBegin; v < p.vertexEnd; ++v)
					{
						float q[3] {};
						mesh.GetVertex (v, q);
						const double x = q[0] / c.env.scale, y = q[1] / c.env.scale;
						outline = std::max (outline, std::hypot (x, y) - c.env.abacusOutline.RadiusAt (std::atan2 (y, x)));
					}
				}
				std::printf ("  %s : plan des cornes %+.4f, arete A %+.4f, EnvelopeExcess %+.4f, CoreClearance %.4f\n", names[r], horn,
				             outline, excess, core);
			}
			constexpr unsigned kF = 0, kE = 8, kC = 16;
			std::printf ("  jours F0-F1 %.4f F0-E0 %.4f F0-E1 %.4f C0-F0 %.4f\n", acanthus_test::PieceGap (mesh, c.env, P[kF], P[kF + 1], 3.0),
			             acanthus_test::PieceGap (mesh, c.env, P[kF], P[kE], 3.0), acanthus_test::PieceGap (mesh, c.env, P[kF], P[kE + 1], 3.0),
			             acanthus_test::PieceGap (mesh, c.env, P[kC], P[kF], 3.0));
			for (const CapitalPieceKind kind : {CapitalPieceKind::LowerLeaf, CapitalPieceKind::MiddleLeaf})
			{
				detail::LeafPlacement p = detail::DefaultLeafPlacement (kind, detail::RankTheta (kind, 0));
				p.beakShift = detail::BeakShift (c.env, spec, kind, tpl, overhang);
				const detail::LeafBend bend (c.env, spec, p, tpl);
				std::printf ("  %s : saillie %.4f p, off_b %.4f p, marge de courbure %.4f p\n", kind == CapitalPieceKind::LowerLeaf ? "F" : "E",
				             p.beakShift, bend.BendStartOffset (), bend.CurvatureMargin ().margin);
			}
			std::printf ("  VisibleBellFraction %.4f, BellCoverage %.4f\n", detail::VisibleBellFraction (mesh, P, c.env, 10.0, 1.0, 23.0),
			             detail::BellCoverage (mesh, P, c.env, 1.0, 23.0));
			// Duree de BuildCorinthianOrnamentGeometry : mediane de 11 appels apres un appel de chauffe.
			AcanthusOptions options;
			options.detail = level;
			options.beakOverhang = overhang;
			std::vector<double> ms;
			for (int i = 0; i < 12; ++i)
			{
				const auto t0 = std::chrono::steady_clock::now ();
				detail::BuildCorinthianOrnamentGeometry (Corinthian (), c.profile, options);
				if (i > 0)
					ms.push_back (std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now () - t0).count ());
			}
			std::sort (ms.begin (), ms.end ());
			std::printf ("  BuildCorinthianOrnamentGeometry %.2f ms (mediane de 11)\n", ms[ms.size () / 2]);
		}
}

// Instrument, hors suite : duree de BuildCorinthianOrnamentGeometry, heavy, debord 0, 0,5 et 1 ; mediane de 31 appels
// apres un appel de chauffe, protocole du plan (§ 6 de acanthus_improvements.md : relancer en 5 processus et prendre la
// mediane des medianes).
TEST (TEST_cgarchi_classical_acanthus_overhang, DISABLED_overhang_build_time)
{
	constexpr int kRuns = 31;
	const ColumnProfile profile = CorinthianProfile ();
	for (const double overhang : {0.0, 0.5, 1.0})
	{
		AcanthusOptions options;
		options.detail = OrnamentDetail::Heavy;
		options.beakOverhang = overhang;
		detail::BuildCorinthianOrnamentGeometry (Corinthian (), profile, options);
		std::vector<double> ms;
		for (int i = 0; i < kRuns; ++i)
		{
			const auto t0 = std::chrono::steady_clock::now ();
			detail::BuildCorinthianOrnamentGeometry (Corinthian (), profile, options);
			ms.push_back (std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now () - t0).count ());
		}
		std::sort (ms.begin (), ms.end ());
		std::printf ("TEMPS heavy debord %.1f : min %.3f med %.3f max %.3f ms\n", overhang, ms.front (), ms[ms.size () / 2],
		             ms.back ());
	}
}
