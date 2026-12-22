#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <functional>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

#include <cgarchi/classical_monument.h>
#include <cgarchi/classical_monument_data.h>
#include <cgarchi/classical_monument_provenance.h>
#include "../src/cgmesh/mesh.h"

// ===========================================================================
//  Cles d'appui des pieces d'un monument, et leur accord avec les conversions
// ===========================================================================

using namespace cgarchi::classical;
using nlohmann::json;

namespace
{

const MonumentData &Parthenon ()
{
	return EmbeddedMonument ("temple-parthenon");
}

// Un element et un cote.
using Piece = std::pair<TempleElement, PeristyleSide>;

std::set<Piece> EmittedPieces (const MonumentData &data)
{
	std::set<Piece> pieces;
	for (const TempleMeshPart &part : BuildMonumentMesh (data).parts)
		pieces.insert ({part.address.element, part.address.side});
	return pieces;
}

std::set<TempleElement> ElementsOf (const std::set<Piece> &pieces)
{
	std::set<TempleElement> elements;
	for (const Piece &piece : pieces)
		elements.insert (piece.first);
	return elements;
}

std::set<TempleElement> TableElements (MonumentVariant variant)
{
	std::set<TempleElement> elements;
	for (const ElementProvenance &entry : ElementProvenances (variant))
		elements.insert (entry.element);
	return elements;
}

ElementProvenance ProvenanceOf (const MonumentData &data, TempleElement element, PeristyleSide side = PeristyleSide::Front)
{
	return ElementProvenanceOf (data, {element, side, 0});
}

bool Contains (const std::vector<std::string> &keys, const std::string &key)
{
	return std::find (keys.begin (), keys.end (), key) != keys.end ();
}

std::string RefusalOf (const std::function<void ()> &f)
{
	try
	{
		f ();
	}
	catch (const std::invalid_argument &e)
	{
		return e.what ();
	}
	return "";
}

// Chemins des valeurs a statut du document JSON, lus sans le lecteur de monument.
void CollectValuePaths (const json &node, const std::string &path, std::set<std::string> &out)
{
	if (node.is_object ())
	{
		if (node.contains ("status"))
			out.insert (path);
		else
			for (const auto &member : node.items ())
				CollectValuePaths (member.value (), path.empty () ? member.key () : path + "." + member.key (), out);
	}
	else if (node.is_array ())
		for (std::size_t i = 0; i < node.size (); ++i)
			CollectValuePaths (node[i], path + "[" + std::to_string (i) + "]", out);
}

// Cles consommees qui n'entrent dans aucun jeu, par motif (registre MT-3, MT-12).
struct ExcludedKeys
{
	const char              *reason;
	std::vector<std::string> keys;
};

const std::vector<ExcludedKeys> &Exclusions ()
{
	static const std::vector<ExcludedKeys> exclusions = {
		{"placement : entraxes, axes, positions, pterons, salles",
		 {"peristyle.frontSpacing", "peristyle.flankSpacing", "peristyle.frontCornerSpacing",
		  "peristyle.flankCornerSpacing", "cellaPlan.pteronEast", "cellaPlan.pteronWest", "cellaPlan.eastWallPosition",
		  "cellaPlan.westWallPosition", "cellaPlan.roomLengths[0]", "prostylePorches.east.endSpacing",
		  "prostylePorches.east.meanSpacing", "prostylePorches.east.axisPosition", "prostylePorches.west.endSpacing",
		  "prostylePorches.west.meanSpacing", "prostylePorches.west.axisPosition", "naosColonnade.flank.firstAxis",
		  "naosColonnade.flank.meanSpacing", "naosColonnade.flank.backSpacing", "naosColonnade.back.meanSpacing",
		  "naosColonnade.axisSpan", "ceilings.pteronEastWest.beamSpacing", "ceilings.porches.beamSpacing"}},
		{"placement : appuis et debords sur les pieces voisines",
		 {"ceilings.porches.halfBeamOverhang", "ceilings.porches.wallBearing", "ceilings.porches.slabRib"}},
		{"placement : plan du tympan, melee aux entraxes dans halfDepth + tympanumFace", {"pediment.tympanumFace"}},
		{"comptes, rangs et repartition de pieces",
		 {"krepis.stepCount", "peristyle.frontColumns", "peristyle.flankColumns", "cellaPlan.deducedRoom",
		  "cellaPlan.naosRoom", "prostylePorches.east.columnCount", "prostylePorches.west.columnCount",
		  "naosColonnade.flank.columnCount", "naosColonnade.back.columnCount",
		  "ceilings.pteronEastWest.eastBeamCount", "ceilings.pteronEastWest.westBeamCount",
		  "ceilings.porches.beamCount", "roof.tiles.rowCount", "roof.tiles.tileRows", "roof.tiles.antefixIntervals",
		  "roof.tiles.wideCoverEvery"}},
		{"controles : aucune dimension d'une piece construite", {"roof.eaves.rebate", "roof.eaves.antefixPlinthHeight"}},
	};
	return exclusions;
}

} // namespace

