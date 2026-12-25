// ===========================================================================
//  Export GLB d'une scene (VMeshes) et textures decodees
// ===========================================================================
//
// Les valeurs attendues sont ecrites a la main. Le conteneur est relu sans
// tinygltf, et chaque PNG embarque est decode par Img::load_from_memory (stb), qui
// ne partage rien avec cgpng, l'encodeur.

#include <gtest/gtest.h>

#include <cerrno>
#include <clocale>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <limits>
#include <memory>
#include <string>
#include <system_error>
#include <vector>

#include "../src/cgmesh/export_report.h"
#include "../src/cgmesh/material.h"
#include "../src/cgmesh/material_pbr.h"
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/mesh_io.h"
#include "../src/cgmesh/tangents.h"
#include "../src/cgmesh/vmeshes.h"
#include "../src/cgmesh/vmeshes_io.h"

#include <nlohmann/json.hpp>

using json = nlohmann::json;
using cgpbr::MapSlot;
using Kind = ExportIssue::Kind;
namespace fs = std::filesystem;

// Un test qui attend un PNG encode n'a pas de sens dans un build sans zlib.
#ifdef CG_HAS_ZLIB
#define NEEDS_PNG_ENCODER() (void)0
#else
#define NEEDS_PNG_ENCODER() GTEST_SKIP () << "encodeur PNG absent : build sans zlib"
#endif

namespace {

struct Glb
{
	json j;
	std::string bin;

	explicit Glb (const std::string& bytes)
	{
		EXPECT_GE (bytes.size (), 28u);
		if (bytes.size () < 28)
			return;
		uint32_t n = 0;
		std::memcpy (&n, bytes.data () + 12, 4);
		j = json::parse (bytes.substr (20, n));
		bin = bytes.substr (28 + n);
	}

	std::string view (size_t v) const
	{
		const json& b = j["bufferViews"].at (v);
		return bin.substr (b.value ("byteOffset", 0u), b["byteLength"].get<size_t> ());
	}
	std::string png (size_t image) const { return view (j["images"].at (image)["bufferView"]); }
	std::vector<float> floats (size_t accessor) const
	{
		const std::string bytes = view (j["accessors"].at (accessor)["bufferView"]);
		std::vector<float> out (bytes.size () / 4);
		std::memcpy (out.data (), bytes.data (), 4 * out.size ());
		return out;
	}
	const json& attributes (size_t mesh) const { return j["meshes"].at (mesh)["primitives"][0]["attributes"]; }
	// Image que designe une reference de texture.
	size_t source (const json& info) const { return j["textures"].at (info["index"].get<size_t> ())["source"]; }
};

// Repertoire propre au test courant : CTest lance un processus par test, tous dans le
// meme repertoire de travail.
struct TestDir
{
	const std::string path = std::string ("./tu_glb_scene_") + ::testing::UnitTest::GetInstance ()->current_test_info ()->name ();

	TestDir () { fs::remove_all (path); fs::create_directory (path); }
	~TestDir () { std::error_code ignored; fs::remove_all (path, ignored); }

	std::string file (const std::string& name) const { return path + "/" + name; }
	size_t entries () const { return (size_t)std::distance (fs::directory_iterator (path), fs::directory_iterator ()); }
};

std::string fileBytes (const std::string& path)
{
	std::ifstream f (path, std::ios::binary);
	return std::string (std::istreambuf_iterator<char> (f), std::istreambuf_iterator<char> ());
}

using Pixels = std::vector<unsigned char>;

// 3 x 2, sans symetrie : chaque texel et chaque canal different.
const Pixels kOpaque = {
	15, 20, 30, 255,    40, 50, 60, 255,    70, 80, 90, 255,
	100, 110, 120, 255, 130, 140, 150, 255, 160, 170, 180, 255 };

Pixels translucent () { Pixels p = kOpaque; p[3] = 7; p[4 * 5 + 3] = 200; return p; }

std::shared_ptr<Img> image32 (const Pixels& p)
{
	auto img = std::make_shared<Img> (3, 2);
	std::copy (p.begin (), p.end (), img->data ());
	return img;
}

void expectPixels (const std::string& png, const Pixels& expected)
{
	Img img;
	ASSERT_EQ (img.load_from_memory ((const unsigned char*)png.data (), png.size ()), 0);
	ASSERT_EQ (img.width (), 3u);
	ASSERT_EQ (img.height (), 2u);
	for (size_t i = 0; i < expected.size (); ++i)
		EXPECT_EQ ((int)img.data ()[i], (int)expected[i]) << "octet " << i;
}

// Type de couleur de l'en-tete PNG : 2 = RGB, 6 = RGBA.
int pngColourType (const std::string& png) { return (unsigned char)png.at (25); }

// Triangle decale de `x`, avec UV, portant `material`.
Mesh* triangle (float x, const std::string& name, Material* material)
{
	Mesh* m = new Mesh ();
	m->Init (3, 1);
	m->SetVertex (0, x, 0.f, 0.f);
	m->SetVertex (1, x + 1.f, 0.f, 0.f);
	m->SetVertex (2, x, 2.f, 3.f);
	m->SetFace (0, 0, 1, 2);
	m->SetTextureCoordinates (std::vector<float> { 0.f, 0.f, 1.f, 0.f, 0.f, 1.f }, 3);
	for (unsigned int c = 0; c < 3; ++c)
		m->FaceAt (0)->SetTexCoord (c, c);
	m->FaceAt (0)->SetUsesTextureCoordinates (true);
	m->ComputeNormals ();
	m->SetName (name);
	if (material != nullptr)
		m->FaceAt (0)->SetMaterialId (m->Material_Add (material));
	return m;
}

MaterialTexture* textured (const std::string& name, const Pixels& p)
{
	auto* t = new MaterialTexture ("maps/" + name + ".png", 3, 2, p.data ());
	t->SetName (name);
	return t;
}

std::string exportBytes (VMeshes& vm, ExportReport& report, double scale = 1.0)
{
	const TestDir dir;
	const std::string path = dir.file ("scene.glb");
	return VMeshesIO::export_glb (vm, path.c_str (), scale, &report) ? fileBytes (path) : std::string ();
}

bool said (const ExportReport& r, Kind kind, const std::string& part)
{
	for (const ExportIssue& i : r.issues)
		if (i.kind == kind && i.message.find (part) != std::string::npos)
			return true;
	return false;
}

} // namespace

// ---------------------------------------------------------------------------
//  Scene
// ---------------------------------------------------------------------------

