#include <gtest/gtest.h>

#include <algorithm>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include <nlohmann/json.hpp>

#include <cgarchi/architecture_gothic.h>
#include <cgarchi/classical_grammar.h>
#include <cgarchi/classical_grammar_column.h>
#include <cgarchi/classical_grammar_data.h>
#include <cgarchi/classical_orders.h>
#include <cgarchi/classical_orders_data.h>
#include <cgarchi/classical_profile.h>

// ===========================================================================
//  Grammaire de la colonne par source (plan_implementation_sources.md, E2)
// ===========================================================================

using namespace cgarchi::classical;
namespace g = cgarchi::classical::grammar;
using json = nlohmann::json;

namespace
{

// Disponibilite deduite des blocs charges et des lacunes, independamment de la
// grammaire (meme regle que tu_cgarchi_classical_orders_sources.cpp).
bool Available (const OrderData &o, bool pedestal, bool entablature)
{
	const bool column = o.FindBlock ("base") && o.FindBlock ("fut_haut") && o.FindBlock ("chapiteau") &&
	                    !o.FindGap (kShaftGapBlock);
	const bool hasPedestal = o.FindBlock ("piedestal") != nullptr;
	const bool hasEntablature = o.FindBlock ("architrave") && o.FindBlock ("frise") &&
	                            (o.FindBlock ("corniche") || o.FindBlock ("corniche_denticules"));
	return column && (!pedestal || hasPedestal) && (!entablature || hasEntablature);
}

ColumnOptions Options (Order order, bool pedestal, bool entablature)
{
	ColumnOptions options;
	options.order = order;
	options.pedestal = pedestal;
	options.entablature = entablature;
	return options;
}

// Message de l'exception levee par la derivation, vide si elle passe.
std::string DeriveError (const g::Grammar &grammar, const OrderData &order, const ColumnOptions &options,
                         std::string_view axiom = {})
{
	try
	{
		g::DeriveColumnProfile (grammar, order, options, nullptr, axiom);
	}
	catch (const std::invalid_argument &error)
	{
		return error.what ();
	}
	return {};
}

json EmbeddedGrammar ()
{
	return json::parse (std::string (cgarchi::VignoleColumnGrammarJson ()));
}

}  // namespace

TEST (TEST_cgarchi_classical_grammar_sources, the_column_grammar_loads_for_every_source)
{
	for (int s = 0; s < kOrderSourceCount; ++s)
	{
		const OrderSource source = static_cast<OrderSource> (s);
		SCOPED_TRACE (OrderSourceKey (source));
		const g::Grammar &grammar = g::ColumnGrammar (source);
		EXPECT_EQ (grammar.validatedFor, source);
		EXPECT_EQ (grammar.covers.size (), 5u);
		// Une grammaire chargee une fois par source.
		EXPECT_EQ (&g::ColumnGrammar (source), &grammar);
		// Les ordres declares restent exportes : le texte exporte est celui de Vignole.
		EXPECT_EQ (g::ExportGrammarJson (grammar), g::ExportGrammarJson (g::VignoleColumnGrammar ()));
	}
	EXPECT_EQ (&g::ColumnGrammar (OrderSource::Vignole), &g::VignoleColumnGrammar ());
}

TEST (TEST_cgarchi_classical_grammar_sources, the_availability_table_agrees_with_the_loaded_blocks)
{
	// La passe de disponibilite (chemins de la grammaire) et la presence des blocs
	// (lecture) sont deux calculs independants : ils doivent s'accorder sur chaque
	// ordre et chaque combinaison piedestal x entablement.
	std::size_t admissible = 0;
	for (int s = 0; s < kOrderSourceCount; ++s)
		for (int i = 0; i < kOrderCount; ++i)
		{
			const OrderSource source = static_cast<OrderSource> (s);
			const Order order = static_cast<Order> (i);
			const g::Grammar &grammar = g::ColumnGrammar (source);
			const OrderData *o = ClassicalOrders (source).Find (order);
			const g::OrderAvailability &availability = grammar.availability[static_cast<std::size_t> (i)];
			ASSERT_EQ (availability.present, o != nullptr) << SourceOrderLabel (source, order);
			if (!o)
			{
				EXPECT_FALSE (grammar.EffectivelyCovers (order));
				continue;
			}
			ASSERT_EQ (availability.inadmissible.size (), g::kAssignmentCount);
			for (const bool pedestal : {false, true})
				for (const bool entablature : {false, true})
				{
					const unsigned assignment = g::AssignmentOf (Options (order, pedestal, entablature));
					const bool expected = Available (*o, pedestal, entablature);
					EXPECT_EQ (availability.inadmissible[assignment].empty (), expected)
						<< SourceOrderLabel (source, order) << " piedestal=" << pedestal << " entablement=" << entablature
						<< " : " << availability.inadmissible[assignment];
					admissible += expected;
				}
			EXPECT_EQ (grammar.EffectivelyCovers (order), Available (*o, false, false)) << SourceOrderLabel (source, order);
		}
	// Vignole 5 x 4 ; Palladio toscan 2 (sans entablement) ; Serlio toscan et
	// dorique 2 chacun (sans piedestal).
	EXPECT_EQ (admissible, 26u);
}

