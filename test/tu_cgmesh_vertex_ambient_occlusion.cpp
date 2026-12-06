#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

#include <cgmath/context.h>

#include "../src/cgmesh/bvh.h"
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/parallel_ranges.h"
#include "../src/cgmesh/surface_basic.h"
#include "../src/cgmesh/thickness.h"
#include "../src/cgmesh/vertex_ambient_occlusion.h"
#include "../src/cgmesh/vmeshes.h"
#include "../src/cgmesh/vmeshes_io.h"

namespace
{
using cgmesh_internal::ScopedParallelTuning;

// Grille plane de n x n quads (deux triangles chacun) : origin + u*U + v*V,
// u, v dans [0, 1]. La normale d'enroulement vaut U x V.
std::unique_ptr<Mesh> MakeGrid (const std::array<float, 3> &origin,
                                const std::array<float, 3> &U,
                                const std::array<float, 3> &V,
                                unsigned int n)
{
	std::vector<float> verts;
	for (unsigned int j = 0; j <= n; ++j)
		for (unsigned int i = 0; i <= n; ++i)
		{
			const float u = (float)i / (float)n, v = (float)j / (float)n;
			for (int d = 0; d < 3; ++d)
				verts.push_back (origin[d] + u * U[d] + v * V[d]);
		}
	std::vector<unsigned int> tris;
	for (unsigned int j = 0; j < n; ++j)
		for (unsigned int i = 0; i < n; ++i)
		{
			const unsigned int a = j * (n + 1) + i, b = a + 1, c = a + n + 2, e = a + n + 1;
			tris.insert (tris.end (), { a, b, c,  a, c, e });
		}
	auto m = std::make_unique<Mesh> ();
	m->Init ();
	m->SetVertices ((unsigned int)(verts.size () / 3), verts.data ());
	m->SetFaces ((unsigned int)(tris.size () / 3), 3, tris.data ());
	return m;
}

// Indice du sommet (i, j) d'une grille de n x n quads.
unsigned int GridVertex (unsigned int i, unsigned int j, unsigned int n)
{
	return j * (n + 1) + i;
}

// Moyenne de l'AO sur la colonne i de la grille (sommets d'abscisse u = i / n),
// bords en v exclus.
float ColumnMean (const std::vector<float> &ao, unsigned int i, unsigned int n)
{
	float s = 0.f;
	for (unsigned int j = 1; j < n; ++j)
		s += ao[GridVertex (i, j, n)];
	return s / (float)(n - 1);
}

// Diedre de cote 1 : un sol z = 0 (normale +z, normales de sommet calculees par
// le maillage) et un mur x = 0 (normale +x, SANS normales de sommet : la
// fonction les deduit des triangles). Deux maillages : l'occultation du sol par
// le mur passe d'un maillage a l'autre.
struct Dihedral
{
	static constexpr unsigned int n = 20;
	std::unique_ptr<Mesh> floor, wall;
	Dihedral ()
	{
		floor = MakeGrid ({ 0.f, 0.f, 0.f }, { 1.f, 0.f, 0.f }, { 0.f, 1.f, 0.f }, n);
		floor->ComputeNormals ();
		wall  = MakeGrid ({ 0.f, 1.f, 0.f }, { 0.f, 0.f, 1.f }, { 0.f, -1.f, 0.f }, n);
		EXPECT_TRUE (wall->GetVertexNormals ().empty ());
	}
	std::vector<Mesh*> Scene () const { return { floor.get (), wall.get () }; }
};

class AbortAfter : public Context
{
public:
	explicit AbortAfter (int calls) : m_left (calls) {}
	bool IsAborted () const override { return m_left.fetch_sub (1) <= 0; }
private:
	mutable std::atomic<int> m_left;
};

std::string Environment (const char *name)
{
#if defined (_MSC_VER)
	char *value = nullptr;
	std::size_t length = 0;
	if (_dupenv_s (&value, &length, name) != 0 || value == nullptr)
		return {};
	const std::string text (value);
	std::free (value);
	return text;
#else
	const char *value = std::getenv (name);
	return value ? std::string (value) : std::string ();
#endif
}
}

