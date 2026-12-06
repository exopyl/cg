#include <gtest/gtest.h>

#include "../src/cgmesh/mesh.h"

#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

// ============================================================================
//  Occlusion ambiante par sommet portee par Mesh, et son canal de rendu
// ============================================================================
//
// Le calcul vit dans vertex_ambient_occlusion.h et a ses propres tests. Ici :
// le stockage (contrat de taille et de valeurs), sa validite estampillee contre
// la revision, les operations qui le vident, et son transport par
// BuildPolygonRenderData / BuildCreaseRenderData, sommet de rendu par sommet de
// rendu.
//
// ============================================================================

namespace {

// Deux triangles et un quad, sommets tous distincts en position : un sommet de
// rendu se rattache ainsi a son sommet source par sa seule position.
//
//   triangles : 0-1-2 et 1-3-2 (pli de 90 degres le long de 1-2)
//   quad      : 4-5-6-7, a l'ecart
void MakeMixedMesh (Mesh &m)
{
	m.Init (8, 3);
	m.SetVertex (0, 0.f, 0.f, 0.f);
	m.SetVertex (1, 1.f, 0.f, 0.f);
	m.SetVertex (2, 0.f, 1.f, 0.f);
	m.SetVertex (3, 1.f, 1.f, 1.f);
	m.SetVertex (4, 3.f, 0.f, 0.f);
	m.SetVertex (5, 4.f, 0.f, 0.f);
	m.SetVertex (6, 4.f, 1.f, 0.f);
	m.SetVertex (7, 3.f, 1.f, 0.f);
	m.FaceAt (0)->SetTriangle (0, 1, 2);
	m.FaceAt (1)->SetTriangle (1, 3, 2);
	m.FaceAt (2)->SetQuad (4, 5, 6, 7);
	m.ComputeNormals ();
}

void MakeTriangle (Mesh &m)
{
	m.Init (3, 1);
	m.SetVertex (0, 0.f, 0.f, 0.f);
	m.SetVertex (1, 1.f, 0.f, 0.f);
	m.SetVertex (2, 0.f, 1.f, 0.f);
	m.FaceAt (0)->SetTriangle (0, 1, 2);
	m.ComputeNormals ();
}

// Une valeur differente par sommet, dans [0, 1].
std::vector<float> DistinctAO (unsigned int n)
{
	std::vector<float> ao (n);
	for (unsigned int i = 0; i < n; ++i)
		ao[i] = (float)(i + 1) / (float)(n + 1);
	return ao;
}

// Sommet source d'un sommet de rendu, retrouve par position exacte. -1 si
// aucun : le rendu aurait invente une position.
int SourceVertex (const Mesh &m, const Mesh::PolygonRenderData &rd, std::size_t r)
{
	const std::vector<float> &v = m.GetVertices ();
	for (unsigned int i = 0; i < m.GetNVertices (); ++i)
		if (v[3*i] == rd.positions[3*r] && v[3*i+1] == rd.positions[3*r+1] && v[3*i+2] == rd.positions[3*r+2])
			return (int)i;
	return -1;
}

// Chaque sommet de rendu porte l'AO de son sommet source.
void ExpectParallelToSources (const Mesh &m, const Mesh::PolygonRenderData &rd, const char *what)
{
	const std::size_t nr = rd.positions.size () / 3;
	ASSERT_GT (nr, 0u) << what;
	ASSERT_EQ (rd.ambientOcclusion.size (), nr) << what;
	for (std::size_t r = 0; r < nr; ++r)
	{
		const int s = SourceVertex (m, rd, r);
		ASSERT_GE (s, 0) << what << " : sommet de rendu " << r;
		EXPECT_EQ (rd.ambientOcclusion[r], m.GetVertexAmbientOcclusion ()[(size_t)s])
			<< what << " : sommet de rendu " << r << ", source " << s;
	}
}

} // namespace

// ---------------------------------------------------------------------------
//  Contrat du stockage
// ---------------------------------------------------------------------------

TEST (TEST_cgmesh_mesh_vertex_ao, absent_by_default)
{
	Mesh m;
	MakeTriangle (m);
	EXPECT_TRUE (m.GetVertexAmbientOcclusion ().empty ());
	EXPECT_FALSE (m.IsVertexAmbientOcclusionValid ());
	EXPECT_TRUE (m.BuildPolygonRenderData ().ambientOcclusion.empty ());
}

TEST (TEST_cgmesh_mesh_vertex_ao, one_value_per_vertex_or_none)
{
	Mesh m;
	MakeTriangle (m);

	EXPECT_EQ (m.SetVertexAmbientOcclusion ({ 0.5f, 0.5f }), -1);
	EXPECT_EQ (m.SetVertexAmbientOcclusion ({ 0.5f, 0.5f, 0.5f, 0.5f }), -1);
	EXPECT_TRUE (m.GetVertexAmbientOcclusion ().empty ()) << "un refus laisse le tableau inchange";

	ASSERT_EQ (m.SetVertexAmbientOcclusion ({ 0.f, 0.5f, 1.f }), 0);
	EXPECT_TRUE (m.IsVertexAmbientOcclusionValid ());

	ASSERT_EQ (m.SetVertexAmbientOcclusion ({}), 0);
	EXPECT_TRUE (m.GetVertexAmbientOcclusion ().empty ());
	EXPECT_FALSE (m.IsVertexAmbientOcclusionValid ());
}