TEST (TEST_cgmesh_io_glb_scene, one_node_and_one_mesh_per_mesh)
{
	VMeshes vm;
	vm.AddMesh (triangle (0.f, "left", new MaterialColor (255, 0, 0)));
	vm.AddMesh (triangle (10.f, "right", new MaterialColor (0, 0, 255)));
	vm.AddMesh (triangle (20.f, "", nullptr));

	ExportReport report;
	report.error = "export precedent";
	report.issues.push_back ({ Kind::approximated, "", "", "export precedent" });
	const Glb glb (exportBytes (vm, report, 25.4));
	EXPECT_TRUE (report.error.empty ()) << report.error;
	EXPECT_TRUE (report.issues.empty ());

	const char* names[] = { "left", "right", "object_2" };
	ASSERT_EQ (glb.j["nodes"].size (), 3u);
	ASSERT_EQ (glb.j["meshes"].size (), 3u);
	EXPECT_EQ (glb.j["scenes"][0]["nodes"], json::array ({ 0, 1, 2 }));
	for (size_t i = 0; i < 3; ++i)
	{
		const json& node = glb.j["nodes"][i];
		EXPECT_EQ (node["name"], names[i]);
		EXPECT_EQ (glb.j["meshes"][i]["name"], names[i]);
		EXPECT_EQ (node["mesh"], i);
		for (int k = 0; k < 3; ++k)
			EXPECT_NEAR (node["scale"][k].get<double> (), 0.0254, 1e-12);
		EXPECT_NEAR (node["rotation"][0].get<double> (), -0.70710678, 1e-8);
		EXPECT_NEAR (node["rotation"][3].get<double> (), 0.70710678, 1e-8);

		// Les sommets de CE maillage, tels quels.
		const float x = 10.f * (float)i;
		EXPECT_EQ (glb.floats (glb.attributes (i)["POSITION"]),
		           (std::vector<float> { x, 0.f, 0.f, x + 1.f, 0.f, 0.f, x, 2.f, 3.f }));
	}
	const auto colour = [&] (size_t mesh) {
		const size_t m = glb.j["meshes"][mesh]["primitives"][0]["material"];
		return glb.j["materials"].at (m)["pbrMetallicRoughness"]["baseColorFactor"];
	};
	EXPECT_EQ (colour (0), json::array ({ 1.0, 0.0, 0.0, 1.0 }));
	EXPECT_EQ (colour (1), json::array ({ 0.0, 0.0, 1.0, 1.0 }));
}

TEST (TEST_cgmesh_io_glb_scene, images_and_materials_are_shared_by_the_whole_scene)
{
	NEEDS_PNG_ENCODER ();
	VMeshes vm;
	vm.AddMesh (triangle (0.f, "a", textured ("wood", kOpaque)));
	vm.AddMesh (triangle (1.f, "b", textured ("wood", kOpaque)));   // autre Img, memes pixels
	MaterialTexture* tinted = textured ("wood", kOpaque);
	tinted->SetDiffuse (0.5f, 1.f, 1.f, 1.f);
	vm.AddMesh (triangle (2.f, "c", tinted));
	vm.AddMesh (triangle (3.f, "d", textured ("wood", translucent ())));

	ExportReport report;
	const Glb glb (exportBytes (vm, report));
	ASSERT_EQ (glb.j["images"].size (), 2u);
	ASSERT_EQ (glb.j["materials"].size (), 3u);
	const int material[] = { 0, 0, 1, 2 };
	for (size_t i = 0; i < 4; ++i)
		EXPECT_EQ (glb.j["meshes"][i]["primitives"][0]["material"], material[i]) << i;
	EXPECT_EQ (glb.j["samplers"].size (), 1u);
	EXPECT_EQ (glb.j["images"][0]["name"], "maps/wood.png");
}

// Dans un meme maillage, un materiau glTF par materiau, meme egaux.
TEST (TEST_cgmesh_io_glb_scene, materials_of_one_mesh_are_not_merged)
{
	VMeshes vm;
	Mesh* m = triangle (0.f, "a", new MaterialColor (1, 2, 3));
	m->Material_Add (new MaterialColor (1, 2, 3));
	vm.AddMesh (m);
	ExportReport report;
	EXPECT_EQ (Glb (exportBytes (vm, report)).j["materials"].size (), 2u);
}

TEST (TEST_cgmesh_io_glb_scene, a_null_or_empty_mesh_is_skipped_and_reported)
{
	VMeshes vm;
	vm.AddMesh (triangle (0.f, "first", nullptr));
	vm.AddMesh (new Mesh ());
	vm.AddMesh (nullptr);
	vm.AddMesh (triangle (5.f, "last", nullptr));
	ExportReport report;
	const Glb glb (exportBytes (vm, report));
	vm.GetMeshes ().erase (vm.GetMeshes ().begin () + 2);
	ASSERT_EQ (glb.j["nodes"].size (), 2u);
	EXPECT_EQ (glb.j["nodes"][1]["name"], "last");
	EXPECT_EQ (glb.j["nodes"][1]["mesh"], 1);
	ASSERT_EQ (report.issues.size (), 2u);
	EXPECT_EQ (report.issues[0].object, "object_1");
	EXPECT_TRUE (said (report, Kind::object_skipped, "\"object_1\" ignore : aucun triangle"));
	EXPECT_TRUE (said (report, Kind::object_skipped, "\"object_2\" ignore : pointeur nul"));
	EXPECT_STREQ (exportIssueKindName (report.issues[0].kind), "object_skipped");
}

TEST (TEST_cgmesh_io_glb_scene, a_failure_leaves_no_file_and_keeps_the_previous_one)
{
	const TestDir dir;
	const std::string path = dir.file ("kept.glb");
	std::ofstream (path, std::ios::binary) << "avant";

	VMeshes empty;
	ExportReport report;
	EXPECT_FALSE (VMeshesIO::save (empty, path.c_str (), &report));
	EXPECT_EQ (report.error, "aucun triangle a ecrire");
	EXPECT_EQ (fileBytes (path), "avant");

	VMeshes vm;
	vm.AddMesh (triangle (0.f, "a", nullptr));
	EXPECT_FALSE (VMeshesIO::export_glb (vm, path.c_str (), 0.0, &report));
	EXPECT_NE (report.error.find ("facteur d'echelle"), std::string::npos);
	EXPECT_EQ (fileBytes (path), "avant");

	// Succes : le fichier est remplace, le compte rendu remis a zero.
	EXPECT_TRUE (VMeshesIO::save (vm, path.c_str (), &report));
	EXPECT_TRUE (report.error.empty ());
	EXPECT_EQ (fileBytes (path).substr (0, 4), "glTF");
	EXPECT_EQ (dir.entries (), 1u);

	// La cause suit le nom du fichier.
	const std::string nowhere = dir.file ("absent/x.glb");
	EXPECT_FALSE (VMeshesIO::save (vm, nowhere.c_str (), &report));
	const std::string cause = std::error_code (ENOENT, std::generic_category ()).message ();
	EXPECT_EQ (report.error, "ecriture impossible : " + nowhere + " : " + cause);
}

