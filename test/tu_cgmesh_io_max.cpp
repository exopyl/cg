#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "../src/cgmesh/vmeshes.h"
#include "../src/cgmesh/vmeshes_io.h"
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/material.h"
#include "../src/cgmesh/material_convert.h"
#include "../src/cgmesh/material_pbr.h"
#include "../src/cgmesh/max_file.h"
#include "../src/cgmesh/max_legacy.h"
#include "../src/cgmesh/max_legacy_edit_mesh.h"
#include "../src/cgmesh/max_legacy_materials.h"
#include "../src/cgmesh/mesh_io.h"
#include "../src/cgmesh/png_encoder.h"

// ===========================================================================
//  Import 3ds Max (.max) PARTIEL -- src/cgmesh/mesh_io_max.cpp
// ===========================================================================
//
//   * test/data/max/pyramid.max : SYNTHETIQUE, genere par
//     test/data/max/make_synthetic_max.py (aucun logiciel Autodesk). Couvre le
//     conteneur OLE2 v3 (secteurs 512, mini-flux + FAT), un polygone a
//     diagonale explicite, les drapeaux de face, le materiau Standard et un
//     noeud d'une classe non geree (ignore) ;
//   * legacy_r1.max et legacy_r2.max, meme script : meme scene dans les deux
//     formats anciens (max_legacy.cpp), avec les textures de maps/ ;
//   * legacy_maps.max : un carre par arbre de cartes (max_legacy_materials.cpp) ;
//   * legacy_relief_r1.max et _r2.max : un carre par cas de relief ;
//   * legacy_relief_limits.max : couleurs et reliefs face aux plafonds ;
//   * legacy_mixed.max : un noeud par cas de Double Sided, Blend et Top/Bottom, et par
//     format d'image ;
//   * legacy_repeated.max et legacy_repeated_edit.max : un maillage repete au-dela du
//     plafond, le second sous un Edit Mesh ;
//   * legacy_edit_mesh.max : un noeud par effet d'un Edit Mesh, avec le maillage attendu,
//     et un par motif de refus.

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

std::string fileBytes (const std::string& path)
{
	std::ifstream in (path, std::ios::binary);
	return std::string ((std::istreambuf_iterator<char> (in)), std::istreambuf_iterator<char> ());
}

const MaterialPbr* pbrNamed (const Mesh& m, const std::string& name)
{
	for (unsigned int i = 0; i < m.GetNMaterials (); ++i)
		if (m.GetMaterial (i)->GetName () == name)
			return dynamic_cast<const MaterialPbr*> (m.GetMaterial (i));
	return nullptr;
}

Mesh* partNamed (VMeshes& vm, const std::string& name)
{
	for (Mesh* m : vm.GetMeshes ())
		if (m->GetName () == name)
			return m;
	return nullptr;
}

void expectBox (Mesh& m, const std::vector<float>& lo, const std::vector<float>& hi)
{
	float l[3], h[3];
	bbox (m, l, h);
	for (int k = 0; k < 3; ++k)
	{
		EXPECT_NEAR (l[k], lo[(size_t)k], 1e-4) << "min, axe " << k;
		EXPECT_NEAR (h[k], hi[(size_t)k], 1e-4) << "max, axe " << k;
	}
}

// UV distinctes des faces du materiau `id`, en millieme.
std::set<std::pair<int, int>> uvsOf (Mesh& m, int id)
{
	std::set<std::pair<int, int>> out;
	const std::vector<float>& uv = m.GetTextureCoordinates ();
	for (unsigned int f = 0; f < m.GetNFaces (); ++f)
		if (m.FaceAt (f)->GetMaterialId () == id && m.FaceAt (f)->UsesTextureCoordinates ())
			for (int k = 0; k < 3; ++k)
			{
				const size_t v = (size_t)m.GetFaceVertex (f, k);
				out.insert ({ (int)std::lround (1000.0 * uv[2 * v]), (int)std::lround (1000.0 * uv[2 * v + 1]) });
			}
	return out;
}

class LegacyMax : public ::testing::TestWithParam<const char*>
{
protected:
	std::string path () const { return std::string ("./test/data/max/") + GetParam (); }
};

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

// ---------------------------------------------------------------------------
//  3ds Max R1 et R2
// ---------------------------------------------------------------------------

// Monde = parent . T . R . S . decalage, calcule a la main pour "Slab" :
//   (x, y, z) -> (z + 80, 9 - x, 30 + 2 y).
// Un quaternion lu sans etre conjugue place le cube ailleurs.
TEST_P (LegacyMax, transforms_are_applied_with_the_file_convention)
{
	VMeshes vm;
	ASSERT_TRUE (VMeshesIO::load (vm, path ().c_str ()));
	ASSERT_EQ (vm.GetNMeshes (), 3u) << "\"Pivot\" (Dummy) ne donne aucun maillage";
	Mesh* slab = partNamed (vm, "Slab");
	Mesh* wall = partNamed (vm, "Wall");
	Mesh* orphan = partNamed (vm, "Orphan");
	ASSERT_TRUE (slab && wall && orphan);
	EXPECT_EQ (slab->GetNFaces (), 12u);

	expectBox (*slab, { 80, 7, 30 }, { 82, 9, 34 });
	expectBox (*wall, { 0, 100, 0 }, { 2, 102, 2 });
	expectBox (*orphan, { -50, 0, 0 }, { -48, 2, 2 });   // son propre parent : lien ignore

	EXPECT_NEAR (signedVolume (*slab), 16.0, 1e-3) << "echelle negative : enroulement a retourner";
	EXPECT_NEAR (signedVolume (*wall), 8.0, 1e-3);

	// Meme boite, mais sommets permutes : le sommet du dessus (z = 2 local) a x = 82.
	for (unsigned int f = 0; f < 12; ++f)
	{
		const bool top = slab->GetMaterial ((unsigned int)slab->FaceAt (f)->GetMaterialId ())->GetName () == "Grille";
		for (int k = 0; k < 3 && top; ++k)
		{
			float p[3];
			slab->GetVertex ((unsigned int)slab->GetFaceVertex (f, k), p);
			EXPECT_NEAR (p[0], 82.f, 1e-4);
		}
	}
}

TEST_P (LegacyMax, smoothing_groups_give_the_vertex_normals)
{
	VMeshes vm;
	ASSERT_TRUE (VMeshesIO::load (vm, path ().c_str ()));
	Mesh* wall = partNamed (vm, "Wall");
	ASSERT_NE (wall, nullptr);
	// "Wall" n'est que deplace : faces locales +X (groupe 1), +Y (groupes 1 et 2),
	// -X (groupe 2), les autres sans groupe.
	const std::vector<float>& normals = wall->GetVertexNormals ();
	ASSERT_EQ (normals.size (), 3u * wall->GetNVertices ());
	int smooth = 0, flat = 0;
	for (unsigned int f = 0; f < wall->GetNFaces (); ++f)
	{
		float p[3][3], n[3];
		for (int k = 0; k < 3; ++k)
			wall->GetVertex ((unsigned int)wall->GetFaceVertex (f, k), p[k]);
		for (int i = 0; i < 3; ++i)
		{
			const int a = (i + 1) % 3, b = (i + 2) % 3;
			n[i] = ((p[1][a] - p[0][a]) * (p[2][b] - p[0][b]) - (p[1][b] - p[0][b]) * (p[2][a] - p[0][a])) / 4.f;
		}
		for (int k = 0; k < 3; ++k)
		{
			const float* v = &normals[3 * (size_t)wall->GetFaceVertex (f, k)];
			EXPECT_NEAR (v[0] * v[0] + v[1] * v[1] + v[2] * v[2], 1.f, 1e-5);
			const float dot = v[0] * n[0] + v[1] * n[1] + v[2] * n[2];
			// Seules les deux aretes verticales y = 102 sont lisses, vues des cotes.
			const bool onSmoothEdge = p[k][1] > 101.f && std::fabs (n[2]) < 0.5f;
			if (onSmoothEdge)
			{
				EXPECT_LT (dot, 0.95f);
				EXPECT_GT (dot, 0.4f);
				++smooth;
			}
			else
			{
				EXPECT_NEAR (dot, 1.f, 1e-5);
				++flat;
			}
		}
	}
	EXPECT_EQ (smooth, 12);
	EXPECT_EQ (flat, 24);
}

TEST_P (LegacyMax, merged_load_shares_materials_and_keeps_textures)
{
	Mesh m;
	ASSERT_EQ (m.load (path ().c_str ()), 0);
	EXPECT_EQ (m.GetNFaces (), 36u);
	ASSERT_EQ (m.GetNMaterials (), 3u) << "un materiau par materiau du fichier, pas par noeud";

	const MaterialPbr* brick = pbrNamed (m, "Brick");
	const MaterialPbr* grille = pbrNamed (m, "Grille");
	const MaterialPbr* lost = pbrNamed (m, "Lost");
	ASSERT_TRUE (brick && grille && lost);

	// Une image seule a 100 % : les octets du fichier, trouves malgre la casse.
	const cgpbr::TextureRef& map = brick->GetMap (cgpbr::MapSlot::base_color);
	ASSERT_TRUE (map.image && map.encoded);
	EXPECT_TRUE (*map.encoded == fileBytes ("./test/data/max/maps/brick.png"));
	EXPECT_EQ (map.image->width (), 4u);
	EXPECT_EQ (brick->GetAlphaMode (), cgpbr::AlphaMode::opaque);
	EXPECT_FLOAT_EQ (brick->GetFactors ().metallic, 0.f);
	EXPECT_NEAR (brick->GetFactors ().roughness, std::pow (2.0 / 18.0, 0.25), 1e-5) << "exposant 2^(10 x 0,4) = 16";
	EXPECT_FLOAT_EQ (brick->GetFactors ().baseColor[0], 1.f);

	// Texture absente : la teinte seule.
	EXPECT_FALSE (lost->HasMap (cgpbr::MapSlot::base_color));
	EXPECT_FLOAT_EQ (lost->GetFactors ().baseColor[0], 1.f);
	EXPECT_FLOAT_EQ (lost->GetFactors ().baseColor[1], 0.f);

	// Opacite cuite : pochoir INVERSE, donc moitie gauche transparente.
	EXPECT_EQ (grille->GetAlphaMode (), cgpbr::AlphaMode::mask);
	EXPECT_TRUE (grille->IsDoubleSided ());
	const cgpbr::TextureRef& cut = grille->GetMap (cgpbr::MapSlot::base_color);
	ASSERT_TRUE (cut.image && cut.encoded);
	Img decoded;
	ASSERT_EQ (decoded.load_from_memory (reinterpret_cast<const unsigned char*> (cut.encoded->data ()), cut.encoded->size ()), 0);
	ASSERT_EQ (decoded.width (), 8u);
	ASSERT_EQ (decoded.height (), 8u);
	const unsigned char* left = decoded.data () + 4 * (3 * 8 + 1);
	const unsigned char* right = decoded.data () + 4 * (3 * 8 + 6);
	EXPECT_EQ (left[3], 0);
	EXPECT_EQ (right[3], 255);
	EXPECT_EQ (right[0], 255);
	EXPECT_EQ (right[1], 128);
	EXPECT_EQ (right[2], 0);
}

// Placement cuit dans les UV, V vers le bas. "Brick" : u' = 2 u - 1, v' = 1 - v.
// "Grille", angle de 90 degres : (1 - v, 1 - u) ; le SENS de cet angle est une
// convention que les fichiers reels ne departagent pas, le test la fixe.
TEST_P (LegacyMax, placement_is_carried_by_the_uvs)
{
	Mesh m;
	ASSERT_EQ (m.load (path ().c_str ()), 0);
	for (unsigned int i = 0; i < m.GetNMaterials (); ++i)
	{
		const std::string name = m.GetMaterial (i)->GetName ();
		const std::set<std::pair<int, int>> brick = { { -1000, 0 }, { -1000, 1000 }, { 1000, 0 }, { 1000, 1000 } };
		const std::set<std::pair<int, int>> unit = { { 0, 0 }, { 0, 1000 }, { 1000, 0 }, { 1000, 1000 } };
		EXPECT_EQ (uvsOf (m, (int)i), name == "Brick" ? brick : unit) << name;
	}
	// Coin (u, v) = (1, 0) de la face du dessus, sommet local (2, 0, 2) : (1, 0).
	VMeshes vm;
	ASSERT_TRUE (VMeshesIO::load (vm, path ().c_str ()));
	Mesh* slab = partNamed (vm, "Slab");
	ASSERT_NE (slab, nullptr);
	int found = 0;
	for (unsigned int f = 0; f < slab->GetNFaces (); ++f)
		for (int k = 0; k < 3; ++k)
		{
			const size_t v = (size_t)slab->GetFaceVertex (f, k);
			float p[3];
			slab->GetVertex ((unsigned int)v, p);
			if (slab->GetMaterial ((unsigned int)slab->FaceAt (f)->GetMaterialId ())->GetName () != "Grille"
			    || std::fabs (p[1] - 7.f) > 1e-3f || std::fabs (p[2] - 30.f) > 1e-3f)
				continue;
			EXPECT_NEAR (slab->GetTextureCoordinates ()[2 * v], 1.f, 1e-5);
			EXPECT_NEAR (slab->GetTextureCoordinates ()[2 * v + 1], 0.f, 1e-5);
			++found;
		}
	EXPECT_GT (found, 0);
}

TEST_P (LegacyMax, what_is_not_converted_is_reported_once)
{
	Mesh m;
	::testing::internal::CaptureStderr ();
	const int loaded = m.load (path ().c_str ());
	const std::string err = ::testing::internal::GetCapturedStderr ();
	ASSERT_EQ (loaded, 0);
	EXPECT_EQ (err.find ("bump"), std::string::npos) << err;
	for (const char* expected : { "\"absent.jpg\" not found",
	                              "1 node(s) with object class \"Dummy\" not converted", "\"Orphan\": parent loop" })
	{
		const size_t at = err.find (expected);
		EXPECT_NE (at, std::string::npos) << expected << "\n" << err;
		if (at != std::string::npos)
		{
			EXPECT_EQ (err.find (expected, at + 1), std::string::npos) << "repete : " << expected;
		}
	}
}

TEST_P (LegacyMax, save_as_glb_embeds_the_textures)
{
	// Un fichier par parametre : ctest -j lance les deux cas en meme temps.
	const std::string glb = std::string ("./tu_max_") + GetParam () + ".glb";
	Mesh m;
	ASSERT_EQ (m.load (path ().c_str ()), 0);
	ASSERT_EQ (m.save (glb.c_str ()), 0);
	EXPECT_TRUE (fileBytes (glb) == MeshIO::export_glb_bytes (m));
	VMeshes vm;
	ASSERT_TRUE (VMeshesIO::load (vm, glb.c_str ()));
	unsigned int faces = 0, textured = 0;
	for (Mesh* part : vm.GetMeshes ())
	{
		faces += part->GetNFaces ();
		for (unsigned int i = 0; i < part->GetNMaterials (); ++i)
			if (const auto* pbr = dynamic_cast<const MaterialPbr*> (part->GetMaterial (i)))
				textured += pbr->HasMap (cgpbr::MapSlot::base_color);
	}
	EXPECT_EQ (faces, 36u);
	EXPECT_GE (textured, 2u);
	std::remove (glb.c_str ());
}

// Un Editable Mesh porte les memes blocs qu'un MeshObject : seul l'identifiant de
// classe change dans la table, et la scene lue est la meme.
TEST_P (LegacyMax, an_editable_mesh_is_read_like_a_mesh_object)
{
	const std::string meshObject   ("\x09\0\0\0" "\0\0\0\0" "\x10\0\0\0", 12);
	const std::string editableMesh ("\xB3\x10\x4F\xE4" "\0\0\0\0" "\x10\0\0\0", 12);
	std::string bytes = fileBytes (path ());
	const size_t at = bytes.find (meshObject);
	ASSERT_NE (at, std::string::npos);
	ASSERT_EQ (bytes.find (meshObject, at + 1), std::string::npos);
	bytes.replace (at, editableMesh.size (), editableMesh);
	const std::string tmp = std::string ("./test/data/max/__editable__") + GetParam ();
	{
		std::ofstream out (tmp, std::ios::binary | std::ios::trunc);
		out.write (bytes.data (), (std::streamsize)bytes.size ());
	}
	VMeshes expected, actual;
	const bool loaded = VMeshesIO::load (expected, path ().c_str ()) && VMeshesIO::load (actual, tmp.c_str ());
	std::remove (tmp.c_str ());
	ASSERT_TRUE (loaded);

	ASSERT_EQ (actual.GetNMeshes (), expected.GetNMeshes ());
	for (size_t i = 0; i < expected.GetMeshes ().size (); ++i)
	{
		Mesh& e = *expected.GetMeshes ()[i];
		Mesh& a = *actual.GetMeshes ()[i];
		SCOPED_TRACE (e.GetName ());
		EXPECT_EQ (a.GetName (), e.GetName ());
		EXPECT_EQ (a.GetVertices (), e.GetVertices ());
		EXPECT_EQ (a.GetVertexNormals (), e.GetVertexNormals ());
		EXPECT_EQ (a.GetTextureCoordinates (), e.GetTextureCoordinates ());
		EXPECT_EQ (a.GetNMaterials (), e.GetNMaterials ());
		ASSERT_EQ (a.GetNFaces (), e.GetNFaces ());
		for (unsigned int f = 0; f < e.GetNFaces (); ++f)
		{
			EXPECT_EQ (a.FaceAt (f)->GetMaterialId (), e.FaceAt (f)->GetMaterialId ()) << f;
			for (int k = 0; k < 3; ++k)
				EXPECT_EQ (a.GetFaceVertex (f, k), e.GetFaceVertex (f, k)) << f;
		}
	}
}

// Tout prefixe, puis des octets alteres un a un : refuse ou lu, sans sortir des
// bornes et avec des indices valides.
TEST_P (LegacyMax, damaged_files_do_not_crash)
{
	const std::string bytes = fileBytes (path ());
	ASSERT_FALSE (bytes.empty ());
	const std::string tmp = std::string ("./test/data/max/__damaged__") + GetParam ();
	const auto tryLoad = [&] (const std::string& content) {
		{
			std::ofstream out (tmp, std::ios::binary | std::ios::trunc);
			out.write (content.data (), (std::streamsize)content.size ());
		}
		Mesh m;
		if (m.load (tmp.c_str ()) != 0)
			return false;
		for (unsigned int f = 0; f < m.GetNFaces (); ++f)
			for (int k = 0; k < 3; ++k)
				EXPECT_LT ((unsigned int)m.GetFaceVertex (f, k), m.GetNVertices ());
		return true;
	};
	::testing::internal::CaptureStderr ();
	for (size_t n = 0; n < bytes.size (); n += 509)
		tryLoad (bytes.substr (0, n));
	int loaded = 0;
	for (size_t n = 0; n < bytes.size (); n += 151)
	{
		std::string damaged = bytes;
		damaged[n] = (char)(damaged[n] ^ 0xFF);
		loaded += tryLoad (damaged);
	}
	::testing::internal::GetCapturedStderr ();
	EXPECT_GT (loaded, 0) << "aucune alteration n'atteint le lecteur de scene";
	std::remove (tmp.c_str ());
}

INSTANTIATE_TEST_SUITE_P (TEST_cgmesh_io_max, LegacyMax, ::testing::Values ("legacy_r1.max", "legacy_r2.max"),
	[] (const ::testing::TestParamInfo<const char*>& info) { return std::string (info.param, 9); });

// ---------------------------------------------------------------------------
//  Arbres de cartes : couleurs attendues calculees a la main
// ---------------------------------------------------------------------------

