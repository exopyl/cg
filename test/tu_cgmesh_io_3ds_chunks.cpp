//
// Import 3DS : blocs ignores et faces ecartees, sur des fichiers synthetiques.
//
#include <gtest/gtest.h>

#include <cstdio>
#include <string>

#include "synthetic_3ds.h"
#include "../src/cgmesh/io_path_guard.h"
#include "../src/cgmesh/vmeshes.h"
#include "../src/cgmesh/vmeshes_io.h"

using namespace synthetic_3ds;

namespace {

bool LoadContent (VMeshes& meshes, const std::string& content)
{
	const std::string path = "tu_3ds_chunks.3ds";
	const bool loaded = WriteFile (path, content) && VMeshesIO::load (meshes, path.c_str ());
	std::remove (path.c_str ());
	return loaded;
}

const std::string kTriangle = Vertices ({ 0, 0, 0, 1, 0, 0, 0, 1, 0 });

} // namespace

// Le bloc MESH_COLOR (0x4165, un index de couleur sur deux octets) est ignore ; la
// lecture reprend exactement au bloc suivant, celui des faces.
TEST (TEST_cgmesh_io_3ds_chunks, the_mesh_color_chunk_is_skipped_whole)
{
	const std::string meshColor = Chunk (0x4165, Raw<std::uint16_t> (0x0102));
	const std::string faces = Faces ({ 0, 1, 2 }, "");

	VMeshes meshes;
	ASSERT_TRUE (LoadContent (meshes, Object ("colored", kTriangle + meshColor + faces)
	                                  + Object ("next", kTriangle + faces)));
	ASSERT_EQ (meshes.GetNMeshes (), 2u);
	EXPECT_EQ (meshes.GetMeshes ()[0]->GetNFaces (), 1u);
	EXPECT_EQ (meshes.GetMeshes ()[1]->GetName (), "next");
	EXPECT_EQ (meshes.GetMeshes ()[1]->GetNFaces (), 1u);
}

// La premiere face designe un sommet absent : elle est ecartee. Les suivantes gardent
// leurs sommets, leurs UV et le materiau que le fichier leur donne par leur rang.
TEST (TEST_cgmesh_io_3ds_chunks, a_discarded_face_does_not_shift_the_attributes_of_the_others)
{
	const std::string quad = Vertices ({ 0, 0, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0 });
	const std::string uv = TexCoords ({ 0, 0, 0.25f, 0, 0.5f, 1, 0.75f, 1 });
	const std::string faces = Faces ({ 0, 1, 99, 0, 1, 2, 0, 2, 3 },
	                                 MaterialGroup ("red", { 0, 1 }) + MaterialGroup ("blue", { 2 }));

	VMeshes meshes;
	ASSERT_TRUE (LoadContent (meshes, MaterialEntry ("red", 200, 0, 0) + MaterialEntry ("blue", 0, 0, 200)
	                                  + Object ("quad", quad + uv + faces)));
	ASSERT_EQ (meshes.GetNMeshes (), 1u);
	Mesh& mesh = *meshes.GetMeshes ()[0];
	ASSERT_EQ (mesh.GetNFaces (), 2u);

	const int vertices[2][3] = { { 0, 1, 2 }, { 0, 2, 3 } };
	const char* const materials[2] = { "red", "blue" };
	for (unsigned int f = 0; f < 2; ++f)
	{
		const auto face = mesh.FaceAt (f);
		EXPECT_TRUE (face->UsesTextureCoordinates ()) << "face " << f;
		for (unsigned int i = 0; i < 3; ++i)
		{
			EXPECT_EQ (face->GetVertex (i), vertices[f][i]) << "face " << f;
			EXPECT_EQ (face->GetTexCoordIndex (i), vertices[f][i]) << "face " << f;
			EXPECT_FLOAT_EQ (mesh.GetTextureCoordinates ()[2 * vertices[f][i]], 0.25f * vertices[f][i]);
		}
		const int id = face->GetMaterialId ();
		ASSERT_GE (id, 0);
		ASSERT_LT ((unsigned int) id, mesh.GetNMaterials ());
		EXPECT_EQ (mesh.GetMaterial (id)->GetName (), materials[f]) << "face " << f;
	}
}

// Le lecteur garde les noms tels quels : le nom relie un objet a son noeud d'animation,
// et un groupe de faces a son materiau. utf8Text les rend affichables.
TEST (TEST_cgmesh_io_3ds_chunks, a_windows_1252_name_keeps_its_bytes_and_its_material)
{
	VMeshes meshes;
	ASSERT_TRUE (LoadContent (meshes, MaterialEntry ("m\xE9tal", 200, 0, 0)
	                                  + Object ("r\xE9" "f", kTriangle + Faces ({ 0, 1, 2 }, MaterialGroup ("m\xE9tal", { 0 })))));
	ASSERT_EQ (meshes.GetNMeshes (), 1u);
	Mesh& mesh = *meshes.GetMeshes ()[0];
	EXPECT_EQ (mesh.GetName (), "r\xE9" "f");
	EXPECT_EQ (io_guard::utf8Text (mesh.GetName ()), "r\xC3\xA9" "f");
	ASSERT_EQ (mesh.GetNMaterials (), 1u);
	EXPECT_EQ (mesh.FaceAt (0)->GetMaterialId (), 0);
	EXPECT_EQ (io_guard::utf8Text (mesh.GetMaterial (0)->GetName ()), "m\xC3\xA9tal");
}
