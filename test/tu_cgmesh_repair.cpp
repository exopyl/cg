#include <gtest/gtest.h>

#include <memory>
#include <vector>

#include "../src/cgmesh/cgmesh.h"
#include "../src/cgmesh/mesh_validation.h"

namespace
{
	std::unique_ptr<Mesh> makeMesh(const std::vector<float> &verts, const std::vector<unsigned int> &faces)
	{
		auto m = std::make_unique<Mesh>();
		m->Init();
		m->SetVertices((unsigned int)(verts.size() / 3), const_cast<float*>(verts.data()));
		m->SetFaces((unsigned int)(faces.size() / 3), 3, const_cast<unsigned int*>(faces.data()));
		return m;
	}

	std::size_t count(const Mesh &m, MeshDefect kind, double tol)
	{
		MeshValidationOptions o;
		o.weldTolerance = tol;
		o.checkSelfIntersection = false;
		return ValidateMesh(m, o).Count(kind);
	}

	// Boite fermee, faces orientees vers l'exterieur, 8 sommets propres. Les
	// diagonales des faces opposees coincident : deux boites accolees ont des
	// triangles de contact exactement confondus.
	void addBox(std::vector<float> &v, std::vector<unsigned int> &f,
	            float x0, float x1, float y0, float y1, float z0, float z1)
	{
		const unsigned int b = (unsigned int)(v.size() / 3);
		for (int i = 0; i < 8; ++i)
			v.insert(v.end(), {(i & 1) ? x1 : x0, (i & 2) ? y1 : y0, (i & 4) ? z1 : z0});
		const unsigned int quads[6][4] = {{1,3,7,5}, {0,4,6,2}, {2,6,7,3}, {0,1,5,4}, {4,5,7,6}, {0,2,3,1}};
		for (const auto &q : quads)
			f.insert(f.end(), {b + q[0], b + q[1], b + q[2],  b + q[0], b + q[2], b + q[3]});
	}

	struct Topology { std::size_t nonManifold, borders, components; };
	Topology topology(const Mesh &m)
	{
		std::vector<unsigned int> nm, borders;
		m.GetTopologicIssues(nm, borders);
		return {nm.size() / 2, borders.size() / 2, m.SplitConnectedComponents().size()};
	}

	// Carre unite en deux triangles.
	const std::vector<float> kSquare = {0,0,0,  1,0,0,  1,1,0,  0,1,0};
}

// ---------------------------------------------------------------------------
// Soudure, faces degenerees et en double
// ---------------------------------------------------------------------------

TEST(TEST_cgmesh_repair, WeldsCoincidentVertices)
{
	// Deux triangles d'un carre, sommets de la diagonale dupliques.
	auto m = makeMesh({0,0,0,  1,0,0,  1,1,0,  1,1,0,  0,1,0,  0,0,0},
	                  {0,1,2,  5,3,4});
	const Mesh::RepairStats st = m->Repair(1e-4f);
	EXPECT_EQ(st.verticesBefore, 6u);
	EXPECT_EQ(st.verticesAfter, 4u);
	EXPECT_EQ(st.facesAfter, 2u);
	EXPECT_EQ(st.degenerateFaces, 0u);
	EXPECT_EQ(st.duplicateFaces, 0u);
	EXPECT_EQ(count(*m, MeshDefect::BoundaryEdge, 1e-4), 4u);
}

TEST(TEST_cgmesh_repair, RemovesFacesDegenerateAfterWelding)
{
	// Le sommet 4 se soude au sommet 1 : la face (1,4,2) a un indice repete.
	auto m = makeMesh({0,0,0,  1,0,0,  1,1,0,  0,1,0,  1.00001f,0,0},
	                  {0,1,2,  0,2,3,  1,4,2});
	const Mesh::RepairStats st = m->Repair(1e-3f);
	EXPECT_EQ(st.facesBefore, 3u);
	EXPECT_EQ(st.facesAfter, 2u);
	EXPECT_EQ(st.degenerateFaces, 1u);
}