namespace {

using Rgba = std::vector<int>;

const Rgba kRed = { 200, 0, 0, 255 }, kGreen = { 0, 160, 0, 255 }, kBlue = { 0, 0, 240, 255 },
           kGrey = { 80, 80, 80, 255 }, kFlat = { 250, 240, 10, 255 };

// Carres [0, 1]^2 portant chacun le materiau de leur nom.
class PaintedSquares : public ::testing::Test
{
protected:
	explicit PaintedSquares (const char* file) : m_file (file) {}

	void SetUp () override
	{
		::testing::internal::CaptureStderr ();
		const bool ok = VMeshesIO::load (m_vm, m_file);
		m_err = ::testing::internal::GetCapturedStderr ();
		ASSERT_TRUE (ok) << m_err;
	}

	const MaterialPbr* material (const std::string& name)
	{
		Mesh* m = partNamed (m_vm, name);
		return m ? pbrNamed (*m, name) : nullptr;
	}

	const Img& image (const std::string& name) { return *material (name)->GetMap (cgpbr::MapSlot::base_color).image; }

	// Texel vu au point (u, v) du carre, en position, par les UV du maillage.
	Rgba seen (const std::string& name, double u, double v)
	{
		Mesh& m = *partNamed (m_vm, name);
		float lo[3], hi[3];
		bbox (m, lo, hi);
		double origin[2] = {}, du[2] = {}, dv[2] = {};
		const std::vector<float>& uv = m.GetTextureCoordinates ();
		for (unsigned int i = 0; i < m.GetNVertices (); ++i)
		{
			float p[3];
			m.GetVertex (i, p);
			const bool right = p[0] > lo[0] + 0.5f, top = p[1] > 0.5f;
			for (int k = 0; k < 2; ++k)
				if (!right && !top) origin[k] = uv[2 * i + (size_t)k];
				else if (!top)      du[k] = uv[2 * i + (size_t)k];
				else if (!right)    dv[k] = uv[2 * i + (size_t)k];
		}
		const Img& img = image (name);
		const double size[2] = { (double)img.width (), (double)img.height () };
		size_t texel[2];
		for (int k = 0; k < 2; ++k)
		{
			const double t = origin[k] + u * (du[k] - origin[k]) + v * (dv[k] - origin[k]);
			texel[k] = std::min ((size_t)((t - std::floor (t)) * size[k]), (size_t)size[k] - 1);
		}
		const unsigned char* p = img.data () + 4 * (texel[1] * img.width () + texel[0]);
		return { p[0], p[1], p[2], p[3] };
	}

	void expectSeen (const std::string& name, double u, double v, const Rgba& expected)
	{
		const Rgba got = seen (name, u, v);
		for (size_t k = 0; k < 4; ++k)
			EXPECT_NEAR (got[k], expected[k], 1) << name << " (" << u << ", " << v << ") canal " << k;
	}

	VMeshes m_vm;
	std::string m_err;

private:
	const char* m_file;
};

class TEST_cgmesh_io_max_maps : public PaintedSquares
{
protected:
	TEST_cgmesh_io_max_maps () : PaintedSquares ("./test/data/max/legacy_maps.max") {}

	void SetUp () override
	{
		PaintedSquares::SetUp ();
		ASSERT_EQ (m_vm.GetNMeshes (), 12u) << "un sommet non fini que rien ne designe ne compte pas";
	}
};

}  // namespace

// Points a 0,2 et 0,8 : hors des bords de quadrant, que la cuisson filtre.
TEST_F (TEST_cgmesh_io_max_maps, a_masked_layer_covers_only_what_its_mask_shows)
{
	expectSeen ("Layers", 0.2, 0.8, kFlat);
	expectSeen ("Layers", 0.2, 0.2, kFlat);
	expectSeen ("Layers", 0.8, 0.8, kGreen);
	expectSeen ("Layers", 0.8, 0.2, kGrey);

	expectSeen ("LayersInverted", 0.2, 0.8, kRed);
	expectSeen ("LayersInverted", 0.2, 0.2, kBlue);
	expectSeen ("LayersInverted", 0.8, 0.8, kFlat);
	expectSeen ("LayersInverted", 0.8, 0.2, kFlat);
	EXPECT_EQ (material ("Layers")->GetAlphaMode (), cgpbr::AlphaMode::opaque);
}

TEST_F (TEST_cgmesh_io_max_maps, a_grey_mask_blends_the_layer_in_proportion)
{
	// 0,2 et 0,8 de flat sur quad.
	expectSeen ("SoftMask", 0.125, 0.875, { 210, 48, 2, 255 });
	expectSeen ("SoftMask", 0.875, 0.125, { 216, 208, 24, 255 });
	// Sans couche dessous, le masque laisse voir la teinte du materiau, le rouge pur.
	expectSeen ("MaskOnly", 0.125, 0.125, { 204, 0, 48, 255 });
	expectSeen ("MaskOnly", 0.875, 0.875, { 51, 128, 0, 255 });
}

TEST_F (TEST_cgmesh_io_max_maps, partial_amounts_blend_with_the_material_values)
{
	expectSeen ("Half", 0.125, 0.875, { 228, 0, 0, 255 });
	expectSeen ("Half", 0.875, 0.875, { 128, 80, 0, 255 });
	expectSeen ("Half", 0.875, 0.125, { 168, 40, 40, 255 });

	// alpha = 0,5 + 0,5 x gris ; valeurs intermediaires partout, donc BLEND.
	EXPECT_EQ (material ("HalfOpacity")->GetAlphaMode (), cgpbr::AlphaMode::blend);
	expectSeen ("HalfOpacity", 0.125, 0.875, { 200, 0, 0, 153 });
	expectSeen ("HalfOpacity", 0.375, 0.125, { 0, 0, 240, 179 });
	expectSeen ("HalfOpacity", 0.875, 0.125, { 80, 80, 80, 230 });
}

TEST_F (TEST_cgmesh_io_max_maps, a_mirrored_tile_is_baked_over_its_double_period)
{
	const Img& img = image ("Mirror");
	ASSERT_EQ (img.width (), 8u);
	ASSERT_EQ (img.height (), 4u);
	const int red[8] = { 200, 200, 0, 0, 0, 0, 200, 200 };
	for (size_t x = 0; x < 8; ++x)
		EXPECT_EQ (img.data ()[4 * x], red[x]) << x;
	// UV = 2 x position : l'image se retourne au-dela de x = 0,5.
	expectSeen ("Mirror", 0.0625, 0.3125, kRed);
	expectSeen ("Mirror", 0.3125, 0.0625, kGrey);
	expectSeen ("Mirror", 0.6875, 0.0625, kGrey);
	expectSeen ("Mirror", 0.9375, 0.0625, kBlue);
}

// Pochoir a l'echelle 0,5 : s = 0,25 + 0,5 u, blanc si frac (s) < 0,5. La periode
// commune vaut 2 en U.
TEST_F (TEST_cgmesh_io_max_maps, layers_keep_their_own_placement)
{
	const Img& img = image ("Scaled");
	ASSERT_EQ (img.width (), 8u);
	ASSERT_EQ (img.height (), 8u);
	const Rgba row[8] = { kFlat, kFlat, kGreen, kGreen, kRed, kRed, kFlat, kFlat };
	for (size_t x = 0; x < 8; ++x)
		for (size_t k = 0; k < 4; ++k)
			EXPECT_NEAR (img.data ()[4 * (8 + x) + k], row[x][k], 1) << "colonne " << x;
	expectSeen ("Scaled", 0.375, 0.2, kFlat);
	expectSeen ("Scaled", 0.625, 0.2, kGrey);
}

// Pochoir tourne de 30 degres : aucune periode commune, l'etendue des UV est cuite.
// Bord du pochoir : cos 30 (u - 0,5) = sin 30 (v - 0,5), sens conventionnel.
TEST_F (TEST_cgmesh_io_max_maps, a_slanted_layer_is_baked_over_the_used_range)
{
	int flat = 0, base = 0;
	for (double u : { 0.2, 0.3, 0.7, 0.8 })
		for (double v : { 0.2, 0.3, 0.7, 0.8 })
		{
			const double d = std::cos (std::acos (-1.0) / 6) * (u - 0.5) - 0.5 * (v - 0.5);
			if (std::fabs (d) < 0.15 || std::fabs (d) > 0.35)
				continue;   // trop pres d'un bord filtre
			const Rgba& under = v > 0.5 ? (u < 0.5 ? kRed : kGreen) : (u < 0.5 ? kBlue : kGrey);
			expectSeen ("Slanted", u, v, d < 0 ? kFlat : under);
			++(d < 0 ? flat : base);
		}
	EXPECT_GT (flat, 1);
	EXPECT_GT (base, 1);
	EXPECT_EQ (m_err.find ("\"Slanted\""), std::string::npos) << m_err;
}

TEST_F (TEST_cgmesh_io_max_maps, oversized_bakes_are_reduced_or_approximated_and_reported)
{
	EXPECT_EQ (image ("Reduced").width (), 8192u);
	EXPECT_EQ (image ("Reduced").height (), 4u);
	EXPECT_NE (m_err.find ("\"Reduced\": baked texture reduced to 8192 x 4, 16000 x 8 needed"), std::string::npos) << m_err;
	EXPECT_NE (m_err.find ("\"Unrepeatable\": its layers have no common period"), std::string::npos) << m_err;
	EXPECT_LE (image ("Unrepeatable").width (), 8u);
}

TEST_F (TEST_cgmesh_io_max_maps, overflowing_uvs_become_zero)
{
	Mesh* m = partNamed (m_vm, "Overflow");
	ASSERT_NE (m, nullptr);
	ASSERT_FALSE (m->GetTextureCoordinates ().empty ());
	for (float t : m->GetTextureCoordinates ())
		EXPECT_TRUE (std::isfinite (t));
}

// ---------------------------------------------------------------------------
//  Relief : hauteur soft.png, 0,2 0,4 0,6 0,8 de gauche a droite
// ---------------------------------------------------------------------------
//
// Une pente de 0,2 par texel, sur 2 texels de profondeur (kReliefDepth) : pente 0,4,
// normale (-0,4 ; 0 ; 1) / 1,0770, soit les octets 80, 128, 246.

// Materiaux composes et formats d'images : legacy_mixed.max.
class TEST_cgmesh_io_max_mixed : public PaintedSquares
{
protected:
	TEST_cgmesh_io_max_mixed () : PaintedSquares ("./test/data/max/legacy_mixed.max") {}

	bool said (const std::string& material, const std::string& text) const
	{
		return m_err.find ("material \"" + material + "\": " + text) != std::string::npos;
	}

	// Teinte unie, en sRGB, sans image de couleur.
	void expectPlain (const std::string& name, double r, double g, double b, bool twoSided)
	{
		SCOPED_TRACE (name);
		const MaterialPbr* m = material (name);
		ASSERT_NE (m, nullptr) << m_err;
		EXPECT_FALSE (m->HasMap (cgpbr::MapSlot::base_color));
		const double expected[3] = { r, g, b };
		for (int k = 0; k < 3; ++k)
			EXPECT_NEAR (m->GetFactors ().baseColor[k], cgpbr::srgbToLinear (expected[k]), 1e-5);
		EXPECT_EQ (m->IsDoubleSided (), twoSided);
	}

	// Materiau des faces d'un cube, par la verticale de leur normale : +1, 0, -1.
	std::map<int, std::set<std::string>> bySide (const std::string& name)
	{
		std::map<int, std::set<std::string>> out;
		Mesh* m = partNamed (m_vm, name);
		if (!m)
			return out;
		for (unsigned int f = 0; f < m->GetNFaces (); ++f)
		{
			float p[3][3];
			for (unsigned int c = 0; c < 3; ++c)
				m->GetVertex ((unsigned int)m->GetFaceVertex (f, c), p[c]);
			const float nz = (p[1][0] - p[0][0]) * (p[2][1] - p[0][1]) - (p[1][1] - p[0][1]) * (p[2][0] - p[0][0]);
			out[nz > 1.f ? 1 : nz < -1.f ? -1 : 0].insert (m->GetMaterial (m->GetFaceMaterialId (f))->GetName ());
		}
		return out;
	}
};

class LegacyRelief : public ::testing::TestWithParam<const char*>
{
protected:
	void SetUp () override
	{
		::testing::internal::CaptureStderr ();
		const bool ok = VMeshesIO::load (m_vm, (std::string ("./test/data/max/") + GetParam ()).c_str ());
		m_err = ::testing::internal::GetCapturedStderr ();
		ASSERT_TRUE (ok) << m_err;
		ASSERT_EQ (m_vm.GetNMeshes (), 23u);
	}

	const MaterialPbr& material (const std::string& name) { return *pbrNamed (*partNamed (m_vm, name), name); }

	const Img* normals (const std::string& name) { return material (name).GetMap (cgpbr::MapSlot::normal).image.get (); }

	void expectTexel (const std::string& name, unsigned int width, unsigned int height,
	                  unsigned int x, unsigned int y, const std::vector<int>& rgb)
	{
		const Img* n = normals (name);
		ASSERT_NE (n, nullptr) << name;
		ASSERT_EQ (n->width (), width) << name;
		ASSERT_EQ (n->height (), height) << name;
		for (size_t k = 0; k < 3; ++k)
			EXPECT_NEAR (n->data ()[4 * (y * width + x) + k], rgb[k], 1) << name << " canal " << k;
	}

	VMeshes m_vm;
	std::string m_err;
};

TEST_F (TEST_cgmesh_io_max_mixed, a_double_sided_material_shows_its_front_on_both_sides)
{
	for (const char* name : { "TwoSame", "TwoColours", "TwoShine", "TwoGlass", "TwoLucent", "TwoDeep", "TwoMulti" })
		expectPlain (name, 1, 0, 0, true);
	EXPECT_EQ (material ("TwoGlass")->GetFactors ().baseColor[3], 1.f);
	expectPlain ("TwoOff", 1, 0, 0, true);
	expectPlain ("TwoZero", 1, 0, 0, true);
	expectSeen ("TwoMaps", 0.2, 0.8, kRed);
	EXPECT_TRUE (material ("TwoMaps")->IsDoubleSided ());

	const char* const differs = "its back side has another material, the front one used on both sides";
	for (const char* name : { "TwoColours", "TwoMaps", "TwoAmounts", "TwoSwitched", "TwoShine", "TwoGlass", "TwoDeepOuter", "TwoMultiOuter" })
		EXPECT_TRUE (said (name, differs)) << name << "\n" << m_err;
	for (const char* name : { "TwoSame", "TwoOff", "TwoZero", "TwoDeepInner", "TwoLucent", "TwoNoBack", "TwoNoFront" })
		EXPECT_FALSE (said (name, differs)) << name;
	EXPECT_TRUE (said ("TwoLucent", "translucency not converted"));
	EXPECT_FALSE (said ("TwoSame", "translucency"));
}

TEST_F (TEST_cgmesh_io_max_mixed, a_missing_side_leaves_the_other)
{
	for (const char* name : { "TwoNoBack", "TwoNoFront" })
	{
		expectPlain (name, 1, 0, 0, false);
		EXPECT_TRUE (said (name, "one of its two materials is missing, the other used")) << name;
	}
	EXPECT_FALSE (said ("TwoNone", "one of its two materials"));
	EXPECT_NE (pbrNamed (*partNamed (m_vm, "TwoNone"), "max_material"), nullptr);
}

TEST_F (TEST_cgmesh_io_max_mixed, a_blend_follows_its_mask)
{
	// soft.png : 0,2 0,4 0,6 0,8 ; rampe lineaire entre deux centres de texel.
	const auto between = [] (const Rgba& a, const Rgba& b, double t) {
		Rgba c;
		for (size_t k = 0; k < 4; ++k)
			c.push_back ((int)std::lround (a[k] + (b[k] - a[k]) * t));
		return c;
	};
	expectSeen ("MixGrey", 0.125, 0.875, between (kRed, kFlat, 0.2));
	expectSeen ("MixGrey", 0.875, 0.125, between (kGrey, kFlat, 0.8));
	expectSeen ("MixInverted", 0.125, 0.875, between (kRed, kFlat, 0.8));
	expectSeen ("MixCurve", 0.125, 0.875, between (kRed, kFlat, 0.2));
	EXPECT_TRUE (said ("MixCurve", "mixing curve not converted"));
	EXPECT_FALSE (said ("MixGrey", "mixing curve")) << m_err;
	EXPECT_FALSE (said ("MixGrey", "blend of two materials approximate")) << "meme brillance, aucun relief";
	EXPECT_EQ (material ("MixGrey")->GetAlphaMode (), cgpbr::AlphaMode::opaque);
}

TEST_F (TEST_cgmesh_io_max_mixed, a_blend_mask_keeps_its_own_placement)
{
	// Masque etire : blanc jusqu'a u = 0,5, noir ensuite, a l'echelle 0,5.
	expectSeen ("MixPlaced", 0.3, 0.8, kFlat);
	expectSeen ("MixPlaced", 0.7, 0.8, kGreen);

	// Tuile unique sur [0,25 ; 0,75] : hors d'elle le masque est noir, blanc s'il est inverse.
	expectSeen ("MixOutside", 0.2, 0.8, kRed);
	expectSeen ("MixOutside", 0.35, 0.8, kFlat);
	expectSeen ("MixOutside", 0.8, 0.8, kGreen);
	expectSeen ("MixOutsideInverted", 0.2, 0.8, kFlat);
	expectSeen ("MixOutsideInverted", 0.35, 0.8, kRed);
	expectSeen ("MixOutsideInverted", 0.8, 0.8, kFlat);
}

TEST_F (TEST_cgmesh_io_max_mixed, a_blend_without_a_mask_uses_its_amount)
{
	expectPlain ("MixPart", 0.75, 0, 0.25, false);
	expectPlain ("MixNested", 0.25, 0.5, 0.25, false);
	expectPlain ("MixFirst", 1, 0, 0, false);
	expectPlain ("MixSecond", 0, 0, 1, false);
	expectPlain ("MixEqual", 1, 0, 0, false);
	expectPlain ("MixSided", 0.5, 0, 0.5, true);
	expectSeen ("MixPlain", 0.125, 0.5, { 204, 0, 51, 255 });
	expectSeen ("MixMasked", 0.125, 0.5, { 204, 0, 51, 255 });   // le masque remplace la quantite

	// Rouge du materiau a moitie sous quad.png, puis un quart de flat.png.
	expectSeen ("MixPartMaps", 0.2, 0.8, { (int)std::lround (0.75 * (255 + 200) / 2 + 0.25 * 250), 60, 3, 255 });
}

TEST_F (TEST_cgmesh_io_max_mixed, a_blend_with_a_transparent_material_blends_its_opacity)
{
	expectSeen ("MixGlass", 0.2, 0.5, { 0, 0, 255, 128 });
	expectSeen ("MixGlass", 0.8, 0.5, { 255, 0, 0, 255 });
	EXPECT_EQ (material ("MixGlass")->GetAlphaMode (), cgpbr::AlphaMode::blend);
	EXPECT_EQ (material ("MixGlassSmall")->GetAlphaMode (), cgpbr::AlphaMode::blend) << "transparent sur un huitieme";
	EXPECT_EQ (material ("MixPlain")->GetAlphaMode (), cgpbr::AlphaMode::opaque);
}

TEST_F (TEST_cgmesh_io_max_mixed, a_blend_keeps_one_shininess_and_says_it)
{
	const float dull = material ("MixShine")->GetFactors ().roughness, shiny = material ("MixShineSecond")->GetFactors ().roughness;
	EXPECT_NEAR (dull, std::sqrt (std::sqrt (2.0 / (2.0 + 2.0))), 1e-5);
	EXPECT_NEAR (shiny, std::sqrt (std::sqrt (2.0 / (512.0 + 2.0))), 1e-5);
	EXPECT_TRUE (said ("MixShine", "blend of two materials approximate: shininess of the first one used everywhere\n")) << m_err;
	EXPECT_TRUE (said ("MixShineSecond", "blend of two materials approximate: shininess of the second one used everywhere\n"));
}

