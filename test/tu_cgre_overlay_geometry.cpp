//
// Geometrie des surcouches (src/cgre/overlay_geometry.h), debt_cgre.md 🔴 n°1-2.
//
// Les surcouches passent du mode immediat a des tampons GPU. L'image ne change
// que si la SEQUENCE de sommets emise change : ces tests rejouent l'ancienne
// boucle glBegin / glEnd (recopiee ici, en enregistrant les glVertex3f au lieu
// de les emettre) et comparent, sommet pour sommet, la sequence que produisent
// les nouveaux tampons -- positions indexees par les indices construits.
//
// AUCUN CONTEXTE OPENGL : seule la partie calcul est testee. La partie GL
// (overlay_buffers.cpp) est validee par captures d'ecran de sinaia, identiques
// au pixel pres avant / apres (console distante, `screenshot`).
//

#ifdef CG_HAS_CGRE

#include <gtest/gtest.h>

#include <array>
#include <vector>

#include "../src/cgmesh/mesh.h"
#include "../src/cgre/overlay_geometry.h"

namespace
{
using P3 = std::array<float, 3>;

P3 At (const Mesh &m, unsigned int i)
{
	const auto &v = m.GetVertices ();
	return { v[3*i], v[3*i+1], v[3*i+2] };
}

// L'ANCIENNE boucle du fil de fer de mesh_draw, sommets enregistres.
std::vector<P3> LegacyWireframe (Mesh &mesh)
{
	std::vector<P3> out;
	for (unsigned int i = 0; i < mesh.GetNFaces (); i++)
	{
		auto pFace = mesh.FaceAt (i);
		for (unsigned int j = 0; j < (unsigned int)pFace->GetNVertices (); j++)
		{
			unsigned int a = pFace->GetVertex (j);
			unsigned int b = pFace->GetVertex ((j + 1) % pFace->GetNVertices ());
			out.push_back (At (mesh, a));
			out.push_back (At (mesh, b));
		}
	}
	return out;
}

std::vector<P3> Expand (const Mesh &m, const std::vector<unsigned int> &idx)
{
	std::vector<P3> out;
	for (unsigned int k : idx)
		out.push_back (At (m, k));
	return out;
}

std::vector<unsigned int> NewWireframe (const Mesh &m)
{
	std::vector<unsigned int> idx (cgre::overlay::WireframeIndexBound (m));
	idx.resize (cgre::overlay::FillWireframeIndices (m, idx.data ()));
	return idx;
}

// Grille n x n de triangles.
void Grid (Mesh &m, int n)
{
	std::vector<float> v;
	for (int j = 0; j < n; j++)
		for (int i = 0; i < n; i++)
			v.insert (v.end (), { (float)i, (float)j, 0.1f * (float)((i * 7 + j * 3) % 5) });
	std::vector<unsigned int> f;
	for (int j = 0; j + 1 < n; j++)
		for (int i = 0; i + 1 < n; i++)
		{
			const unsigned int a = j * n + i, b = a + 1, c = a + n, d = c + 1;
			f.insert (f.end (), { a, b, d, a, d, c });
		}
	m.Init (0, 0);
	m.SetVertices (std::move (v));
	m.SetTriangleFaces (std::move (f));
}
}

TEST (TEST_cgre_overlay_geometry, wireframe_of_triangles_matches_the_legacy_loop)
{
	Mesh m;
	Grid (m, 12);
	unsigned int arity = 0;
	ASSERT_NE (m.UniformFaceCorners (arity), nullptr);   // chemin rapide
	EXPECT_EQ (arity, 3u);
	const auto idx = NewWireframe (m);
	EXPECT_EQ (idx.size (), 6u * m.GetNFaces ());
	EXPECT_EQ (Expand (m, idx), LegacyWireframe (m));
}

TEST (TEST_cgre_overlay_geometry, wireframe_of_mixed_faces_matches_the_legacy_loop)
{
	Mesh m;
	Grid (m, 8);
	auto quad = m.FaceAt (3);   // forme mixte : un quad, un pentagone
	quad->SetNVertices (4);
	quad->SetVertex (3, 20);
	auto penta = m.FaceAt (10);
	penta->SetNVertices (5);
	penta->SetVertex (3, 30);
	penta->SetVertex (4, 31);
	unsigned int arity = 0;
	ASSERT_EQ (m.UniformFaceCorners (arity), nullptr);   // chemin par FaceAt
	EXPECT_EQ (Expand (m, NewWireframe (m)), LegacyWireframe (m));
	EXPECT_EQ (cgre::overlay::WireframeIndexBound (m), 6u * m.GetNFaces () + 2 + 4);
}

