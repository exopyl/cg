#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iterator>
#include <map>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

#include <cgarchi/classical_material_views.h>
#include <cgarchi/classical_monument.h>
#include <cgarchi/classical_monument_data.h>
#include <cgarchi/classical_monument_provenance.h>
#include "../src/cgmesh/material.h"
#include "../src/cgmesh/mesh.h"

// ===========================================================================
//  Vues de provenance du temple et leurs palettes
// ===========================================================================

using namespace cgarchi::classical;
using nlohmann::json;

namespace
{

using Axis = ProvenanceAxis;
using Level = ProvenanceLevel;
using Strings = std::vector<std::string>;

struct ViewKind
{
	Axis  axis;
	Level level;
};
constexpr ViewKind kViews[] = {{Axis::Source, Level::Carrier},
                               {Axis::Source, Level::ExactSet},
                               {Axis::Status, Level::Carrier},
                               {Axis::Status, Level::ExactSet}};

std::string NameOf (const ViewKind &kind)
{
	return std::string (kind.axis == Axis::Source ? "source" : "statut") +
	       (kind.level == Level::Carrier ? ", porteuse" : ", jeu exact");
}

constexpr PeristyleSide kSides[] = {PeristyleSide::Front, PeristyleSide::Right, PeristyleSide::Back, PeristyleSide::Left};

const MonumentData &Parthenon ()
{
	return EmbeddedMonument ("temple-parthenon");
}

const MonumentBuild &ParthenonBuild ()
{
	static const MonumentBuild build = BuildMonumentMesh (Parthenon ());
	return build;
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

// Statut et sources ecrits dans le JSON, par chemin, lus sans le lecteur de monument.
struct Written
{
	std::string status;
	Strings     sources;
};

void CollectWritten (const json &node, const std::string &path, std::map<std::string, Written> &out)
{
	if (node.is_object () && node.contains ("status"))
		out[path] = {node["status"].get<std::string> (), node["sources"].get<Strings> ()};
	else if (node.is_object ())
		for (const auto &member : node.items ())
			CollectWritten (member.value (), path.empty () ? member.key () : path + "." + member.key (), out);
	else if (node.is_array ())
		for (std::size_t i = 0; i < node.size (); ++i)
			CollectWritten (node[i], path + "[" + std::to_string (i) + "]", out);
}

std::map<std::string, Written> WrittenIn (std::string_view text)
{
	std::map<std::string, Written> out;
	CollectWritten (json::parse (text), "", out);
	return out;
}

// Mots du document, du plus sur au moins sur (registre MT-1), et leur nom de classe.
const std::vector<std::pair<std::string, std::string>> &StatusWords ()
{
	static const std::vector<std::pair<std::string, std::string>> words = {
		{"mesur\303\251", "mesure"},     {"lu", "lu"},                 {"d\303\251duit", "deduit"},
		{"restitution", "restitution"}, {"convention", "convention"}, {"manquant", "manquant"}};
	return words;
}

// Classe attendue de `keys`, calculee depuis le JSON seul.
std::string ExpectedClass (const std::map<std::string, Written> &written, const Strings &keys, Axis axis)
{
	std::set<std::string> values;
	bool noSource = false;
	for (const std::string &key : keys)
	{
		const Written &w = written.at (key);
		noSource = noSource || w.sources.empty ();
		if (axis == Axis::Source)
			values.insert (w.sources.begin (), w.sources.end ());
		else
			values.insert (w.status);
	}
	Strings names;
	if (axis == Axis::Source)
	{
		names.assign (values.begin (), values.end ());
		if (noSource)
			names.push_back ("sans-source");
	}
	else
		for (const auto &word : StatusWords ())
			if (values.count (word.first) > 0)
				names.push_back (word.second);
	std::string joined;
	for (const std::string &name : names)
		joined += (joined.empty () ? "" : "+") + name;
	return (axis == Axis::Status ? "statut:" : "source:") + joined;
}

MaterialPalette PaletteOf (const MonumentData &data, const ViewKind &kind)
{
	const Strings classes = TempleProvenanceView (data, kind.axis, kind.level).Classes ();
	return kind.axis == Axis::Source ? SourcePalette (data.sources, classes, kind.level) : StatusPalette (classes);
}

using Rgb = std::vector<double>;   // sRGB, 0 a 1

Rgb ColorOf (const MaterialPalette &palette, const std::string &key)
{
	const std::unique_ptr<Material> material = palette.at (key) ();
	const auto *color = dynamic_cast<const MaterialColor *> (material.get ());
	if (color == nullptr)
		return {};
	return {color->GetFloatRed (), color->GetFloatGreen (), color->GetFloatBlue ()};
}

// Ecart CIE76 (distance dans CIELAB, blanc D65).
double ColorGap (const Rgb &a, const Rgb &b)
{
	const auto lab = [] (const Rgb &c) {
		const auto linear = [] (double v) { return v <= 0.04045 ? v / 12.92 : std::pow ((v + 0.055) / 1.055, 2.4); };
		const auto f = [] (double t) { return t > 0.008856 ? std::cbrt (t) : 7.787 * t + 16.0 / 116.0; };
		const double r = linear (c.at (0)), g = linear (c.at (1)), bl = linear (c.at (2));
		const double x = f ((0.4124 * r + 0.3576 * g + 0.1805 * bl) / 0.95047);
		const double y = f (0.2126 * r + 0.7152 * g + 0.0722 * bl);
		const double z = f ((0.0193 * r + 0.1192 * g + 0.9505 * bl) / 1.08883);
		return Rgb {116.0 * y - 16.0, 500.0 * (x - y), 200.0 * (y - z)};
	};
	const Rgb p = lab (a), q = lab (b);
	return std::hypot (p[0] - q[0], p[1] - q[1], p[2] - q[2]);
}

// Gris des faces sans materiau dans un GLB (kDefaultGrey, mesh_io_gltf.cpp).
const Rgb kUnassignedGrey = {0.5, 0.5, 0.5};

// Seuil d'ecart entre deux couleurs d'une palette : dix fois l'ecart juste perceptible (2,3).
constexpr double kMinColorGap = 23.0;

void ExpectDistinguishable (const std::map<std::string, Rgb> &colors)
{
	for (auto a = colors.begin (); a != colors.end (); ++a)
	{
		EXPECT_GT (ColorGap (a->second, kUnassignedGrey), kMinColorGap) << a->first;
		for (auto b = std::next (a); b != colors.end (); ++b)
			EXPECT_GT (ColorGap (a->second, b->second), kMinColorGap) << a->first << " et " << b->first;
	}
}

} // namespace

TEST (TEST_cgarchi_classical_material_views, the_classes_of_the_parthenon_are_listed_in_legend_order)
{
	const auto classes = [] (Axis axis, Level level) { return TempleProvenanceView (Parthenon (), axis, level).Classes (); };
	EXPECT_EQ (classes (Axis::Source, Level::Carrier),
	           (Strings {"source:F", "source:O", "source:Or", "source:P", "source:W", "source:Or+P", "source:P+W",
	                     "source:sans-source"}));
	EXPECT_EQ (classes (Axis::Source, Level::ExactSet),
	           (Strings {"source:F", "source:Or", "source:P", "source:F+Or", "source:Or+P", "source:Or+sans-source",
	                     "source:P+sans-source", "source:M+Or+P", "source:O+P+sans-source", "source:Or+P+W",
	                     "source:Or+P+sans-source", "source:O+Or+P+sans-source", "source:Or+P+W+sans-source",
	                     "source:Or+P+Z+sans-source"}));
	EXPECT_EQ (classes (Axis::Status, Level::Carrier),
	           (Strings {"statut:mesure", "statut:lu", "statut:deduit", "statut:restitution", "statut:convention"}));
	EXPECT_EQ (classes (Axis::Status, Level::ExactSet),
	           (Strings {"statut:lu+deduit", "statut:lu+convention", "statut:restitution+convention",
	                     "statut:mesure+lu+deduit", "statut:lu+deduit+convention",
	                     "statut:mesure+lu+deduit+convention", "statut:mesure+lu+deduit+restitution+convention"}));
	EXPECT_EQ (TempleProvenanceView (Parthenon (), Axis::Source).Classes (), classes (Axis::Source, Level::Carrier));
}

// Statut et sources relus dans le JSON ; les cles du jeu et la porteuse viennent de la table des cles d'appui.
TEST (TEST_cgarchi_classical_material_views, each_piece_has_the_class_computed_from_the_embedded_json)
{
	const std::map<std::string, Written> written = WrittenIn (cgarchi::TempleParthenonJson ());
	for (const ViewKind &kind : kViews)
	{
		SCOPED_TRACE (NameOf (kind));
		const TempleProvenanceView view (Parthenon (), kind.axis, kind.level);
		std::set<std::string> expectedClasses;
		std::size_t wrong = 0;
		for (const TempleMeshPart &part : ParthenonBuild ().parts)
		{
			const ElementProvenance piece = ElementProvenanceOf (Parthenon (), part.address);
			const std::string expected =
			    ExpectedClass (written, kind.level == Level::Carrier ? Strings {piece.carrier} : piece.keys, kind.axis);
			expectedClasses.insert (expected);
			wrong += view.ClassOf (part.address) != expected ? 1u : 0u;
		}
		EXPECT_EQ (wrong, 0u) << "sur " << ParthenonBuild ().parts.size () << " pieces";
		const Strings classes = view.Classes ();
		EXPECT_EQ (std::set<std::string> (classes.begin (), classes.end ()), expectedClasses);
	}
}

TEST (TEST_cgarchi_classical_material_views, origins_are_those_written_in_the_embedded_documents)
{
	const struct
	{
		const char      *name;
		std::string_view text;
	} documents[] = {{"temple-parthenon", cgarchi::TempleParthenonJson ()},
	                 {"temple-hephaistos", cgarchi::TempleHephaistosJson ()},
	                 {"temple-ares", cgarchi::TempleAresJson ()}};
	for (const auto &document : documents)
	{
		SCOPED_TRACE (document.name);
		const MonumentData &data = EmbeddedMonument (document.name);
		const std::map<std::string, Written> written = WrittenIn (document.text);
		const std::map<std::string, MonumentOrigin> origins = MonumentOrigins (data);
		std::set<std::string> consumed, given;
		for (std::size_t i = 0; i < kMonumentPartCount; ++i)
			for (const std::string &key : ConsumedMonumentKeys (data, static_cast<MonumentPart> (i)))
				consumed.insert (key);
		const std::map<MonumentStatus, std::string> words = {
			{MonumentStatus::Measured, "mesur\303\251"},     {MonumentStatus::Read, "lu"},
			{MonumentStatus::Deduced, "d\303\251duit"},      {MonumentStatus::Restitution, "restitution"},
			{MonumentStatus::Convention, "convention"},     {MonumentStatus::Missing, "manquant"}};
		for (const auto &[key, origin] : origins)
		{
			given.insert (key);
			ASSERT_EQ (written.count (key), 1u) << key;
			EXPECT_EQ (words.at (origin.status), written.at (key).status) << key;
			EXPECT_EQ (origin.sources, written.at (key).sources) << key;
		}
		EXPECT_FALSE (given.empty ());
		EXPECT_EQ (given, consumed);
	}
}

// MT-11 jusqu'a la classe.
TEST (TEST_cgarchi_classical_material_views, ceiling_blocks_show_the_source_of_their_side)
{
	const TempleProvenanceView view (Parthenon (), Axis::Source);
	for (const PeristyleSide side : kSides)
	{
		const bool flank = side == PeristyleSide::Left || side == PeristyleSide::Right;
		EXPECT_EQ (view.ClassOf ({TempleElement::CeilingBlock, side, 0}), flank ? "source:Or" : "source:F")
			<< static_cast<int> (side);
	}
}

// D5 : l'echine d'une colonne de porche est celle du peristyle ; elle compte au jeu exact, pas dans la porteuse.
TEST (TEST_cgarchi_classical_material_views, a_porch_column_shows_the_source_of_the_peristyle_echinus)
{
	const TempleAddress porch = {TempleElement::PorchColumn, PeristyleSide::Front, 0};
	const Strings keys = ElementProvenanceOf (Parthenon (), porch).keys;
	EXPECT_TRUE (std::any_of (keys.begin (), keys.end (),
	                          [] (const std::string &key) { return key.rfind ("columns.echinus", 0) == 0; }));

	MonumentData data = Parthenon ();
	data.columns.echinusHeight.sources = {"K"};
	EXPECT_EQ (TempleProvenanceView (Parthenon (), Axis::Source, Level::ExactSet).ClassOf (porch).find ('K'),
	           std::string::npos);
	EXPECT_NE (TempleProvenanceView (data, Axis::Source, Level::ExactSet).ClassOf (porch).find ('K'), std::string::npos);
	EXPECT_EQ (TempleProvenanceView (data, Axis::Source).ClassOf (porch),
	           TempleProvenanceView (Parthenon (), Axis::Source).ClassOf (porch));
}

// Dt-246 : pour toute adresse, ClassOf rend une classe de la legende ou le refus de la table des cles d'appui, et
// chaque classe de la legende est rendue.
TEST (TEST_cgarchi_classical_material_views, class_of_returns_exactly_the_legend_or_the_refusal_of_the_table)
{
	MonumentData noFlanks = Parthenon ();
	noFlanks.ceilings.pteronFlanks.reset ();
	const MonumentData documents[] = {Parthenon (), noFlanks, MonumentExterior (Parthenon ()),
	                                  MonumentExterior (EmbeddedMonument ("temple-hephaistos")),
	                                  EmbeddedMonument ("temple-ares")};
	for (std::size_t d = 0; d < std::size (documents); ++d)
		for (const ViewKind &kind : kViews)
		{
			SCOPED_TRACE (std::to_string (d) + ", " + NameOf (kind));
			const TempleProvenanceView view (documents[d], kind.axis, kind.level);
			const Strings legend = view.Classes ();
			std::set<std::string> returned;
			for (int element = 0; element <= static_cast<int> (TempleElement::Antefix); ++element)
				for (const PeristyleSide side : kSides)
				{
					const TempleAddress address = {static_cast<TempleElement> (element), side, 3};
					const std::string refusal = RefusalOf ([&] { returned.insert (view.ClassOf (address)); });
					EXPECT_EQ (refusal, RefusalOf ([&] { ElementProvenanceOf (documents[d], address); })) << element;
				}
			EXPECT_FALSE (legend.empty ());
			EXPECT_EQ (std::set<std::string> (legend.begin (), legend.end ()), returned);
			EXPECT_EQ (legend.size (), returned.size ()) << "doublon";
		}
}

TEST (TEST_cgarchi_classical_material_views, a_document_refused_by_the_table_is_refused_with_the_same_message)
{
	const MonumentData &hephaistos = EmbeddedMonument ("temple-hephaistos");
	MonumentData threeSteps = Parthenon ();
	threeSteps.cellaPlan.stepHeights.push_back (threeSteps.cellaPlan.stepHeights.back ());
	for (const MonumentData *data : {&hephaistos, static_cast<const MonumentData *> (&threeSteps)})
	{
		const std::string expected =
		    RefusalOf ([&] { ElementProvenanceOf (*data, {TempleElement::KrepisStep, PeristyleSide::Front, 0}); });
		ASSERT_NE (expected, "");
		for (const ViewKind &kind : kViews)
			EXPECT_EQ (RefusalOf ([&] { TempleProvenanceView (*data, kind.axis, kind.level); }), expected) << NameOf (kind);
	}
	EXPECT_EQ (RefusalOf ([&] { TempleProvenanceView (hephaistos, Axis::Source); }),
	           "Provenance : variante 'cella' du document sans table des cles d'appui");
}

TEST (TEST_cgarchi_classical_material_views, a_source_unknown_to_the_code_gets_its_class_and_its_color)
{
	json document = json::parse (cgarchi::TempleParthenonJson ());
	document["sources"]["Xy"] = "Source inventee";
	document["columns"]["lowerDiameter"]["sources"] = {"Xy"};
	document["krepis"]["stylobateHeight"]["sources"] = {"Xy", "P"};
	const MonumentData data = ParseMonument (document.dump ());
	const TempleProvenanceView view (data, Axis::Source);
	EXPECT_EQ (view.ClassOf ({TempleElement::Column, PeristyleSide::Left, 2}), "source:Xy");
	EXPECT_EQ (view.ClassOf ({TempleElement::KrepisStep, PeristyleSide::Front, 0}), "source:P+Xy");
	const MaterialPalette palette = SourcePalette (data.sources, view.Classes (), Level::Carrier);
	std::map<std::string, Rgb> colors;
	for (const auto &source : data.sources)
		colors["source:" + source.first] = ColorOf (palette, "source:" + source.first);
	EXPECT_EQ (colors.count ("source:Xy"), 1u);
	ExpectDistinguishable (colors);
	EXPECT_EQ (ColorOf (palette, "source:P+Xy"), ColorOf (palette, "source:P+W"));

	// Citee mais absente de la table : le lecteur la refuse, et la vue aussi pour un document modifie en memoire.
	MonumentData unlisted = Parthenon ();
	unlisted.columns.lowerDiameter.sources = {"Xy"};
	EXPECT_EQ (RefusalOf ([&] { TempleProvenanceView (unlisted, Axis::Source); }),
	           "Provenance : source 'Xy' absente de la table des sources");
	unlisted.columns.lowerDiameter.sources = {"sans-source"};
	EXPECT_EQ (RefusalOf ([&] { TempleProvenanceView (unlisted, Axis::Source); }),
	           "Provenance : source 'sans-source' absente de la table des sources");
}

TEST (TEST_cgarchi_classical_material_views, every_view_colors_the_parthenon_with_one_material_per_met_class)
{
	for (const ViewKind &kind : kViews)
	{
		SCOPED_TRACE (NameOf (kind));
		const TempleProvenanceView view (Parthenon (), kind.axis, kind.level);
		Mesh mesh (*ParthenonBuild ().mesh);
		const std::vector<ClassifiedRange> ranges = ClassifyTempleParts (view, ParthenonBuild ().parts);
		ApplyClassMaterials (mesh, ranges.data (), ranges.size (), PaletteOf (Parthenon (), kind));
		std::set<std::string> met, named;
		std::size_t wrong = 0;
		for (unsigned id = 0; id < mesh.GetNMaterials (); ++id)
			named.insert (mesh.GetMaterial (id)->GetName ());
		for (const TempleMeshPart &part : ParthenonBuild ().parts)
		{
			const std::string key = view.ClassOf (part.address);
			met.insert (key);
			const int id = mesh.GetMaterialId (key);
			for (unsigned f = part.firstFace; f < part.firstFace + part.faceCount; ++f)
				wrong += static_cast<int> (mesh.GetFaceMaterialId (f)) != id ? 1u : 0u;
		}
		EXPECT_EQ (wrong, 0u);
		EXPECT_EQ (mesh.GetNMaterials (), met.size ());
		EXPECT_EQ (named, met);
		if (kind.axis == Axis::Source && kind.level == Level::Carrier)
			EXPECT_LE (met.size (), 10u);
	}
}

TEST (TEST_cgarchi_classical_material_views, a_source_keeps_its_color_whatever_the_classes)
{
	const std::map<std::string, std::string> &sources = Parthenon ().sources;
	const MaterialPalette none = SourcePalette (sources, {}, Level::Carrier);
	EXPECT_EQ (none.size (), sources.size () + 1);
	for (const ViewKind &kind : {kViews[0], kViews[1]})
	{
		const MaterialPalette palette = PaletteOf (Parthenon (), kind);
		const MaterialPalette outside = PaletteOf (MonumentExterior (Parthenon ()), kind);
		for (const auto &entry : none)
		{
			EXPECT_EQ (ColorOf (palette, entry.first), ColorOf (none, entry.first)) << entry.first;
			EXPECT_EQ (ColorOf (outside, entry.first), ColorOf (none, entry.first)) << entry.first;
		}
	}
}

TEST (TEST_cgarchi_classical_material_views, source_colors_are_distinguishable_and_never_shared_in_silence)
{
	std::map<std::string, std::string> sources;
	Strings classes = {"source:A+B", "source:A+B+C", "source:A+B+sans-source", "source:A", kNoSourceClass};
	for (std::size_t i = 0; i < kSourceHueCount; ++i)
	{
		const std::string id (1, static_cast<char> ('A' + i));
		sources[id] = "";
		classes.push_back ("source:" + id + "+sans-source");
	}
	const MaterialPalette palette = SourcePalette (sources, classes, Level::Carrier);
	EXPECT_EQ (palette.size (), 2 * kSourceHueCount + 4);
	EXPECT_EQ (ColorOf (palette, "source:A+B+C"), ColorOf (palette, "source:A+B"));
	EXPECT_EQ (ColorOf (palette, "source:A+B+sans-source"), ColorOf (palette, "source:A+B"));
	std::map<std::string, Rgb> colors;
	for (const auto &entry : palette)
		if (entry.first != "source:A+B+C" && entry.first != "source:A+B+sans-source")
			colors[entry.first] = ColorOf (palette, entry.first);
	EXPECT_EQ (colors.size (), 2 * kSourceHueCount + 2);
	ExpectDistinguishable (colors);
	for (const auto &source : sources)
		for (std::size_t c = 0; c < 3; ++c)
			EXPECT_NEAR (colors.at ("source:" + source.first + "+sans-source").at (c),
			             (colors.at ("source:" + source.first).at (c) + 1.0) / 2.0, 1.0 / 255.0)
				<< source.first;

	sources["Z"] = "";
	for (const Level level : {Level::Carrier, Level::ExactSet})
		EXPECT_EQ (RefusalOf ([&] { SourcePalette (sources, {}, level); }), "Palette : 13 sources pour 12 teintes");
}

// Toutes les couleurs qu'une vue de jeu exact peut reunir : chaque source, chaque source avec sans-source, sans-source
// seule et la liste entiere des ensembles.
TEST (TEST_cgarchi_classical_material_views, each_met_set_of_sources_has_its_own_color)
{
	std::map<std::string, std::string> sources;
	Strings lightened, pairs;
	for (std::size_t i = 0; i < kSourceHueCount; ++i)
	{
		const std::string id (1, static_cast<char> ('A' + i));
		for (const auto &before : sources)
			pairs.push_back ("source:" + before.first + "+" + id + (pairs.size () % 2 == 0 ? "" : "+sans-source"));
		sources[id] = "";
		lightened.push_back ("source:" + id + "+sans-source");
	}
	ASSERT_GT (pairs.size (), kSourceSetColorCount);
	Strings full (pairs.begin (), pairs.begin () + static_cast<std::ptrdiff_t> (kSourceSetColorCount));
	full.insert (full.end (), lightened.begin (), lightened.end ());
	const MaterialPalette palette = SourcePalette (sources, full, Level::ExactSet);
	EXPECT_EQ (palette.size (), 2 * kSourceHueCount + 1 + kSourceSetColorCount);
	std::map<std::string, Rgb> colors;
	for (const auto &entry : palette)
		colors[entry.first] = ColorOf (palette, entry.first);
	ExpectDistinguishable (colors);

	// Sources, seules ou avec sans-source : la couleur de la vue par porteuse.
	const MaterialPalette carrier = SourcePalette (sources, full, Level::Carrier);
	for (const std::string &key : lightened)
		EXPECT_EQ (ColorOf (palette, key), ColorOf (carrier, key)) << key;
	for (const auto &source : sources)
		EXPECT_EQ (ColorOf (palette, "source:" + source.first), ColorOf (carrier, "source:" + source.first));
	EXPECT_EQ (ColorOf (palette, kNoSourceClass), ColorOf (carrier, kNoSourceClass));

	// Rang parmi les ensembles : ni les sources seules ni les repetitions ne comptent.
	const MaterialPalette mixed =
	    SourcePalette (sources, {"source:A", lightened[0], pairs[0], pairs[0], kNoSourceClass, pairs[1]}, Level::ExactSet);
	EXPECT_EQ (ColorOf (mixed, pairs[0]), ColorOf (palette, pairs[0]));
	EXPECT_EQ (ColorOf (mixed, pairs[1]), ColorOf (palette, pairs[1]));
	EXPECT_EQ (RefusalOf ([&] { SourcePalette (sources, pairs, Level::ExactSet); }),
	           "Palette : plus de 16 ensembles de plusieurs sources");
	EXPECT_EQ (RefusalOf ([&] { SourcePalette (sources, pairs, Level::Carrier); }), "");
}

// Couleurs publiees des vues par porteuse.
TEST (TEST_cgarchi_classical_material_views, carrier_views_of_the_parthenon_keep_their_colors)
{
	const auto hex = [] (const Rgb &c) {
		unsigned value = 0;
		for (const double v : c)
			value = value * 256u + static_cast<unsigned> (std::lround (v * 255.0));
		return value;
	};
	const std::pair<ViewKind, std::map<std::string, unsigned>> expected[] = {
		{kViews[0],
		 {{"source:F", 0xf18500u},
		  {"source:O", 0xdf14fcu},
		  {"source:Or", 0x08b32bu},
		  {"source:P", 0xfe3d03u},
		  {"source:W", 0x979f02u},
		  {"source:Or+P", 0x353adbu},
		  {"source:P+W", 0x353adbu},
		  {"source:sans-source", 0xd0d0d0u}}},
		{kViews[2],
		 {{"statut:mesure", 0x005a32u},
		  {"statut:lu", 0x50b43cu},
		  {"statut:deduit", 0x3264d2u},
		  {"statut:restitution", 0x9628aau},
		  {"statut:convention", 0xf5821eu}}}};
	for (const auto &[kind, colors] : expected)
	{
		const MaterialPalette palette = PaletteOf (Parthenon (), kind);
		for (const auto &[key, color] : colors)
			EXPECT_EQ (hex (ColorOf (palette, key)), color) << key;
	}
}

TEST (TEST_cgarchi_classical_material_views, a_source_identifier_that_makes_a_key_ambiguous_is_refused_by_the_palette)
{
	for (const char *id : {"", "+", "P+W", "sans-source"})
		EXPECT_EQ (RefusalOf ([&] { SourcePalette ({{"P", ""}, {id, ""}}, {}, Level::Carrier); }),
		           std::string ("Palette : identifiant de source '") + id + "' refuse");
	EXPECT_EQ (RefusalOf ([] { SourcePalette ({{"P", ""}, {"W", ""}}, {}, Level::Carrier); }), "");
}

TEST (TEST_cgarchi_classical_material_views, a_key_that_is_not_a_class_of_the_document_is_refused_by_the_palette)
{
	for (const char *key : {"", "source:", "source:Xy", "source:P+Xy", "source:W+P", "source:P+P", "source:P+",
	                        "source:sans-source+P", "statut:lu", "P"})
		EXPECT_EQ (RefusalOf ([&] { SourcePalette (Parthenon ().sources, {key}, Level::ExactSet); }),
		           std::string ("Palette : '") + key + "' n'est pas une classe 'source:' du document");
	for (const char *key : {"", "statut:", "statut:sans-source", "statut:deduit+lu", "source:P"})
		EXPECT_EQ (RefusalOf ([&] { StatusPalette ({key}); }),
		           std::string ("Palette : '") + key + "' n'est pas une classe 'statut:' du document");
}

TEST (TEST_cgarchi_classical_material_views, each_met_set_of_statuses_has_its_own_color)
{
	const Strings singles = {"statut:mesure", "statut:lu", "statut:deduit", "statut:restitution", "statut:convention",
	                         "statut:manquant"};
	// Quinze paires, dont douze remplissent la liste.
	Strings pairs;
	for (std::size_t a = 0; a < singles.size (); ++a)
		for (std::size_t b = a + 1; b < singles.size (); ++b)
			pairs.push_back (singles[a] + "+" + singles[b].substr (std::string ("statut:").size ()));
	const Strings full (pairs.begin (), pairs.begin () + static_cast<std::ptrdiff_t> (kStatusSetColorCount));
	const MaterialPalette alone = StatusPalette ({});
	const MaterialPalette palette = StatusPalette (full);
	EXPECT_EQ (alone.size (), singles.size ());
	EXPECT_EQ (palette.size (), singles.size () + kStatusSetColorCount);
	for (const std::string &single : singles)
		EXPECT_EQ (ColorOf (palette, single), ColorOf (alone, single)) << single;
	std::map<std::string, Rgb> colors;
	for (const auto &entry : palette)
		colors[entry.first] = ColorOf (palette, entry.first);
	ExpectDistinguishable (colors);

	// Rang parmi les ensembles : ni les statuts seuls ni les repetitions ne comptent.
	const MaterialPalette mixed = StatusPalette ({"statut:lu", full[0], full[0], "statut:deduit", full[1]});
	EXPECT_EQ (ColorOf (mixed, full[0]), ColorOf (palette, full[0]));
	EXPECT_EQ (ColorOf (mixed, full[1]), ColorOf (palette, full[1]));
	const Strings tooMany (pairs.begin (), pairs.begin () + static_cast<std::ptrdiff_t> (kStatusSetColorCount) + 1);
	EXPECT_EQ (RefusalOf ([&] { StatusPalette (tooMany); }), "Palette : plus de 12 ensembles de plusieurs statuts");
}

// Une provisoire permet de construire la piece, elle ne change pas le statut de la valeur.
TEST (TEST_cgarchi_classical_material_views, a_missing_value_with_a_provisional_one_stays_missing)
{
	MonumentData data = Parthenon ();
	MonumentValue &diameter = data.columns.lowerDiameter;
	const double metres = MonumentLength (diameter, "columns.lowerDiameter");
	diameter.status = MonumentStatus::Missing;
	diameter.value.reset ();
	diameter.sources.clear ();
	diameter.provisional = MonumentProvisional {metres, MonumentUnit::Metre};
	ASSERT_NEAR (MonumentLength (diameter, "columns.lowerDiameter"), metres, 1e-12);

	const MonumentOrigin origin = MonumentOrigins (data).at ("columns.lowerDiameter");
	EXPECT_EQ (origin.status, MonumentStatus::Missing);
	EXPECT_TRUE (origin.sources.empty ());
	const TempleAddress column = {TempleElement::Column, PeristyleSide::Front, 0};
	EXPECT_EQ (TempleProvenanceView (data, Axis::Status).ClassOf (column), "statut:manquant");
	EXPECT_EQ (TempleProvenanceView (data, Axis::Source).ClassOf (column), kNoSourceClass);
	const std::string statuses = TempleProvenanceView (data, Axis::Status, Level::ExactSet).ClassOf (column);
	const std::string suffix = "+manquant";
	ASSERT_GT (statuses.size (), suffix.size ());
	EXPECT_EQ (statuses.substr (statuses.size () - suffix.size ()), suffix);
}