TEST_F (TEST_cgmesh_io_max_mixed, blended_reliefs_are_heights)
{
	// flat.png vaut (250 + 240 + 10) / 765 : le relief restant est celui du premier materiau.
	const auto slope = [&] (const char* name) {
		const Img& n = *material (name)->GetMap (cgpbr::MapSlot::normal).image;
		const unsigned char* p = n.data () + 4 * (n.width () * (n.height () / 2) + n.width () / 2);
		return -(p[0] / 127.5 - 1.0) / (p[2] / 127.5 - 1.0) * material (name)->GetFactors ().normalScale;
	};
	ASSERT_TRUE (material ("MixRelief")->HasMap (cgpbr::MapSlot::normal));
	ASSERT_TRUE (material ("MixReliefs")->HasMap (cgpbr::MapSlot::normal));
	EXPECT_FLOAT_EQ (material ("MixRelief")->GetFactors ().normalScale, 0.5f);
	EXPECT_FLOAT_EQ (material ("MixReliefs")->GetFactors ().normalScale, 1.f);
	const double full = slope ("MixReliefs") / (0.5 * 0.25 + 0.5 * 1.0);
	EXPECT_GT (std::fabs (full), 0.1);
	EXPECT_NEAR (slope ("MixRelief"), full * 0.5 * (1.0 - 500.0 / 765.0), 0.02);
	EXPECT_TRUE (said ("MixRelief", "blend of two materials approximate: reliefs mixed as heights\n")) << m_err;
}

TEST_F (TEST_cgmesh_io_max_mixed, an_unusable_part_of_a_blend_leaves_the_other_material)
{
	expectPlain ("MixLost", 1, 0, 0, false);
	EXPECT_TRUE (said ("MixLostOuter", "blend mask not readable, first of its two materials used")) << m_err;
	expectPlain ("MixBare", 1, 0, 0, false);
	EXPECT_TRUE (said ("MixBareOuter", "used by a mesh without UVs, first of its two materials used")) << m_err;
	for (const char* name : { "MixUnknown", "MixUnknownSecond", "MixMissing" })
	{
		expectPlain (name, 0, 0, 1, false);
		EXPECT_TRUE (said (std::string (name) + "Outer", "one of its two materials is missing, the other used")) << name;
	}
	EXPECT_NE (m_err.find ("material class \"Raytrace\" not converted, grey used"), std::string::npos);
	EXPECT_NE (pbrNamed (*partNamed (m_vm, "GreyUnknown"), "max_material"), nullptr);
}

TEST_F (TEST_cgmesh_io_max_mixed, top_and_bottom_follow_the_world_vertical)
{
	using Sides = std::map<int, std::set<std::string>>;
	const Sides high { { 1, { "Top" } }, { 0, { "Bottom" } }, { -1, { "Bottom" } } };
	EXPECT_EQ (bySide ("SplitHigh"), high);
	EXPECT_EQ (bySide ("SplitTurned"), high) << "noeud retourne";
	EXPECT_EQ (bySide ("SplitMirrored"), high) << "echelle negative";
	EXPECT_EQ (bySide ("SplitWide"), high);
	EXPECT_EQ (bySide ("SplitInside"), high) << "sous un Double Sided et un Multi/Sub-Object";
	EXPECT_EQ (bySide ("Split"), high) << "une face verticale est sous la limite 0";
	EXPECT_EQ (bySide ("SplitLow"), (Sides { { 1, { "Top" } }, { 0, { "Top" } }, { -1, { "Bottom" } } }));
	EXPECT_EQ (bySide ("SplitNoTop"), (Sides { { 1, { "Bottom" } }, { 0, { "Bottom" } }, { -1, { "Bottom" } } }));

	const char* const gradual = "top and bottom materials split face by face, gradual limit not converted";
	EXPECT_TRUE (said ("SplitWide", gradual)) << m_err;
	EXPECT_FALSE (said ("SplitHigh", gradual));

	// Fondu avec du vert : rouge en haut, bleu ailleurs.
	Mesh& m = *partNamed (m_vm, "SplitMixed");
	std::set<std::vector<int>> colours;
	for (unsigned int i = 0; i < m.GetNMaterials (); ++i)
		if (m.GetMaterial (i)->GetName () == "SplitMixed")
		{
			const float* c = dynamic_cast<const MaterialPbr*> (m.GetMaterial (i))->GetFactors ().baseColor;
			colours.insert ({ c[0] > 0.1f, c[1] > 0.1f, c[2] > 0.1f });
		}
	EXPECT_EQ (colours, (std::set<std::vector<int>> { { 1, 1, 0 }, { 0, 1, 1 } }));
}

TEST_F (TEST_cgmesh_io_max_mixed, a_material_inside_itself_ends_in_grey)
{
	for (const char* name : { "LoopSided", "LoopBlend", "LoopSplit" })
		EXPECT_NE (pbrNamed (*partNamed (m_vm, name), "max_material"), nullptr) << name;
	EXPECT_NE (m_err.find ("sub-materials nested too deeply, grey used"), std::string::npos) << m_err;
}

TEST_F (TEST_cgmesh_io_max_mixed, images_are_recognised_by_their_content)
{
	expectSeen ("ImageTiff", 0.2, 0.8, kRed);
	expectSeen ("ImageTiff", 0.8, 0.2, kGrey);
	expectSeen ("ImageCel", 0.1, 0.5, { 0, 0, 0, 255 });
	expectSeen ("ImageCel", 0.9, 0.5, { 255, 255, 255, 255 });
	EXPECT_STREQ (cgpbr::encodedImageMimeType (*material ("ImageTiff")->GetMap (cgpbr::MapSlot::base_color).encoded), "image/png");
	for (const char* line : { "texture \"deflate.tif\": TIFF compression 8 not supported",
	                          "texture \"packed.jpg\": not an image, looks compressed with PKWARE DCL Implode",
	                          "texture \"H\xC3\x89" "LICE.PNG\" not found next to the file nor in maps/",
	                          "texture \"outside.png\" not found next to the file nor in maps/" })
		EXPECT_NE (m_err.find (line), std::string::npos) << line << "\n" << m_err;
}

// Un JPEG au marqueur de reprise perdu est lu, sa partie manquante noire, et signale.
TEST_F (TEST_cgmesh_io_max_mixed, an_incomplete_jpeg_is_reported)
{
	expectSeen ("ImageWhole", 0.9, 0.1, { 200, 200, 200, 255 });
	expectSeen ("ImageLost", 0.1, 0.9, { 200, 200, 200, 255 });
	expectSeen ("ImageLost", 0.9, 0.1, { 0, 0, 0, 255 });
	EXPECT_NE (m_err.find ("texture \"lost.jpg\": damaged JPEG, restart marker lost, part of the image is missing"), std::string::npos) << m_err;
	EXPECT_EQ (m_err.find ("texture \"restart.jpg\""), std::string::npos);

	// Octets du fichier livres tels quels ; relus dans un GLB, la partie manquante est noire.
	EXPECT_STREQ (cgpbr::encodedImageMimeType (*material ("ImageLost")->GetMap (cgpbr::MapSlot::base_color).encoded), "image/jpeg");
	const char* path = "tu_lost_jpeg.glb";
	ASSERT_EQ (partNamed (m_vm, "ImageLost")->save (path), 0);
	VMeshes back;
	ASSERT_TRUE (VMeshesIO::load (back, path));
	const MaterialPbr* m = dynamic_cast<const MaterialPbr*> (back.GetMeshes ().front ()->GetMaterial (0));
	ASSERT_NE (m, nullptr);
	const auto& ref = m->GetMap (cgpbr::MapSlot::base_color);
	ASSERT_NE (ref.image, nullptr);
	EXPECT_EQ (ref.image->data ()[0], 200);
	EXPECT_EQ (ref.image->data ()[4 * (64 * 64 - 1)], 0);
	std::remove (path);
}

// Le fichier et ses images dans un dossier a part.
TEST (TEST_cgmesh_io_max, images_are_only_taken_from_the_folder_and_its_maps)
{
	namespace fs = std::filesystem;
	const fs::path root = "tu_max_folder", model = root / "model";
	const auto load = [&] {
		VMeshes vm;
		::testing::internal::CaptureStderr ();
		EXPECT_TRUE (VMeshesIO::load (vm, (model / "scene.max").string ().c_str ()));
		return ::testing::internal::GetCapturedStderr ();
	};
	const auto missing = [] (const std::string& err, const std::string& name) {
		return err.find ("texture \"" + name + "\" not found") != std::string::npos;
	};
	std::error_code ec;
	fs::remove_all (root, ec);
	for (const char* maps : { "", "Maps" })
	{
		SCOPED_TRACE (maps);
		fs::create_directories (model / maps);
		fs::copy_file ("./test/data/max/legacy_mixed.max", model / "scene.max");
		fs::copy_file ("./test/data/max/maps/quad.png", root / "outside.png");
		fs::copy_file ("./test/data/max/maps/quad.png", model / maps / fs::u8path ("h\xC3\xA9" "lice.png"));
		fs::create_directory (model / "other");
		fs::copy_file ("./test/data/max/maps/quad.png", model / "other" / "quad.png");
		std::string err = load ();
		EXPECT_FALSE (missing (err, "H\xC3\x89" "LICE.PNG")) << "casse de l'accent\n" << err;
		EXPECT_TRUE (missing (err, "outside.png")) << "un dossier au-dessus";
		EXPECT_TRUE (missing (err, "quad.png")) << "un autre sous-dossier";
		EXPECT_TRUE (missing (err, "link.png"));

		fs::remove_all (root);
	}
}

// Creer un lien demande un droit que Windows n'accorde pas toujours.
TEST (TEST_cgmesh_io_max, links_are_not_followed)
{
	namespace fs = std::filesystem;
	const fs::path root = "tu_max_links", file = root / "file", folder = root / "folder", elsewhere = root / "elsewhere";
	fs::remove_all (root);
	fs::create_directories (file);
	fs::create_directories (folder);
	fs::create_directories (elsewhere);
	fs::copy_file ("./test/data/max/maps/quad.png", elsewhere / "quad.png");
	std::error_code ec;
	fs::create_symlink (fs::absolute (elsewhere / "quad.png"), file / "quad.png", ec);
	if (!ec)
		fs::create_directory_symlink (fs::absolute (elsewhere), folder / "maps", ec);
	if (ec)
	{
		fs::remove_all (root);
		GTEST_SKIP () << "liens symboliques refuses par le systeme : " << ec.message ();
	}
	for (const fs::path& model : { file, folder })
	{
		fs::copy_file ("./test/data/max/legacy_mixed.max", model / "scene.max");
		VMeshes vm;
		::testing::internal::CaptureStderr ();
		EXPECT_TRUE (VMeshesIO::load (vm, (model / "scene.max").string ().c_str ()));
		const std::string err = ::testing::internal::GetCapturedStderr ();
		EXPECT_NE (err.find ("texture \"quad.png\" not found"), std::string::npos) << model;
	}
	fs::remove_all (root);
}

#ifdef _WIN32
// Un fichier voisin au nom sans equivalent UTF-8 n'est aucune texture, et ne fait rien perdre.
TEST (TEST_cgmesh_io_max, a_neighbour_with_a_broken_name_is_ignored)
{
	namespace fs = std::filesystem;
	const fs::path root = "tu_max_names";
	fs::remove_all (root);
	fs::create_directories (root / "maps");
	fs::copy_file ("./test/data/max/legacy_mixed.max", root / "scene.max");
	fs::copy_file ("./test/data/max/maps/quad.png", root / "maps" / "quad.png");
	for (const fs::path& dir : { root, root / "maps" })
		std::ofstream (dir / fs::path (std::wstring (L"a") + wchar_t (0xD800) + L".png"), std::ios::binary) << "x";
	fs::create_directory (root / fs::path (std::wstring (L"maps") + wchar_t (0xD800)));
	VMeshes vm;
	::testing::internal::CaptureStderr ();
	EXPECT_TRUE (VMeshesIO::load (vm, (root / "scene.max").string ().c_str ()));
	const std::string err = ::testing::internal::GetCapturedStderr ();
	EXPECT_EQ (err.find ("texture \"quad.png\" not found"), std::string::npos);
	EXPECT_NE (partNamed (vm, "ImageTiff"), nullptr);
	fs::remove_all (root);
}
#endif

TEST_P (LegacyRelief, heights_become_normals_and_the_amount_the_scale)
{
	expectTexel ("Alone", 4, 4, 1, 2, { 80, 128, 246 });
	expectTexel ("Alone", 4, 4, 2, 0, { 80, 128, 246 });
	// Couture : l'image se repete, 0,8 revient a 0,2.
	expectTexel ("Alone", 4, 4, 0, 1, { 175, 128, 246 });
	EXPECT_FLOAT_EQ (material ("Alone").GetFactors ().normalScale, 0.5f);
	const cgpbr::TextureRef& map = material ("Alone").GetMap (cgpbr::MapSlot::normal);
	EXPECT_EQ (map.colorSpace, cgpbr::ColorSpace::linear);
	ASSERT_TRUE (map.encoded);
	EXPECT_STREQ (cgpbr::encodedImageMimeType (*map.encoded), "image/png");
	EXPECT_FALSE (material ("Alone").HasMap (cgpbr::MapSlot::base_color));

	expectTexel ("Inverted", 4, 4, 1, 2, { 175, 128, 246 });
	// Quantite de sortie 0,5 : pente 0,2, comptee UNE fois en R2, qui l'ecrit deux.
	expectTexel ("Gain", 4, 4, 1, 2, { 102, 128, 253 });
	EXPECT_EQ (m_err.find ("bump"), std::string::npos) << m_err;
	EXPECT_EQ (m_err.find ("\"Gain\", bitmap"), std::string::npos) << m_err;
}

TEST_P (LegacyRelief, a_constant_height_or_a_mesh_without_uv_gives_no_map)
{
	for (const char* name : { "Constant", "Bare" })
	{
		EXPECT_FALSE (material (name).HasMap (cgpbr::MapSlot::normal)) << name;
		EXPECT_EQ (partNamed (m_vm, name)->GetNTangents (), 0u) << name;
	}
	EXPECT_NE (m_err.find ("\"Bare\""), std::string::npos) << m_err;
}

TEST_P (LegacyRelief, the_colour_image_is_left_alone_and_equal_reliefs_are_shared)
{
	EXPECT_TRUE (*material ("Same").GetMap (cgpbr::MapSlot::base_color).encoded == fileBytes ("./test/data/max/maps/soft.png"));
	expectTexel ("Same", 4, 4, 1, 2, { 80, 128, 246 });
	EXPECT_FLOAT_EQ (material ("Same").GetFactors ().normalScale, 0.25f);
	EXPECT_EQ (normals ("Same"), normals ("Alone"));
}

// Le relief est derive dans le repere UV de la COULEUR.
TEST_P (LegacyRelief, the_relief_placement_changes_the_slope)
{
	// Deux fois plus serre en U : pente doublee, 0,8.
	expectTexel ("Tight", 8, 4, 3, 2, { 48, 128, 227 });
	// Tourne de 90 degres : la hauteur croit vers le BAS, la normale monte.
	expectTexel ("Turned", 4, 4, 2, 1, { 128, 175, 246 });
	// Et reciproquement : c'est la couleur qui tourne sous un relief droit.
	const Img* n = normals ("ColourTurned");
	ASSERT_NE (n, nullptr);
	const unsigned char* p = n->data () + 4 * (1 * n->width () + 2);
	EXPECT_NEAR (p[0], 128, 1);
	EXPECT_NEAR (std::abs (p[1] - 128), 47, 1);
}

TEST_P (LegacyRelief, a_mirrored_relief_reverses_its_slope)
{
	// La couleur est cuite sur la periode du relief.
	const Img& colour = *material ("Mirror").GetMap (cgpbr::MapSlot::base_color).image;
	EXPECT_EQ (colour.width (), 8u);
	expectTexel ("Mirror", 8, 4, 1, 2, { 80, 128, 246 });
	expectTexel ("Mirror", 8, 4, 6, 2, { 175, 128, 246 });
}

TEST_P (LegacyRelief, a_masked_layer_hides_the_height_below)
{
	// flat.png, constant, couvre la moitie gauche ; soft.png reste a droite.
	expectTexel ("Masked", 8, 8, 1, 4, { 128, 128, 255 });
	expectTexel ("Masked", 8, 8, 5, 4, { 80, 128, 246 });
}

// Hors du masque, la hauteur est nulle, pas celle de l'image cachee.
TEST_P (LegacyRelief, a_height_counts_only_where_its_mask_shows)
{
	expectTexel ("Cut", 8, 8, 2, 4, { 80, 128, 246 });
	expectTexel ("Cut", 8, 8, 5, 4, { 128, 128, 255 });
	// La quantite de relief d'un MASQUE n'en change pas l'opacite.
	expectTexel ("MaskGain", 8, 8, 2, 4, { 80, 128, 246 });
}

// Texels carres sur la surface : la pente ne depend pas des proportions de l'image.
TEST_P (LegacyRelief, a_wide_image_keeps_square_texels)
{
	// La hauteur croit vers le bas : la normale penche vers le haut.
	expectTexel ("Rows", 8, 4, 3, 1, { 128, 175, 246 });
}

TEST_P (LegacyRelief, the_amount_keeps_its_sign_and_is_bounded)
{
	EXPECT_FLOAT_EQ (material ("Negative").GetFactors ().normalScale, -0.5f);
	EXPECT_FLOAT_EQ (material ("TooHigh").GetFactors ().normalScale, 10.f);
	EXPECT_FLOAT_EQ (material ("TooLow").GetFactors ().normalScale, -10.f);
}

// Sans repetition, le bord se mesure d'un seul cote : pas de couture.
TEST_P (LegacyRelief, a_single_tile_has_no_seam)
{
	expectTexel ("Single", 4, 4, 0, 1, { 80, 128, 246 });
	expectTexel ("Single", 4, 4, 3, 1, { 80, 128, 246 });
	// Le meme relief sur une plus grande etendue est une autre image.
	ASSERT_NE (normals ("Far"), nullptr);
	EXPECT_GT (normals ("Far")->width (), 12u);
}

// Un relief sans periode commune avec la couleur : une petite image est recuite, une
// grande garde ses octets.
TEST_P (LegacyRelief, a_large_colour_image_is_not_baked_again_for_its_relief)
{
	const cgpbr::TextureRef& wide = material ("Wide").GetMap (cgpbr::MapSlot::base_color);
	ASSERT_TRUE (wide.encoded);
	EXPECT_TRUE (*wide.encoded == fileBytes ("./test/data/max/maps/wide.png"));
	EXPECT_NE (normals ("Wide"), nullptr);
	EXPECT_NE (m_err.find ("\"Wide\": relief repeated with the colour tile, approximate"), std::string::npos) << m_err;

	EXPECT_GT (material ("Small").GetMap (cgpbr::MapSlot::base_color).image->width (), 15u);
	for (const char* name : { "Small", "Mirror" })
	{
		EXPECT_NE (m_err.find (std::string ("\"") + name + "\": colour image baked again"), std::string::npos) << m_err;
		EXPECT_EQ (m_err.find (std::string ("\"") + name + "\": relief repeated"), std::string::npos) << m_err;
	}
}

