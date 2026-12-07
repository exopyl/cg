#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include <cgarchi/classical_greek_cella_plan.h>
#include <cgarchi/classical_krepis.h>
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/mesh_validation.h"

// ===========================================================================
//  Cella generalisee : plan (registre CG-1 a CG-8)
// ===========================================================================
//
// Donnees synthetiques, aucun monument : un stylobate de 24 x 60 m, haut de
// 0,5 m, et deux plans.
//   - TwoStepPlan : deux degres de hauteurs et de girons distincts, trois murs
//     transversaux (porte, plein, porte), la derniere salle deduite, naos en
//     salle 0, antes contre les murs extremes ;
//   - OneStepPlan : un degre, trois murs (porte, porte, plein), la premiere salle
//     deduite, naos en salle 1, sans antes ;
//   - DyadicPlan : TwoStepPlan en valeurs dyadiques, pour les gardes a egalite.
// Les valeurs attendues sont ecrites a la main depuis les reglages, jamais
// recalculees par une expression du test.
//
// Tolerances :
//   - kLayoutTolerance (1e-12 m) : position de la disposition (sommes de
//     longueurs decimales a moins de 30 m de l'origine) contre sa valeur ecrite ;
//   - kVolumeTolerance (1e-3 m3) : volume d'un mur de quelque 200 m3 calcule
//     depuis ses sommets float (demi-ulp 9,5e-7 a 16 m) contre sa valeur ecrite.

using namespace cgarchi::classical;

