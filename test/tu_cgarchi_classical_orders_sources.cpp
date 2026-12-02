#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <functional>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include <cgarchi/classical_orders.h>
#include <cgarchi/classical_orders_data.h>
#include <cgarchi/classical_profile.h>

// ===========================================================================
//  Sources multiples des cinq ordres : lecture par auteur
//  (plan_implementation_sources.md, E1)
// ===========================================================================

using namespace cgarchi::classical;
using json = nlohmann::json;

namespace
{

constexpr OrderSource kAuthors[] = {OrderSource::Vitruve, OrderSource::Serlio, OrderSource::Palladio,
	                                OrderSource::Scamozzi};

// Version attendue du fichier d'un auteur : la matrice de disponibilite est
// figee pour ces versions.
const char *ExpectedVersion (OrderSource source)
{
	return source == OrderSource::Scamozzi ? "2026-12-02.2" : "2026-11-29.1";
}

json AuthorDocument (OrderSource source)
{
	return json::parse (std::string (cgarchi::ClassicalOrdersJson (source)));
}

// Message de l'exception levee par la lecture de `document`, vide si elle passe.
std::string ReadError (OrderSource source, const json &document)
{
	try
	{
		ParseAuthorOrders (source, document.dump ());
	}
	catch (const std::runtime_error &error)
	{
		return error.what ();
	}
	return {};
}

// Disponibilite d'une configuration, deduite des blocs charges et des lacunes.
struct Availability
{
	bool column = false;
	bool pedestal = false;
	bool entablature = false;
};

Availability AvailabilityOf (const OrderData &o)
{
	Availability a;
	a.column = o.FindBlock ("base") && o.FindBlock ("fut_haut") && o.FindBlock ("chapiteau") && !o.FindGap (kShaftGapBlock);
	a.pedestal = a.column && o.FindBlock ("piedestal");
	a.entablature = a.column && o.FindBlock ("architrave") && o.FindBlock ("frise") &&
	                (o.FindBlock ("corniche") || o.FindBlock ("corniche_denticules"));
	return a;
}

// Ligne de la matrice : « C P E » (tiret si indisponible), puis chaque lacune
// « bloc=raison @chemin ».
std::string MatrixLine (const OrdersData &data, Order order)
{
	const OrderData *o = data.Find (order);
	if (!o)
		return "absent";
	const Availability a = AvailabilityOf (*o);
	std::string line = std::string (a.column ? "C" : "-") + (a.pedestal ? "P" : "-") + (a.entablature ? "E" : "-");
	for (const BlockGap &g : o->gaps)
		line += " | " + g.block + "=" + g.reason + " @" + g.path;
	return line;
}

double SumInModule (const Block &b)
{
	double h = 0.0;
	for (const Member &m : b.members)
		if (!b.IsOutsideModule (m))
			h += m.h;
	return h;
}

bool Near (double a, double b)
{
	return std::fabs (a - b) <= 1e-9 * std::max (1.0, std::fabs (b));
}

// Ecarts geometriques d'une colonne disponible : base dans le module + fut +
// chapiteau = colonne ; fut_haut a la distance du rayon du haut ; base a celle
// du rayon du bas.
std::vector<std::string> GeometryViolations (const OrderData &o)
{
	std::vector<std::string> violations;
	const Block &base = *o.FindBlock ("base");
	const Block &top = *o.FindBlock ("fut_haut");
	const Block &capital = *o.FindBlock ("chapiteau");
	const double P = o.partsPerModule;
	const double stack = SumInModule (base) + o.general.shaft_M * P + SumInModule (capital);
	if (!Near (stack, o.general.column_M * P))
		violations.push_back ("base + fut + chapiteau " + std::to_string (stack) + " != colonne " +
		                      std::to_string (o.general.column_M * P));
	if (!Near (top.axisDistance, o.general.upperDiameter_p / 2.0))
		violations.push_back ("fut_haut.distance_axe " + std::to_string (top.axisDistance) + " != rayon du haut " +
		                      std::to_string (o.general.upperDiameter_p / 2.0));
	if (!Near (base.axisDistance, o.general.lowerDiameter_p / 2.0))
		violations.push_back ("base.distance_axe " + std::to_string (base.axisDistance) + " != rayon du bas " +
		                      std::to_string (o.general.lowerDiameter_p / 2.0));
	return violations;
}

const OrdersData &Data (OrderSource source)
{
	return ClassicalOrders (source);
}

}  // namespace

// ---------------------------------------------------------------------------
//  Sources et fichiers
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_classical_orders_sources, the_source_keys_round_trip)
{
	for (int i = 0; i < kOrderSourceCount; ++i)
	{
		const OrderSource source = static_cast<OrderSource> (i);
		ASSERT_EQ (OrderSourceFromKey (OrderSourceKey (source)), source) << OrderSourceKey (source);
	}
	EXPECT_STREQ (OrderSourceKey (OrderSource::Vignole), "vignole");
	EXPECT_STREQ (OrderSourceKey (OrderSource::Scamozzi), "scamozzi");
	EXPECT_FALSE (OrderSourceFromKey ("inconnu").has_value ());
	EXPECT_FALSE (OrderSourceFromKey ("").has_value ());
	EXPECT_EQ (SourceOrderLabel (OrderSource::Scamozzi, Order::Composite), "scamozzi composite (romano)");
	EXPECT_EQ (SourceOrderLabel (OrderSource::Palladio, Order::Composite), "palladio composite");
}

TEST (TEST_cgarchi_classical_orders_sources, every_author_file_is_read_and_marked_with_its_source)
{
	EXPECT_EQ (Data (OrderSource::Vignole).source, OrderSource::Vignole);
	EXPECT_EQ (Data (OrderSource::Vignole).version, "2026-11-05.1");
	EXPECT_EQ (&Data (OrderSource::Vignole), &ClassicalOrders ());
	for (const OrderSource source : kAuthors)
	{
		SCOPED_TRACE (OrderSourceKey (source));
		const OrdersData &data = Data (source);
		EXPECT_EQ (data.source, source);
		EXPECT_EQ (data.version, ExpectedVersion (source));
		for (const std::optional<OrderData> &o : data.orders)
			if (o)
				EXPECT_EQ (o->source, source) << o->key;
	}
	// Ordre null : absent, refuse par Get en nommant la source.
	EXPECT_EQ (Data (OrderSource::Vitruve).Find (Order::Composite), nullptr);
	try
	{
		Data (OrderSource::Vitruve).Get (Order::Composite);
		ADD_FAILURE () << "Get d'un ordre absent doit lever";
	}
	catch (const std::invalid_argument &error)
	{
		EXPECT_NE (std::string (error.what ()).find ("vitruve composite : ordre absent"), std::string::npos) << error.what ();
	}
	EXPECT_NE (Data (OrderSource::Vitruve).Find (Order::Corinthian), nullptr);
}

