// ===========================================================================
//  Pertes annoncees par les exports OBJ et STL (ExportReport)
// ===========================================================================

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

#include "../src/cgmesh/export_report.h"
#include "../src/cgmesh/material.h"
#include "../src/cgmesh/material_pbr.h"
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/vmeshes.h"
#include "../src/cgmesh/vmeshes_io.h"

namespace fs = std::filesystem;
using cgpbr::MapSlot;
using Kind = ExportIssue::Kind;

namespace {

struct TestDir
{
	const std::string path = std::string ("./tu_io_losses_") + ::testing::UnitTest::GetInstance ()->current_test_info ()->name ();
	TestDir () { fs::remove_all (path); fs::create_directory (path); }
	~TestDir () { std::error_code ignored; fs::remove_all (path, ignored); }
};

// Un triangle ; `material` (possede par le maillage) est celui de sa face s'il est `used`.
Mesh* triangle (Material* material, bool used = true)
{
	Mesh* m = new Mesh ();
	m->Init (3, 1);
	m->SetVertex (1, 1.f, 0.f, 0.f);
	m->SetVertex (2, 0.f, 1.f, 0.f);
	m->SetFace (0, 0, 1, 2);
	if (material)
	{
		const unsigned int id = m->Material_Add (material);
		if (used)
			m->FaceAt (0)->SetMaterialId (id);
	}
	return m;
}

template <class M>
M* named (M* material, const char* name)
{
	material->SetName (name);
	return material;
}

std::shared_ptr<Img> pixel ()
{
	return std::make_shared<Img> (1, 1);
}

using Said = std::vector<std::pair<Kind, std::string>>;

Said losses (VMeshes& vm, const std::string& path)
{
	ExportReport report;
	EXPECT_TRUE (VMeshesIO::save (vm, path.c_str (), &report)) << report.error;
	Said out;
	for (const ExportIssue& i : report.issues)
		out.push_back ({ i.kind, i.message });
	return out;
}

} // namespace

TEST (TEST_cgmesh_io_losses, a_model_that_loses_nothing_reports_nothing)
{
	const TestDir dir;
	std::ofstream (dir.path + "/wood.ppm", std::ios::binary) << "P3\n1 1\n255\n10 20 30\n";
	VMeshes vm;
	vm.AddMesh (triangle (nullptr));
	EXPECT_EQ (losses (vm, dir.path + "/a.obj"), Said ());
	EXPECT_EQ (losses (vm, dir.path + "/a.stl"), Said ());

	VMeshes coloured;
	coloured.AddMesh (triangle (named (new MaterialColor (1, 2, 3), "c")));
	coloured.AddMesh (triangle (named (new MaterialTexture ("wood.ppm", dir.path.c_str ()), "t")));
	EXPECT_EQ (losses (coloured, dir.path + "/b.obj"), Said ());
}

TEST (TEST_cgmesh_io_losses, obj_reports_an_image_that_is_not_next_to_the_mtl)
{
	const TestDir dir;
	VMeshes vm;
	vm.AddMesh (triangle (named (new MaterialTexture (std::string ("wood.ppm"), pixel ()), "t")));
	vm.AddMesh (triangle (named (new MaterialTexture (std::string ("wood.ppm"), pixel ()), "t")));
	EXPECT_EQ (losses (vm, dir.path + "/a.obj"), (Said {
		{ Kind::texture_omitted, "materiau \"t\", texture de couleur \"wood.ppm\" omise : aucun fichier de ce nom a cote du .mtl" } }));
}

TEST (TEST_cgmesh_io_losses, obj_reports_what_a_textured_material_loses)
{
	const TestDir dir;
	std::ofstream (dir.path + "/wood.ppm", std::ios::binary) << "P3\n1 1\n255\n10 20 30\n";
	auto* t = named (new MaterialTexture ("wood.ppm", dir.path.c_str ()), "t");
	ASSERT_TRUE (t->SetReflectionMap ("wood.ppm", dir.path.c_str ()));
	t->SetDiffuse (0.5f, 1.f, 1.f, 1.f);
	t->SetSpecular (0.2f, 0.f, 0.f, 1.f);
	auto* lamp = named (new MaterialColorExt (), "lamp");
	lamp->SetEmission (0.f, 1.f, 0.f, 1.f);
	VMeshes vm;
	vm.AddMesh (triangle (t));
	vm.AddMesh (triangle (lamp));
	EXPECT_EQ (losses (vm, dir.path + "/a.obj"), (Said {
		{ Kind::texture_omitted, "materiau \"t\", carte de reflexion \"wood.ppm\" omise : non ecrite en MTL" },
		{ Kind::approximated, "materiau \"t\" : teinte et opacite de la texture non ecrites" },
		{ Kind::approximated, "materiau \"lamp\" : emission non ecrite" },
		{ Kind::approximated, "reflets speculaires (Ks, brillance) des materiaux textures non ecrits" } }));
}