namespace {

constexpr double kLayoutTolerance = 1e-12;
constexpr double kVolumeTolerance = 1e-3;

KrepisSettings Stylobate ()
{
	KrepisSettings k;
	k.stylobateHalfWidth = 12.0;
	k.stylobateHalfDepth = 30.0;
	k.stylobateHeight = 0.5;
	return k;
}

CellaPlanSettings TwoStepPlan ()
{
	CellaPlanSettings s;
	s.stepHeights = {0.34, 0.36};
	s.treads = {{0.4, 0.45, 0.3}};
	s.frontPteron = 4.0;
	s.backPteron = 4.0;
	s.wallRetreat = 0.1;
	s.sideWallThickness = 1.2;
	s.sideWallSpan = 16.0;
	s.wallTop = 9.0;
	s.frontWallPosition = 5.0;
	s.backWallPosition = 5.5;
	s.crossWalls = {{2.0, CellaPlanDoor {4.0, 7.5}}, {0.9, std::nullopt}, {2.1, CellaPlanDoor {4.5, 7.0}}};
	s.roomLengths = {25.0, std::nullopt};
	s.naosRoom = 0;
	s.antae = CellaPlanAntae {0.2, 0.08, 1.5};
	return s;
}

CellaPlanSettings OneStepPlan ()
{
	CellaPlanSettings s;
	s.stepHeights = {0.3};
	s.frontPteron = 3.0;
	s.backPteron = 3.5;
	s.wallRetreat = 0.15;
	s.sideWallThickness = 1.0;
	s.sideWallSpan = 14.0;
	s.wallTop = 8.0;
	s.frontWallPosition = 4.0;
	s.backWallPosition = 3.0;
	s.crossWalls = {{1.5, CellaPlanDoor {3.0, 6.0}}, {1.0, CellaPlanDoor {2.0, 5.0}}, {1.2, std::nullopt}};
	s.roomLengths = {std::nullopt, 12.0};
	s.naosRoom = 1;
	return s;
}

// Plan a deux degres en valeurs dyadiques : sommes et moities exactes, pour eprouver les gardes strictes a egalite.
// Degres de -26 a 26 puis de -25,5 a 25,5 ; murs de -21 a -19, de 6 a 7, de 18,5 a 20,5 ; sol 1,25, dessus 9,5 ;
// nus a 8 et 9,25, degre superieur a 9,5 ; antes de 7,75 a 9,375, faces a -22,5 et 22.
CellaPlanSettings DyadicPlan ()
{
	CellaPlanSettings s;
	s.stepHeights = {0.25, 0.5};
	s.treads = {{0.5, 0.5, 0.25}};
	s.frontPteron = 4.0;
	s.backPteron = 4.0;
	s.wallRetreat = 0.25;
	s.sideWallThickness = 1.25;
	s.sideWallSpan = 16.0;
	s.wallTop = 9.0;
	s.frontWallPosition = 5.0;
	s.backWallPosition = 5.5;
	s.crossWalls = {{2.0, CellaPlanDoor {4.0, 7.5}}, {1.0, std::nullopt}, {2.0, CellaPlanDoor {4.5, 7.0}}};
	s.roomLengths = {25.0, std::nullopt};
	s.naosRoom = 0;
	s.antae = CellaPlanAntae {0.25, 0.125, 1.5};
	return s;
}

// Sommets distincts d'un maillage.
std::set<std::array<float, 3>> VertexSetOf (const Mesh &m)
{
	std::set<std::array<float, 3>> vertices;
	for (unsigned v = 0; v < m.GetNVertices(); ++v)
	{
		float q[3];
		m.GetVertex(v, q);
		vertices.insert({q[0], q[1], q[2]});
	}
	return vertices;
}

KrepisLayout StylobateLayout ()
{
	return LayoutKrepis(Stylobate());
}

std::string RefusalOf (const CellaPlanSettings &s, const KrepisLayout &krepis = StylobateLayout())
{
	try
	{
		LayoutGreekCellaPlan(s, krepis);
	}
	catch (const std::invalid_argument &e)
	{
		return e.what();
	}
	return std::string();
}

// Valeurs nommees comparees a leur valeur ecrite ; une ligne d'assertion par groupe.
using Expected = std::vector<std::tuple<const char *, double, double>>;

void ExpectNear (const Expected &values)
{
	for (const auto &[name, actual, expected] : values)
		EXPECT_NEAR(actual, expected, kLayoutTolerance) << name;
}

struct Bounds
{
	std::array<float, 3> lo {std::numeric_limits<float>::max(), std::numeric_limits<float>::max(),
	                         std::numeric_limits<float>::max()};
	std::array<float, 3> hi {std::numeric_limits<float>::lowest(), std::numeric_limits<float>::lowest(),
	                         std::numeric_limits<float>::lowest()};
};

Bounds BoundsOf (const Mesh &m)
{
	Bounds b;
	for (unsigned v = 0; v < m.GetNVertices(); ++v)
	{
		float q[3];
		m.GetVertex(v, q);
		for (int k = 0; k < 3; ++k)
		{
			b.lo[k] = std::min(b.lo[k], q[k]);
			b.hi[k] = std::max(b.hi[k], q[k]);
		}
	}
	return b;
}

// Boite attendue d'une piece : les valeurs de la disposition arrondies une fois en float.
Bounds BoxOf (double x0, double x1, double y0, double y1, double z0, double z1)
{
	Bounds b;
	b.lo = {static_cast<float>(x0), static_cast<float>(y0), static_cast<float>(z0)};
	b.hi = {static_cast<float>(x1), static_cast<float>(y1), static_cast<float>(z1)};
	return b;
}

// Volume signe (theoreme de la divergence), en double depuis les sommets float.
double VolumeOf (const Mesh &m)
{
	double volume = 0.0;
	for (unsigned f = 0; f < m.GetNFaces(); ++f)
	{
		std::array<std::array<double, 3>, 3> p {};
		for (unsigned j = 0; j < 3; ++j)
		{
			float q[3];
			m.GetVertex(static_cast<unsigned>(m.GetFaceVertex(f, j)), q);
			p[j] = {q[0], q[1], q[2]};
		}
		volume += (p[0][0] * (p[1][1] * p[2][2] - p[1][2] * p[2][1]) - p[0][1] * (p[1][0] * p[2][2] - p[1][2] * p[2][0]) +
		           p[0][2] * (p[1][0] * p[2][1] - p[1][1] * p[2][0])) /
		          6.0;
	}
	return volume;
}

// Etiquette d'une face pour le classement des contacts : stylobate, degre k, mur lateral, mur transversal (premier a
// porte, porte suivante, plein), ante.
enum Tag : int
{
	kStylobate = 0,
	kStep = 10,   // + indice du degre
	kSideWall = 20,
	kFirstDoorWall = 30,
	kOtherDoorWall = 31,
	kSolidWall = 32,
	kAnta = 40,
};

struct Assembly
{
	Mesh mesh;
	std::vector<int> owner;   // etiquette de chaque face
};

// Stylobate puis pieces du plan, concatenes sans soudure.
Assembly AssemblyOf (const CellaPlanLayout &layout, const std::vector<CellaPlanPiece> &pieces)
{
	std::vector<float> vertices;
	std::vector<unsigned> faces;
	Assembly a;
	const auto append = [&](const Mesh &m, int tag) {
		const unsigned base = static_cast<unsigned>(vertices.size() / 3);
		vertices.insert(vertices.end(), m.GetVertices().begin(), m.GetVertices().end());
		for (unsigned f = 0; f < m.GetNFaces(); ++f)
		{
			for (unsigned j = 0; j < 3; ++j)
				faces.push_back(base + static_cast<unsigned>(m.GetFaceVertex(f, j)));
			a.owner.push_back(tag);
		}
	};
	append(*BuildKrepisMesh(Stylobate()), kStylobate);
	bool firstDoor = true;
	for (const CellaPlanPiece &p : pieces)
	{
		int tag = kStylobate;
		switch (p.element)
		{
		case CellaPlanElement::Step: tag = kStep + p.index; break;
		case CellaPlanElement::SideWall: tag = kSideWall; break;
		case CellaPlanElement::Anta: tag = kAnta; break;
		case CellaPlanElement::CrossWall:
			if (!layout.crossWalls[static_cast<std::size_t>(p.index)].door)
				tag = kSolidWall;
			else
			{
				tag = firstDoor ? kFirstDoorWall : kOtherDoorWall;
				firstDoor = false;
			}
			break;
		}
		append(*p.mesh, tag);
	}
	a.mesh.SetVertices(static_cast<unsigned>(vertices.size() / 3), vertices.data());
	a.mesh.SetFaces(static_cast<unsigned>(faces.size() / 3), 3, faces.data());
	return a;
}

// Axe du plan d'axe commun aux six sommets de deux faces, -1 sinon.
int CoplanarAxis (const Mesh &m, unsigned f0, unsigned f1)
{
	for (int axis = 0; axis < 3; ++axis)
	{
		float q[3];
		m.GetVertex(static_cast<unsigned>(m.GetFaceVertex(f0, 0)), q);
		const float value = q[axis];
		bool same = true;
		for (const unsigned f : {f0, f1})
			for (unsigned j = 0; j < 3; ++j)
			{
				m.GetVertex(static_cast<unsigned>(m.GetFaceVertex(f, j)), q);
				same = same && q[axis] == value;
			}
		if (same)
			return axis;
	}
	return -1;
}

using ContactKey = std::tuple<int, int, int>;   // etiquettes croissantes, axe du plan commun

// Liste fermee du registre CG-8 pour un plan de `steps` degres.
std::map<ContactKey, const char *> ListedContacts (int steps)
{
	std::map<ContactKey, const char *> listed = {
		{{kStylobate, kStep, 2}, "C1"},
		{{kSideWall, kFirstDoorWall, 0}, "C4"},
		{{kSideWall, kOtherDoorWall, 0}, "C12"},
		{{kSideWall, kSolidWall, 0}, "C11"},
		{{kSideWall, kAnta, 1}, "C6"},
		{{kFirstDoorWall, kAnta, 1}, "C10"},
		{{kOtherDoorWall, kAnta, 1}, "C10"},
		{{kSolidWall, kAnta, 1}, "C10"},
	};
	for (int k = 0; k + 1 < steps; ++k)
		listed[{kStep + k, kStep + k + 1, 2}] = "C9";
	const int top = kStep + steps - 1;
	for (const int tag : {kSideWall, kFirstDoorWall, kOtherDoorWall, kSolidWall, kAnta})
		listed[{top, tag, 2}] = "C2";
	return listed;
}

struct ContactReport
{
	std::map<ContactKey, std::size_t> seen;
	std::size_t outside = 0;
	std::size_t nonManifoldEdges = 0, cornerEdges = 0;
	std::size_t nonManifoldVertices = 0, cornerVertices = 0;
};

// Classe chaque recouvrement (SelfIntersection, DuplicateFace) par paire d'etiquettes et axe ; chaque arete et
// chaque sommet non manifold par sa position : coin vertical du nu exterieur d'un mur extreme et du bout d'un mur
// lateral (X = +-inner, Y = nu avant du premier mur ou nu arriere du dernier, z entre le sol et le dessus des murs).
ContactReport ClassifyContacts (const CellaPlanLayout &layout, const Assembly &a, int steps)
{
	MeshValidationOptions options;
	options.maxRecordsPerKind = a.mesh.GetNFaces();
	const MeshValidationReport r = ValidateMesh(a.mesh, options);
	EXPECT_TRUE(r.selfIntersectionChecked);
	EXPECT_FALSE(r.selfIntersectionTruncated);
	const std::map<ContactKey, const char *> listed = ListedContacts(steps);
	const float inner = static_cast<float>(layout.naos.inner);
	const float yFront = static_cast<float>(layout.crossWalls.front().front);
	const float yBack = static_cast<float>(layout.crossWalls.back().back);
	const float zFloor = static_cast<float>(layout.floor);
	const float zTop = static_cast<float>(layout.wallTop);
	const auto atCorner = [&](unsigned v) {
		float q[3];
		a.mesh.GetVertex(v, q);
		return (q[0] == inner || q[0] == -inner) && (q[1] == yFront || q[1] == yBack) && (q[2] == zFloor || q[2] == zTop);
	};
	ContactReport c;
	for (const MeshDefectRecord &rec : r.records)
	{
		if (rec.kind == MeshDefect::NonManifoldEdge)
		{
			++c.nonManifoldEdges;
			if (rec.vertices.size() == 2 && atCorner(rec.vertices[0]) && atCorner(rec.vertices[1]))
			{
				float p[3], q[3];
				a.mesh.GetVertex(rec.vertices[0], p);
				a.mesh.GetVertex(rec.vertices[1], q);
				c.cornerEdges += (p[0] == q[0] && p[1] == q[1] && p[2] != q[2]) ? 1 : 0;
			}
			continue;
		}
		if (rec.kind == MeshDefect::NonManifoldVertex)
		{
			++c.nonManifoldVertices;
			c.cornerVertices += (rec.vertices.size() == 1 && atCorner(rec.vertices[0])) ? 1 : 0;
			continue;
		}
		if (rec.kind != MeshDefect::SelfIntersection && rec.kind != MeshDefect::DuplicateFace)
			continue;
		int x = a.owner[rec.faces[0]], y = a.owner[rec.faces[1]];
		if (x > y)
			std::swap(x, y);
		const ContactKey key {x, y, CoplanarAxis(a.mesh, rec.faces[0], rec.faces[1])};
		if (listed.count(key))
			++c.seen[key];
		else
		{
			++c.outside;
			ADD_FAILURE() << "recouvrement hors liste : etiquettes " << x << " et " << y << ", axe " << std::get<2>(key);
		}
	}
	EXPECT_EQ(r.Count(MeshDefect::BoundaryEdge), 0u);
	for (std::size_t kind = 0; kind < kMeshDefectCount; ++kind)
		if (r.counts[kind] != 0)
			std::printf("  %s : %zu\n", MeshDefectName(static_cast<MeshDefect>(kind)), r.counts[kind]);
	return c;
}

} // namespace