TEST (TEST_cgmesh_io_glb_scene, a_failed_replacement_keeps_the_destination)
{
	const TestDir dir;
	VMeshes vm;
	vm.AddMesh (triangle (0.f, "a", nullptr));
	ExportReport report;

	// La destination est un repertoire : le renommage echoue, sans residu.
	const std::string folder = dir.file ("dir.glb");
	fs::create_directory (folder);
	std::ofstream (folder + "/plein") << "x";
	EXPECT_FALSE (VMeshesIO::save (vm, folder.c_str (), &report));
	EXPECT_EQ (report.error.find ("ecriture impossible : " + folder + " : "), 0u) << report.error;
	EXPECT_EQ (fileBytes (folder + "/plein"), "x");
	EXPECT_EQ (dir.entries (), 1u);

#ifdef _WIN32
	// Un fichier ouvert ailleurs ne se remplace pas sous Windows.
	const std::string path = dir.file ("open.glb");
	std::ofstream (path, std::ios::binary) << "avant";
	{
		std::ifstream held (path, std::ios::binary);
		EXPECT_FALSE (VMeshesIO::save (vm, path.c_str (), &report));
	}
	EXPECT_EQ (fileBytes (path), "avant");
	EXPECT_EQ (dir.entries (), 2u);
#endif
}

// Un fichier de l'utilisateur au nom d'un fichier temporaire n'est ni ecrase ni supprime.
TEST (TEST_cgmesh_io_glb_scene, temporary_files_never_touch_an_existing_file)
{
	const TestDir dir;
	const std::string path = dir.file ("x.glb");
	const std::string others[] = { path + ".part", path + ".0.part", path + ".1.part" };
	for (const std::string& other : others)
		std::ofstream (other) << "a moi";
	VMeshes vm;
	vm.AddMesh (triangle (0.f, "a", nullptr));
	EXPECT_TRUE (VMeshesIO::save (vm, path.c_str ()));
	EXPECT_EQ (fileBytes (path).substr (0, 4), "glTF");
	for (const std::string& other : others)
		EXPECT_EQ (fileBytes (other), "a moi") << other;
	EXPECT_EQ (dir.entries (), 4u);
}

#ifdef _WIN32
// Sous une locale UTF-8, le nom de fichier est en UTF-8 de bout en bout.
TEST (TEST_cgmesh_io_glb_scene, a_utf8_locale_names_the_file_in_utf8)
{
	struct Locale
	{
		const std::string before = std::setlocale (LC_ALL, nullptr);
		~Locale () { std::setlocale (LC_ALL, before.c_str ()); }
	};
	const TestDir dir;
	VMeshes vm;
	vm.AddMesh (triangle (0.f, "a", nullptr));
	ExportReport report;
	{
		const Locale restored;
		ASSERT_NE (std::setlocale (LC_ALL, ".UTF8"), nullptr);
		EXPECT_TRUE (VMeshesIO::export_glb (vm, dir.file ("\xC3\xA9t\xC3\xA9.glb").c_str (), 1.0, &report)) << report.error;
	}
	EXPECT_TRUE (fs::exists (fs::path (dir.path) / L"\u00E9t\u00E9.glb"));
	EXPECT_EQ (dir.entries (), 1u);
}
#endif

TEST (TEST_cgmesh_io_glb_scene, a_null_filename_is_reported)
{
	VMeshes vm;
	vm.AddMesh (triangle (0.f, "a", nullptr));
	const auto stale = [] {
		ExportReport report;
		report.issues.push_back ({ Kind::approximated, "", "", "export precedent" });
		return report;
	};
	ExportReport saved = stale (), exported = stale (), single = stale ();
	EXPECT_FALSE (VMeshesIO::save (vm, nullptr, &saved));
	EXPECT_FALSE (VMeshesIO::export_glb (vm, nullptr, 1.0, &exported));
	EXPECT_EQ (MeshIO::export_glb (*vm.GetMeshes ()[0], nullptr, 1.0, &single), -1);
	for (const ExportReport* report : { &saved, &exported, &single })
	{
		EXPECT_EQ (report->error, "nom de fichier absent");
		EXPECT_TRUE (report->issues.empty ());
	}
}

TEST (TEST_cgmesh_io_glb_scene, save_chooses_glb_by_extension_and_names_an_unknown_one)
{
	const TestDir dir;
	VMeshes vm;
	vm.AddMesh (triangle (0.f, "a", nullptr));
	const std::string path = dir.file ("upper.GLB");
	EXPECT_TRUE (VMeshesIO::save (vm, path.c_str ()));
	EXPECT_EQ (fileBytes (path).substr (0, 4), "glTF");

	ExportReport report;
	EXPECT_FALSE (VMeshesIO::save (vm, dir.file ("x.xyz").c_str (), &report));
	EXPECT_NE (report.error.find ("xyz"), std::string::npos);
}

// La geometrie sort telle qu'elle est, normalisee ou non ; les tangentes aussi, tant
// qu'elles sont valides.
TEST (TEST_cgmesh_io_glb_scene, geometry_and_valid_tangents_are_written_as_they_are)
{
	VMeshes vm;
	vm.AddMesh (triangle (0.f, "a", nullptr));
	vm.AddMesh (triangle (100.f, "b", nullptr));
	vm.Normalize ();
	ASSERT_TRUE (generateTangents (*vm.GetMeshes ()[1]));
	Mesh& stale = *vm.GetMeshes ()[0];
	ASSERT_TRUE (generateTangents (stale));
	stale.IncrementRevision ();

	ExportReport report;
	const Glb glb (exportBytes (vm, report));
	float v[3];
	vm.GetMeshes ()[1]->GetVertex (1, v);
	const std::vector<float> positions = glb.floats (glb.attributes (1)["POSITION"]);
	for (int k = 0; k < 3; ++k)
		EXPECT_EQ (positions[3 + k], v[k]);
	EXPECT_FALSE (glb.attributes (0).contains ("TANGENT"));
	EXPECT_TRUE (glb.attributes (1).contains ("TANGENT"));
	EXPECT_TRUE (said (report, Kind::attribute_omitted, "\"a\" : tangentes perimees"));
}

