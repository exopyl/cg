// ===========================================================================
//  Noms de fichier non ASCII, en UTF-8
// ===========================================================================
//
// Sous Windows, fopen et std::filesystem::path lisent la page de code du processus.
// sinaia la met a UTF-8 par son manifeste ; ici, une locale UTF-8 restauree a la fin
// du test produit la meme conversion.

#include <gtest/gtest.h>

#include <clocale>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

#include "../src/cgmesh/export_report.h"
#include "../src/cgmesh/io_path_guard.h"
#include "../src/cgmesh/material.h"
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/vmeshes.h"
#include "../src/cgmesh/vmeshes_io.h"

namespace fs = std::filesystem;

namespace {

class Utf8Names
{
public:
	Utf8Names () : m_before (std::setlocale (LC_CTYPE, nullptr))
	{
#ifdef _WIN32
		m_set = std::setlocale (LC_CTYPE, ".UTF8") != nullptr;
#endif
	}
	~Utf8Names () { std::setlocale (LC_CTYPE, m_before.c_str ()); }
	// Hors de Windows, les noms sont des octets : aucune locale n'est necessaire.
	bool ok () const { return m_set; }

private:
	std::string m_before;
	bool m_set = true;
};

struct TestDir
{
	const std::string path = std::string ("./tu_io_paths_") + ::testing::UnitTest::GetInstance ()->current_test_info ()->name ();
	TestDir () { fs::remove_all (path); fs::create_directory (path); }
	~TestDir () { std::error_code ignored; fs::remove_all (path, ignored); }

	// `name` est en UTF-8 ; u8path ne depend d'aucune page de code.
	fs::path file (const std::string& name) const { return fs::path (path) / fs::u8path (name); }
	std::string utf8 (const std::string& name) const { return path + "/" + name; }
};

std::string textOf (const fs::path& path)
{
	std::ifstream f (path, std::ios::binary);
	return std::string (std::istreambuf_iterator<char> (f), std::istreambuf_iterator<char> ());
}

const char* const kImage = "P3\n1 1\n255\n10 20 30\n";

// « ete », accentue, et « temple » en japonais : hors de la page 1252.
const std::string kNames[] = { "\xC3\xA9t\xC3\xA9", "\xE5\xAF\xBA\xE9\x99\xA2" };

Mesh* texturedTriangle (const std::string& image, const std::string& dir)
{
	Mesh* m = new Mesh ();
	m->Init (3, 1);
	m->SetVertex (1, 1.f, 0.f, 0.f);
	m->SetVertex (2, 0.f, 1.f, 0.f);
	m->SetFace (0, 0, 1, 2);
	m->SetTextureCoordinates (std::vector<float> { 0.f, 0.f, 1.f, 0.f, 0.f, 1.f }, 3);
	for (unsigned int c = 0; c < 3; ++c)
		m->FaceAt (0)->SetTexCoord (c, c);
	m->FaceAt (0)->SetUsesTextureCoordinates (true);
	auto* mat = new MaterialTexture (image.c_str (), dir.c_str ());
	mat->SetName ("wall");
	m->FaceAt (0)->SetMaterialId (m->Material_Add (mat));
	return m;
}

const MaterialTexture* textureOf (VMeshes& vm)
{
	Mesh* m = vm.GetNMeshes () == 1 ? vm.GetMeshes ()[0] : nullptr;
	return m && m->GetNMaterials () > 0 ? dynamic_cast<const MaterialTexture*> (m->GetMaterial (0)) : nullptr;
}

} // namespace

TEST (TEST_cgmesh_io_paths, every_format_is_written_and_read_under_a_utf8_name)
{
	const TestDir dir;
	for (const std::string& name : kNames)
		for (const char* ext : { ".obj", ".stl", ".glb" })
		{
			SCOPED_TRACE (name + ext);
			const std::string path = dir.utf8 (name + ext);
			ExportReport report;
			VMeshes back;
			{
				const Utf8Names locale;
				ASSERT_TRUE (locale.ok ());
				VMeshes vm;
				vm.AddMesh (texturedTriangle ("absente.ppm", dir.path));
				EXPECT_TRUE (VMeshesIO::save (vm, path.c_str (), &report)) << report.error;
				EXPECT_TRUE (VMeshesIO::load (back, path.c_str ()));
			}
			EXPECT_TRUE (fs::exists (dir.file (name + ext)));
			EXPECT_EQ (back.GetNFaces (), 1u);
		}
}

TEST (TEST_cgmesh_io_paths, an_obj_finds_its_companions_under_utf8_names)
{
	for (const std::string& name : kNames)
	{
		SCOPED_TRACE (name);
		const TestDir dir;
		std::ofstream (dir.file (name + ".ppm"), std::ios::binary) << kImage;
		VMeshes back;
		{
			const Utf8Names locale;
			ASSERT_TRUE (locale.ok ());
			VMeshes vm;
			vm.AddMesh (texturedTriangle (name + ".ppm", dir.path));
			ASSERT_TRUE (VMeshesIO::save (vm, dir.utf8 (name + ".obj").c_str ()));
			ASSERT_TRUE (VMeshesIO::load (back, dir.utf8 (name + ".obj").c_str ()));
		}
		EXPECT_NE (textOf (dir.file (name + ".obj")).find ("mtllib " + name + ".mtl"), std::string::npos);
		EXPECT_NE (textOf (dir.file (name + ".mtl")).find ("map_Kd " + name + ".ppm"), std::string::npos);
		const MaterialTexture* texture = textureOf (back);
		ASSERT_NE (texture, nullptr);
		EXPECT_NE (texture->GetImage (), nullptr);
		EXPECT_EQ (texture->GetFilename (), name + ".ppm");
	}
}

