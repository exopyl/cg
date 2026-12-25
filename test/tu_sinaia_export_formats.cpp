//
// Formats d'enregistrement et compte rendu d'export de sinaia
// (sinaia/ExportFormats.h, sans wxWidgets).
//
#include <gtest/gtest.h>

#include <filesystem>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "../sinaia/CallAndWait.h"
#include "../sinaia/ExportFormats.h"
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/vmeshes.h"
#include "../src/cgmesh/vmeshes_io.h"

using Kind = ExportIssue::Kind;

TEST (SinaiaExportFormats, WildcardFollowsTheCatalogue)
{
	EXPECT_EQ (sinaia::BuildSaveWildcardText (),
	           "Wavefront OBJ (*.obj)|*.obj|Binary STL (*.stl)|*.stl|glTF binary (*.glb)|*.glb");
	EXPECT_EQ (sinaia::ExportExtensionOfFilter (0), "obj");
	EXPECT_EQ (sinaia::ExportExtensionOfFilter (2), "glb");
	EXPECT_EQ (sinaia::ExportExtensionOfFilter (-1), "");
	EXPECT_EQ (sinaia::ExportExtensionOfFilter (3), "");
}

TEST (SinaiaExportFormats, ExtensionIsCaseInsensitive)
{
	EXPECT_TRUE (sinaia::IsExportExtension ("glb"));
	EXPECT_TRUE (sinaia::IsExportExtension ("GLB"));
	EXPECT_TRUE (sinaia::IsExportExtension ("Obj"));
	EXPECT_FALSE (sinaia::IsExportExtension ("gltf"));
	EXPECT_FALSE (sinaia::IsExportExtension (""));
}

TEST (SinaiaExportFormats, RefusalNamesEveryFormat)
{
	EXPECT_EQ (sinaia::UnsupportedExportText ("xyz"), "unsupported format \".xyz\": use .obj, .stl or .glb");
	EXPECT_EQ (sinaia::UnsupportedExportText (""), "missing file extension: use .obj, .stl or .glb");
}

// Un format propose est un format que VMeshesIO::save ecrit et que load relit.
TEST (SinaiaExportFormats, EveryOfferedFormatIsWrittenAndReadBack)
{
	namespace fs = std::filesystem;
	const std::string dir = "./tu_sinaia_export_formats";
	fs::remove_all (dir);
	fs::create_directory (dir);
	VMeshes vm;
	Mesh* m = new Mesh (3, 1);
	m->SetVertex (1, 1.f, 0.f, 0.f);
	m->SetVertex (2, 0.f, 1.f, 0.f);
	m->FaceAt (0)->SetTriangle (0, 1, 2);
	vm.AddMesh (m);
	for (const sinaia::ExportFormat& f : sinaia::ExportFormats ())
	{
		SCOPED_TRACE (f.ext);
		const std::string path = dir + "/x." + f.ext;
		ExportReport report;
		EXPECT_TRUE (VMeshesIO::save (vm, path.c_str (), &report)) << report.error;
		VMeshes back;
		ASSERT_TRUE (VMeshesIO::load (back, path.c_str ()));
		EXPECT_EQ (back.GetNFaces (), 1u);
	}
	fs::remove_all (dir);
}

TEST (SinaiaExportFormats, LossesAreGroupedByKindBeyondALimit)
{
	ExportReport report;
	EXPECT_TRUE (sinaia::ExportLossLines (report).empty ());
	for (int i = 0; i < 4; ++i)
		report.issues.push_back ({ Kind::texture_omitted, "", "", "texture " + std::to_string (i) });
	report.issues.push_back ({ Kind::approximated, "", "", "specular" });
	EXPECT_EQ (sinaia::ExportLossLines (report, 2),
	           (std::vector<std::string> { "texture 0", "texture 1", "... 2 more (texture_omitted)", "specular" }));
	// La quatrieme seule en trop s'ecrit.
	EXPECT_EQ (sinaia::ExportLossLines (report, 3),
	           (std::vector<std::string> { "texture 0", "texture 1", "texture 2", "texture 3", "specular" }));
}

TEST (SinaiaExportFormats, AtMostOneOverwriteQuestion)
{
	using Q = sinaia::OverwriteQuestion;
	// Arguments : fichier present, deja demande par le dialogue, ecrit un .mtl, .mtl present.
	EXPECT_EQ (sinaia::OverwriteToConfirm (false, true, true, false), Q::None);
	EXPECT_EQ (sinaia::OverwriteToConfirm (true, true, true, true), Q::None);
	EXPECT_EQ (sinaia::OverwriteToConfirm (true, false, true, true), Q::Target);
	EXPECT_EQ (sinaia::OverwriteToConfirm (false, true, true, true), Q::Companion);
	EXPECT_EQ (sinaia::OverwriteToConfirm (false, false, true, true), Q::Companion);
	// STL, GLB, ou modele sans materiau : le .mtl voisin n'est pas touche.
	EXPECT_EQ (sinaia::OverwriteToConfirm (false, true, false, true), Q::None);
}

TEST (SinaiaCallAndWait, ResultAndExceptionReachTheCaller)
{
	std::thread worker;
	const auto post = [&worker] (auto task) { worker = std::thread (task); };
	EXPECT_EQ (sinaia::CallAndWait (post, [] { return 7; }), 7);
	worker.join ();
	bool ran = false;
	sinaia::CallAndWait (post, [&ran] { ran = true; });
	worker.join ();
	EXPECT_TRUE (ran);
	EXPECT_THROW (sinaia::CallAndWait (post, [] () -> int { throw std::runtime_error ("x"); }), std::runtime_error);
	worker.join ();
	EXPECT_THROW (sinaia::CallAndWait (post, [] { throw std::runtime_error ("x"); }), std::runtime_error);
	worker.join ();
}