TEST (TEST_cgarchi_classical_orders_sources, vignole_is_not_read_as_an_author)
{
	EXPECT_THROW (ParseAuthorOrders (OrderSource::Vignole, cgarchi::ClassicalOrdersJson ()), std::invalid_argument);
	// Positif : le meme lecteur accepte un auteur.
	EXPECT_NO_THROW (ParseAuthorOrders (OrderSource::Serlio, cgarchi::ClassicalOrdersJson (OrderSource::Serlio)));
	// Les fichiers d'auteur n'ont pas le format de Vignole.
	try
	{
		ParseClassicalOrders (cgarchi::ClassicalOrdersJson (OrderSource::Serlio));
		ADD_FAILURE () << "le lecteur de Vignole doit refuser un fichier d'auteur";
	}
	catch (const std::runtime_error &error)
	{
		EXPECT_EQ (std::string (error.what ()).rfind ("vignole_cinq_ordres.json /", 0), 0u) << error.what ();
	}
}

// ---------------------------------------------------------------------------
//  Matrice de disponibilite, figee pour la version des fichiers
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_classical_orders_sources, the_availability_matrix_is_frozen_for_the_embedded_versions)
{
	// Une nouvelle version des donnees impose de revoir la matrice.
	for (const OrderSource source : kAuthors)
		ASSERT_EQ (Data (source).version, ExpectedVersion (source)) << OrderSourceKey (source);
	ASSERT_EQ (Data (OrderSource::Vignole).version, "2026-11-05.1");

	const std::vector<std::pair<std::string, std::string>> expected = {
		{"vignole toscan", "CPE"},
		{"vignole dorique", "CPE"},
		{"vignole ionique", "CPE"},
		{"vignole corinthien", "CPE"},
		{"vignole composite", "CPE"},
		{"vitruve toscan",
		 "---"
		  " | corniche=distance_axe null @/ordres/toscan/blocs/corniche/distance_axe"
		  " | frise=bloc null @/ordres/toscan/blocs/frise"
		  " | architrave=hauteur null @/ordres/toscan/blocs/architrave/membres[0]/h"
		  " | fut_haut=membres vides @/ordres/toscan/blocs/fut_haut/membres"
		  " | piedestal=bloc null @/ordres/toscan/blocs/piedestal"},
		{"vitruve dorique",
		 "---"
		  " | frise=saillie null @/ordres/dorique/blocs/frise/membres[0]/saillie"
		  " | base=bloc null @/ordres/dorique/blocs/base"
		  " | piedestal=bloc null @/ordres/dorique/blocs/piedestal"},
		{"vitruve ionique",
		 "---"
		  " | piedestal=bloc null @/ordres/ionique/blocs/piedestal"
		  " | fut=fut_haut sans listel au bas : conges du fut impossibles @/ordres/ionique/blocs/fut_haut/membres[0]"},
		{"vitruve corinthien",
		 "---"
		  " | chapiteau=saillie null @/ordres/corinthien/blocs/chapiteau/membres[0]/saillie"
		  " | piedestal=bloc null @/ordres/corinthien/blocs/piedestal"
		  " | fut=fut_haut sans listel au bas : conges du fut impossibles @/ordres/corinthien/blocs/fut_haut/membres[0]"},
		{"vitruve composite", "absent"},
		{"serlio toscan",
		 "C-E"
		  " | piedestal=saillie null @/ordres/toscan/blocs/piedestal/membres[0]/saillie"},
		{"serlio dorique",
		 "C-E"
		  " | piedestal=saillie null @/ordres/dorique/blocs/piedestal/membres[0]/saillie"},
		{"serlio ionique",
		 "---"
		  " | fut_haut=membres vides @/ordres/ionique/blocs/fut_haut/membres"
		  " | piedestal=saillie null @/ordres/ionique/blocs/piedestal/membres[0]/saillie"},
		{"serlio corinthien",
		 "---"
		  " | chapiteau=saillie null @/ordres/corinthien/blocs/chapiteau/membres[0]/saillie"
		  " | fut_haut=membres vides @/ordres/corinthien/blocs/fut_haut/membres"
		  " | piedestal=saillie null @/ordres/corinthien/blocs/piedestal/membres[0]/saillie"},
		{"serlio composite",
		 "---"
		  " | corniche=saillie null @/ordres/composite/blocs/corniche/membres[0]/saillie"
		  " | architrave=saillie null @/ordres/composite/blocs/architrave/membres[0]/saillie"
		  " | chapiteau=saillie null @/ordres/composite/blocs/chapiteau/membres[0]/saillie"
		  " | fut_haut=membres vides @/ordres/composite/blocs/fut_haut/membres"
		  " | piedestal=saillie null @/ordres/composite/blocs/piedestal/membres[0]/saillie"},
		{"palladio toscan",
		 "CP-"
		  " | corniche=membres vides @/ordres/toscan/blocs/corniche/membres"
		  " | frise=membres vides @/ordres/toscan/blocs/frise/membres"},
		{"palladio dorique",
		 "---"
		  " | architrave=saillie null @/ordres/dorique/blocs/architrave/membres[1]/saillie"
		  " | fut=hauteur du fut : intervalle \"13/2 \xC3\xA0" " 7\" @/ordres/dorique/general/colonne_sans_base_chapiteau_D"},
		{"palladio ionique",
		 "---"
		  " | architrave=saillie null @/ordres/ionique/blocs/architrave/membres[3]/saillie"
		  " | fut_haut=saillie null @/ordres/ionique/blocs/fut_haut/membres[0]/saillie"
		  " | piedestal=saillie null @/ordres/ionique/blocs/piedestal/membres[1]/saillie"},
		{"palladio corinthien",
		 "---"
		  " | corniche=saillie null @/ordres/corinthien/blocs/corniche/membres[5]/saillie"
		  " | architrave=saillie null @/ordres/corinthien/blocs/architrave/membres[0]/saillie"
		  " | chapiteau=saillie null @/ordres/corinthien/blocs/chapiteau/membres[0]/saillie"},
		{"palladio composite",
		 "---"
		  " | corniche=saillie null @/ordres/composite/blocs/corniche/membres[0]/saillie"
		  " | architrave=saillie null @/ordres/composite/blocs/architrave/membres[0]/saillie"
		  " | chapiteau=saillie null @/ordres/composite/blocs/chapiteau/membres[0]/saillie"
		  " | fut_haut=saillie null @/ordres/composite/blocs/fut_haut/membres[0]/saillie"
		  " | base=saillie null @/ordres/composite/blocs/base/membres[1]/saillie"
		  " | piedestal=saillie null @/ordres/composite/blocs/piedestal/membres[6]/saillie"},
		// Scamozzi 2026-12-02.2 : aucune lacune, sept blocs dans chaque ordre,
		// chapiteaux corinthien et romain en noyau/enveloppe.
		{"scamozzi toscan", "CPE"},
		{"scamozzi dorique", "CPE"},
		{"scamozzi ionique", "CPE"},
		{"scamozzi corinthien", "CPE"},
		{"scamozzi composite (romano)", "CPE"},
	};
	std::vector<std::pair<std::string, std::string>> obtained;
	for (int s = 0; s < kOrderSourceCount; ++s)
		for (int i = 0; i < kOrderCount; ++i)
		{
			const OrderSource source = static_cast<OrderSource> (s);
			obtained.emplace_back (SourceOrderLabel (source, static_cast<Order> (i)),
			                       MatrixLine (Data (source), static_cast<Order> (i)));
		}
	ASSERT_EQ (obtained.size (), expected.size ());
	for (std::size_t row = 0; row < expected.size (); ++row)
	{
		EXPECT_EQ (obtained[row].first, expected[row].first);
		EXPECT_EQ (obtained[row].second, expected[row].second) << obtained[row].first;
	}
}