TEST (TEST_cgarchi_classical_monument_provenance, every_emitted_piece_of_the_parthenon_has_one_entry_and_no_entry_is_idle)
{
	const std::set<Piece> emitted = EmittedPieces (Parthenon ());
	const std::set<Piece> outside = EmittedPieces (MonumentExterior (Parthenon ()));
	EXPECT_EQ (ElementsOf (emitted).size (), 37u);
	EXPECT_EQ (ElementsOf (outside).size (), 13u);
	EXPECT_EQ (TableElements (MonumentVariant::CellaPlan), ElementsOf (emitted));
	EXPECT_EQ (TableElements (MonumentVariant::NoCella), ElementsOf (outside));

	// Chaque piece a une entree, une seule ; chaque entree et chacun de ses cotes ont une piece.
	EXPECT_EQ (ElementProvenances (MonumentVariant::CellaPlan).size (), 39u);
	for (const Piece &piece : emitted)
	{
		int entries = 0;
		for (const ElementProvenance &entry : ElementProvenances (MonumentVariant::CellaPlan))
			entries += entry.element == piece.first &&
			                   (entry.sides.empty () || std::count (entry.sides.begin (), entry.sides.end (), piece.second) > 0)
			               ? 1
			               : 0;
		EXPECT_EQ (entries, 1) << static_cast<int> (piece.first) << " cote " << static_cast<int> (piece.second);
		EXPECT_EQ (ProvenanceOf (Parthenon (), piece.first, piece.second).element, piece.first);
	}
	for (const ElementProvenance &entry : ElementProvenances (MonumentVariant::CellaPlan))
		for (const PeristyleSide side : entry.sides)
			EXPECT_EQ (emitted.count ({entry.element, side}), 1u) << static_cast<int> (entry.element);

	for (const Piece &piece : outside)
	{
		const ElementProvenance with = ProvenanceOf (Parthenon (), piece.first, piece.second);
		const ElementProvenance without = ProvenanceOf (MonumentExterior (Parthenon ()), piece.first, piece.second);
		EXPECT_EQ (without.carrier, with.carrier);
		EXPECT_EQ (without.keys, with.keys);
	}
}

TEST (TEST_cgarchi_classical_monument_provenance, every_key_is_in_the_document_and_consumed_by_a_declared_part)
{
	std::set<std::string> documented;
	CollectValuePaths (json::parse (cgarchi::TempleParthenonJson ()), "", documented);
	ASSERT_GT (documented.size (), 200u);
	for (const ElementProvenance &entry : ElementProvenances (MonumentVariant::CellaPlan))
	{
		SCOPED_TRACE (static_cast<int> (entry.element));
		EXPECT_TRUE (Contains (entry.keys, entry.carrier)) << entry.carrier;
		EXPECT_EQ (std::set<std::string> (entry.keys.begin (), entry.keys.end ()).size (), entry.keys.size ());
		for (const std::string &key : entry.keys)
			EXPECT_EQ (documented.count (key), 1u) << key;
		EXPECT_EQ (UnconsumedKeys (Parthenon (), entry), std::vector<std::string> {});

		// Chaque partie heritee est une dependance de la partie, et sert.
		const std::vector<MonumentPart> dependencies = MonumentPartDependencies (entry.part);
		for (const MonumentPart part : entry.inherited)
		{
			EXPECT_EQ (std::count (dependencies.begin (), dependencies.end (), part), 1);
			ElementProvenance alone = entry;
			alone.inherited.erase (std::find (alone.inherited.begin (), alone.inherited.end (), part));
			EXPECT_FALSE (UnconsumedKeys (Parthenon (), alone).empty ()) << static_cast<int> (part);
		}
	}
}

