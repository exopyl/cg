#include <gtest/gtest.h>

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <iterator>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include <cgarchi/architecture_gothic.h>
#include <cgarchi/classical_acanthus.h>
#include <cgarchi/classical_column_detail.h>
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
// grammaire et du maillage.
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
	// Vignole 5 x 4 ; Palladio toscan 2 ; Serlio toscan et dorique 2 chacun ; Scamozzi 5 x 4.
	EXPECT_EQ (built, 46u);
	EXPECT_EQ (refused, 54u);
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
	EXPECT_EQ (built, 46u);
	EXPECT_EQ (refused, 54u);
}

// Exclusions nommees : Vitruve ionique (Q4, congés du fut), Palladio dorique
// (Q3, intervalle), Palladio toscan a entablement (frise vide), Serlio a
// piedestal, corinthien et composite de Serlio et de Palladio.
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

// Chapiteau d'auteur construit sans ornement : la colonne se construit, et
// l'avertissement nomme l'ornement non trace et les reglages sans effet
// (debt_cgarchi.md, E11).
TEST (TEST_cgarchi_classical_column_sources, author_capitals_built_without_ornament_are_reported)
{
	const std::string volutes =
		" : chapiteau construit sans ornement : volutes non tracees, absentes des donnees de la source ; "
		"Volutes sans effet";
	const std::string acanthus =
		" : chapiteau construit sans ornement : acanthe non tracee, absente des donnees de la source ; "
		"Volutes et Capital ornaments sans effet";
	const struct
	{
		cl::Order order;
		std::string expected;
	} cases[] = {
		{cl::Order::Ionic,      "scamozzi ionique" + volutes},
		{cl::Order::Corinthian, "scamozzi corinthien" + acanthus},
		{cl::Order::Composite,  "scamozzi composite (romano)" + volutes},
	};
	for (const auto &c : cases)
	{
		ClassicalColumnSettings s = Settings (cl::OrderSource::Scamozzi, c.order, false, false);
		s.capitalOrnaments = 2;
		SCOPED_TRACE (Label (s));
		EXPECT_EQ (cgarchi::ClassicalColumnWarnings (s), c.expected);
		cgarchi::ParameterizedClassicalColumn column;
		column.SetSettings (s);
		column.Regenerate ();
		ASSERT_EQ (column.LastError (), "");
		ASSERT_GT (column.GetMesh ()->GetNFaces (), 0u);
		EXPECT_EQ (column.Warnings (), c.expected);
	}
}

TEST (TEST_cgarchi_classical_column_sources, no_ornament_warning_for_scamozzi_tuscan_doric_nor_vignole)
{
	for (const cl::Order order : {cl::Order::Tuscan, cl::Order::Doric})
	{
		const ClassicalColumnSettings s = Settings (cl::OrderSource::Scamozzi, order, false, false);
		SCOPED_TRACE (Label (s));
		EXPECT_EQ (cgarchi::ClassicalColumnWarnings (s), "");
		cgarchi::ParameterizedClassicalColumn column;
		column.SetSettings (s);
		column.Regenerate ();
		ASSERT_EQ (column.LastError (), "");
		EXPECT_EQ (column.Warnings (), "");
	}
	for (int i = 0; i < cl::kOrderCount; ++i)
	{
		ClassicalColumnSettings s = Settings (cl::OrderSource::Vignole, static_cast<cl::Order> (i), false, false);
		s.capitalOrnaments = 2;
		SCOPED_TRACE (Label (s));
		EXPECT_EQ (cgarchi::ClassicalColumnWarnings (s), "");
		cgarchi::ParameterizedClassicalColumn column;
		column.SetSettings (s);
		column.Regenerate ();
		ASSERT_EQ (column.LastError (), "");
		EXPECT_EQ (column.Warnings (), "");
	}
}