// Oracle GEOMETRIQUE, sans passer par les conventions d'image : la hauteur croit le
// long de +X du monde, la normale perturbee penche donc vers -X.
TEST_P (LegacyRelief, the_perturbed_normal_leans_away_from_the_high_side)
{
	for (const char* name : { "Alone", "ColourTurned", "ColourFlipped", "Tight" })
	{
		const Mesh& m = *partNamed (m_vm, name);
		ASSERT_EQ (m.GetNTangents (), m.GetNVertices ()) << name;
		EXPECT_TRUE (m.AreTangentsValid ()) << name;
		const Img& n = *normals (name);
		const unsigned char* p = n.data () + 4 * (1 * n.width () + n.width () / 2 - 1);
		const double x = p[0] / 127.5 - 1.0, y = p[1] / 127.5 - 1.0;
		// Normale +Z : la bitangente vaut w (-t.y, t.x).
		const float* t = m.GetVertexTangents ().data ();
		EXPECT_LT (x * t[0] - y * t[3] * t[1], -0.3) << name;
		EXPECT_NEAR (x * t[1] + y * t[3] * t[0], 0.0, 0.02) << name;
	}
}

TEST_P (LegacyRelief, a_vertex_never_averages_two_opposite_bases)
{
	Mesh& m = *partNamed (m_vm, "Folded");
	EXPECT_EQ (m.GetNVertices (), 6u) << "la couture du miroir ne partage pas ses sommets";
	ASSERT_EQ (m.GetNTangents (), 6u);
	const std::vector<float>& t = m.GetVertexTangents ();
	std::set<float> signs;
	for (unsigned int f = 0; f < 2; ++f)
	{
		const size_t a = (size_t)m.GetFaceVertex (f, 0);
		for (int k = 1; k < 3; ++k)
			EXPECT_EQ (t[4 * a + 3], t[4 * (size_t)m.GetFaceVertex (f, k) + 3]);
		signs.insert (t[4 * a + 3]);
	}
	EXPECT_EQ (signs.size (), 2u);
	EXPECT_EQ (partNamed (m_vm, "Alone")->GetNVertices (), 4u);
}

TEST_P (LegacyRelief, the_relief_survives_a_glb_round_trip)
{
	const std::string glb = std::string ("./tu_max_") + GetParam () + ".glb";
	ASSERT_EQ (MeshIO::export_glb (*partNamed (m_vm, "Tight"), glb.c_str ()), 0);
	VMeshes back;
	const bool ok = VMeshesIO::load (back, glb.c_str ());
	std::remove (glb.c_str ());
	ASSERT_TRUE (ok);
	const auto* pbr = dynamic_cast<const MaterialPbr*> (back.GetMeshes ()[0]->GetMaterial (0));
	ASSERT_NE (pbr, nullptr);
	ASSERT_TRUE (pbr->HasMap (cgpbr::MapSlot::normal));
	const Img& a = *normals ("Tight");
	const Img& b = *pbr->GetMap (cgpbr::MapSlot::normal).image;
	ASSERT_EQ (a.width (), b.width ());
	ASSERT_EQ (a.height (), b.height ());
	EXPECT_EQ (std::memcmp (a.data (), b.data (), (size_t)4 * a.width () * a.height ()), 0);
	EXPECT_EQ (back.GetMeshes ()[0]->GetVertexTangents ()[3], partNamed (m_vm, "Tight")->GetVertexTangents ()[3]);
}

INSTANTIATE_TEST_SUITE_P (TEST_cgmesh_io_max, LegacyRelief, ::testing::Values ("legacy_relief_r1.max", "legacy_relief_r2.max"),
	[] (const ::testing::TestParamInfo<const char*>& info) { return std::string (info.param, 16); });

// ---------------------------------------------------------------------------
//  Plafonds : la couleur passe avant le relief
// ---------------------------------------------------------------------------

namespace {

struct Converted
{
	std::map<std::string, std::unique_ptr<Material>> materials;
	std::string err;

	bool has (const std::string& name, cgpbr::MapSlot slot)
	{
		const auto* pbr = dynamic_cast<const MaterialPbr*> (materials[name].get ());
		return pbr != nullptr && pbr->HasMap (slot);
	}
};

// Tous les materiaux de legacy_relief_limits.max, employes sur l'UV [0, 1]^2.
Converted convertWith (const cgmax::LegacyMaterials::Limits& limits)
{
	const char* path = "./test/data/max/legacy_relief_limits.max";
	Converted out;
	cgmax::Scene scene;
	EXPECT_TRUE (cgmax::loadScene (path, scene, out.err)) << out.err;
	::testing::internal::CaptureStderr ();
	cgmax::Reporter report ("test");
	cgmax::LegacyMaterials materials (scene, path, report, limits);
	for (int32_t i = 0; scene.object (i) != nullptr; ++i)
	{
		const unsigned int entry = materials.entryFor (i, 0, true);
		materials.extend (entry, 0.f, 0.f);
		materials.extend (entry, 1.f, 1.f);
	}
	materials.convert ();
	for (unsigned int e = 0; e < materials.size (); ++e)
	{
		auto m = materials.take (e);
		const std::string name = m->GetName ();
		out.materials[name] = std::move (m);
	}
	out.err = ::testing::internal::GetCapturedStderr ();
	return out;
}

const char* const kLimited[] = { "First", "Second", "Third", "Fourth", "Late" };

}  // namespace

TEST (TEST_cgmesh_io_max, a_relief_never_takes_the_place_of_a_colour)
{
	cgmax::LegacyMaterials::Limits limits;
	limits.baked = 5 * 16 + 8;      // les cinq couleurs, pas un relief de plus
	Converted c = convertWith (limits);
	for (const char* name : kLimited)
	{
		EXPECT_TRUE (c.has (name, cgpbr::MapSlot::base_color)) << name;
		EXPECT_FALSE (c.has (name, cgpbr::MapSlot::normal)) << name;
		EXPECT_NE (c.err.find (std::string ("\"") + name + "\", relief: texture budget exhausted"), std::string::npos) << c.err;
	}
}

TEST (TEST_cgmesh_io_max, the_same_relief_is_baked_once)
{
	cgmax::LegacyMaterials::Limits limits;
	limits.baked = 5 * 16 + 16;     // la place d'UN relief soft.png
	Converted c = convertWith (limits);
	for (const char* name : kLimited)
	{
		EXPECT_TRUE (c.has (name, cgpbr::MapSlot::base_color)) << name;
		EXPECT_EQ (c.has (name, cgpbr::MapSlot::normal), std::string (name) != "Second") << name;
	}
}

// Chaque point coute autant que son arbre a de cartes.
TEST (TEST_cgmesh_io_max, the_work_of_baking_is_bounded)
{
	cgmax::LegacyMaterials::Limits limits;
	limits.steps = 5 * 16 + 8;      // une carte par texel : les cinq couleurs, pas un relief de plus
	Converted c = convertWith (limits);
	for (const char* name : kLimited)
	{
		EXPECT_TRUE (c.has (name, cgpbr::MapSlot::base_color)) << name;
		EXPECT_FALSE (c.has (name, cgpbr::MapSlot::normal)) << name;
	}

	const char* path = "./test/data/max/legacy_mixed.max";
	std::string err;
	cgmax::Scene scene;
	ASSERT_TRUE (cgmax::loadScene (path, scene, err)) << err;
	const auto baked = [&] (const std::string& wanted, uint64_t steps, std::string& messages) {
		limits.steps = steps;
		::testing::internal::CaptureStderr ();
		cgmax::Reporter report ("test");
		bool textured = false;
		for (int32_t i = 0; scene.object (i) != nullptr; ++i)
		{
			const cgmax::ClassKey* k = scene.classOf ((size_t)i);
			if (!k || !k->is (0x250, 0, 0x0C00))
				continue;
			cgmax::LegacyMaterials materials (scene, path, report, limits);
			const unsigned int entry = materials.entryFor (i, 0, true);
			materials.extend (entry, 0.f, 0.f);
			materials.extend (entry, 1.f, 1.f);
			materials.convert ();
			const auto m = materials.take (entry);
			const auto* pbr = dynamic_cast<const MaterialPbr*> (m.get ());
			textured = textured || (m->GetName () == wanted && pbr && pbr->HasMap (cgpbr::MapSlot::base_color));
		}
		messages = ::testing::internal::GetCapturedStderr ();
		return textured;
	};
	// MixGrey : la mesure du masque, puis fusion, deux couches de deux cartes et masque sur 4 x 4.
	const uint64_t measure = 64 * 64, bake = 16 * (1 + 2 * 3 + 1);
	EXPECT_TRUE (baked ("MixGrey", measure + bake, err));
	EXPECT_FALSE (baked ("MixGrey", measure + bake - 1, err));
	EXPECT_NE (err.find ("material \"MixGrey\": texture budget exhausted, colour only"), std::string::npos) << err;
	EXPECT_FALSE (baked ("MixGrey", measure - 1, err));
	EXPECT_NE (err.find ("material \"MixGrey\": texture budget exhausted, first of its two materials used"), std::string::npos) << err;
	// MixGlass : la grille d'opacite compte aussi.
	const uint64_t glass = measure + 8 * 8 * (4 + 4) + 256 * 256 * 4;
	EXPECT_TRUE (baked ("MixGlass", glass, err));
	EXPECT_FALSE (baked ("MixGlass", glass - 1, err));
}

TEST (TEST_cgmesh_io_max, an_image_refused_to_the_relief_still_serves_the_colour)
{
	cgmax::LegacyMaterials::Limits limits;
	limits.decodedColour = 32;      // quad.png et soft.png, sans un pixel de reste
	limits.decodedRelief = 0;
	Converted c = convertWith (limits);
	EXPECT_FALSE (c.has ("First", cgpbr::MapSlot::normal));
	for (const char* name : kLimited)
		EXPECT_TRUE (c.has (name, cgpbr::MapSlot::base_color)) << name;

	// Lue d'abord pour le relief, soft.png passe au compte de la couleur : il reste
	// place pour rows.png, 32 pixels.
	limits.decodedRelief = 32;
	c = convertWith (limits);
	for (const char* name : kLimited)
	{
		EXPECT_TRUE (c.has (name, cgpbr::MapSlot::base_color)) << name;
		EXPECT_TRUE (c.has (name, cgpbr::MapSlot::normal)) << name;
	}
}

TEST (TEST_cgmesh_io_max, a_mesh_repeated_beyond_the_budget_is_refused)
{
	Mesh m;
	::testing::internal::CaptureStderr ();
	const int loaded = m.load ("./test/data/max/legacy_repeated.max");
	const std::string err = ::testing::internal::GetCapturedStderr ();
	EXPECT_NE (loaded, 0);
	EXPECT_EQ (m.GetNFaces (), 0u);
	EXPECT_NE (err.find ("too many triangles"), std::string::npos) << err;
}

// ---------------------------------------------------------------------------
//  Edit Mesh (max_legacy_edit_mesh.cpp)
// ---------------------------------------------------------------------------

namespace {

constexpr const char* kEditFile = "./test/data/max/legacy_edit_mesh.max";

constexpr const char* kModifierFile = "./test/data/max/legacy_modifiers.max";

// Un seul chargement du fichier par test : messages et maillages.
class LoadedFile : public ::testing::Test
{
protected:
	explicit LoadedFile (const char* file) : m_file (file) {}

	void SetUp () override
	{
		::testing::internal::CaptureStderr ();
		const bool ok = VMeshesIO::load (m_vm, m_file);
		m_err = ::testing::internal::GetCapturedStderr ();
		ASSERT_TRUE (ok) << m_err;
	}

	// Noeuds ecartes, chacun avec sa ligne.
	size_t skipped () const
	{
		size_t n = 0;
		for (size_t at = m_err.find ("\" skipped: "); at != std::string::npos; at = m_err.find ("\" skipped: ", at + 1))
			++n;
		return n;
	}
	void expectRefused (const std::string& node, const std::string& reason)
	{
		const std::string message = "node \"" + node + "\" skipped: " + reason + "\n";
		EXPECT_NE (m_err.find (message), std::string::npos) << message << m_err;
		EXPECT_EQ (partNamed (m_vm, node), nullptr);
	}

	VMeshes m_vm;
	std::string m_err;

private:
	const char* m_file;
};

class TEST_cgmesh_io_max_edit : public LoadedFile
{
protected:
	TEST_cgmesh_io_max_edit () : LoadedFile (kEditFile) {}
};

class TEST_cgmesh_io_max_modifiers : public LoadedFile
{
protected:
	TEST_cgmesh_io_max_modifiers () : LoadedFile (kModifierFile) {}
};

class EditMeshEffect : public TEST_cgmesh_io_max_edit, public ::testing::WithParamInterface<const char*> {};

struct Refusal { const char* node; const char* reason; };

void PrintTo (const Refusal& r, std::ostream* out) { *out << r.node; }

class EditMeshRefusal : public TEST_cgmesh_io_max_edit, public ::testing::WithParamInterface<Refusal> {};

class ModifierEffect : public TEST_cgmesh_io_max_modifiers, public ::testing::WithParamInterface<const char*> {};
class ModifierRefusal : public TEST_cgmesh_io_max_modifiers, public ::testing::WithParamInterface<Refusal> {};

}  // namespace

// "X" porte l'Edit Mesh, "X=" le maillage attendu : memes positions, normales (donc
// groupes de lissage), UV, faces et materiaux.
TEST_P (EditMeshEffect, gives_the_expected_mesh)
{
	Mesh* actual = partNamed (m_vm, GetParam ());
	Mesh* expected = partNamed (m_vm, std::string (GetParam ()) + "=");
	ASSERT_TRUE (actual && expected) << m_err;
	EXPECT_EQ (actual->GetVertices (), expected->GetVertices ());
	EXPECT_EQ (actual->GetVertexNormals (), expected->GetVertexNormals ());
	EXPECT_EQ (actual->GetTextureCoordinates (), expected->GetTextureCoordinates ());
	ASSERT_EQ (actual->GetNFaces (), expected->GetNFaces ());
	for (unsigned int f = 0; f < expected->GetNFaces (); ++f)
	{
		for (int k = 0; k < 3; ++k)
			EXPECT_EQ (actual->GetFaceVertex (f, k), expected->GetFaceVertex (f, k)) << f;
		EXPECT_EQ (actual->GetMaterial ((unsigned int)actual->FaceAt (f)->GetMaterialId ())->GetName (),
		           expected->GetMaterial ((unsigned int)expected->FaceAt (f)->GetMaterialId ())->GetName ()) << f;
	}
}

INSTANTIATE_TEST_SUITE_P (TEST_cgmesh_io_max, EditMeshEffect,
	::testing::Values ("Selection", "Moved", "Turned", "Painted", "OneGroup", "Deleted", "Trimmed", "Regrouped", "Attached", "AttachedBare",
	                   "Split", "Stacked", "Nested", "Flags0", "Flags40", "Flags4000000", "Flags4000040", "Flags4000100", "Flags14000140",
	                   "MarkedIds", "LevelThree", "Named", "NamedSets", "Unused", "UnusedBelow"),
	[] (const ::testing::TestParamInfo<const char*>& info) { return std::string (info.param); });

// L'objet est ecarte, avec le noeud et le motif, et jamais rendu sous sa forme de base.
TEST_P (EditMeshRefusal, drops_the_node_and_says_why)
{
	expectRefused (GetParam ().node, GetParam ().reason);
}

INSTANTIATE_TEST_SUITE_P (TEST_cgmesh_io_max, EditMeshRefusal, ::testing::Values (
	Refusal { "Bend", "modifier(s) \"Bend\" not converted" },
	Refusal { "BendOverEdit", "modifier(s) \"Bend\" not converted" },
	Refusal { "EditOverDummy", "base object \"Dummy\" not converted" },
	Refusal { "BendOverDummy", "modifier(s) \"Bend\" and base object \"Dummy\" not converted" },
	Refusal { "OddModifier", "Edit Mesh: unknown block 0x0110 in 0x39bf" },
	Refusal { "LostContext", "inconsistent modifier stack" },
	Refusal { "Cyclic", "modifier stack too deep or cyclic" },
	Refusal { "CyclicBare", "modifier stack too deep or cyclic" },
	Refusal { "TooManyBlocks", "modifier stack too deep or cyclic" },
	Refusal { "TooDeep", "modifier stack too deep or cyclic" },
	Refusal { "UnknownTopology", "Edit Mesh: unknown block 0x2799 in 0x2765" },
	Refusal { "UnknownData", "Edit Mesh: unknown block 0x2799 in 0x2512" },
	Refusal { "UnknownFlags", "Edit Mesh: unknown flags in block 0x2513" },
	Refusal { "UnseenFlags", "Edit Mesh: unknown flags in block 0x2513" },
	Refusal { "UnusedWithMoves", "Edit Mesh: unknown block 0x3000 in 0x2512" },
	Refusal { "UnusedWithTopology", "Edit Mesh: unknown block 0x3010 in 0x2765" },
	Refusal { "AttributeBit27", "Edit Mesh: unknown face attributes in block 0x2830" },
	Refusal { "UnknownKind", "Edit Mesh: unknown value in block 0x2740" },
	Refusal { "UnknownAttributes", "Edit Mesh: unknown face attributes in block 0x2830" },
	Refusal { "NoTopology", "Edit Mesh: missing block 0x2765" },
	Refusal { "OtherVertices", "Edit Mesh: made for another mesh" },
	Refusal { "OtherFaces", "Edit Mesh: made for another mesh" },
	Refusal { "RaggedMoves", "Edit Mesh: inconsistent size of block 0x2760" },
	Refusal { "ShortMoves", "Edit Mesh: block 0x2760 does not match the edited mesh" },
	Refusal { "WrongVertexCount", "Edit Mesh: block 0x3000 does not match the edited mesh" },
	Refusal { "ShortCorners", "Edit Mesh: block 0x2780 does not match the edited mesh" },
	Refusal { "WrongFaceCount", "Edit Mesh: block 0x3010 does not match the edited mesh" },
	Refusal { "ShortGroups", "Edit Mesh: block 0x2840 does not match the edited mesh" },
	Refusal { "ShortIds", "Edit Mesh: block 0x2830 does not match the edited mesh" },
	Refusal { "TwoForms", "Edit Mesh: exactly one of blocks 0x3010 and 0x2780 expected" },
	Refusal { "NoForm", "Edit Mesh: exactly one of blocks 0x3010 and 0x2780 expected" },
	Refusal { "BadClone", "Edit Mesh: index out of range in block 0x2770" },
	Refusal { "BadVertexRank", "Edit Mesh: index out of range in block 0x2790" },
	Refusal { "BadFaceRank", "Edit Mesh: index out of range in block 0x2800" },
	Refusal { "BadCorner", "Edit Mesh: index out of range in block 0x2780 or 0x2781" },
	Refusal { "BadUvCorner", "Edit Mesh: index out of range in block 0x2780 or 0x2781" },
	Refusal { "BadNewCorner", "Edit Mesh: index out of range in block 0x2775 or 0x2776" },
	Refusal { "BadNewUv", "Edit Mesh: index out of range in block 0x2775 or 0x2776" },
	Refusal { "Renumbered", "Edit Mesh: face corner left unchanged although vertices were renumbered" },
	Refusal { "UvAfterDelete", "Edit Mesh: block 0x2781 together with deleted faces" },
	Refusal { "UvOnBare", "Edit Mesh: UV edits on a mesh without UVs" },
	Refusal { "NewFaceWithoutUv", "Edit Mesh: UVs of the created faces do not match the mesh" },
	Refusal { "NotFinite", "non-finite coordinates" },
	Refusal { "AllDeleted", "mesh without faces once edited" },
	Refusal { "BadBaseUv", "index out of range in the base mesh" },
	Refusal { "AllOnes", "Edit Mesh: unknown face attributes in block 0x2830" },
	Refusal { "OtherMatrixFlags", "Edit Mesh: missing or invalid block 0x2510" },
	Refusal { "LongMatrix", "Edit Mesh: missing or invalid block 0x2510" },
	Refusal { "NoMatrix", "Edit Mesh: missing or invalid block 0x2510" },
	Refusal { "ShortBox", "Edit Mesh: missing or invalid block 0x2511" },
	Refusal { "FullInner", "Edit Mesh: missing or invalid block 0x39bf" },
	Refusal { "NoInner", "Edit Mesh: missing or invalid block 0x39bf" },
	Refusal { "LeafInner", "Edit Mesh: missing or invalid block 0x39bf" },
	Refusal { "LongLevel", "Edit Mesh: missing or invalid block 0x2800 in the modifier" },
	Refusal { "OtherLevel", "Edit Mesh: missing or invalid block 0x2800 in the modifier" },
	Refusal { "CrowdedModifier", "Edit Mesh: too many blocks in the modifier or its context" },
	Refusal { "CrowdedContext", "Edit Mesh: too many blocks in the modifier or its context" },
	Refusal { "NamedEdges", "Edit Mesh: unknown block 0x2807 in 0x0012" },
	Refusal { "NamedEdgeBits", "Edit Mesh: unknown block 0x2847 in 0x2512" },
	Refusal { "RepeatedBlock", "Edit Mesh: repeated block 0x2765" },
	Refusal { "OddStack", "unknown block 0x2502 in the modifier stack" },
	Refusal { "FullEnd", "unknown block 0x2501 in the modifier stack" },
	Refusal { "NoReferences", "modifier stack without references" },
	Refusal { "NoBase", "missing or truncated base mesh" },
	Refusal { "ShortBase", "missing or truncated base mesh" },
	Refusal { "ShortBaseVertices", "missing or truncated base mesh" },
	Refusal { "ShortBaseUv", "inconsistent UVs in the base mesh" },
	Refusal { "ShortBaseUvFaces", "inconsistent UVs in the base mesh" }),
	[] (const ::testing::TestParamInfo<Refusal>& info) { return std::string (info.param.node); });