#ifdef _WIN32
// Un OBJ ancien nomme ses compagnons en Windows-1252. Les deux derniers noms ont un
// caractere que Latin-1 n'a pas : œ, puis l'apostrophe typographique.
TEST (TEST_cgmesh_io_paths, cp1252_companion_names_are_found_under_a_utf8_code_page)
{
	const std::string names[][2] = {
		{ "\xE9t\xE9", "\xC3\xA9t\xC3\xA9" },
		{ "\x9Cuvre", "\xC5\x93uvre" },
		{ "l\x92" "arc", "l\xE2\x80\x99" "arc" } };
	for (const auto& [cp1252, utf8] : names)
	{
		SCOPED_TRACE (utf8);
		const TestDir dir;
		std::ofstream (dir.file (utf8 + ".ppm"), std::ios::binary) << kImage;
		std::ofstream (dir.file (utf8 + ".mtl"), std::ios::binary) << "newmtl wall\nKd 1 1 1\nmap_Kd " << cp1252 << ".ppm\n";
		std::ofstream (dir.file ("x.obj"), std::ios::binary) << "mtllib " << cp1252
			<< ".mtl\nv 0 0 0\nv 1 0 0\nv 0 1 0\nvt 0 0\nvt 1 0\nvt 0 1\nusemtl wall\nf 1/1 2/2 3/3\n";
		const Utf8Names locale;
		ASSERT_TRUE (locale.ok ());
		VMeshes vm;
		ASSERT_TRUE (VMeshesIO::load (vm, dir.utf8 ("x.obj").c_str ()));
		const MaterialTexture* texture = textureOf (vm);
		ASSERT_NE (texture, nullptr);
		EXPECT_NE (texture->GetImage (), nullptr);
		EXPECT_EQ (texture->GetFilename (), utf8 + ".ppm");
		EXPECT_FALSE (io_guard::isContainedRelativePath ("../" + cp1252));
		EXPECT_TRUE (io_guard::isContainedRelativePath (cp1252));
	}
}
#endif

TEST (TEST_cgmesh_io_paths, a_usable_name_is_left_alone)
{
	const Utf8Names locale;
	ASSERT_TRUE (locale.ok ());
	for (const std::string& name : { std::string (), std::string ("a b.png"), kNames[0], kNames[1] })
		EXPECT_EQ (io_guard::pathName (name), name);
}

TEST (TEST_cgmesh_io_paths, text_that_is_not_utf8_is_read_as_windows_1252)
{
	EXPECT_EQ (io_guard::utf8Text ("\xE9 \x9C \x92 \x80 \x9F"),
	           "\xC3\xA9 \xC5\x93 \xE2\x80\x99 \xE2\x82\xAC \xC5\xB8");
	// Les cinq octets sans caractere gardent leur valeur.
	EXPECT_EQ (io_guard::utf8Text ("\x81\x8D\x8F\x90\x9D"), "\xC2\x81\xC2\x8D\xC2\x8F\xC2\x90\xC2\x9D");
	EXPECT_EQ (io_guard::utf8Text (kNames[1]), kNames[1]);
}

TEST (TEST_cgmesh_io_paths, utf8_validity)
{
	for (const char* good : { "", "abc", "\xC2\x80", "\xE0\xA0\x80", "\xED\x9F\xBF", "\xF0\x90\x80\x80", "\xF4\x8F\xBF\xBF" })
		EXPECT_TRUE (io_guard::isUtf8 (good)) << good;
	// Suite isolee, tronquee, surlongue, substitut, au-dela de U+10FFFF.
	for (const char* bad : { "\x80", "\xC3", "\xC3" "a", "\xC1\xBF", "\xE0\x9F\xBF", "\xE5\xAF", "\xED\xA0\x80",
	                         "\xF0\x8F\xBF\xBF", "\xF4\x90\x80\x80", "\xF5\x80\x80\x80", "\xFF" })
		EXPECT_FALSE (io_guard::isUtf8 (bad)) << bad;
}

TEST (TEST_cgmesh_io_paths, a_long_name_is_cut_between_characters)
{
	for (const std::string& c : { std::string ("\xC3\xA9"), std::string ("\xE5\xAF\xBA"), std::string ("\xF0\x9F\x8F\x9B") })
		for (size_t shift = 0; shift < 4; ++shift)
		{
			SCOPED_TRACE (c + std::to_string (shift));
			std::string name (shift, 'a');
			while (name.size () < 300)
				name += c;
			const std::string cut = io_guard::forLog (name);
			EXPECT_TRUE (io_guard::isUtf8 (cut));
			EXPECT_EQ (cut, name.substr (0, shift + (260 - shift) / c.size () * c.size ()) + "...");
		}
}
