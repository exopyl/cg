#include <gtest/gtest.h>

#include <cmath>
#include <cstdio>
#include <random>
#include <type_traits>
#include <utility>
#include <vector>

#include "../src/cgmesh/cgmesh.h"
#include "../src/cgmesh/bvh.h"

namespace
{
	Mesh* makeMesh(const std::vector<float> &verts, const std::vector<unsigned int> &faces)
	{
		Mesh *m = new Mesh();
		m->Init();
		m->SetVertices((unsigned int)(verts.size() / 3), const_cast<float*>(verts.data()));
		m->SetFaces((unsigned int)(faces.size() / 3), 3, const_cast<unsigned int*>(faces.data()));
		return m;
	}
}

// A single triangle in the z = 5 plane; an axis-aligned ray straight up from
// below it must report the exact plane distance (5). Exercises build + nearest
// + the slab test's axis-parallel branch (dir x,y == 0).
TEST(TEST_cgmesh_bvh, SingleTriangleHitDistance)
{
	std::vector<float> v = { 0,0,5,  2,0,5,  0,2,5 };
	std::vector<unsigned int> f = { 0,1,2 };
	Mesh *m = makeMesh(v, f);

	BVH bvh; bvh.build(*m);
	Vector3f o( 0.3f, 0.3f, 0.f ), d( 0.f, 0.f, 1.f );
	EXPECT_NEAR(bvh.nearest(o, d, 1e-4f), 5.0f, 1e-4f);
	delete m;
}

// A ray whose path lies outside the triangle's footprint hits nothing.
TEST(TEST_cgmesh_bvh, RayMissReturnsMinusOne)
{
	std::vector<float> v = { 0,0,5,  2,0,5,  0,2,5 };
	std::vector<unsigned int> f = { 0,1,2 };
	Mesh *m = makeMesh(v, f);

	BVH bvh; bvh.build(*m);
	Vector3f o( 5.f, 5.f, 0.f ), d( 0.f, 0.f, 1.f );   // outside footprint
	EXPECT_LT(bvh.nearest(o, d, 1e-4f), 0.0f);
	// Same triangle, ray pointing away from it -> no hit either.
	Vector3f dn( 0.f, 0.f, -1.f );
	Vector3f oin( 0.3f, 0.3f, 0.f );
	EXPECT_LT(bvh.nearest(oin, dn, 1e-4f), 0.0f);
	delete m;
}

// Two parallel triangles; nearest must return the closer one (no culling, so
// orientation is irrelevant).
TEST(TEST_cgmesh_bvh, NearestSelectsClosest)
{
	std::vector<float> v = {
		0,0,3,  4,0,3,  0,4,3,     // near plane z=3
		0,0,7,  4,0,7,  0,4,7      // far  plane z=7
	};
	std::vector<unsigned int> f = { 0,1,2,  3,4,5 };
	Mesh *m = makeMesh(v, f);

	BVH bvh; bvh.build(*m);
	Vector3f o( 0.5f, 0.5f, 0.f ), d( 0.f, 0.f, 1.f );
	EXPECT_NEAR(bvh.nearest(o, d, 1e-4f), 3.0f, 1e-4f);
	delete m;
}

// tMin must reject a hit that is too close (e.g. the start vertex's own faces),
// so the next valid intersection is returned instead.
TEST(TEST_cgmesh_bvh, TMinRejectsTooCloseHit)
{
	std::vector<float> v = {
		0,0,0.001f,  4,0,0.001f,  0,4,0.001f,   // almost at the origin
		0,0,5,       4,0,5,       0,4,5
	};
	std::vector<unsigned int> f = { 0,1,2,  3,4,5 };
	Mesh *m = makeMesh(v, f);

	BVH bvh; bvh.build(*m);
	Vector3f o( 0.5f, 0.5f, 0.f ), d( 0.f, 0.f, 1.f );
	EXPECT_NEAR(bvh.nearest(o, d, /*tMin*/0.01f), 5.0f, 1e-4f);   // 0.001 hit skipped
	delete m;
}