// Le JSON impose l'UTF-8 ; un nom de fichier ancien est en Latin-1.
TEST (TEST_cgmesh_io_glb_scene, names_are_written_in_utf8)
{
	VMeshes vm;
	auto* mat = new MaterialColor (1, 2, 3);
	mat->SetName ("\xE9t\xE9");
	vm.AddMesh (triangle (0.f, "d\xE9j\xE0", mat));
	vm.AddMesh (triangle (1.f, "d\xC3\xA9j\xC3\xA0", nullptr));
	ExportReport report;
	const Glb glb (exportBytes (vm, report));
	EXPECT_EQ (glb.j["nodes"][0]["name"], "d\xC3\xA9j\xC3\xA0");
	EXPECT_EQ (glb.j["nodes"][1]["name"], "d\xC3\xA9j\xC3\xA0");
	EXPECT_EQ (glb.j["materials"][0]["name"], "\xC3\xA9t\xC3\xA9");
}

// ---------------------------------------------------------------------------
//  Textures
// ---------------------------------------------------------------------------

TEST (TEST_cgmesh_io_glb_scene, a_decoded_colour_map_is_embedded_pixel_for_pixel)
{
	NEEDS_PNG_ENCODER ();
	for (const Pixels& pixels : { kOpaque, translucent () })
	{
		const bool alpha = pixels != kOpaque;
		auto* mat = new MaterialPbr;
		cgpbr::TextureRef ref;
		ref.image = image32 (pixels);
		ref.name = "colour";
		mat->SetMap (MapSlot::base_color, ref);
		VMeshes vm;
		vm.AddMesh (triangle (0.f, "a", mat));
		ExportReport report;
		const std::string bytes = exportBytes (vm, report);
		const Glb glb (bytes);
		EXPECT_TRUE (report.issues.empty ());
		ASSERT_EQ (glb.j["images"].size (), 1u);
		EXPECT_EQ (glb.j["images"][0]["mimeType"], "image/png");
		EXPECT_EQ (glb.source (glb.j["materials"][0]["pbrMetallicRoughness"]["baseColorTexture"]), 0u);
		EXPECT_EQ (pngColourType (glb.png (0)), alpha ? 6 : 2);
		expectPixels (glb.png (0), pixels);

		// Aller-retour par le lecteur du depot.
		const TestDir dir;
		const std::string path = dir.file ("back.glb");
		std::ofstream (path, std::ios::binary) << bytes;
		VMeshes back;
		ASSERT_TRUE (VMeshesIO::load (back, path.c_str ()));
		const auto* pbr = dynamic_cast<const MaterialPbr*> (back.GetMeshes ()[0]->GetMaterial (0));
		ASSERT_NE (pbr, nullptr);
		ASSERT_TRUE (pbr->HasMap (MapSlot::base_color));
		EXPECT_TRUE (std::equal (pixels.begin (), pixels.end (), pbr->GetMap (MapSlot::base_color).image->data ()));
	}
}

TEST (TEST_cgmesh_io_glb_scene, a_palette_image_is_expanded)
{
	NEEDS_PNG_ENCODER ();
	auto img = std::make_shared<Img> (3, 2, true);
	ASSERT_TRUE (img->uses_palette ());
	Pixels expected;
	for (unsigned int j = 0; j < 2; ++j)
		for (unsigned int i = 0; i < 3; ++i)
		{
			unsigned char c[4];
			ASSERT_TRUE (img->get_pixel (i, j, c, c + 1, c + 2, c + 3));
			expected.insert (expected.end (), c, c + 4);
		}
	VMeshes vm;
	vm.AddMesh (triangle (0.f, "a", new MaterialTexture ("p", img)));
	ExportReport report;
	const Glb glb (exportBytes (vm, report));
	ASSERT_TRUE (glb.j.contains ("images"));
	expectPixels (glb.png (0), expected);
}

// Teinte sRGB 0,5 : 0,21404 en lineaire. L'alpha de l'image reste dans le PNG sans
// rendre le materiau transparent, comme au rendu ; celui de la teinte le fait.
TEST (TEST_cgmesh_io_glb_scene, a_phong_texture_is_multiplied_by_its_tint)
{
	NEEDS_PNG_ENCODER ();
	MaterialTexture* opaque = textured ("t", translucent ());
	opaque->SetDiffuse (0.5f, 1.f, 0.f, 1.f);
	MaterialTexture* glass = textured ("g", kOpaque);
	glass->SetDiffuse (1.f, 1.f, 1.f, 0.25f);
	VMeshes vm;
	vm.AddMesh (triangle (0.f, "a", opaque));
	vm.AddMesh (triangle (1.f, "b", glass));
	ExportReport report;
	const Glb glb (exportBytes (vm, report));

	const json& mat = glb.j["materials"][0];
	const json& factor = mat["pbrMetallicRoughness"]["baseColorFactor"];
	EXPECT_NEAR (factor[0].get<double> (), 0.21404, 1e-5);
	EXPECT_EQ (factor[1], 1.0);
	EXPECT_EQ (factor[2], 0.0);
	EXPECT_EQ (mat.value ("alphaMode", "OPAQUE"), "OPAQUE");
	expectPixels (glb.png (glb.source (mat["pbrMetallicRoughness"]["baseColorTexture"])), translucent ());
	EXPECT_EQ (glb.j["samplers"][0]["wrapS"], 10497);
	EXPECT_EQ (glb.j["samplers"][0]["wrapT"], 10497);

	EXPECT_EQ (glb.j["materials"][1]["alphaMode"], "BLEND");
	EXPECT_EQ (glb.j["materials"][1]["pbrMetallicRoughness"]["baseColorFactor"][3], 0.25);
}

// Charge un OBJ texture par kOpaque ; `body` suit la ligne `usemtl`.
void loadTexturedObj (VMeshes& vm, const std::string& body)
{
	const TestDir dir;
	std::ofstream (dir.file ("t.ppm"), std::ios::binary) << "P6\n3 2\n255\n"
		<< std::string ("\x0F\x14\x1E\x28\x32\x3C\x46\x50\x5A\x64\x6E\x78\x82\x8C\x96\xA0\xAA\xB4", 18);
	std::ofstream (dir.file ("t.mtl")) << "newmtl wall\nKd 0.2 0.2 0.2\nmap_Kd t.ppm\n";
	std::ofstream (dir.file ("t.obj")) << "mtllib t.mtl\no wall\nusemtl wall\n" << body;
	ASSERT_TRUE (VMeshesIO::load (vm, dir.file ("t.obj").c_str ()));
}

