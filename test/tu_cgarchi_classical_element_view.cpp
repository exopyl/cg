#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <map>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include <cgarchi/classical_element_view.h>
#include <cgarchi/classical_monument.h>
#include <cgarchi/classical_temple.h>
#include "../src/cgmesh/material.h"
#include "../src/cgmesh/mesh.h"

// ===========================================================================
//  Vue du temple par element de l'ouvrage (registre MT-4)
// ===========================================================================

using namespace cgarchi::classical;

namespace
{

using E = TempleElement;

constexpr int kElementCount = static_cast<int> (E::Antefix) + 1;

// Groupe attendu de chaque element, un par un.
const std::map<std::string, std::vector<E>> &ExpectedGroups ()
{
	static const std::map<std::string, std::vector<E>> groups = {
		{"element:krepis", {E::KrepisStep, E::Toichobate, E::NaosFloor, E::CellaStep}},
		{"element:colonne",
		 {E::Column, E::PorchColumn, E::InteriorLowerColumn, E::InteriorUpperColumn, E::ColonnadeLowerColumn,
		  E::ColonnadeUpperColumn}},
		{"element:murs-antes",
		 {E::LongWall, E::CrossWall, E::Threshold, E::Anta, E::CellaRaisedCrossWall}},
		{"element:entablement", {E::Entablature}},
		{"element:triglyphe", {E::Triglyph}},
		{"element:regula-mutule", {E::Regula, E::Mutule}},
		{"element:architraves-interieures",
		 {E::PorchArchitrave, E::PorchArchitraveReturn, E::InteriorLowerEpistyle, E::InteriorUpperEpistyle,
		  E::ExtensionArchitrave, E::CellaWallArchitrave, E::ColonnadeLowerArchitrave, E::ColonnadeUpperArchitrave}},
		{"element:frise-cella", {E::PorchFrieze, E::ExtensionFrieze, E::CellaFrieze, E::CellaFriezeReturn}},
		{"element:thranos-couronnements",
		 {E::InteriorCourse, E::InteriorCornice, E::EpicranitisCourse, E::EpicranitisPorchCourse, E::EpicranitisCrossCourse, E::PorchCrown,
		  E::CrownMoulding, E::ExtensionCrown, E::ExtensionMoulding, E::PorchCornice, E::PorchBand, E::CellaThranos,
		  E::CellaThranosReturn, E::ColonnadeThranos}},
		{"element:plafonds",
		 {E::CeilingBeam, E::CeilingSlab, E::CeilingBlock, E::PorchCeilingBeam, E::PorchCeilingHalfBeam,
		  E::PorchCeilingSlab}},
		{"element:fronton", {E::RakingCornice, E::Roof}},
		{"element:couverture", {E::Sima, E::RoofLayer, E::CoverTile, E::EavesBand, E::Antefix}}};
	return groups;
}

std::set<std::string> ClassesOf (const std::vector<TempleMeshPart> &parts)
{
	std::set<std::string> classes;
	for (const TempleMeshPart &part : parts)
		classes.insert (ElementView ().ClassOf (part.address));
	return classes;
}

using Lab = std::array<double, 3>;

// CIELAB, blanc D65, d'une couleur sRGB de composantes 0 a 1.
Lab LabOf (double red, double green, double blue)
{
	const auto linear = [] (double v) { return v <= 0.04045 ? v / 12.92 : std::pow ((v + 0.055) / 1.055, 2.4); };
	const auto f = [] (double t) { return t > 0.008856 ? std::cbrt (t) : 7.787 * t + 16.0 / 116.0; };
	const double r = linear (red), g = linear (green), b = linear (blue);
	const double x = f ((0.4124 * r + 0.3576 * g + 0.1805 * b) / 0.95047);
	const double y = f (0.2126 * r + 0.7152 * g + 0.0722 * b);
	const double z = f ((0.0193 * r + 0.1192 * g + 0.9505 * b) / 1.08883);
	return {116.0 * y - 16.0, 500.0 * (x - y), 200.0 * (y - z)};
}

} // namespace

// Dt-246 : tout element rend une classe de la legende, chaque classe est rendue, et c'est celle de son groupe.
TEST (TEST_cgarchi_classical_element_view, each_of_the_elements_belongs_to_its_group)
{
	ASSERT_EQ (kElementCount, 58);
	std::map<E, std::string> expected;
	for (const auto &[key, elements] : ExpectedGroups ())
		for (const E element : elements)
			EXPECT_TRUE (expected.emplace (element, key).second) << "doublon : " << static_cast<int> (element);
	ASSERT_EQ (expected.size (), static_cast<std::size_t> (kElementCount));

	const ElementView view;
	const std::vector<std::string> legend = view.Classes ();
	std::set<std::string> returned;
	for (int e = 0; e < kElementCount; ++e)
		for (const PeristyleSide side :
		     {PeristyleSide::Front, PeristyleSide::Right, PeristyleSide::Back, PeristyleSide::Left})
		{
			const std::string key = view.ClassOf ({static_cast<E> (e), side, e});
			EXPECT_EQ (key, expected.at (static_cast<E> (e))) << e;
			returned.insert (key);
		}
	EXPECT_EQ (legend.size (), 12u);
	EXPECT_EQ (std::set<std::string> (legend.begin (), legend.end ()), returned);
}

