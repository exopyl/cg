#include <gtest/gtest.h>

#include <memory>
#include <string>
#include <vector>

#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/material.h"

// ===========================================================================
//  Mesh::ComputeConnectedComponents / ExtractFaces / SplitConnectedComponents
//  (src/cgmesh/mesh_components.cpp)
// ===========================================================================

namespace {

// Tetraedre unite, faces vers l'exterieur, sommets [base, base + 4).
void addTetra (std::vector<float> &v, std::vector<unsigned int> &f, float dx)
{
	const unsigned int b = (unsigned int)(v.size () / 3);
	const float p[4][3] = { { 0, 0, 0 }, { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } };
	for (const auto &q : p)
		v.insert (v.end (), { q[0] + dx, q[1], q[2] });
	const unsigned int t[4][3] = { { 0, 2, 1 }, { 0, 1, 3 }, { 0, 3, 2 }, { 1, 2, 3 } };
	for (const auto &tri : t)
		f.insert (f.end (), { b + tri[0], b + tri[1], b + tri[2] });
}

// Deux tetraedres disjoints : faces 0-3 (x = 0) et 4-7 (x = 10).
void twoTetras (Mesh &m)
{
	std::vector<float> v;
	std::vector<unsigned int> f;
	addTetra (v, f, 0.f);
	addTetra (v, f, 10.f);
	m.Init ((unsigned int)(v.size () / 3), 0);
	m.SetVertices (std::move (v));
	m.SetTriangleFaces (std::move (f));
	m.SetName ("pair");
}

double signedVolume (const Mesh &m)
{
	double vol = 0.0;
	for (unsigned int f = 0; f < m.GetNFaces (); f++)
	{
		float p[3][3];
		for (int k = 0; k < 3; k++)
			m.GetVertex ((unsigned int)m.GetFaceVertex (f, k), p[k]);
		vol += ((double)p[0][0]*((double)p[1][1]*p[2][2]-(double)p[2][1]*p[1][2])
		      - (double)p[0][1]*((double)p[1][0]*p[2][2]-(double)p[2][0]*p[1][2])
		      + (double)p[0][2]*((double)p[1][0]*p[2][1]-(double)p[2][0]*p[1][1])) / 6.0;
	}
	return vol;
}

}  // namespace

TEST (TEST_cgmesh_components, two_disjoint_solids)
{
	Mesh m;
	twoTetras (m);
	std::vector<unsigned int> comp;
	ASSERT_EQ (m.ComputeConnectedComponents (comp), 2u);
	ASSERT_EQ (comp.size (), 8u);
	for (unsigned int f = 0; f < 4; ++f)
		EXPECT_EQ (comp[f], 0u) << "numerotation par premiere face";
	for (unsigned int f = 4; f < 8; ++f)
		EXPECT_EQ (comp[f], 1u);

	auto parts = m.SplitConnectedComponents ();
	ASSERT_EQ (parts.size (), 2u);
	for (unsigned int i = 0; i < 2; ++i)
	{
		Mesh &p = *parts[i];
		EXPECT_EQ (p.GetName (), "pair_" + std::to_string (i));
		EXPECT_EQ (p.GetNVertices (), 4u) << "sommets compactes";
		EXPECT_EQ (p.GetNFaces (), 4u);
		EXPECT_NEAR (signedVolume (p), 1.0 / 6.0, 1e-6) << "orientation conservee";
	}
	float q[3];
	parts[1]->GetVertex (0, q);
	EXPECT_FLOAT_EQ (q[0], 10.f) << "la seconde piece est le tetraedre decale";
}

TEST (TEST_cgmesh_components, touching_by_one_vertex_depends_on_connectivity)
{
	// Deux tetraedres partageant le SEUL sommet 0.
	std::vector<float> v = { 0,0,0, 1,0,0, 0,1,0, 0,0,1, -1,0,0, 0,-1,0, 0,0,-1 };
	std::vector<unsigned int> f = { 0,2,1, 0,1,3, 0,3,2, 1,2,3,
	                                0,4,5, 0,6,4, 0,5,6, 4,6,5 };
	Mesh m;
	m.Init (7, 0);
	m.SetVertices (std::move (v));
	m.SetTriangleFaces (std::move (f));

	std::vector<unsigned int> comp;
	EXPECT_EQ (m.ComputeConnectedComponents (comp, Mesh::Connectivity::SharedEdge), 2u);
	EXPECT_EQ (m.ComputeConnectedComponents (comp, Mesh::Connectivity::SharedVertex), 1u);

	auto parts = m.SplitConnectedComponents (Mesh::Connectivity::SharedEdge);
	ASSERT_EQ (parts.size (), 2u);
	EXPECT_EQ (parts[0]->GetNVertices (), 4u);
	EXPECT_EQ (parts[1]->GetNVertices (), 4u) << "le sommet commun est duplique dans chaque piece";
}