// CG-1 a CG-4, PA-17 a PA-19 : deux degres, trois murs, deux portes ; positions ecrites a la main.
TEST(TEST_cgarchi_classical_cella_plan, a_two_step_plan_with_three_walls_and_two_doors_is_laid_out_from_its_lengths)
{
	const CellaPlanLayout l = LayoutGreekCellaPlan(TwoStepPlan(), StylobateLayout());
	ASSERT_EQ(l.steps.size(), 2u);
	ASSERT_EQ(l.crossWalls.size(), 3u);
	ASSERT_EQ(l.rooms.size(), 2u);
	ASSERT_TRUE(l.antae.has_value());
	// Degres : cotes du bas vers le haut ; faces depuis le degre inferieur ; demi-largeurs depuis le degre superieur.
	ExpectNear({{"steps[0].zBottom", l.steps[0].zBottom, 0.5},
	            {"steps[0].zTop", l.steps[0].zTop, 0.84},
	            {"steps[1].zBottom", l.steps[1].zBottom, 0.84},
	            {"steps[1].zTop", l.steps[1].zTop, 1.2}});
	ExpectNear({{"steps[0].front", l.steps[0].front, -26.0},
	            {"steps[0].back", l.steps[0].back, 26.0},
	            {"steps[1].front", l.steps[1].front, -25.6},
	            {"steps[1].back", l.steps[1].back, 25.55}});
	ExpectNear({{"steps[0].halfWidth", l.steps[0].halfWidth, 9.6}, {"steps[1].halfWidth", l.steps[1].halfWidth, 9.3}});
	// Murs transversaux : avant la salle deduite depuis le premier, apres depuis le dernier.
	ExpectNear({{"crossWalls[0].front", l.crossWalls[0].front, -21.0},
	            {"crossWalls[0].back", l.crossWalls[0].back, -19.0},
	            {"crossWalls[1].front", l.crossWalls[1].front, 6.0},
	            {"crossWalls[1].back", l.crossWalls[1].back, 6.9},
	            {"crossWalls[2].front", l.crossWalls[2].front, 18.4},
	            {"crossWalls[2].back", l.crossWalls[2].back, 20.5}});
	ExpectNear({{"rooms[0].front", l.rooms[0].front, -19.0},
	            {"rooms[0].back", l.rooms[0].back, 6.0},
	            {"rooms[1].front", l.rooms[1].front, 6.9},
	            {"rooms[1].back", l.rooms[1].back, 18.4}});
	EXPECT_FALSE(l.rooms[0].deduced);
	EXPECT_TRUE(l.rooms[1].deduced);
	// Portes centrees, du sol au linteau ; le mur du milieu est plein.
	EXPECT_TRUE(l.crossWalls[0].door && !l.crossWalls[1].door && l.crossWalls[2].door);
	ExpectNear({{"crossWalls[0].doorHalfWidth", l.crossWalls[0].doorHalfWidth, 2.0},
	            {"crossWalls[0].lintel", l.crossWalls[0].lintel, 8.7},
	            {"crossWalls[2].doorHalfWidth", l.crossWalls[2].doorHalfWidth, 2.25},
	            {"crossWalls[2].lintel", l.crossWalls[2].lintel, 8.2}});
	ExpectNear({{"antae.inner", l.antae->inner, 7.8},
	            {"antae.outer", l.antae->outer, 9.28},
	            {"antae.frontFace", l.antae->frontFace, -22.5},
	            {"antae.backFace", l.antae->backFace, 22.0}});
	ExpectNear({{"floor", l.floor, 1.2},
	            {"wallTop", l.wallTop, 9.5},
	            {"top", l.top, 9.5},
	            {"halfWidth", l.halfWidth, 9.6},
	            {"front", l.front, -26.0},
	            {"back", l.back, 26.0},
	            {"stylobateTop", l.stylobateTop, 0.5}});
	// Naos : salle 0, entre les murs 0 et 1, dans la forme de la cella in antis.
	ExpectNear({{"naos.inner", l.naos.inner, 8.0},
	            {"naos.outer", l.naos.outer, 9.2},
	            {"naos.frontWall", l.naos.frontWall, -21.0},
	            {"naos.front", l.naos.front, -19.0},
	            {"naos.back", l.naos.back, 6.0},
	            {"naos.backWall", l.naos.backWall, 6.9},
	            {"naos.floor", l.naos.floor, 1.2},
	            {"naos.wallTop", l.naos.wallTop, 9.5}});
}