// Tout noeud du fichier a un test : un cas ajoute au generateur ne passe pas inapercu.
TEST_F (TEST_cgmesh_io_max_edit, every_node_is_either_converted_or_refused)
{
	EXPECT_EQ (m_vm.GetNMeshes (), 50u) << "25 effets et leur double attendu";
	EXPECT_EQ (skipped (), 68u) << m_err;
	const std::string note = ": Edit Mesh: smoothing groups of 1 face(s) not stored, those before the edit used";
	EXPECT_NE (m_err.find ("node \"Deleted\"" + note + " although it changes others\n"), std::string::npos) << m_err;
	EXPECT_NE (m_err.find ("node \"Trimmed\"" + note + "\n"), std::string::npos) << m_err;
	EXPECT_EQ (m_err.find ("node \"Regrouped\""), std::string::npos) << m_err;
	EXPECT_EQ (m_err.find ("\"?\""), std::string::npos) << m_err;
}

TEST (TEST_cgmesh_io_max, an_edited_mesh_repeated_beyond_the_budget_is_refused)
{
	Mesh m;
	::testing::internal::CaptureStderr ();
	const int loaded = m.load ("./test/data/max/legacy_repeated_edit.max");
	const std::string err = ::testing::internal::GetCapturedStderr ();
	EXPECT_NE (loaded, 0);
	EXPECT_NE (err.find ("too many triangles"), std::string::npos) << err;
}

namespace {

// Scene en memoire dont tous les noeuds designent le meme objet.
struct SharedObject
{
	enum : uint16_t { node, mesh, editMesh, foreignModifier, foreignObject, derived = 0x2032 };

	SharedObject ()
	{
		scene.release = cgmax::Release::r2;
		scene.classes = { { 1, 0, 0x0001, "Node" }, { 9, 0, 0x0010, "MeshObject" }, { 0x50, 0, 0x0810, "Edit Mesh" },
		                  { 0x123, 0, 0x0810, "Bend" }, { 0x123, 0, 0x0010, "Blob" } };
	}
	cgmax::Chunk block (uint16_t id, const std::vector<int32_t>& words)
	{
		m_bytes.emplace_back ();
		for (int32_t w : words)
			for (int shift = 0; shift < 32; shift += 8)
				m_bytes.back ().push_back ((uint8_t)((uint32_t)w >> shift));
		cgmax::Chunk c;
		c.id = id;
		c.data = m_bytes.back ().data ();
		c.size = m_bytes.back ().size ();
		return c;
	}
	static cgmax::Chunk group (uint16_t id, std::vector<cgmax::Chunk> children)
	{
		cgmax::Chunk c;
		c.id = id;
		c.container = true;
		c.children = std::move (children);
		return c;
	}
	int32_t add (cgmax::Chunk object)
	{
		scene.objects.push_back (std::move (object));
		return (int32_t)scene.objects.size () - 1;
	}
	// Pile de `count` fois le meme modificateur.
	int32_t stack (int32_t modifier, const cgmax::Chunk& context, int32_t base, size_t count = 1)
	{
		std::vector<int32_t> refs (count, modifier);
		refs.push_back (base);
		std::vector<cgmax::Chunk> children { block (0x2034, refs) };
		children.insert (children.end (), count, context);
		children.push_back (block (0x2501, {}));
		return add (group (derived, std::move (children)));
	}
	// Lit la scene avec `count` noeuds sur `object` : messages et secondes.
	std::pair<std::string, double> read (int32_t object, size_t count, int32_t transform = -1, int32_t material = -1)
	{
		const cgmax::Chunk one = group (node, { block (0x2034, { transform, object, -1, material }) });
		scene.objects.insert (scene.objects.end (), count, one);
		return read ();
	}
	std::pair<std::string, double> read (const char* file = "shared")
	{
		cgmax::Reporter report ("test");
		cgmax::LegacyModel model;
		::testing::internal::CaptureStderr ();
		const auto start = std::chrono::steady_clock::now ();
		cgmax::readLegacyScene (scene, file, report, model);
		const std::chrono::duration<double> spent = std::chrono::steady_clock::now () - start;
		return { ::testing::internal::GetCapturedStderr (), spent.count () };
	}

	cgmax::Scene scene;

private:
	std::deque<std::vector<uint8_t>> m_bytes;
};

// Borne large : le travail attendu tient en une fraction de seconde, celui qu'elle
// interdit prend des dizaines de secondes.
constexpr double kSeconds = 8.0;
constexpr size_t kCrowd = 600000;

}  // namespace

// Un objet couteux a parcourir ou a nommer n'est pas paye a chaque noeud.
TEST (TEST_cgmesh_io_max, a_long_class_name_is_not_copied_for_every_node)
{
	{
		SharedObject s;
		s.scene.classes[SharedObject::foreignModifier].name.assign (4000000, 'A');
		const int32_t base = s.add (SharedObject::group (SharedObject::mesh, {}));
		const int32_t modifier = s.add (SharedObject::group (SharedObject::foreignModifier, {}));
		const auto run = s.read (s.stack (modifier, SharedObject::group (0x2500, {}), base, 64), 2000);
		EXPECT_NE (run.first.find ("modifier(s) \"AAAA"), std::string::npos) << run.first;
		EXPECT_LT (run.second, kSeconds);
	}
	{
		SharedObject s;
		s.scene.classes[SharedObject::foreignObject].name.assign (4000000, 'A');
		const auto run = s.read (s.add (SharedObject::group (SharedObject::foreignObject, {})), 100000);
		EXPECT_NE (run.first.find ("100000 node(s) with object class \"AAAA"), std::string::npos) << run.first;
		EXPECT_LT (run.second, kSeconds);
	}
}

TEST (TEST_cgmesh_io_max, crowded_objects_are_not_scanned_for_every_node)
{
	const std::vector<cgmax::Chunk> crowd (kCrowd, SharedObject::group (0x7777, {}));
	const std::vector<cgmax::Chunk> none;
	enum Crowded { context, modifier, base, plain };
	for (const Crowded where : { context, modifier, base, plain })
	{
		SCOPED_TRACE (where);
		SharedObject s;
		const auto in = [&] (Crowded c) { return where == c ? crowd : none; };
		const int32_t mesh = s.add (SharedObject::group (SharedObject::mesh, where == plain ? crowd : in (base)));
		int32_t object = mesh;
		if (where != plain)
		{
			const int32_t edit = s.add (SharedObject::group (SharedObject::editMesh, in (modifier)));
			object = s.stack (edit, SharedObject::group (0x2500, in (context)), mesh);
		}
		const auto run = s.read (object, 20000);
		const char* const reason = where == context || where == modifier ? "too many blocks in the modifier or its context" :
		                           where == base ? "missing or truncated base mesh" : "skipped: ";
		EXPECT_NE (run.first.find (reason), std::string::npos) << run.first;
		EXPECT_LT (run.second, kSeconds);
	}
}

// Mesurer une pile coute son nombre de blocs : la mesure s'arrete au plafond.
TEST (TEST_cgmesh_io_max, the_budget_is_not_measured_past_its_limit)
{
	SharedObject s;
	const int32_t mesh = s.add (SharedObject::group (SharedObject::mesh, {}));
	const int32_t edit = s.add (SharedObject::group (SharedObject::editMesh, {}));
	const cgmax::Chunk data = SharedObject::group (0x2512, std::vector<cgmax::Chunk> (kCrowd, SharedObject::group (0x7777, {})));
	const auto run = s.read (s.stack (edit, SharedObject::group (0x2500, { data }), mesh), 20000);
	EXPECT_NE (run.first.find ("too many triangles"), std::string::npos) << run.first;
	EXPECT_LT (run.second, kSeconds);
}

// Chaque etage recopie le maillage qu'il recoit : au-dela du premier, cela compte comme
// repete, elements crees par les etages precedents compris.
TEST (TEST_cgmesh_io_max, every_stage_of_a_stack_is_charged)
{
	cgmax::Scene scene;
	std::string err;
	ASSERT_TRUE (cgmax::loadScene (kEditFile, scene, err)) << err;
	int found = 0;
	for (const cgmax::Chunk& node : scene.objects)
	{
		const std::string name = cgmax::utf16ToUtf8 (node.find (0x0962));
		if (name != "Stacked" && name != "Nested" && name != "Attached")
			continue;
		++found;
		cgmax::ModifierStack stack;
		ASSERT_TRUE (cgmax::readModifierStack (scene, cgmax::slotReferences (node).at (1), stack, err)) << name << err;
		const cgmax::StackCost cost = cgmax::costOf (stack, cgmax::sizeOf (cgmax::meshBlocks (*scene.object (stack.base))));
		EXPECT_EQ (stack.entries.size (), name == "Attached" ? 1u : 2u) << name;
		if (name == "Attached")
		{
			EXPECT_EQ (cost.faces, 24u) << "6 sommets recus, 13 blocs, 5 pour leurs octets";
		}
		EXPECT_EQ (cost.repeated, name == "Attached" ? 0u : cgmax::kStageCost + 8u) << name << " : 6 sommets de la base, 2 crees";
	}
	EXPECT_EQ (found, 3);
}

namespace {

// Lignes de `err` portant un motif propre aux Edit Mesh.
std::set<std::string> editMeshLines (const std::string& err)
{
	std::set<std::string> lines;
	std::istringstream in (err);
	for (std::string line; std::getline (in, line);)
		if (line.find ("Edit Mesh: ") != std::string::npos)
			lines.insert (line);
	return lines;
}

}  // namespace

// Un etage recoit les sommets, faces et UV crees sous lui, chacun compte seul.
TEST (TEST_cgmesh_io_max, elements_created_by_a_stage_are_charged_to_the_next)
{
	const std::pair<uint16_t, size_t> created[] = { { 0x2770, 1 }, { 0x2771, 3 }, { 0x2772, 3 }, { 0x2775, 5 } };   // id, mots par element
	for (const auto& c : created)
	{
		SCOPED_TRACE (c.first);
		SharedObject s;
		const cgmax::Chunk topology = SharedObject::group (0x2765, { s.block (c.first, std::vector<int32_t> (10 * c.second)) });
		const cgmax::Chunk context = SharedObject::group (0x2500, { SharedObject::group (0x2512, { topology }) });
		cgmax::ModifierStack stack;
		stack.entries = { { &context, &context }, { &context, &context } };
		EXPECT_EQ (cgmax::costOf (stack, cgmax::MeshSize ()).repeated, cgmax::kStageCost + 10u);
	}
}

TEST (TEST_cgmesh_io_max, damaged_edit_meshes_do_not_crash)
{
	const std::string bytes = fileBytes (kEditFile);
	ASSERT_FALSE (bytes.empty ());
	const std::string tmp = "./test/data/max/__damaged_edit__.max";
	const auto load = [] (Mesh& m, const char* path, std::set<std::string>& lines) {
		::testing::internal::CaptureStderr ();
		const bool ok = m.load (path) == 0;
		lines = editMeshLines (::testing::internal::GetCapturedStderr ());
		return ok;
	};
	std::set<std::string> healthy, lines;
	{
		Mesh m;
		ASSERT_TRUE (load (m, kEditFile, healthy));
	}
	int loaded = 0, changed = 0;
	for (size_t n = 0; n < bytes.size (); n += 331)
	{
		std::string damaged = bytes;
		damaged[n] = (char)(damaged[n] ^ 0xFF);
		{
			std::ofstream out (tmp, std::ios::binary | std::ios::trunc);
			out.write (damaged.data (), (std::streamsize)damaged.size ());
		}
		Mesh m;
		if (!load (m, tmp.c_str (), lines))
			continue;
		++loaded;
		changed += lines != healthy;
		for (unsigned int f = 0; f < m.GetNFaces (); ++f)
			for (int k = 0; k < 3; ++k)
				EXPECT_LT ((unsigned int)m.GetFaceVertex (f, k), m.GetNVertices ());
	}
	EXPECT_GT (loaded, 50);
	EXPECT_GT (changed, 15) << "les alterations doivent atteindre les donnees d'edition";
	std::remove (tmp.c_str ());
}

// ---------------------------------------------------------------------------
//  XForm, UVW Map et primitives (max_legacy_transform.cpp, max_legacy_primitives.cpp)
// ---------------------------------------------------------------------------

// Coin par coin : position, normale (donc groupes de lissage), UV, et materiau de la face.
TEST_P (ModifierEffect, gives_the_expected_mesh)
{
	Mesh* actual = partNamed (m_vm, GetParam ());
	Mesh* expected = partNamed (m_vm, std::string (GetParam ()) + "=");
	ASSERT_TRUE (actual && expected) << m_err;
	ASSERT_EQ (actual->GetNFaces (), expected->GetNFaces ());
	ASSERT_EQ (actual->GetTextureCoordinates ().empty (), expected->GetTextureCoordinates ().empty ());
	const auto expectNear = [] (const std::vector<float>& a, unsigned int i, const std::vector<float>& b, unsigned int j, unsigned int n) {
		for (unsigned int c = 0; c < n; ++c)
			EXPECT_NEAR (a[n * i + c], b[n * j + c], 3e-5f) << c;
	};
	for (unsigned int f = 0; f < expected->GetNFaces (); ++f)
	{
		SCOPED_TRACE (f);
		for (int k = 0; k < 3; ++k)
		{
			const unsigned int i = (unsigned int)actual->GetFaceVertex (f, k), j = (unsigned int)expected->GetFaceVertex (f, k);
			expectNear (actual->GetVertices (), i, expected->GetVertices (), j, 3);
			expectNear (actual->GetVertexNormals (), i, expected->GetVertexNormals (), j, 3);
			if (!expected->GetTextureCoordinates ().empty ())
				expectNear (actual->GetTextureCoordinates (), i, expected->GetTextureCoordinates (), j, 2);
		}
		EXPECT_EQ (actual->GetMaterial ((unsigned int)actual->FaceAt (f)->GetMaterialId ())->GetName (),
		           expected->GetMaterial ((unsigned int)expected->FaceAt (f)->GetMaterialId ())->GetName ());
	}
}

INSTANTIATE_TEST_SUITE_P (TEST_cgmesh_io_max, ModifierEffect,
	::testing::Values ("Shifted", "Rotated", "Scaled", "Composed", "Linear", "NoisyScale", "Twice", "EditedAfter", "NearBox", "OtherRange", "NamedXForm", "Uneven", "UnevenZ", "MirroredThrough",
	                   "MirroredUneven", "MirroredTwice", "MirroredThenEdited", "MirroredThenTurned", "MirroredThenTrimmed", "XFormOverEdit", "SmoothTurn", "TcbMove", "Pressed", "Leaning",
	                   "MirroredSliver", "SelectedThenWhole", "SelectedThenEmpty", "MirroredNode", "MirroredNormalNode",
	                   "NormalFlip", "NormalTwice", "MirroredThenNormal", "NormalThenMoved", "NormalThenShifted",
	                   "Smoothed", "SmoothedOver", "SmoothedPartly",
	                   "Mapped", "MappedBetween", "MappedOwn", "Box", "BoxBare", "BoxLongVersion", "Tube", "TubeSwapped", "TubeTriangle", "TubeEdited", "TubeEditedFine", "BoxMoved", "BoxEdited", "BoxReplaced", "BoxReplacedBare",
	                   "BoxDown", "BoxCut", "BoxCutDown", "BoxCutMoved", "BoxDownEdited",
	                   "Cylinder", "CylinderDown", "CylinderTriangle", "CylinderCaps", "CylinderCut", "CylinderFirst", "CylinderEdited", "CylinderUnderMap", "CylinderRepainted",
	                   "Sphere", "SphereUneven", "SphereSmallest", "SpherePlain", "SphereEdited"),
	[] (const ::testing::TestParamInfo<const char*>& info) { return std::string (info.param); });

TEST_P (ModifierRefusal, drops_the_node_and_says_why)
{
	expectRefused (GetParam ().node, GetParam ().reason);
}

