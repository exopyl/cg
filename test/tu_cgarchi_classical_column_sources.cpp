#include <gtest/gtest.h>

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include <cgarchi/architecture_gothic.h>
#include <cgarchi/classical_column_detail.h>
#include <cgarchi/classical_grammar.h>
#include <cgarchi/classical_orders.h>
#include <cgarchi/parameterized_classical.h>
#include <cgarchi/parameterized_classical_json.h>
#include "classical_column_test_support.h"
#include "../src/cgmesh/mesh_validation.h"

// ===========================================================================
//  Parametre « source » de la colonne (plan_implementation_sources.md, E3)
// ===========================================================================

using cgarchi::ClassicalColumnSettings;
namespace cl = cgarchi::classical;
using json = nlohmann::json;

namespace
{

// Disponibilite deduite des blocs charges et des lacunes, independamment de la
// grammaire et du maillage (meme regle que tu_cgarchi_classical_grammar_sources.cpp).
bool Available (const cl::OrderData &o, bool pedestal, bool entablature)
{
	const bool column = o.FindBlock ("base") && o.FindBlock ("fut_haut") && o.FindBlock ("chapiteau") &&
	                    !o.FindGap (cl::kShaftGapBlock);
	const bool hasPedestal = o.FindBlock ("piedestal") != nullptr;
	const bool hasEntablature = o.FindBlock ("architrave") && o.FindBlock ("frise") &&
	                            (o.FindBlock ("corniche") || o.FindBlock ("corniche_denticules"));
	return column && (!pedestal || hasPedestal) && (!entablature || hasEntablature);
}

ClassicalColumnSettings Settings (cl::OrderSource source, cl::Order order, bool pedestal, bool entablature)
{
	ClassicalColumnSettings s;
	s.source = static_cast<int> (source);
	s.order = static_cast<int> (order);
	s.pedestal = pedestal;
	s.entablature = entablature;
	return s;
}

std::string Label (const ClassicalColumnSettings &s)
{
	return cl::SourceOrderLabel (static_cast<cl::OrderSource> (s.source), static_cast<cl::Order> (s.order)) +
	       " piedestal=" + std::to_string (s.pedestal) + " entablement=" + std::to_string (s.entablature);
}

// Message de l'exception std::invalid_argument de BuildClassicalColumnMesh, vide
// si le maillage est construit ; `mesh` recoit le maillage.
std::string BuildError (const ClassicalColumnSettings &s, std::unique_ptr<Mesh> *mesh = nullptr)
{
	try
	{
		std::unique_ptr<Mesh> built = cgarchi::BuildClassicalColumnMesh (s);
		if (mesh) *mesh = std::move (built);
	}
	catch (const std::invalid_argument &error)
	{
		return error.what ();
	}
	return {};
}

std::uint64_t Fnv1a (const void *data, std::size_t size, std::uint64_t hash = 14695981039346656037ull)
{
	const unsigned char *bytes = static_cast<const unsigned char *> (data);
	for (std::size_t i = 0; i < size; ++i)
	{
		hash ^= bytes[i];
		hash *= 1099511628211ull;
	}
	return hash;
}

struct Fingerprint
{
	unsigned vertices = 0, faces = 0;
	std::uint64_t faceIndices = 0;    // FNV-1a des indices de faces (entiers 32 bits, petit-boutiste)
	std::uint64_t vertexBytes = 0;    // FNV-1a des octets des sommets (float)
	float box[6] = {};                // min x, y, z puis max x, y, z
	double volume = 0.0;
};

Fingerprint FingerprintOf (const Mesh &m)
{
	Fingerprint f;
	f.vertices = m.GetNVertices ();
	f.faces = m.GetNFaces ();
	f.faceIndices = 14695981039346656037ull;
	for (unsigned i = 0; i < f.faces; ++i)
		for (int k = 0; k < m.GetFaceNVertices (i); ++k)
		{
			const std::uint32_t index = static_cast<std::uint32_t> (m.GetFaceVertex (i, static_cast<unsigned> (k)));
			const unsigned char le[4] = {static_cast<unsigned char> (index), static_cast<unsigned char> (index >> 8),
			                             static_cast<unsigned char> (index >> 16), static_cast<unsigned char> (index >> 24)};
			f.faceIndices = Fnv1a (le, 4, f.faceIndices);
		}
	f.vertexBytes = 14695981039346656037ull;
	for (int k = 0; k < 3; ++k)
	{
		f.box[k] = FLT_MAX;
		f.box[k + 3] = -FLT_MAX;
	}
	for (unsigned v = 0; v < f.vertices; ++v)
	{
		float p[3];
		m.GetVertex (v, p);
		f.vertexBytes = Fnv1a (p, sizeof p, f.vertexBytes);
		for (int k = 0; k < 3; ++k)
		{
			f.box[k] = std::min (f.box[k], p[k]);
			f.box[k + 3] = std::max (f.box[k + 3], p[k]);
		}
	}
	f.volume = ValidateMesh (m).signedVolume;
	return f;
}

double MaxAbsCoordinate (const Mesh &m)
{
	double result = 0.0;
	for (unsigned v = 0; v < m.GetNVertices (); ++v)
	{
		float p[3];
		m.GetVertex (v, p);
		for (const float c : p)
			result = std::max (result, static_cast<double> (std::fabs (c)));
	}
	return result;
}

}  // namespace

