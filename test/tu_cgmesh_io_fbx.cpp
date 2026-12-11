#include <gtest/gtest.h>

#include <cmath>
#include <cstdio>

#include "../src/cgmesh/vmeshes.h"
#include "../src/cgmesh/vmeshes_io.h"
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/material.h"

// ===========================================================================
//  Import FBX (ufbx)
// ===========================================================================
//
// Fichiers de test repris des donnees de test de ufbx (v0.24.0, data/) :
//
//   * blender_279_default_7400_binary.fbx : scene par defaut de Blender 2.79
//     (FBX binaire 7400). Le cube fait 2 unites Blender = 2 m de cote, centre
//     a l'origine ; Blender est Z-up. Attendu dans le depot (Z-up, mm) :
//     [-1000, 1000]^3, volume 8e9 mm3, materiau « Material » gris 0,8.
//   * maya_cube_7500_ascii.fbx : cube de Maya (FBX ASCII 7500, Y-up, cm).
//     Teste la variante ASCII et la conversion d'axes.
//
// Oracles geometriques (volume signe, boite) : ils valident unite, orientation
// et placement, pas seulement « l'import ne plante pas ».

namespace {

double signedVolume (Mesh& m)
{
	double v = 0.0;
	for (unsigned int f = 0; f < m.GetNFaces (); f++)
	{
		if (m.GetFaceNVertices (f) != 3) continue;
		float p[3][3];
		for (int k = 0; k < 3; k++)
			m.GetVertex ((unsigned int)m.GetFaceVertex (f, k), p[k]);
		v += ((double)p[0][0]*((double)p[1][1]*p[2][2]-(double)p[2][1]*p[1][2])
		    - (double)p[0][1]*((double)p[1][0]*p[2][2]-(double)p[2][0]*p[1][2])
		    + (double)p[0][2]*((double)p[1][0]*p[2][1]-(double)p[2][0]*p[1][1])) / 6.0;
	}
	return v;
}

void bbox (Mesh& m, float lo[3], float hi[3])
{
	lo[0] = lo[1] = lo[2] =  1e30f;
	hi[0] = hi[1] = hi[2] = -1e30f;
	for (unsigned int i = 0; i < m.GetNVertices (); i++)
	{
		float p[3];
		m.GetVertex (i, p);
		for (int k = 0; k < 3; k++)
		{
			if (p[k] < lo[k]) lo[k] = p[k];
			if (p[k] > hi[k]) hi[k] = p[k];
		}
	}
}

}  // namespace

TEST (TEST_cgmesh_io_fbx, blender_default_cube_binary)
{
	VMeshes vm;
	ASSERT_TRUE (VMeshesIO::load (vm, "./test/data/fbx/blender_279_default_7400_binary.fbx"));
	ASSERT_EQ (vm.GetNMeshes (), 1u) << "seul le cube est un maillage (camera et lampe ignorees)";

	Mesh& m = *vm.GetMeshes ()[0];
	// Positions PARTAGEES : 8 sommets, pas 24 -- la topologie du fichier est gardee.
	EXPECT_EQ (m.GetNVertices (), 8u);
	EXPECT_EQ (m.GetNFaces (),   12u);

	// Volume POSITIF : faces orientees vers l'exterieur ; 2 m de cote en mm.
	EXPECT_NEAR (signedVolume (m), 8.0e9, 8.0e9 * 1e-4);

	float lo[3], hi[3];
	bbox (m, lo, hi);
	for (int k = 0; k < 3; k++)
	{
		EXPECT_NEAR (lo[k], -1000.f, 0.1f) << "axe " << k;
		EXPECT_NEAR (hi[k],  1000.f, 0.1f) << "axe " << k;
	}

	ASSERT_GE (m.GetNMaterials (), 1u);
	const Material* mat = m.GetMaterial (0);
	ASSERT_NE (mat, nullptr);
	EXPECT_EQ (mat->GetName (), "Material");
}

TEST (TEST_cgmesh_io_fbx, maya_cube_ascii)
{
	VMeshes vm;
	ASSERT_TRUE (VMeshesIO::load (vm, "./test/data/fbx/maya_cube_7500_ascii.fbx"));
	ASSERT_EQ (vm.GetNMeshes (), 1u);

	Mesh& m = *vm.GetMeshes ()[0];
	EXPECT_EQ (m.GetNVertices (), 8u);
	EXPECT_EQ (m.GetNFaces (),   12u) << "6 quads triangules";

	float lo[3], hi[3];
	bbox (m, lo, hi);
	const double side = hi[0] - lo[0];
	EXPECT_GT (side, 0.0);
	for (int k = 0; k < 3; k++)
		EXPECT_NEAR (hi[k] - lo[k], side, side * 1e-4) << "cube : 3 cotes egaux, axe " << k;
	EXPECT_NEAR (signedVolume (m), side * side * side, side * side * side * 1e-4)
		<< "volume positif = faces vers l'exterieur apres conversion Y-up -> Z-up";
}