TEST (TEST_cgarchi_classical_element_view, an_element_outside_the_enumeration_is_refused)
{
	for (const int e : {-1, kElementCount})
	{
		std::string refusal;
		try
		{
			ElementView ().ClassOf ({static_cast<E> (e), PeristyleSide::Front, 0});
		}
		catch (const std::invalid_argument &error)
		{
			refusal = error.what ();
		}
		EXPECT_EQ (refusal, "Element : element " + std::to_string (e) + " hors de l'enumeration");
	}
}

TEST (TEST_cgarchi_classical_element_view, keys_are_plain_and_colors_are_distinguishable)
{
	const std::vector<std::string> legend = ElementView ().Classes ();
	const MaterialPalette palette = ElementPalette ();
	EXPECT_EQ (palette.size (), legend.size ());
	std::vector<Lab> colors = {LabOf (0.5, 0.5, 0.5)};   // gris des faces sans materiau (kDefaultGrey, mesh_io_gltf.cpp)
	for (const std::string &key : legend)
	{
		EXPECT_EQ (key.rfind ("element:", 0), 0u) << key;
		EXPECT_EQ (key.find_first_not_of ("abcdefghijklmnopqrstuvwxyz-", std::string ("element:").size ()), std::string::npos)
			<< key;
		ASSERT_EQ (palette.count (key), 1u) << key;
		const std::unique_ptr<Material> material = palette.at (key) ();
		const auto *color = dynamic_cast<const MaterialColor *> (material.get ());
		ASSERT_NE (color, nullptr) << key;
		colors.push_back (LabOf (color->GetFloatRed (), color->GetFloatGreen (), color->GetFloatBlue ()));
	}
	// Ecart CIE76 : dix fois l'ecart juste perceptible (2,3), comme les palettes de provenance.
	for (std::size_t a = 0; a < colors.size (); ++a)
		for (std::size_t b = a + 1; b < colors.size (); ++b)
			EXPECT_GT (std::hypot (colors[a][0] - colors[b][0], colors[a][1] - colors[b][1], colors[a][2] - colors[b][2]), 23.0)
				<< a << " et " << b;
}

TEST (TEST_cgarchi_classical_element_view, every_monument_is_colored_whole_or_exterior)
{
	const struct
	{
		const char *name;
		bool        exterior;
		std::size_t classes;
	} cases[] = {{"temple-parthenon", false, 12}, {"temple-parthenon", true, 7}, {"temple-hephaistos", false, 11},
	             {"temple-hephaistos", true, 6},  {"temple-ares", false, 1},     {"temple-ares", true, 1}};
	for (const auto &c : cases)
	{
		SCOPED_TRACE (std::string (c.name) + (c.exterior ? ", exterieur" : ""));
		const MonumentData &document = EmbeddedMonument (c.name);
		const MonumentBuild build = BuildMonumentMesh (c.exterior ? MonumentExterior (document) : document);
		ASSERT_FALSE (build.parts.empty ());
		const std::vector<ClassifiedRange> ranges = ClassifyTempleParts (ElementView (), build.parts);
		ApplyClassMaterials (*build.mesh, ranges.data (), ranges.size (), ElementPalette ());
		const std::set<std::string> met = ClassesOf (build.parts);
		EXPECT_EQ (met.size (), c.classes);
		std::set<std::string> named;
		for (unsigned id = 0; id < build.mesh->GetNMaterials (); ++id)
			named.insert (build.mesh->GetMaterial (id)->GetName ());
		EXPECT_EQ (named, met);
		std::size_t unassigned = 0;
		for (unsigned f = 0; f < build.mesh->GetNFaces (); ++f)
			unassigned += static_cast<unsigned> (build.mesh->GetFaceMaterialId (f)) >= build.mesh->GetNMaterials () ? 1u : 0u;
		EXPECT_EQ (unassigned, 0u);
	}
}

// Les raffinements refusent la cella, la sima et la couverture (contrats de classical_temple.h) : temple exterieur du
// document, sans elles, avec et sans raffinement.
TEST (TEST_cgarchi_classical_element_view, the_refined_parthenon_keeps_its_classes)
{
	const MonumentData &data = EmbeddedMonument ("temple-parthenon");
	TempleSettings settings = MonumentTempleSettings (data);
	std::vector<TempleMeshPart> plain, refined;
	const std::unique_ptr<Mesh> plainMesh = BuildTempleMesh (settings, nullptr, &plain);
	settings.refinement = MonumentRefinementSettings (data);
	const std::unique_ptr<Mesh> refinedMesh = BuildTempleMesh (settings, nullptr, &refined);
	ASSERT_EQ (refined.size (), plain.size ());
	EXPECT_NE (refinedMesh->GetNFaces (), plainMesh->GetNFaces ());
	const ElementView view;
	for (std::size_t i = 0; i < plain.size (); ++i)
		EXPECT_EQ (view.ClassOf (refined[i].address), view.ClassOf (plain[i].address)) << i;
	EXPECT_EQ (ClassesOf (refined).size (), 6u);
}