// Boucle 5 sources x 5 ordres x piedestal x entablement au niveau du maillage,
// reglages par defaut (volutes cochees, sans cannelure ni ornement) : maillage
// si et seulement si la configuration est disponible, sinon std::invalid_argument
// qui cite la source et l'ordre, et le bloc en cause ou l'absence de l'ordre.
TEST (TEST_cgarchi_classical_column_sources, every_configuration_builds_a_mesh_if_and_only_if_it_is_available)
{
	std::size_t built = 0, refused = 0, absent = 0;
	for (int src = 0; src < cl::kOrderSourceCount; ++src)
		for (int i = 0; i < cl::kOrderCount; ++i)
			for (const bool pedestal : {false, true})
				for (const bool entablature : {false, true})
				{
					const cl::OrderSource source = static_cast<cl::OrderSource> (src);
					const cl::Order order = static_cast<cl::Order> (i);
					const ClassicalColumnSettings s = Settings (source, order, pedestal, entablature);
					SCOPED_TRACE (Label (s));
					const cl::OrderData *o = cl::ClassicalOrders (source).Find (order);
					std::unique_ptr<Mesh> mesh;
					const std::string error = BuildError (s, &mesh);
					if (o && Available (*o, pedestal, entablature))
					{
						EXPECT_EQ (error, "");
						ASSERT_TRUE (mesh);
						EXPECT_GT (mesh->GetNFaces (), 0u);
						++built;
						continue;
					}
					EXPECT_TRUE (!mesh);
					const std::string label = cl::SourceOrderLabel (source, order);
					if (!o)
					{
						EXPECT_NE (error.find (label + " : ordre absent de la source"), std::string::npos) << error;
						++absent;
					}
					else
						EXPECT_NE (error.find (label + " : configuration indisponible : bloc "), std::string::npos) << error;
					++refused;
				}
	// Vignole 5 x 4 ; Palladio toscan 2 ; Serlio toscan et dorique 2 chacun.
	EXPECT_EQ (built, 26u);
	EXPECT_EQ (refused, 74u);
	// Vitruve composite (ordre null) : 4 configurations.
	EXPECT_EQ (absent, 4u);
}