// Un degre, deux salles, deux portes (plan 4 §22.4) : premiere salle deduite, chaine arriere, naos en salle 1.
TEST(TEST_cgarchi_classical_cella_plan, a_one_step_plan_deduces_its_first_room_and_exposes_its_second_as_the_naos)
{
	const CellaPlanLayout l = LayoutGreekCellaPlan(OneStepPlan(), StylobateLayout());
	ASSERT_EQ(l.steps.size(), 1u);
	ASSERT_EQ(l.crossWalls.size(), 3u);
	ASSERT_EQ(l.rooms.size(), 2u);
	ExpectNear({{"steps[0].zBottom", l.steps[0].zBottom, 0.5},
	            {"steps[0].zTop", l.steps[0].zTop, 0.8},
	            {"steps[0].front", l.steps[0].front, -27.0},
	            {"steps[0].back", l.steps[0].back, 26.5},
	            {"steps[0].halfWidth", l.steps[0].halfWidth, 8.15}});
	ExpectNear({{"crossWalls[0].front", l.crossWalls[0].front, -23.0},
	            {"crossWalls[0].back", l.crossWalls[0].back, -21.5},
	            {"crossWalls[1].front", l.crossWalls[1].front, 9.3},
	            {"crossWalls[1].back", l.crossWalls[1].back, 10.3},
	            {"crossWalls[2].front", l.crossWalls[2].front, 22.3},
	            {"crossWalls[2].back", l.crossWalls[2].back, 23.5}});
	ExpectNear({{"rooms[0].front", l.rooms[0].front, -21.5},
	            {"rooms[0].back", l.rooms[0].back, 9.3},
	            {"rooms[1].front", l.rooms[1].front, 10.3},
	            {"rooms[1].back", l.rooms[1].back, 22.3}});
	EXPECT_TRUE(l.rooms[0].deduced);
	EXPECT_FALSE(l.rooms[1].deduced);
	EXPECT_TRUE(l.crossWalls[0].door && l.crossWalls[1].door && !l.crossWalls[2].door);
	ExpectNear({{"crossWalls[1].doorHalfWidth", l.crossWalls[1].doorHalfWidth, 1.0},
	            {"crossWalls[1].lintel", l.crossWalls[1].lintel, 5.8}});
	ExpectNear({{"naos.frontWall", l.naos.frontWall, 9.3},
	            {"naos.front", l.naos.front, 10.3},
	            {"naos.back", l.naos.back, 22.3},
	            {"naos.backWall", l.naos.backWall, 23.5},
	            {"naos.floor", l.naos.floor, 0.8},
	            {"naos.wallTop", l.naos.wallTop, 8.5}});
}