INSTANTIATE_TEST_SUITE_P (TEST_cgmesh_io_max, ModifierRefusal, ::testing::Values (
	Refusal { "Centred", "XForm: centre away from the origin of the object" },
	Refusal { "WithMatrix", "XForm: unknown block 0x2510 in 0x2500" },
	Refusal { "Animated", "XForm: animated transform" },
	Refusal { "AnimatedTurn", "XForm: animated transform" },
	Refusal { "Mirrored", "XForm: scale of mixed signs" },
	Refusal { "MirroredTwoAxes", "XForm: scale of mixed signs" },
	Refusal { "MirroredXY", "XForm: scale of mixed signs" },
	Refusal { "LongAxis", "XForm: invalid scale axis" },
	Refusal { "NullAxis", "XForm: invalid scale axis" },
	Refusal { "Flattened", "XForm: null scale" },
	Refusal { "FlattenedOneAxis", "XForm: null scale" },
	Refusal { "ShrunkOneAxis", "XForm: scale out of range" },
	Refusal { "SwollenMirror", "XForm: scale out of range" },
	Refusal { "LowBox", "XForm: made for another mesh" },
	Refusal { "HighBox", "XForm: made for another mesh" },
	Refusal { "NanBox", "XForm: made for another mesh" },
	Refusal { "NanMove", "XForm: non-finite transform" },
	Refusal { "InfiniteScale", "XForm: non-finite transform" },
	Refusal { "NanScaleAxis", "XForm: non-finite transform" },
	Refusal { "NullTurn", "XForm: invalid rotation" },
	Refusal { "LongTurn", "XForm: invalid rotation" },
	Refusal { "Overflowing", "XForm: scale out of range" },
	Refusal { "Shrunk", "XForm: scale out of range" },
	Refusal { "Swollen", "XForm: scale out of range" },
	Refusal { "OverflowingTwice", "non-finite coordinates" },
	Refusal { "Odd2035", "XForm: missing or unknown block 0x2035" },
	Refusal { "No2035", "XForm: missing or unknown block 0x2035" },
	Refusal { "Odd2500", "XForm: missing or unknown block 0x2500" },
	Refusal { "No2500", "XForm: missing or unknown block 0x2500" },
	Refusal { "Odd3002", "XForm: missing or unknown block 0x3002" },
	Refusal { "No3002", "XForm: missing or unknown block 0x3002" },
	Refusal { "Odd3003", "XForm: missing or unknown block 0x3003" },
	Refusal { "No3003", "XForm: missing or unknown block 0x3003" },
	Refusal { "Odd7230", "XForm: missing or unknown block 0x7230" },
	Refusal { "No7230", "XForm: missing or unknown block 0x7230" },
	Refusal { "Odd7231", "XForm: missing or unknown block 0x7231" },
	Refusal { "No7231", "XForm: missing or unknown block 0x7231" },
	Refusal { "OddRange", "XForm: missing or unknown block 0x2500" },
	Refusal { "TwoLists", "inconsistent modifier stack" },
	Refusal { "BothLists", "inconsistent modifier stack" },
	Refusal { "RaggedList", "inconsistent modifier stack" },
	Refusal { "EmptyList", "inconsistent modifier stack" },
	Refusal { "SparseCount", "inconsistent modifier stack" },
	Refusal { "SparseDouble", "inconsistent modifier stack" },
	Refusal { "SparseTwice", "inconsistent modifier stack" },
	Refusal { "SparseOutside", "inconsistent modifier stack" },
	Refusal { "SparseRagged", "inconsistent modifier stack" },
	Refusal { "SparseEmpty", "inconsistent modifier stack" },
	Refusal { "TwoEnds", "inconsistent modifier stack" },
	Refusal { "NoEnd", "inconsistent modifier stack" },
	Refusal { "XFormFlags", "XForm: unknown flags in block 0x2513" },
	Refusal { "XFormShortBox", "XForm: missing or invalid block 0x2511 or 0x2513" },
	Refusal { "XFormShortFlags", "XForm: missing or invalid block 0x2511 or 0x2513" },
	Refusal { "XFormContextBlock", "XForm: unknown block 0x2599 in 0x2500" },
	Refusal { "XFormOwnBlock", "XForm: too many blocks in the modifier or its context" },
	Refusal { "XFormFullHeader", "XForm: missing or invalid block 0x39bf" },
	Refusal { "XFormFewReferences", "XForm: missing or invalid references" },
	Refusal { "XFormThirdReference", "XForm: missing or invalid references" },
	Refusal { "ShortPrs", "XForm: missing or invalid references" },
	Refusal { "NoController", "XForm: unknown controller" },
	Refusal { "OddPosition", "XForm: unknown controller" },
	Refusal { "OddTurn", "XForm: unknown controller" },
	Refusal { "OddScale", "XForm: unknown controller" },
	Refusal { "OddCentre", "XForm: unknown controller" },
	Refusal { "OddPrs", "XForm: unknown block 0x7232 in 0x0004" },
	Refusal { "LinkedController", "XForm: missing or unknown block 0x2035" },
	Refusal { "ControllerBlock", "XForm: unknown block 0x2599 in 0x001c" },
	Refusal { "ShortValue", "XForm: missing or invalid controller value 0x2505" },
	Refusal { "NanVertex", "XForm: non-finite coordinates" },
	Refusal { "XFormAfterEdit", "XForm: applied to a selection of an Edit Mesh" },
	Refusal { "XFormOnStaleBox", "XForm: made for another mesh" },
	Refusal { "XFormAfterEmptied", "mesh without faces once edited" },
	Refusal { "MapFlags", "UVW Map: unknown flags in block 0x2513" },
	Refusal { "MapMatrix", "UVW Map: missing or invalid block 0x2510 or 0x2511" },
	Refusal { "MapBox", "UVW Map: missing or invalid block 0x2510 or 0x2511" },
	Refusal { "MapContextBlock", "UVW Map: unknown block 0x2512 in 0x2500" },
	Refusal { "MapHeader", "UVW Map: missing or invalid block 0x39bf" },
	Refusal { "MapOwnBlock", "UVW Map: unknown block 0x2800 in 0x0015" },
	Refusal { "MapText", "UVW Map: invalid block 0x0100" },
	Refusal { "NormalFlags", "Normal: unknown flags in block 0x2513" },
	Refusal { "NormalMatrix", "Normal: missing or invalid block 0x2510 or 0x2511" },
	Refusal { "NormalText", "Normal: too many blocks in the modifier or its context" },
	Refusal { "NormalThenCorners", "Edit Mesh: face corners edited over a Normal" },
	Refusal { "NormalThenUvs", "Edit Mesh: face corners edited over a Normal" },
	Refusal { "NormalUnify", "Normal: unknown settings" },
	Refusal { "NormalNoFlip", "Normal: unknown settings" },
	Refusal { "NormalOff", "Normal: unknown flags in block 0x2513" },
	Refusal { "NormalVersion", "Normal: unknown version of the parameters" },
	Refusal { "NormalNoBlock", "Normal: missing parameters" },
	Refusal { "NormalOnSelection", "Normal: applied to a selection of an Edit Mesh" },
	Refusal { "NormalTextOnly", "Normal: unknown block 0x0100 in 0x001d" },
	Refusal { "NormalThenMirrored", "XForm: mirror over a Normal" },
	Refusal { "MirroredThenDetached", "Edit Mesh: face corners replaced over a mirror" },
	Refusal { "MirroredThenWelded", "Edit Mesh: face corners replaced over a mirror" },
	Refusal { "SmoothFlags", "Smooth: unknown flags in block 0x2513" },
	Refusal { "SmoothMatrix", "Smooth: missing or invalid block 0x2510 or 0x2511" },
	Refusal { "UvOnKeptBox", "Edit Mesh: UVs of the created faces do not match the mesh" },
	Refusal { "PartlyReplaced", "Edit Mesh: UVs of the created faces do not match the mesh" },
	Refusal { "BoxNegativeWidth", "Box: dimension negative, null or out of range" },
	Refusal { "BoxNegativeLength", "Box: dimension negative, null or out of range" },
	Refusal { "BoxFlat", "Box: dimension negative, null or out of range" },
	Refusal { "BoxNan", "Box: dimension negative, null or out of range" },
	Refusal { "BoxInfinite", "Box: height null or out of range" },
	Refusal { "BoxNoHeight", "Box: height null or out of range" },
	Refusal { "BoxNanHeight", "Box: height null or out of range" },
	Refusal { "BoxDeep", "Box: height null or out of range" },
	Refusal { "BoxHuge", "Box: dimension negative, null or out of range" },
	Refusal { "BadBoxUnderMap", "Box: dimension negative, null or out of range" },
	Refusal { "BoxSegments3", "Box: number of segments out of range" },
	Refusal { "BoxSegments4", "Box: number of segments out of range" },
	Refusal { "BoxSegments5", "Box: number of segments out of range" },
	Refusal { "BoxCrowded", "Box: too many faces" },
	Refusal { "BoxCutEdited", "Box: unknown vertex order under an Edit Mesh" },
	Refusal { "BoxMapped", "Box: generated mapping coordinates" },
	Refusal { "BoxAnimated", "Box: parameter 1 animated or of unknown type" },
	Refusal { "BoxOddType", "Box: parameter 0 animated or of unknown type" },
	Refusal { "BoxLongValue", "Box: parameter 2 animated or of unknown type" },
	Refusal { "BoxFew", "Box: unexpected number of parameters" },
	Refusal { "BoxMany", "Box: unexpected number of parameters" },
	Refusal { "BoxTwice", "Box: invalid parameter list" },
	Refusal { "BoxRank", "Box: invalid parameter list" },
	Refusal { "BoxCount", "Box: unknown version of the parameters" },
	Refusal { "BoxVersion", "Box: unknown version of the parameters" },
	Refusal { "BoxVersionSize", "Box: unknown version of the parameters" },
	Refusal { "BoxHighVersion", "Box: unknown version of the parameters" },
	Refusal { "BoxSpacer", "Box: parameter 0 animated or of unknown type" },
	Refusal { "BoxExtra", "Box: parameter 0 animated or of unknown type" },
	Refusal { "BoxNoBlock", "Box: missing parameters" },
	Refusal { "BoxOwnBlock", "Box: unknown block 0x2599 in 0x0016" },
	Refusal { "BoxNoReference", "Box: missing or invalid references" },
	Refusal { "TubeEqual", "Tube: equal radii" },
	Refusal { "TubeNegative", "Tube: dimension negative, null or out of range" },
	Refusal { "TubeSolid", "Tube: dimension negative, null or out of range" },
	Refusal { "TubeDown", "Tube: dimension negative, null or out of range" },
	Refusal { "TubeTwoSides", "Tube: number of sides out of range" },
	Refusal { "TubeCrowded", "Tube: number of sides out of range" },
	Refusal { "TubeHostile", "Tube: number of sides out of range" },
	Refusal { "TubeSegments4", "Tube: several segments" },
	Refusal { "TubeSegments5", "Tube: several segments" },
	Refusal { "TubeFacets", "Tube: smoothing removed" },
	Refusal { "TubeSliced", "Tube: slice" },
	Refusal { "TubeFrom", "Tube: slice" },
	Refusal { "TubeTo", "Tube: slice" },
	Refusal { "TubeMapped", "Tube: generated mapping coordinates" },
	Refusal { "TubeSmoothType", "Tube: parameter 6 animated or of unknown type" },
	Refusal { "CylinderNegative", "Cylinder: radius negative, null or out of range" },
	Refusal { "CylinderThin", "Cylinder: radius negative, null or out of range" },
	Refusal { "CylinderNan", "Cylinder: radius negative, null or out of range" },
	Refusal { "CylinderFlat", "Cylinder: height null or out of range" },
	Refusal { "CylinderInfinite", "Cylinder: height null or out of range" },
	Refusal { "CylinderNanHeight", "Cylinder: height null or out of range" },
	Refusal { "CylinderTwoSides", "Cylinder: number of sides out of range" },
	Refusal { "CylinderHostile", "Cylinder: number of sides out of range" },
	Refusal { "CylinderNoLevel", "Cylinder: number of segments out of range" },
	Refusal { "CylinderNoCap", "Cylinder: number of segments out of range" },
	Refusal { "CylinderManyCaps", "Cylinder: number of segments out of range" },
	Refusal { "CylinderManyLevels", "Cylinder: number of segments out of range" },
	Refusal { "CylinderCrowded", "Cylinder: too many faces" },
	Refusal { "CylinderFacets", "Cylinder: smoothing removed" },
	Refusal { "CylinderSliced", "Cylinder: slice" },
	Refusal { "CylinderFrom", "Cylinder: slice" },
	Refusal { "CylinderTo", "Cylinder: slice" },
	Refusal { "CylinderMapped", "Cylinder: generated mapping coordinates" },
	Refusal { "CylinderVersion", "Cylinder: unknown version of the parameters" },
	Refusal { "CylinderOwnBlock", "Cylinder: unknown block 0x0100 in 0x0021" },
	Refusal { "CylinderCapsEdited", "Cylinder: unknown vertex order under an Edit Mesh" },
	Refusal { "CylinderLevelsEdited", "Cylinder: unknown vertex order under an Edit Mesh" },
	Refusal { "SphereNegative", "Sphere: radius negative, null or out of range" },
	Refusal { "SphereInfinite", "Sphere: radius negative, null or out of range" },
	Refusal { "SphereThreeSides", "Sphere: number of segments out of range" },
	Refusal { "SphereHostile", "Sphere: number of segments out of range" },
	Refusal { "SphereCrowded", "Sphere: too many faces" },
	Refusal { "SphereFacets", "Sphere: smoothing removed" },
	Refusal { "SphereWhole", "Sphere: not a half sphere" },
	Refusal { "SphereLess", "Sphere: not a half sphere" },
	Refusal { "SphereNan", "Sphere: not a half sphere" },
	Refusal { "SphereSquashed", "Sphere: squashed or based at the pivot" },
	Refusal { "SphereBased", "Sphere: squashed or based at the pivot" },
	Refusal { "SphereMapped", "Sphere: generated mapping coordinates" },
	Refusal { "SphereVersion", "Sphere: unknown version of the parameters" },
	Refusal { "SphereText", "Sphere: invalid block 0x0100" },
	Refusal { "SphereTurned", "Sphere: unknown first angle" },
	Refusal { "TubeSidesEdited", "Tube: unknown vertex order under an Edit Mesh" },
	Refusal { "TubeSwappedEdited", "Tube: unknown vertex order under an Edit Mesh" },
	Refusal { "SpherePlainEdited", "Sphere: unknown vertex order under an Edit Mesh" },
	Refusal { "Box01", "Box without a material, taken for a scene helper" },
	Refusal { "Box02", "Box without a material, taken for a scene helper" },
	Refusal { "Box03", "Box without a material, taken for a scene helper" },
	Refusal { "Box04", "Box without a material, taken for a scene helper (2 nodes)" },
	Refusal { "Box05", "Box without a material, taken for a scene helper" },
	Refusal { "UnionEdited", "base object \"Boolean\" not converted" }),
	[] (const ::testing::TestParamInfo<Refusal>& info) { return std::string (info.param.node); });

TEST_F (TEST_cgmesh_io_max_modifiers, every_node_is_either_converted_or_refused)
{
	EXPECT_EQ (m_vm.GetNMeshes (), 2u * 71u + 10u) << "les effets, leur double attendu, huit noeuds sans materiau et deux a un seul materiau";
	for (const char* kept : { "Unpainted", "Box1b", "BoxTop", "Tube06", "Tube01", "Cylinder01", "Sphere01" })
		EXPECT_NE (partNamed (m_vm, kept), nullptr) << kept << " : seule une Box au nom par defaut passe pour un repere";
	EXPECT_EQ (skipped (), 191u) << m_err;
	EXPECT_EQ (m_err.find ("\"?\""), std::string::npos) << m_err;
}

// Deux noeuds "Box" : l'un avec un materiau, l'autre sans. Un nom sans chiffres est un nom choisi.
TEST_F (TEST_cgmesh_io_max_modifiers, a_box_named_without_digits_is_kept_without_a_material)
{
	size_t kept = 0;
	for (unsigned int i = 0; i < m_vm.GetNMeshes (); ++i)
		kept += m_vm.GetMeshes ()[i]->GetName () == "Box";
	EXPECT_EQ (kept, 2u);
	EXPECT_EQ (m_err.find ("node \"Box\" skipped"), std::string::npos) << m_err;
}

// Des ID supposes ne comptent que s'ils choisissent le materiau, et si rien ne les fixe ensuite.
TEST_F (TEST_cgmesh_io_max_modifiers, assumed_material_ids_are_reported)
{
	const std::string note = "material IDs assumed, its materials may differ";
	const auto noted = [&] (const std::string& node, const std::string& text) {
		return m_err.find ("node \"" + node + "\": " + text + "\n") != std::string::npos;
	};
	for (const char* node : { "Cylinder", "CylinderDown", "CylinderCut", "CylinderEdited" })
		EXPECT_TRUE (noted (node, "Cylinder: " + note)) << node << m_err;
	EXPECT_TRUE (noted ("SpherePlain", "Sphere: " + note)) << m_err;
	EXPECT_TRUE (noted ("CylinderUnderMap", "Cylinder: " + note + "; UVW Map not converted, its textures may be missing or differ")) << m_err;
	for (const char* node : { "CylinderRepainted", "CylinderFirst", "CylinderOneMaterial", "Cylinder01", "Sphere", "SphereEdited",
	                          "SphereOneMaterial", "Tube", "Box" })
		EXPECT_EQ (m_err.find ("node \"" + std::string (node) + "\""), std::string::npos) << node << m_err;
	size_t count = 0;
	for (size_t at = m_err.find (note); at != std::string::npos; at = m_err.find (note, at + 1))
		++count;
	EXPECT_EQ (count, 8u) << m_err;
}

// Une ligne par noeud, quel que soit le nombre d'UVW Map.
TEST_F (TEST_cgmesh_io_max_modifiers, an_ignored_mapping_is_reported_once_per_node)
{
	const std::string note = "UVW Map not converted, its textures may be missing or differ\n";
	EXPECT_NE (m_err.find ("node \"Mapped\": " + note), std::string::npos) << m_err;
	EXPECT_NE (m_err.find ("node \"MappedBetween\": Edit Mesh: smoothing groups of 1 face(s) not stored, those before the edit used; " + note),
	           std::string::npos) << m_err;
	size_t count = 0;
	for (size_t at = m_err.find ("UVW Map not converted"); at != std::string::npos; at = m_err.find ("UVW Map not converted", at + 1))
		++count;
	EXPECT_EQ (count, 4u) << m_err;
}

// Un effet non refait est dit ; un effet refait, ou recouvert par un Edit Mesh, ne l'est pas.
TEST_F (TEST_cgmesh_io_max_modifiers, an_unconverted_smoothing_is_reported)
{
	const auto noted = [this] (const std::string& node, const std::string& note) {
		return m_err.find ("node \"" + node + "\": " + note + "\n") != std::string::npos;
	};
	const std::string shaded = "Smooth not converted, its shading may differ";
	for (const char* node : { "NormalFlip", "NormalTwice", "MirroredThenNormal", "NormalThenMoved" })
		EXPECT_EQ (m_err.find ("node \"" + std::string (node) + "\""), std::string::npos) << node << m_err;
	EXPECT_TRUE (noted ("Smoothed", shaded)) << m_err;
	EXPECT_TRUE (noted ("SmoothedPartly", "Edit Mesh: smoothing groups of 1 face(s) not stored, those before the edit used; " + shaded)) << m_err;
	EXPECT_EQ (m_err.find ("node \"SmoothedOver\""), std::string::npos) << m_err;
}

// Sans recours aux doubles attendus : la normale des pans du toit suit leur sens reel.
TEST_F (TEST_cgmesh_io_max_modifiers, a_mirror_keeps_the_roof_outside_and_a_normal_turns_it)
{
	const auto up = [this] (const char* name) {
		Mesh* m = partNamed (m_vm, name);
		if (!m)
			return 0.0;
		const std::vector<float> v = m->GetVertices ();
		double z = 0.0;
		for (unsigned int f = 0; f < m->GetNFaces (); ++f)
		{
			const float* p[3];
			for (int k = 0; k < 3; ++k)
				p[k] = &v[3 * (size_t)m->GetFaceVertex (f, k)];
			z += ((double)p[1][0] - p[0][0]) * ((double)p[2][1] - p[0][1]) - ((double)p[1][1] - p[0][1]) * ((double)p[2][0] - p[0][0]);
		}
		return z;   // deux fois l'aire projetee, signee
	};
	const double roof = up ("Unpainted");
	ASSERT_NEAR (std::fabs (roof), 4.0, 1e-5);
	// Un point retourne par l'origine : le dessus du toit devient son dessous.
	EXPECT_NEAR (up ("MirroredThrough"), -roof, 1e-5);
	EXPECT_NEAR (up ("MirroredThenNormal"), -roof, 1e-5);
	EXPECT_NEAR (up ("MirroredTwice"), roof, 1e-5);
	EXPECT_NEAR (up ("NormalFlip"), -roof, 1e-5);
	// Le miroir du noeud, selon X, ne change pas le cote que montre le toit.
	EXPECT_NEAR (up ("MirroredNode"), -roof, 1e-5);
	EXPECT_NEAR (up ("MirroredNormalNode"), -roof, 1e-5);
}