// L'objet parametre suit la meme regle : maillage non vide et LastError vide si
// disponible, sinon maillage vide et LastError qui nomme la source et le bloc.
TEST (TEST_cgarchi_classical_column_sources, the_parameterized_column_reports_an_unavailable_configuration)
{
	std::size_t built = 0, refused = 0;
	cgarchi::ParameterizedClassicalColumn column;
	for (int src = 0; src < cl::kOrderSourceCount; ++src)
		for (int i = 0; i < cl::kOrderCount; ++i)
			for (const bool pedestal : {false, true})
				for (const bool entablature : {false, true})
				{
					const cl::OrderSource source = static_cast<cl::OrderSource> (src);
					const cl::Order order = static_cast<cl::Order> (i);
					ClassicalColumnSettings s = column.Settings ();
					s.source = src;
					s.order = i;
					s.pedestal = pedestal;
					s.entablature = entablature;
					SCOPED_TRACE (Label (s));
					column.SetSettings (s);
					column.Regenerate ();
					ASSERT_NE (column.GetMesh (), nullptr);
					const cl::OrderData *o = cl::ClassicalOrders (source).Find (order);
					if (o && Available (*o, pedestal, entablature))
					{
						EXPECT_EQ (column.LastError (), "");
						EXPECT_GT (column.GetMesh ()->GetNFaces (), 0u);
						EXPECT_FALSE (column.Profile ().vertices.empty ());
						++built;
					}
					else
					{
						EXPECT_NE (column.LastError ().find (cl::SourceOrderLabel (source, order)), std::string::npos)
							<< column.LastError ();
						EXPECT_TRUE (!o || column.LastError ().find ("bloc ") != std::string::npos) << column.LastError ();
						EXPECT_EQ (column.GetMesh ()->GetNFaces (), 0u);
						EXPECT_TRUE (column.Profile ().vertices.empty ());
						++refused;
					}
				}
	EXPECT_EQ (built, 26u);
	EXPECT_EQ (refused, 74u);
}

// Exclusions nommees : Vitruve ionique (Q4, congés du fut), Palladio dorique
// (Q3, intervalle), Palladio toscan a entablement (frise vide), Serlio a
// piedestal, corinthien et composite hors Vignole.
TEST (TEST_cgarchi_classical_column_sources, the_exclusions_name_their_source_order_and_block)
{
	struct Case
	{
		cl::OrderSource source;
		cl::Order order;
		bool pedestal, entablature;
		const char *expected;
	};
	const Case cases[] = {
		{cl::OrderSource::Vitruve, cl::Order::Ionic, false, false,
		 "vitruve ionique : configuration indisponible : bloc fut : fut_haut sans listel au bas"},
		{cl::OrderSource::Palladio, cl::Order::Doric, false, false,
		 "palladio dorique : configuration indisponible : bloc fut : hauteur du fut : intervalle"},
		{cl::OrderSource::Palladio, cl::Order::Tuscan, false, true,
		 "palladio toscan : configuration indisponible : bloc frise : membres vides (/ordres/toscan/blocs/frise/membres)"},
		{cl::OrderSource::Serlio, cl::Order::Doric, true, false, "serlio dorique : configuration indisponible : bloc piedestal"},
		{cl::OrderSource::Serlio, cl::Order::Corinthian, false, false, "serlio corinthien : configuration indisponible : bloc "},
		{cl::OrderSource::Palladio, cl::Order::Composite, false, false, "palladio composite : configuration indisponible : bloc "},
		{cl::OrderSource::Scamozzi, cl::Order::Composite, false, false,
		 "scamozzi composite (romano) : configuration indisponible : bloc "},
		{cl::OrderSource::Vitruve, cl::Order::Composite, false, false, "vitruve composite : ordre absent de la source"},
	};
	for (const Case &c : cases)
	{
		const ClassicalColumnSettings s = Settings (c.source, c.order, c.pedestal, c.entablature);
		SCOPED_TRACE (Label (s));
		const std::string error = BuildError (s);
		EXPECT_NE (error.find (c.expected), std::string::npos) << error;
		// Les cotes refusent la meme configuration.
		EXPECT_THROW (cgarchi::ComputeClassicalColumnLevels (s), std::invalid_argument);
	}
	// Positif : la colonne nue de chaque exclusion levee par une autre option se construit.
	EXPECT_EQ (BuildError (Settings (cl::OrderSource::Palladio, cl::Order::Tuscan, true, false)), "");
	EXPECT_EQ (BuildError (Settings (cl::OrderSource::Serlio, cl::Order::Doric, false, true)), "");
}