TEST (TEST_cgmesh_components, unwelded_soup_is_split_until_merged)
{
	// Deux triangles d'un carre, sommets NON partages (soupe STL).
	std::vector<float> v = { 0,0,0, 1,0,0, 1,1,0,   0,0,0, 1,1,0, 0,1,0 };
	Mesh m;
	m.Init (6, 0);
	m.SetVertices (std::move (v));
	m.SetTriangleFaces ({ 0, 1, 2, 3, 4, 5 });

	std::vector<unsigned int> comp;
	EXPECT_EQ (m.ComputeConnectedComponents (comp), 2u) << "connexite par indices, pas par positions";
	m.MergeVertices ();
	EXPECT_EQ (m.ComputeConnectedComponents (comp), 1u);
}

TEST (TEST_cgmesh_components, removed_faces_are_excluded)
{
	Mesh m;
	twoTetras (m);
	for (unsigned int f = 4; f < 8; ++f)
		m.RemoveFace (f);
	std::vector<unsigned int> comp;
	EXPECT_EQ (m.ComputeConnectedComponents (comp), 1u);
	for (unsigned int f = 4; f < 8; ++f)
		EXPECT_EQ (comp[f], Mesh::kNoComponent);
	auto parts = m.SplitConnectedComponents ();
	ASSERT_EQ (parts.size (), 1u);
	EXPECT_EQ (parts[0]->GetNFaces (), 4u);
	EXPECT_EQ (parts[0]->GetNVertices (), 4u);
}

TEST (TEST_cgmesh_components, empty_mesh)
{
	Mesh m;
	std::vector<unsigned int> comp;
	EXPECT_EQ (m.ComputeConnectedComponents (comp), 0u);
	EXPECT_TRUE (comp.empty ());
	EXPECT_TRUE (m.SplitConnectedComponents ().empty ());
}

TEST (TEST_cgmesh_components, materials_are_cloned_and_renumbered)
{
	Mesh m;
	twoTetras (m);
	auto red = new MaterialColorExt ();
	red->SetName ("red");
	auto blue = new MaterialColorExt ();
	blue->SetName ("blue");
	m.Material_Add (red);    // 0
	m.Material_Add (blue);   // 1
	for (unsigned int f = 0; f < 4; ++f)
		m.SetFaceMaterialId (f, 1);   // premiere piece : blue
	for (unsigned int f = 4; f < 8; ++f)
		m.SetFaceMaterialId (f, 0);   // seconde : red

	auto parts = m.SplitConnectedComponents ();
	ASSERT_EQ (parts.size (), 2u);
	const char *expected[2] = { "blue", "red" };
	for (unsigned int i = 0; i < 2; ++i)
	{
		ASSERT_EQ (parts[i]->GetNMaterials (), 1u) << "seuls les materiaux utilises";
		EXPECT_EQ (parts[i]->GetMaterial (0)->GetName (), expected[i]);
		EXPECT_NE (parts[i]->GetMaterial (0), m.GetMaterial (i == 0 ? 1 : 0)) << "clone, pas partage";
		for (unsigned int f = 0; f < parts[i]->GetNFaces (); ++f)
			EXPECT_EQ (parts[i]->GetFaceMaterialId (f), 0);
	}
	EXPECT_EQ (m.GetNMaterials (), 2u) << "la source garde ses materiaux";
}