// Pieces : ordre, adresses, boites aux valeurs de la disposition arrondies en float ; volume des murs perces.
TEST(TEST_cgarchi_classical_cella_plan, the_pieces_are_the_boxes_and_pierced_walls_of_the_layout)
{
	const CellaPlanLayout l = LayoutGreekCellaPlan(TwoStepPlan(), StylobateLayout());
	const std::vector<CellaPlanPiece> pieces = BuildGreekCellaPlanPieces(l);
	using E = CellaPlanElement;
	using S = PeristyleSide;
	const std::vector<std::tuple<E, S, int>> order = {
		{E::Step, S::Front, 0},      {E::Step, S::Front, 1},      {E::SideWall, S::Left, 0}, {E::SideWall, S::Right, 0},
		{E::CrossWall, S::Front, 0}, {E::CrossWall, S::Front, 1}, {E::CrossWall, S::Front, 2}, {E::Anta, S::Front, 0},
		{E::Anta, S::Front, 1},      {E::Anta, S::Back, 0},       {E::Anta, S::Back, 1}};
	std::vector<std::tuple<E, S, int>> actual;
	for (const CellaPlanPiece &p : pieces)
		actual.emplace_back(p.element, p.side, p.index);
	EXPECT_EQ(actual, order);
	ASSERT_EQ(pieces.size(), order.size());

	const double w = l.naos.inner, wo = l.naos.outer, zT = l.floor, zW = l.wallTop;
	const double y0 = l.crossWalls.front().front, y1 = l.crossWalls.back().back;
	const CellaPlanAntaeLayout &a = *l.antae;
	const std::vector<Bounds> boxes = {
		BoxOf(-l.steps[0].halfWidth, l.steps[0].halfWidth, l.steps[0].front, l.steps[0].back, l.steps[0].zBottom,
		      l.steps[0].zTop),
		BoxOf(-l.steps[1].halfWidth, l.steps[1].halfWidth, l.steps[1].front, l.steps[1].back, l.steps[1].zBottom,
		      l.steps[1].zTop),
		BoxOf(-wo, -w, y0, y1, zT, zW),
		BoxOf(w, wo, y0, y1, zT, zW),
		BoxOf(-w, w, l.crossWalls[0].front, l.crossWalls[0].back, zT, zW),
		BoxOf(-w, w, l.crossWalls[1].front, l.crossWalls[1].back, zT, zW),
		BoxOf(-w, w, l.crossWalls[2].front, l.crossWalls[2].back, zT, zW),
		BoxOf(-a.outer, -a.inner, a.frontFace, y0, zT, zW),
		BoxOf(a.inner, a.outer, a.frontFace, y0, zT, zW),
		BoxOf(-a.outer, -a.inner, y1, a.backFace, zT, zW),
		BoxOf(a.inner, a.outer, y1, a.backFace, zT, zW)};
	for (std::size_t k = 0; k < pieces.size(); ++k)
	{
		const Bounds b = BoundsOf(*pieces[k].mesh);
		EXPECT_EQ(b.lo, boxes[k].lo) << "piece " << k;
		EXPECT_EQ(b.hi, boxes[k].hi) << "piece " << k;
	}
	// (16 x 8,3 - baie x hauteur de la baie) x epaisseur : 205,6 et 212,73 ; mur plein 16 x 8,3 x 0,9 = 119,52.
	EXPECT_NEAR(VolumeOf(*pieces[4].mesh), 205.6, kVolumeTolerance);
	EXPECT_NEAR(VolumeOf(*pieces[5].mesh), 119.52, kVolumeTolerance);
	EXPECT_NEAR(VolumeOf(*pieces[6].mesh), 212.73, kVolumeTolerance);
	// Position de la baie : les sommets d'un mur perce sont les huit points du profil (X, z), jambages a +-demi-baie,
	// aux deux nus du mur, au float des valeurs de la disposition.
	for (const std::size_t i : {std::size_t {0}, std::size_t {2}})
	{
		const CellaPlanCrossWall &c = l.crossWalls[i];
		const double d = c.doorHalfWidth;
		std::set<std::array<float, 3>> expected;
		for (const double y : {c.front, c.back})
			for (const auto &[x, z] : std::vector<std::pair<double, double>> {
			         {-w, zT}, {-d, zT}, {-d, c.lintel}, {d, c.lintel}, {d, zT}, {w, zT}, {w, zW}, {-w, zW}})
				expected.insert({static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)});
		EXPECT_EQ(VertexSetOf(*pieces[4 + i].mesh), expected) << "mur " << i;
	}
	EXPECT_THROW(BuildGreekCellaPlanPieces(CellaPlanLayout {}), std::invalid_argument);
}