// ---------------------------------------------------------------------------
//  Unites et grandeurs generales (table des cles par auteur)
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_classical_orders_sources, parts_per_module_is_half_the_parts_per_diameter)
{
	struct Row { OrderSource source; Order order; int partsPerModule; };
	const Row rows[] = {
		{OrderSource::Vitruve, Order::Tuscan, 126},   {OrderSource::Vitruve, Order::Doric, 42},
		{OrderSource::Vitruve, Order::Ionic, 126},    {OrderSource::Serlio, Order::Tuscan, 180},
		{OrderSource::Serlio, Order::Composite, 180}, {OrderSource::Palladio, Order::Tuscan, 30},
		{OrderSource::Palladio, Order::Doric, 30},    {OrderSource::Scamozzi, Order::Composite, 30},
	};
	for (const Row &r : rows)
	{
		const OrderData &o = Data (r.source).Get (r.order);
		EXPECT_EQ (o.partsPerModule, r.partsPerModule) << SourceOrderLabel (r.source, r.order);
		EXPECT_EQ (o.general.lowerDiameter_p, 2.0 * r.partsPerModule) << SourceOrderLabel (r.source, r.order);
	}
}

TEST (TEST_cgarchi_classical_orders_sources, the_general_adapter_reads_the_keys_of_each_author)
{
	struct Row { OrderSource source; Order order; double shaft_M, upper_p, column_M; };
	const Row rows[] = {
		{OrderSource::Palladio, Order::Tuscan, 12.0, 45.0, 14.0},              // colonne_sans_base_chapiteau_D, diam_sup_min
		{OrderSource::Serlio, Order::Tuscan, 10.0, 270.0, 12.0},               // fut_D, diam_sup_D x 360
		{OrderSource::Serlio, Order::Doric, 12.0, 300.0, 14.0},
		{OrderSource::Vitruve, Order::Ionic, 46.0 / 3.0, 2772.0 / 13.0, 17.0}, // diminution 11/13 x 252
		{OrderSource::Scamozzi, Order::Ionic, 127.0 / 8.0, 50.0, 35.0 / 2.0},  // fut_sans_base_ni_chapiteau.D
	};
	for (const Row &r : rows)
	{
		SCOPED_TRACE (SourceOrderLabel (r.source, r.order));
		const OrderGeneral &g = Data (r.source).Get (r.order).general;
		EXPECT_TRUE (Near (g.shaft_M, r.shaft_M)) << g.shaft_M;
		EXPECT_TRUE (Near (g.upperDiameter_p, r.upper_p)) << g.upperDiameter_p;
		EXPECT_TRUE (Near (g.column_M, r.column_M)) << g.column_M;
		EXPECT_TRUE (std::isnan (g.intercolumniation_M));
	}
	// Intervalles « 15/2 a 8 » et « 13/2 a 7 » : pas de valeur.
	const OrderGeneral &doric = Data (OrderSource::Palladio).Get (Order::Doric).general;
	EXPECT_TRUE (std::isnan (doric.column_M));
	EXPECT_TRUE (std::isnan (doric.shaft_M));
	// Sommes des blocs charges ; bloc en lacune : NaN.
	const OrderGeneral &tuscan = Data (OrderSource::Palladio).Get (Order::Tuscan).general;
	EXPECT_TRUE (Near (tuscan.base_M, 1.0));
	EXPECT_TRUE (Near (tuscan.capital_M, 1.0));
	EXPECT_TRUE (Near (tuscan.pedestal_M, 2.0));
	EXPECT_TRUE (std::isnan (tuscan.entablature_M));
	EXPECT_TRUE (Near (Data (OrderSource::Serlio).Get (Order::Tuscan).general.entablature_M, 3.0));
}

TEST (TEST_cgarchi_classical_orders_sources, authors_use_the_diminution_method_of_vignole_for_each_order)
{
	for (const OrderSource source : kAuthors)
		for (int i = 0; i < kOrderCount; ++i)
		{
			const OrderData *o = Data (source).Find (static_cast<Order> (i));
			if (!o)
				continue;
			const DiminutionMethod vignole = Data (OrderSource::Vignole).Get (o->order).general.diminution;
			EXPECT_EQ (o->general.diminution, vignole) << SourceOrderLabel (source, o->order);
		}
}

// ---------------------------------------------------------------------------
//  Controles « somme des hauteurs » et « saillie maximale »
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_classical_orders_sources, every_computable_control_of_the_authors_matches)
{
	struct Row { OrderSource source; std::size_t controls, computable; };
	const Row rows[] = {
		{OrderSource::Vitruve, 29u, 17u},
		{OrderSource::Serlio, 39u, 25u},
		{OrderSource::Palladio, 42u, 19u},
		// Scamozzi : 30 sommes des hauteurs et 2 saillies maximales recalculees ;
		// les 5 controles « architrave + frise + corniche = entablement du resume »
		// n'ont pas de recalcul.
		{OrderSource::Scamozzi, 37u, 32u},
	};
	for (const Row &r : rows)
	{
		SCOPED_TRACE (OrderSourceKey (r.source));
		const OrdersData &data = Data (r.source);
		ASSERT_EQ (data.controls.size (), r.controls);
		std::size_t computable = 0;
		for (const ControlCheck &c : RecomputeControls (data))
		{
			if (!c.computable)
				continue;
			++computable;
			EXPECT_TRUE (c.matches) << c.control->order << "/" << c.control->block << " " << c.control->label
			                        << " : attendu " << c.expected << ", recalcule " << c.recomputed;
		}
		EXPECT_EQ (computable, r.computable);
	}
}