TEST (TEST_cgarchi_classical_monument_provenance, an_invented_or_foreign_key_is_detected)
{
	ElementProvenance entry = ProvenanceOf (Parthenon (), TempleElement::Triglyph);
	entry.keys.push_back ("entablature.triglyphDepth");
	entry.keys.push_back ("columns.height");
	EXPECT_EQ (UnconsumedKeys (Parthenon (), entry),
	           (std::vector<std::string> {"entablature.triglyphDepth", "columns.height"}));
	entry = ProvenanceOf (Parthenon (), TempleElement::Triglyph);
	entry.carrier = "entablature.triglyphDepth";
	EXPECT_EQ (UnconsumedKeys (Parthenon (), entry), std::vector<std::string> {"entablature.triglyphDepth"});
}

// Toute cle consommee est dans un jeu ou exclue avec son motif, jamais les deux ni aucun.
TEST (TEST_cgarchi_classical_monument_provenance, every_consumed_key_is_in_an_entry_or_excluded_with_a_reason)
{
	std::set<std::string> consumed, used, excluded;
	for (std::size_t i = 0; i < kMonumentPartCount; ++i)
		for (const std::string &key : ConsumedMonumentKeys (Parthenon (), static_cast<MonumentPart> (i)))
			consumed.insert (key);
	for (const ElementProvenance &entry : ElementProvenances (MonumentVariant::CellaPlan))
	{
		const PeristyleSide side = entry.sides.empty () ? PeristyleSide::Front : entry.sides.front ();
		const ElementProvenance piece = ProvenanceOf (Parthenon (), entry.element, side);
		for (const std::string &key : piece.keys)
			used.insert (key);
	}
	for (const ExcludedKeys &group : Exclusions ())
		for (const std::string &key : group.keys)
		{
			EXPECT_TRUE (excluded.insert (key).second) << "doublon : " << key;
			EXPECT_EQ (consumed.count (key), 1u) << "exclusion sans objet : " << key;
			EXPECT_EQ (used.count (key), 0u) << key << " exclue (" << group.reason << ") mais dans un jeu";
		}
	for (const std::string &key : consumed)
		EXPECT_EQ (used.count (key) + excluded.count (key), 1u) << key;
}

// MT-11 : les plafonds est et ouest et ceux des flancs lisent deux objets du document, sans melange.
TEST (TEST_cgarchi_classical_monument_provenance, ceiling_blocks_and_slabs_read_the_object_of_their_side)
{
	MonumentData noFlanks = Parthenon ();
	noFlanks.ceilings.pteronFlanks.reset ();
	const struct
	{
		TempleElement element;
		const char   *carrier;
	} ceilings[] = {{TempleElement::CeilingBlock, "blockWidth"}, {TempleElement::CeilingSlab, "slabThickness"}};
	for (const auto &c : ceilings)
	{
		SCOPED_TRACE (c.carrier);
		for (const PeristyleSide side : {PeristyleSide::Front, PeristyleSide::Back, PeristyleSide::Left, PeristyleSide::Right})
		{
			const bool flank = side == PeristyleSide::Left || side == PeristyleSide::Right;
			const std::string object = flank ? "ceilings.pteronFlanks." : "ceilings.pteronEastWest.";
			const ElementProvenance entry = ProvenanceOf (Parthenon (), c.element, side);
			EXPECT_EQ (entry.carrier, object + c.carrier);
			for (const std::string &key : entry.keys)
				EXPECT_EQ (key.rfind (object, 0), 0u) << key;
			// Sans flancs au document, les pieces est et ouest repondent encore.
			EXPECT_EQ (RefusalOf ([&] { ProvenanceOf (noFlanks, c.element, side); }),
			           flank ? "Provenance : '" + entry.keys.front () +
			                       "' n'est pas consommee par le document 'temple-parthenon'"
			                 : "");
		}
	}
}