TEST (TEST_cgmesh_components, uv_indices_and_vertex_colors_follow)
{
	Mesh m;
	twoTetras (m);
	// Un UV par sommet, adresse par indice ; u = indice du sommet source.
	std::vector<float> uv;
	for (unsigned int i = 0; i < 8; ++i)
		uv.insert (uv.end (), { (float)i, 0.5f });
	m.SetTextureCoordinates (uv, 8);
	for (unsigned int f = 0; f < m.GetNFaces (); ++f)
	{
		auto face = m.FaceAt (f);
		face->SetUsesTextureCoordinates (true);
		for (unsigned int k = 0; k < 3; ++k)
			face->SetTexCoord (k, (unsigned int)face->GetVertex (k));
	}
	m.InitVertexColors (0.f, 0.f, 0.f);
	for (unsigned int i = 0; i < 8; ++i)
		m.SetVertexColor (i, (float)i, 0.f, 0.f);

	auto parts = m.SplitConnectedComponents ();
	ASSERT_EQ (parts.size (), 2u);
	Mesh &p = *parts[1];
	EXPECT_EQ (p.GetNTextureCoordinates (), 4u) << "tableau d'UV compacte";
	ASSERT_EQ (p.GetVertexColors ().size (), 12u);
	for (unsigned int f = 0; f < p.GetNFaces (); ++f)
	{
		auto face = p.FaceAt (f);
		EXPECT_TRUE (face->UsesTextureCoordinates ());
		for (unsigned int k = 0; k < 3; ++k)
		{
			const unsigned int v = (unsigned int)face->GetVertex (k);
			const unsigned int t = (unsigned int)face->GetTexCoordIndex (k);
			ASSERT_LT (t, p.GetNTextureCoordinates ());
			// Le sommet et son UV designent le meme sommet source (4..7).
			const float sourceIndex = p.GetTextureCoordinates ()[2 * t];
			EXPECT_FLOAT_EQ (p.GetVertexColors ()[3 * v], sourceIndex);
			EXPECT_GE (sourceIndex, 4.f);
		}
	}
}

TEST (TEST_cgmesh_components, mixed_arity_faces_are_kept)
{
	// Un quad et un triangle relies par l'arete 1-2, plus un triangle isole.
	std::vector<float> v = { 0,0,0, 1,0,0, 1,1,0, 0,1,0, 2,0.5f,0,   5,0,0, 6,0,0, 5,1,0 };
	Mesh m;
	m.Init (8, 0);
	m.SetVertices (std::move (v));
	m.SetNFaces (3);
	m.FaceAt (0)->SetQuad (0, 1, 2, 3);
	m.FaceAt (1)->SetTriangle (1, 4, 2);
	m.FaceAt (2)->SetTriangle (5, 6, 7);

	auto parts = m.SplitConnectedComponents ();
	ASSERT_EQ (parts.size (), 2u);
	ASSERT_EQ (parts[0]->GetNFaces (), 2u);
	EXPECT_EQ (parts[0]->GetFaceNVertices (0), 4);
	EXPECT_EQ (parts[0]->GetFaceNVertices (1), 3);
	EXPECT_EQ (parts[0]->GetNVertices (), 5u);
	EXPECT_EQ (parts[1]->GetNFaces (), 1u);
	EXPECT_EQ (parts[1]->GetNVertices (), 3u);
}

TEST (TEST_cgmesh_components, extract_faces_keeps_order_name_and_lines)
{
	Mesh m;
	twoTetras (m);
	m.AddLine (4, 5);   // dans la seconde piece
	m.AddLine (0, 4);   // a cheval : non repris
	auto sub = m.ExtractFaces ({ 7, 5, 99 });   // 99 : hors bornes, ignore
	ASSERT_NE (sub, nullptr);
	EXPECT_EQ (sub->GetName (), "pair");
	ASSERT_EQ (sub->GetNFaces (), 2u);
	// Face 7 = (5, 6, 7) source -> premiers sommets compactes 0, 1, 2.
	EXPECT_EQ (sub->GetFaceVertex (0, 0), 0);
	EXPECT_EQ (sub->GetFaceVertex (0, 1), 1);
	EXPECT_EQ (sub->GetFaceVertex (0, 2), 2);
	EXPECT_EQ (sub->GetNVertices (), 4u);
	ASSERT_EQ (sub->GetNLines (), 1u);

	auto parts = m.SplitConnectedComponents ();
	ASSERT_EQ (parts.size (), 2u);
	EXPECT_EQ (parts[0]->GetNLines (), 0u);
	EXPECT_EQ (parts[1]->GetNLines (), 1u);
}