TEST (TEST_cgarchi_classical_orders_sources, an_altered_author_height_makes_its_control_diverge)
{
	// Base toscane de Palladio : tore H, h 25/2 -> 27/2. Le controle « somme des
	// hauteurs » de la base (30) doit diverger, et lui seul.
	json document = AuthorDocument (OrderSource::Palladio);
	json &torus = document["ordres"]["toscan"]["blocs"]["base"]["membres"][1];
	ASSERT_EQ (torus["forme"], "tore");
	ASSERT_EQ (torus["h"]["f"], "25/2");
	torus["h"]["f"] = "27/2";
	const OrdersData data = ParseAuthorOrders (OrderSource::Palladio, document.dump ());
	std::size_t diverging = 0;
	for (const ControlCheck &c : RecomputeControls (data))
		if (c.computable && !c.matches)
		{
			++diverging;
			EXPECT_EQ (c.control->order, "toscan");
			EXPECT_EQ (c.control->block, "base");
			EXPECT_EQ (c.control->label, "somme des hauteurs");
			EXPECT_TRUE (Near (c.recomputed, 31.0)) << c.recomputed;
		}
	EXPECT_EQ (diverging, 1u);
}

// ---------------------------------------------------------------------------
//  Coherence geometrique des colonnes disponibles (reserve R2)
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_classical_orders_sources, every_available_column_is_geometrically_coherent)
{
	std::size_t columns = 0;
	for (int s = 0; s < kOrderSourceCount; ++s)
		for (int i = 0; i < kOrderCount; ++i)
		{
			const OrderSource source = static_cast<OrderSource> (s);
			const OrderData *o = Data (source).Find (static_cast<Order> (i));
			if (!o || !AvailabilityOf (*o).column)
				continue;
			++columns;
			for (const std::string &v : GeometryViolations (*o))
				ADD_FAILURE () << SourceOrderLabel (source, o->order) << " : " << v;
		}
	// Vignole 5, Palladio toscan, Serlio toscan et dorique, Scamozzi 5.
	EXPECT_EQ (columns, 13u);
}

TEST (TEST_cgarchi_classical_orders_sources, every_loaded_shaft_top_sits_at_the_upper_radius_of_its_author)
{
	// Diametre du haut lu par la table des cles (rapport « diminution » chez
	// Vitruve) contre le rayon ecrit dans le fut_haut, sur tout fut_haut charge,
	// colonne disponible ou non.
	std::size_t shafts = 0;
	for (const OrderSource source : kAuthors)
		for (int i = 0; i < kOrderCount; ++i)
		{
			const OrderData *o = Data (source).Find (static_cast<Order> (i));
			const Block *top = o ? o->FindBlock ("fut_haut") : nullptr;
			if (!top || std::isnan (o->general.upperDiameter_p))
				continue;
			++shafts;
			EXPECT_TRUE (Near (top->axisDistance, o->general.upperDiameter_p / 2.0))
				<< SourceOrderLabel (source, o->order) << " : " << top->axisDistance << " != " << o->general.upperDiameter_p / 2.0;
		}
	// Vitruve dorique, ionique, corinthien ; Serlio toscan, dorique ; Palladio
	// toscan, dorique, corinthien ; Scamozzi 5.
	EXPECT_EQ (shafts, 13u);
}

TEST (TEST_cgarchi_classical_orders_sources, the_coherence_check_sees_an_altered_shaft_or_radius)
{
	// Positif : le document d'origine est coherent.
	json document = AuthorDocument (OrderSource::Serlio);
	EXPECT_TRUE (GeometryViolations (ParseAuthorOrders (OrderSource::Serlio, document.dump ()).Get (Order::Tuscan)).empty ());
	// Fut de 5 D -> 11/2 D : la pile ne fait plus la colonne.
	ASSERT_EQ (document["ordres"]["toscan"]["general"]["fut_D"], "5");
	document["ordres"]["toscan"]["general"]["fut_D"] = "11/2";
	EXPECT_EQ (GeometryViolations (ParseAuthorOrders (OrderSource::Serlio, document.dump ()).Get (Order::Tuscan)).size (), 1u);
	// fut_haut ecarte du rayon du haut.
	json shifted = AuthorDocument (OrderSource::Palladio);
	json &axis = shifted["ordres"]["toscan"]["blocs"]["fut_haut"]["distance_axe"];
	ASSERT_EQ (axis["f"], "45/2");
	axis["f"] = "23";
	EXPECT_EQ (GeometryViolations (ParseAuthorOrders (OrderSource::Palladio, shifted.dump ()).Get (Order::Tuscan)).size (), 1u);
}

// ---------------------------------------------------------------------------
//  Plans : regle positionnelle (Q1)
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_classical_orders_sources, the_positional_plan_rule_reproduces_vignole_tuscan_and_doric)
{
	std::size_t members = 0;
	for (const Order order : {Order::Tuscan, Order::Doric})
		for (const Block &b : Data (OrderSource::Vignole).Get (order).blocks)
		{
			std::vector<MouldingForm> forms;
			for (const Member &m : b.members)
				forms.push_back (m.form);
			const PositionalPlans plans = PositionalMemberPlans (b.key, forms);
			EXPECT_EQ (plans.block, b.plan) << OrderKey (order) << "/" << b.key;
			ASSERT_EQ (plans.members.size (), b.members.size ());
			for (std::size_t i = 0; i < b.members.size (); ++i, ++members)
				EXPECT_EQ (plans.members[i], b.members[i].plan) << OrderKey (order) << "/" << b.key << "/" << b.members[i].name;
		}
	EXPECT_GT (members, 0u);
}

