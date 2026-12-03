#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include <cgarchi/classical_diminution.h>
#include <cgarchi/classical_grammar.h>
#include <cgarchi/classical_grammar_column.h>
#include <cgarchi/classical_orders.h>
#include <cgarchi/classical_profile.h>
#include <cgarchi/parameterized_classical.h>
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/mesh_validation.h"
#include "../src/cgmesh/parameterized.h"

using namespace cgarchi;   // fichier de test de cgarchi seul

// ===========================================================================
//  Elancement (« Slenderness ») et entasis (« Entasis ») du fut
// ===========================================================================
//
// Conventions du generateur (classical_orders_implementation.md §10.21) :
//   - l'elancement s multiplie la hauteur du fut de la source, fut_M x P, du
//     sommet de la base au pied du chapiteau ; base, chapiteau et membres de
//     hauteur fixe sont inchanges ;
//   - sans entasis, le vif est un tronc de cone de rayon R en y = 0 et r_sup en
//     y = H (diametres de la source) ;
//   - aux defauts, la colonne est celle de la source au bit pres : c'est ce que
//     gardent les empreintes figees des autres suites, inchangees.
// Les cotes viennent des ancrages de la derivation (en parties) ; le contour,
// des anneaux du profil dont le membre est le fut (-1).

namespace
{
	namespace g = classical::grammar;

	struct Config
	{
		classical::OrderSource source;
		classical::Order       order;
	};

	std::string Label (const Config &c)
	{
		return classical::SourceOrderLabel (c.source, c.order);
	}

	ClassicalColumnSettings SettingsOf (const Config &c, float slenderness = 1.f, bool entasis = true)
	{
		ClassicalColumnSettings s;
		s.source = static_cast<int> (c.source);
		s.order = static_cast<int> (c.order);
		s.volutes = false;
		s.slenderness = slenderness;
		s.entasis = entasis;
		return s;
	}

	// Configurations construites aux defauts : toutes les sources, tous les
	// ordres, hors combinaisons que les donnees refusent.
	std::vector<Config> AvailableColumns ()
	{
		std::vector<Config> out;
		for (int src = 0; src < classical::kOrderSourceCount; ++src)
			for (int o = 0; o < classical::kOrderCount; ++o)
			{
				const Config c {static_cast<classical::OrderSource> (src), static_cast<classical::Order> (o)};
				try
				{
					BuildClassicalColumnMesh (SettingsOf (c));
					out.push_back (c);
				}
				catch (const std::invalid_argument &)
				{
				}
			}
		return out;
	}

	const classical::OrderData &DataOf (const Config &c)
	{
		return classical::ClassicalOrders (c.source).Get (c.order);
	}

	// Ancrages de la derivation, en parties.
	struct Anchors
	{
		double shaftFoot = 0.0, capitalBottom = 0.0, capitalTop = 0.0, height = 0.0;
	};

	Anchors AnchorsOf (const ClassicalColumnSettings &s)
	{
		g::Derivation details;
		ComputeClassicalColumnLevelsFromGrammar (g::ColumnGrammar (static_cast<classical::OrderSource> (s.source)), s, &details);
		classical::ColumnProfile profile;
		BuildClassicalColumnMesh (s, &profile);
		const auto at = [&] (g::Anchor a) {
			const std::optional<double> &v = details.anchors[static_cast<std::size_t> (a)];
			EXPECT_TRUE (v.has_value ());
			return v.value_or (0.0);
		};
		Anchors a;
		a.shaftFoot = at (g::Anchor::ShaftFoot);
		a.capitalBottom = at (g::Anchor::CapitalBottom);
		a.capitalTop = at (g::Anchor::CapitalTop);
		a.height = profile.height;
		return a;
	}

	// Plus grand ecart, sur les anneaux du vif (entre les conges), du rayon a la
	// droite r(y) = R + (r_sup - R) (y - foot) / H ; `count` recoit leur nombre.
	double WorstConeDeviation (const classical::ColumnProfile &profile, double foot, double H, double R, double rTop,
	                           int &count)
	{
		double worst = 0.0;
		count = 0;
		for (const classical::ProfileVertex &v : profile.vertices)
		{
			if (v.member != -1 || v.y < profile.shaft.vifBottom || v.y > profile.shaft.vifTop)
				continue;
			const double line = R + (rTop - R) * (v.y - foot) / H;
			worst = std::max (worst, std::fabs (v.ring.radius - line));
			++count;
		}
		return worst;
	}