// Hors Vignole, les ornements ne sont pas lus : les cannelures sont refusees en
// nommant la source ; les volutes (sans donnees) et l'ornement corinthien ne
// sont jamais construits.
TEST (TEST_cgarchi_classical_column_sources, flutes_are_refused_and_volutes_absent_outside_vignole)
{
	for (const cl::OrderSource source : {cl::OrderSource::Serlio, cl::OrderSource::Palladio})
	{
		ClassicalColumnSettings s = Settings (source, cl::Order::Tuscan, false, false);
		SCOPED_TRACE (Label (s));
		ASSERT_EQ (BuildError (s), "");
		s.flutes = true;
		const std::string error = BuildError (s);
		EXPECT_NE (error.find (cl::SourceOrderLabel (source, cl::Order::Tuscan) +
		                       " : cannelures indisponibles : ornements de la source non lus"),
		           std::string::npos)
			<< error;
		EXPECT_THROW (cgarchi::ComputeClassicalColumnLevels (s), std::invalid_argument);
	}
	// Une configuration indisponible est nommee par son bloc avant les cannelures.
	ClassicalColumnSettings unavailable = Settings (cl::OrderSource::Palladio, cl::Order::Tuscan, false, true);
	unavailable.flutes = true;
	EXPECT_NE (BuildError (unavailable).find ("bloc frise"), std::string::npos);
	// Vignole : les cannelures du dorique se construisent toujours.
	ClassicalColumnSettings vignole = Settings (cl::OrderSource::Vignole, cl::Order::Doric, false, false);
	vignole.flutes = true;
	EXPECT_EQ (BuildError (vignole), "");

	// Aucun ordre d'une autre source ne porte volute ni cannelures ; volutes
	// cochees ou non, le maillage d'une configuration disponible est le meme.
	for (int src = 1; src < cl::kOrderSourceCount; ++src)
		for (int i = 0; i < cl::kOrderCount; ++i)
		{
			const cl::OrderSource source = static_cast<cl::OrderSource> (src);
			const cl::OrderData *o = cl::ClassicalOrders (source).Find (static_cast<cl::Order> (i));
			if (!o) continue;
			EXPECT_FALSE (o->volute.has_value ()) << cl::SourceOrderLabel (source, o->order);
			EXPECT_FALSE (o->flutes.has_value ()) << cl::SourceOrderLabel (source, o->order);
			if (!Available (*o, false, false)) continue;
			ClassicalColumnSettings s = Settings (source, o->order, false, false);
			s.capitalOrnaments = 2;
			s.volutes = true;
			std::unique_ptr<Mesh> with, without;
			ASSERT_EQ (BuildError (s, &with), "");
			s.volutes = false;
			s.capitalOrnaments = 0;
			ASSERT_EQ (BuildError (s, &without), "");
			std::string why;
			EXPECT_TRUE (SameMesh (*with, *without, why)) << cl::SourceOrderLabel (source, o->order) << " : " << why;
		}
}

// Corniche a mutules d'un dorique a entablement : refusee si les donnees n'ont
// pas de bloc corniche_mutules (la grammaire retomberait sur la corniche
// commune) ; « dentils », valeur par defaut, est neutre. La regle lit la donnee,
// pas le nom de la source.
TEST (TEST_cgarchi_classical_column_sources, mutules_are_refused_where_the_data_has_no_mutule_cornice)
{
	const std::string expected =
		"serlio dorique : corniche a mutules indisponible : bloc corniche_mutules absent des donnees de la source";
	ClassicalColumnSettings s = Settings (cl::OrderSource::Serlio, cl::Order::Doric, false, true);
	ASSERT_EQ (s.doricCornice, 0);
	ASSERT_EQ (BuildError (s), "");
	s.doricCornice = 1;
	const std::string error = BuildError (s);
	EXPECT_NE (error.find (expected), std::string::npos) << error;
	EXPECT_THROW (cgarchi::ComputeClassicalColumnLevels (s), std::invalid_argument);

	cgarchi::ParameterizedClassicalColumn column;
	column.SetSettings (s);
	column.Regenerate ();
	EXPECT_NE (column.LastError ().find (expected), std::string::npos) << column.LastError ();
	EXPECT_EQ (column.GetMesh ()->GetNFaces (), 0u);

	// Sans entablement, ou hors dorique, le reglage est sans objet.
	s.entablature = false;
	EXPECT_EQ (BuildError (s), "");
	ClassicalColumnSettings tuscan = Settings (cl::OrderSource::Serlio, cl::Order::Tuscan, false, true);
	tuscan.doricCornice = 1;
	EXPECT_EQ (BuildError (tuscan), "");
	// Vignole porte corniche_mutules : les mutules se construisent.
	ClassicalColumnSettings vignole = Settings (cl::OrderSource::Vignole, cl::Order::Doric, false, true);
	vignole.doricCornice = 1;
	EXPECT_EQ (BuildError (vignole), "");

	// Donnee d'auteur portant un bloc corniche_mutules : acceptee.
	s.entablature = true;
	cl::OrderData withMutules = cl::ClassicalOrders (cl::OrderSource::Serlio).Get (cl::Order::Doric);
	ASSERT_EQ (withMutules.FindBlock ("corniche_mutules"), nullptr);
	EXPECT_THROW (cl::detail::CheckSourceOrnaments (withMutules, s, "test"), std::invalid_argument);
	const cl::Block *cornice = withMutules.FindBlock ("corniche");
	ASSERT_NE (cornice, nullptr);
	cl::Block mutules = *cornice;
	mutules.key = "corniche_mutules";
	withMutules.blocks.push_back (mutules);
	EXPECT_NO_THROW (cl::detail::CheckSourceOrnaments (withMutules, s, "test"));
}