TEST (TEST_cgarchi_classical_orders_sources, author_members_take_their_plan_from_their_position)
{
	const auto plans = [] (const Block &b) {
		std::vector<PlanForm> result;
		for (const Member &m : b.members)
			result.push_back (m.plan);
		return result;
	};
	const OrderData &serlio = Data (OrderSource::Serlio).Get (Order::Tuscan);
	// Base : la plinthe (dernier « face »), ronde chez Serlio, est mise au carre.
	EXPECT_EQ (plans (*serlio.FindBlock ("base")),
	           (std::vector<PlanForm> {PlanForm::Revolution, PlanForm::Revolution, PlanForm::Square}));
	EXPECT_TRUE (serlio.FindBlock ("base")->members.back ().planOverridden);
	// Chapiteau : carre jusqu'a l'abaque inclus, revolution dessous.
	EXPECT_EQ (plans (*serlio.FindBlock ("chapiteau")),
	           (std::vector<PlanForm> {PlanForm::Square, PlanForm::Revolution, PlanForm::Revolution, PlanForm::Revolution}));
	EXPECT_EQ (serlio.FindBlock ("chapiteau")->plan, PlanForm::Revolution);
	EXPECT_EQ (serlio.FindBlock ("fut_haut")->plan, PlanForm::Revolution);
	for (const char *key : {"architrave", "frise", "corniche"})
	{
		EXPECT_EQ (serlio.FindBlock (key)->plan, PlanForm::Linear) << key;
		for (const PlanForm p : plans (*serlio.FindBlock (key)))
			EXPECT_EQ (p, PlanForm::Linear) << key;
	}
	const Block &pedestal = *Data (OrderSource::Palladio).Get (Order::Tuscan).FindBlock ("piedestal");
	EXPECT_EQ (pedestal.plan, PlanForm::Square);
	EXPECT_EQ (plans (pedestal), std::vector<PlanForm> (pedestal.members.size (), PlanForm::Square));
}

// ---------------------------------------------------------------------------
//  Lecture stricte : cas negatifs
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_classical_orders_sources, unreadable_author_data_is_refused_with_file_and_path)
{
	const json original = AuthorDocument (OrderSource::Palladio);
	// Positif : le document d'origine passe.
	EXPECT_EQ (ReadError (OrderSource::Palladio, original), "");
	const auto refused = [&] (const std::string &what, const std::function<void (json &)> &alter,
	                          const std::string &expected) {
		SCOPED_TRACE (what);
		json document = original;
		alter (document);
		const std::string error = ReadError (OrderSource::Palladio, document);
		EXPECT_EQ (error.rfind ("palladio_cinq_ordres.json ", 0), 0u) << error;
		EXPECT_NE (error.find (expected), std::string::npos) << error;
	};
	const std::string base = "/ordres/toscan/blocs/base";
	refused ("unite retiree", [] (json &d) { d["ordres"]["toscan"].erase ("unite"); }, "/ordres/toscan/unite : champ manquant");
	refused ("parties_par_D impair", [] (json &d) { d["ordres"]["toscan"]["unite"]["parties_par_D"] = 59; },
	         "/ordres/toscan/unite/parties_par_D : entier pair positif attendu");
	// 4294967356 = 2^32 + 60 : tronque en int, il se lirait 60, la valeur attendue.
	refused ("parties_par_D au-dela de int",
	         [] (json &d) { d["ordres"]["toscan"]["unite"]["parties_par_D"] = 4294967356ull; },
	         "/ordres/toscan/unite/parties_par_D : valeur 4294967356 au-dela de 100000");
	refused ("parties_par_D au-dela de int64",
	         [] (json &d) { d["ordres"]["toscan"]["unite"]["parties_par_D"] = 18446744073709551614ull; },
	         "/ordres/toscan/unite/parties_par_D : entier pair positif attendu");
	refused ("parties_par_D au-dela de la borne", [] (json &d) { d["ordres"]["toscan"]["unite"]["parties_par_D"] = 100002; },
	         "/ordres/toscan/unite/parties_par_D : valeur 100002 au-dela de 100000");
	refused ("h en chaine", [] (json &d) { d["ordres"]["toscan"]["blocs"]["base"]["membres"][2]["h"] = "15"; },
	         base + "/membres[2]/h : objet attendu");
	refused ("forme inconnue", [] (json &d) { d["ordres"]["toscan"]["blocs"]["base"]["membres"][2]["forme"] = "xyz"; },
	         base + "/membres[2]/forme : forme de moulure inconnue \"xyz\"");
	refused ("f illisible", [] (json &d) { d["ordres"]["toscan"]["blocs"]["base"]["membres"][2]["h"]["f"] = "quinze"; },
	         base + "/membres[2]/h/f : nombre illisible");
	refused ("jeu de cles de saillie", [] (json &d) {
		json &s = d["ordres"]["toscan"]["blocs"]["base"]["membres"][2]["saillie"];
		s["x"] = s["s"];
		s.erase ("s");
	}, base + "/membres[2]/saillie : jeu de cles de saillie inconnu");
	refused ("bloc inconnu", [] (json &d) {
		json &o = d["ordres"]["toscan"];
		o["blocs"]["socle"] = o["blocs"]["base"];
		o["ordre_des_blocs_de_haut_en_bas"].push_back ("socle");
	}, "/ordres/toscan/ordre_des_blocs_de_haut_en_bas : bloc inconnu \"socle\"");
	refused ("general illisible", [] (json &d) { d["ordres"]["toscan"]["general"]["diam_sup_min"] = "quarante-cinq"; },
	         "/ordres/toscan/general/diam_sup_min : nombre illisible");
	refused ("general retire", [] (json &d) { d["ordres"]["toscan"]["general"].erase ("diam_sup_min"); },
	         "/ordres/toscan/general/diam_sup_min : champ manquant");
}