TEST (TEST_cgmesh_io_fbx, missing_file_fails)
{
	VMeshes vm;
	EXPECT_FALSE (VMeshesIO::load (vm, "./test/data/fbx/__does_not_exist__.fbx"));
	EXPECT_EQ (vm.GetNMeshes (), 0u);
}

TEST (TEST_cgmesh_io_fbx, non_fbx_content_fails)
{
	// Un OBJ renomme en .fbx : ufbx doit le rejeter sans planter.
	VMeshes vm;
	EXPECT_FALSE (VMeshesIO::load (vm, "./test/data/fbx/not_an_fbx.fbx"));
	EXPECT_EQ (vm.GetNMeshes (), 0u);
}

// Texture DIFFUSE EMBARQUEE (PNG dans le .fbx, aucun fichier a cote) : le
// materiau doit sortir texture, et les faces qui le portent doivent adresser
// leurs UV -- sans quoi la texture serait chargee mais jamais affichee.
TEST (TEST_cgmesh_io_fbx, embedded_diffuse_texture)
{
	VMeshes vm;
	ASSERT_TRUE (VMeshesIO::load (vm, "./test/data/fbx/blender_293_embedded_textures_7400_binary.fbx"));
	ASSERT_GE (vm.GetNMeshes (), 1u);

	bool foundTextured = false;
	for (Mesh* pm : vm.GetMeshes ())
	{
		for (unsigned int i = 0; i < pm->GetNMaterials (); ++i)
		{
			auto* tex = dynamic_cast<MaterialTexture*> (pm->GetMaterial (i));
			if (!tex)
				continue;
			foundTextured = true;
			EXPECT_NE (tex->GetImage (), nullptr) << "PNG embarque decode";

			unsigned int facesWithUV = 0;
			for (unsigned int f = 0; f < pm->GetNFaces (); ++f)
			{
				auto face = pm->FaceAt (f);
				if (face->GetMaterialId () == (int)i && face->UsesTextureCoordinates ())
					++facesWithUV;
			}
			EXPECT_GT (facesWithUV, 0u) << "faces texturees sans UV";
			EXPECT_GT (pm->GetNTextureCoordinates (), 0u);
		}
	}
	EXPECT_TRUE (foundTextured) << "aucun MaterialTexture : la carte diffuse embarquee est perdue";
}

// Chemin UN SEUL MAILLAGE (Mesh::load -> MeshIO::import_fbx) : celui du noeud
// mesh.io.load, donc de maker en WebAssembly. Meme geometrie que par VMeshes.
TEST (TEST_cgmesh_io_fbx, mesh_load_merges_the_scene)
{
	Mesh m;
	ASSERT_EQ (m.load ("./test/data/fbx/blender_279_default_7400_binary.fbx"), 0);
	EXPECT_EQ (m.GetNVertices (), 8u);
	EXPECT_EQ (m.GetNFaces (),   12u);
	EXPECT_NEAR (signedVolume (m), 8.0e9, 8.0e9 * 1e-4);
}

// La fusion garde la texture ET ses UV : Mesh::Append, qui ne transporte pas le
// tableau d'UV du maillage, n'y suffirait pas seul.
TEST (TEST_cgmesh_io_fbx, mesh_load_keeps_embedded_texture_and_uvs)
{
	Mesh m;
	ASSERT_EQ (m.load ("./test/data/fbx/blender_293_embedded_textures_7400_binary.fbx"), 0);
	bool textured = false;
	for (unsigned int i = 0; i < m.GetNMaterials (); ++i)
		if (auto* t = dynamic_cast<MaterialTexture*> (m.GetMaterial (i)))
			textured = textured || t->GetImage () != nullptr;
	EXPECT_TRUE (textured);
	EXPECT_GT (m.GetNTextureCoordinates (), 0u);

	unsigned int facesWithUV = 0;
	for (unsigned int f = 0; f < m.GetNFaces (); ++f)
	{
		auto face = m.FaceAt (f);
		if (!face->UsesTextureCoordinates ())
			continue;
		++facesWithUV;
		for (unsigned int k = 0; k < 3; ++k)
			ASSERT_LT (face->GetTexCoordIndex (k), m.GetNTextureCoordinates ());
	}
	EXPECT_GT (facesWithUV, 0u);
}

TEST (TEST_cgmesh_io_fbx, mesh_load_rejects_non_fbx)
{
	Mesh m;
	EXPECT_NE (m.load ("./test/data/fbx/not_an_fbx.fbx"), 0);
}