TEST(TEST_cgmesh_repair, RemovesZeroAreaFaces)
{
	// Triangle aux sommets alignes (sommet 4 au milieu de l'arete 0-1).
	std::vector<float> v = kSquare;
	v.insert(v.end(), {0.5f, 0, 0});
	auto m = makeMesh(v, {0,1,2,  0,2,3,  0,4,1});
	const Mesh::RepairStats st = m->Repair(1e-4f);
	EXPECT_EQ(st.facesAfter, 2u);
	EXPECT_EQ(st.degenerateFaces, 1u);
	EXPECT_EQ(st.duplicateFaces, 0u);
}

TEST(TEST_cgmesh_repair, RemovesDuplicatesOfTheSameOrientation)
{
	// (0,1,2) repete tel quel puis tourne : deux doublons. Avant reparation,
	// l'arete 0-2 porte 4 faces.
	auto m = makeMesh(kSquare, {0,1,2,  0,2,3,  0,1,2,  1,2,0});
	EXPECT_GT(count(*m, MeshDefect::NonManifoldEdge, 1e-4), 0u);
	const Mesh::RepairStats st = m->Repair(1e-4f);
	EXPECT_EQ(st.duplicateFaces, 2u);
	EXPECT_EQ(st.opposedFacePairs, 0u);
	EXPECT_EQ(st.facesAfter, 2u);
	EXPECT_EQ(count(*m, MeshDefect::NonManifoldEdge, 1e-4), 0u);
	EXPECT_EQ(count(*m, MeshDefect::DuplicateFace, 1e-4), 0u);
	// La premiere occurrence est gardee, dans son orientation.
	EXPECT_EQ(m->GetFaceVertex(0, 0), 0);
	EXPECT_EQ(m->GetFaceVertex(0, 1), 1);
	EXPECT_EQ(m->GetFaceVertex(0, 2), 2);
}

TEST(TEST_cgmesh_repair, DuplicatesAreFoundAcrossCopiesOfAPoint)
{
	// Les sommets 4 a 6 recopient 0 a 2 (une couture les garderait distincts) :
	// la seconde face a le meme ensemble de positions que la premiere.
	std::vector<float> v = kSquare;
	v.insert(v.end(), {0,0,0,  1,0,0,  1,1,0});
	auto m = makeMesh(v, {0,1,2,  0,2,3,  4,5,6});
	const Mesh::RepairStats st = m->Repair(1e-4f);
	EXPECT_EQ(st.duplicateFaces, 1u);
	EXPECT_EQ(st.facesAfter, 2u);
}

// Deux boites collees par une face entiere : leurs faces de contact sont
// confondues et opposees. Les retirer toutes reunit les boites en un seul
// volume ferme.
TEST(TEST_cgmesh_repair, BoxesGluedByAWholeFaceBecomeOneClosedSolid)
{
	std::vector<float> v;
	std::vector<unsigned int> f;
	addBox(v, f, 0, 1, 0, 1, 0, 1);
	addBox(v, f, 1, 2, 0, 1, 0, 1);
	auto m = makeMesh(v, f);
	const Mesh::RepairStats st = m->Repair(1e-4f);
	EXPECT_EQ(st.opposedFacePairs, 2u);   // deux triangles par face de contact
	EXPECT_EQ(st.facesAfter, 20u);
	const Topology t = topology(*m);
	EXPECT_EQ(t.nonManifold, 0u);
	EXPECT_EQ(t.borders, 0u);
	EXPECT_EQ(t.components, 1u);
}

// ---------------------------------------------------------------------------
// Separation des aretes et sommets non manifold
// ---------------------------------------------------------------------------