TEST (TEST_cgre_overlay_geometry, wireframe_of_uniform_quads_matches_the_legacy_loop)
{
	Mesh m (5, 0);
	for (unsigned int i = 0; i < 5; i++)
		m.SetVertex (i, (float)i, (float)(i * i), 0.f);
	unsigned int quads[8] = { 0, 1, 2, 3, 1, 2, 3, 4 };
	m.SetFaces (2, 4, quads);
	unsigned int arity = 0;
	ASSERT_NE (m.UniformFaceCorners (arity), nullptr);
	EXPECT_EQ (arity, 4u);
	EXPECT_EQ (Expand (m, NewWireframe (m)), LegacyWireframe (m));
}

TEST (TEST_cgre_overlay_geometry, wireframe_drops_edges_with_out_of_range_vertices)
{
	Mesh m;
	Grid (m, 4);
	m.FaceAt (2)->SetVertex (1, 1000);   // l'ancienne boucle lisait hors du tableau
	const auto idx = NewWireframe (m);
	EXPECT_EQ (idx.size (), 6u * m.GetNFaces () - 4);   // deux aretes de la face 2
	for (unsigned int k : idx)
		EXPECT_LT (k, m.GetNVertices ());
}

TEST (TEST_cgre_overlay_geometry, wireframe_of_an_empty_mesh_is_empty)
{
	Mesh m;
	EXPECT_EQ (cgre::overlay::WireframeIndexBound (m), 0u);
	EXPECT_EQ (cgre::overlay::FillWireframeIndices (m, nullptr), 0u);
}

TEST (TEST_cgre_overlay_geometry, pairs_and_points_are_bounded)
{
	const std::vector<unsigned int> pairs = { 0, 1, 2, 9, 3, 4, 7 };   // 9 invalide, 7 isole
	EXPECT_FALSE (cgre::overlay::AllPairsValid (pairs, 5));
	EXPECT_EQ (cgre::overlay::ValidPairs (pairs, 5), (std::vector<unsigned int> { 0, 1, 3, 4 }));
	EXPECT_TRUE (cgre::overlay::AllPairsValid ({ 0, 1, 4, 2 }, 5));
	EXPECT_FALSE (cgre::overlay::AllPairsValid ({ 0, 1, 4 }, 5));   // taille impaire
	EXPECT_EQ (cgre::overlay::ValidIndices ({ 4, 5, 0, 99 }, 5), (std::vector<unsigned int> { 4, 0 }));
}

TEST (TEST_cgre_overlay_geometry, topologic_issue_pairs_feed_the_warning_overlay)
{
	// Les avertissements viennent de Mesh::GetTopologicIssues : des PAIRES
	// d'indices, toutes valides sur un maillage sain -- donc televersees telles
	// quelles, sans copie.
	Mesh m;
	Grid (m, 6);
	std::vector<unsigned int> nonManifold, borders;
	m.GetTopologicIssues (nonManifold, borders);
	EXPECT_FALSE (borders.empty ());
	EXPECT_TRUE (cgre::overlay::AllPairsValid (borders, m.GetNVertices ()));
	EXPECT_TRUE (cgre::overlay::AllPairsValid (nonManifold, m.GetNVertices ()));
}

TEST (TEST_cgre_overlay_geometry, vertex_normal_segments_match_the_legacy_loop)
{
	Mesh m;
	Grid (m, 5);
	m.ComputeNormals ();
	const float scale = 0.2f;
	const std::vector<float> seg = cgre::overlay::VertexNormalSegments (m, scale);
	ASSERT_EQ (seg.size (), 6u * m.GetNVertices ());
	const auto &v = m.GetVertices ();
	const auto &n = m.GetVertexNormals ();
	for (unsigned int i = 0; i < m.GetNVertices (); i++)
		for (int c = 0; c < 3; c++)
		{
			EXPECT_EQ (seg[6*i + c], v[3*i + c]);
			const float tip = v[3*i + c] + scale * n[3*i + c];   // ancienne expression
			EXPECT_EQ (seg[6*i + 3 + c], tip);
		}

	Mesh none;   // sans normales : rien
	none.Init (0, 0);
	none.SetVertices ({ 0.f, 0.f, 0.f });
	if (none.GetVertexNormals ().size () < 3)
		EXPECT_TRUE (cgre::overlay::VertexNormalSegments (none, scale).empty ());
}

#endif