// Chaque arete partagee par deux triangles, en sens opposes ; les sommets se confondent par leur
// position, les groupes de lissage les dedoublant. Un triangle sans aire ne compte pas.
bool isClosedByPosition (Mesh& m)
{
	const std::vector<float> v = m.GetVertices ();
	std::vector<std::array<float, 3>> points;
	const auto rankOf = [&] (int corner) {
		const float* p = &v[3 * (size_t)corner];
		for (size_t i = 0; i < points.size (); ++i)
			if (std::fabs (points[i][0] - p[0]) < 1e-5f && std::fabs (points[i][1] - p[1]) < 1e-5f && std::fabs (points[i][2] - p[2]) < 1e-5f)
				return i;
		points.push_back ({{ p[0], p[1], p[2] }});
		return points.size () - 1;
	};
	std::map<std::pair<size_t, size_t>, int> directed;
	for (unsigned int f = 0; f < m.GetNFaces (); ++f)
	{
		const size_t c[3] = { rankOf (m.GetFaceVertex (f, 0)), rankOf (m.GetFaceVertex (f, 1)), rankOf (m.GetFaceVertex (f, 2)) };
		if (c[0] == c[1] || c[1] == c[2] || c[2] == c[0])
			continue;
		for (size_t k = 0; k < 3; ++k)
			++directed[{ c[k], c[(k + 1) % 3] }];
	}
	return !directed.empty () && std::all_of (directed.begin (), directed.end (), [&] (const auto& e) {
		return e.second == 1 && directed.count ({ e.first.second, e.first.first }) == 1; });
}

// Sans recours aux tables de faces : fermee, et de volume positif si les faces regardent dehors.
TEST_F (TEST_cgmesh_io_max_modifiers, primitives_face_outwards_and_enclose_their_volume)
{
	constexpr double pi = 3.14159265358979323846;
	const auto polygon = [&] (double sides) { return 0.5 * sides * std::sin (2.0 * pi / sides); };   // aire, rayon 1
	const auto ring = [&] (double outer, double inner, double height, double sides) {
		return polygon (sides) * (outer * outer - inner * inner) * height;
	};
	// Troncs de pyramide du sommet a l'equateur, tous les tour / `sides`.
	const auto dome = [&] (double radius, int sides) {
		double volume = 0.0, r = 0.0, z = radius;
		for (int k = 1; z > 0.0; ++k)
		{
			const double tilt = std::min (2.0 * pi * k / sides, pi / 2), r1 = radius * std::sin (tilt), z1 = 4 * k < sides ? radius * std::cos (tilt) : 0.0;
			volume += (z - z1) * (r * r + r * r1 + r1 * r1) / 3.0;
			r = r1;
			z = z1;
		}
		return polygon (sides) * volume;
	};
	struct Expected { const char* node; unsigned int faces; double volume; };
	const Expected all[] = { { "Box", 12, 24.0 }, { "BoxBare", 12, 5.0 * 1.0 * 0.5 }, { "BoxMoved", 12, 24.0 },
		{ "BoxDown", 12, 24.0 }, { "BoxCut", 84, 24.0 }, { "BoxCutDown", 84, 24.0 }, { "BoxTop", 12, 24.0 },
		{ "Tube", 40, ring (3, 2, 4, 5) }, { "TubeSwapped", 192, ring (6, 1, 2, 24) }, { "TubeTriangle", 24, ring (3, 2, 4, 3) },
		{ "Cylinder", 24, ring (2, 0, 5, 6) }, { "CylinderDown", 28, ring (2, 0, 5, 7) }, { "CylinderTriangle", 12, ring (2, 0, 5, 3) },
		{ "CylinderCaps", 48, ring (2, 0, 5, 6) }, { "CylinderCut", 108, ring (2, 0, 5, 6) }, { "CylinderFirst", 24, ring (2, 0, 5, 6) },
		{ "Sphere", 160, dome (3, 16) }, { "SphereUneven", 112, dome (3, 14) }, { "SphereSmallest", 16, dome (3, 4) },
		{ "SpherePlain", 160, dome (3, 16) } };
	for (const Expected& expected : all)
	{
		SCOPED_TRACE (expected.node);
		Mesh* m = partNamed (m_vm, expected.node);
		ASSERT_NE (m, nullptr);
		EXPECT_EQ (m->GetNFaces (), expected.faces);
		EXPECT_TRUE (isClosedByPosition (*m));
		EXPECT_NEAR (signedVolume (*m), expected.volume, 1e-4 * expected.volume);
		EXPECT_TRUE (m->GetTextureCoordinates ().empty ());
	}
}

// Etendue en Z : le signe de la hauteur, et la moitie haute de la sphere.
TEST_F (TEST_cgmesh_io_max_modifiers, primitives_stand_on_their_pivot)
{
	expectBox (*partNamed (m_vm, "BoxDown"), { 1.5f, -1, -4 }, { 4.5f, 1, 0 });
	expectBox (*partNamed (m_vm, "Cylinder"), { 1, -std::sqrt (3.f), 0 }, { 5, std::sqrt (3.f), 5 });
	expectBox (*partNamed (m_vm, "Sphere"), { 0, -3, 0 }, { 6, 3, 3 });
	float low[3], high[3];
	bbox (*partNamed (m_vm, "CylinderDown"), low, high);
	EXPECT_NEAR (low[2], -5.f, 1e-5f);
	EXPECT_NEAR (high[2], 0.f, 1e-5f);
	// Quatorze cotes : le premier sommet est sur +Y, d'ou un cote perpendiculaire a X.
	bbox (*partNamed (m_vm, "SphereUneven"), low, high);
	EXPECT_NEAR (high[1], 3.f, 1e-5f);
	EXPECT_NEAR (high[0], 3.f + 3.f * std::cos (3.14159265f / 14.f), 1e-5f);
}

TEST_F (TEST_cgmesh_io_max_modifiers, objects_of_other_classes_are_counted_and_the_first_ones_named)
{
	EXPECT_NE (m_err.find ("7 node(s) with object class \"Boolean\" not converted: \"Union0\", \"Union1\", \"Union2\", \"Union3\", \"Union4\"...\n"),
	           std::string::npos) << m_err;
}

namespace {

// Scene en memoire : classes des primitives et des controleurs d'un XForm.
struct SharedPrimitive : SharedObject
{
	enum : uint16_t { tube = 5, paramBlock, xform, prs, position, rotation, scale, uvwMap, box };

	SharedPrimitive ()
	{
		const std::vector<cgmax::ClassKey> more = {
			{ 0x7B21, 0, 0x0010, "Tube" }, { 8, 0, 8, "ParamBlock" }, { 0x25215824, 0, 0x0810, "XForm" }, { 0x2005, 0, 0x9008, "PRS" },
			{ 0x2008, 0, 0x900B, "Position" }, { 0x442313, 0, 0x900C, "Rotation" }, { 0x2010, 0, 0x900D, "Scale" },
			{ 0xF72B1, 0, 0x0810, "UVW Map" }, { 0x10, 0, 0x0010, "Box" } };
		scene.classes.insert (scene.classes.end (), more.begin (), more.end ());
	}
	static int32_t bits (float f)
	{
		int32_t i;
		std::memcpy (&i, &f, 4);
		return i;
	}
	// Maillage de `count` triangles confondus, d'ID 0, 1, 2..., avec UV.
	int32_t triangles (int32_t count)
	{
		const int32_t one = bits (1.f);
		std::vector<int32_t> faces { count }, corners;
		for (int32_t i = 0; i < count; ++i)
		{
			faces.insert (faces.end (), { 0, 1, 2, 0, i << 16 });
			corners.insert (corners.end (), { 0, 1, 2 });
		}
		const std::vector<int32_t> points { 3, 0, 0, 0, one, 0, 0, 0, one, 0 };
		return add (group (mesh, { group (0x08FE, { block (0x0914, points), block (0x0912, faces), block (0x0916, points), block (0x0918, corners) }) }));
	}
	// Box de `segments` x `segments` x 1 carreaux.
	int32_t addBox (int32_t segments)
	{
		cgmax::Chunk version = block (0x0005, { 1 });
		version.size = 2;
		std::vector<cgmax::Chunk> children { block (0x0001, { 7 }), version };
		const int32_t values[7] = { bits (1.f), bits (2.f), bits (1.f), segments, segments, 1, 0 };
		for (int32_t i = 0; i < 7; ++i)
			children.push_back (group (0x0002, { block (0x0003, { i }), block (i < 3 ? 0x0100 : 0x0101, { values[i] }) }));
		const int32_t parameters = add (group (paramBlock, std::move (children)));
		return add (group (box, { block (0x2034, { parameters }) }));
	}
	// `more` : blocs de plus dans l'objet, dans ses parametres.
	int32_t addTube (int32_t sides, const std::vector<cgmax::Chunk>& more = {}, const std::vector<cgmax::Chunk>& moreParameters = {})
	{
		cgmax::Chunk version = block (0x0005, { 1 });
		version.size = 2;
		std::vector<cgmax::Chunk> children { block (0x0001, { 11 }), version };
		const int32_t values[11] = { bits (1.f), bits (2.f), bits (1.f), sides, 1, 1, 1, 0, 0, 0, 0 };
		for (int32_t i = 0; i < 11; ++i)
			children.push_back (group (0x0002, { block (0x0003, { i }), block (i < 3 || i == 8 || i == 9 ? 0x0100 : i == 6 ? 0x0104 : 0x0101, { values[i] }) }));
		children.insert (children.end (), moreParameters.begin (), moreParameters.end ());
		const int32_t parameters = add (group (paramBlock, std::move (children)));
		std::vector<cgmax::Chunk> own { block (0x2034, { parameters }) };
		own.insert (own.end (), more.begin (), more.end ());
		return add (group (tube, std::move (own)));
	}
};

}  // namespace

// Les faces d'une primitive ne tiennent a aucun octet du fichier : toutes comptent comme
// repetees, que les noeuds partagent l'objet ou non, sous une pile ou non.
TEST (TEST_cgmesh_io_max, fabricated_triangles_are_charged_as_repeated)
{
	const char* const refused = "too many triangles";
	enum Way { shared, distinct, stacked };
	for (const Way way : { shared, distinct, stacked })
		for (const size_t count : { (size_t)250, (size_t)251 })   // 8 000 triangles chacun, plafond 2 000 000
		{
			SCOPED_TRACE (testing::Message () << way << ' ' << count);
			SharedPrimitive s;
			int32_t object = -1;
			for (size_t i = 0; i < (way == shared ? 1 : count); ++i)
			{
				object = s.addTube (1000);
				if (way == stacked)
					object = s.stack (s.add (SharedObject::group (SharedPrimitive::uvwMap, {})), SharedObject::group (0x2500, {}), object);
				if (way != shared && i + 1 < count)
					s.scene.objects.push_back (SharedObject::group (SharedObject::node, { s.block (0x2034, { -1, object }) }));
			}
			const auto run = s.read (object, way == shared ? count : 1);
			EXPECT_EQ (run.first.find (refused) != std::string::npos, count == 251) << run.first.substr (0, 400);
			EXPECT_LT (run.second, kSeconds);
		}
}

// Un noeud ecarte sans etre construit ne prend rien au plafond ; le meme, garde, le depasse.
TEST (TEST_cgmesh_io_max, refused_primitives_are_not_charged)
{
	enum Way { helper, numbered, kept, keptStack };
	for (const Way way : { helper, numbered, kept, keptStack })
	{
		SCOPED_TRACE (way);
		SharedPrimitive s;
		int32_t object = s.addBox (150);   // 91 200 triangles
		if (way == numbered)
			object = s.stack (s.add (SharedObject::group (SharedObject::editMesh, {})), SharedObject::group (0x2500, {}), object);
		else if (way == keptStack)
			object = s.stack (s.add (SharedObject::group (SharedPrimitive::uvwMap, {})), SharedObject::group (0x2500, {}), object);
		// "Box001", ou "BoxTop", en UTF-16.
		const cgmax::Chunk name = way == helper ? s.block (0x0962, { 0x006F0042, 0x00300078, 0x00310030 })
		                                        : s.block (0x0962, { 0x006F0042, 0x00540078, 0x0070006F });
		s.scene.objects.insert (s.scene.objects.end (), 30, SharedObject::group (SharedObject::node, { s.block (0x2034, { -1, object }), name }));
		const auto run = s.read ();
		EXPECT_EQ (run.first.find ("too many triangles") != std::string::npos, way >= kept) << run.first.substr (0, 400);
		const char* reason = way == helper ? "taken for a scene helper (30 nodes)" : "unknown vertex order under an Edit Mesh (30 nodes)";
		EXPECT_EQ (run.first.find (reason) != std::string::npos, way < kept) << run.first.substr (0, 400);
		EXPECT_LT (run.second, kSeconds);
	}
}

// Un etage de plus sur une primitive partagee recopie son maillage.
TEST (TEST_cgmesh_io_max, stages_over_a_primitive_are_charged)
{
	SharedPrimitive s;
	const int32_t map = s.add (SharedObject::group (SharedPrimitive::uvwMap, {}));
	const auto run = s.read (s.stack (map, SharedObject::group (0x2500, {}), s.addTube (1000), 64), 4);   // 4 x 64 x 8 000
	EXPECT_NE (run.first.find ("too many triangles"), std::string::npos) << run.first;
}

// Un objet encombre, a n'importe quel niveau, est refuse sans etre parcouru par chaque noeud.
TEST (TEST_cgmesh_io_max, crowded_modifiers_and_primitives_are_not_scanned_for_every_node)
{
	const std::vector<cgmax::Chunk> crowd (kCrowd, SharedObject::group (0x7777, {}));
	enum Crowded { primitive, parameters, parameter, header, references, prs, controller, centre, map };
	for (const Crowded where : { primitive, parameters, parameter, header, references, prs, controller, centre, map })
	{
		SCOPED_TRACE (where);
		SharedPrimitive s;
		const auto with = [&] (Crowded c, std::vector<cgmax::Chunk> children) {
			if (where == c)
				children.insert (children.end (), crowd.begin (), crowd.end ());
			return children;
		};
		int32_t object = -1;
		if (where == primitive || where == parameters)
			object = where == primitive ? s.addTube (8, crowd) : s.addTube (8, {}, crowd);
		else if (where == parameter)
		{
			object = s.addTube (8);
			std::vector<cgmax::Chunk>& first = s.scene.objects[(size_t)object - 1].children[2].children;
			first.insert (first.begin (), crowd.begin (), crowd.end ());
		}
		else
		{
			const int32_t base = s.add (SharedObject::group (SharedObject::mesh, { SharedObject::group (0x08FE, {
				s.block (0x0914, { 1, 0, 0, 0 }), s.block (0x0912, { 1, 0, 0, 0, 0, 0 }) }) }));
			const cgmax::Chunk own = SharedObject::group (0x39BF, with (header, { s.block (0x0100, {}) }));
			const cgmax::Chunk box = s.block (0x2511, std::vector<int32_t> (6)), flags = s.block (0x2513, { 0 });
			if (where == map)
				object = s.stack (s.add (SharedObject::group (SharedPrimitive::uvwMap, { own })),
				                  SharedObject::group (0x2500, with (map, { box, flags })), base);
			else
			{
				const int32_t one = SharedPrimitive::bits (1.f);
				const int32_t p = s.add (SharedObject::group (SharedPrimitive::position, with (controller, { s.block (0x2503, { 0, 0, 0 }) })));
				const int32_t c = s.add (SharedObject::group (SharedPrimitive::position, with (centre, { s.block (0x2503, { 0, 0, 0 }) })));
				const int32_t q = s.add (SharedObject::group (SharedPrimitive::rotation, { s.block (0x2504, { 0, 0, 0, one }) }));
				const int32_t k = s.add (SharedObject::group (SharedPrimitive::scale, { s.block (0x2505, { one, one, one, 0, 0, 0, one }) }));
				const int32_t t = s.add (SharedObject::group (SharedPrimitive::prs, with (prs, { s.block (0x2034, { p, q, k }) })));
				std::vector<int32_t> refs { t, c, -1 };
				if (where == references)
					refs.resize (kCrowd, -1);
				object = s.stack (s.add (SharedObject::group (SharedPrimitive::xform, { s.block (0x2034, refs), own })),
				                  SharedObject::group (0x2500, { box, flags }), base);
			}
		}
		const auto run = s.read (object, 20000);
		EXPECT_NE (run.first.find (where < header ? "Tube: " : where == map ? "UVW Map: " : "XForm: "), std::string::npos) << run.first.substr (0, 400);
		EXPECT_LT (run.second, kSeconds);
	}
}

// Lire un etage coute meme sur un maillage vide : le budget le compte, et la pile d'un
// objet partage n'est lue qu'une fois.
TEST (TEST_cgmesh_io_max, stages_over_an_empty_mesh_are_charged)
{
	SharedPrimitive s;
	const int32_t base = s.add (SharedObject::group (SharedObject::mesh, { SharedObject::group (0x08FE, {
		s.block (0x0914, { 0 }), s.block (0x0912, { 0 }) }) }));
	const int32_t map = s.add (SharedObject::group (SharedPrimitive::uvwMap, {}));
	const auto run = s.read (s.stack (map, SharedObject::group (0x2500, {}), base, 64), 80000);
	EXPECT_NE (run.first.find ("too many triangles"), std::string::npos) << run.first.substr (0, 400);
	EXPECT_LT (run.second, kSeconds);
}

TEST (TEST_cgmesh_io_max, a_shared_stack_is_read_once)
{
	SharedPrimitive s;
	int32_t object = s.add (SharedObject::group (SharedObject::foreignObject, {}));
	for (int level = 0; level < 63; ++level)
		object = s.stack (-1, cgmax::Chunk (), object, 0);
	const auto run = s.read (object, 300000);
	EXPECT_NE (run.first.find ("base object \"Blob\" not converted (300000 nodes)\n"), std::string::npos) << run.first.substr (0, 400);
	EXPECT_LT (run.second, kSeconds);
}

// Une transformation, ses controleurs et un materiau composite servent a tous les noeuds
// pour le prix d'une lecture.
TEST (TEST_cgmesh_io_max, shared_transforms_and_materials_are_scanned_once)
{
	const std::vector<cgmax::Chunk> crowd (kCrowd, SharedObject::group (0x7777, {}));
	enum Crowded { references, prsBlocks, controllerBlocks, distinctPrs, multiDense, multiSparse, multiBlocks };
	for (const Crowded where : { references, prsBlocks, controllerBlocks, distinctPrs, multiDense, multiSparse, multiBlocks })
	{
		SCOPED_TRACE (where);
		SharedPrimitive s;
		const uint16_t multi = (uint16_t)s.scene.classes.size ();
		s.scene.classes.push_back ({ 0x200, 0, 0x0C00, "Multi" });
		const int32_t triangle = s.triangles (1);
		const auto with = [&] (bool crowded, std::vector<cgmax::Chunk> children) {
			if (crowded)
				children.insert (children.begin (), crowd.begin (), crowd.end ());
			return children;
		};
		const int32_t p = s.add (SharedObject::group (SharedPrimitive::position,
			with (where == controllerBlocks || where == distinctPrs, { s.block (0x2503, { 0, 0, 0 }) })));
		std::vector<int32_t> refs { p, -1, -1 };
		if (where == references)
			refs.resize (kCrowd, -1);
		const int32_t t = s.add (SharedObject::group (SharedPrimitive::prs, with (where == prsBlocks, { s.block (0x2034, refs) })));
		int32_t material = -1;
		if (where == multiDense || where == multiBlocks)
			material = s.add (SharedObject::group (multi, with (where == multiBlocks,
				{ s.block (0x2034, std::vector<int32_t> (where == multiDense ? kCrowd : 1, -1)) })));
		else if (where == multiSparse)
		{
			std::vector<int32_t> pairs { (int32_t)kCrowd };
			for (size_t i = 0; i < kCrowd; ++i)
				pairs.insert (pairs.end (), { (int32_t)i, -1 });
			material = s.add (SharedObject::group (multi, { s.block (0x2035, pairs) }));
		}
		const size_t count = 20000;
		if (where == distinctPrs)
			for (size_t i = 0; i < count; ++i)
			{
				const int32_t own = s.add (SharedObject::group (SharedPrimitive::prs, { s.block (0x2034, { p, -1, -1 }) }));
				s.scene.objects.push_back (SharedObject::group (SharedObject::node, { s.block (0x2034, { own, triangle }) }));
			}
		const auto run = where == distinctPrs ? s.read () : s.read (triangle, count, where < multiDense ? t : -1, material);
		EXPECT_NE (run.first.find ("faces without a readable material"), std::string::npos) << run.first.substr (0, 400);
		EXPECT_LT (run.second, kSeconds);
	}
}