// Un plan seul n'occulte aucun de ses sommets : le decalage de l'origine le long
// de la normale empeche l'auto-intersection, y compris aux bords et aux coins.
TEST (TEST_cgmesh_vertex_ao, PlaneAloneIsUnoccluded)
{
	auto plane = MakeGrid ({ -1.f, -1.f, 0.f }, { 2.f, 0.f, 0.f }, { 0.f, 2.f, 0.f }, 16);
	plane->ComputeNormals ();
	std::vector<std::vector<float>> ao;
	VertexAOParams params;
	params.maxDistanceRel = 1.f;
	ASSERT_TRUE (ComputeVertexAmbientOcclusion ({ plane.get () }, params, ao));
	ASSERT_EQ (ao.size (), 1u);
	ASSERT_EQ (ao[0].size (), (size_t)plane->GetNVertices ());
	for (size_t i = 0; i < ao[0].size (); ++i)
		EXPECT_NEAR (ao[0][i], 1.f, 1e-3f) << "sommet " << i;
}

// Cube ferme, convexe, sommets partages par trois faces (normale de sommet en
// diagonale) : vu de l'exterieur, rien n'occulte. Normales retournees vers
// l'interieur : en twoSided, tout rayon rencontre une paroi avant tMax ; par
// defaut (une face), il traverse ces parois, vues de dos.
TEST (TEST_cgmesh_vertex_ao, ClosedCubeOpenOutsideEnclosedInside)
{
	std::unique_ptr<Mesh> cube (CreateCube (true));
	cube->ComputeNormals ();
	const unsigned int nv = cube->GetNVertices ();
	ASSERT_EQ (cube->GetVertexNormals ().size (), 3 * (size_t)nv);
	for (unsigned int i = 0; i < nv; ++i)   // normales sortantes : meme signe que la position
	{
		const float *p = &cube->GetVertices ()[3*i], *q = &cube->GetVertexNormals ()[3*i];
		ASSERT_GT (p[0]*q[0] + p[1]*q[1] + p[2]*q[2], 0.f) << "sommet " << i;
	}

	VertexAOParams params;
	params.maxDistanceRel = 1.f;
	std::vector<std::vector<float>> ao;
	ASSERT_TRUE (ComputeVertexAmbientOcclusion ({ cube.get () }, params, ao));
	for (unsigned int i = 0; i < nv; ++i)
		EXPECT_NEAR (ao[0][i], 1.f, 1e-3f) << "exterieur, sommet " << i;

	std::vector<float> inward = cube->GetVertexNormals ();
	for (float &c : inward) c = -c;
	ASSERT_EQ (cube->SetVertexNormals (inward), 0);
	ASSERT_TRUE (ComputeVertexAmbientOcclusion ({ cube.get () }, params, ao));
	for (unsigned int i = 0; i < nv; ++i)
		EXPECT_NEAR (ao[0][i], 1.f, 1e-3f) << "interieur, une face, sommet " << i;
	params.twoSided = true;
	ASSERT_TRUE (ComputeVertexAmbientOcclusion ({ cube.get () }, params, ao));
	for (unsigned int i = 0; i < nv; ++i)
		EXPECT_NEAR (ao[0][i], 0.f, 1e-3f) << "interieur, deux faces, sommet " << i;
}

// Diedre : le sol est plus occulte pres de l'arete qu'au loin, et le mur aussi.
// Au loin (u = 1, a distance 1 de l'autre plan, au-dela de tMax = 0,1 x sqrt(3)),
// l'AO vaut exactement 1.
TEST (TEST_cgmesh_vertex_ao, DihedralDarkerNearTheEdge)
{
	Dihedral dh;
	const unsigned int n = Dihedral::n;
	std::vector<std::vector<float>> ao;
	ASSERT_TRUE (ComputeVertexAmbientOcclusion (dh.Scene (), VertexAOParams (), ao));
	ASSERT_EQ (ao.size (), 2u);

	for (int s = 0; s < 2; ++s)
	{
		const float nearEdge = ColumnMean (ao[s], 1, n);   // u = 0,05
		const float far      = ColumnMean (ao[s], n, n);   // u = 1
		EXPECT_NEAR (far, 1.f, 1e-6f) << (s ? "mur" : "sol");
		EXPECT_LT (nearEdge, far - 0.15f) << (s ? "mur" : "sol");
		EXPECT_GT (nearEdge, 0.f) << (s ? "mur" : "sol");
		// Decroissance monotone en se rapprochant de l'arete, sur la portee de tMax.
		EXPECT_LT (ColumnMean (ao[s], 1, n), ColumnMean (ao[s], 3, n)) << (s ? "mur" : "sol");
	}
}