// Une source hors enumeration est refusee avant toute ecriture ; l'objet
// parametre la borne dans [0, kOrderSourceCount).
TEST (TEST_cgarchi_classical_column_sources, a_source_outside_the_enumeration_is_refused_or_clamped)
{
	for (const int source : {-1, cl::kOrderSourceCount})
	{
		ClassicalColumnSettings s;
		s.source = source;
		SCOPED_TRACE (source);
		cl::ColumnProfile profile;
		profile.height = 42.0;
		try
		{
			cgarchi::BuildClassicalColumnMesh (s, &profile);
			ADD_FAILURE () << "source acceptee";
		}
		catch (const std::invalid_argument &error)
		{
			EXPECT_NE (std::string (error.what ()).find ("source " + std::to_string (source) + " hors de [0, 5)"),
			           std::string::npos)
				<< error.what ();
		}
		EXPECT_EQ (profile.height, 42.0);
		EXPECT_THROW (cgarchi::ComputeClassicalColumnLevels (s), std::invalid_argument);
	}

	cgarchi::ParameterizedClassicalColumn column;
	ClassicalColumnSettings s = column.Settings ();
	s.source = 9;
	column.SetSettings (s);
	column.Regenerate ();
	EXPECT_EQ (column.Settings ().source, cl::kOrderSourceCount - 1);
	EXPECT_NE (column.LastError ().find ("scamozzi toscan"), std::string::npos) << column.LastError ();
	s.source = -4;
	column.SetSettings (s);
	column.Regenerate ();
	EXPECT_EQ (column.Settings ().source, 0);
	EXPECT_EQ (column.LastError (), "");
}

// « Source » est un ENUM des deux formes, choix dans l'ordre de OrderSource
// (persiste en entier) ; l'ecrire par son Parameter regle la source.
TEST (TEST_cgarchi_classical_column_sources, both_shapes_expose_the_source_parameter)
{
	const std::vector<std::string> expected {"Vignole", "Vitruvius", "Serlio", "Palladio", "Scamozzi"};
	ASSERT_EQ (expected.size (), static_cast<std::size_t> (cl::kOrderSourceCount));
	cgarchi::ParameterizedClassicalColumn column;
	cgarchi::ParameterizedClassicalColonnade colonnade;
	for (ParameterizedMesh *shape : {static_cast<ParameterizedMesh *> (&column),
	                                          static_cast<ParameterizedMesh *> (&colonnade)})
	{
		SCOPED_TRACE (shape->GetName ());
		std::vector<Parameter> parameters = shape->GetParameters ();
		const auto it = std::find_if (parameters.begin (), parameters.end (),
		                              [] (const Parameter &p) { return p.Id () == "Source"; });
		ASSERT_NE (it, parameters.end ());
		EXPECT_EQ (it->GetType (), Parameter::ENUM);
		EXPECT_EQ (it->GetChoices (), expected);
		EXPECT_EQ (it->GetInt (), 0);
		it->SetInt (static_cast<int> (cl::OrderSource::Serlio));
		std::vector<Parameter> again = shape->GetParameters ();
		const auto read = std::find_if (again.begin (), again.end (),
		                                [] (const Parameter &p) { return p.Id () == "Source"; });
		EXPECT_EQ (read->GetInt (), static_cast<int> (cl::OrderSource::Serlio));
	}
	EXPECT_EQ (column.Settings ().source, static_cast<int> (cl::OrderSource::Serlio));
	column.Regenerate ();
	EXPECT_EQ (column.LastError (), "");
	EXPECT_GT (column.GetMesh ()->GetNFaces (), 0u);
}