TEST (TEST_cgarchi_classical_orders_sources, a_lacuna_withdraws_its_block_and_is_never_read_as_zero)
{
	const json original = AuthorDocument (OrderSource::Palladio);
	const auto read = [] (const json &d) { return ParseAuthorOrders (OrderSource::Palladio, d.dump ()).Get (Order::Tuscan); };
	ASSERT_NE (read (original).FindBlock ("base"), nullptr);
	ASSERT_EQ (read (original).FindGap ("base"), nullptr);
	const auto expectGap = [&] (const std::string &what, const std::function<void (json &)> &alter, const std::string &path,
	                            const std::string &reason) {
		SCOPED_TRACE (what);
		json document = original;
		alter (document);
		const OrderData o = read (document);
		EXPECT_EQ (o.FindBlock ("base"), nullptr);
		const BlockGap *gap = o.FindGap ("base");
		ASSERT_NE (gap, nullptr);
		EXPECT_EQ (gap->path, path);
		EXPECT_EQ (gap->reason, reason);
		EXPECT_FALSE (AvailabilityOf (o).column);
	};
	const std::string base = "/ordres/toscan/blocs/base";
	expectGap ("base null", [] (json &d) { d["ordres"]["toscan"]["blocs"]["base"] = nullptr; }, base, "bloc null");
	expectGap ("membres vides", [] (json &d) { d["ordres"]["toscan"]["blocs"]["base"]["membres"] = json::array (); },
	           base + "/membres", "membres vides");
	expectGap ("f et v null",
	           [] (json &d) { d["ordres"]["toscan"]["blocs"]["base"]["membres"][2]["h"] = {{"v", nullptr}, {"f", nullptr}}; },
	           base + "/membres[2]/h", "hauteur null");
	expectGap ("statut null", [] (json &d) { d["ordres"]["toscan"]["blocs"]["base"]["membres"][2]["statut_h"] = nullptr; },
	           base + "/membres[2]/h", "hauteur null");
	expectGap ("saillie partielle",
	           [] (json &d) { d["ordres"]["toscan"]["blocs"]["base"]["membres"][1]["saillie"]["s_max"] = nullptr; },
	           base + "/membres[1]/saillie", "saillie null");
	expectGap ("distance_axe null", [] (json &d) { d["ordres"]["toscan"]["blocs"]["base"]["distance_axe"] = nullptr; },
	           base + "/distance_axe", "distance_axe null");
	// Statut null dans l'objet valeur : lacune, la valeur ecrite n'est pas lue.
	expectGap ("statut null de distance_axe",
	           [] (json &d) { d["ordres"]["toscan"]["blocs"]["base"]["distance_axe"]["statut"] = nullptr; },
	           base + "/distance_axe", "distance_axe : statut null");
	expectGap ("statut null de hauteur_totale", [] (json &d) {
		d["ordres"]["toscan"]["blocs"]["base"]["hauteur_totale"] = {{"v", 60.0}, {"f", "60"}, {"statut", nullptr}};
	}, base + "/hauteur_totale", "hauteur_totale : statut null");
	expectGap ("statut null d'une hauteur de membre",
	           [] (json &d) { d["ordres"]["toscan"]["blocs"]["base"]["membres"][2]["h"]["statut"] = nullptr; },
	           base + "/membres[2]/h", "hauteur null");
	// Un statut renseigne ne change rien.
	json documented = original;
	documented["ordres"]["toscan"]["blocs"]["base"]["distance_axe"]["statut"] = "lu";
	ASSERT_NE (read (documented).FindBlock ("base"), nullptr);
	EXPECT_EQ (read (documented).FindBlock ("base")->axisDistance, read (original).FindBlock ("base")->axisDistance);
	expectGap ("bloc retire", [] (json &d) {
		json &o = d["ordres"]["toscan"];
		o["blocs"].erase ("base");
		json &sequence = o["ordre_des_blocs_de_haut_en_bas"];
		sequence.erase (std::find (sequence.begin (), sequence.end (), "base"));
	}, base, "bloc absent du fichier");

	// f null et v numerique : v (valeur irrationnelle des fichiers).
	json decimal = original;
	decimal["ordres"]["toscan"]["blocs"]["base"]["membres"][2]["h"] = {{"v", 16.5}, {"f", nullptr}};
	const OrderData o = read (decimal);
	ASSERT_NE (o.FindBlock ("base"), nullptr);
	EXPECT_EQ (o.FindBlock ("base")->members[2].h, 16.5);
	// Valeur reelle des donnees : attache du tore superieur de la base dorique de Serlio.
	EXPECT_TRUE (Near (Data (OrderSource::Serlio).Get (Order::Doric).FindBlock ("base")->members[0].projection.main.bottom, 18.72));
}

TEST (TEST_cgarchi_classical_orders_sources, the_shaft_gaps_name_their_cause)
{
	const BlockGap *interval = Data (OrderSource::Palladio).Get (Order::Doric).FindGap (kShaftGapBlock);
	ASSERT_NE (interval, nullptr);
	EXPECT_EQ (interval->path, "/ordres/dorique/general/colonne_sans_base_chapiteau_D");
	EXPECT_NE (interval->reason.find ("intervalle"), std::string::npos) << interval->reason;
	const BlockGap *fillet = Data (OrderSource::Vitruve).Get (Order::Ionic).FindGap (kShaftGapBlock);
	ASSERT_NE (fillet, nullptr);
	EXPECT_NE (fillet->reason.find ("sans listel"), std::string::npos) << fillet->reason;
	// Positif : le fut_haut de Serlio finit par un listel.
	EXPECT_EQ (Data (OrderSource::Serlio).Get (Order::Doric).FindGap (kShaftGapBlock), nullptr);
}

// Statut null dans un sous-objet de `general` (Scamozzi) : lacune du fut, la
// valeur ecrite n'est pas lue.
TEST (TEST_cgarchi_classical_orders_sources, a_null_status_in_general_is_a_shaft_gap)
{
	const json original = AuthorDocument (OrderSource::Scamozzi);
	const auto read = [] (const json &d) { return ParseAuthorOrders (OrderSource::Scamozzi, d.dump ()).Get (Order::Tuscan); };
	ASSERT_EQ (read (original).FindGap (kShaftGapBlock), nullptr);
	ASSERT_TRUE (Near (read (original).general.shaft_M, 13.0));
	struct Case
	{
		const char *key, *sub, *reason;
	};
	const Case cases[] = {
		{"fut_sans_base_ni_chapiteau", "D", "hauteur du fut : statut null"},
		{"diminution", "diametre_sommet_min", "diametre du haut du fut : statut null"},
	};
	for (const Case &c : cases)
	{
		SCOPED_TRACE (c.key);
		json document = original;
		document["ordres"]["toscan"]["general"][c.key]["statut"] = nullptr;
		const OrderData o = read (document);
		const BlockGap *gap = o.FindGap (kShaftGapBlock);
		ASSERT_NE (gap, nullptr);
		EXPECT_EQ (gap->path, std::string ("/ordres/toscan/general/") + c.key + "/" + c.sub);
		EXPECT_EQ (gap->reason, c.reason);
	}
	json document = original;
	document["ordres"]["toscan"]["general"]["fut_sans_base_ni_chapiteau"]["statut"] = nullptr;
	EXPECT_TRUE (std::isnan (read (document).general.shaft_M));
	// Une valeur illisible echoue meme sous un statut null.
	document["ordres"]["toscan"]["general"]["fut_sans_base_ni_chapiteau"]["D"] = "treize";
	EXPECT_THROW (read (document), std::runtime_error);
}

// ---------------------------------------------------------------------------
//  Ornements des auteurs : saillie noyau/enveloppe
// ---------------------------------------------------------------------------