// twoSided = false : un rayon traverse la face arriere d'un triangle. Un toit
// z = 0,05 dont la normale regarde vers le HAUT presente sa face arriere au sol.
TEST (TEST_cgmesh_vertex_ao, TwoSidedControlsBackFaceOcclusion)
{
	const unsigned int n = 10;
	auto floor = MakeGrid ({ 0.f, 0.f, 0.f },   { 1.f, 0.f, 0.f }, { 0.f, 1.f, 0.f }, n);
	auto roof  = MakeGrid ({ -1.f, -1.f, 0.05f }, { 3.f, 0.f, 0.f }, { 0.f, 3.f, 0.f }, n);
	const std::vector<Mesh*> scene = { floor.get (), roof.get () };

	VertexAOParams params;
	std::vector<std::vector<float>> ao;
	params.twoSided = true;
	ASSERT_TRUE (ComputeVertexAmbientOcclusion (scene, params, ao));
	const float covered = ao[0][GridVertex (n / 2, n / 2, n)];
	EXPECT_LT (covered, 0.1f);

	params.twoSided = false;
	ASSERT_TRUE (ComputeVertexAmbientOcclusion (scene, params, ao));
	EXPECT_NEAR (ao[0][GridVertex (n / 2, n / 2, n)], 1.f, 1e-6f);
}

// 1 fil et 7 fils donnent le meme champ, a tolerance : chaque sommet est
// calcule independamment, avec une graine tiree de son rang dans la scene.
// Grilles de 60 x 60 quads : 7 442 sommets, soit 30 blocs de 256 a se
// partager.
TEST (TEST_cgmesh_vertex_ao, OneThreadMatchesSevenThreads)
{
	const unsigned int n = 60;
	auto floor = MakeGrid ({ 0.f, 0.f, 0.f }, { 1.f, 0.f, 0.f }, { 0.f, 1.f, 0.f }, n);
	auto wall  = MakeGrid ({ 0.f, 1.f, 0.f }, { 0.f, 0.f, 1.f }, { 0.f, -1.f, 0.f }, n);
	const std::vector<Mesh*> scene = { floor.get (), wall.get () };
	VertexAOParams params;
	params.rays = 16;

	std::vector<std::vector<float>> one, seven;
	{
		ScopedParallelTuning t (1, (size_t)4 << 20);
		ASSERT_TRUE (ComputeVertexAmbientOcclusion (scene, params, one));
	}
	{
		ScopedParallelTuning t (7, (size_t)4 << 20);
		ASSERT_TRUE (ComputeVertexAmbientOcclusion (scene, params, seven));
	}
	ASSERT_EQ (one.size (), seven.size ());
	int occluded = 0;
	for (size_t m = 0; m < one.size (); ++m)
	{
		ASSERT_EQ (one[m].size (), seven[m].size ());
		for (size_t i = 0; i < one[m].size (); ++i)
		{
			EXPECT_NEAR (one[m][i], seven[m][i], 1e-5f) << "maillage " << m << ", sommet " << i;
			if (one[m][i] < 1.f) ++occluded;
		}
	}
	EXPECT_GT (occluded, 500);   // le champ n'est pas trivialement constant
}

// Annulation : avant tout calcul, puis en cours de boucle (les deux premiers
// appels sont les controles qui encadrent la construction du BVH).
TEST (TEST_cgmesh_vertex_ao, AbortReturnsFalseAndEmptiesOutput)
{
	Dihedral dh;
	std::vector<std::vector<float>> ao;

	AbortAfter immediately (0);
	EXPECT_FALSE (ComputeVertexAmbientOcclusion (dh.Scene (), VertexAOParams (), ao, &immediately));
	EXPECT_TRUE (ao.empty ());

	for (const unsigned int threads : { 1u, 4u })
	{
		ScopedParallelTuning t (threads, (size_t)4 << 20);
		AbortAfter inLoop (2);
		ao.assign (3, std::vector<float> (5, 0.5f));
		EXPECT_FALSE (ComputeVertexAmbientOcclusion (dh.Scene (), VertexAOParams (), ao, &inLoop))
			<< threads << " fil(s)";
		EXPECT_TRUE (ao.empty ());
	}

	AbortAfter never (1 << 30);
	EXPECT_TRUE (ComputeVertexAmbientOcclusion (dh.Scene (), VertexAOParams (), ao, &never));
	EXPECT_EQ (ao.size (), 2u);
}

