#include <gtest/gtest.h>

#include <functional>
#include <map>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include <cgarchi/classical_krepis.h>
#include <cgarchi/classical_matter_view.h>
#include <cgarchi/classical_monument.h>
#include <cgarchi/classical_monument_data.h>
#include <cgarchi/classical_temple.h>
#include <cgarchi/textures/stone_textures.h>
#include "../src/cgimg/image.h"
#include "../src/cgmesh/material_pbr.h"
#include "../src/cgmesh/mesh.h"

// ===========================================================================
//  Vue du temple par matiere et palette texturee (registre MT-19 a MT-22)
// ===========================================================================

using namespace cgarchi::classical;

namespace
{

using E = TempleElement;

constexpr int kElementCount = static_cast<int> (E::Antefix) + 1;

std::string Message (const std::function<void ()> &call)
{
	try
	{
		call ();
	}
	catch (const std::invalid_argument &e)
	{
		return e.what ();
	}
	return "aucun refus";
}

} // namespace

// La pierre du Piree va au degre dont le pied est le plus bas, et a lui seul.
TEST (TEST_cgarchi_classical_matter_view, only_the_lowest_step_is_of_piraeus_stone)
{
	const MonumentData data = ParseMonument (cgarchi::TempleParthenonJson ());
	const KrepisLayout layout = LayoutKrepis (MonumentKrepisSettings (data));
	int lowest = 0;
	for (int i = 1; i < static_cast<int> (layout.steps.size ()); ++i)
		if (layout.steps[static_cast<std::size_t> (i)].zBottom < layout.steps[static_cast<std::size_t> (lowest)].zBottom)
			lowest = i;
	const MatterView view (data);
	for (int i = 0; i < static_cast<int> (layout.steps.size ()); ++i)
		EXPECT_EQ (view.ClassOf ({E::KrepisStep, PeristyleSide::Front, i}),
		           i == lowest ? "matiere:pierre-piree" : "matiere:marbre-pentelique")
			<< i;
}

// Les pieces du Parthenon, complet et exterieur : Paros pour les pans et les couvre-joints, pentelique ailleurs.
TEST (TEST_cgarchi_classical_matter_view, every_part_of_the_parthenon_has_its_stone)
{
	for (const MonumentData &data : {ParseMonument (cgarchi::TempleParthenonJson ()), MonumentExterior (ParseMonument (cgarchi::TempleParthenonJson ()))})
	{
		const MonumentBuild build = BuildMonumentMesh (data);
		const MatterView view (data);
		std::map<std::string, std::set<E>> elements;
		std::map<std::string, int> pieces;
		for (const TempleMeshPart &part : build.parts)
		{
			const std::string stone = view.ClassOf (part.address);
			elements[stone].insert (part.address.element);
			++pieces[stone];
		}
		EXPECT_EQ (elements["matiere:marbre-paros"], (std::set<E> {E::RoofLayer, E::CoverTile}));
		EXPECT_EQ (elements["matiere:pierre-piree"], std::set<E> {E::KrepisStep});
		EXPECT_EQ (pieces["matiere:pierre-piree"], 1);
		EXPECT_EQ (elements.size (), 3u);
		EXPECT_EQ (elements["matiere:marbre-pentelique"].count (E::RoofLayer), 0u);
	}
	EXPECT_EQ (MatterView (ParseMonument (cgarchi::TempleParthenonJson ())).Classes (),
	           (std::vector<std::string> {"matiere:marbre-pentelique", "matiere:marbre-paros", "matiere:pierre-piree"}));
}

TEST (TEST_cgarchi_classical_matter_view, elements_foreign_to_the_parthenon_are_refused)
{
	const MatterView view (ParseMonument (cgarchi::TempleParthenonJson ()));
	std::set<E> refused;
	for (int e = 0; e < kElementCount; ++e)
	{
		const E element = static_cast<E> (e);
		if (Message ([&] { view.ClassOf ({element, PeristyleSide::Front, 0}); }) != "aucun refus")
			refused.insert (element);
	}
	EXPECT_EQ (refused,
	           (std::set<E> {E::Toichobate, E::NaosFloor, E::Threshold, E::PorchFrieze, E::InteriorCourse,
	                         E::InteriorLowerEpistyle, E::InteriorUpperEpistyle, E::InteriorCornice, E::InteriorLowerColumn,
	                         E::InteriorUpperColumn, E::EpicranitisCourse, E::EpicranitisPorchCourse,
	                         E::EpicranitisCrossCourse, E::PorchCrown, E::CrownMoulding, E::ExtensionArchitrave,
	                         E::ExtensionFrieze, E::ExtensionCrown, E::ExtensionMoulding, E::PorchCornice, E::PorchBand}));
	EXPECT_EQ (Message ([&] { view.ClassOf ({static_cast<E> (kElementCount), PeristyleSide::Front, 0}); }),
	           "Matiere : element " + std::to_string (kElementCount) + " sans matiere au Parthenon");
}