	constexpr float kSlendernesses[] = {kClassicalSlendernessMin, 1.07f, kClassicalSlendernessMax};
}

// Garde : les configurations parcourues ne sont pas vides, et couvrent Vignole
// et au moins un autre auteur, a methode 1 et a methode 2.
TEST (TEST_cgarchi_classical_shaft_shape, the_available_columns_cover_two_sources_and_both_methods)
{
	const std::vector<Config> columns = AvailableColumns ();
	bool vignole = false, other = false, cosine = false, conchoid = false;
	for (const Config &c : columns)
	{
		(c.source == classical::OrderSource::Vignole ? vignole : other) = true;
		(DataOf (c).general.diminution == classical::DiminutionMethod::Cosine ? cosine : conchoid) = true;
	}
	EXPECT_TRUE (vignole);
	EXPECT_TRUE (other);
	EXPECT_TRUE (cosine);
	EXPECT_TRUE (conchoid);
	EXPECT_GE (columns.size (), 10u);
}

// L'elancement multiplie la hauteur du fut, du sommet de la base au pied du
// chapiteau, et elle seule : pied du fut, hauteur du chapiteau inchanges ; la
// colonne grandit de (s - 1) fut_M x P. Avec et sans entasis.
TEST (TEST_cgarchi_classical_shaft_shape, slenderness_multiplies_the_shaft_height_and_nothing_else)
{
	for (const Config &c : AvailableColumns ())
	{
		SCOPED_TRACE (Label (c));
		const classical::OrderData &order = DataOf (c);
		const double H = order.general.shaft_M * order.partsPerModule;
		const Anchors ref = AnchorsOf (SettingsOf (c));
		EXPECT_NEAR (ref.capitalBottom - ref.shaftFoot, H, 1e-9 * H);

		for (const float s : kSlendernesses)
			for (const bool entasis : {true, false})
			{
				SCOPED_TRACE (std::to_string (s) + (entasis ? " entasis" : " tronconique"));
				const Anchors a = AnchorsOf (SettingsOf (c, s, entasis));
				EXPECT_EQ (a.shaftFoot, ref.shaftFoot);
				EXPECT_NEAR (a.capitalBottom - a.shaftFoot, static_cast<double> (s) * H, 1e-9 * H);
				EXPECT_NEAR (a.capitalTop - a.capitalBottom, ref.capitalTop - ref.capitalBottom, 1e-9 * H);
				EXPECT_NEAR (a.capitalTop - ref.capitalTop, (static_cast<double> (s) - 1.0) * H, 1e-9 * H);
				EXPECT_NEAR (a.height - ref.height, (static_cast<double> (s) - 1.0) * H, 1e-9 * H);
			}
	}
}

// Meme regle sur le maillage, a un module non unitaire : hauteur de la boite,
// et anneaux sous le fut (base) identiques au bit pres.
TEST (TEST_cgarchi_classical_shaft_shape, the_mesh_grows_by_the_shaft_only)
{
	constexpr float kModule = 2.5f;
	for (const Config &c : {Config {classical::OrderSource::Vignole, classical::Order::Corinthian},
	                        Config {classical::OrderSource::Vignole, classical::Order::Tuscan}})
	{
		SCOPED_TRACE (Label (c));
		const classical::OrderData &order = DataOf (c);
		ClassicalColumnSettings base = SettingsOf (c);
		base.module = kModule;
		ClassicalColumnSettings tall = base;
		tall.slenderness = kClassicalSlendernessMax;

		classical::ColumnProfile pBase, pTall;
		const std::unique_ptr<Mesh> a = BuildClassicalColumnMesh (base, &pBase);
		const std::unique_ptr<Mesh> b = BuildClassicalColumnMesh (tall, &pTall);
		const MeshValidationReport ra = ValidateMesh (*a), rb = ValidateMesh (*b);
		const double grow = (static_cast<double> (kClassicalSlendernessMax) - 1.0) * order.general.shaft_M * kModule;
		EXPECT_NEAR ((rb.bbMax[2] - rb.bbMin[2]) - (ra.bbMax[2] - ra.bbMin[2]), grow, 1e-4 * kModule);

		std::size_t below = 0;
		for (std::size_t k = 0; k < pBase.vertices.size () && pBase.vertices[k].y < pBase.shaft.foot; ++k, ++below)
		{
			ASSERT_LT (k, pTall.vertices.size ());
			EXPECT_EQ (pTall.vertices[k].y, pBase.vertices[k].y) << k;
			EXPECT_EQ (pTall.vertices[k].ring.radius, pBase.vertices[k].ring.radius) << k;
		}
		EXPECT_GT (below, 0u);
	}
}