TEST (TEST_cgmesh_vertex_ao, InvalidParametersAndDegenerateScenes)
{
	Dihedral dh;
	std::vector<std::vector<float>> ao;
	VertexAOParams p;
	p.rays = 0;
	EXPECT_FALSE (ComputeVertexAmbientOcclusion (dh.Scene (), p, ao));
	EXPECT_TRUE (ao.empty ());
	p = VertexAOParams ();
	p.maxDistanceRel = 0.f;
	EXPECT_FALSE (ComputeVertexAmbientOcclusion (dh.Scene (), p, ao));
	p.maxDistanceRel = std::nanf ("");
	EXPECT_FALSE (ComputeVertexAmbientOcclusion (dh.Scene (), p, ao));

	// Scene vide, entree nulle : succes, une sortie par entree.
	EXPECT_TRUE (ComputeVertexAmbientOcclusion ({}, VertexAOParams (), ao));
	EXPECT_TRUE (ao.empty ());
	EXPECT_TRUE (ComputeVertexAmbientOcclusion ({ nullptr, dh.floor.get () }, VertexAOParams (), ao));
	ASSERT_EQ (ao.size (), 2u);
	EXPECT_TRUE (ao[0].empty ());
	EXPECT_EQ (ao[1].size (), (size_t)dh.floor->GetNVertices ());
}

// Defaut : twoSided = false.
TEST (TEST_cgmesh_vertex_ao, DefaultIsOneSided)
{
	EXPECT_FALSE (VertexAOParams ().twoSided);
}

// Plan incline loin de l'origine (1e6, ou la resolution d'un float vaut
// 0,0625), a pas non entiers : aucun sommet ne s'occulte lui-meme.
TEST (TEST_cgmesh_vertex_ao, FarFromOriginTiltedPlaneIsUnoccluded)
{
	const float o = 1e6f;
	auto plane = MakeGrid ({ o, o, o }, { 1601.3f, 0.f, 1598.7f }, { 0.f, 1598.9f, 1601.1f }, 16);
	plane->ComputeNormals ();
	VertexAOParams params;
	params.maxDistanceRel = 1.f;
	params.twoSided = true;   // l'auto-intersection se voit des deux cotes
	std::vector<std::vector<float>> ao;
	ASSERT_TRUE (ComputeVertexAmbientOcclusion ({ plane.get () }, params, ao));
	for (size_t i = 0; i < ao[0].size (); ++i)
		EXPECT_NEAR (ao[0][i], 1.f, 1e-3f) << "sommet " << i;
}

// Le cube de ClosedCubeOpenOutsideEnclosedInside, mis a l'echelle 1000 et translate de 1e6 :
// la resolution des coordonnees (0,0625) y depasse le decalage d'origine
// (1e-5 x diagonale = 0,035) tant que les coordonnees restent absolues.
TEST (TEST_cgmesh_vertex_ao, FarFromOriginClosedCube)
{
	std::unique_ptr<Mesh> cube (CreateCube (true));
	std::vector<float> v = cube->GetVertices ();
	for (float &c : v) c = 1e6f + 1000.f * c;
	ASSERT_EQ (cube->SetVertices (v), 0);
	cube->ComputeNormals ();
	const unsigned int nv = cube->GetNVertices ();

	VertexAOParams params;
	params.maxDistanceRel = 1.f;
	params.twoSided = true;
	std::vector<std::vector<float>> ao;
	ASSERT_TRUE (ComputeVertexAmbientOcclusion ({ cube.get () }, params, ao));
	for (unsigned int i = 0; i < nv; ++i)
		EXPECT_NEAR (ao[0][i], 1.f, 1e-3f) << "exterieur, sommet " << i;

	std::vector<float> inward = cube->GetVertexNormals ();
	for (float &c : inward) c = -c;
	ASSERT_EQ (cube->SetVertexNormals (inward), 0);
	ASSERT_TRUE (ComputeVertexAmbientOcclusion ({ cube.get () }, params, ao));
	for (unsigned int i = 0; i < nv; ++i)
		EXPECT_NEAR (ao[0][i], 0.f, 1e-3f) << "interieur, sommet " << i;
}

