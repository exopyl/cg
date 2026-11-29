#include <gtest/gtest.h>

#include <algorithm>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include <cgarchi/classical_acanthus.h>
#include "classical_grammar_test_support.h"

// ===========================================================================
//  grammar/v2 : sources declarees, alias v1, capacite acanthus
//  (plan_implementation_sources.md, E4)
// ===========================================================================

using namespace grammar_test;
using cgarchi::GothicBuildError;

namespace
{

// La grammaire embarquee recrite en grammar/v1 : `data` unique, garde de CLO-3
// sans `has_data acanthus` (cle inconnue en v1).
json EmbeddedGrammarV1 ()
{
	json document = EmbeddedGrammar ();
	document["schema"] = "grammar/v1";
	document["data"] = "embedded:cinq_ordres";
	json &order = document["close"][2]["when"]["all"][0];
	order = json (order["all"][0]);
	return document;
}

json Markers (std::initializer_list<cl::OrderSource> sources)
{
	json list = json::array ();
	for (const cl::OrderSource source : sources)
		list.push_back (g::GrammarDataMarker (source));
	return list;
}

Loaded LoadAgainst (const json &document, cl::OrderSource source)
{
	Loaded result;
	result.grammar = g::LoadGrammarFromJson (document.dump (), cl::ClassicalOrders (source), &result.report);
	return result;
}

// Un seul diagnostic : code, chemin, message exacts.
void ExpectRefusedAgainst (const json &document, cl::OrderSource source, GothicBuildError code, const std::string &path,
                           const std::string &message)
{
	SCOPED_TRACE (std::string (cl::OrderSourceKey (source)) + " : " + path + " : " + message);
	const Loaded loaded = LoadAgainst (document, source);
	EXPECT_FALSE (loaded.grammar.has_value ());
	ASSERT_EQ (loaded.report.entries.size (), 1u) << cgarchi::GothicBuildReportToJson (loaded.report);
	EXPECT_EQ (loaded.report.entries.front ().code, static_cast<int> (code));
	EXPECT_EQ (loaded.report.entries.front ().parameter, path);
	EXPECT_EQ (loaded.report.entries.front ().message, message);
}

std::string DeriveError (const g::Grammar &grammar, const cl::OrderData &order, const cl::ColumnOptions &options = {})
{
	try
	{
		g::DeriveColumnProfile (grammar, order, options);
	}
	catch (const std::invalid_argument &error)
	{
		return error.what ();
	}
	return {};
}

}  // namespace

TEST (TEST_cgarchi_classical_grammar_v2, the_embedded_grammar_declares_the_five_sources_and_guards_the_acanthus)
{
	const json embedded = EmbeddedGrammar ();
	EXPECT_EQ (embedded["schema"], "grammar/v2");
	EXPECT_EQ (embedded["data"], Markers ({cl::OrderSource::Vignole, cl::OrderSource::Vitruve, cl::OrderSource::Serlio,
	                                      cl::OrderSource::Palladio, cl::OrderSource::Scamozzi}));
	EXPECT_EQ (embedded["close"][2]["id"], "CLO-3");
	EXPECT_NE (embedded["close"][2]["when"].dump ().find ("{\"has_data\":\"acanthus\"}"), std::string::npos);
	for (int s = 0; s < cl::kOrderSourceCount; ++s)
	{
		const cl::OrderSource source = static_cast<cl::OrderSource> (s);
		SCOPED_TRACE (cl::OrderSourceKey (source));
		const g::Grammar &grammar = g::ColumnGrammar (source);
		ASSERT_EQ (grammar.sources.size (), 5u);
		for (int k = 0; k < cl::kOrderSourceCount; ++k)
			EXPECT_EQ (grammar.sources[static_cast<std::size_t> (k)], static_cast<cl::OrderSource> (k));
		const json exported = json::parse (g::ExportGrammarJson (grammar));
		EXPECT_EQ (exported["schema"], g::kGrammarSchema);
		EXPECT_EQ (exported, embedded);
	}
	EXPECT_EQ (g::GrammarDataMarker (cl::OrderSource::Palladio), "embedded:palladio_cinq_ordres");
}