// La colonnade refuse toute source autre que Vignole, en la nommant.
TEST (TEST_cgarchi_classical_column_sources, the_colonnade_is_refused_outside_vignole)
{
	cgarchi::ParameterizedClassicalColonnade colonnade;
	ASSERT_EQ (colonnade.LastError (), "");
	ASSERT_GT (colonnade.GetMesh ()->GetNFaces (), 0u);
	for (int src = 1; src < cl::kOrderSourceCount; ++src)
	{
		std::vector<Parameter> parameters = colonnade.GetParameters ();
		for (Parameter &p : parameters)
			if (p.Id () == "Source") p.SetInt (src);
		colonnade.Regenerate ();
		const std::string key = cl::OrderSourceKey (static_cast<cl::OrderSource> (src));
		SCOPED_TRACE (key);
		EXPECT_NE (colonnade.LastError ().find ("Classical Colonnade : source " + key + " : colonnade reservee a vignole"),
		           std::string::npos)
			<< colonnade.LastError ();
		EXPECT_EQ (colonnade.GetMesh ()->GetNFaces (), 0u);
	}
}

// classical-column/v1 : « source » facultatif, ecrit hors de vignole seulement,
// relu a l'identique ; valeur inconnue refusee.
TEST (TEST_cgarchi_classical_column_sources, the_column_document_reads_and_writes_the_source)
{
	ClassicalColumnSettings vignole;
	const std::string vignoleText = cgarchi::ExportClassicalColumnJson (vignole);
	EXPECT_EQ (json::parse (vignoleText).count ("source"), 0u);
	const std::optional<ClassicalColumnSettings> vignoleBack = cgarchi::LoadClassicalColumnFromJson (vignoleText);
	ASSERT_TRUE (vignoleBack.has_value ());
	EXPECT_EQ (vignoleBack->source, 0);

	for (int src = 1; src < cl::kOrderSourceCount; ++src)
	{
		const std::string key = cl::OrderSourceKey (static_cast<cl::OrderSource> (src));
		SCOPED_TRACE (key);
		ClassicalColumnSettings s;
		s.source = src;
		const std::string text = cgarchi::ExportClassicalColumnJson (s);
		EXPECT_EQ (json::parse (text)["source"], key);
		const std::optional<ClassicalColumnSettings> back = cgarchi::LoadClassicalColumnFromJson (text);
		ASSERT_TRUE (back.has_value ());
		EXPECT_EQ (back->source, src);
		EXPECT_EQ (cgarchi::ExportClassicalColumnJson (*back), text);
	}

	// Ecrit explicitement « vignole » : accepte, et reecrit sans le champ.
	json spelled = json::parse (vignoleText);
	spelled["source"] = "vignole";
	const std::optional<ClassicalColumnSettings> read = cgarchi::LoadClassicalColumnFromJson (spelled.dump ());
	ASSERT_TRUE (read.has_value ());
	EXPECT_EQ (cgarchi::ExportClassicalColumnJson (*read), vignoleText);

	for (const json &bad : {json ("inconnu"), json (2), json ("Palladio")})
	{
		SCOPED_TRACE (bad.dump ());
		json doc = json::parse (vignoleText);
		doc["source"] = bad;
		cgarchi::GothicBuildReport report;
		EXPECT_FALSE (cgarchi::LoadClassicalColumnFromJson (doc.dump (), &report).has_value ());
		ASSERT_FALSE (report.entries.empty ());
		EXPECT_EQ (report.entries.front ().parameter, "source");
		EXPECT_EQ (report.entries.front ().code,
		           static_cast<int> (bad.is_string () ? cgarchi::GothicBuildError::JsonValue : cgarchi::GothicBuildError::JsonType));
	}

	ClassicalColumnSettings outside;
	outside.source = cl::kOrderSourceCount;
	EXPECT_THROW (cgarchi::ExportClassicalColumnJson (outside), std::invalid_argument);
	outside.source = -1;
	EXPECT_THROW (cgarchi::ExportClassicalColumnJson (outside), std::invalid_argument);
}

