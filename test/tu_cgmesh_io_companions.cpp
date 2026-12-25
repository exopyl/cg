// ===========================================================================
//  Fichiers compagnons d'un modele : ou ils sont cherches, ce qui est signale
// ===========================================================================
//
// Un modele nomme d'autres fichiers (.mtl, .bin, images) relativement a son propre
// repertoire. Ces tests se placent dans ce repertoire et donnent le modele par son nom
// nu : il doit se lire comme par un chemin.

#include <gtest/gtest.h>

#include <cmath>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>

#include "../src/cgmesh/export_report.h"
#include "../src/cgmesh/material.h"
#include "../src/cgmesh/material_pbr.h"
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/vmeshes.h"
#include "../src/cgmesh/vmeshes_io.h"

namespace fs = std::filesystem;

namespace {

// Repertoire <racine>/modele, courant le temps du test.
class ModelDir
{
public:
	ModelDir () : m_before (fs::current_path ()),
		m_root (m_before / (std::string ("tu_io_companions_") + ::testing::UnitTest::GetInstance ()->current_test_info ()->name ()))
	{
		fs::remove_all (m_root);
		fs::create_directories (m_root / "modele");
		fs::current_path (m_root / "modele");
	}
	~ModelDir ()
	{
		std::error_code ignored;
		fs::current_path (m_before, ignored);
		fs::remove_all (m_root, ignored);
	}
	ModelDir (const ModelDir&) = delete;
	ModelDir& operator= (const ModelDir&) = delete;

private:
	fs::path m_before, m_root;
};

void write (const fs::path& path, const std::string& bytes) { std::ofstream (path, std::ios::binary) << bytes; }

const std::string kImage = std::string ("P6\n1 1\n255\n") + "\x0A\x14\x1E";
const std::string kObj = "mtllib lib.mtl\nv 0 0 0\nv 1 0 0\nv 0 1 0\nvt 0 0\nvt 1 0\nvt 0 1\nusemtl m\nf 1/1 2/2 3/3\n";

// Triangle glTF : tampon externe `bin`, image de couleur `image`.
std::string gltf (const std::string& bin, const std::string& image)
{
	return R"({"asset":{"version":"2.0"},"scene":0,"scenes":[{"nodes":[0]}],"nodes":[{"mesh":0}],
"meshes":[{"primitives":[{"attributes":{"POSITION":0},"material":0}]}],
"materials":[{"pbrMetallicRoughness":{"baseColorTexture":{"index":0}}}],
"textures":[{"source":0}],"images":[{"uri":")" + image + R"("}],
"buffers":[{"byteLength":36,"uri":")" + bin + R"("}],"bufferViews":[{"buffer":0,"byteLength":36}],
"accessors":[{"bufferView":0,"componentType":5126,"count":3,"type":"VEC3","min":[0,0,0],"max":[1,1,0]}]})";
}

std::string triangleBytes ()
{
	const float v[9] = { 0, 0, 0, 1, 0, 0, 0, 1, 0 };
	return std::string (reinterpret_cast<const char*> (v), sizeof v);
}

// FBX ASCII d'un triangle dont la carte diffuse est nommee `absolute` et `relative`.
std::string fbx (const std::string& absolute, const std::string& relative)
{
	return R"(; FBX 7.4.0 project file
FBXHeaderExtension:  {
	FBXHeaderVersion: 1003
	FBXVersion: 7400
}
Objects:  {
	Geometry: 10, "Geometry::g", "Mesh" {
		Vertices: *9 {
			a: 0,0,0,1,0,0,0,1,0
		}
		PolygonVertexIndex: *3 {
			a: 0,1,-3
		}
		LayerElementUV: 0 {
			Name: "uv"
			MappingInformationType: "ByPolygonVertex"
			ReferenceInformationType: "Direct"
			UV: *6 {
				a: 0,0,1,0,0,1
			}
		}
		LayerElementMaterial: 0 {
			Name: ""
			MappingInformationType: "AllSame"
			ReferenceInformationType: "IndexToDirect"
			Materials: *1 {
				a: 0
			}
		}
		Layer: 0 {
			LayerElement:  {
				Type: "LayerElementUV"
				TypedIndex: 0
			}
			LayerElement:  {
				Type: "LayerElementMaterial"
				TypedIndex: 0
			}
		}
	}
	Model: 20, "Model::n", "Mesh" {
		Version: 232
	}
	Material: 30, "Material::m", "" {
		ShadingModel: "phong"
	}
	Texture: 40, "Texture::t", "" {
		Type: "TextureVideoClip"
		FileName: ")" + absolute + R"("
		RelativeFilename: ")" + relative + R"("
	}
}
Connections:  {
	C: "OO",20,0
	C: "OO",10,20
	C: "OO",30,20
	C: "OP",40,30, "DiffuseColor"
}
)";
}

struct Loaded
{
	bool ok = false;
	bool textured = false;
	std::string messages;
};

Loaded load (const std::string& file)
{
	Loaded out;
	VMeshes scene;
	testing::internal::CaptureStderr ();
	out.ok = VMeshesIO::load (scene, file.c_str ());
	out.messages = testing::internal::GetCapturedStderr ();
	for (const Mesh* mesh : scene.GetMeshes ())
		for (unsigned int i = 0; i < mesh->GetNMaterials (); ++i)
		{
			const Material* m = mesh->GetMaterial (i);
			if (const auto* texture = dynamic_cast<const MaterialTexture*> (m))
				out.textured = out.textured || texture->GetImage () != nullptr;
			else if (const auto* pbr = dynamic_cast<const MaterialPbr*> (m))
				out.textured = out.textured || pbr->HasMap (cgpbr::MapSlot::base_color);
		}
	return out;
}