// L'avertissement suit la derniere generation : efface par une configuration
// sans avertissement, absent d'une generation en echec.
TEST (TEST_cgarchi_classical_column_sources, ornament_warning_follows_the_last_generation)
{
	cgarchi::ParameterizedClassicalColumn column;
	ClassicalColumnSettings s = Settings (cl::OrderSource::Scamozzi, cl::Order::Ionic, false, false);
	column.SetSettings (s);
	column.Regenerate ();
	ASSERT_NE (column.Warnings (), "");
	s.flutes = true;
	column.SetSettings (s);
	column.Regenerate ();
	ASSERT_NE (column.LastError (), "");
	EXPECT_EQ (column.Warnings (), "");
	column.SetSettings (Settings (cl::OrderSource::Vignole, cl::Order::Ionic, false, false));
	column.Regenerate ();
	ASSERT_EQ (column.LastError (), "");
	EXPECT_EQ (column.Warnings (), "");
}

// Parmi les colonnes nues disponibles de toutes les sources, seuls les trois
// chapiteaux ornes de Scamozzi sont avertis : la regle lit les donnees.
TEST (TEST_cgarchi_classical_column_sources, ornament_warning_covers_exactly_the_available_author_capitals_without_data)
{
	std::vector<std::string> warned;
	for (int src = 0; src < cl::kOrderSourceCount; ++src)
		for (int i = 0; i < cl::kOrderCount; ++i)
		{
			const cl::OrderSource source = static_cast<cl::OrderSource> (src);
			const cl::OrderData *o = cl::ClassicalOrders (source).Find (static_cast<cl::Order> (i));
			if (!o || !Available (*o, false, false)) continue;
			if (!cgarchi::ClassicalColumnWarnings (Settings (source, o->order, false, false)).empty ())
				warned.push_back (cl::SourceOrderLabel (source, o->order));
		}
	EXPECT_EQ (warned, (std::vector<std::string> {"scamozzi ionique", "scamozzi corinthien", "scamozzi composite (romano)"}));
}