TEST (TEST_cgarchi_classical_grammar_sources, derivation_follows_availability_and_names_the_missing_block)
{
	const g::Grammar &palladio = g::ColumnGrammar (OrderSource::Palladio);
	const OrderData &tuscan = ClassicalOrders (OrderSource::Palladio).Get (Order::Tuscan);
	// Colonne nue et piedestal : derives. Hauteurs en parties : piedestal 60,
	// base 30, fut 360, chapiteau 30.
	EXPECT_EQ (DeriveError (palladio, tuscan, Options (Order::Tuscan, false, false)), "");
	EXPECT_EQ (DeriveError (palladio, tuscan, Options (Order::Tuscan, true, false)), "");
	const ColumnProfile withPedestal = g::DeriveColumnProfile (palladio, tuscan, Options (Order::Tuscan, true, false));
	EXPECT_NEAR (withPedestal.height, 480.0, 1e-9);
	// Entablement : la frise est vide, refus qui la nomme avec son chemin.
	const std::string entablature = DeriveError (palladio, tuscan, Options (Order::Tuscan, false, true));
	EXPECT_NE (entablature.find ("palladio toscan : configuration indisponible : bloc frise : membres vides "
	                             "(/ordres/toscan/blocs/frise/membres)"),
	           std::string::npos)
		<< entablature;

	// Serlio : entablement oui, piedestal non.
	const g::Grammar &serlio = g::ColumnGrammar (OrderSource::Serlio);
	const OrderData &serlioTuscan = ClassicalOrders (OrderSource::Serlio).Get (Order::Tuscan);
	EXPECT_EQ (DeriveError (serlio, serlioTuscan, Options (Order::Tuscan, false, true)), "");
	const std::string pedestal = DeriveError (serlio, serlioTuscan, Options (Order::Tuscan, true, false));
	EXPECT_NE (pedestal.find ("bloc piedestal : saillie null (/ordres/toscan/blocs/piedestal/membres[0]/saillie)"),
	           std::string::npos)
		<< pedestal;

	// Fut : congés impossibles (Vitruve ionique), intervalle (Palladio dorique),
	// fut_haut absent du fichier (Scamozzi dorique).
	const std::string fillet = DeriveError (g::ColumnGrammar (OrderSource::Vitruve),
	                                        ClassicalOrders (OrderSource::Vitruve).Get (Order::Ionic),
	                                        Options (Order::Ionic, false, false));
	EXPECT_NE (fillet.find ("bloc fut : fut_haut sans listel au bas"), std::string::npos) << fillet;
	const std::string interval = DeriveError (palladio, ClassicalOrders (OrderSource::Palladio).Get (Order::Doric),
	                                          Options (Order::Doric, false, false));
	EXPECT_NE (interval.find ("bloc fut : hauteur du fut : intervalle"), std::string::npos) << interval;
	// Scamozzi dorique : la base, premiere lacune sur le chemin, avant le fut_haut absent.
	const std::string scamozzi = DeriveError (g::ColumnGrammar (OrderSource::Scamozzi),
	                                          ClassicalOrders (OrderSource::Scamozzi).Get (Order::Doric),
	                                          Options (Order::Doric, false, false));
	EXPECT_NE (scamozzi.find ("bloc base : saillie null (/ordres/dorique/blocs/base/membres[1]/saillie)"), std::string::npos)
		<< scamozzi;
	// Bloc absent du fichier (Q7) de bout en bout : fut_haut retire de Palladio toscan.
	json document = json::parse (std::string (cgarchi::ClassicalOrdersJson (OrderSource::Palladio)));
	json &o = document["ordres"]["toscan"];
	o["blocs"].erase ("fut_haut");
	json &sequence = o["ordre_des_blocs_de_haut_en_bas"];
	sequence.erase (std::find (sequence.begin (), sequence.end (), "fut_haut"));
	const OrdersData withoutTop = ParseAuthorOrders (OrderSource::Palladio, document.dump ());
	const std::optional<g::Grammar> loaded = g::LoadGrammarFromJson (EmbeddedGrammar ().dump (), withoutTop);
	ASSERT_TRUE (loaded.has_value ());
	const std::string absent = DeriveError (*loaded, withoutTop.Get (Order::Tuscan), Options (Order::Tuscan, false, false));
	EXPECT_NE (absent.find ("bloc fut_haut : bloc absent du fichier (/ordres/toscan/blocs/fut_haut)"), std::string::npos)
		<< absent;
}