bool says (const Loaded& l, const std::string& text) { return l.messages.find (text) != std::string::npos; }

const char* const kOutside = "hors du dossier du modele";

} // namespace

TEST (TEST_cgmesh_io_companions, an_obj_given_by_its_bare_name_finds_its_materials)
{
	const ModelDir dir;
	write ("m.obj", kObj);
	write ("lib.mtl", "newmtl m\nmap_Kd t.ppm\n");
	write ("t.ppm", kImage);
	for (const std::string& name : { std::string ("m.obj"), std::string ("./m.obj"), fs::absolute ("m.obj").string () })
	{
		SCOPED_TRACE (name);
		const Loaded l = load (name);
		EXPECT_TRUE (l.ok);
		EXPECT_TRUE (l.textured);
		EXPECT_EQ (l.messages, "");
	}
}

TEST (TEST_cgmesh_io_companions, a_missing_mtllib_or_map_is_reported)
{
	const ModelDir dir;
	write ("m.obj", kObj);
	Loaded l = load ("m.obj");
	EXPECT_TRUE (l.ok);
	EXPECT_TRUE (says (l, "mtllib introuvable : lib.mtl")) << l.messages;

	write ("lib.mtl", "newmtl m\nmap_Kd absente.ppm\n");
	l = load ("m.obj");
	EXPECT_TRUE (l.ok);
	EXPECT_FALSE (says (l, "mtllib"));
	EXPECT_TRUE (says (l, "absente.ppm")) << l.messages;
}

TEST (TEST_cgmesh_io_companions, an_image_extension_is_read_whatever_its_case)
{
	const ModelDir dir;
	write ("m.obj", kObj);
	write ("lib.mtl", "newmtl m\nmap_Kd T.PPM\n");
	write ("T.PPM", kImage);
	EXPECT_TRUE (load ("m.obj").textured);
}

TEST (TEST_cgmesh_io_companions, a_glb_is_recognised_by_its_signature)
{
	const ModelDir dir;
	write ("m.obj", kObj);
	VMeshes scene;
	ASSERT_TRUE (VMeshesIO::load (scene, "m.obj"));
	ASSERT_TRUE (VMeshesIO::save (scene, "m.glb"));
	for (const char* name : { "M2.GLB", "m3.Glb", "m4.gltf" })
	{
		SCOPED_TRACE (name);
		fs::copy_file ("m.glb", name);
		EXPECT_TRUE (load (name).ok);
	}
	write ("vide.glb", "");
	const Loaded l = load ("vide.glb");
	EXPECT_FALSE (l.ok);
	EXPECT_TRUE (says (l, "import_gltf: ")) << l.messages;
}

TEST (TEST_cgmesh_io_companions, a_gltf_reports_what_it_reads_outside_its_directory)
{
	const ModelDir dir;
	write ("t.bin", triangleBytes ());
	write ("t.ppm", kImage);
	write ("../dehors.ppm", kImage);
	write ("m.gltf", gltf ("t.bin", "t.ppm"));
	Loaded l = load ("m.gltf");
	EXPECT_TRUE (l.ok && l.textured) << l.messages;
	EXPECT_EQ (l.messages, "");

	write ("n.gltf", gltf ("t.bin", "../dehors.ppm"));
	l = load ("n.gltf");
	EXPECT_TRUE (l.ok && l.textured) << l.messages;
	EXPECT_TRUE (says (l, kOutside) && says (l, "dehors.ppm")) << l.messages;

	// Un `..` qui revient dans le repertoire n'en sort pas.
	write ("o.gltf", gltf ("t.bin", "../modele/t.ppm"));
	l = load ("o.gltf");
	EXPECT_TRUE (l.ok && l.textured) << l.messages;
	EXPECT_EQ (l.messages, "");
}

TEST (TEST_cgmesh_io_companions, an_fbx_reports_what_it_reads_outside_its_directory)
{
	const ModelDir dir;
	write ("t.ppm", kImage);
	write ("../dehors.ppm", kImage);
	const std::string outside = fs::absolute ("../dehors.ppm").lexically_normal ().generic_string ();

	write ("m.fbx", fbx (outside, "absente.ppm"));
	Loaded l = load ("m.fbx");
	EXPECT_TRUE (l.ok && l.textured) << l.messages;
	EXPECT_TRUE (says (l, kOutside) && says (l, "dehors.ppm")) << l.messages;

	// Chemins absents : le nom nu a cote du modele, donne lui-meme par son nom nu.
	write ("n.fbx", fbx ("Z:/absent/t.ppm", "absent/t.ppm"));
	l = load ("n.fbx");
	EXPECT_TRUE (l.ok && l.textured) << l.messages;
	EXPECT_EQ (l.messages, "");
}

TEST (TEST_cgmesh_io_companions, the_glb_scale_must_fit_in_a_float)
{
	const ModelDir dir;
	write ("m.obj", kObj);
	VMeshes scene;
	ASSERT_TRUE (VMeshesIO::load (scene, "m.obj"));
	for (const double scale : { 0.0, -1.0, 1e-300, 1e-36, 1e42, 1e300, HUGE_VAL, std::nan ("") })
	{
		SCOPED_TRACE (scale);
		ExportReport report;
		EXPECT_FALSE (VMeshesIO::export_glb (scene, "s.glb", scale, &report));
		EXPECT_NE (report.error.find ("facteur d'echelle"), std::string::npos) << report.error;
		EXPECT_FALSE (fs::exists ("s.glb"));
	}
	for (const double scale : { 1e-34, 1.0, 1e40 })
		EXPECT_TRUE (VMeshesIO::export_glb (scene, "s.glb", scale)) << scale;
}
