#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "../src/cgmesh/vmeshes.h"
#include "../src/cgmesh/vmeshes_io.h"
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/material.h"
#include "../src/cgmesh/material_pbr.h"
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
//   * legacy_repeated.max : un maillage repete au-dela du plafond.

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
	for (const char* expected : { "material \"Brick\": maps not converted: bump", "\"absent.jpg\" not found",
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

class TEST_cgmesh_io_max_maps : public ::testing::Test
{
protected:
	void SetUp () override
	{
		::testing::internal::CaptureStderr ();
		const bool ok = VMeshesIO::load (m_vm, "./test/data/max/legacy_maps.max");
		m_err = ::testing::internal::GetCapturedStderr ();
		ASSERT_TRUE (ok) << m_err;
		ASSERT_EQ (m_vm.GetNMeshes (), 12u) << "un sommet non fini que rien ne designe ne compte pas";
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
