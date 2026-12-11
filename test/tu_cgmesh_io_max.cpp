#include <gtest/gtest.h>

#include <cstdio>
#include <fstream>
#include <map>
#include <string>
#include <utility>

#include "../src/cgmesh/vmeshes.h"
#include "../src/cgmesh/vmeshes_io.h"
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/material.h"

// ===========================================================================
//  Import 3ds Max (.max) PARTIEL -- src/cgmesh/mesh_io_max.cpp
// ===========================================================================
//
//   * test/data/max/pyramid.max : SYNTHETIQUE, genere par
//     test/data/max/make_synthetic_max.py (aucun logiciel Autodesk). Couvre le
//     conteneur OLE2 v3 (secteurs 512, mini-flux + FAT), un polygone a
//     diagonale explicite, les drapeaux de face, le materiau Standard et un
//     noeud d'une classe non geree (ignore).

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

// Chaque arete partagee par exactement deux triangles, en sens opposes.
bool isClosedOriented (Mesh& m)
{
	std::map<std::pair<int, int>, int> directed;
	for (unsigned int f = 0; f < m.GetNFaces (); f++)
		for (int k = 0; k < 3; k++)
			++directed[{ m.GetFaceVertex (f, k), m.GetFaceVertex (f, (k + 1) % 3) }];
	for (const auto& e : directed)
	{
		if (e.second != 1)
			return false;
		const auto twin = directed.find ({ e.first.second, e.first.first });
		if (twin == directed.end () || twin->second != 1)
			return false;
	}
	return true;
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

TEST (TEST_cgmesh_io_max, synthetic_pyramid)
{
	VMeshes vm;
	ASSERT_TRUE (VMeshesIO::load (vm, "./test/data/max/pyramid.max"));
	ASSERT_EQ (vm.GetNMeshes (), 1u) << "le noeud \"Ball\" (Sphere, classe non geree) doit etre ignore";

	Mesh& m = *vm.GetMeshes ()[0];
	EXPECT_EQ (m.GetName (), "Pyramid");
	EXPECT_EQ (m.GetNVertices (), 5u);
	EXPECT_EQ (m.GetNFaces (), 6u) << "base quadrangulaire en 2 triangles + 4 faces laterales";
	EXPECT_TRUE (isClosedOriented (m)) << "diagonale de la base mal appliquee ou orientation perdue";
	EXPECT_NEAR (signedVolume (m), 2000.0, 1e-3) << "20 x 20 x 15 / 3, faces vers l'exterieur";

	float lo[3], hi[3];
	bbox (m, lo, hi);
	EXPECT_FLOAT_EQ (lo[0], -10.f); EXPECT_FLOAT_EQ (hi[0], 10.f);
	EXPECT_FLOAT_EQ (lo[2], 0.f);   EXPECT_FLOAT_EQ (hi[2], 15.f);

	ASSERT_EQ (m.GetNMaterials (), 1u);
	auto* mat = dynamic_cast<MaterialColorExt*> (m.GetMaterial (0));
	ASSERT_NE (mat, nullptr);
	EXPECT_EQ (mat->GetName (), "Stone");
	const float* d = mat->GetDiffuse ();
	EXPECT_FLOAT_EQ (d[0], 0.25f);
	EXPECT_FLOAT_EQ (d[1], 0.5f);
	EXPECT_FLOAT_EQ (d[2], 0.75f);
	for (unsigned int f = 0; f < m.GetNFaces (); f++)
		EXPECT_EQ (m.FaceAt (f)->GetMaterialId (), 0);
}

TEST (TEST_cgmesh_io_max, mesh_load_single_mesh)
{
	Mesh m;
	ASSERT_EQ (m.load ("./test/data/max/pyramid.max"), 0);
	EXPECT_EQ (m.GetNVertices (), 5u);
	EXPECT_EQ (m.GetNFaces (), 6u);
	EXPECT_NEAR (signedVolume (m), 2000.0, 1e-3);
	EXPECT_EQ (m.GetNMaterials (), 1u);
}

TEST (TEST_cgmesh_io_max, missing_file_fails)
{
	VMeshes vm;
	EXPECT_FALSE (VMeshesIO::load (vm, "./test/data/max/__does_not_exist__.max"));
	EXPECT_EQ (vm.GetNMeshes (), 0u);
}

TEST (TEST_cgmesh_io_max, non_max_content_fails)
{
	VMeshes vm;
	EXPECT_FALSE (VMeshesIO::load (vm, "./test/data/max/not_a_max.max"));
	EXPECT_EQ (vm.GetNMeshes (), 0u);
	Mesh m;
	EXPECT_NE (m.load ("./test/data/max/not_a_max.max"), 0);
}

// Fichier tronque : chaque prefixe de pyramid.max doit etre refuse ou lu, sans
// jamais lire hors des bornes (le lecteur traite un format non documente).
TEST (TEST_cgmesh_io_max, truncated_files_do_not_crash)
{
	std::ifstream in ("./test/data/max/pyramid.max", std::ios::binary);
	ASSERT_TRUE (in);
	const std::string bytes ((std::istreambuf_iterator<char> (in)), std::istreambuf_iterator<char> ());
	const std::string tmp = "./test/data/max/__truncated__.max";
	for (size_t n = 0; n < bytes.size (); n += 97)
	{
		{
			std::ofstream out (tmp, std::ios::binary | std::ios::trunc);
			out.write (bytes.data (), (std::streamsize)n);
		}
		VMeshes vm;
		VMeshesIO::load (vm, tmp.c_str ());
	}
	std::remove (tmp.c_str ());
}