// Cotes : celles du profil de la source, sommet du maillage compris.
TEST (TEST_cgarchi_classical_column_sources, the_levels_of_another_source_are_those_of_its_mesh)
{
	for (const ClassicalColumnSettings &s : {Settings (cl::OrderSource::Serlio, cl::Order::Doric, false, true),
	                                         Settings (cl::OrderSource::Palladio, cl::Order::Tuscan, true, false)})
	{
		SCOPED_TRACE (Label (s));
		cl::ColumnProfile profile;
		const std::unique_ptr<Mesh> mesh = cgarchi::BuildClassicalColumnMesh (s, &profile);
		const cgarchi::ClassicalColumnLevels levels = cgarchi::ComputeClassicalColumnLevels (s);
		const cl::OrderData &order =
		    cl::ClassicalOrders (static_cast<cl::OrderSource> (s.source)).Get (static_cast<cl::Order> (s.order));
		const double scale = s.module / order.partsPerModule;
		EXPECT_NEAR (levels.top, profile.height * scale, 1e-12 * levels.top);
		const Fingerprint f = FingerprintOf (*mesh);
		EXPECT_NEAR (f.box[5], levels.top, 4.0 * FLT_EPSILON * levels.top);
		EXPECT_EQ (levels.pedestalTop.has_value (), s.pedestal);
		EXPECT_EQ (levels.entablatureFoot.has_value (), s.entablature);
		EXPECT_LT (levels.shaftFoot, levels.shaftTop);
		EXPECT_LT (levels.capitalBottom, levels.capitalTop);
	}
}

// R1 : la colonne de Serlio au dorique, congés du fut compris, est un maillage
// ferme, oriente, sans defaut de ValidateMesh ; de meme pour les cinq autres
// configurations generees hors Vignole.
TEST (TEST_cgarchi_classical_column_sources, the_meshes_of_the_other_sources_are_valid_closed_solids)
{
	for (const ClassicalColumnSettings &s : {Settings (cl::OrderSource::Palladio, cl::Order::Tuscan, false, false),
	                                         Settings (cl::OrderSource::Palladio, cl::Order::Tuscan, true, false),
	                                         Settings (cl::OrderSource::Serlio, cl::Order::Tuscan, false, false),
	                                         Settings (cl::OrderSource::Serlio, cl::Order::Tuscan, false, true),
	                                         Settings (cl::OrderSource::Serlio, cl::Order::Doric, false, false),
	                                         Settings (cl::OrderSource::Serlio, cl::Order::Doric, false, true)})
	{
		SCOPED_TRACE (Label (s));
		cl::ColumnProfile profile;
		const std::unique_ptr<Mesh> mesh = cgarchi::BuildClassicalColumnMesh (s, &profile);
		EXPECT_GT (profile.shaft.footFillet, 0.0);
		EXPECT_GT (profile.shaft.topFillet, 0.0);
		MeshValidationOptions options;
		options.checkSelfIntersection = false;
		const MeshValidationReport report = ValidateMesh (*mesh, options);
		EXPECT_TRUE (report.IsValid ());
		EXPECT_EQ (report.components, 1u);
		EXPECT_GT (report.signedVolume, 0.0);
	}
}