// OBJ : vt (0, 1) est le coin HAUT gauche de l'image. En glTF, V descend : ce coin
// est (0, 0) et la premiere ligne du PNG est la premiere de l'image.
TEST (TEST_cgmesh_io_glb_scene, an_obj_texture_keeps_its_orientation)
{
	NEEDS_PNG_ENCODER ();
	VMeshes vm;
	loadTexturedObj (vm, "v 0 0 0\nv 1 0 0\nv 0 1 0\nvt 0 0\nvt 1 0.25\nvt 0 1\nf 1/1 2/2 3/3\n");
	ExportReport report;
	const Glb glb (exportBytes (vm, report));
	ASSERT_TRUE (glb.j.contains ("images"));
	expectPixels (glb.png (0), kOpaque);
	EXPECT_EQ (glb.floats (glb.attributes (0)["TEXCOORD_0"]),
	           (std::vector<float> { 0.f, 1.f, 1.f, 0.75f, 0.f, 0.f }));
}

// Autant d'UV que de sommets n'est pas une regle de l'OBJ. Chaque sommet garde le sien ;
// (0,0) pour un sommet sans UV.
TEST (TEST_cgmesh_io_glb_scene, a_uv_count_that_differs_from_the_vertex_count_keeps_the_texture)
{
	NEEDS_PNG_ENCODER ();
	const std::string three = "v 0 0 0\nv 1 0 0\nv 0 1 0\n", uv = "vt 0 0\nvt 1 0.25\nvt 0 1\n";
	const std::vector<float> expected { 0.f, 1.f, 1.f, 0.75f, 0.f, 0.f };
	std::vector<float> padded = expected;
	padded.insert (padded.end (), { 0.f, 0.f });
	struct { std::string body; std::vector<float> uv; } cases[] = {
		{ three + uv + "vt 0.5 0.5\nf 1/1 2/2 3/3\n", expected },
		{ three + "v 1 1 0\n" + uv + "f 1/1 2/2 3/3\nf 2 4 3\n", padded } };
	for (const auto& c : cases)
	{
		SCOPED_TRACE (c.body);
		VMeshes vm;
		loadTexturedObj (vm, c.body);
		ExportReport report;
		const Glb glb (exportBytes (vm, report));
		EXPECT_FALSE (said (report, Kind::texture_omitted, ""));
		ASSERT_TRUE (glb.j.contains ("images"));
		expectPixels (glb.png (0), kOpaque);
		ASSERT_TRUE (glb.attributes (0).contains ("TEXCOORD_0"));
		EXPECT_EQ (glb.floats (glb.attributes (0)["TEXCOORD_0"]), c.uv);
	}
}

TEST (TEST_cgmesh_io_glb_scene, every_pbr_map_is_written_with_its_factor_and_uv_set)
{
	NEEDS_PNG_ENCODER ();
	auto* mat = new MaterialPbr;
	const auto put = [&] (MapSlot slot, std::shared_ptr<Img> image, int uvSet) {
		cgpbr::TextureRef ref;
		ref.image = std::move (image);
		ref.uvSet = (std::uint8_t)uvSet;
		mat->SetMap (slot, ref);
	};
	Pixels emissive = kOpaque;
	emissive[0] = 99;
	const auto orm = image32 (kOpaque);
	put (MapSlot::metallic_roughness, orm, 0);
	put (MapSlot::occlusion, orm, 1);
	put (MapSlot::emissive, image32 (emissive), 1);
	mat->EditFactors ().metallic = 0.75f;
	mat->EditFactors ().roughness = 0.5f;
	mat->EditFactors ().occlusionStrength = 0.25f;
	mat->EditFactors ().emissive[1] = 0.5f;

	VMeshes vm;
	Mesh* m = triangle (0.f, "a", mat);
	m->SetTextureCoordinates1 ({ 0.f, 0.f, 0.5f, 0.f, 0.f, 0.5f });
	vm.AddMesh (m);
	ExportReport report;
	const Glb glb (exportBytes (vm, report));
	EXPECT_TRUE (report.issues.empty ());

	const json& out = glb.j["materials"][0];
	const json& pbr = out["pbrMetallicRoughness"];
	ASSERT_EQ (glb.j["images"].size (), 2u) << "metal/rugosite et occlusion : une seule image";
	EXPECT_FALSE (pbr.contains ("baseColorTexture"));
	EXPECT_EQ (pbr["metallicFactor"], 0.75);
	EXPECT_EQ (pbr["roughnessFactor"], 0.5);
	EXPECT_EQ (pbr["metallicRoughnessTexture"].value ("texCoord", 0), 0);
	EXPECT_EQ (out["occlusionTexture"]["strength"], 0.25);
	EXPECT_EQ (out["occlusionTexture"]["texCoord"], 1);
	EXPECT_EQ (out["emissiveTexture"]["texCoord"], 1);
	EXPECT_EQ (out["emissiveFactor"], json::array ({ 0.0, 0.5, 0.0 }));
	expectPixels (glb.png (glb.source (pbr["metallicRoughnessTexture"])), kOpaque);
	expectPixels (glb.png (glb.source (out["occlusionTexture"])), kOpaque);
	expectPixels (glb.png (glb.source (out["emissiveTexture"])), emissive);
}

// Les octets d'origine passent avant l'image decodee.
TEST (TEST_cgmesh_io_glb_scene, encoded_bytes_win_over_the_decoded_image)
{
	const auto jpeg = std::make_shared<const std::string> (std::string ("\xff\xd8\xff\xe0\0\x10JFIF\0", 11));
	auto* mat = new MaterialPbr;
	cgpbr::TextureRef ref;
	ref.image = image32 (kOpaque);
	ref.encoded = jpeg;
	mat->SetMap (MapSlot::emissive, ref);
	VMeshes vm;
	vm.AddMesh (triangle (0.f, "a", mat));
	ExportReport report;
	const Glb glb (exportBytes (vm, report));
	ASSERT_EQ (glb.j["images"].size (), 1u);
	EXPECT_EQ (glb.j["images"][0]["mimeType"], "image/jpeg");
	EXPECT_TRUE (glb.png (0) == *jpeg);
}

// Des octets d'un autre format laissent la place a l'image decodee, ou a defaut une
// perte signalee ; le reste de la scene sort.
TEST (TEST_cgmesh_io_glb_scene, unusable_encoded_bytes_fall_back_to_the_decoded_image)
{
	NEEDS_PNG_ENCODER ();
	VMeshes vm;
	for (const bool decoded : { true, false })
	{
		auto* mat = new MaterialPbr;
		mat->SetName (decoded ? "decoded" : "lost");
		cgpbr::TextureRef ref;
		ref.name = "photo.bmp";
		ref.encoded = std::make_shared<const std::string> ("BM not an image");
		if (decoded)
			ref.image = image32 (kOpaque);
		mat->SetMap (MapSlot::base_color, ref);
		vm.AddMesh (triangle (0.f, mat->GetName (), mat));
	}
	ExportReport report;
	const Glb glb (exportBytes (vm, report));
	ASSERT_EQ (glb.j["nodes"].size (), 2u);
	ASSERT_EQ (glb.j["images"].size (), 1u);
	expectPixels (glb.png (0), kOpaque);
	EXPECT_TRUE (glb.j["materials"][0]["pbrMetallicRoughness"].contains ("baseColorTexture"));
	EXPECT_FALSE (glb.j["materials"][1].contains (json::json_pointer ("/pbrMetallicRoughness/baseColorTexture")));
	ASSERT_EQ (report.issues.size (), 1u);
	EXPECT_TRUE (said (report, Kind::texture_omitted, "\"lost\", texture de couleur \"photo.bmp\" omise : octets ni PNG ni JPEG"));
}

