// ===========================================================================
//  Ecriture par remplacement : un echec laisse les fichiers deja presents
// ===========================================================================

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "../src/cgmesh/export_report.h"
#include "../src/cgmesh/material.h"
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/mesh_io.h"
#include "../src/cgmesh/part_file.h"
#include "../src/cgmesh/vmeshes.h"
#include "../src/cgmesh/vmeshes_io.h"

namespace fs = std::filesystem;

namespace {

struct TestDir
{
	const std::string path = std::string ("./tu_io_replace_") + ::testing::UnitTest::GetInstance ()->current_test_info ()->name ();
	TestDir () { fs::remove_all (path); fs::create_directory (path); }
	~TestDir () { std::error_code ignored; fs::remove_all (path, ignored); }

	std::string file (const std::string& name) const { return path + "/" + name; }
	std::string old (const std::string& name) const
	{
		std::ofstream (file (name), std::ios::binary) << "avant";
		return file (name);
	}
	size_t entries () const { return (size_t)std::distance (fs::directory_iterator (path), fs::directory_iterator ()); }
};

std::string bytesOf (const std::string& path)
{
	std::ifstream f (path, std::ios::binary);
	return std::string (std::istreambuf_iterator<char> (f), std::istreambuf_iterator<char> ());
}

void fill (Mesh& m)
{
	m.Init (3, 1);
	m.SetVertex (1, 1.f, 0.f, 0.f);
	m.SetVertex (2, 0.f, 1.f, 0.f);
	m.SetFace (0, 0, 1, 2);
	auto* red = new MaterialColor (255, 0, 0);
	red->SetName ("red");
	m.FaceAt (0)->SetMaterialId (m.Material_Add (red));
}

struct Scene
{
	VMeshes vm;
	Scene () { Mesh* m = new Mesh (); fill (*m); vm.AddMesh (m); }
};

} // namespace

TEST (TEST_cgmesh_io_replace, a_destination_that_cannot_be_opened_keeps_every_file)
{
	// La destination est un repertoire : refusee quels que soient les droits du compte.
	for (const std::string blocked : { "x.stl", "x.obj", "x.mtl" })
	{
		SCOPED_TRACE (blocked);
		const TestDir dir;
		fs::create_directory (dir.file (blocked));
		const std::string other = dir.old (blocked == "x.mtl" ? "x.obj" : "x.mtl");
		Scene s;
		ExportReport report;
		EXPECT_FALSE (VMeshesIO::save (s.vm, dir.file (blocked == "x.stl" ? "x.stl" : "x.obj").c_str (), &report));
		EXPECT_EQ (report.error.find ("ecriture impossible : " + dir.file (blocked) + " : "), 0u) << report.error;
		EXPECT_TRUE (report.issues.empty ());
		EXPECT_EQ (bytesOf (other), "avant");
		EXPECT_EQ (dir.entries (), 2u);
	}
}

TEST (TEST_cgmesh_io_replace, the_single_mesh_writers_replace_too)
{
	const TestDir dir;
	Mesh m;
	fill (m);
	fs::create_directory (dir.file ("d.stl"));
	EXPECT_NE (MeshIO::export_stl_binary (m, dir.file ("d.stl").c_str ()), 0);
	EXPECT_NE (MeshIO::save (m, dir.file ("d.stl").c_str ()), 0);
	EXPECT_EQ (dir.entries (), 1u);
	EXPECT_EQ (MeshIO::export_stl_binary (m, dir.old ("b.stl").c_str ()), 0);
	EXPECT_EQ (bytesOf (dir.file ("b.stl")).size (), 134u);
	EXPECT_EQ (MeshIO::save (m, dir.old ("a.stl").c_str ()), 0);
	EXPECT_EQ (bytesOf (dir.file ("a.stl")).substr (0, 7), "solid a");
	EXPECT_EQ (dir.entries (), 3u);
}

TEST (TEST_cgmesh_io_replace, a_success_replaces_and_leaves_no_temporary_file)
{
	const TestDir dir;
	for (const char* name : { "x.obj", "x.mtl", "x.stl" })
		dir.old (name);
	const std::string mine = dir.old ("x.obj.0.part");
	Scene s;
	EXPECT_TRUE (VMeshesIO::save (s.vm, dir.file ("x.obj").c_str ()));
	EXPECT_TRUE (VMeshesIO::save (s.vm, dir.file ("x.stl").c_str ()));
	EXPECT_EQ (bytesOf (dir.file ("x.obj")).substr (0, 1), "#");
	EXPECT_NE (bytesOf (dir.file ("x.mtl")).find ("newmtl red"), std::string::npos);
	EXPECT_EQ (bytesOf (dir.file ("x.stl")).size (), 134u);
	EXPECT_EQ (bytesOf (mine), "avant");
	EXPECT_EQ (dir.entries (), 4u);
}

#ifdef _WIN32
// Un verrou de region refuse les ecritures, comme un disque plein : seules fflush et
// ferror le disent, l'ecrivain ne controle pas ses fprintf.
TEST (TEST_cgmesh_io_replace, a_refused_write_is_seen_at_close)
{
	const TestDir dir;
	const std::string path = dir.old ("x.stl");
	for (const bool more : { false, true })
	{
		SCOPED_TRACE (more);
		PartFile part (path);
		ASSERT_NE (part.file (), nullptr);
		const HANDLE held = CreateFileA ((path + ".0.part").c_str (), GENERIC_READ | GENERIC_WRITE,
		                                 FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
		ASSERT_NE (held, INVALID_HANDLE_VALUE);
		ASSERT_TRUE (LockFile (held, 0, 0, 0xFFFFFFFF, 0x7FFFFFFF));
		fputs ("contenu", part.file ());
		if (more)
			fflush (part.file ());   // l'erreur precede close
		EXPECT_TRUE (more || !ferror (part.file ()));
		if (!more)
			part.close ();
		CloseHandle (held);
		part.close ();
		part.replace ();
		EXPECT_TRUE (part.why ());
		EXPECT_EQ (part.failureText ().find ("ecriture impossible : " + path + " : "), 0u);
		EXPECT_EQ (bytesOf (path), "avant");
	}
	EXPECT_EQ (dir.entries (), 1u);
}

// Un fichier ouvert ailleurs s'ouvre en ecriture mais ne se remplace pas : le couple
// reste entier, lequel des deux que ce soit.
TEST (TEST_cgmesh_io_replace, a_file_open_elsewhere_keeps_both_files_of_an_obj)
{
	const TestDir dir;
	const std::string obj = dir.old ("x.obj"), mtl = dir.old ("x.mtl");
	Scene s;
	for (const std::string& open : { obj, mtl })
	{
		SCOPED_TRACE (open);
		ExportReport report;
		{
			std::ifstream held (open, std::ios::binary);
			EXPECT_FALSE (VMeshesIO::save (s.vm, obj.c_str (), &report));
		}
		EXPECT_NE (report.error.find (open), std::string::npos) << report.error;
		EXPECT_EQ (bytesOf (obj), "avant");
		EXPECT_EQ (bytesOf (mtl), "avant");
		EXPECT_EQ (dir.entries (), 2u);
	}
	EXPECT_TRUE (VMeshesIO::save (s.vm, obj.c_str ()));
}
#endif