// CG-8 : seuls recouvrements, la liste fermee (C1, C2, C4, C6, C9 a C12) ; aretes non manifold aux seuls coins des
// murs extremes ; sommets non manifold rapportes, non controles.
TEST(TEST_cgarchi_classical_cella_plan, the_only_overlaps_of_the_plan_are_its_listed_contacts)
{
	struct Case
	{
		const char *name;
		CellaPlanSettings settings;
		std::set<std::string> expected;   // classes attendues au moins une fois
	};
	const std::vector<Case> cases = {
		{"TwoStepPlan", TwoStepPlan(), {"C1", "C2", "C4", "C6", "C9", "C10", "C11", "C12"}},
		{"OneStepPlan", OneStepPlan(), {"C1", "C2", "C4", "C11", "C12"}}};
	for (const Case &c : cases)
	{
		SCOPED_TRACE(c.name);
		const CellaPlanLayout layout = LayoutGreekCellaPlan(c.settings, StylobateLayout());
		const int steps = static_cast<int>(layout.steps.size());
		const Assembly a = AssemblyOf(layout, BuildGreekCellaPlanPieces(layout));
		const ContactReport r = ClassifyContacts(layout, a, steps);
		EXPECT_EQ(r.outside, 0u);
		std::set<std::string> classes;
		for (const auto &[key, name] : ListedContacts(steps))
			if (r.seen.count(key))
				classes.insert(name);
		EXPECT_EQ(classes, c.expected);
		// Un mur extreme affleure au bout des murs lateraux : deux aretes verticales a quatre faces par bout.
		EXPECT_EQ(r.cornerEdges, 4u);
		EXPECT_EQ(r.nonManifoldEdges, r.cornerEdges);
		std::printf("%s : %u faces, %zu aretes non manifold (%zu aux coins), %zu sommets non manifold (%zu aux coins)\n",
		            c.name, a.mesh.GetNFaces(), r.nonManifoldEdges, r.cornerEdges, r.nonManifoldVertices,
		            r.cornerVertices);
	}
}