namespace
{

// Premier ornement noyau/enveloppe du chapiteau corinthien de Scamozzi
// (« elici e labbro del vaso », membres[1]).
const char *const kScamozziCorinthianCapital = "/ordres/corinthien/blocs/chapiteau";

json &ScamozziCorinthianOrnament (json &document)
{
	return document["ordres"]["corinthien"]["blocs"]["chapiteau"]["membres"][1];
}

OrderData ReadScamozziCorinthian (const json &document)
{
	return ParseAuthorOrders (OrderSource::Scamozzi, document.dump ()).Get (Order::Corinthian);
}

}  // namespace

TEST (TEST_cgarchi_classical_orders_sources, author_ornaments_are_read_as_core_and_envelope)
{
	struct Row
	{
		Order order;
		std::size_t member;
		const char *name;
		double coreBottom, coreTop, envelopeBottom, envelopeTop;
	};
	// Valeurs « f » de scamozzi_cinq_ordres.json ; noyau negatif : la campane part
	// du fond des cannelures, sous le nu.
	const Row rows[] = {
		{Order::Corinthian, 1, "elici e labbro del vaso", 2.0, 35.0 / 4.0, 875.0 / 44.0, 135.0 / 4.0},
		{Order::Corinthian, 4, "prime foglie", -5.0 / 2.0, -5.0 / 4.0, 175.0 / 44.0, 455.0 / 44.0},
		{Order::Composite, 1, "volutes et ove", 0.0, 65.0 / 7.0, 34275.0 / 2002.0, 240.0 / 7.0},
		{Order::Composite, 3, "prime foglie", -9.0 / 4.0, -1.0, 8475.0 / 2002.0, 21375.0 / 2002.0},
	};
	for (const Row &r : rows)
	{
		SCOPED_TRACE (SourceOrderLabel (OrderSource::Scamozzi, r.order) + " " + r.name);
		const Block *capital = Data (OrderSource::Scamozzi).Get (r.order).FindBlock ("chapiteau");
		ASSERT_NE (capital, nullptr);
		ASSERT_LT (r.member, capital->members.size ());
		const Member &m = capital->members[r.member];
		EXPECT_EQ (m.name, r.name);
		EXPECT_EQ (m.form, MouldingForm::Ornament);
		ASSERT_EQ (m.projection.kind, ProjectionKind::CoreEnvelope);
		EXPECT_TRUE (Near (m.projection.main.bottom, r.coreBottom)) << m.projection.main.bottom;
		EXPECT_TRUE (Near (m.projection.main.top, r.coreTop)) << m.projection.main.top;
		EXPECT_TRUE (Near (m.projection.envelope.bottom, r.envelopeBottom)) << m.projection.envelope.bottom;
		EXPECT_TRUE (Near (m.projection.envelope.top, r.envelopeTop)) << m.projection.envelope.top;
	}
	// Sept ornements noyau/enveloppe (corinthien 4, romain 3), aucun ailleurs.
	std::size_t cored = 0;
	for (int i = 0; i < kOrderCount; ++i)
		for (const Block &b : Data (OrderSource::Scamozzi).Get (static_cast<Order> (i)).blocks)
			for (const Member &m : b.members)
				if (m.projection.kind == ProjectionKind::CoreEnvelope)
				{
					++cored;
					EXPECT_EQ (b.key, "chapiteau") << OrderKey (static_cast<Order> (i));
				}
	EXPECT_EQ (cored, 7u);
}

// Regle E1 : une valeur null dans le noyau ou l'enveloppe, ou une section null,
// retire le bloc ; une donnee illisible echoue meme dans la section voisine.
TEST (TEST_cgarchi_classical_orders_sources, a_null_in_the_core_or_the_envelope_is_a_lacuna)
{
	const json original = AuthorDocument (OrderSource::Scamozzi);
	ASSERT_NE (ReadScamozziCorinthian (original).FindBlock ("chapiteau"), nullptr);
	{
		json probe = original;
		ASSERT_EQ (ScamozziCorinthianOrnament (probe)["forme"], "ornement");
		ASSERT_TRUE (ScamozziCorinthianOrnament (probe)["saillie"].contains ("noyau"));
	}
	const auto expectGap = [&] (const std::string &what, const std::function<void (json &)> &alter) {
		SCOPED_TRACE (what);
		json document = original;
		alter (ScamozziCorinthianOrnament (document)["saillie"]);
		const OrderData o = ReadScamozziCorinthian (document);
		EXPECT_EQ (o.FindBlock ("chapiteau"), nullptr);
		const BlockGap *gap = o.FindGap ("chapiteau");
		ASSERT_NE (gap, nullptr);
		EXPECT_EQ (gap->path, std::string (kScamozziCorinthianCapital) + "/membres[1]/saillie");
		EXPECT_EQ (gap->reason, "saillie null");
		EXPECT_FALSE (AvailabilityOf (o).column);
	};
	expectGap ("noyau.s_bas null", [] (json &s) { s["noyau"]["s_bas"] = nullptr; });
	expectGap ("enveloppe.s_haut f et v null", [] (json &s) { s["enveloppe"]["s_haut"] = {{"v", nullptr}, {"f", nullptr}}; });
	expectGap ("statut null dans la valeur", [] (json &s) { s["enveloppe"]["s_bas"]["statut"] = nullptr; });
	expectGap ("noyau null", [] (json &s) { s["noyau"] = nullptr; });
	expectGap ("enveloppe null", [] (json &s) { s["enveloppe"] = nullptr; });

	// Une lacune dans une section, lue avant ou apres l'autre, n'en dispense pas
	// la lecture.
	const auto expectUnreadable = [&] (const std::string &what, const std::function<void (json &)> &alter,
	                                   const std::string &at) {
		SCOPED_TRACE (what);
		json document = original;
		alter (ScamozziCorinthianOrnament (document)["saillie"]);
		const std::string error = ReadError (OrderSource::Scamozzi, document);
		EXPECT_NE (error.find (std::string (kScamozziCorinthianCapital) + "/membres[1]/saillie/" + at + " : nombre illisible"),
		           std::string::npos)
			<< error;
	};
	expectUnreadable ("enveloppe null, noyau illisible", [] (json &s) {
		s["enveloppe"] = nullptr;
		s["noyau"]["s_bas"]["f"] = "deux";
	}, "noyau/s_bas/f");
	expectUnreadable ("noyau null, enveloppe illisible", [] (json &s) {
		s["noyau"] = nullptr;
		s["enveloppe"]["s_haut"]["f"] = "deux";
	}, "enveloppe/s_haut/f");
	expectUnreadable ("valeur null au noyau, enveloppe illisible", [] (json &s) {
		s["noyau"]["s_bas"] = nullptr;
		s["enveloppe"]["s_haut"]["f"] = "deux";
	}, "enveloppe/s_haut/f");
}