// An oblique ray (all direction components non-zero) must hit a planar triangle
// at the exact Euclidean distance — exercises the general slab branch.
TEST(TEST_cgmesh_bvh, ObliqueRayExactDistance)
{
	std::vector<float> v = { -10,-10,5,  10,-10,5,  0,15,5 };   // wide z=5 triangle
	std::vector<unsigned int> f = { 0,1,2 };
	Mesh *m = makeMesh(v, f);

	BVH bvh; bvh.build(*m);
	const float inv = 1.0f / std::sqrt(27.0f);
	Vector3f o( 0.f, 0.f, 0.f );
	Vector3f d( 1.f * inv, 1.f * inv, 5.f * inv );           // normalised (1,1,5)
	// Reaches z=5 at parametric t = 5 / dir_z = sqrt(27).
	EXPECT_NEAR(bvh.nearest(o, d, 1e-4f), std::sqrt(27.0f), 1e-3f);
	delete m;
}

// Many parallel planes -> a multi-node BVH. Validates traversal/pruning and
// tMin selection against analytically known distances.
TEST(TEST_cgmesh_bvh, StackedPlanesMultiNode)
{
	const unsigned int N = 30;            // 60 triangles -> deep BVH (LEAF=4)
	std::vector<float> v;
	std::vector<unsigned int> f;
	for (unsigned int k = 1; k <= N; ++k)
	{
		const unsigned int base = (unsigned int)(v.size() / 3);
		const float z = (float)k;
		v.insert(v.end(), { 0,0,z,  10,0,z,  10,10,z,  0,10,z });
		f.insert(f.end(), { base, base+1, base+2,  base, base+2, base+3 });
	}
	Mesh *m = makeMesh(v, f);

	BVH bvh; bvh.build(*m);
	Vector3f o( 5.f, 5.f, 0.f ), d( 0.f, 0.f, 1.f );
	EXPECT_NEAR(bvh.nearest(o, d, 1e-4f), 1.0f, 1e-4f);   // first plane (z=1)
	EXPECT_NEAR(bvh.nearest(o, d, 5.5f),  6.0f, 1e-4f);   // tMin skips z<=5.5 -> z=6
	Vector3f dn( 0.f, 0.f, -1.f );
	EXPECT_LT(bvh.nearest(o, dn, 1e-4f), 0.0f);           // nothing below z=0
	delete m;
}

// Degenerate input: a BVH built from an empty mesh answers every ray with -1.
TEST(TEST_cgmesh_bvh, EmptyMeshReturnsMinusOne)
{
	Mesh *m = new Mesh();
	m->Init();

	BVH bvh; bvh.build(*m);
	Vector3f o( 0.f, 0.f, 0.f ), d( 0.f, 0.f, 1.f );
	EXPECT_LT(bvh.nearest(o, d, 1e-4f), 0.0f);
	delete m;
}

// MAILLAGE POLYGONAL (quads), et non triangulaire comme tous les cas ci-dessus.
// C'est le cube par defaut de sinaia : CreateCube() sans argument rend SIX
// QUADS, que GetTriangles() developpe en DOUZE triangles. Le BVH doit indexer
// les douze -- une taille deduite du nombre de FACES au lieu du nombre de
// TRIANGLES n'en enregistre que la moitie, et les faces absentes cessent
// silencieusement de repondre au picking (bbox de survol qui n'apparait pas).
//
// Un rayon par face, vise au centre depuis l'exterieur : les six doivent
// rendre la meme distance d'entree (1 depuis un point a 2 du plan).
TEST(TEST_cgmesh_bvh, QuadCubeAllSixFacesHit)
{
	Mesh *m = CreateCube();          // quads (bTri = false), arete de 2, centre a l'origine
	ASSERT_EQ(m->GetNFaces(), 6u);   // le maillage est bien polygonal

	BVH bvh; bvh.build(*m);

	const float dirs[6][3] = {
		{ 1.f, 0.f, 0.f }, { -1.f, 0.f, 0.f },
		{ 0.f, 1.f, 0.f }, { 0.f, -1.f, 0.f },
		{ 0.f, 0.f, 1.f }, { 0.f, 0.f, -1.f }
	};
	for (int k = 0; k < 6; ++k)
	{
		// Origine a 2 unites du centre sur la normale de la face, rayon rentrant.
		Vector3f o( -2.f * dirs[k][0], -2.f * dirs[k][1], -2.f * dirs[k][2] );
		Vector3f d(  dirs[k][0],  dirs[k][1],  dirs[k][2] );
		EXPECT_NEAR(bvh.nearest(o, d, 1e-4f), 1.0f, 1e-4f)
			<< "face " << k << " absente du BVH";
	}
	delete m;
}