// Une grammaire v2 ne se charge que contre une source qu'elle declare ; l'ordre
// de `data` est conserve a l'export.
TEST (TEST_cgarchi_classical_grammar_v2, a_v2_grammar_loads_only_against_a_declared_source)
{
	json document = EmbeddedGrammar ();
	document["data"] = Markers ({cl::OrderSource::Palladio, cl::OrderSource::Serlio});
	for (const cl::OrderSource source : {cl::OrderSource::Palladio, cl::OrderSource::Serlio})
	{
		const Loaded loaded = LoadAgainst (document, source);
		ASSERT_TRUE (loaded.grammar.has_value ()) << cgarchi::GothicBuildReportToJson (loaded.report);
		EXPECT_EQ (loaded.grammar->validatedFor, source);
		ASSERT_EQ (loaded.grammar->sources.size (), 2u);
		EXPECT_EQ (loaded.grammar->sources[0], cl::OrderSource::Palladio);
		EXPECT_EQ (loaded.grammar->sources[1], cl::OrderSource::Serlio);
		EXPECT_EQ (json::parse (g::ExportGrammarJson (*loaded.grammar))["data"], document["data"]);
	}
	for (const cl::OrderSource source : {cl::OrderSource::Vignole, cl::OrderSource::Vitruve, cl::OrderSource::Scamozzi})
		ExpectRefusedAgainst (document, source, GothicBuildError::JsonValue, "data",
		                      "the grammar does not declare " + g::GrammarDataMarker (source) + ", the data it is loaded against");
}

// grammar/v1 : alias de [vignole]. Charge contre Vignole, refuse contre les
// autres sources ; exporte en v2 avec [vignole], relu a l'identique ; derive les
// memes profils que la grammaire embarquee.
TEST (TEST_cgarchi_classical_grammar_v2, a_v1_grammar_is_an_alias_of_vignole)
{
	const json v1 = EmbeddedGrammarV1 ();
	const Loaded loaded = LoadAgainst (v1, cl::OrderSource::Vignole);
	ASSERT_TRUE (loaded.grammar.has_value ()) << cgarchi::GothicBuildReportToJson (loaded.report);
	EXPECT_TRUE (loaded.report.entries.empty ());
	ASSERT_EQ (loaded.grammar->sources.size (), 1u);
	EXPECT_EQ (loaded.grammar->sources.front (), cl::OrderSource::Vignole);
	for (int s = 1; s < cl::kOrderSourceCount; ++s)
	{
		const cl::OrderSource source = static_cast<cl::OrderSource> (s);
		ExpectRefusedAgainst (v1, source, GothicBuildError::JsonValue, "data",
		                      "the grammar does not declare " + g::GrammarDataMarker (source) + ", the data it is loaded against");
	}

	const json exported = json::parse (g::ExportGrammarJson (*loaded.grammar));
	EXPECT_EQ (exported["schema"], "grammar/v2");
	EXPECT_EQ (exported["data"], Markers ({cl::OrderSource::Vignole}));
	const Loaded reread = LoadAgainst (exported, cl::OrderSource::Vignole);
	ASSERT_TRUE (reread.grammar.has_value ()) << cgarchi::GothicBuildReportToJson (reread.report);
	EXPECT_EQ (g::ExportGrammarJson (*reread.grammar), g::ExportGrammarJson (*loaded.grammar));

	for (int o = 0; o < cl::kOrderCount; ++o)
	{
		SCOPED_TRACE (OrderOf (o).key);
		cl::ColumnOptions options;
		options.order = static_cast<cl::Order> (o);
		options.pedestal = true;
		options.entablature = true;
		const cl::ColumnProfile fromV1 = g::DeriveColumnProfile (*loaded.grammar, OrderOf (o), options);
		const cl::ColumnProfile embedded = g::DeriveColumnProfile (g::VignoleColumnGrammar (), OrderOf (o), options);
		EXPECT_EQ (ProfileBitDifference (fromV1, embedded), "");
	}
}