// ---------------------------------------------------------------------------
//  Partage : deux elements ne se confondent que s'ils sont egaux
// ---------------------------------------------------------------------------

TEST (TEST_cgmesh_io_glb_scene, materials_that_differ_by_one_field_are_not_merged)
{
	NEEDS_PNG_ENCODER ();
	const auto image = image32 (kOpaque);
	const auto make = [&] {
		auto* mat = new MaterialPbr;
		mat->SetName ("m");
		for (unsigned int i = 0; i < (unsigned int)MapSlot::count; ++i)
		{
			cgpbr::TextureRef ref;
			ref.image = image;
			mat->SetMap ((MapSlot)i, ref);
		}
		return mat;
	};
	const auto uvSet1 = [] (MapSlot slot) {
		return [slot] (MaterialPbr& m) { cgpbr::TextureRef r = m.GetMap (slot); r.uvSet = 1; m.SetMap (slot, r); };
	};
	struct { const char* field; std::function<void (MaterialPbr&)> change; int materials; } cases[] = {
		{ "aucun",       [] (MaterialPbr&) {}, 1 },
		{ "nom",         [] (MaterialPbr& m) { m.SetName ("n"); }, 2 },
		{ "baseColor",   [] (MaterialPbr& m) { m.EditFactors ().baseColor[2] = 0.5f; }, 2 },
		{ "alpha",       [] (MaterialPbr& m) { m.EditFactors ().baseColor[3] = 0.5f; }, 2 },
		{ "metallic",    [] (MaterialPbr& m) { m.EditFactors ().metallic = 0.5f; }, 2 },
		{ "roughness",   [] (MaterialPbr& m) { m.EditFactors ().roughness = 0.5f; }, 2 },
		{ "emissive",    [] (MaterialPbr& m) { m.EditFactors ().emissive[1] = 0.5f; }, 2 },
		{ "normalScale", [] (MaterialPbr& m) { m.EditFactors ().normalScale = 0.5f; }, 2 },
		{ "occlusion",   [] (MaterialPbr& m) { m.EditFactors ().occlusionStrength = 0.5f; }, 2 },
		{ "alphaCutoff", [] (MaterialPbr& m) { m.EditFactors ().alphaCutoff = 0.25f; }, 2 },
		{ "alphaMode",   [] (MaterialPbr& m) { m.SetAlphaMode (cgpbr::AlphaMode::mask); }, 2 },
		{ "doubleSided", [] (MaterialPbr& m) { m.SetDoubleSided (!m.IsDoubleSided ()); }, 2 },
		{ "texCoord base",      uvSet1 (MapSlot::base_color), 2 },
		{ "texCoord metal",     uvSet1 (MapSlot::metallic_roughness), 2 },
		{ "texCoord normale",   uvSet1 (MapSlot::normal), 2 },
		{ "texCoord occlusion", uvSet1 (MapSlot::occlusion), 2 },
		{ "texCoord emission",  uvSet1 (MapSlot::emissive), 2 } };
	for (const auto& c : cases)
	{
		SCOPED_TRACE (c.field);
		VMeshes vm;
		for (int i = 0; i < 2; ++i)
		{
			MaterialPbr* mat = make ();
			if (i == 1)
				c.change (*mat);
			Mesh* m = triangle ((float)i, "a", mat);
			m->SetTextureCoordinates1 ({ 0.f, 0.f, 0.5f, 0.f, 0.f, 0.5f });
			vm.AddMesh (m);
		}
		ExportReport report;
		const Glb glb (exportBytes (vm, report));
		EXPECT_EQ (glb.j["materials"].size (), (size_t)c.materials);
		EXPECT_EQ (glb.j["meshes"][1]["primitives"][0]["material"], c.materials - 1);
	}
}

TEST (TEST_cgmesh_io_glb_scene, images_of_equal_bytes_and_other_dimensions_are_not_merged)
{
	NEEDS_PNG_ENCODER ();
	const Pixels p = { 1, 2, 3, 255, 4, 5, 6, 255 };
	VMeshes vm;
	vm.AddMesh (triangle (0.f, "row", new MaterialTexture ("row", 2, 1, p.data ())));
	vm.AddMesh (triangle (1.f, "column", new MaterialTexture ("column", 1, 2, p.data ())));
	ExportReport report;
	const Glb glb (exportBytes (vm, report));
	ASSERT_EQ (glb.j["images"].size (), 2u);
	const unsigned int size[2][2] = { { 2, 1 }, { 1, 2 } };
	for (size_t i = 0; i < 2; ++i)
	{
		const std::string png = glb.png (i);
		Img img;
		ASSERT_EQ (img.load_from_memory ((const unsigned char*)png.data (), png.size ()), 0);
		EXPECT_EQ (img.width (), size[i][0]);
		EXPECT_EQ (img.height (), size[i][1]);
	}
}

// La meme image translucide en couleur et en normale : l'alpha reste dans la premiere,
// jamais dans la seconde. Opaque, les deux emplois partagent l'image.
TEST (TEST_cgmesh_io_glb_scene, a_normal_map_drops_the_alpha_the_colour_map_keeps)
{
	NEEDS_PNG_ENCODER ();
	for (const bool alpha : { true, false })
	{
		SCOPED_TRACE (alpha);
		const Pixels pixels = alpha ? translucent () : kOpaque;
		cgpbr::TextureRef ref;
		ref.image = image32 (pixels);
		auto* mat = new MaterialPbr;
		mat->SetMap (MapSlot::base_color, ref);
		mat->SetMap (MapSlot::normal, ref);
		VMeshes vm;
		vm.AddMesh (triangle (0.f, "a", mat));
		ExportReport report;
		const Glb glb (exportBytes (vm, report));
		ASSERT_EQ (glb.j["images"].size (), alpha ? 2u : 1u);
		const json& out = glb.j["materials"][0];
		const std::string colour = glb.png (glb.source (out["pbrMetallicRoughness"]["baseColorTexture"]));
		const std::string normal = glb.png (glb.source (out["normalTexture"]));
		EXPECT_EQ (pngColourType (colour), alpha ? 6 : 2);
		EXPECT_EQ (pngColourType (normal), 2);
		expectPixels (colour, pixels);
		expectPixels (normal, kOpaque);
	}
}

