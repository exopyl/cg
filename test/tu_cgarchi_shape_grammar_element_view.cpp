#include <gtest/gtest.h>

#include <algorithm>
#include <any>
#include <array>
#include <cmath>
#include <cstddef>
#include <map>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include <cgarchi/classical_element_view.h>
#include <cgarchi/classical_temple.h>
#include <cgarchi/shape_grammar_column.h>
#include <cgarchi/shape_grammar_core.h>
#include <cgarchi/shape_grammar_element_view.h>
#include <cgarchi/shape_grammar_roman.h>
#include <cgarchi/shape_grammar_rose.h>
#include <cgarchi/shape_grammar_temple.h>
#include <cgarchi/shape_grammar_tholos.h>
#include "../src/cgmesh/material.h"
#include "../src/cgmesh/mesh.h"

// ===========================================================================
//  Vue par element des grammaires (registre MT-30, MT-31)
// ===========================================================================

using namespace cgarchi::shape_grammar;
using cgarchi::classical::ApplyClassMaterials;
using cgarchi::classical::ClassifiedRange;
using cgarchi::classical::ElementPalette;
using cgarchi::classical::ElementView;
using cgarchi::classical::MaterialPalette;
using cgarchi::classical::PeristyleSide;
using cgarchi::classical::TempleAddress;
using cgarchi::classical::TempleElement;

namespace
{

std::shared_ptr<const GrammarTree> TempleGrammar ()
{
	auto registry = std::make_shared<LibraryRegistry> ();
	registry->Add (TempleLibrary ());
	return LoadGrammar (DoricTempleGrammarV2Text (), "embedded:grammar_doric_temple.grammar", registry);
}

MeshSink Derived (const std::shared_ptr<const GrammarTree> &grammar, const GrammarParameters &given)
{
	MeshSink sink;
	RoseDerivationContext rose;
	std::any context;
	if (UsesRose (*grammar))
		context = &rose;
	Derive (Instantiate (grammar, given), sink, context);
	return sink;
}

using Faces = std::map<std::string, std::size_t>;

Faces FacesByClass (const std::vector<ClassifiedRange> &ranges)
{
	Faces faces;
	for (const ClassifiedRange &range : ranges)
		faces[range.key] += range.faceCount;
	return faces;
}

MeshPart Part (const char *terminal, std::any tag, unsigned faces = 1)
{
	MeshPart part;
	part.terminal = terminal;
	part.tag = std::move (tag);
	part.faceCount = faces;
	return part;
}

std::string Refusal (const std::vector<MeshPart> &parts)
{
	try
	{
		GrammarElementRanges (parts);
	}
	catch (const std::invalid_argument &error)
	{
		return error.what ();
	}
	return "";
}

using Rgb = std::array<double, 3>;

Rgb ColorOf (const MaterialPalette &palette, const std::string &key)
{
	const std::unique_ptr<Material> material = palette.at (key) ();
	const auto &color = dynamic_cast<const MaterialColor &> (*material);
	return {color.GetFloatRed (), color.GetFloatGreen (), color.GetFloatBlue ()};
}

// Cles communes a deux palettes, de teintes differentes.
std::set<std::string> Conflicts (const MaterialPalette &a, const MaterialPalette &b)
{
	std::set<std::string> keys;
	for (const auto &entry : a)
		if (b.count (entry.first) > 0 && ColorOf (a, entry.first) != ColorOf (b, entry.first))
			keys.insert (entry.first);
	return keys;
}

// CIELAB, blanc D65, d'une couleur sRGB de composantes 0 a 1.
Rgb LabOf (const Rgb &rgb)
{
	const auto linear = [] (double v) { return v <= 0.04045 ? v / 12.92 : std::pow ((v + 0.055) / 1.055, 2.4); };
	const auto f = [] (double t) { return t > 0.008856 ? std::cbrt (t) : 7.787 * t + 16.0 / 116.0; };
	const double r = linear (rgb[0]), g = linear (rgb[1]), b = linear (rgb[2]);
	const double x = f ((0.4124 * r + 0.3576 * g + 0.1805 * b) / 0.95047);
	const double y = f (0.2126 * r + 0.7152 * g + 0.0722 * b);
	const double z = f ((0.0193 * r + 0.1192 * g + 0.9505 * b) / 1.08883);
	return {116.0 * y - 16.0, 500.0 * (x - y), 200.0 * (y - z)};
}

} // namespace