// Meme regle pour ce que designent plusieurs materiaux.
TEST (TEST_cgmesh_io_max, objects_shared_by_materials_are_scanned_once)
{
	const std::vector<cgmax::Chunk> crowd (kCrowd, SharedObject::group (0x7777, {}));
	enum Crowded { parameterBlock, mapReferences, mapBlocks, amount, bitmapReferences, bitmapBlocks, path, composite };
	for (const Crowded where : { parameterBlock, mapReferences, mapBlocks, amount, bitmapReferences, bitmapBlocks, path, composite })
	{
		SCOPED_TRACE (where);
		SharedPrimitive s;
		const uint16_t first = (uint16_t)s.scene.classes.size ();
		s.scene.classes.insert (s.scene.classes.end (), { { 0x200, 0, 0x0C00, "Multi" }, { 2, 0, 0x0C00, "Standard" }, { 0x1200, 0, 0x1080, "Texmaps" },
			{ 0x2001, 0, 0x9007, "Float" }, { 0x240, 0, 0x0C10, "Bitmap" }, { 0x280, 0, 0x0C10, "Composite" } });
		const auto add = [&] (int cls, bool crowded, std::vector<cgmax::Chunk> children) {
			if (crowded)
				children.insert (children.begin (), crowd.begin (), crowd.end ());
			return s.add (SharedObject::group ((uint16_t)(first + cls), std::move (children)));
		};
		const int32_t one = SharedPrimitive::bits (1.f);
		std::vector<cgmax::Chunk> values;
		if (where == parameterBlock || where == bitmapReferences)
			for (int32_t i = 0; i < 200000; ++i)
				values.push_back (SharedObject::group (0x0002, { s.block (0x0003, { i }), s.block (0x0100, { one }) }));
		const int32_t parameters = s.add (SharedObject::group (SharedPrimitive::paramBlock, values));
		std::vector<int32_t> refs (where == bitmapReferences ? 100000 : 1, parameters);
		const std::vector<int32_t> quad { 0x00750071, 0x00640061, 0x0070002E, 0x0067006E };   // quad.png
		const cgmax::Chunk name = s.block (0x1230, where == path ? std::vector<int32_t> (2000000, 0x00410041) : quad);
		const int32_t bitmap = add (4, where == bitmapBlocks, { s.block (0x2034, refs), SharedObject::group (0x5010, { name }) });
		const int32_t layers = add (5, false, { s.block (0x2034, std::vector<int32_t> (kCrowd, 0x7FFFFFF)) });
		const int32_t amounts = add (3, where == amount, { s.block (0x2501, { one }) });
		std::vector<int32_t> slots (where == mapReferences ? kCrowd : 24, -1);
		slots[2] = amounts;
		slots[3] = where == composite ? layers : bitmap;
		const int32_t maps = add (2, where == mapBlocks, { s.block (0x2034, slots) });
		const int32_t count = 15000;
		std::vector<int32_t> standards;
		for (int32_t i = 0; i < count; ++i)
			standards.push_back (add (1, false, { s.block (0x2034, { parameters, maps }) }));
		const int32_t material = add (0, false, { s.block (0x2034, standards) });
		s.scene.objects.push_back (SharedObject::group (SharedObject::node, { s.block (0x2034, { -1, s.triangles (count), -1, material }) }));
		const auto run = s.read ("./test/data/max/shared.max");
		EXPECT_EQ (run.first.find ("too many references, remainder ignored") != std::string::npos, where == bitmapReferences) << run.first.substr (0, 400);
		EXPECT_EQ (run.first.find ("skipped"), std::string::npos) << run.first.substr (0, 400);
		EXPECT_LT (run.second, kSeconds);
	}
}

// Le cout d'un materiau compose ne suit pas le nombre de faces fois sa profondeur, ni une
// arborescence de fondus.
TEST (TEST_cgmesh_io_max, crowded_mixed_materials_stay_bounded)
{
	for (const uint32_t cls : { 0x210u, 0x250u, 0x100u })
	{
		SCOPED_TRACE (cls);
		SharedPrimitive s;
		const uint16_t first = (uint16_t)s.scene.classes.size ();
		s.scene.classes.insert (s.scene.classes.end (), { { cls, 0, 0x0C00, "Mixed" }, { 2, 0, 0x0C00, "Standard" }, { 0x200, 0, 0x0C00, "Multi" } });
		const int32_t half = s.add (SharedObject::group (SharedPrimitive::paramBlock,
			{ SharedObject::group (0x0002, { s.block (0x0003, { 0 }), s.block (0x0100, { SharedPrimitive::bits (0.5f) }) }) }));
		std::vector<int32_t> level (2);
		for (int32_t& m : level)
			m = s.add (SharedObject::group ((uint16_t)(first + 1), {}));
		// Chaque etage designe deux fois l'etage du dessous.
		for (int depth = 0; depth < 7; ++depth)
			level = { s.add (SharedObject::group (first, { s.block (0x2034, { half, level[0], level[1] }) })),
			          s.add (SharedObject::group (first, { s.block (0x2034, { half, level[1], level[0] }) })) };
		const int32_t count = 60000;
		const int32_t multi = s.add (SharedObject::group ((uint16_t)(first + 2), { s.block (0x2034, std::vector<int32_t> (count, level[0])) }));
		s.scene.objects.push_back (SharedObject::group (SharedObject::node, { s.block (0x2034, { -1, s.triangles (count), -1, multi }) }));
		const auto run = s.read ();
		EXPECT_EQ (run.first.find ("skipped"), std::string::npos) << run.first.substr (0, 400);
		EXPECT_EQ (run.first.find ("too many blended materials, first one used") != std::string::npos, cls == 0x250u) << run.first.substr (0, 400);
		EXPECT_LT (run.second, kSeconds);
	}
}

// Le masque d'un Blend partage se mesure une fois, et deux Multi/Sub-Object fondus ne
// donnent pas un materiau par couple d'emplacements sans borne.
TEST (TEST_cgmesh_io_max, a_blend_of_multiple_materials_is_bounded)
{
	SharedPrimitive s;
	const uint16_t first = (uint16_t)s.scene.classes.size ();
	s.scene.classes.insert (s.scene.classes.end (), { { 0x250, 0, 0x0C00, "Blend" }, { 2, 0, 0x0C00, "Standard" }, { 0x200, 0, 0x0C00, "Multi" } });
	const int32_t half = s.add (SharedObject::group (SharedPrimitive::paramBlock,
		{ SharedObject::group (0x0002, { s.block (0x0003, { 0 }), s.block (0x0100, { SharedPrimitive::bits (0.5f) }) }) }));
	const auto multi = [&] (size_t slots) {
		std::vector<int32_t> refs (slots);
		for (int32_t& r : refs)
			r = s.add (SharedObject::group ((uint16_t)(first + 1), {}));
		return s.add (SharedObject::group ((uint16_t)(first + 2), { s.block (0x2034, refs) }));
	};
	const int32_t a = multi (40), b = multi (39);
	const int32_t blend = s.add (SharedObject::group (first, { s.block (0x2034, { half, a, b }) }));
	cgmax::Reporter report ("test");
	::testing::internal::CaptureStderr ();
	cgmax::LegacyMaterials materials (s.scene, "shared", report);
	std::set<unsigned int> entries;
	for (uint32_t id = 0; id < 40 * 39; ++id)
		entries.insert (materials.entryFor (blend, id, true));
	EXPECT_EQ (entries.size (), 256u + 40u) << "256 couples, puis les premiers materiaux seuls";
	EXPECT_EQ (materials.size (), entries.size ());
	const std::string err = ::testing::internal::GetCapturedStderr ();
	EXPECT_NE (err.find ("too many blended materials, first one used"), std::string::npos) << err;
}

// Le nombre et la longueur des lignes ne suivent ni les noeuds ni les classes du fichier.
TEST (TEST_cgmesh_io_max, messages_are_bounded)
{
	{
		SharedPrimitive s;
		const int32_t broken = s.add (SharedObject::group (SharedObject::mesh, {}));
		for (int32_t i = 0; i < 5000; ++i)   // noms distincts de deux caracteres
			s.scene.objects.push_back (SharedObject::group (SharedObject::node, { s.block (0x2034, { -1, broken }),
				s.block (0x0962, { (0x4000 + i / 100) | (0x4000 + i % 100) << 16 }) }));
		const std::string err = s.read ().first;
		EXPECT_EQ (std::count (err.begin (), err.end (), '\n'), 1000 + 2) << "les noeuds, leur reste et l'absence de maillage";
		EXPECT_NE (err.find ("4000 other skipped node(s) not listed"), std::string::npos);
	}
	{
		SharedObject s;
		const int32_t base = s.add (SharedObject::group (SharedObject::mesh, {}));
		std::vector<int32_t> refs;
		for (int i = 0; i < 20; ++i)
		{
			s.scene.classes.push_back ({ 0x200u + i, 0, 0x0810, "Bend" + std::to_string (i) });
			refs.push_back (s.add (SharedObject::group ((uint16_t)(s.scene.classes.size () - 1), {})));
		}
		refs.push_back (base);
		std::vector<cgmax::Chunk> children (20, SharedObject::group (0x2500, {}));
		children.push_back (s.block (0x2034, refs));
		children.push_back (s.block (0x2501, {}));
		const std::string err = s.read (s.add (SharedObject::group (SharedObject::derived, children)), 1).first;
		EXPECT_NE (err.find ("\"Bend4\"... not converted"), std::string::npos) << err;
		EXPECT_EQ (err.find ("\"Bend5\""), std::string::npos) << err;
	}
	{
		cgmax::Reporter report ("test");
		::testing::internal::CaptureStderr ();
		for (int i = 0; i < 5000; ++i)
			report.once ("line " + std::to_string (i));
		const std::string err = ::testing::internal::GetCapturedStderr ();
		EXPECT_EQ (std::count (err.begin (), err.end (), '\n'), (std::ptrdiff_t)cgmax::Reporter::kMaxMessages + 1);
		EXPECT_NE (err.find ("too many messages"), std::string::npos);
	}
}

// Les noeuds ecartes, puis les classes non lues, passent avant les remarques et les
// materiaux, meme quand ceux-ci atteignent le plafond.
TEST (TEST_cgmesh_io_max, what_is_missing_is_reported_first)
{
	SharedPrimitive s;
	const uint16_t standard = (uint16_t)s.scene.classes.size ();
	s.scene.classes.push_back ({ 2, 0, 0x0C00, "Standard" });
	s.scene.classes.push_back ({ 0x1200, 0, 0x1080, "Texmaps" });
	s.scene.classes.push_back ({ 0x240, 0, 0x0C10, "Bitmap" });
	const auto name = [&] (uint16_t id, int32_t i) { return s.block (id, { (0x4000 + i / 100) | (0x4000 + i % 100) << 16 }); };
	const auto addNode = [&] (std::vector<int32_t> refs, int32_t i) {
		s.scene.objects.push_back (SharedObject::group (SharedObject::node, { s.block (0x2034, refs), name (0x0962, i) }));
	};
	const int32_t mesh = s.triangles (1);
	const int32_t blocks = s.add (SharedObject::group (SharedPrimitive::paramBlock, {}));
	const int32_t odd = s.add (SharedObject::group (SharedPrimitive::rotation, {}));   // pas un Position/Rotation/Scale
	std::vector<int32_t> slots (24, -1);
	slots[3] = s.add (SharedObject::group ((uint16_t)(standard + 2), {}));
	const int32_t maps = s.add (SharedObject::group ((uint16_t)(standard + 1), { s.block (0x2034, slots) }));
	for (int32_t i = 0; i < 2500; ++i)
		addNode ({ odd, mesh, -1, s.add (SharedObject::group (standard, { s.block (0x2034, { blocks, maps }), SharedObject::group (0x4000, { name (0x4001, i) }) })) }, i);
	addNode ({ -1, s.add (SharedObject::group (SharedObject::foreignObject, {})) }, 5000);
	addNode ({ -1, s.add (SharedObject::group (SharedObject::mesh, {})) }, 5001);

	const std::string err = s.read ().first;
	const size_t skipped = err.find (" skipped: "), foreign = err.find ("object class \"Blob\""), note = err.find ("transform controller"),
	             material = err.find ("bitmap without a file name");
	ASSERT_NE (material, std::string::npos) << err.substr (0, 2000);
	EXPECT_EQ (std::count (err.begin (), err.begin () + (std::ptrdiff_t)skipped, '\n'), 0) << err.substr (0, 400);
	EXPECT_LT (skipped, foreign);
	EXPECT_LT (foreign, note);
	EXPECT_LT (note, material);
	EXPECT_NE (err.find ("2000 other message(s) about nodes not shown"), std::string::npos);
	EXPECT_EQ (std::count (err.begin (), err.end (), '\n'), (std::ptrdiff_t)cgmax::Reporter::kMaxMessages + 1);
	const size_t many = err.find ("too many messages");
	ASSERT_NE (many, std::string::npos);
	EXPECT_EQ (err.find ("too many messages", many + 1), std::string::npos);
}

// Une image ecartee dit pourquoi.
TEST (TEST_cgmesh_io_max, an_ignored_bitmap_gives_its_reason)
{
	SharedPrimitive tool;
	const cgmax::Chunk path = tool.block (0x1230, { 0x00410041 });
	const std::pair<std::vector<cgmax::Chunk>, const char*> cases[] = {
		{ {}, "bitmap without a file name" },
		{ { SharedObject::group (0x5010, {}) }, "bitmap without a file name" },
		{ { SharedObject::group (0x5010, { tool.block (0x1230, std::vector<int32_t> (1025, 0x00410041)) }) }, "bitmap ignored, file name too long" },
		{ { SharedObject::group (0x5010, std::vector<cgmax::Chunk> (17, path)) }, "bitmap ignored, too many blocks in 0x5010" },
		{ { SharedObject::group (0x5010, { tool.block (0x1230, std::vector<int32_t> (1024, 0x00410041)) }) }, nullptr },
		{ { SharedObject::group (0x5010, std::vector<cgmax::Chunk> (16, path)) }, nullptr } };
	for (const auto& c : cases)
	{
		SCOPED_TRACE (c.second ? c.second : "image cherchee");
		SharedPrimitive s;
		const uint16_t first = (uint16_t)s.scene.classes.size ();
		s.scene.classes.insert (s.scene.classes.end (), { { 2, 0, 0x0C00, "Standard" }, { 0x1200, 0, 0x1080, "Texmaps" }, { 0x240, 0, 0x0C10, "Bitmap" } });
		std::vector<int32_t> slots (24, -1);
		slots[3] = s.add (SharedObject::group ((uint16_t)(first + 2), c.first));
		const int32_t maps = s.add (SharedObject::group ((uint16_t)(first + 1), { s.block (0x2034, slots) }));
		const int32_t material = s.add (SharedObject::group (first, { s.block (0x2034, { -1, maps }) }));
		const std::string err = s.read (s.triangles (1), 1, -1, material).first;
		for (const char* message : { "bitmap without a file name", "bitmap ignored, file name too long", "bitmap ignored, too many blocks in 0x5010" })
			EXPECT_EQ (err.find (message) != std::string::npos, c.second && std::string (c.second) == message) << message << "\n" << err.substr (0, 600);
	}
}

// Le refus d'un .max n'est pas suivi d'une seconde lecture.
TEST (TEST_cgmesh_io_max, a_refused_file_is_read_once)
{
	VMeshes vm;
	::testing::internal::CaptureStderr ();
	EXPECT_FALSE (VMeshesIO::load (vm, "./test/data/max/legacy_repeated.max"));
	const std::string err = ::testing::internal::GetCapturedStderr ();
	const size_t at = err.find ("too many triangles");
	ASSERT_NE (at, std::string::npos) << err;
	EXPECT_EQ (err.find ("too many triangles", at + 1), std::string::npos) << err;
}

TEST (TEST_cgmesh_io_max, damaged_modifiers_and_primitives_do_not_crash)
{
	const std::string bytes = fileBytes (kModifierFile);
	ASSERT_FALSE (bytes.empty ());
	const std::string tmp = "./test/data/max/__damaged_modifiers__.max";
	std::string healthy;
	int loaded = 0, changed = 0;
	for (size_t n = 0; n <= bytes.size (); n += 661)
	{
		std::string damaged = bytes;
		if (n != 0)
			damaged[n - 1] = (char)(damaged[n - 1] ^ 0xFF);
		{
			std::ofstream out (tmp, std::ios::binary | std::ios::trunc);
			out.write (damaged.data (), (std::streamsize)damaged.size ());
		}
		Mesh m;
		::testing::internal::CaptureStderr ();
		const bool ok = m.load (tmp.c_str ()) == 0;
		const std::string err = ::testing::internal::GetCapturedStderr ();
		if (n == 0)
			healthy = err;
		loaded += ok;
		changed += ok && err != healthy;
		for (unsigned int f = 0; f < m.GetNFaces (); ++f)
			for (int k = 0; k < 3; ++k)
				EXPECT_LT ((unsigned int)m.GetFaceVertex (f, k), m.GetNVertices ());
	}
	EXPECT_GT (loaded, 50);
	EXPECT_GT (changed, 15) << "les alterations doivent atteindre les modificateurs";
	std::remove (tmp.c_str ());
}

// ---------------------------------------------------------------------------
//  Encodeur PNG
// ---------------------------------------------------------------------------

TEST (TEST_cgmesh_io_max, png_encoder_round_trips_through_the_decoder)
{
	const std::pair<unsigned int, unsigned int> sizes[] = { { 1, 1 }, { 3, 5 }, { 64, 33 }, { 257, 2 } };
	for (const auto& s : sizes)
		for (const bool alpha : { false, true })
		{
			SCOPED_TRACE (std::to_string (s.first) + " x " + std::to_string (s.second) + (alpha ? " RGBA" : " RGB"));
			std::vector<unsigned char> px (4 * (size_t)s.first * s.second);
			unsigned int seed = 12345;
			for (size_t i = 0; i < px.size (); ++i)
			{
				// Moitie haute bruitee, moitie basse en degrade : plusieurs filtres.
				seed = seed * 1103515245u + 12345u;
				px[i] = (unsigned char)(i < px.size () / 2 ? seed >> 16 : i / 4 + 7 * (i % 4));
			}
			const std::string png = cgpng::encode (px.data (), s.first, s.second, alpha);
			ASSERT_FALSE (png.empty ());
			EXPECT_STREQ (cgpbr::encodedImageMimeType (png), "image/png");
			EXPECT_EQ (png[25], alpha ? 6 : 2) << "type de couleur";
			Img back;
			ASSERT_EQ (back.load_from_memory (reinterpret_cast<const unsigned char*> (png.data ()), png.size ()), 0);
			ASSERT_EQ (back.width (), s.first);
			ASSERT_EQ (back.height (), s.second);
			for (size_t i = 0; i < px.size (); ++i)
				ASSERT_EQ (back.data ()[i], i % 4 == 3 && !alpha ? 255 : px[i]) << i;
		}
	EXPECT_TRUE (cgpng::encode (nullptr, 0, 4, true).empty ());
}