// `data` de v2 : liste non vide, sans doublon, de marqueurs connus ; le
// marqueur v1 n'en est pas un.
TEST (TEST_cgarchi_classical_grammar_v2, the_data_list_is_read_strictly)
{
	const json embedded = EmbeddedGrammar ();
	ExpectAccepted (embedded);
	json text = embedded;
	text["data"] = "embedded:vignole_cinq_ordres";
	ExpectRefused (text, GothicBuildError::JsonType, "data", "expected array");
	json empty = embedded;
	empty["data"] = json::array ();
	ExpectRefused (empty, GothicBuildError::JsonValue, "data", "must list at least one source");
	json v1Marker = embedded;
	v1Marker["data"] = json::array ({"embedded:cinq_ordres"});
	ExpectRefused (v1Marker, GothicBuildError::JsonValue, "data[0]", "unknown data 'embedded:cinq_ordres'");
	json duplicate = embedded;
	duplicate["data"] = Markers ({cl::OrderSource::Vignole, cl::OrderSource::Vignole});
	ExpectRefused (duplicate, GothicBuildError::JsonValue, "data[1]", "duplicate data source");
	json number = embedded;
	number["data"] = json::array ({1});
	ExpectRefused (number, GothicBuildError::JsonType, "data[0]", "expected string");
	json units = embedded;
	units["units"] = "metre";
	ExpectRefused (units, GothicBuildError::JsonValue, "units", "grammar/v2 only supports module-parts");
	json parameters = embedded;
	parameters["parameters"] = "classical-column/v2";
	ExpectRefused (parameters, GothicBuildError::JsonValue, "parameters", "grammar/v2 only supports classical-column/v1");
	json unknownData = embedded;
	unknownData["close"][1]["when"]["all"][1] = json {{"has_data", "colour"}};
	ExpectRefused (unknownData, GothicBuildError::JsonValue, "close[1].when.all[1].has_data", "unknown data key");
}

// La capacite acanthus est calculee sur les donnees chargees : seul le
// corinthien de Vignole la porte ; retirer l'abaque la lui ote.
TEST (TEST_cgarchi_classical_grammar_v2, the_acanthus_capability_is_computed_from_the_loaded_data)
{
	std::size_t capable = 0;
	for (int s = 0; s < cl::kOrderSourceCount; ++s)
		for (int o = 0; o < cl::kOrderCount; ++o)
		{
			const cl::OrderSource source = static_cast<cl::OrderSource> (s);
			const cl::OrderData *order = cl::ClassicalOrders (source).Find (static_cast<cl::Order> (o));
			if (!order) continue;
			const bool expected = source == cl::OrderSource::Vignole && order->order == cl::Order::Corinthian;
			EXPECT_EQ (cl::HasAcanthusData (*order), expected) << cl::SourceOrderLabel (source, order->order);
			EXPECT_EQ (g::OrderHasData (*order, "acanthus"), expected) << cl::SourceOrderLabel (source, order->order);
			capable += cl::HasAcanthusData (*order);
		}
	EXPECT_EQ (capable, 1u);

	cl::OrderData corinthian = OrderOf (static_cast<int> (cl::Order::Corinthian));
	ASSERT_TRUE (cl::HasAcanthusData (corinthian));
	for (cl::Block &block : corinthian.blocks)
		if (block.key == "chapiteau")
			block.members.erase (std::remove_if (block.members.begin (), block.members.end (),
			                                     [] (const cl::Member &m) { return m.name == "B · abaco"; }),
			                     block.members.end ());
	EXPECT_FALSE (cl::HasAcanthusData (corinthian));
	EXPECT_FALSE (g::OrderHasData (corinthian, "unknown"));

	// Au chargement, la capacite decide statiquement : `has_data acanthus` seul
	// suffit a rendre l'ornement inatteignable hors du corinthien de Vignole ;
	// `has_data volute` ne le fait pas (ionique).
	json acanthusOnly = EmbeddedGrammar ();
	acanthusOnly["close"][2]["when"]["all"][0] = json {{"has_data", "acanthus"}};
	ExpectAccepted (acanthusOnly);
	json volute = EmbeddedGrammar ();
	volute["close"][2]["when"]["all"][0] = json {{"has_data", "volute"}};
	ExpectRefused (volute, "close[2]", "corinthian.ornament is reachable for covered order 'ionique'");
}