// Le noyau/enveloppe n'est admis que pour la forme ornement ; ses sections ont
// les cles de Vignole, {s_bas, s_haut}.
TEST (TEST_cgarchi_classical_orders_sources, core_and_envelope_are_refused_outside_the_ornament_form)
{
	const json original = AuthorDocument (OrderSource::Scamozzi);
	EXPECT_EQ (ReadError (OrderSource::Scamozzi, original), "");
	const std::string at = std::string (kScamozziCorinthianCapital) + "/membres[1]/saillie";
	const auto refused = [&] (const std::string &what, const std::function<void (json &)> &alter, const std::string &expected) {
		SCOPED_TRACE (what);
		json document = original;
		alter (ScamozziCorinthianOrnament (document));
		const std::string error = ReadError (OrderSource::Scamozzi, document);
		EXPECT_EQ (error.rfind ("scamozzi_cinq_ordres.json ", 0), 0u) << error;
		EXPECT_NE (error.find (expected), std::string::npos) << error;
	};
	for (const char *form : {"face", "listel", "ove", "cavet"})
		refused (form, [form] (json &m) { m["forme"] = form; }, at + " : saillie noyau/enveloppe reservee a la forme ornement");
	refused ("section a valeur constante", [] (json &m) {
		json &core = m["saillie"]["noyau"];
		core = {{"s", core["s_bas"]}};
	}, at + "/noyau : cles de saillie inattendues");
	refused ("section en chaine", [] (json &m) { m["saillie"]["enveloppe"] = "17"; }, at + "/enveloppe : objet attendu");
}

// statut_saillie imbrique {noyau:{s_bas, s_haut}, enveloppe:{s_bas, s_haut}} :
// un statut null a toute profondeur est une lacune ; « convention » charge la
// valeur (SO-19).
TEST (TEST_cgarchi_classical_orders_sources, a_null_nested_status_of_the_projection_is_a_lacuna)
{
	const json original = AuthorDocument (OrderSource::Scamozzi);
	{
		json probe = original;
		const json &status = ScamozziCorinthianOrnament (probe)["statut_saillie"];
		ASSERT_EQ (status["enveloppe"]["s_bas"], "convention");
		ASSERT_EQ (status["noyau"]["s_haut"], "d\xC3\xA9" "duit");
	}
	ASSERT_NE (ReadScamozziCorinthian (original).FindBlock ("chapiteau"), nullptr);
	const auto expectGap = [&] (const std::string &what, const std::function<void (json &)> &alter) {
		SCOPED_TRACE (what);
		json document = original;
		alter (ScamozziCorinthianOrnament (document)["statut_saillie"]);
		const OrderData o = ReadScamozziCorinthian (document);
		EXPECT_EQ (o.FindBlock ("chapiteau"), nullptr);
		const BlockGap *gap = o.FindGap ("chapiteau");
		ASSERT_NE (gap, nullptr);
		EXPECT_EQ (gap->path, std::string (kScamozziCorinthianCapital) + "/membres[1]/saillie");
		EXPECT_EQ (gap->reason, "saillie null");
	};
	expectGap ("statut enveloppe.s_bas null", [] (json &s) { s["enveloppe"]["s_bas"] = nullptr; });
	expectGap ("statut noyau.s_haut null", [] (json &s) { s["noyau"]["s_haut"] = nullptr; });
	expectGap ("statut noyau null", [] (json &s) { s["noyau"] = nullptr; });
	expectGap ("statut_saillie null", [] (json &s) { s = nullptr; });
}

// Conge du pied du fut : la lecture applique la condition de la construction
// (detail::AppendShaft). Haut de la base carre ou sans ressaut sur le fut :
// lacune du fut nommee par son chemin, et la construction refuse la meme donnee.
TEST (TEST_cgarchi_classical_orders_sources, the_foot_fillet_of_the_shaft_is_checked_at_reading)
{
	// Donnees reelles : aucune colonne chargee ne perd son fut.
	for (const OrderSource source : kAuthors)
		for (int i = 0; i < kOrderCount; ++i)
			if (const OrderData *o = Data (source).Find (static_cast<Order> (i)))
				if (const BlockGap *gap = o->FindGap (kShaftGapBlock))
					EXPECT_EQ (gap->reason.find ("pied du fut"), std::string::npos) << SourceOrderLabel (source, o->order);

	const json original = AuthorDocument (OrderSource::Serlio);
	const auto read = [] (const json &d) { return ParseAuthorOrders (OrderSource::Serlio, d.dump ()).Get (Order::Doric); };
	ASSERT_TRUE (AvailabilityOf (read (original)).column);
	const std::string base = "/ordres/dorique/blocs/base";
	struct Case
	{
		const char *what;
		std::function<void (json &)> alter;
		std::string path, reason, built;
	};
	const Case cases[] = {
		// Attache du tore superieur ramenee au vif du fut : rayon egal, pas de ressaut.
		{"haut de la base au nu du fut",
		 [] (json &d) { d["ordres"]["dorique"]["blocs"]["base"]["membres"][0]["saillie"]["attache"] = {{"v", 0.0}, {"f", "0"}}; },
		 base + "/membres[0]", "pied du fut sans ressaut sur le haut de la base : conges du fut impossibles",
		 "conges du fut hors domaine"},
		// Base reduite a sa plinthe (dernier membre face : plan carre).
		{"haut de la base carre",
		 [] (json &d) {
			 json &members = d["ordres"]["dorique"]["blocs"]["base"]["membres"];
			 members = json::array ({members.back ()});
		 },
		 base + "/membres[0]", "listel du pied du fut non circulaire : conges du fut impossibles",
		 "listel du pied du fut non circulaire"},
	};
	for (const Case &c : cases)
	{
		SCOPED_TRACE (c.what);
		json document = original;
		c.alter (document);
		const OrderData o = read (document);
		ASSERT_NE (o.FindBlock ("base"), nullptr);
		const BlockGap *gap = o.FindGap (kShaftGapBlock);
		ASSERT_NE (gap, nullptr);
		EXPECT_EQ (gap->path, c.path);
		EXPECT_EQ (gap->reason, c.reason);
		EXPECT_FALSE (AvailabilityOf (o).column);
		// La construction refuse la meme donnee (lacune retiree : seul le profil decide).
		OrderData unchecked = o;
		unchecked.gaps.clear ();
		ColumnOptions options;
		options.order = Order::Doric;
		try
		{
			BuildColumnProfile (unchecked, options);
			ADD_FAILURE () << "profil construit";
		}
		catch (const std::invalid_argument &error)
		{
			EXPECT_NE (std::string (error.what ()).find (c.built), std::string::npos) << error.what ();
		}
	}
}