// Sans entasis, le vif suit la droite des diametres de la source, a 1e-9 partie
// pres (cannelures comprises) ; avec, il s'en ecarte (controle positif : le
// detecteur voit la diminution de la source). Les conges restent.
TEST (TEST_cgarchi_classical_shaft_shape, without_entasis_the_shaft_is_a_straight_cone_with_the_source_diameters)
{
	for (const Config &c : AvailableColumns ())
		for (const float s : {1.f, kClassicalSlendernessMin, kClassicalSlendernessMax})
		{
			SCOPED_TRACE (Label (c) + " " + std::to_string (s));
			const classical::OrderData &order = DataOf (c);
			const double H = order.general.shaft_M * order.partsPerModule * static_cast<double> (s);
			const double R = order.general.lowerDiameter_p / 2.0;
			const double rTop = order.general.upperDiameter_p / 2.0;

			// Les diametres extremes du tronc de cone sont ceux du contour de la source.
			const classical::ShaftProfile source (order, s, true);
			EXPECT_NEAR (source.Radius (0.0), R, 1e-9 * R);
			EXPECT_NEAR (source.Radius (source.Height ()), rTop, 1e-9 * R);

			const ClassicalColumnSettings straight = SettingsOf (c, s, false);
			classical::ColumnProfile profile;
			BuildClassicalColumnMesh (straight, &profile);
			const double foot = AnchorsOf (straight).shaftFoot;
			int count = 0;
			EXPECT_LT (WorstConeDeviation (profile, foot, H, R, rTop, count), 1e-9 * R);
			EXPECT_GE (count, 8);
			EXPECT_GT (profile.shaft.footFillet, 0.0);
			EXPECT_GT (profile.shaft.topFillet, 0.0);

			classical::ColumnProfile curved;
			BuildClassicalColumnMesh (SettingsOf (c, s, true), &curved);
			EXPECT_GT (WorstConeDeviation (curved, foot, H, R, rTop, count), 1e-3 * R);
		}
}

// Cannelures de Vignole : elles suivent le tronc de cone (rayon de l'anneau
// cannele = vif), et la colonne reste un solide ferme valide.
TEST (TEST_cgarchi_classical_shaft_shape, flutes_follow_the_straight_cone)
{
	for (const classical::Order o : {classical::Order::Doric, classical::Order::Ionic, classical::Order::Corinthian})
	{
		const Config c {classical::OrderSource::Vignole, o};
		SCOPED_TRACE (Label (c));
		const classical::OrderData &order = DataOf (c);
		ClassicalColumnSettings s = SettingsOf (c, kClassicalSlendernessMax, false);
		s.flutes = true;
		classical::ColumnProfile profile;
		const std::unique_ptr<Mesh> m = BuildClassicalColumnMesh (s, &profile);
		ASSERT_TRUE (profile.flutes.has_value ());
		const double H = order.general.shaft_M * order.partsPerModule * static_cast<double> (s.slenderness);
		const double R = order.general.lowerDiameter_p / 2.0;
		int count = 0;
		EXPECT_LT (WorstConeDeviation (profile, AnchorsOf (s).shaftFoot, H, R, order.general.upperDiameter_p / 2.0, count),
		           1e-9 * R);
		int fluted = 0;
		for (const classical::ProfileVertex &v : profile.vertices)
			fluted += v.member == -1 && v.ring.shape == classical::RingShape::Fluted;
		EXPECT_GT (fluted, 0);
		const MeshValidationReport r = ValidateMesh (*m);
		EXPECT_TRUE (r.IsValid ());
		EXPECT_EQ (r.components, 1u);
	}
}

// Aux bornes de l'elancement, avec et sans entasis : chaque colonne disponible
// aux defauts reste disponible et un solide ferme valide d'une composante.
// La disponibilite ne depend donc pas de la forme du fut.
TEST (TEST_cgarchi_classical_shaft_shape, every_available_column_stays_a_closed_valid_solid)
{
	for (const Config &c : AvailableColumns ())
		for (const float s : {kClassicalSlendernessMin, kClassicalSlendernessMax})
			for (const bool entasis : {true, false})
			{
				SCOPED_TRACE (Label (c) + " " + std::to_string (s) + (entasis ? " entasis" : " tronconique"));
				std::unique_ptr<Mesh> m;
				ASSERT_NO_THROW (m = BuildClassicalColumnMesh (SettingsOf (c, s, entasis)));
				const MeshValidationReport r = ValidateMesh (*m);
				EXPECT_TRUE (r.IsValid ());
				EXPECT_EQ (r.components, 1u);
				EXPECT_GT (r.signedVolume, 0.0);
			}
}