TEST (TEST_cgarchi_classical_monument_provenance, a_cella_plan_of_another_shape_is_refused_by_name)
{
	const auto refusal = [] (const std::function<void (MonumentCellaPlan &)> &change) {
		MonumentData data = Parthenon ();
		change (data.cellaPlan);
		return RefusalOf ([&] { ProvenanceOf (data, TempleElement::CrossWall); });
	};
	EXPECT_EQ (refusal ([] (MonumentCellaPlan &) {}), "");
	EXPECT_EQ (refusal ([] (MonumentCellaPlan &p) {
		           p.stepHeights.push_back (p.stepHeights.back ());
		           p.treads.push_back (p.treads.back ());
	           }),
	           "Provenance : 'cellaPlan.stepHeights' a 3 degres, la table en decrit 2");
	EXPECT_EQ (refusal ([] (MonumentCellaPlan &p) {
		           p.crossWalls.push_back (p.crossWalls.back ());
		           p.roomLengths.push_back (p.roomLengths.back ());
	           }),
	           "Provenance : 'cellaPlan.crossWalls' a 4 murs, la table en decrit 3");
	EXPECT_EQ (refusal ([] (MonumentCellaPlan &p) { p.crossWalls[1].door = p.crossWalls[0].door; }),
	           "Provenance : 'cellaPlan.crossWalls[1].door' presente, la table decrit une porte au premier et au "
	           "dernier mur seulement");
	EXPECT_EQ (refusal ([] (MonumentCellaPlan &p) { p.crossWalls[2].door.reset (); }),
	           "Provenance : 'cellaPlan.crossWalls[2].door' absente, la table decrit une porte au premier et au "
	           "dernier mur seulement");
}

// Cles a repli : au jeu si et seulement si la conversion les lit dans ce document.
TEST (TEST_cgarchi_classical_monument_provenance, optional_keys_follow_the_document)
{
	EXPECT_TRUE (Contains (ProvenanceOf (Parthenon (), TempleElement::Column).keys, "columns.grooveDepth"));
	EXPECT_FALSE (Contains (ProvenanceOf (Parthenon (), TempleElement::Entablature).keys, "entablature.innerFace"));

	const MonumentData exterior = MonumentExterior (EmbeddedMonument ("temple-hephaistos"));
	ASSERT_EQ (MonumentVariantOf (exterior), MonumentVariant::NoCella);
	EXPECT_FALSE (Contains (ProvenanceOf (exterior, TempleElement::Column).keys, "columns.grooveDepth"));
	EXPECT_TRUE (Contains (ProvenanceOf (exterior, TempleElement::Entablature).keys, "entablature.innerFace"));
	for (const Piece &piece : EmittedPieces (exterior))
	{
		const ElementProvenance entry = ProvenanceOf (exterior, piece.first, piece.second);
		EXPECT_TRUE (entry.optionalKeys.empty ());
		EXPECT_EQ (UnconsumedKeys (exterior, entry), std::vector<std::string> {});
	}
}

TEST (TEST_cgarchi_classical_monument_provenance, a_document_with_a_cella_block_is_refused_by_the_name_of_its_variant)
{
	const MonumentData &hephaistos = EmbeddedMonument ("temple-hephaistos");
	EXPECT_EQ (MonumentVariantOf (hephaistos), MonumentVariant::Cella);
	EXPECT_EQ (MonumentVariantOf (Parthenon ()), MonumentVariant::CellaPlan);
	EXPECT_EQ (MonumentVariantOf (MonumentExterior (Parthenon ())), MonumentVariant::NoCella);

	// Tous ses elements, ceux que les deux variantes partagent compris.
	const std::set<TempleElement> emitted = ElementsOf (EmittedPieces (hephaistos));
	EXPECT_EQ (emitted.size (), 36u);
	for (const TempleElement element : emitted)
		EXPECT_EQ (RefusalOf ([&] { ProvenanceOf (hephaistos, element); }),
		           "Provenance : variante 'cella' du document sans table des cles d'appui")
			<< static_cast<int> (element);
}