TEST (TEST_cgmesh_mesh_vertex_ao, values_outside_the_unit_interval_are_refused)
{
	Mesh m;
	MakeTriangle (m);
	ASSERT_EQ (m.SetVertexAmbientOcclusion ({ 1.f, 1.f, 1.f }), 0);

	const float nan = std::numeric_limits<float>::quiet_NaN ();
	EXPECT_EQ (m.SetVertexAmbientOcclusion ({ 0.5f, -0.01f, 0.5f }), -1);
	EXPECT_EQ (m.SetVertexAmbientOcclusion ({ 0.5f, 1.01f, 0.5f }), -1);
	EXPECT_EQ (m.SetVertexAmbientOcclusion ({ 0.5f, nan, 0.5f }), -1);

	const std::vector<float> kept = { 1.f, 1.f, 1.f };
	EXPECT_EQ (m.GetVertexAmbientOcclusion (), kept) << "un refus laisse le tableau inchange";
}

TEST (TEST_cgmesh_mesh_vertex_ao, setting_keeps_the_revision_and_changes_the_key)
{
	Mesh m;
	MakeTriangle (m);
	const uint64_t revision = m.GetRevision ();
	const uint64_t key0 = m.GetVertexAmbientOcclusionKey ();

	ASSERT_EQ (m.SetVertexAmbientOcclusion ({ 0.2f, 0.4f, 0.6f }), 0);
	EXPECT_EQ (m.GetRevision (), revision)
		<< "l'AO est une donnee de rendu : l'incrementer perimerait tangentes et tenseurs";
	const uint64_t key1 = m.GetVertexAmbientOcclusionKey ();
	EXPECT_NE (key1, key0);

	// Meme contenu reecrit : la cle change quand meme, le cache n'a pas a
	// comparer des tableaux.
	ASSERT_EQ (m.SetVertexAmbientOcclusion ({ 0.2f, 0.4f, 0.6f }), 0);
	EXPECT_NE (m.GetVertexAmbientOcclusionKey (), key1);

	const uint64_t key2 = m.GetVertexAmbientOcclusionKey ();
	ASSERT_EQ (m.SetVertexAmbientOcclusion ({}), 0);
	EXPECT_NE (m.GetVertexAmbientOcclusionKey (), key2) << "l'effacement doit atteindre le cache";
}

// ---------------------------------------------------------------------------
//  Invalidation
// ---------------------------------------------------------------------------

TEST (TEST_cgmesh_mesh_vertex_ao, moving_the_vertices_invalidates_it)
{
	Mesh m;
	MakeTriangle (m);
	ASSERT_EQ (m.SetVertexAmbientOcclusion ({ 0.2f, 0.4f, 0.6f }), 0);

	const std::vector<float> moved = { 0.f, 0.f, 1.f,  1.f, 0.f, 0.f,  0.f, 1.f, 0.f };
	m.SetVertices (3, moved.data ());

	EXPECT_EQ (m.GetVertexAmbientOcclusion ().size (), 3u) << "meme compte : le tableau survit";
	EXPECT_FALSE (m.IsVertexAmbientOcclusionValid ());
	EXPECT_TRUE (m.BuildPolygonRenderData ().ambientOcclusion.empty ())
		<< "une AO perimee ne doit pas atteindre le rendu";
	EXPECT_TRUE (m.BuildCreaseRenderData (30.f).ambientOcclusion.empty ());
}

TEST (TEST_cgmesh_mesh_vertex_ao, editing_the_topology_or_a_material_invalidates_it)
{
	{
		Mesh m;
		MakeTriangle (m);
		ASSERT_EQ (m.SetVertexAmbientOcclusion ({ 0.2f, 0.4f, 0.6f }), 0);
		m.FaceAt (0)->SetTriangle (0, 2, 1);
		EXPECT_FALSE (m.IsVertexAmbientOcclusionValid ()) << "enroulement retourne";
	}
	{
		Mesh m;
		MakeTriangle (m);
		ASSERT_EQ (m.SetVertexAmbientOcclusion ({ 0.2f, 0.4f, 0.6f }), 0);
		m.IncrementRevision ();
		EXPECT_FALSE (m.IsVertexAmbientOcclusionValid ()) << "toute ecriture de donnees source";
	}
}