// Deux boites qui se touchent par une arete : 4 faces sur l'arete. Apres
// separation, deux coques fermees.
TEST(TEST_cgmesh_repair, BoxesTouchingAlongAnEdgeBecomeTwoClosedShells)
{
	std::vector<float> v;
	std::vector<unsigned int> f;
	addBox(v, f, 0, 1, 0, 1, 0, 1);
	addBox(v, f, 1, 2, 1, 2, 0, 1);
	auto m = makeMesh(v, f);
	const Mesh::RepairStats st = m->Repair(1e-4f);
	EXPECT_EQ(st.nonManifoldEdgesBefore, 1u);
	EXPECT_EQ(st.nonManifoldVerticesBefore, 2u);
	EXPECT_EQ(st.nonManifoldEdgesSplit, 1u);
	EXPECT_EQ(st.nonManifoldVerticesSplit, 2u);
	EXPECT_EQ(st.verticesAddedBySplit, 2u);
	EXPECT_EQ(st.nonManifoldEdgesAfter, 0u);
	EXPECT_EQ(st.nonManifoldVerticesAfter, 0u);
	EXPECT_EQ(st.facesAfter, 24u);
	const Topology t = topology(*m);
	EXPECT_EQ(t.nonManifold, 0u);
	EXPECT_EQ(t.borders, 0u);
	EXPECT_EQ(t.components, 2u);
}

// Le cas du seuil de la cella : une boite (le mur) dont la face de bout est
// collee, sur une partie, contre la face de cote d'une autre (le seuil). Les
// deux faces de contact ont le meme angle autour de l'arete commune : c'est
// leur orientation qui decide des paires.
TEST(TEST_cgmesh_repair, CoplanarContactIsPairedByOrientation)
{
	std::vector<float> v;
	std::vector<unsigned int> f;
	addBox(v, f, 1, 3, 0, 1, 0, 1);    // mur
	addBox(v, f, 0, 1, -1, 1, 0, 1);   // seuil, plus profond
	auto m = makeMesh(v, f);
	const Mesh::RepairStats st = m->Repair(1e-4f);
	EXPECT_EQ(st.nonManifoldEdgesBefore, 1u);
	EXPECT_EQ(st.nonManifoldEdgesAfter, 0u);
	EXPECT_EQ(st.nonManifoldVerticesAfter, 0u);
	const Topology t = topology(*m);
	EXPECT_EQ(t.borders, 0u);
	ASSERT_EQ(t.components, 2u);
	// Chaque coque est l'une des deux boites, entiere.
	for (const auto &part : m->SplitConnectedComponents())
		EXPECT_EQ(part->GetNFaces(), 12u);
}

// L'ordre des faces n'influe pas sur les paires.
TEST(TEST_cgmesh_repair, PairingDoesNotDependOnFaceOrder)
{
	std::vector<float> v;
	std::vector<unsigned int> f;
	addBox(v, f, 0, 1, -1, 1, 0, 1);   // seuil d'abord
	addBox(v, f, 1, 3, 0, 1, 0, 1);
	auto m = makeMesh(v, f);
	m->Repair(1e-4f);
	const Topology t = topology(*m);
	EXPECT_EQ(t.nonManifold, 0u);
	EXPECT_EQ(t.borders, 0u);
	EXPECT_EQ(t.components, 2u);
}

// Trois boites autour d'une meme arete (6 faces) : trois paires.
TEST(TEST_cgmesh_repair, ThreeBoxesAroundOneEdgeGiveThreeShells)
{
	std::vector<float> v;
	std::vector<unsigned int> f;
	addBox(v, f, 0, 1, 0, 1, 0, 1);
	addBox(v, f, 1, 2, 1, 2, 0, 1);
	addBox(v, f, 1, 2, -1, 0, 0, 1);
	auto m = makeMesh(v, f);
	const Mesh::RepairStats st = m->Repair(1e-4f);
	EXPECT_GE(st.nonManifoldEdgesSplit, 1u);
	EXPECT_EQ(st.nonManifoldEdgesAfter, 0u);
	EXPECT_EQ(st.nonManifoldVerticesAfter, 0u);
	const Topology t = topology(*m);
	EXPECT_EQ(t.borders, 0u);
	EXPECT_EQ(t.components, 3u);
}

// Deux boites qui se touchent par un seul sommet : sommet non manifold sans
// arete non manifold, separe lui aussi.
TEST(TEST_cgmesh_repair, BoxesTouchingAtAVertexAreSeparated)
{
	std::vector<float> v;
	std::vector<unsigned int> f;
	addBox(v, f, 0, 1, 0, 1, 0, 1);
	addBox(v, f, 1, 2, 1, 2, 1, 2);
	auto m = makeMesh(v, f);
	const Mesh::RepairStats st = m->Repair(1e-4f);
	EXPECT_EQ(st.nonManifoldEdgesBefore, 0u);
	EXPECT_EQ(st.nonManifoldVerticesBefore, 1u);
	EXPECT_EQ(st.nonManifoldVerticesAfter, 0u);
	EXPECT_EQ(st.verticesAddedBySplit, 1u);
	EXPECT_EQ(topology(*m).components, 2u);
}