TEST (TEST_cgarchi_shape_grammar_element_view, every_piece_of_the_three_families_is_classed_and_every_face_colored)
{
	const struct
	{
		std::shared_ptr<const GrammarTree> grammar;
		GrammarParameters                  given;
		Faces                              expected;
		const char                        *wholeMesh = nullptr;   // classe unique ; son nombre de faces, celui du puits, depend de la plateforme
	} cases[] = {
		{TempleGrammar (), {},
		 {{"element:krepis", 72}, {"element:colonne", 1121760}, {"element:murs-antes", 172}, {"element:entablement", 192},
		  {"element:triglyphe", 5184}, {"element:regula-mutule", 96992}, {"element:architraves-interieures", 24},
		  {"element:frise-cella", 24}, {"element:fronton", 216}}},
		{TempleGrammar (), {{"cella", "aucune"}},
		 {{"element:krepis", 48}, {"element:colonne", 1003680}, {"element:entablement", 192}, {"element:triglyphe", 5184},
		  {"element:regula-mutule", 96992}, {"element:fronton", 216}}},
		{ColumnOrdersGrammar (), {{"sortie", "maillage"}}, {{"element:corps-tourne", 6712}}},
		{ColumnOrdersGrammar (), {{"sortie", "maillage"}, {"ordre", "ionique"}},
		 {{"element:corps-tourne", 12864}, {"element:volutes", 4440}}},
		{ColumnOrdersGrammar (), {{"sortie", "maillage"}, {"ordre", "corinthien"}, {"ornements", "leger"}},
		 {{"element:corps-tourne", 16408}, {"element:acanthe", 82528}}},
		{RoseWheelGrammar (), {{"sortie", "maillage"}}, {}, "element:pierre"},
		{RoseZonesGrammar (), {{"sortie", "maillage"}}, {}, "element:pierre"},
	};
	const std::vector<std::string> classes = GrammarElementClasses ();
	for (const auto &c : cases)
	{
		std::string label = c.grammar->id;
		for (const auto &[name, value] : c.given)
			label += " " + name + "=" + value;
		SCOPED_TRACE (label);
		const MeshSink sink = Derived (c.grammar, c.given);
		const std::vector<ClassifiedRange> ranges = GrammarElementRanges (sink.Parts ());
		ASSERT_EQ (ranges.size (), sink.Parts ().size ());
		for (std::size_t i = 0; i < ranges.size (); ++i)
		{
			EXPECT_EQ (ranges[i].firstFace, sink.Parts ()[i].firstFace) << i;
			EXPECT_EQ (ranges[i].faceCount, sink.Parts ()[i].faceCount) << i;
			EXPECT_EQ (std::count (classes.begin (), classes.end (), ranges[i].key), 1) << ranges[i].key;
			if (const auto *address = std::any_cast<TempleAddress> (&sink.Parts ()[i].tag))
				EXPECT_EQ (ranges[i].key, ElementView ().ClassOf (*address)) << i;
		}

		const Faces faces = FacesByClass (ranges);
		ASSERT_GT (sink.FaceCount (), 0u);
		Faces expected = c.expected;
		if (c.wholeMesh != nullptr)
			expected[c.wholeMesh] = sink.FaceCount ();
		EXPECT_EQ (faces, expected);

		std::vector<unsigned> corners = sink.Faces ();
		Mesh mesh;
		mesh.SetVertices (static_cast<unsigned> (sink.VertexCount ()), sink.Vertices ().data ());
		mesh.SetFaces (static_cast<unsigned> (sink.FaceCount ()), 3, corners.data ());
		ApplyClassMaterials (mesh, ranges.data (), ranges.size (), GrammarElementPalette ());
		EXPECT_EQ (mesh.GetNMaterials (), faces.size ());
		Faces colored;
		for (unsigned f = 0; f < mesh.GetNFaces (); ++f)
		{
			const auto id = static_cast<unsigned> (mesh.GetFaceMaterialId (f));
			++colored[id < mesh.GetNMaterials () ? mesh.GetMaterial (id)->GetName () : std::string ("sans materiau")];
		}
		EXPECT_EQ (colored, faces);
	}
}

TEST (TEST_cgarchi_shape_grammar_element_view, the_palette_has_exactly_the_classes_of_the_legend)
{
	const std::vector<std::string> classes = GrammarElementClasses ();
	const MaterialPalette palette = GrammarElementPalette ();
	std::set<std::string> keys;
	for (const auto &entry : palette)
		keys.insert (entry.first);
	EXPECT_EQ (std::set<std::string> (classes.begin (), classes.end ()), keys);
	EXPECT_EQ (classes.size (), keys.size ());
	for (const std::string &key : classes)
	{
		EXPECT_EQ (key.rfind ("element:", 0), 0u) << key;
		EXPECT_EQ (key.find_first_not_of ("abcdefghijklmnopqrstuvwxyz-", std::string ("element:").size ()), std::string::npos)
			<< key;
	}
}