// Gardes de la disposition, chacune eprouvee sur un cas qui la viole (detecteur valide sur cas negatif).
TEST(TEST_cgarchi_classical_cella_plan, the_layout_refuses_a_plan_that_would_overlap_and_names_the_field)
{
	EXPECT_EQ(RefusalOf(TwoStepPlan()), "");
	EXPECT_EQ(RefusalOf(OneStepPlan()), "");
	const double nan = std::numeric_limits<double>::quiet_NaN();
	const double inf = std::numeric_limits<double>::infinity();
	struct Refusal
	{
		const char *id;
		const char *field;
		std::function<void(CellaPlanSettings &)> edit;
		const char *also = nullptr;   // second champ d'une contrainte conjointe
	};
	const std::vector<Refusal> refusals = {
		// Forme.
		{"R1", "stepHeights", [](CellaPlanSettings &s) { s.stepHeights.clear(); s.treads.clear(); }},
		{"R2", "treads", [](CellaPlanSettings &s) { s.treads.push_back({0.1, 0.1, 0.1}); }},
		{"R3", "crossWalls", [](CellaPlanSettings &s) { s.crossWalls.resize(1); s.roomLengths.clear(); }},
		{"R4", "roomLengths", [](CellaPlanSettings &s) { s.roomLengths = {std::nullopt, 5.0, 6.0}; }},
		{"R5", "roomLengths", [](CellaPlanSettings &s) { s.roomLengths[1] = 3.0; }},
		{"R6", "roomLengths", [](CellaPlanSettings &s) { s.roomLengths[0] = std::nullopt; }},
		{"R7", "naosRoom", [](CellaPlanSettings &s) { s.naosRoom = 2; }},
		// Longueurs.
		{"R8", "stepHeights[1]", [](CellaPlanSettings &s) { s.stepHeights[1] = 0.0; }},
		{"R9", "treads[0].side", [nan](CellaPlanSettings &s) { s.treads[0].side = nan; }},
		{"R10", "crossWalls[1].thickness", [](CellaPlanSettings &s) { s.crossWalls[1].thickness = -1.0; }},
		{"R11", "stepHeights[0]", [inf](CellaPlanSettings &s) { s.stepHeights[0] = inf; }},
		{"R12", "crossWalls[2].door.width", [](CellaPlanSettings &s) { s.crossWalls[2].door->width = -4.0; }},
		{"R13", "roomLengths[0]", [](CellaPlanSettings &s) { s.roomLengths[0] = 0.0; }},
		{"R14", "antae.headLength", [](CellaPlanSettings &s) { s.antae->headLength = 0.0; }},
		// Degres.
		{"R15", "backPteron", [](CellaPlanSettings &s) { s.backPteron = 59.0; }, "frontPteron"},
		{"R16", "wallRetreat", [](CellaPlanSettings &s) { s.wallRetreat = 3.0; }, "treads[k].side"},
		{"R17", "treads", [](CellaPlanSettings &s) { s.treads[0].front = 52.0; }},
		// Le long de Y : les antes, et non le seul mur, doivent rester sur le degre superieur.
		{"R18", "frontWallPosition", [](CellaPlanSettings &s) { s.frontWallPosition = 1.5; }},
		{"R19", "backWallPosition", [](CellaPlanSettings &s) { s.backWallPosition = 1.5; }},
		{"R20", "frontWallPosition", [](CellaPlanSettings &s) { s.antae.reset(); s.frontWallPosition = 0.3; }},
		{"R21", "roomLengths", [](CellaPlanSettings &s) { s.roomLengths[0] = 40.0; }},
		// Cotes.
		{"R22", "wallTop", [](CellaPlanSettings &s) { s.wallTop = 0.6; }},
		{"R23", "crossWalls[0].door.width", [](CellaPlanSettings &s) { s.crossWalls[0].door->width = 16.5; }},
		{"R24", "crossWalls[2].door.lintelHeight", [](CellaPlanSettings &s) { s.crossWalls[2].door->lintelHeight = 8.5; }},
		// Antes : axe (murs extremes sans porte), degre superieur (au contact compris), baie du dernier puis du premier mur
		// (a egalite).
		{"R25", "antae.innerProjection",
		 [](CellaPlanSettings &s) {
			 s.antae->innerProjection = 8.5;
			 s.crossWalls[0].door.reset();
			 s.crossWalls[2].door.reset();
		 }},
		{"R26", "antae.outerProjection", [](CellaPlanSettings &s) { s.antae->outerProjection = 0.2; }},
		{"R27", "antae.outerProjection", [](CellaPlanSettings &s) { s.antae->outerProjection = s.wallRetreat; }},
		{"R28", "antae.innerProjection", [](CellaPlanSettings &s) { s.antae->innerProjection = 5.9; }},
		{"R29", "antae.innerProjection",
		 [](CellaPlanSettings &s) { s.antae->innerProjection = 6.0; s.crossWalls[2].door->width = 3.0; }},
		// Bornes : longueur hors de [FLT_MIN, kKrepisMaxLength], comptes au-dela des bornes d'interface.
		{"R30", "stepHeights[0]", [](CellaPlanSettings &s) { s.stepHeights[0] = 1e31; }},
		{"R31", "antae.headLength", [](CellaPlanSettings &s) { s.antae->headLength = 1e-39; }},
		{"R32", "stepHeights",
		 [](CellaPlanSettings &s) {
			 s.stepHeights.assign(kCellaPlanMaxSteps + 1, 0.01);
			 s.treads.assign(kCellaPlanMaxSteps, {0.01, 0.01, 0.01});
		 }},
		{"R33", "crossWalls",
		 [](CellaPlanSettings &s) {
			 s.crossWalls.assign(kCellaPlanMaxCrossWalls + 1, {0.1, std::nullopt});
			 s.roomLengths.assign(kCellaPlanMaxCrossWalls, 0.1);
			 s.roomLengths.back() = std::nullopt;
			 s.antae.reset();
		 }},
	};
	for (const Refusal &r : refusals)
	{
		SCOPED_TRACE(r.id);
		CellaPlanSettings s = TwoStepPlan();
		r.edit(s);
		const std::string what = RefusalOf(s);
		EXPECT_NE(what.find(std::string("'cellaPlan.") + r.field + "'"), std::string::npos) << r.field << " : " << what;
		if (r.also)
			EXPECT_NE(what.find(std::string("'cellaPlan.") + r.also + "'"), std::string::npos) << r.also << " : " << what;
	}
	// Deux regles de longueur, deux messages : non finie ou <= 0, puis hors de [FLT_MIN, kKrepisMaxLength].
	CellaPlanSettings negative = TwoStepPlan();
	negative.stepHeights[0] = -0.34;
	EXPECT_NE(RefusalOf(negative).find("'cellaPlan.stepHeights[0]' n'est pas une longueur finie > 0"), std::string::npos);
	CellaPlanSettings huge = TwoStepPlan();
	huge.stepHeights[0] = 1e31;
	EXPECT_NE(RefusalOf(huge).find("'cellaPlan.stepHeights[0]' est hors de la plage"), std::string::npos);
	// Gardes strictes a egalite, valeurs dyadiques (sommes exactes) : chaque cas touche la borne exactement.
	EXPECT_EQ(RefusalOf(DyadicPlan()), "");
	const std::vector<Refusal> equalities = {
		{"E1", "frontWallPosition", [](CellaPlanSettings &s) { s.frontWallPosition = 2.0; }},   // antes : -24 - 1,5 = -25,5
		{"E2", "frontWallPosition", [](CellaPlanSettings &s) { s.antae.reset(); s.frontWallPosition = 0.5; }},
		{"E3", "backWallPosition", [](CellaPlanSettings &s) { s.backWallPosition = 2.0; }},     // antes : 24 + 1,5 = 25,5
		{"E4", "backWallPosition", [](CellaPlanSettings &s) { s.antae.reset(); s.backWallPosition = 0.5; }},
		{"E5", "roomLengths", [](CellaPlanSettings &s) { s.roomLengths[0] = 36.5; }},           // salle deduite de 18,5 a 18,5
		{"E6", "crossWalls[0].door.width", [](CellaPlanSettings &s) { s.antae.reset(); s.crossWalls[0].door->width = 16.0; }},
		{"E7", "crossWalls[2].door.lintelHeight", [](CellaPlanSettings &s) { s.crossWalls[2].door->lintelHeight = 8.25; }},
		{"E8", "wallTop", [](CellaPlanSettings &s) { s.wallTop = 0.75; }},                     // 0,5 + 0,75 = sol 1,25
		{"E9", "backPteron", [](CellaPlanSettings &s) { s.backPteron = 56.0; }, "frontPteron"},
		{"E10", "treads", [](CellaPlanSettings &s) { s.treads[0].front = 51.5; }},              // degre superieur de 25,5 a 25,5
		{"E11", "antae.innerProjection",
		 [](CellaPlanSettings &s) {
			 s.antae->innerProjection = 8.0;
			 s.crossWalls[0].door.reset();
			 s.crossWalls[2].door.reset();
		 }},
		{"E12", "antae.outerProjection", [](CellaPlanSettings &s) { s.antae->outerProjection = 0.25; }},
		{"E13", "antae.innerProjection", [](CellaPlanSettings &s) { s.antae->innerProjection = 5.75; }},   // 2,25 = demi-baie 2
	};
	for (const Refusal &r : equalities)
	{
		SCOPED_TRACE(r.id);
		CellaPlanSettings s = DyadicPlan();
		r.edit(s);
		const std::string what = RefusalOf(s);
		EXPECT_NE(what.find(std::string("'cellaPlan.") + r.field + "'"), std::string::npos) << r.field << " : " << what;
		if (r.also)
			EXPECT_NE(what.find(std::string("'cellaPlan.") + r.also + "'"), std::string::npos) << r.also << " : " << what;
	}
	// Degre inferieur au bord du stylobate, valeurs dyadiques : 8 + 1,25 + 0,25 + 0,5 = 10 exactement.
	KrepisSettings narrow = Stylobate();
	narrow.stylobateHalfWidth = 10.0;
	CellaPlanSettings flush = TwoStepPlan();
	flush.sideWallThickness = 1.25;
	flush.wallRetreat = 0.25;
	flush.treads[0].side = 0.5;
	flush.antae->outerProjection = 0.125;
	const std::string what = RefusalOf(flush, LayoutKrepis(narrow));
	EXPECT_NE(what.find("'cellaPlan.wallRetreat'"), std::string::npos) << what;
	EXPECT_NE(what.find("'cellaPlan.treads[k].side'"), std::string::npos) << what;
	flush.treads[0].side = 0.375;
	EXPECT_EQ(RefusalOf(flush, LayoutKrepis(narrow)), "");
	EXPECT_EQ(RefusalOf(TwoStepPlan(), KrepisLayout {}), "Cella : krepis sans stylobate");
}