// `has_block` sur un bloc en lacune : valeur inconnue au chargement, assignation
// inadmissible a la disponibilite (raison = la lacune), refus a la derivation.
TEST (TEST_cgarchi_classical_grammar_v2, a_has_block_guard_on_a_gap_makes_the_assignment_inadmissible)
{
	json document = Synthetic (json::array ({StackZ ("Root", json::array ({json {{"symbol", "Base"}, {"when", json {{"has_block", "piedestal"}}}},
	                                                                         Symbol ("Base")})),
	                                         SplitBase ("Base"), MemberRule ()}),
	                           "Root");
	document["schema"] = "grammar/v2";
	document["data"] = Markers ({cl::OrderSource::Serlio, cl::OrderSource::Palladio});

	// Serlio toscan : piedestal en lacune (saillie null).
	const Loaded serlio = LoadAgainst (document, cl::OrderSource::Serlio);
	ASSERT_TRUE (serlio.grammar.has_value ()) << cgarchi::GothicBuildReportToJson (serlio.report);
	const cl::OrderData &serlioTuscan = cl::ClassicalOrders (cl::OrderSource::Serlio).Get (cl::Order::Tuscan);
	ASSERT_NE (serlioTuscan.FindGap ("piedestal"), nullptr);
	const g::OrderAvailability &availability = serlio.grammar->availability[0];
	ASSERT_EQ (availability.inadmissible.size (), g::kAssignmentCount);
	for (const std::string &reason : availability.inadmissible)
		EXPECT_EQ (reason, "bloc piedestal : saillie null (/ordres/toscan/blocs/piedestal/membres[0]/saillie)");
	EXPECT_FALSE (serlio.grammar->EffectivelyCovers (cl::Order::Tuscan));
	EXPECT_NE (DeriveError (*serlio.grammar, serlioTuscan).find ("configuration indisponible : bloc piedestal : saillie null"),
	           std::string::npos);

	// Palladio toscan : piedestal charge, garde vraie, derivation des deux bases.
	const Loaded palladio = LoadAgainst (document, cl::OrderSource::Palladio);
	ASSERT_TRUE (palladio.grammar.has_value ()) << cgarchi::GothicBuildReportToJson (palladio.report);
	EXPECT_TRUE (palladio.grammar->EffectivelyCovers (cl::Order::Tuscan));
	EXPECT_EQ (DeriveError (*palladio.grammar, cl::ClassicalOrders (cl::OrderSource::Palladio).Get (cl::Order::Tuscan)), "");

	// Un bloc absent sans lacune rend la garde fausse, sans inadmissibilite.
	document["rules"][0]["children"][0]["when"] = json {{"has_block", "corniche_mutules"}};
	const Loaded absent = LoadAgainst (document, cl::OrderSource::Serlio);
	ASSERT_TRUE (absent.grammar.has_value ()) << cgarchi::GothicBuildReportToJson (absent.report);
	EXPECT_TRUE (absent.grammar->EffectivelyCovers (cl::Order::Tuscan));
	EXPECT_EQ (DeriveError (*absent.grammar, serlioTuscan), "");
}

// Une grammaire sans source, ou qui en declare une deux fois, ne s'exporte pas :
// le texte serait refuse au chargement (`data` liste non vide, sans doublon).
TEST (TEST_cgarchi_classical_grammar_v2, a_grammar_without_a_single_declared_source_is_not_exported)
{
	const auto exportError = [] (const g::Grammar &grammar) {
		try
		{
			g::ExportGrammarJson (grammar);
		}
		catch (const std::invalid_argument &error)
		{
			return std::string (error.what ());
		}
		return std::string ();
	};
	g::Grammar grammar = g::VignoleColumnGrammar ();
	ASSERT_EQ (exportError (grammar), "");
	grammar.sources.clear ();
	EXPECT_EQ (exportError (grammar), "ExportGrammarJson : " + grammar.name + " : aucune source declaree (data vide)");
	grammar.sources = {cl::OrderSource::Serlio, cl::OrderSource::Vignole, cl::OrderSource::Serlio};
	EXPECT_EQ (exportError (grammar), "ExportGrammarJson : " + grammar.name + " : source declaree deux fois : serlio");
	// Le chargeur refuse en effet ces deux listes.
	json document = EmbeddedGrammar ();
	document["data"] = json::array ();
	EXPECT_FALSE (LoadAgainst (document, cl::OrderSource::Vignole).grammar.has_value ());
	document["data"] = Markers ({cl::OrderSource::Vignole, cl::OrderSource::Vignole});
	EXPECT_FALSE (LoadAgainst (document, cl::OrderSource::Vignole).grammar.has_value ());
}