// ---------------------------------------------------------------------------
//  Valeurs invalides
// ---------------------------------------------------------------------------

namespace {
const float kNaN = std::numeric_limits<float>::quiet_NaN ();
const float kInf = std::numeric_limits<float>::infinity ();
}

TEST (TEST_cgmesh_io_glb_scene, a_mesh_with_a_non_finite_position_is_skipped)
{
	VMeshes vm;
	const float bad[] = { kNaN, kInf, -kInf };
	for (int k = 0; k < 3; ++k)
	{
		Mesh* m = triangle (0.f, "bad" + std::to_string (k), nullptr);
		float v[3] = { 1.f, 1.f, 1.f };
		v[k] = bad[k];
		m->SetVertex (2, v[0], v[1], v[2]);
		vm.AddMesh (m);
	}
	vm.AddMesh (triangle (0.f, "good", nullptr));
	ExportReport report;
	const Glb glb (exportBytes (vm, report));
	ASSERT_EQ (glb.j["nodes"].size (), 1u);
	EXPECT_EQ (glb.j["nodes"][0]["name"], "good");
	ASSERT_EQ (report.issues.size (), 3u);
	EXPECT_EQ (report.issues[1].object, "bad1");
	EXPECT_TRUE (said (report, Kind::object_skipped, "\"bad1\" ignore : position de sommet non finie"));

	vm.GetMeshes ().back ()->SetVertex (0, kNaN, 0.f, 0.f);
	EXPECT_TRUE (exportBytes (vm, report).empty ());
	EXPECT_EQ (report.error, "aucun triangle a ecrire");
}

TEST (TEST_cgmesh_io_glb_scene, a_non_finite_factor_takes_its_default)
{
	auto* mat = new MaterialPbr;
	mat->SetName ("m");
	mat->SetAlphaMode (cgpbr::AlphaMode::mask);
	cgpbr::Factors& f = mat->EditFactors ();
	f.baseColor[0] = 0.25f;
	f.baseColor[1] = kNaN;
	f.baseColor[3] = kInf;
	f.metallic = kNaN;
	f.roughness = -kInf;
	f.emissive[0] = kInf;
	f.emissive[1] = 0.5f;
	f.alphaCutoff = kNaN;
	f.normalScale = kNaN;
	f.occlusionStrength = kNaN;
	for (const MapSlot slot : { MapSlot::normal, MapSlot::occlusion })
	{
		cgpbr::TextureRef ref;
		ref.encoded = std::make_shared<const std::string> (std::string ("\xff\xd8\xff\xe0\0\x10JFIF\0", 11));
		mat->SetMap (slot, ref);
	}
	MaterialTexture* phong = textured ("p", kOpaque);
	phong->SetDiffuse (1.f, kNaN, 0.f, 1.f);
	VMeshes vm;
	vm.AddMesh (triangle (0.f, "a", mat));
	vm.AddMesh (triangle (1.f, "b", phong));
	ExportReport report;
	const Glb glb (exportBytes (vm, report));
	const json& out = glb.j["materials"][0];
	const json& pbr = out["pbrMetallicRoughness"];
	EXPECT_EQ (pbr.value ("baseColorFactor", json ()), json::array ({ 0.25, 1.0, 1.0, 1.0 }));
	EXPECT_EQ (pbr.value ("metallicFactor", 1.0), 1.0);
	EXPECT_EQ (pbr.value ("roughnessFactor", 1.0), 1.0);
	EXPECT_EQ (out["emissiveFactor"], json::array ({ 0.0, 0.5, 0.0 }));
	EXPECT_EQ (out.value ("alphaCutoff", 0.5), 0.5);
	EXPECT_EQ (out["normalTexture"].value ("scale", 1.0), 1.0);
	EXPECT_EQ (out["occlusionTexture"].value ("strength", 1.0), 1.0);
	EXPECT_EQ (glb.j["materials"][1]["pbrMetallicRoughness"].value ("baseColorFactor", json ()),
	           json::array ({ 1.0, 1.0, 0.0, 1.0 }));
	EXPECT_TRUE (said (report, Kind::approximated, "\"m\" : facteur non fini"));
	EXPECT_TRUE (said (report, Kind::approximated, "\"p\" : facteur non fini"));
}

TEST (TEST_cgmesh_io_glb_scene, a_null_or_non_finite_normal_becomes_a_unit_vector)
{
	Mesh* m = triangle (0.f, "a", nullptr);
	ASSERT_EQ (m->SetVertexNormals (std::vector<float> { 0.f, 0.f, 0.f, 0.f, kNaN, 1.f, 0.f, 0.6f, 0.8f }), 0);
	VMeshes vm;
	vm.AddMesh (m);
	ExportReport report;
	const Glb glb (exportBytes (vm, report));
	EXPECT_EQ (glb.floats (glb.attributes (0)["NORMAL"]),
	           (std::vector<float> { 0.f, 0.f, 1.f, 0.f, 0.f, 1.f, 0.f, 0.6f, 0.8f }));
	EXPECT_TRUE (report.issues.empty ());
	EXPECT_EQ (m->GetVertexNormals ()[2], 0.f) << "le maillage ne change pas";

	// Aucune direction : l'attribut manque, et le lecteur calcule ses normales.
	ASSERT_EQ (m->SetVertexNormals (std::vector<float> (9, 0.f)), 0);
	EXPECT_FALSE (Glb (exportBytes (vm, report)).attributes (0).contains ("NORMAL"));
}

TEST (TEST_cgmesh_io_glb_scene, non_finite_attributes_are_replaced_and_reported)
{
	Mesh* m = triangle (0.f, "a", nullptr);
	m->SetTextureCoordinates (std::vector<float> { 0.5f, kNaN, 1.f, 0.f, kInf, 1.f }, 3);
	m->SetTextureCoordinates1 ({ kNaN, 0.25f, 0.f, 0.f, 0.f, 0.f });
	m->SetVertexColors ({ 1.f, 0.f, kNaN, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f });
	m->SetVertexTangents ({ 1.f, 0.f, 0.f, 1.f, kNaN, 0.f, 0.f, 1.f, 1.f, 0.f, 0.f, 1.f });
	VMeshes vm;
	vm.AddMesh (m);
	ExportReport report;
	const Glb glb (exportBytes (vm, report));
	const json& at = glb.attributes (0);
	EXPECT_EQ (glb.floats (at["TEXCOORD_0"]), (std::vector<float> { 0.5f, 0.f, 1.f, 0.f, 0.f, 1.f }));
	EXPECT_EQ (glb.floats (at["TEXCOORD_1"]), (std::vector<float> { 0.f, 0.25f, 0.f, 0.f, 0.f, 0.f }));
	EXPECT_EQ (glb.floats (at["COLOR_0"]), (std::vector<float> { 1.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f }));
	EXPECT_FALSE (at.contains ("TANGENT"));
	EXPECT_EQ (report.issues.size (), 3u);
	EXPECT_TRUE (said (report, Kind::approximated, "\"a\" : coordonnees de texture non finies"));
	EXPECT_TRUE (said (report, Kind::approximated, "\"a\" : couleurs de sommet non finies"));
	EXPECT_TRUE (said (report, Kind::attribute_omitted, "\"a\" : tangentes non finies"));
}