// Le meme diedre, translate de 1e6 et mis a l'echelle 1000 : meme verdict.
TEST (TEST_cgmesh_vertex_ao, FarFromOriginDihedralKeepsItsGradient)
{
	const unsigned int n = 20;
	const float o = 1e6f, L = 1000.f;
	auto floor = MakeGrid ({ o, o, o },     { L, 0.f, 0.f }, { 0.f, L, 0.f }, n);
	auto wall  = MakeGrid ({ o, o + L, o }, { 0.f, 0.f, L }, { 0.f, -L, 0.f }, n);
	std::vector<std::vector<float>> ao;
	ASSERT_TRUE (ComputeVertexAmbientOcclusion ({ floor.get (), wall.get () }, VertexAOParams (), ao));
	for (int s = 0; s < 2; ++s)
	{
		EXPECT_NEAR (ColumnMean (ao[s], n, n), 1.f, 1e-6f) << s;
		EXPECT_LT (ColumnMean (ao[s], 1, n), 0.85f) << s;
	}
}

// Un sommet NaN en tete de scene ne doit ni empoisonner la boite (tout a 1),
// ni occulter : il recoit 1, et le diedre qui suit garde son degrade.
TEST (TEST_cgmesh_vertex_ao, NonFiniteVertexIsIgnored)
{
	Dihedral dh;
	const unsigned int n = Dihedral::n;
	const float nan = std::nanf ("");
	auto bad = std::make_unique<Mesh> ();
	bad->Init ();
	std::vector<float> v = { nan, nan, nan,  0.5f, 0.5f, 0.5f,  0.6f, 0.5f, 0.5f };
	std::vector<unsigned int> f = { 0, 1, 2 };   // triangle a sommet NaN : ecarte
	bad->SetVertices (3, v.data ());
	bad->SetFaces (1, 3, f.data ());
	std::vector<std::vector<float>> ao;
	ASSERT_TRUE (ComputeVertexAmbientOcclusion ({ bad.get (), dh.floor.get (), dh.wall.get () },
	                                            VertexAOParams (), ao));
	ASSERT_EQ (ao.size (), 3u);
	EXPECT_EQ (ao[0][0], 1.f);
	EXPECT_NEAR (ColumnMean (ao[1], n, n), 1.f, 1e-6f);
	EXPECT_LT (ColumnMean (ao[1], 1, n), ColumnMean (ao[1], n, n) - 0.15f);
}

// Une normale NaN laisse le sommet a 1 sans toucher ses voisins.
TEST (TEST_cgmesh_vertex_ao, NonFiniteNormalGivesOne)
{
	Dihedral dh;
	const unsigned int n = Dihedral::n;
	std::vector<float> nrm = dh.floor->GetVertexNormals ();
	const unsigned int target = GridVertex (1, n / 2, n);   // pres de l'arete
	nrm[3*target] = std::nanf ("");
	ASSERT_EQ (dh.floor->SetVertexNormals (nrm), 0);
	std::vector<std::vector<float>> ao;
	ASSERT_TRUE (ComputeVertexAmbientOcclusion (dh.Scene (), VertexAOParams (), ao));
	EXPECT_EQ (ao[0][target], 1.f);
	EXPECT_LT (ao[0][GridVertex (1, n / 2 + 1, n)], 0.9f);   // voisin, calcule
}

// Maillage sans faces (nuage) : il n'occulte rien, mais ses sommets munis d'une
// normale sont occultes par les autres maillages ; un sommet isole, sans normale
// stockee ni triangle pour en deduire une, recoit 1.
TEST (TEST_cgmesh_vertex_ao, FacelessMeshAndIsolatedVertex)
{
	Dihedral dh;
	auto cloud = std::make_unique<Mesh> ();
	cloud->Init ();
	std::vector<float> pv = { 0.02f, 0.5f, 0.001f,   0.9f, 0.5f, 0.001f };
	cloud->SetVertices (2, pv.data ());
	ASSERT_EQ (cloud->SetVertexNormals (std::vector<float> { 0.f, 0.f, 1.f,  0.f, 0.f, 1.f }), 0);

	auto lone = std::make_unique<Mesh> ();
	lone->Init ();
	std::vector<float> lv = { 0.f, 0.f, 2.f,  1.f, 0.f, 2.f,  0.f, 1.f, 2.f,  0.02f, 0.5f, 0.001f };
	std::vector<unsigned int> lf = { 0, 1, 2 };   // le sommet 3 n'appartient a aucun triangle
	lone->SetVertices (4, lv.data ());
	lone->SetFaces (1, 3, lf.data ());
	ASSERT_TRUE (lone->GetVertexNormals ().empty ());

	std::vector<std::vector<float>> ao;
	ASSERT_TRUE (ComputeVertexAmbientOcclusion ({ dh.floor.get (), dh.wall.get (), cloud.get (), lone.get () },
	                                            VertexAOParams (), ao));
	ASSERT_EQ (ao[2].size (), 2u);
	EXPECT_LT (ao[2][0], 0.85f);              // contre le mur
	EXPECT_NEAR (ao[2][1], 1.f, 1e-6f);       // loin du mur
	EXPECT_EQ (ao[3][3], 1.f);                // isole, sans normale
}