// Les colonnes indisponibles aux defauts le restent a toute forme du fut.
TEST (TEST_cgarchi_classical_shaft_shape, unavailable_columns_stay_unavailable)
{
	const std::vector<Config> available = AvailableColumns ();
	int refused = 0;
	for (int src = 0; src < classical::kOrderSourceCount; ++src)
		for (int o = 0; o < classical::kOrderCount; ++o)
		{
			const Config c {static_cast<classical::OrderSource> (src), static_cast<classical::Order> (o)};
			if (std::any_of (available.begin (), available.end (),
			                 [&] (const Config &a) { return a.source == c.source && a.order == c.order; }))
				continue;
			++refused;
			for (const float s : {kClassicalSlendernessMin, kClassicalSlendernessMax})
				for (const bool entasis : {true, false})
					EXPECT_THROW (BuildClassicalColumnMesh (SettingsOf (c, s, entasis)), std::invalid_argument)
					    << classical::OrderSourceKey (c.source) << " " << o;
		}
	EXPECT_GT (refused, 0);
}

// Un elancement non fini ou non positif est refuse par la construction ; la
// forme parametree le borne.
TEST (TEST_cgarchi_classical_shaft_shape, a_non_positive_or_non_finite_slenderness_is_refused)
{
	const Config c {classical::OrderSource::Vignole, classical::Order::Doric};
	for (const float s : {0.f, -1.f, std::nanf (""), INFINITY})
	{
		SCOPED_TRACE (s);
		EXPECT_THROW (BuildClassicalColumnMesh (SettingsOf (c, s)), std::invalid_argument);
		EXPECT_THROW (classical::ShaftProfile (DataOf (c), s), std::invalid_argument);
	}
	EXPECT_NO_THROW (BuildClassicalColumnMesh (SettingsOf (c, 0.5f)));
}

// La colonnade partage les deux reglages : ses colonnes sont celles de
// BuildClassicalColumnMesh, et l'entablement se pose sur elles.
TEST (TEST_cgarchi_classical_shaft_shape, the_colonnade_follows_slenderness_and_entasis)
{
	const auto build = [] (float slenderness, bool entasis) {
		auto colonnade = std::make_unique<ParameterizedClassicalColonnade> ();
		for (Parameter &p : colonnade->GetParameters ())
		{
			if (p.GetName () == "Order") p.SetInt (static_cast<int> (classical::Order::Ionic));
			else if (p.GetName () == "Columns") p.SetInt (2);
			else if (p.GetName () == "Volutes") p.SetBool (false);
			else if (p.GetName () == "Slenderness") p.SetFloat (slenderness);
			else if (p.GetName () == "Entasis") p.SetBool (entasis);
		}
		colonnade->Regenerate ();
		EXPECT_TRUE (colonnade->LastError ().empty ()) << colonnade->LastError ();
		return colonnade;
	};
	const auto base = build (1.f, true);
	const auto tall = build (kClassicalSlendernessMax, true);
	const auto straight = build (1.f, false);
	const MeshValidationReport rb = ValidateMesh (*base->GetMesh ()), rt = ValidateMesh (*tall->GetMesh ());
	const classical::OrderData &order = classical::ClassicalOrders ().Get (classical::Order::Ionic);
	EXPECT_NEAR (rt.bbMax[2] - rb.bbMax[2], (static_cast<double> (kClassicalSlendernessMax) - 1.0) * order.general.shaft_M, 1e-4);
	EXPECT_EQ (straight->GetMesh ()->GetNFaces (), base->GetMesh ()->GetNFaces ());
	bool differs = false;
	for (unsigned v = 0; v < base->GetMesh ()->GetNVertices () && !differs; ++v)
	{
		float a[3], b[3];
		base->GetMesh ()->GetVertex (v, a);
		straight->GetMesh ()->GetVertex (v, b);
		differs = a[0] != b[0] || a[1] != b[1] || a[2] != b[2];
	}
	EXPECT_TRUE (differs);
}