TEST (TEST_cgarchi_classical_matter_view, other_monuments_are_refused_by_name)
{
	EXPECT_EQ (Message ([] { MatterView view (ParseMonument (cgarchi::TempleHephaistosJson ())); }), "Matiere : aucune matiere sourcee pour 'temple-hephaistos'");
	EXPECT_EQ (Message ([] { MatterView view (MonumentExterior (ParseMonument (cgarchi::TempleHephaistosJson ()))); }),
	           "Matiere : aucune matiere sourcee pour 'temple-hephaistos'");
	EXPECT_EQ (Message ([] { MatterView view (ParseMonument (cgarchi::TempleAresJson ())); }), "Matiere : aucune matiere sourcee pour 'temple-ares'");
}

// Une image par classe, de 1024 x 1024 pixels, a la teinte moyenne du registre MT-22.
TEST (TEST_cgarchi_classical_matter_view, each_stone_has_its_embedded_image)
{
	const std::map<std::string, std::string_view> images = cgarchi::StoneTextures ();
	const std::map<std::string, std::vector<int>> tints = {{"matiere:marbre-pentelique", {234, 231, 223}},
	                                                       {"matiere:marbre-paros", {241, 240, 236}},
	                                                       {"matiere:pierre-piree", {208, 193, 160}}};
	ASSERT_EQ (images.size (), tints.size ());
	for (const auto &[stone, tint] : tints)
	{
		const std::string_view bytes = images.at (stone);
		Img image;
		ASSERT_EQ (image.load_from_memory (reinterpret_cast<const unsigned char *> (bytes.data ()), bytes.size ()), 0) << stone;
		ASSERT_EQ (image.width (), 1024u);
		ASSERT_EQ (image.height (), 1024u);
		for (std::size_t c = 0; c < 3; ++c)
		{
			double sum = 0.0;
			for (std::size_t p = 0; p < 1024u * 1024u; ++p)
				sum += image.data ()[4 * p + c];
			EXPECT_NEAR (sum / (1024.0 * 1024.0), tint[c], 1.5) << stone << ' ' << c;
		}
	}
}

TEST (TEST_cgarchi_classical_matter_view, a_stone_is_white_rough_and_carries_its_image)
{
	const std::map<std::string, std::string_view> images = cgarchi::StoneTextures ();
	const MaterialPalette palette = MatterPalette (images);
	ASSERT_EQ (palette.size (), 3u);
	for (const auto &[stone, make] : palette)
	{
		const std::unique_ptr<Material> material = make ();
		const auto *pbr = dynamic_cast<const MaterialPbr *> (material.get ());
		ASSERT_NE (pbr, nullptr) << stone;
		const cgpbr::TextureRef &map = pbr->GetMap (cgpbr::MapSlot::base_color);
		ASSERT_TRUE (map.encoded) << stone;
		EXPECT_TRUE (*map.encoded == images.at (stone)) << stone;
		EXPECT_EQ ("matiere:" + map.name, stone);
		for (float f : pbr->GetFactors ().baseColor)
			EXPECT_EQ (f, 1.0f);
		EXPECT_EQ (pbr->GetFactors ().metallic, 0.0f);
		EXPECT_EQ (pbr->GetFactors ().roughness, stone == "matiere:pierre-piree" ? 0.9f : 0.6f);
		EXPECT_TRUE (pbr->IsDoubleSided ());
	}
}

TEST (TEST_cgarchi_classical_matter_view, a_palette_without_a_usable_image_is_refused)
{
	std::map<std::string, std::string_view> images = cgarchi::StoneTextures ();
	images["matiere:marbre-paros"] = "BM";
	EXPECT_EQ (Message ([&] { MatterPalette (images); }), "Matiere : image de 'matiere:marbre-paros' ni PNG ni JPEG");
	images.erase ("matiere:marbre-paros");
	EXPECT_EQ (Message ([&] { MatterPalette (images); }), "Matiere : classe 'matiere:marbre-paros' sans image");
}