TEST (TEST_cgarchi_classical_monument_provenance, an_element_or_a_key_foreign_to_the_document_is_refused_by_name)
{
	EXPECT_EQ (RefusalOf ([] { ProvenanceOf (Parthenon (), TempleElement::NaosFloor); }),
	           "Provenance : element 9 sans entree dans la variante 'cellaPlan'");
	const MonumentData exterior = MonumentExterior (Parthenon ());
	EXPECT_EQ (RefusalOf ([&] { ProvenanceOf (exterior, TempleElement::PorchColumn); }),
	           "Provenance : element 16 sans entree dans la variante 'sans cella'");
	MonumentData noAntae = Parthenon ();
	noAntae.cellaPlan.antae.reset ();
	EXPECT_EQ (RefusalOf ([&] { ProvenanceOf (noAntae, TempleElement::Anta); }),
	           "Provenance : 'cellaPlan.antae.headLength' n'est pas consommee par le document 'temple-parthenon'");
}

// D5 : les colonnes interieures sont celle du peristyle mise a l'echelle.
TEST (TEST_cgarchi_classical_monument_provenance, inner_columns_rest_on_the_keys_of_the_peristyle_column)
{
	const ElementProvenance porch = ProvenanceOf (Parthenon (), TempleElement::PorchColumn);
	for (const char *key : {"columns.echinusHeight", "columns.echinusJunctionDepth", "columns.echinusJunctionRetreat",
	                        "columns.echinusTopRetreat", "columns.echinusLipRadius"})
		EXPECT_TRUE (Contains (porch.keys, key)) << key;

	// Tout ce que la colonne du peristyle consomme, sauf le diametre d'angle et la rainure recalculee.
	std::set<std::string> expected;
	for (const std::string &key : ConsumedMonumentKeys (Parthenon (), MonumentPart::Columns))
		if (key != "columns.cornerLowerDiameter" && key != "columns.grooveDepth")
			expected.insert (key);
	for (const TempleElement element :
	     {TempleElement::PorchColumn, TempleElement::ColonnadeLowerColumn, TempleElement::ColonnadeUpperColumn})
	{
		std::set<std::string> inherited;
		const ElementProvenance entry = ProvenanceOf (Parthenon (), element);
		for (const std::string &key : entry.keys)
			if (key.rfind ("columns.", 0) == 0)
				inherited.insert (key);
		EXPECT_EQ (inherited, expected) << static_cast<int> (element);
	}
}

TEST (TEST_cgarchi_classical_monument_provenance, consumed_keys_are_those_a_blank_block_misses_plus_the_given_fallbacks)
{
	// Colonnes sans valeur : toute cle consommee manque, et la cle a repli n'est pas lue.
	MonumentData blank = Parthenon ();
	blank.columns = MonumentColumns ();
	std::vector<std::string> keys = MissingMonumentKeys (blank, MonumentPart::Columns);
	ASSERT_EQ (keys.size (), 21u);
	EXPECT_EQ (ConsumedMonumentKeys (blank, MonumentPart::Columns), keys);
	keys.push_back ("columns.grooveDepth");
	EXPECT_EQ (ConsumedMonumentKeys (Parthenon (), MonumentPart::Columns), keys);

	// Face interieure : manquante au Parthenon, donnee a l'Hephaisteion ; suite et polygones presents.
	const std::vector<std::string> ring = ConsumedMonumentKeys (Parthenon (), MonumentPart::Entablature);
	EXPECT_EQ (ring.size (), 45u);
	EXPECT_FALSE (Contains (ring, "entablature.innerFace"));
	EXPECT_TRUE (Contains (ring, "entablature.triglyphDivisions"));
	EXPECT_TRUE (Contains (ConsumedMonumentKeys (EmbeddedMonument ("temple-hephaistos"), MonumentPart::Entablature),
	                       "entablature.innerFace"));
	EXPECT_TRUE (Contains (ConsumedMonumentKeys (Parthenon (), MonumentPart::Pediment), "pediment.rakingSection"));
	EXPECT_TRUE (Contains (ConsumedMonumentKeys (Parthenon (), MonumentPart::Roof), "roof.sima.section"));

	// Partie absente du document : rien n'est consomme.
	EXPECT_TRUE (ConsumedMonumentKeys (Parthenon (), MonumentPart::Epicranitis).empty ());
	EXPECT_TRUE (ConsumedMonumentKeys (MonumentExterior (Parthenon ()), MonumentPart::Cella).empty ());
}