// ---------------------------------------------------------------------------
//  Mesures (S0, S3 de feasibility_ambient_occlusion.md), desactivees par
//  defaut. CG_AO_BENCH_GLB designe le GLB a mesurer (hephaistos.glb) ;
//  lancer avec --gtest_also_run_disabled_tests en Release.
// ---------------------------------------------------------------------------

namespace
{
struct BenchScene
{
	VMeshes vm;
	std::vector<Mesh*> meshes;
	unsigned int nv = 0, nf = 0;
	bool Load (const std::string &path)
	{
		if (!VMeshesIO::load (vm, path.c_str ()))
			return false;
		for (Mesh *m : vm.GetMeshes ())
			if (m)
			{
				meshes.push_back (m);
				nv += m->GetNVertices ();
				nf += m->GetNFaces ();
			}
		return !meshes.empty ();
	}
};

double Seconds (std::chrono::steady_clock::time_point a, std::chrono::steady_clock::time_point b)
{
	return std::chrono::duration<double> (b - a).count ();
}
}

// S0 : debit d'un fil sur le BVH fusionne de la scene, rayons tires depuis un
// sommet sur 8, 32 rayons pondere en cosinus autour de la normale, comme le
// calcul d'AO. nearest sans borne, puis occluded borne a 0,1 x diagonale.
TEST (TEST_cgmesh_vertex_ao, DISABLED_BenchRayThroughput)
{
	const std::string path = Environment ("CG_AO_BENCH_GLB");
	if (path.empty ()) GTEST_SKIP () << "CG_AO_BENCH_GLB non defini";
	BenchScene sc;
	ASSERT_TRUE (sc.Load (path));
	std::printf ("[S0] %zu maillages, %u sommets, %u faces\n", sc.meshes.size (), sc.nv, sc.nf);

	std::vector<float> verts, normals;
	std::vector<unsigned int> tris;
	for (Mesh *m : sc.meshes)
	{
		const unsigned int base = (unsigned int)(verts.size () / 3);
		const unsigned int nv = m->GetNVertices ();
		verts.insert (verts.end (), m->GetVertices ().begin (), m->GetVertices ().begin () + 3 * (size_t)nv);
		if (m->GetVertexNormals ().size () != 3 * (size_t)nv)
			m->ComputeNormals ();
		normals.insert (normals.end (), m->GetVertexNormals ().begin (), m->GetVertexNormals ().end ());
		for (unsigned int i : m->GetTriangles ())
			tris.push_back (i + base);
	}
	const unsigned int total = (unsigned int)(verts.size () / 3);
	float lo[3] = { 1e30f, 1e30f, 1e30f }, hi[3] = { -1e30f, -1e30f, -1e30f };
	for (unsigned int i = 0; i < total; ++i)
		for (int d = 0; d < 3; ++d) { lo[d] = std::min (lo[d], verts[3*i+d]); hi[d] = std::max (hi[d], verts[3*i+d]); }
	const float diag = std::sqrt ((hi[0]-lo[0])*(hi[0]-lo[0]) + (hi[1]-lo[1])*(hi[1]-lo[1]) + (hi[2]-lo[2])*(hi[2]-lo[2]));
	std::printf ("[S0] diagonale %.3f, %zu triangles\n", diag, tris.size () / 3);

	BVH bvh;
	auto t0 = std::chrono::steady_clock::now ();
	bvh.build (verts.data (), total, std::move (tris));
	auto t1 = std::chrono::steady_clock::now ();
	std::printf ("[S0] construction du BVH : %.3f s\n", Seconds (t0, t1));

	const int rays = 32;
	std::vector<Vector3f> origins, dirs;
	for (unsigned int g = 0; g < total; g += 8)
	{
		Vector3f nrm (normals[3*g], normals[3*g+1], normals[3*g+2]);
		if (nrm.getLength () < 1e-20f) continue;
		nrm.Normalize ();
		Vector3f t = (std::fabs (nrm[0]) < 0.9f) ? Vector3f (1.f, 0.f, 0.f) : Vector3f (0.f, 1.f, 0.f);
		Vector3f b = nrm.CrossProduct (t); b.Normalize ();
		t = b.CrossProduct (nrm);
		const Vector3f o (verts[3*g] + 1e-5f * diag * nrm[0], verts[3*g+1] + 1e-5f * diag * nrm[1], verts[3*g+2] + 1e-5f * diag * nrm[2]);
		for (int k = 0; k < rays; ++k)
		{
			const float u1 = ((float)k + 0.5f) / (float)rays, phi = 6.2831853f * (float)k * 0.618034f;
			const float s = std::sqrt (u1), c = std::sqrt (1.f - u1);
			Vector3f d (s * std::cos (phi) * t[0] + s * std::sin (phi) * b[0] + c * nrm[0],
			            s * std::cos (phi) * t[1] + s * std::sin (phi) * b[1] + c * nrm[1],
			            s * std::cos (phi) * t[2] + s * std::sin (phi) * b[2] + c * nrm[2]);
			d.Normalize ();
			origins.push_back (o);
			dirs.push_back (d);
		}
	}
	const size_t nr = dirs.size ();

	int hitN = 0;
	t0 = std::chrono::steady_clock::now ();
	for (size_t r = 0; r < nr; ++r)
		if (bvh.nearest (origins[r], dirs[r], 0.f) >= 0.f) ++hitN;
	t1 = std::chrono::steady_clock::now ();
	const double sN = Seconds (t0, t1);

	int hitO = 0;
	t0 = std::chrono::steady_clock::now ();
	for (size_t r = 0; r < nr; ++r)
		if (bvh.occluded (origins[r], dirs[r], 0.f, 0.1f * diag)) ++hitO;
	t1 = std::chrono::steady_clock::now ();
	const double sO = Seconds (t0, t1);

	int hitU = 0;
	t0 = std::chrono::steady_clock::now ();
	for (size_t r = 0; r < nr; ++r)
		if (bvh.occluded (origins[r], dirs[r], 0.f, 1e30f)) ++hitU;
	t1 = std::chrono::steady_clock::now ();
	const double sU = Seconds (t0, t1);

	std::printf ("[S0] 1 fil, %zu rayons\n", nr);
	std::printf ("[S0] nearest sans borne     : %.3f s, %.2f M rayons/s, %.1f %% touchent\n", sN, nr / sN * 1e-6, 100.0 * hitN / nr);
	std::printf ("[S0] occluded tMax 0,1 diag : %.3f s, %.2f M rayons/s, %.1f %% occultes\n", sO, nr / sO * 1e-6, 100.0 * hitO / nr);
	std::printf ("[S0] occluded sans borne    : %.3f s, %.2f M rayons/s, %.1f %% occultes\n", sU, nr / sU * 1e-6, 100.0 * hitU / nr);
	EXPECT_EQ (hitN, hitU);

	// Instrument du plan : ComputeShapeDiameter (16 rayons dans un cone de 60
	// degres autour de -n, nearest sans borne, tous les fils materiels), sur
	// chaque maillage de la scene.
	const unsigned int hw = cgmesh_internal::HardwareThreads ();
	for (Mesh *m : sc.meshes)
	{
		std::vector<float> thick;
		std::vector<char> defined;
		t0 = std::chrono::steady_clock::now ();
		ASSERT_TRUE (MeshAlgoThickness::ComputeShapeDiameter (*m, thick, defined, 16, 60.f, 0));
		t1 = std::chrono::steady_clock::now ();
		const double s = Seconds (t0, t1), r = 16.0 * m->GetNVertices ();
		std::printf ("[S0] ComputeShapeDiameter : %.3f s, %.0f rayons, %.2f M rayons/s au total, %.2f M rayons/s/fil sur %u fils\n",
		             s, r, r / s * 1e-6, r / s * 1e-6 / hw, hw);
	}
}