// Empreintes des six configurations generees hors Vignole (tableau du plan §3) aux
// reglages par defaut (module 1, 48/6, volutes cochees). Comptes, FNV-1a des
// indices, boite et volume portables ; FNV-1a des octets des sommets sous MSVC
// seulement (dernier bit, FMA). Donnees de version 2026-11-29.1, references MSVC
// Release.
TEST (TEST_cgarchi_classical_column_sources, the_fingerprints_of_the_configurations_of_the_other_sources_are_frozen)
{
	struct Row
	{
		cl::OrderSource source;
		int order;
		bool pedestal, entablature;
		unsigned vertices, faces;
		std::uint64_t faceIndices, vertexBytes;
		float box[6];
		double volume;
	};
	static const Row kRows[] = {
		{cl::OrderSource::Palladio, 0, false, false, 3166, 6328, 0xd2939b03ca3f6905ull, 0xe1c4cdf46659136dull, {-1.33333337f, -1.33333337f, 0.f, 1.33333337f, 1.33333337f, 14.000001f}, 42.712173889690099},
		{cl::OrderSource::Palladio, 0, true, false, 3262, 6520, 0xcf619bde5eec60b9ull, 0xa32ea4d0f39ad3d0ull, {-1.4000001f, -1.4000001f, 0.f, 1.4000001f, 1.4000001f, 16.f}, 58.39217259132004},
		{cl::OrderSource::Serlio, 0, false, false, 3166, 6328, 0xd2939b03ca3f6905ull, 0xc0f3387cf46d5227ull, {-1.41421342f, -1.41421342f, 0.f, 1.41421342f, 1.41421342f, 12.f}, 37.631580916850652},
		{cl::OrderSource::Serlio, 0, false, true, 3934, 7864, 0x89b0df558457d345ull, 0x4e860314b39073b5ull, {-1.75f, -1.75f, 0.f, 1.75f, 1.75f, 15.f}, 50.690063787878884},
		{cl::OrderSource::Serlio, 1, false, false, 4658, 9312, 0xfc4c626d1ce28a65ull, 0xd2806a6e5ec7b1ffull, {-1.5f, -1.5f, 0.f, 1.5f, 1.5f, 14.f}, 45.9461192917706},
		{cl::OrderSource::Serlio, 1, false, true, 6098, 12192, 0xc2c8d7776311e625ull, 0xe4c8e113d77750cfull, {-2.16250014f, -2.16250014f, 0.f, 2.16250014f, 2.16250014f, 17.7291679f}, 65.845740115715756},
	};
	ASSERT_EQ (sizeof kRows / sizeof kRows[0], 6u);
	for (const Row &row : kRows)
	{
		ASSERT_EQ (cl::ClassicalOrders (row.source).version, "2026-11-29.1");
		const ClassicalColumnSettings s = Settings (row.source, static_cast<cl::Order> (row.order), row.pedestal, row.entablature);
		SCOPED_TRACE (Label (s));
		const std::unique_ptr<Mesh> mesh = cgarchi::BuildClassicalColumnMesh (s);
		const Fingerprint f = FingerprintOf (*mesh);
		char line[512];
		std::snprintf (line, sizeof line,
		               "{cl::OrderSource::%s, %d, %s, %s, %u, %u, 0x%016llxull, 0x%016llxull, {%.9gf, %.9gf, %.9gf, %.9gf, %.9gf, %.9gf}, %.17g},",
		               row.source == cl::OrderSource::Palladio ? "Palladio" : "Serlio", row.order, row.pedestal ? "true" : "false",
		               row.entablature ? "true" : "false", f.vertices, f.faces, static_cast<unsigned long long> (f.faceIndices),
		               static_cast<unsigned long long> (f.vertexBytes), f.box[0], f.box[1], f.box[2], f.box[3], f.box[4], f.box[5],
		               f.volume);
		SCOPED_TRACE (line);
		EXPECT_EQ (f.vertices, row.vertices);
		EXPECT_EQ (f.faces, row.faces);
		EXPECT_EQ (f.faceIndices, row.faceIndices);
#if defined (_MSC_VER)
		EXPECT_EQ (f.vertexBytes, row.vertexBytes);
#endif
		const double tolerance = 4.0 * FLT_EPSILON * std::max (1.0, MaxAbsCoordinate (*mesh));
		for (int k = 0; k < 6; ++k)
			EXPECT_NEAR (f.box[k], row.box[k], tolerance) << k;
		EXPECT_NEAR (f.volume, row.volume, 1e-6 * std::fabs (row.volume));
	}
}