// Nombre impair de faces sur une arete : une paire, la troisieme face seule.
TEST(TEST_cgmesh_repair, AnOddFanKeepsOneFaceApart)
{
	auto m = makeMesh({0,0,0,  1,0,0,  0.5f,1,0,  0.5f,-1,0,  0.5f,0,1},
	                  {0,1,2,  1,0,3,  0,1,4});
	const Mesh::RepairStats st = m->Repair(1e-4f);
	EXPECT_EQ(st.facesAfter, 3u);
	EXPECT_EQ(st.nonManifoldEdgesBefore, 1u);
	EXPECT_EQ(st.nonManifoldEdgesAfter, 0u);
	EXPECT_EQ(st.nonManifoldVerticesAfter, 0u);
	unsigned int e = 0, vtx = 0;
	m->CountNonManifold(e, vtx);
	EXPECT_EQ(e, 0u);
	EXPECT_EQ(vtx, 0u);
}

// Les positions ne bougent pas : un controle qui ressoude voit toujours le contact.
TEST(TEST_cgmesh_repair, SplittingKeepsPositions)
{
	std::vector<float> v;
	std::vector<unsigned int> f;
	addBox(v, f, 0, 1, 0, 1, 0, 1);
	addBox(v, f, 1, 2, 1, 2, 0, 1);
	auto m = makeMesh(v, f);
	m->Repair(1e-4f);
	EXPECT_EQ(count(*m, MeshDefect::NonManifoldEdge, 1e-4), 1u);
}

TEST(TEST_cgmesh_repair, CountNonManifoldWorksByIndex)
{
	std::vector<float> v;
	std::vector<unsigned int> f;
	addBox(v, f, 0, 1, 0, 1, 0, 1);
	addBox(v, f, 1, 2, 1, 2, 0, 1);
	auto m = makeMesh(v, f);
	unsigned int e = 0, vtx = 0;
	m->CountNonManifold(e, vtx);   // deux boites a sommets propres : aucun partage
	EXPECT_EQ(e, 0u);
	EXPECT_EQ(vtx, 0u);
	m->MergeVertices(1e-4f);
	m->CountNonManifold(e, vtx);
	EXPECT_EQ(e, 1u);
	EXPECT_EQ(vtx, 2u);
}

// ---------------------------------------------------------------------------
// Generalites
// ---------------------------------------------------------------------------

TEST(TEST_cgmesh_repair, DefaultToleranceIsRelativeToTheModel)
{
	auto m = makeMesh(kSquare, {0,1,2,  0,2,3});
	const Mesh::RepairStats st = m->Repair();
	EXPECT_FLOAT_EQ(st.weldTolerance, (float)DefaultWeldTolerance(*m));
	EXPECT_EQ(st.facesAfter, 2u);
}

TEST(TEST_cgmesh_repair, IsIdempotentAndBumpsTheRevision)
{
	std::vector<float> v;
	std::vector<unsigned int> f;
	addBox(v, f, 1, 3, 0, 1, 0, 1);
	addBox(v, f, 0, 1, -1, 1, 0, 1);
	auto m = makeMesh(v, f);
	const uint64_t r0 = m->GetRevision();
	const Mesh::RepairStats first = m->Repair(1e-4f);
	EXPECT_GT(m->GetRevision(), r0);
	const Mesh::RepairStats again = m->Repair(1e-4f);
	EXPECT_EQ(again.facesBefore, again.facesAfter);
	EXPECT_EQ(again.verticesAfter, first.verticesAfter);
	EXPECT_EQ(again.degenerateFaces + again.duplicateFaces + again.opposedFacePairs, 0u);
	EXPECT_EQ(again.nonManifoldEdgesAfter, 0u);
	EXPECT_EQ(topology(*m).components, 2u);
}