// occluded : la borne tMax arrete le rayon. Un mur lointain (z = 10) et un
// triangle d'ancrage sous l'origine (z = -1, hors de l'axe du rayon) : la boite
// de la racine contient donc le depart du rayon, et le test de boite ne peut pas
// rejeter le mur a lui seul -- c'est le test de distance de la feuille qui doit
// le faire.
TEST(TEST_cgmesh_bvh, OccludedShortRayStopsBeforeFarWall)
{
	std::vector<float> v = {
		-5,-5,10,  5,-5,10,  0,5,10,      // mur lointain, z = 10
		 3, 3,-1,  4, 3,-1,  3,4,-1       // ancrage, hors de l'axe
	};
	std::vector<unsigned int> f = { 0,1,2,  3,4,5 };
	Mesh *m = makeMesh(v, f);

	BVH bvh; bvh.build(*m);
	Vector3f o( 0.f, 0.f, 0.f ), d( 0.f, 0.f, 1.f );
	EXPECT_FALSE(bvh.occluded(o, d, 1e-4f, 5.f));     // mur au-dela de tMax
	EXPECT_FALSE(bvh.occluded(o, d, 1e-4f, 9.99f));
	EXPECT_TRUE (bvh.occluded(o, d, 1e-4f, 10.01f));
	EXPECT_TRUE (bvh.occluded(o, d, 1e-4f, 1e30f));
	EXPECT_FALSE(bvh.occluded(o, d, 10.01f, 1e30f));  // mur en deca de tMin
	EXPECT_FALSE(bvh.occluded(o, d, 5.f, 5.f));       // intervalle vide
	delete m;
}

// occluded (..., cullBackFaces = true) ne voit que la face avant, au sens de
// l'enroulement (v1-v0) x (v2-v0). Le triangle ci-dessous a sa normale en +z.
TEST(TEST_cgmesh_bvh, OccludedCullsBackFacesOnRequest)
{
	std::vector<float> v = { -5,-5,0,  5,-5,0,  0,5,0 };
	std::vector<unsigned int> f = { 0,1,2 };
	Mesh *m = makeMesh(v, f);

	BVH bvh; bvh.build(*m);
	const Vector3f above( 0.f, 0.f, 1.f ), below( 0.f, 0.f, -1.f );
	const Vector3f down( 0.f, 0.f, -1.f ), up( 0.f, 0.f, 1.f );
	EXPECT_TRUE (bvh.occluded(above, down, 0.f, 2.f, true));    // face avant
	EXPECT_FALSE(bvh.occluded(below, up,   0.f, 2.f, true));    // face arriere
	EXPECT_TRUE (bvh.occluded(below, up,   0.f, 2.f, false));
	EXPECT_TRUE (bvh.occluded(above, down, 0.f, 2.f, false));
	delete m;
}