TEST (TEST_cgarchi_classical_grammar_sources, every_configuration_derives_if_and_only_if_it_is_available)
{
	// 5 sources x 5 ordres x piedestal x entablement, reglages par defaut
	// (congés du fut compris) : derivation ou refus « configuration indisponible ».
	std::size_t derived = 0, refused = 0;
	for (int s = 0; s < kOrderSourceCount; ++s)
		for (int i = 0; i < kOrderCount; ++i)
			for (const bool pedestal : {false, true})
				for (const bool entablature : {false, true})
				{
					const OrderSource source = static_cast<OrderSource> (s);
					const Order order = static_cast<Order> (i);
					const OrderData *o = ClassicalOrders (source).Find (order);
					if (!o)
					{
						++refused;
						continue;
					}
					const std::string error = DeriveError (g::ColumnGrammar (source), *o, Options (order, pedestal, entablature));
					const std::string label = SourceOrderLabel (source, order) + " piedestal=" + std::to_string (pedestal) +
					                          " entablement=" + std::to_string (entablature);
					if (Available (*o, pedestal, entablature))
					{
						EXPECT_EQ (error, "") << label;
						++derived;
					}
					else
					{
						EXPECT_NE (error.find (SourceOrderLabel (source, order) + " : configuration indisponible : bloc "),
						           std::string::npos)
							<< label << " : " << error;
						++refused;
					}
				}
	EXPECT_EQ (derived, 26u);
	EXPECT_EQ (refused, 74u);
}

TEST (TEST_cgarchi_classical_grammar_sources, a_grammar_refuses_the_orders_of_another_source)
{
	const OrderData &palladio = ClassicalOrders (OrderSource::Palladio).Get (Order::Tuscan);
	const OrderData &vignole = ClassicalOrders ().Get (Order::Tuscan);
	// Positif : chaque grammaire derive les ordres de sa source.
	EXPECT_EQ (DeriveError (g::ColumnGrammar (OrderSource::Palladio), palladio, Options (Order::Tuscan, false, false)), "");
	EXPECT_EQ (DeriveError (g::VignoleColumnGrammar (), vignole, Options (Order::Tuscan, false, false)), "");
	const std::string crossed = DeriveError (g::VignoleColumnGrammar (), palladio, Options (Order::Tuscan, false, false));
	EXPECT_NE (crossed.find ("grammaire validee pour les donnees de vignole, ordre palladio toscan"), std::string::npos)
		<< crossed;
	const std::string reverse = DeriveError (g::ColumnGrammar (OrderSource::Palladio), vignole,
	                                         Options (Order::Tuscan, false, false));
	EXPECT_NE (reverse.find ("grammaire validee pour les donnees de palladio, ordre vignole toscan"), std::string::npos)
		<< reverse;
	// BuildColumnProfile choisit la grammaire de la source de l'ordre.
	EXPECT_NO_THROW (BuildColumnProfile (palladio, Options (Order::Tuscan, true, false)));
	EXPECT_THROW (BuildColumnProfile (palladio, Options (Order::Tuscan, false, true)), std::invalid_argument);
}