// Capacites de donnees lues par l'avertissement (detail::OrderHasData) : la
// capacite "acanthus" est calculee sur les donnees chargees (HasAcanthusData) ;
// seul le corinthien de Vignole la porte, et retirer l'abaque la lui ote.
// "volute" et "flutes" suivent les donnees lues ; toute autre cle est fausse.
TEST (TEST_cgarchi_classical_column_sources, the_data_capabilities_are_computed_from_the_loaded_data)
{
	std::size_t capable = 0;
	for (int src = 0; src < cl::kOrderSourceCount; ++src)
		for (int i = 0; i < cl::kOrderCount; ++i)
		{
			const cl::OrderSource source = static_cast<cl::OrderSource> (src);
			const cl::OrderData *o = cl::ClassicalOrders (source).Find (static_cast<cl::Order> (i));
			if (!o) continue;
			SCOPED_TRACE (cl::SourceOrderLabel (source, o->order));
			const bool expected = source == cl::OrderSource::Vignole && o->order == cl::Order::Corinthian;
			EXPECT_EQ (cl::HasAcanthusData (*o), expected);
			EXPECT_EQ (cl::detail::OrderHasData (*o, "acanthus"), expected);
			EXPECT_EQ (cl::detail::OrderHasData (*o, "volute"), o->volute.has_value ());
			EXPECT_EQ (cl::detail::OrderHasData (*o, "flutes"), o->flutes.has_value ());
			EXPECT_FALSE (cl::detail::OrderHasData (*o, "unknown"));
			capable += cl::HasAcanthusData (*o) ? 1 : 0;
		}
	EXPECT_EQ (capable, 1u);

	cl::OrderData corinthian = cl::ClassicalOrders ().Get (cl::Order::Corinthian);
	ASSERT_TRUE (cl::HasAcanthusData (corinthian));
	for (cl::Block &block : corinthian.blocks)
		if (block.key == "chapiteau")
			block.members.erase (std::remove_if (block.members.begin (), block.members.end (),
			                                     [] (const cl::Member &m) { return m.name == "B · abaco"; }),
			                     block.members.end ());
	EXPECT_FALSE (cl::HasAcanthusData (corinthian));
	EXPECT_FALSE (cl::detail::OrderHasData (corinthian, "acanthus"));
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

	// Scamozzi dorique a entablement : construit a denticules, refuse a mutules.
	ClassicalColumnSettings scamozzi = Settings (cl::OrderSource::Scamozzi, cl::Order::Doric, false, true);
	ASSERT_EQ (BuildError (scamozzi), "");
	scamozzi.doricCornice = 1;
	EXPECT_NE (BuildError (scamozzi).find ("scamozzi dorique : corniche a mutules indisponible : bloc corniche_mutules absent"),
	           std::string::npos)
		<< BuildError (scamozzi);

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
	// Cannelures refusees hors Vignole : le refus nomme la source bornee.
	s.flutes = true;
	column.SetSettings (s);
	column.Regenerate ();
	EXPECT_EQ (column.Settings ().source, cl::kOrderSourceCount - 1);
	EXPECT_NE (column.LastError ().find ("scamozzi toscan"), std::string::npos) << column.LastError ();
	s.source = -4;
	s.flutes = false;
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

namespace
{

// Chapiteau portant un ornement noyau/enveloppe : l'option « Ornament envelope »
// change son trace.
bool HasCoreEnvelopeCapital (const cl::OrderData &o)
{
	const cl::Block *capital = o.FindBlock ("chapiteau");
	return capital && std::any_of (capital->members.begin (), capital->members.end (), [] (const cl::Member &m) {
		       return m.projection.kind == cl::ProjectionKind::CoreEnvelope;
	       });
}

// Configurations disponibles hors Vignole aux reglages par defaut, dans l'ordre
// source, ordre, piedestal, entablement ; chacune suivie de sa variante a
// enveloppe d'ornement si le chapiteau en porte une.
std::vector<ClassicalColumnSettings> OtherSourceConfigurations ()
{
	std::vector<ClassicalColumnSettings> result;
	for (int src = 1; src < cl::kOrderSourceCount; ++src)
		for (int i = 0; i < cl::kOrderCount; ++i)
		{
			const cl::OrderSource source = static_cast<cl::OrderSource> (src);
			const cl::OrderData *o = cl::ClassicalOrders (source).Find (static_cast<cl::Order> (i));
			if (!o) continue;
			for (const bool pedestal : {false, true})
				for (const bool entablature : {false, true})
				{
					if (!Available (*o, pedestal, entablature)) continue;
					ClassicalColumnSettings s = Settings (source, o->order, pedestal, entablature);
					result.push_back (s);
					if (!HasCoreEnvelopeCapital (*o)) continue;
					s.envelope = true;
					result.push_back (s);
				}
		}
	return result;
}

std::string EnvelopeLabel (const ClassicalColumnSettings &s)
{
	return Label (s) + (s.envelope ? " enveloppe" : "");
}

}  // namespace

// R1 : toute configuration disponible hors Vignole, congés du fut compris, est
// un maillage ferme, oriente, d'une composante, sans defaut de ValidateMesh,
// avec et sans enveloppe d'ornement.
TEST (TEST_cgarchi_classical_column_sources, the_meshes_of_the_other_sources_are_valid_closed_solids)
{
	const std::vector<ClassicalColumnSettings> configurations = OtherSourceConfigurations ();
	// Palladio toscan 2 ; Serlio toscan et dorique 2 chacun ; Scamozzi 5 x 4, et
	// l'enveloppe des 4 du corinthien et des 4 du romain.
	ASSERT_EQ (configurations.size (), 34u);
	for (const ClassicalColumnSettings &s : configurations)
	{
		SCOPED_TRACE (EnvelopeLabel (s));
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

// Empreintes de toutes les configurations generees hors Vignole
// (OtherSourceConfigurations) aux reglages par defaut (module 1, 48/6, volutes
// cochees), enveloppe d'ornement comprise. Comptes, FNV-1a des indices, boite et
// volume portables ; FNV-1a des octets des sommets sous MSVC seulement (dernier
// bit, FMA). Donnees de version 2026-11-29.1 (Palladio, Serlio) et 2026-12-02.2
// (Scamozzi), references MSVC Release.
TEST (TEST_cgarchi_classical_column_sources, the_fingerprints_of_the_configurations_of_the_other_sources_are_frozen)
{
	struct Row
	{
		cl::OrderSource source;
		int order;
		bool pedestal, entablature, envelope;
		unsigned vertices, faces;
		std::uint64_t faceIndices, vertexBytes;
		float box[6];
		double volume;
	};
	static const Row kRows[] = {
		{cl::OrderSource::Palladio, 0, false, false, false, 3166, 6328, 0xd2939b03ca3f6905ull, 0xe1c4cdf46659136dull, {-1.33333337f, -1.33333337f, 0.f, 1.33333337f, 1.33333337f, 14.000001f}, 42.712173889690099},
		{cl::OrderSource::Palladio, 0, true, false, false, 3262, 6520, 0xcf619bde5eec60b9ull, 0xa32ea4d0f39ad3d0ull, {-1.4000001f, -1.4000001f, 0.f, 1.4000001f, 1.4000001f, 16.f}, 58.39217259132004},
		{cl::OrderSource::Serlio, 0, false, false, false, 3166, 6328, 0xd2939b03ca3f6905ull, 0xc0f3387cf46d5227ull, {-1.41421342f, -1.41421342f, 0.f, 1.41421342f, 1.41421342f, 12.f}, 37.631580916850652},
		{cl::OrderSource::Serlio, 0, false, true, false, 3934, 7864, 0x89b0df558457d345ull, 0x4e860314b39073b5ull, {-1.75f, -1.75f, 0.f, 1.75f, 1.75f, 15.f}, 50.690063787878884},
		{cl::OrderSource::Serlio, 1, false, false, false, 4658, 9312, 0xfc4c626d1ce28a65ull, 0xd2806a6e5ec7b1ffull, {-1.5f, -1.5f, 0.f, 1.5f, 1.5f, 14.f}, 45.9461192917706},
		{cl::OrderSource::Serlio, 1, false, true, false, 6098, 12192, 0xc2c8d7776311e625ull, 0xe4c8e113d77750cfull, {-2.16250014f, -2.16250014f, 0.f, 2.16250014f, 2.16250014f, 17.7291679f}, 65.845740115715756},
		{cl::OrderSource::Scamozzi, 0, false, false, false, 3650, 7296, 0x61304fa08c4165b5ull, 0xc7a5b356d77bd3faull, {-1.33333337f, -1.33333337f, 0.f, 1.33333337f, 1.33333337f, 15.000001f}, 45.915248523545479},
		{cl::OrderSource::Scamozzi, 0, true, false, false, 4370, 8736, 0xd5f15b35529171a5ull, 0x7fcf1c5ed74c6e14ull, {-1.56111121f, -1.56111121f, 0.f, 1.56111121f, 1.56111121f, 18.7500019f}, 75.161142700480994},
		{cl::OrderSource::Scamozzi, 0, false, true, false, 5954, 11904, 0x0ca60f9713efc6e5ull, 0x9355a2da52350fcbull, {-2.05000019f, -2.05000019f, 0.f, 2.05000019f, 2.05000019f, 18.7855568f}, 65.134951765438842},
		{cl::OrderSource::Scamozzi, 0, true, true, false, 6674, 13344, 0xb9f138ed11b7df3dull, 0x6e2b03eef7bb18b1ull, {-2.05000019f, -2.05000019f, 0.f, 2.05000019f, 2.05000019f, 22.5355568f}, 94.380842592594547},
		{cl::OrderSource::Scamozzi, 1, false, false, false, 4658, 9312, 0xfc4c626d1ce28a65ull, 0xf49792a4eb4a29feull, {-1.37500012f, -1.37500012f, 0.f, 1.37500012f, 1.37500012f, 17.f}, 52.239197993211242},
		{cl::OrderSource::Scamozzi, 1, false, true, false, 7202, 14400, 0x0ed1d2e1b79079ddull, 0x1cd780160e13c795ull, {-2.48000002f, -2.48000002f, 0.f, 2.48000002f, 2.48000002f, 21.2333336f}, 79.280082509878596},
		{cl::OrderSource::Scamozzi, 1, true, false, false, 6818, 13632, 0x8e5074b8d6852655ull, 0x50f2a8e5f9ff5332ull, {-2.02065229f, -2.02065229f, 0.f, 2.02065229f, 2.02065229f, 21.5333347f}, 98.615627807162454},
		{cl::OrderSource::Scamozzi, 1, true, true, false, 9362, 18720, 0xa1db59a8a528a785ull, 0x9a0d51d7c0585637ull, {-2.48000002f, -2.48000002f, 0.f, 2.48000002f, 2.48000002f, 25.7666683f}, 125.65652912181652},
		{cl::OrderSource::Scamozzi, 2, false, false, false, 5538, 11072, 0x4e00f26bcffaa3e5ull, 0x7c3ad22cd123c158ull, {-1.38888896f, -1.38888896f, 0.f, 1.38888896f, 1.38888896f, 17.5f}, 59.596290263966353},
		{cl::OrderSource::Scamozzi, 2, false, true, false, 9234, 18464, 0xcabd790495e8245dull, 0xbe97450249d95e7full, {-2.39583349f, -2.39583349f, 0.f, 2.39583349f, 2.39583349f, 21.0000019f}, 85.221588248356767},
		{cl::OrderSource::Scamozzi, 2, true, false, false, 9234, 18464, 0x694ab92b049ff7edull, 0x59746983c8368eb0ull, {-1.90303993f, -1.90303993f, 0.f, 1.90303993f, 1.90303993f, 22.5000019f}, 107.66039321468602},
		{cl::OrderSource::Scamozzi, 2, true, true, false, 12930, 25856, 0xc62cf5eb7896f095ull, 0x1c5c6c66beac36d2ull, {-2.39583349f, -2.39583349f, 0.f, 2.39583349f, 2.39583349f, 26.0000019f}, 133.28568153554579},
		{cl::OrderSource::Scamozzi, 3, false, false, false, 4894, 9784, 0xc2d4d704b5583c81ull, 0xaca8c5bfe7a22849ull, {-1.37500012f, -1.37500012f, 0.f, 1.37500012f, 1.37500012f, 20.0000019f}, 65.27259390733191},
		{cl::OrderSource::Scamozzi, 3, false, false, true, 4898, 9792, 0xa1cd24bd7d763685ull, 0xb8432a18046ff71cull, {-2.f, -2.f, 0.f, 2.f, 2.f, 20.0000019f}, 72.208521331100442},
		{cl::OrderSource::Scamozzi, 3, false, true, false, 8734, 17464, 0xc373ea2502994a91ull, 0xf48fccc4fd3802d8ull, {-2.47500014f, -2.47500014f, 0.f, 2.47500014f, 2.47500014f, 24.0000019f}, 96.086210853645696},
		{cl::OrderSource::Scamozzi, 3, false, true, true, 8738, 17472, 0x56fa70a29df719bdull, 0x85aecddc77f671a9ull, {-2.47500014f, -2.47500014f, 0.f, 2.47500014f, 2.47500014f, 24.0000019f}, 103.02213827741383},
		{cl::OrderSource::Scamozzi, 3, true, false, false, 8254, 16504, 0x0207eb50ef1fc5a8ull, 0x38c4e703b14c1e52ull, {-1.94602287f, -1.94602287f, 0.f, 1.94602287f, 1.94602287f, 26.6666679f}, 126.08150198144824},
		{cl::OrderSource::Scamozzi, 3, true, false, true, 8258, 16512, 0x5080b3e0ac638f35ull, 0x157ef55915c470abull, {-2.f, -2.f, 0.f, 2.f, 2.f, 26.6666679f}, 133.0174228375576},
		{cl::OrderSource::Scamozzi, 3, true, true, false, 12094, 24184, 0x3d107089053e6120ull, 0x8bfa6e03456e51c3ull, {-2.47500014f, -2.47500014f, 0.f, 2.47500014f, 2.47500014f, 30.6666679f}, 156.8950985229053},
		{cl::OrderSource::Scamozzi, 3, true, true, true, 12098, 24192, 0x07be51df3b8a95e5ull, 0xbab75dbd8aae451eull, {-2.47500014f, -2.47500014f, 0.f, 2.47500014f, 2.47500014f, 30.6666679f}, 163.83101937901449},
		{cl::OrderSource::Scamozzi, 4, false, false, false, 4126, 8248, 0x8f1012fcab24d711ull, 0x3b4fa553330f08d4ull, {-1.39583337f, -1.39583337f, 0.f, 1.39583337f, 1.39583337f, 19.5000019f}, 64.213779307859539},
		{cl::OrderSource::Scamozzi, 4, false, false, true, 4130, 8256, 0x5f6f2073e760e38dull, 0x66608d0619171ae6ull, {-2.f, -2.f, 0.f, 2.f, 2.f, 19.5000019f}, 71.638323619571565},
		{cl::OrderSource::Scamozzi, 4, false, true, false, 8158, 16312, 0xc4a9072fd622cdd9ull, 0x6e314ff5993aef3bull, {-2.41547632f, -2.41547632f, 0.f, 2.41547632f, 2.41547632f, 23.4000015f}, 91.68109894867402},
		{cl::OrderSource::Scamozzi, 4, false, true, true, 8162, 16320, 0x1d92eb51ab0b8345ull, 0x5d26ba44cefbc795ull, {-2.41547632f, -2.41547632f, 0.f, 2.41547632f, 2.41547632f, 23.4000015f}, 99.105643260386074},
		{cl::OrderSource::Scamozzi, 4, true, false, false, 7246, 14488, 0xdf7fe520d2ccf93dull, 0x9de07f90f3063315ull, {-1.92916679f, -1.92916679f, 0.f, 1.92916679f, 1.92916679f, 25.5000019f}, 121.24699185844331},
		{cl::OrderSource::Scamozzi, 4, true, false, true, 7250, 14496, 0x11d777fe45734dc5ull, 0x38b7ac1929232477ull, {-2.f, -2.f, 0.f, 2.f, 2.f, 25.5000019f}, 128.67153617015521},
		{cl::OrderSource::Scamozzi, 4, true, true, false, 11278, 22552, 0x17560867055026a5ull, 0xdb4a790dbdb3d94aull, {-2.41547632f, -2.41547632f, 0.f, 2.41547632f, 2.41547632f, 29.4000015f}, 148.71430351112915},
		{cl::OrderSource::Scamozzi, 4, true, true, true, 11282, 22560, 0xaa5c07c80957e32dull, 0xeccc5072d121046cull, {-2.41547632f, -2.41547632f, 0.f, 2.41547632f, 2.41547632f, 29.4000015f}, 156.13884782284086},
	};
	constexpr std::size_t kRowCount = sizeof kRows / sizeof kRows[0];
	ASSERT_EQ (kRowCount, 34u);
	// La table couvre exactement les configurations generees hors Vignole.
	const std::vector<ClassicalColumnSettings> configurations = OtherSourceConfigurations ();
	ASSERT_EQ (configurations.size (), kRowCount);
	for (const ClassicalColumnSettings &s : configurations)
		EXPECT_EQ (std::count_if (std::begin (kRows), std::end (kRows),
		                          [&] (const Row &row) {
			                          return static_cast<int> (row.source) == s.source && row.order == s.order &&
			                                 row.pedestal == s.pedestal && row.entablature == s.entablature &&
			                                 row.envelope == s.envelope;
		                          }),
		           1)
			<< EnvelopeLabel (s);
	for (const Row &row : kRows)
	{
		ASSERT_EQ (cl::ClassicalOrders (row.source).version,
		           row.source == cl::OrderSource::Scamozzi ? "2026-12-02.2" : "2026-11-29.1");
		ClassicalColumnSettings s = Settings (row.source, static_cast<cl::Order> (row.order), row.pedestal, row.entablature);
		s.envelope = row.envelope;
		SCOPED_TRACE (EnvelopeLabel (s));
		const std::unique_ptr<Mesh> mesh = cgarchi::BuildClassicalColumnMesh (s);
		const Fingerprint f = FingerprintOf (*mesh);
		char line[512];
		std::snprintf (line, sizeof line,
		               "{cl::OrderSource::%s, %d, %s, %s, %s, %u, %u, 0x%016llxull, 0x%016llxull, {%.9gf, %.9gf, %.9gf, %.9gf, %.9gf, %.9gf}, %.17g},",
		               row.source == cl::OrderSource::Palladio ? "Palladio"
		               : row.source == cl::OrderSource::Serlio ? "Serlio"
		                                                       : "Scamozzi",
		               row.order, row.pedestal ? "true" : "false", row.entablature ? "true" : "false",
		               row.envelope ? "true" : "false", f.vertices, f.faces, static_cast<unsigned long long> (f.faceIndices),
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