// Les palettes n'ont aucune cle commune : le controle est mis a l'epreuve sur une palette fautive.
TEST (TEST_cgarchi_shape_grammar_element_view, a_key_shared_by_two_families_has_one_color)
{
	const MaterialPalette families[] = {ElementPalette (), ColumnElementPalette (), RoseElementPalette ()};
	for (const MaterialPalette &a : families)
	{
		EXPECT_EQ (Conflicts (a, GrammarElementPalette ()), std::set<std::string> ());
		for (const MaterialPalette &b : families)
			EXPECT_EQ (Conflicts (a, b), std::set<std::string> ());
	}
	MaterialPalette faulty = RoseElementPalette ();
	faulty["element:colonne"] = [] { return std::make_unique<MaterialColor> (1, 2, 3); };
	EXPECT_EQ (Conflicts (faulty, ElementPalette ()), (std::set<std::string> {"element:colonne"}));
}

TEST (TEST_cgarchi_shape_grammar_element_view, colors_are_distinguishable_across_families)
{
	const MaterialPalette palette = GrammarElementPalette ();
	std::vector<Rgb> colors = {LabOf ({0.5, 0.5, 0.5})};   // gris des faces sans materiau
	for (const std::string &key : GrammarElementClasses ())
		colors.push_back (LabOf (ColorOf (palette, key)));
	// Ecart CIE76 : dix fois l'ecart juste perceptible (2,3).
	for (std::size_t a = 0; a < colors.size (); ++a)
		for (std::size_t b = a + 1; b < colors.size (); ++b)
			EXPECT_GT (std::hypot (colors[a][0] - colors[b][0], colors[a][1] - colors[b][1], colors[a][2] - colors[b][2]), 23.0)
				<< a << " et " << b;
}

TEST (TEST_cgarchi_shape_grammar_element_view, a_piece_that_cannot_be_classed_is_refused_by_name)
{
	const TempleAddress column {TempleElement::Column, PeristyleSide::Front, 0};
	const MeshPart good = Part ("temple.column", column);
	EXPECT_EQ (Refusal ({good, Part ("colonne.tour", {}), Part ("rose.extrusion", {})}), "");
	EXPECT_EQ (Refusal ({good, Part ("temple.column", {})}),
	           "piece 1 de 'temple.column' : etiquette autre qu'une adresse du temple");
	EXPECT_EQ (Refusal ({Part ("temple.column", 3)}), "piece 0 de 'temple.column' : etiquette autre qu'une adresse du temple");
	EXPECT_EQ (Refusal ({Part ("colonne.tour", column)}), "piece 0 de 'colonne.tour' : etiquette inattendue");
	EXPECT_EQ (Refusal ({Part ("rose.extrusion", 3)}), "piece 0 de 'rose.extrusion' : etiquette inattendue");
	EXPECT_EQ (Refusal ({good, good, Part ("temples.column", column)}),
	           "piece 2 de 'temples.column' : terminal sans classe d'element");
	EXPECT_EQ (Refusal ({Part ("boites.boite", {}, 0)}), "piece 0 de 'boites.boite' : terminal sans classe d'element");
}

TEST (TEST_cgarchi_shape_grammar_element_view, the_tholos_and_the_romanesque_buildings_are_refused)
{
	EXPECT_NE (Refusal (Derived (TholosGrammar (), {}).Parts ()).find ("' : terminal sans classe d'element"), std::string::npos);
	EXPECT_NE (Refusal (Derived (RomanesqueBasilicaGrammar (), {}).Parts ()).find ("' : terminal sans classe d'element"),
	           std::string::npos);
	EXPECT_NE (Refusal (Derived (RomanesqueChurchGrammar (), {}).Parts ()).find ("' : terminal sans classe d'element"),
	           std::string::npos);
}

TEST (TEST_cgarchi_shape_grammar_element_view, a_piece_without_face_has_no_range)
{
	const std::vector<ClassifiedRange> ranges = GrammarElementRanges ({Part ("colonne.tour", {}, 5), Part ("colonne.acanthe", {}, 0)});
	ASSERT_EQ (ranges.size (), 1u);
	EXPECT_EQ (ranges[0].key, "element:corps-tourne");
	EXPECT_EQ (ranges[0].faceCount, 5u);
}