TEST (TEST_cgarchi_classical_grammar_sources, a_misspelled_block_is_refused_for_every_source)
{
	json misspelled = EmbeddedGrammar ();
	json &entablature = misspelled["rules"][5];
	ASSERT_EQ (entablature["id"], "ENT-1");
	ASSERT_EQ (entablature["children"][2]["args"]["block"], "frise");
	entablature["children"][2]["args"]["block"] = "frize";
	const std::string original = EmbeddedGrammar ().dump ();
	for (int s = 0; s < kOrderSourceCount; ++s)
	{
		const OrderSource source = static_cast<OrderSource> (s);
		SCOPED_TRACE (OrderSourceKey (source));
		// Positif : la grammaire d'origine se charge.
		EXPECT_TRUE (g::LoadGrammarFromJson (original, ClassicalOrders (source)).has_value ());
		cgarchi::GothicBuildReport report;
		EXPECT_FALSE (g::LoadGrammarFromJson (misspelled.dump (), ClassicalOrders (source), &report).has_value ());
		ASSERT_EQ (report.entries.size (), 1u);
		EXPECT_NE (report.entries.front ().message.find ("block 'frize' is absent from covered order"), std::string::npos)
			<< report.entries.front ().message;
	}
}

TEST (TEST_cgarchi_classical_grammar_sources, an_order_absent_from_the_source_stays_declared_but_not_covered)
{
	const g::Grammar &vitruve = g::ColumnGrammar (OrderSource::Vitruve);
	EXPECT_NE (std::find (vitruve.covers.begin (), vitruve.covers.end (), Order::Composite), vitruve.covers.end ());
	EXPECT_FALSE (vitruve.availability[static_cast<std::size_t> (Order::Composite)].present);
	EXPECT_FALSE (vitruve.EffectivelyCovers (Order::Composite));
	// Aucun ordre de Vitruve ni de Scamozzi n'est effectivement couvert ; tous
	// ceux de Vignole le sont.
	for (int i = 0; i < kOrderCount; ++i)
	{
		EXPECT_FALSE (vitruve.EffectivelyCovers (static_cast<Order> (i))) << i;
		EXPECT_FALSE (g::ColumnGrammar (OrderSource::Scamozzi).EffectivelyCovers (static_cast<Order> (i))) << i;
		EXPECT_TRUE (g::VignoleColumnGrammar ().EffectivelyCovers (static_cast<Order> (i))) << i;
	}
}

TEST (TEST_cgarchi_classical_grammar_sources, a_derivation_from_another_axiom_checks_its_own_paths)
{
	// Entablement seul : le piedestal en lacune de Serlio n'est pas sur ses
	// chemins, la frise vide de Palladio l'est.
	ColumnOptions serlioOptions = Options (Order::Tuscan, true, true);
	EXPECT_EQ (DeriveError (g::ColumnGrammar (OrderSource::Serlio), ClassicalOrders (OrderSource::Serlio).Get (Order::Tuscan),
	                        serlioOptions, "Entablature"),
	           "");
	EXPECT_NO_THROW (BuildEntablatureProfile (ClassicalOrders (OrderSource::Serlio).Get (Order::Tuscan), serlioOptions));
	const std::string palladio = DeriveError (g::ColumnGrammar (OrderSource::Palladio),
	                                          ClassicalOrders (OrderSource::Palladio).Get (Order::Tuscan),
	                                          Options (Order::Tuscan, false, false), "Entablature");
	EXPECT_NE (palladio.find ("bloc frise : membres vides"), std::string::npos) << palladio;
}

TEST (TEST_cgarchi_classical_grammar_sources, the_assignment_of_the_options_sets_one_bit_per_parameter)
{
	EXPECT_EQ (g::AssignmentOf (Options (Order::Tuscan, false, false)) & 3u, 0u);
	EXPECT_EQ (g::AssignmentOf (Options (Order::Tuscan, true, false)) & 3u, 1u << 0);
	EXPECT_EQ (g::AssignmentOf (Options (Order::Tuscan, false, true)) & 3u, 1u << 1);
	ColumnOptions all = Options (Order::Doric, true, true);
	all.doricCornice = DoricCornice::Mutules;
	all.ornamentEnvelope = true;
	all.flutes = true;
	all.doricFlutes = FluteSection::Segment60;
	EXPECT_EQ (g::AssignmentOf (all), g::kAssignmentCount - 1u);
	all.doricFlutes = FluteSection::Semicircle;
	all.doricCornice = DoricCornice::Dentils;
	EXPECT_EQ (g::AssignmentOf (all), (1u << 0) | (1u << 1) | (1u << 3) | (1u << 4));
}