// S3 : ComputeVertexAmbientOcclusion sur toute la scene, parametres par defaut
// (32 rayons, 0,1 x diagonale), tous les fils de la machine.
TEST (TEST_cgmesh_vertex_ao, DISABLED_BenchSceneAO)
{
	const std::string path = Environment ("CG_AO_BENCH_GLB");
	if (path.empty ()) GTEST_SKIP () << "CG_AO_BENCH_GLB non defini";
	BenchScene sc;
	ASSERT_TRUE (sc.Load (path));
	std::printf ("[S3] %zu maillages, %u sommets, %u faces, %u fils materiels\n",
	             sc.meshes.size (), sc.nv, sc.nf, cgmesh_internal::HardwareThreads ());

	std::vector<std::vector<float>> ao;
	const auto t0 = std::chrono::steady_clock::now ();
	ASSERT_TRUE (ComputeVertexAmbientOcclusion (sc.meshes, VertexAOParams (), ao));
	const auto t1 = std::chrono::steady_clock::now ();

	double sum = 0.0; size_t n = 0, open = 0, closed = 0;
	for (const auto &v : ao)
		for (float a : v) { sum += a; ++n; if (a >= 1.f) ++open; if (a <= 0.f) ++closed; }
	std::printf ("[S3] %.3f s ; AO moyenne %.4f ; %.1f %% a 1 ; %.1f %% a 0\n",
	             Seconds (t0, t1), sum / (double)n, 100.0 * open / n, 100.0 * closed / n);

	// Controles de vraisemblance : orientation des normales stockees par
	// rapport a l'enroulement des triangles, et AO des sommets du haut de la
	// scene dont la normale regarde vers le haut (axe de plus faible etendue
	// exclu : l'axe vertical est celui dont le maximum porte le toit).
	for (size_t mi = 0; mi < sc.meshes.size (); ++mi)
	{
		const Mesh &m = *sc.meshes[mi];
		const unsigned int nv = m.GetNVertices ();
		const std::vector<float> &v = m.GetVertices ();
		const std::vector<float> &vn = m.GetVertexNormals ();
		if (vn.size () != 3 * (size_t)nv) { std::printf ("[S3] maillage %zu sans normales\n", mi); continue; }
		std::vector<float> w (3 * (size_t)nv, 0.f);
		const std::vector<unsigned int> tri = m.GetTriangles ();
		for (size_t f = 0; f + 2 < tri.size (); f += 3)
		{
			const float *a = &v[3*tri[f]], *b = &v[3*tri[f+1]], *c = &v[3*tri[f+2]];
			const float e1[3] = { b[0]-a[0], b[1]-a[1], b[2]-a[2] }, e2[3] = { c[0]-a[0], c[1]-a[1], c[2]-a[2] };
			const float cr[3] = { e1[1]*e2[2]-e1[2]*e2[1], e1[2]*e2[0]-e1[0]*e2[2], e1[0]*e2[1]-e1[1]*e2[0] };
			for (int k = 0; k < 3; ++k) for (int d = 0; d < 3; ++d) w[3*tri[f+k]+d] += cr[d];
		}
		size_t agree = 0, disagree = 0;
		float lo[3] = { 1e30f, 1e30f, 1e30f }, hi[3] = { -1e30f, -1e30f, -1e30f };
		for (unsigned int i = 0; i < nv; ++i)
		{
			const float d = vn[3*i]*w[3*i] + vn[3*i+1]*w[3*i+1] + vn[3*i+2]*w[3*i+2];
			if (d > 0.f) ++agree; else if (d < 0.f) ++disagree;
			for (int k = 0; k < 3; ++k) { lo[k] = std::min (lo[k], v[3*i+k]); hi[k] = std::max (hi[k], v[3*i+k]); }
		}
		std::printf ("[S3] maillage %zu : normales d'accord avec l'enroulement %zu, opposees %zu ; etendue %.0f x %.0f x %.0f\n",
		             mi, agree, disagree, hi[0]-lo[0], hi[1]-lo[1], hi[2]-lo[2]);
		size_t zeroDown = 0, zeroUp = 0, zeroSide = 0;
		for (unsigned int i = 0; i < nv; ++i)
			if (ao[mi][i] <= 0.f)
			{
				if (vn[3*i+2] < -0.9f) ++zeroDown; else if (vn[3*i+2] > 0.9f) ++zeroUp; else ++zeroSide;
			}
		std::printf ("[S3]   AO = 0 : normale -z %zu, +z %zu, autre %zu\n", zeroDown, zeroUp, zeroSide);
		for (int up = 0; up < 3; ++up)
		{
			double s = 0.0; size_t cnt = 0;
			for (unsigned int i = 0; i < nv; ++i)
				if (v[3*i+up] > hi[up] - 0.02f * (hi[up] - lo[up]) && vn[3*i+up] > 0.9f)
				{ s += ao[mi][i]; ++cnt; }
			std::printf ("[S3]   axe %d : %zu sommets dans les 2 %% du haut, normale vers +axe ; AO moyenne %.4f\n",
			             up, cnt, cnt ? s / (double)cnt : -1.0);
		}
	}
}