// occluded == (nearest touche avec tMin < t <= tMax) sur 10^4 rayons tires par
// un generateur deterministe, sur une soupe de 800 triangles (arbre a plusieurs
// niveaux). Le tirage est fait a la main a partir de mt19937, dont la suite est
// fixee par la norme, et non par uniform_real_distribution, qui ne l'est pas.
TEST(TEST_cgmesh_bvh, OccludedMatchesNearestOnRandomRays)
{
	std::mt19937 rng(20261204u);
	auto unit = [&rng] { return (float)(rng() >> 8) * (1.f / 16777216.f); };

	std::vector<float> v;
	std::vector<unsigned int> f;
	for (unsigned int k = 0; k < 800; ++k)
	{
		const float cx = unit(), cy = unit(), cz = unit();
		for (int c = 0; c < 3; ++c)
		{
			v.push_back(cx + 0.3f * (unit() - 0.5f));
			v.push_back(cy + 0.3f * (unit() - 0.5f));
			v.push_back(cz + 0.3f * (unit() - 0.5f));
			f.push_back(3*k + (unsigned int)c);
		}
	}
	Mesh *m = makeMesh(v, f);
	BVH bvh; bvh.build(*m);

	int agree = 0, hitsIn = 0, hitsOut = 0, misses = 0;
	const int N = 10000;
	for (int r = 0; r < N; ++r)
	{
		Vector3f o( 1.2f * unit() - 0.1f, 1.2f * unit() - 0.1f, 1.2f * unit() - 0.1f );
		Vector3f d( 2.f * unit() - 1.f, 2.f * unit() - 1.f, 2.f * unit() - 1.f );
		if (d.getLength() < 1e-3f) d.Set(0.f, 0.f, 1.f);
		d.Normalize();
		const float tMin = (r % 2) ? 0.f : 0.2f * unit();
		const float tMax = tMin + 0.1f * unit();

		const float t = bvh.nearest(o, d, tMin);
		const bool expected = (t >= 0.f && t <= tMax);
		const bool got = bvh.occluded(o, d, tMin, tMax);
		if (got == expected) ++agree;
		else ADD_FAILURE() << "rayon " << r << " : nearest = " << t << ", tMax = " << tMax;

		if (t < 0.f) ++misses; else if (t <= tMax) ++hitsIn; else ++hitsOut;
	}
	EXPECT_EQ(agree, N);
	std::printf("[ occluded ] dans [tMin, tMax] %d, au-dela %d, aucun %d\n", hitsIn, hitsOut, misses);
	// Le tirage doit couvrir les trois cas, sans quoi l'egalite ne prouverait rien.
	EXPECT_GT(hitsIn,  1000);
	EXPECT_GT(hitsOut, 1000);
	EXPECT_GT(misses,  1000);
	delete m;
}

// build sur une soupe : un triangle dont un indice depasse nv est ecarte avant
// tout calcul de boite (un indice de 2^30 lirait loin hors du tableau). Les
// triangles valides restent interrogeables.
TEST(TEST_cgmesh_bvh, RawBuildDiscardsOutOfRangeTriangles)
{
	const std::vector<float> v = { -5,-5,3,  5,-5,3,  0,5,3 };   // plan z = 3
	std::vector<unsigned int> tri = { 0, 1, 1u << 30,   0, 1, 2,   3, 1, 2 };

	BVH bvh;
	bvh.build(v.data(), 3u, std::move(tri));
	const Vector3f o( 0.f, 0.f, 0.f ), up( 0.f, 0.f, 1.f ), down( 0.f, 0.f, -1.f );
	EXPECT_NEAR(bvh.nearest(o, up, 1e-4f), 3.f, 1e-5f);
	EXPECT_TRUE (bvh.occluded(o, up, 0.f, 4.f));
	EXPECT_FALSE(bvh.occluded(o, down, 0.f, 4.f));
	Vector3f closest;
	EXPECT_NEAR(bvh.closest_distance2(o, &closest), 9.f, 1e-4f);
}

// Le BVH reference les positions du maillage : build refuse un temporaire.
namespace
{
	template <class T, class = void>
	struct CanBuildFrom : std::false_type {};
	template <class T>
	struct CanBuildFrom<T, std::void_t<decltype (std::declval<BVH &> ().build (std::declval<T> ()))>>
		: std::true_type {};
}
static_assert(CanBuildFrom<Mesh &>::value, "build (Mesh&)");
static_assert(CanBuildFrom<const Mesh &>::value, "build (const Mesh&)");
static_assert(!CanBuildFrom<Mesh &&>::value, "build (Mesh&&) doit etre supprime");
static_assert(!CanBuildFrom<const Mesh &&>::value, "build (const Mesh&&) doit etre supprime");