TEST (TEST_cgmesh_mesh_vertex_ao, normals_do_not_invalidate_it)
{
	// Une normale est une derivation : la recalculer ne change pas la geometrie
	// que l'AO decrit, et le passage d'un ombrage a l'autre ne doit pas la perdre.
	Mesh m;
	MakeTriangle (m);
	ASSERT_EQ (m.SetVertexAmbientOcclusion ({ 0.2f, 0.4f, 0.6f }), 0);
	m.ComputeNormals ();
	EXPECT_TRUE (m.IsVertexAmbientOcclusionValid ());
	EXPECT_FALSE (m.BuildPolygonRenderData (true).ambientOcclusion.empty ());
	EXPECT_FALSE (m.BuildCreaseRenderData (30.f).ambientOcclusion.empty ());
}

TEST (TEST_cgmesh_mesh_vertex_ao, operations_that_change_the_vertex_count_drop_it)
{
	{
		Mesh m;
		MakeTriangle (m);
		ASSERT_EQ (m.SetVertexAmbientOcclusion ({ 0.2f, 0.4f, 0.6f }), 0);
		const std::vector<float> four = { 0.f,0.f,0.f, 1.f,0.f,0.f, 0.f,1.f,0.f, 1.f,1.f,0.f };
		m.SetVertices (4, four.data ());
		EXPECT_TRUE (m.GetVertexAmbientOcclusion ().empty ()) << "SetVertices (n, p)";
	}
	{
		Mesh m;
		MakeTriangle (m);
		ASSERT_EQ (m.SetVertexAmbientOcclusion ({ 0.2f, 0.4f, 0.6f }), 0);
		m.SetVertices (std::vector<float> { 0.f,0.f,0.f, 1.f,0.f,0.f, 0.f,1.f,0.f, 1.f,1.f,0.f });
		EXPECT_TRUE (m.GetVertexAmbientOcclusion ().empty ()) << "SetVertices (vector)";
	}
	{
		Mesh m;
		MakeTriangle (m);
		ASSERT_EQ (m.SetVertexAmbientOcclusion ({ 0.2f, 0.4f, 0.6f }), 0);
		Mesh other;
		MakeTriangle (other);
		m.Append (&other);
		ASSERT_EQ (m.GetNVertices (), 6u);
		EXPECT_TRUE (m.GetVertexAmbientOcclusion ().empty ()) << "Append";
	}
	{
		Mesh m;
		MakeTriangle (m);
		ASSERT_EQ (m.SetVertexAmbientOcclusion ({ 0.2f, 0.4f, 0.6f }), 0);
		const uint64_t key = m.GetVertexAmbientOcclusionKey ();
		m.Init (3, 1);
		EXPECT_TRUE (m.GetVertexAmbientOcclusion ().empty ()) << "Init";
		EXPECT_NE (m.GetVertexAmbientOcclusionKey (), key) << "Init";
	}
}

// ---------------------------------------------------------------------------
//  Canal de rendu
// ---------------------------------------------------------------------------

TEST (TEST_cgmesh_mesh_vertex_ao, smooth_render_data_shares_the_vertex_values)
{
	Mesh m;
	MakeTriangle (m);
	const std::vector<float> ao = { 0.f, 0.25f, 1.f };
	ASSERT_EQ (m.SetVertexAmbientOcclusion (ao), 0);

	const Mesh::PolygonRenderData rd = m.BuildPolygonRenderData (false);
	EXPECT_EQ (rd.ambientOcclusion, ao) << "triangles lisses : sommets de rendu = sommets";
}

TEST (TEST_cgmesh_mesh_vertex_ao, every_layout_keeps_the_channel_parallel_to_the_positions)
{
	Mesh m;
	MakeMixedMesh (m);
	ASSERT_EQ (m.SetVertexAmbientOcclusion (DistinctAO (m.GetNVertices ())), 0);

	// Lisse : triangles partages + quad developpe. Franc : tout developpe.
	// Aretes vives : un sommet de rendu par (sommet, normale de coin) -- le pli
	// de 90 degres en dedouble deux.
	ExpectParallelToSources (m, m.BuildPolygonRenderData (false), "lisse");
	ExpectParallelToSources (m, m.BuildPolygonRenderData (true),  "franc");
	ExpectParallelToSources (m, m.BuildCreaseRenderData (30.f),   "aretes vives");

	const Mesh::PolygonRenderData crease = m.BuildCreaseRenderData (30.f);
	EXPECT_GT (crease.positions.size () / 3, (size_t)m.GetNVertices ())
		<< "le pli doit dedoubler des sommets, sinon ce cas n'exerce pas l'expansion";
}

TEST (TEST_cgmesh_mesh_vertex_ao, a_copy_carries_it)
{
	Mesh m;
	MakeTriangle (m);
	ASSERT_EQ (m.SetVertexAmbientOcclusion ({ 0.2f, 0.4f, 0.6f }), 0);
	const Mesh copy (m);
	EXPECT_TRUE (copy.IsVertexAmbientOcclusionValid ());
	EXPECT_EQ (copy.GetVertexAmbientOcclusion (), m.GetVertexAmbientOcclusion ());
}