TEST (TEST_cgmesh_io_losses, obj_reports_every_map_of_a_pbr_material)
{
	const TestDir dir;
	const auto material = [] {
		auto* pbr = new MaterialPbr ();
		for (const MapSlot slot : { MapSlot::base_color, MapSlot::normal, MapSlot::metallic_roughness, MapSlot::occlusion, MapSlot::emissive })
		{
			cgpbr::TextureRef map;
			map.image = pixel ();
			map.name = "m" + std::to_string ((int)slot);
			pbr->SetMap (slot, map);
		}
		return named (pbr, "p");
	};
	VMeshes vm;
	vm.AddMesh (triangle (material ()));
	EXPECT_EQ (losses (vm, dir.path + "/a.obj"), (Said {
		{ Kind::texture_omitted, "materiau \"p\", texture de couleur \"m0\" omise : image embarquee dans le modele, aucun fichier de ce nom a cote du .mtl" },
		{ Kind::texture_omitted, "materiau \"p\", carte de normales \"m1\" omise : sans equivalent en MTL" },
		{ Kind::texture_omitted, "materiau \"p\", carte metal/rugosite \"m2\" omise : sans equivalent en MTL" },
		{ Kind::texture_omitted, "materiau \"p\", carte d'occlusion \"m3\" omise : sans equivalent en MTL" },
		{ Kind::texture_omitted, "materiau \"p\", carte d'emission \"m4\" omise : sans equivalent en MTL" },
		{ Kind::approximated, "materiaux PBR (metal, rugosite) ramenes a une couleur et un reflet" } }));

	// Un materiau qu'aucune face n'emploie ne perd rien a l'image.
	VMeshes unused;
	unused.AddMesh (triangle (material (), false));
	EXPECT_EQ (losses (unused, dir.path + "/b.obj"), Said ());
	EXPECT_EQ (losses (unused, dir.path + "/b.stl"), Said ());
}

TEST (TEST_cgmesh_io_losses, obj_counts_the_meshes_that_lose_an_attribute)
{
	const TestDir dir;
	VMeshes vm;
	for (int i = 0; i < 2; ++i)
	{
		Mesh* m = triangle (nullptr);
		m->SetVertexColors (std::vector<float> { 1.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 1.f });
		vm.AddMesh (m);
	}
	EXPECT_EQ (losses (vm, dir.path + "/a.obj"), (Said {
		{ Kind::attribute_omitted, "couleurs par sommet non ecrites : sans equivalent en OBJ (maillages : 2)" } }));
}

TEST (TEST_cgmesh_io_losses, stl_reports_one_line_naming_what_the_model_has)
{
	const TestDir dir;
	const auto omitted = [] (const std::string& list) {
		return Said { { Kind::attribute_omitted, "le STL ne porte que des triangles, non ecrits : " + list } };
	};
	VMeshes coloured;
	coloured.AddMesh (triangle (named (new MaterialColor (1, 2, 3), "c")));
	EXPECT_EQ (losses (coloured, dir.path + "/a.stl"), omitted ("materiaux"));

	VMeshes all;
	all.AddMesh (triangle (nullptr));
	Mesh* m = triangle (named (new MaterialTexture (std::string ("wood.ppm"), pixel ()), "t"));
	m->SetTextureCoordinates (std::vector<float> { 0.f, 0.f, 1.f, 0.f, 0.f, 1.f }, 3);
	m->SetName ("wall");
	all.AddMesh (m);
	EXPECT_EQ (losses (all, dir.path + "/b.stl"),
	           omitted ("materiaux, textures, coordonnees de texture, noms, decoupage en objets"));
}