// ---------------------------------------------------------------------------
//  Pertes
// ---------------------------------------------------------------------------

TEST (TEST_cgmesh_io_glb_scene, what_cannot_be_written_is_reported_once)
{
	VMeshes vm;
	Mesh* bare = triangle (0.f, "bare", textured ("wood", kOpaque));
	bare->SetTextureCoordinates (std::vector<float> (), 0);
	bare->FaceAt (0)->SetUsesTextureCoordinates (false);
	vm.AddMesh (bare);
	for (int i = 0; i < 2; ++i)
	{
		auto* lost = new MaterialTexture ("absente.jpg", std::shared_ptr<Img> ());
		lost->SetName ("lost");
		lost->SetSpecular (0.5f, 0.5f, 0.5f, 1.f);
		vm.AddMesh (triangle (1.f + (float)i, "lost" + std::to_string (i), lost));
	}
	auto* lamp = new MaterialColorExt;
	lamp->SetName ("lamp");
	lamp->SetEmission (1.f, 0.f, 0.f, 1.f);
	Mesh* m = triangle (3.f, "lamp", lamp);
	m->SetPoints ({ 0u, 1u });
	vm.AddMesh (m);

	ExportReport report;
	const Glb glb (exportBytes (vm, report));
	EXPECT_FALSE (glb.j.contains ("images"));
	EXPECT_EQ (glb.j["nodes"].size (), 4u);
	EXPECT_EQ (report.issues.size (), 5u);
	EXPECT_TRUE (said (report, Kind::texture_omitted, "materiau \"wood\", texture de couleur \"maps/wood.png\" omise : le maillage \"bare\" n'a pas le jeu d'UV 0"));
	EXPECT_TRUE (said (report, Kind::texture_omitted, "\"absente.jpg\" omise : aucune image chargee"));
	EXPECT_TRUE (said (report, Kind::approximated, "\"lamp\" : emission non ecrite"));
	EXPECT_TRUE (said (report, Kind::approximated, "speculaires"));
	EXPECT_TRUE (said (report, Kind::attribute_omitted, "\"lamp\" : 0 segments et 2 points"));

	// Sans compte rendu, les memes messages vont sur stderr.
	::testing::internal::CaptureStderr ();
	{
		const TestDir dir;
		EXPECT_TRUE (VMeshesIO::save (vm, dir.file ("stderr.glb").c_str ()));
	}
	const std::string err = ::testing::internal::GetCapturedStderr ();
	for (const ExportIssue& i : report.issues)
		EXPECT_NE (err.find ("export_glb: " + i.message + "\n"), std::string::npos) << i.message;
}

TEST (TEST_cgmesh_io_glb_scene, a_reflection_map_is_reported)
{
	NEEDS_PNG_ENCODER ();
	MaterialTexture* t = textured ("chrome", kOpaque);
	bool set = false;
	{
		const TestDir dir;
		std::ofstream (dir.file ("refl.ppm"), std::ios::binary) << "P6\n1 1\n255\nabc";
		set = t->SetReflectionMap ("refl.ppm", (dir.path + "/").c_str ());
	}
	VMeshes vm;
	vm.AddMesh (triangle (0.f, "a", t));
	ASSERT_TRUE (set);
	ExportReport report;
	const Glb glb (exportBytes (vm, report));
	EXPECT_EQ (glb.j["images"].size (), 1u);
	EXPECT_TRUE (said (report, Kind::texture_omitted, "carte de reflexion \"refl.ppm\" omise"));
}

// Deux materiaux sans nom portent le meme nom de remplacement : le maillage les distingue.
TEST (TEST_cgmesh_io_glb_scene, losses_of_unnamed_materials_name_their_mesh)
{
	VMeshes vm;
	for (const char* name : { "left", "right" })
		vm.AddMesh (triangle (0.f, name, new MaterialTexture ("absente.jpg", std::shared_ptr<Img> ())));
	ExportReport report;
	exportBytes (vm, report);
	ASSERT_EQ (report.issues.size (), 2u);
	EXPECT_EQ (report.issues[0].object, "left");
	EXPECT_EQ (report.issues[1].object, "right");
	EXPECT_EQ (report.issues[1].material, "material_0");
	EXPECT_NE (report.issues[1].message.find ("maillage \"right\", materiau \"material_0\""), std::string::npos);
}

TEST (TEST_cgmesh_io_glb_scene, a_material_no_face_uses_reports_nothing)
{
	const auto lost = [] {
		auto* mat = new MaterialTexture ("absente.jpg", std::shared_ptr<Img> ());
		mat->SetSpecular (0.5f, 0.5f, 0.5f, 1.f);
		mat->SetDiffuse (kNaN, 1.f, 1.f, 1.f);
		return mat;
	};
	Mesh* m = triangle (0.f, "a", new MaterialColor (1, 2, 3));
	const unsigned int unused = m->Material_Add (lost ());
	VMeshes vm;
	vm.AddMesh (m);
	ExportReport report;
	EXPECT_EQ (Glb (exportBytes (vm, report)).j["materials"].size (), 2u) << "il s'ecrit quand meme";
	EXPECT_TRUE (report.issues.empty ());

	m->FaceAt (0)->SetMaterialId (unused);
	exportBytes (vm, report);
	EXPECT_EQ (report.issues.size (), 3u);
}

TEST (TEST_cgmesh_io_glb_scene, vertex_ambient_occlusion_is_reported)
{
	Mesh* m = triangle (0.f, "a", nullptr);
	ASSERT_EQ (m->SetVertexAmbientOcclusion ({ 1.f, 0.5f, 0.f }), 0);
	VMeshes vm;
	vm.AddMesh (m);
	ExportReport report;
	exportBytes (vm, report);
	ASSERT_EQ (report.issues.size (), 1u);
	EXPECT_TRUE (said (report, Kind::attribute_omitted, "\"a\" : occlusion ambiante par sommet non ecrite"));
}
