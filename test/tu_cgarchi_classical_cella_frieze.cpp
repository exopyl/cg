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

#include <cgarchi/classical_greek_cella_frieze.h>
#include <cgarchi/classical_greek_cella_plan.h>
#include <cgarchi/classical_greek_doric_column.h>
#include <cgarchi/classical_greek_prostyle_porches.h>
#include <cgarchi/classical_krepis.h>
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/mesh_validation.h"

// ===========================================================================
//  Cella generalisee : frise continue et murs transversaux eleves (registre
//  CG-16, PA-30 a PA-33, PA-42)
// ===========================================================================
//
// Donnees synthetiques, celles du test des porches prostyles, toutes dyadiques :
// stylobate de 24 x 60 m haut de 0,5 ; plan a deux degres (sol 1,25, dessus des
// murs 9,5 ; murs lateraux de X = 8 a 9,25 ; antes de 7,75 a 9,375 ; nus des
// murs extremes a -21 et 20,5) ; porches de six et quatre colonnes, architrave
// de 1,25 (dessus 10,75), poutres de facade de -24,75 a -23,75 et de 23,5 a
// 24,5. Frise : assise des murs de 1,25, frise de 1, thranos de 0,375 (dessus
// 11,75 et 12,125). Murs transversaux (nus a -21 et -19, 6 et 7, 18,5 et
// 20,5 ; portes au premier et au dernier) eleves de 9,5 a 12,125, entre
// X = -8 et 8.
// Les valeurs attendues sont ecrites a la main depuis les reglages, jamais
// recalculees par une expression du test.
//
// Tolerance kLayoutTolerance (1e-12 m) : position de la disposition contre sa
// valeur ecrite.

using namespace cgarchi::classical;

namespace {

constexpr double kLayoutTolerance = 1e-12;

KrepisSettings Stylobate ()
{
	KrepisSettings k;
	k.stylobateHalfWidth = 12.0;
	k.stylobateHalfDepth = 30.0;
	k.stylobateHeight = 0.5;
	return k;
}

CellaPlanSettings PorchPlan ()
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

CellaPlanLayout Plan ()
{
	return LayoutGreekCellaPlan(PorchPlan(), LayoutKrepis(Stylobate()));
}

// Colonne lisse, haute de 8,25 (sol 1,25 -> dessus des murs 9,5).
GreekDoricColumnSettings Column (double lowerDiameter, double upperDiameter)
{
	GreekDoricColumnSettings s;
	s.height = 8.25;
	s.lowerDiameter = lowerDiameter;
	s.upperDiameter = upperDiameter;
	s.entasisSagitta = 0.013;
	s.entasisHeight = 1.9;
	s.hypotrachelionHeight = 0.097;
	s.grooveHeight = 0.0071;
	s.grooveDepth = 0.0263;
	s.annulets = {{0.0113, 0.023}, {0.0097, 0.037}, {0.0089, 0.049}};
	s.echinusHeight = 0.27;
	s.echinusFootProjection = 0.061;
	s.echinusJunctionHeight = 0.21;
	s.echinusJunctionProjection = 0.205;
	s.echinusTopProjection = 0.223;
	s.echinusLipRadius = 0.047;
	s.abacusHeight = 0.19;
	s.abacusProjection = 0.25;
	s.curveSegments = 2;
	s.shaftSegments = 4;
	s.radialSegments = 16;
	return s;
}

ProstylePorchesSettings PorchSettings ()
{
	ProstylePorchesSettings s;
	s.front = {Column(1.0, 0.75), 6, 3.0, 3.5, 1.25};
	s.back = {Column(0.875, 0.625), 4, 4.0, 4.5, 1.5};
	s.architraveHeight = 1.25;
	s.architraveDepth = 1.0;
	return s;
}

ProstylePorchesLayout Porches ()
{
	return LayoutGreekProstylePorches(PorchSettings(), Plan());
}

CellaFriezeSettings Frieze ()
{
	CellaFriezeSettings s;
	s.wallArchitraveHeight = 1.25;
	s.friezeHeight = 1.0;
	s.thranosHeight = 0.375;
	return s;
}

std::string RefusalOf (const CellaFriezeSettings &s, const CellaPlanLayout &plan = Plan(),
                       const ProstylePorchesLayout &porches = Porches())
{
	try
	{
		LayoutGreekCellaFrieze(s, plan, porches);
	}
	catch (const std::invalid_argument &e)
	{
		return e.what();
	}
	return std::string();
}

using Expected = std::vector<std::tuple<const char *, double, double>>;

void ExpectNear (const Expected &values)
{
	for (const auto &[name, actual, expected] : values)
		EXPECT_NEAR(actual, expected, kLayoutTolerance) << name;
}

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

// Huit coins d'une boite de valeurs ecrites (dyadiques : exactes en float).
std::set<std::array<float, 3>> CornersOf (double x0, double x1, double y0, double y1, double z0, double z1)
{
	std::set<std::array<float, 3>> corners;
	for (const double x : {x0, x1})
		for (const double y : {y0, y1})
			for (const double z : {z0, z1})
				corners.insert({static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)});
	return corners;
}

// Etiquette d'une face pour le classement des contacts.
enum Tag : int
{
	kStylobate = 0,
	kStep = 10,   // + indice du degre
	kSideWall = 20,
	kFirstDoorWall = 30,
	kOtherDoorWall = 31,
	kSolidWall = 32,
	kAnta = 40,
	kColumn = 50,
	kFacade = 60,
	kReturn = 70,
	kWallArchitrave = 80,
	kFriezeFacade = 90,
	kFriezeReturn = 91,
	kFriezeWall = 92,
	kThranosFacade = 100,
	kThranosReturn = 101,
	kThranosWall = 102,
	kRaisedWall = 110,
};

int TagOf (const CellaFriezePiece &p)
{
	const int segment = p.segment == CellaFriezeSegment::Facade ? 0 : p.segment == CellaFriezeSegment::Return ? 1 : 2;
	switch (p.course)
	{
	case CellaFriezeCourse::WallArchitrave: return kWallArchitrave;
	case CellaFriezeCourse::Frieze: return kFriezeFacade + segment;
	case CellaFriezeCourse::Thranos: return kThranosFacade + segment;
	case CellaFriezeCourse::RaisedWall: return kRaisedWall;
	}
	return -1;
}

struct Assembly
{
	Mesh mesh;
	std::vector<int> owner;   // etiquette de chaque face
};

// Stylobate, pieces du plan, des porches, colonnes posees comme dans le temple, puis pieces de la frise, concatenes
// sans soudure.
Assembly AssemblyOf (const CellaPlanLayout &plan, const ProstylePorchesLayout &porches, const CellaFriezeLayout &frieze)
{
	std::vector<float> vertices;
	std::vector<unsigned> faces;
	Assembly a;
	const auto append = [&](const Mesh &m, int tag, double tx, double ty, double tz) {
		const unsigned base = static_cast<unsigned>(vertices.size() / 3);
		const std::vector<float> &v = m.GetVertices();
		for (std::size_t i = 0; i + 2 < v.size(); i += 3)
		{
			vertices.push_back(static_cast<float>(static_cast<double>(v[i]) + tx));
			vertices.push_back(static_cast<float>(static_cast<double>(v[i + 1]) + ty));
			vertices.push_back(static_cast<float>(static_cast<double>(v[i + 2]) + tz));
		}
		for (unsigned f = 0; f < m.GetNFaces(); ++f)
		{
			for (unsigned j = 0; j < 3; ++j)
				faces.push_back(base + static_cast<unsigned>(m.GetFaceVertex(f, j)));
			a.owner.push_back(tag);
		}
	};
	append(*BuildKrepisMesh(Stylobate()), kStylobate, 0.0, 0.0, 0.0);
	bool firstDoor = true;
	for (const CellaPlanPiece &p : BuildGreekCellaPlanPieces(plan))
	{
		int tag = kStylobate;
		switch (p.element)
		{
		case CellaPlanElement::Step: tag = kStep + p.index; break;
		case CellaPlanElement::SideWall: tag = kSideWall; break;
		case CellaPlanElement::Anta: tag = kAnta; break;
		case CellaPlanElement::CrossWall:
			if (!plan.crossWalls[static_cast<std::size_t>(p.index)].door)
				tag = kSolidWall;
			else
			{
				tag = firstDoor ? kFirstDoorWall : kOtherDoorWall;
				firstDoor = false;
			}
			break;
		}
		append(*p.mesh, tag, 0.0, 0.0, 0.0);
	}
	for (const ProstylePorchPiece &p : BuildGreekProstylePorchPieces(porches))
		append(*p.mesh, p.element == ProstylePorchElement::FacadeArchitrave ? kFacade : kReturn, 0.0, 0.0, 0.0);
	const ProstylePorchesSettings settings = PorchSettings();
	const std::unique_ptr<Mesh> front = BuildGreekDoricColumnMesh(settings.front.column);
	const std::unique_ptr<Mesh> back = BuildGreekDoricColumnMesh(settings.back.column);
	for (const ProstylePorchColumn &c : porches.columns)
		append(c.side == PeristyleSide::Front ? *front : *back, kColumn, c.x, c.y, c.z);
	for (const CellaFriezePiece &p : BuildGreekCellaFriezePieces(frieze))
		append(*p.mesh, TagOf(p), 0.0, 0.0, 0.0);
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

// Liste fermee du registre : CG-13 (plan et porches), puis CG-16 (frise et murs eleves).
std::map<ContactKey, const char *> ListedContacts ()
{
	const int top = kStep + 1;
	std::map<ContactKey, const char *> listed = {
		{{kStylobate, kStep, 2}, "C1"},
		{{kStep, kStep + 1, 2}, "C9"},
		{{kSideWall, kFirstDoorWall, 0}, "C4"},
		{{kSideWall, kOtherDoorWall, 0}, "C12"},
		{{kSideWall, kSolidWall, 0}, "C11"},
		{{kSideWall, kAnta, 1}, "C6"},
		{{kFirstDoorWall, kAnta, 1}, "C10"},
		{{kOtherDoorWall, kAnta, 1}, "C10"},
		{{kSolidWall, kAnta, 1}, "C10"},
		{{top, kColumn, 2}, "C15"},
		{{kColumn, kFacade, 2}, "C7"},
		{{kAnta, kReturn, 2}, "C14"},
		{{kColumn, kReturn, 2}, "C14"},
		{{kFacade, kReturn, 1}, "C13"},
		{{kFacade, kFriezeFacade, 2}, "C16"},
		{{kReturn, kFriezeReturn, 2}, "C16"},
		{{kSideWall, kWallArchitrave, 2}, "C17"},
		{{kReturn, kWallArchitrave, 1}, "C18"},
		{{kWallArchitrave, kFriezeWall, 2}, "C19"},
		{{kFriezeReturn, kFriezeWall, 1}, "C20"},
		{{kThranosReturn, kThranosWall, 1}, "C20"},
		{{kFriezeFacade, kFriezeReturn, 1}, "C21"},
		{{kThranosFacade, kThranosReturn, 1}, "C21"},
		{{kFriezeFacade, kThranosFacade, 2}, "C22"},
		{{kFriezeReturn, kThranosReturn, 2}, "C22"},
		{{kFriezeWall, kThranosWall, 2}, "C22"},
		{{kWallArchitrave, kRaisedWall, 0}, "C23"},
		{{kFriezeWall, kRaisedWall, 0}, "C23"},
		{{kThranosWall, kRaisedWall, 0}, "C23"},
		{{kFirstDoorWall, kRaisedWall, 2}, "C24"},
		{{kOtherDoorWall, kRaisedWall, 2}, "C24"},
		{{kSolidWall, kRaisedWall, 2}, "C24"},
		{{kReturn, kRaisedWall, 1}, "C25"},
		{{kFriezeReturn, kRaisedWall, 1}, "C25"},
		{{kThranosReturn, kRaisedWall, 1}, "C25"},
	};
	for (const int tag : {kSideWall, kFirstDoorWall, kOtherDoorWall, kSolidWall, kAnta})
		listed[{top, tag, 2}] = "C2";
	return listed;
}

// Rectangle d'une empreinte (valeurs ecrites) et ses deux cotes de contact empile.
struct Footprint
{
	double x0, x1, y0, y1;
};

const std::vector<Footprint> &WallFootprints ()
{
	static const std::vector<Footprint> walls = {{-9.25, -8.0, -21.0, 20.5}, {8.0, 9.25, -21.0, 20.5}};
	return walls;
}

const std::vector<Footprint> &PorchFootprints ()
{
	static const std::vector<Footprint> porches = {
		{-9.375, 9.375, -24.75, -23.75}, {-9.375, -7.75, -23.75, -21.0}, {7.75, 9.375, -23.75, -21.0},
		{-9.375, 9.375, 23.5, 24.5},     {-9.375, -7.75, 20.5, 23.5},    {7.75, 9.375, 20.5, 23.5}};
	return porches;
}

const std::vector<Footprint> &CrossWallFootprints ()
{
	static const std::vector<Footprint> walls = {{-8.0, 8.0, -21.0, -19.0}, {-8.0, 8.0, 6.0, 7.0}, {-8.0, 8.0, 18.5, 20.5}};
	return walls;
}

enum class FootprintEdge { None, Side, Diagonal };

// Place de l'arete de niveau (p, q) sur une empreinte de la liste : un de ses quatre cotes, ou une diagonale (celle de
// la triangulation du plan commun de deux boites empilees).
FootprintEdge OnFootprint (const std::vector<Footprint> &prints, const float p[3], const float q[3])
{
	const float xa = std::min(p[0], q[0]), xb = std::max(p[0], q[0]);
	const float ya = std::min(p[1], q[1]), yb = std::max(p[1], q[1]);
	for (const Footprint &r : prints)
	{
		const float x0 = static_cast<float>(r.x0), x1 = static_cast<float>(r.x1);
		const float y0 = static_cast<float>(r.y0), y1 = static_cast<float>(r.y1);
		if (ya == yb && (ya == y0 || ya == y1) && xa == x0 && xb == x1)
			return FootprintEdge::Side;
		if (xa == xb && (xa == x0 || xa == x1) && ya == y0 && yb == y1)
			return FootprintEdge::Side;
		if (xa == x0 && xb == x1 && ya == y0 && yb == y1)
			return FootprintEdge::Diagonal;
	}
	return FootprintEdge::None;
}

struct ContactReport
{
	std::map<ContactKey, std::size_t> seen;
	std::map<std::string, std::size_t> duplicates;   // DuplicateFace par contact nomme
	std::map<std::string, std::size_t> partials;     // SelfIntersection (recouvrement coplanaire partiel) par contact nomme
	std::size_t selfIntersections = 0;               // toutes, listees ou non
	std::size_t outside = 0;
	std::size_t nonManifoldEdges = 0, nonManifoldVertices = 0;
	// Aretes non manifold : celles du plan et des porches (CG-8, CG-13), puis de la frise.
	std::size_t cornerEdges = 0, returnOuterEdges = 0, returnBackEdges = 0;
	std::size_t c16Edges = 0, c17Edges = 0, c19Edges = 0, c21Edges = 0, c22Edges = 0;
	std::size_t diagonalEdges = 0;   // parmi C16, C17, C19, C22
	std::size_t c24Edges = 0, c24Diagonals = 0;
	std::size_t c23Vertices = 0;   // coins hauts des murs extremes eleves, sur le coin du thranos des flancs
};

// Classe chaque recouvrement par paire d'etiquettes et axe ; chaque arete non manifold par sa position, en valeurs
// ecrites :
//   - coin d'un mur extreme (CG-8) : X = +-8, Y = -21 ou 20,5, verticale ;
//   - angle exterieur du PI (CG-13) : X = +-9,375, Y = -23,75 ou 23,5, verticale de 9,5 a 10,75 ;
//   - bout d'un retour sur le dos d'une ante (CG-13) : Y = -21 ou 20,5, z = 9,5, de |X| = 7,75 a 9,375 ;
//   - C21 : X = +-9,375, Y = -23,75 ou 23,5, verticale de 10,75 a 11,75 (frise) ou de 11,75 a 12,125 (thranos) ;
//   - empilements : cote ou diagonale d'une empreinte des murs en z = 9,5 (C17), 10,75 (C19), 11,75 (C22) ; d'une
//     empreinte des porches en z = 10,75 (C16), 11,75 (C22) ;
//   - C24 : cote ou diagonale d'une empreinte des murs transversaux en z = 9,5 ;
// et chaque sommet non manifold : C23, coin haut d'un mur extreme eleve (X = +-8, Y = -21 ou 20,5, z = 12,125), ou le
// coin du thranos des flancs ne touche le mur que par ce sommet et des jonctions en T.
ContactReport ClassifyContacts (const Assembly &a)
{
	MeshValidationOptions options;
	options.maxRecordsPerKind = a.mesh.GetNFaces();
	const MeshValidationReport r = ValidateMesh(a.mesh, options);
	EXPECT_TRUE(r.selfIntersectionChecked);
	EXPECT_FALSE(r.selfIntersectionTruncated);
	const std::map<ContactKey, const char *> listed = ListedContacts();
	const auto either = [](float v, float w) { return v == w || v == -w; };
	ContactReport c;
	for (const MeshDefectRecord &rec : r.records)
	{
		if (rec.kind == MeshDefect::NonManifoldEdge)
		{
			++c.nonManifoldEdges;
			if (rec.vertices.size() != 2)
				continue;
			float p[3], q[3];
			a.mesh.GetVertex(rec.vertices[0], p);
			a.mesh.GetVertex(rec.vertices[1], q);
			const bool vertical = p[0] == q[0] && p[1] == q[1] && p[2] != q[2];
			const bool level = p[2] == q[2] && !(p[0] == q[0] && p[1] == q[1]);
			const float z0 = std::min(p[2], q[2]), z1 = std::max(p[2], q[2]);
			const bool piBack = either(p[0], 9.375f) && (p[1] == -23.75f || p[1] == 23.5f);
			const FootprintEdge wall = level ? OnFootprint(WallFootprints(), p, q) : FootprintEdge::None;
			const FootprintEdge porch = level ? OnFootprint(PorchFootprints(), p, q) : FootprintEdge::None;
			const FootprintEdge cross = level ? OnFootprint(CrossWallFootprints(), p, q) : FootprintEdge::None;
			if (vertical && either(p[0], 8.0f) && (p[1] == -21.0f || p[1] == 20.5f))
				++c.cornerEdges;
			else if (vertical && piBack && z0 == 9.5f && z1 == 10.75f)
				++c.returnOuterEdges;
			else if (vertical && piBack && ((z0 == 10.75f && z1 == 11.75f) || (z0 == 11.75f && z1 == 12.125f)))
				++c.c21Edges;
			else if (level && p[2] == 9.5f && p[1] == q[1] && (p[1] == -21.0f || p[1] == 20.5f) &&
			         std::min(std::abs(p[0]), std::abs(q[0])) == 7.75f &&
			         std::max(std::abs(p[0]), std::abs(q[0])) == 9.375f && (p[0] < 0.0f) == (q[0] < 0.0f))
				++c.returnBackEdges;
			else if (p[2] == 9.5f && wall != FootprintEdge::None)
				++c.c17Edges;
			else if (p[2] == 10.75f && wall != FootprintEdge::None)
				++c.c19Edges;
			else if (p[2] == 10.75f && porch != FootprintEdge::None)
				++c.c16Edges;
			else if (p[2] == 11.75f && (wall != FootprintEdge::None || porch != FootprintEdge::None))
				++c.c22Edges;
			else if (p[2] == 9.5f && cross != FootprintEdge::None)
			{
				++c.c24Edges;
				if (cross == FootprintEdge::Diagonal)
					++c.c24Diagonals;
			}
			if (wall == FootprintEdge::Diagonal || porch == FootprintEdge::Diagonal)
				++c.diagonalEdges;
			continue;
		}
		if (rec.kind == MeshDefect::NonManifoldVertex)
		{
			++c.nonManifoldVertices;
			float p[3];
			a.mesh.GetVertex(rec.vertices.at(0), p);
			if (either(p[0], 8.0f) && (p[1] == -21.0f || p[1] == 20.5f) && p[2] == 12.125f)
				++c.c23Vertices;
			continue;
		}
		if (rec.kind != MeshDefect::SelfIntersection && rec.kind != MeshDefect::DuplicateFace)
			continue;
		int x = a.owner[rec.faces[0]], y = a.owner[rec.faces[1]];
		if (x > y)
			std::swap(x, y);
		const ContactKey key {x, y, CoplanarAxis(a.mesh, rec.faces[0], rec.faces[1])};
		const auto named = listed.find(key);
		if (named != listed.end())
		{
			++c.seen[key];
			if (rec.kind == MeshDefect::DuplicateFace)
				++c.duplicates[named->second];
			else
				++c.partials[named->second];
		}
		else
		{
			++c.outside;
			ADD_FAILURE() << "recouvrement hors liste : etiquettes " << x << " et " << y << ", axe " << std::get<2>(key);
		}
	}
	EXPECT_EQ(r.Count(MeshDefect::BoundaryEdge), 0u);
	c.selfIntersections = r.Count(MeshDefect::SelfIntersection);
	for (std::size_t kind = 0; kind < kMeshDefectCount; ++kind)
		if (r.counts[kind] != 0)
			std::printf("  %s : %zu\n", MeshDefectName(static_cast<MeshDefect>(kind)), r.counts[kind]);
	return c;
}

struct Refusal
{
	const char *id;
	const char *field;
	std::function<void(CellaFriezeSettings &)> edit;
	const char *rule = nullptr;   // regle attendue dans le message
};

void ExpectRefusals (const std::vector<Refusal> &refusals)
{
	for (const Refusal &r : refusals)
	{
		SCOPED_TRACE(r.id);
		CellaFriezeSettings s = Frieze();
		r.edit(s);
		const std::string what = RefusalOf(s);
		EXPECT_NE(what.find(std::string("'prostylePorches.frieze.") + r.field + "'"), std::string::npos) << r.field << " : " << what;
		if (r.rule)
			EXPECT_NE(what.find(r.rule), std::string::npos) << r.rule << " : " << what;
	}
}

} // namespace

// CG-16, PA-31 a PA-33 : empreintes des porches et des murs lateraux, cotes des trois assises ; valeurs ecrites.
TEST(TEST_cgarchi_classical_cella_frieze, the_frieze_is_laid_out_on_the_porches_and_the_side_walls)
{
	const CellaFriezeLayout l = LayoutGreekCellaFrieze(Frieze(), Plan(), Porches());
	ExpectNear({{"front.outer", l.front.outer, -24.75},
	            {"front.inner", l.front.inner, -23.75},
	            {"front.returnEnd", l.front.returnEnd, -21.0},
	            {"back.outer", l.back.outer, 24.5},
	            {"back.inner", l.back.inner, 23.5},
	            {"back.returnEnd", l.back.returnEnd, 20.5}});
	ExpectNear({{"returnInner", l.returnInner, 7.75},
	            {"returnOuter", l.returnOuter, 9.375},
	            {"wallInner", l.wallInner, 8.0},
	            {"wallOuter", l.wallOuter, 9.25}});
	ExpectNear({{"wallTop", l.wallTop, 9.5},
	            {"architraveTop", l.architraveTop, 10.75},
	            {"friezeTop", l.friezeTop, 11.75},
	            {"top", l.top, 12.125}});
	ASSERT_EQ(l.crossWalls.size(), 3u);
	ExpectNear({{"crossWalls[0].front", l.crossWalls[0].front, -21.0},
	            {"crossWalls[0].back", l.crossWalls[0].back, -19.0},
	            {"crossWalls[1].front", l.crossWalls[1].front, 6.0},
	            {"crossWalls[1].back", l.crossWalls[1].back, 7.0},
	            {"crossWalls[2].front", l.crossWalls[2].front, 18.5},
	            {"crossWalls[2].back", l.crossWalls[2].back, 20.5}});
}

// PA-31 : le dessus de l'assise est celui de l'architrave des porches, meme quand la hauteur reglee n'y conduit qu'en
// float (9,5 + 1,25 + 2^-22 arrondi a 10,75).
TEST(TEST_cgarchi_classical_cella_frieze, the_wall_architrave_ends_at_the_porch_architrave_top)
{
	CellaFriezeSettings nearly = Frieze();
	nearly.wallArchitraveHeight = 1.25 + std::ldexp(1.0, -22);
	ASSERT_EQ(RefusalOf(nearly), "");
	const CellaFriezeLayout l = LayoutGreekCellaFrieze(nearly, Plan(), Porches());
	EXPECT_EQ(l.architraveTop, 10.75);
	EXPECT_EQ(l.friezeTop, 11.75);
}

// CG-16 : 18 boites de la frise puis les 3 murs eleves (PA-42), dans l'ordre, chacune ses huit coins ecrits a la main.
TEST(TEST_cgarchi_classical_cella_frieze, the_pieces_are_the_three_courses_in_order)
{
	const std::vector<CellaFriezePiece> pieces = BuildGreekCellaFriezePieces(LayoutGreekCellaFrieze(Frieze(), Plan(), Porches()));
	using C = CellaFriezeCourse;
	using S = CellaFriezeSegment;
	using P = PeristyleSide;
	struct Box
	{
		C course;
		S segment;
		P side;
		int index;
		double x0, x1, y0, y1;
	};
	const std::vector<Box> layer = {
		{C::Frieze, S::Facade, P::Front, 0, -9.375, 9.375, -24.75, -23.75},
		{C::Frieze, S::Return, P::Front, 0, -9.375, -7.75, -23.75, -21.0},
		{C::Frieze, S::Return, P::Front, 1, 7.75, 9.375, -23.75, -21.0},
		{C::Frieze, S::Facade, P::Back, 0, -9.375, 9.375, 23.5, 24.5},
		{C::Frieze, S::Return, P::Back, 0, -9.375, -7.75, 20.5, 23.5},
		{C::Frieze, S::Return, P::Back, 1, 7.75, 9.375, 20.5, 23.5},
		{C::Frieze, S::Wall, P::Left, 0, -9.25, -8.0, -21.0, 20.5},
		{C::Frieze, S::Wall, P::Right, 0, 8.0, 9.25, -21.0, 20.5}};
	std::vector<std::pair<Box, std::array<double, 2>>> expected = {
		{{C::WallArchitrave, S::Wall, P::Left, 0, -9.25, -8.0, -21.0, 20.5}, {9.5, 10.75}},
		{{C::WallArchitrave, S::Wall, P::Right, 0, 8.0, 9.25, -21.0, 20.5}, {9.5, 10.75}}};
	for (const Box &b : layer)
		expected.push_back({b, {10.75, 11.75}});
	for (Box b : layer)
	{
		b.course = C::Thranos;
		expected.push_back({b, {11.75, 12.125}});
	}
	expected.push_back({{C::RaisedWall, S::CrossWall, P::Front, 0, -8.0, 8.0, -21.0, -19.0}, {9.5, 12.125}});
	expected.push_back({{C::RaisedWall, S::CrossWall, P::Front, 1, -8.0, 8.0, 6.0, 7.0}, {9.5, 12.125}});
	expected.push_back({{C::RaisedWall, S::CrossWall, P::Front, 2, -8.0, 8.0, 18.5, 20.5}, {9.5, 12.125}});
	ASSERT_EQ(pieces.size(), expected.size());
	for (std::size_t k = 0; k < pieces.size(); ++k)
	{
		const auto &[b, z] = expected[k];
		EXPECT_EQ(pieces[k].course, b.course) << "piece " << k;
		EXPECT_EQ(pieces[k].segment, b.segment) << "piece " << k;
		EXPECT_EQ(pieces[k].side, b.side) << "piece " << k;
		EXPECT_EQ(pieces[k].index, b.index) << "piece " << k;
		EXPECT_EQ(VertexSetOf(*pieces[k].mesh), CornersOf(b.x0, b.x1, b.y0, b.y1, z[0], z[1])) << "piece " << k;
		// Orientation : chaque piece seule est un solide ferme, sans defaut, de volume signe positif.
		const MeshValidationReport v = ValidateMesh(*pieces[k].mesh);
		for (std::size_t kind = 0; kind < kMeshDefectCount; ++kind)
			EXPECT_EQ(v.counts[kind], 0u) << "piece " << k << ", " << MeshDefectName(static_cast<MeshDefect>(kind));
		EXPECT_GT(v.signedVolume, 0.0) << "piece " << k;
	}
	EXPECT_THROW(BuildGreekCellaFriezePieces(CellaFriezeLayout {}), std::invalid_argument);
}

// CG-16 : seuls recouvrements, la liste fermee (CG-13 et C16 a C25) ; faces confondues et recouvrements partiels
// comptes par contact ; aretes non manifold toutes classees, comptees par contact ; sommets non manifold aux seuls
// coins hauts des murs extremes eleves (C23).
TEST(TEST_cgarchi_classical_cella_frieze, the_only_overlaps_of_the_frieze_are_its_listed_contacts)
{
	const CellaPlanLayout plan = Plan();
	const ProstylePorchesLayout porches = Porches();
	const Assembly a = AssemblyOf(plan, porches, LayoutGreekCellaFrieze(Frieze(), plan, porches));
	const ContactReport r = ClassifyContacts(a);
	EXPECT_EQ(r.outside, 0u);
	std::set<std::string> classes;
	for (const auto &[key, name] : ListedContacts())
		if (r.seen.count(key))
			classes.insert(name);
	EXPECT_EQ(classes, (std::set<std::string> {"C1", "C2", "C4", "C6", "C7", "C9", "C10", "C11", "C12", "C13", "C14",
	                                           "C15", "C16", "C17", "C18", "C19", "C20", "C21", "C22", "C23", "C24",
	                                           "C25"}));
	// Deux faces confondues par empilement d'empreintes egales : 2 murs (C17), 2 (C19), 6 pieces des porches (C16),
	// 8 pieces de frise (C22), le mur plein (C24).
	EXPECT_EQ(r.duplicates.count("C16") ? r.duplicates.at("C16") : 0u, 12u);
	EXPECT_EQ(r.duplicates.count("C17") ? r.duplicates.at("C17") : 0u, 4u);
	EXPECT_EQ(r.duplicates.count("C19") ? r.duplicates.at("C19") : 0u, 4u);
	EXPECT_EQ(r.duplicates.count("C22") ? r.duplicates.at("C22") : 0u, 16u);
	EXPECT_EQ(r.duplicates.count("C24") ? r.duplicates.at("C24") : 0u, 2u);
	// Recouvrements partiels des bouts, des deux cotes de chaque raccord.
	EXPECT_TRUE(r.seen.count({kReturn, kWallArchitrave, 1}) != 0);
	EXPECT_TRUE(r.seen.count({kFriezeReturn, kFriezeWall, 1}) != 0);
	EXPECT_TRUE(r.seen.count({kThranosReturn, kThranosWall, 1}) != 0);
	EXPECT_TRUE(r.seen.count({kFriezeFacade, kFriezeReturn, 1}) != 0);
	EXPECT_TRUE(r.seen.count({kThranosFacade, kThranosReturn, 1}) != 0);
	// Recouvrements partiels comptes : bouts des assises contre les retours (C18), des flancs de frise et de thranos
	// (C20), des retours contre les facades (C21) ; 527 dans l'assemblage sans frise, 80 de plus.
	EXPECT_EQ(r.partials.count("C18") ? r.partials.at("C18") : 0u, 16u);
	EXPECT_EQ(r.partials.count("C20") ? r.partials.at("C20") : 0u, 32u);
	EXPECT_EQ(r.partials.count("C21") ? r.partials.at("C21") : 0u, 32u);
	// Murs eleves (PA-42) : bouts contre les trois assises des murs longs, 4 paires par jonction (C23) ; dessus des
	// murs a porte, prisme de profil a diagonale croisee avec celle de la boite (C24, 4 chacun) ; bouts des retours du
	// PI contre la face exterieure des murs extremes (C25). 112 de plus que la frise seule.
	EXPECT_EQ(r.partials.count("C23") ? r.partials.at("C23") : 0u, 72u);
	EXPECT_EQ(r.partials.count("C24") ? r.partials.at("C24") : 0u, 8u);
	EXPECT_EQ(r.partials.count("C25") ? r.partials.at("C25") : 0u, 32u);
	for (const int course : {kWallArchitrave, kFriezeWall, kThranosWall})
		EXPECT_EQ(r.seen.count({course, kRaisedWall, 0}) ? r.seen.at({course, kRaisedWall, 0}) : 0u, 24u) << course;
	for (const int wall : {kFirstDoorWall, kOtherDoorWall})
		EXPECT_EQ(r.seen.count({wall, kRaisedWall, 2}) ? r.seen.at({wall, kRaisedWall, 2}) : 0u, 4u) << wall;
	EXPECT_EQ(r.seen.count({kSolidWall, kRaisedWall, 2}) ? r.seen.at({kSolidWall, kRaisedWall, 2}) : 0u, 2u);
	EXPECT_EQ(r.seen.count({kReturn, kRaisedWall, 1}) ? r.seen.at({kReturn, kRaisedWall, 1}) : 0u, 12u);
	EXPECT_EQ(r.seen.count({kFriezeReturn, kRaisedWall, 1}) ? r.seen.at({kFriezeReturn, kRaisedWall, 1}) : 0u, 8u);
	EXPECT_EQ(r.seen.count({kThranosReturn, kRaisedWall, 1}) ? r.seen.at({kThranosReturn, kRaisedWall, 1}) : 0u, 12u);
	EXPECT_EQ(r.selfIntersections, 719u);
	// Sommets : les quatre coins hauts des murs extremes eleves, sur le coin du thranos des flancs (C23).
	EXPECT_EQ(r.c23Vertices, 4u);
	EXPECT_EQ(r.nonManifoldVertices, 4u);
	// Aretes : 12 du plan et des porches ; par empilement, les 4 cotes et la diagonale du plan commun (portee par les
	// deux faces confondues de chaque boite) ; une verticale par retour de frise et de thranos ; C24 : les 4 cotes du
	// dessus de chaque mur transversal, et la diagonale du seul mur plein. C23 et C25 n'en ajoutent aucune : leurs
	// aretes de contact n'ont pas les memes extremites.
	EXPECT_EQ(r.c17Edges, 10u);
	EXPECT_EQ(r.c19Edges, 10u);
	EXPECT_EQ(r.c16Edges, 30u);
	EXPECT_EQ(r.c22Edges, 40u);
	EXPECT_EQ(r.c21Edges, 8u);
	EXPECT_EQ(r.diagonalEdges, 18u);
	EXPECT_EQ(r.c24Edges, 13u);
	EXPECT_EQ(r.c24Diagonals, 1u);
	EXPECT_EQ(r.nonManifoldEdges, 123u);
	EXPECT_EQ(r.nonManifoldEdges, r.cornerEdges + r.returnOuterEdges + r.returnBackEdges + r.c16Edges + r.c17Edges +
	                                  r.c19Edges + r.c21Edges + r.c22Edges + r.c24Edges);
	std::printf("Frise : %u faces, %zu aretes non manifold (%zu coins, %zu angles du PI, %zu bouts de retour, C16 %zu, "
	            "C17 %zu, C19 %zu, C21 %zu, C22 %zu, dont %zu diagonales, C24 %zu, dont %zu diagonales), %zu sommets "
	            "non manifold\n",
	            a.mesh.GetNFaces(), r.nonManifoldEdges, r.cornerEdges, r.returnOuterEdges, r.returnBackEdges, r.c16Edges,
	            r.c17Edges, r.c19Edges, r.c21Edges, r.c22Edges, r.diagonalEdges, r.c24Edges, r.c24Diagonals,
	            r.nonManifoldVertices);
	for (const auto &[name, n] : r.duplicates)
		std::printf("  faces confondues %s : %zu\n", name.c_str(), n);
	std::map<std::string, std::size_t> overlaps;
	for (const auto &[key, n] : r.seen)
		overlaps[ListedContacts().at(key)] += n;
	for (const auto &[name, n] : overlaps)
		std::printf("  recouvrements %s : %zu\n", name.c_str(), n);
}

// Gardes de la disposition, chacune eprouvee sur un cas qui la viole, puis a egalite et du cote de l'acceptation
// (valeurs dyadiques).
TEST(TEST_cgarchi_classical_cella_frieze, the_layout_refuses_a_frieze_that_cannot_rest_on_the_porches_and_the_walls)
{
	EXPECT_EQ(RefusalOf(Frieze()), "");
	const double nan = std::numeric_limits<double>::quiet_NaN();
	const double inf = std::numeric_limits<double>::infinity();
	const char *const kNotLength = "n'est pas une longueur finie > 0";
	const char *const kOutOfRange = "est hors de la plage des longueurs representables en float";
	const char *const kAbove = "ailleurs qu'au dessus de l'architrave des porches";
	ExpectRefusals({
		{"R1", "wallArchitraveHeight", [nan](CellaFriezeSettings &s) { s.wallArchitraveHeight = nan; }, kNotLength},
		{"R2", "friezeHeight", [](CellaFriezeSettings &s) { s.friezeHeight = 0.0; }, kNotLength},
		{"R3", "thranosHeight", [inf](CellaFriezeSettings &s) { s.thranosHeight = inf; }, kNotLength},
		{"R4", "wallArchitraveHeight", [](CellaFriezeSettings &s) { s.wallArchitraveHeight = 1e-39; }, kOutOfRange},
		{"R5", "friezeHeight", [](CellaFriezeSettings &s) { s.friezeHeight = 1e31; }, kOutOfRange},
		{"R6", "thranosHeight", [](CellaFriezeSettings &s) { s.thranosHeight = 1e-39; }, kOutOfRange},
		{"R7", "thranosHeight", [](CellaFriezeSettings &s) { s.thranosHeight = -0.375; }, kNotLength},
		// Dessus de l'assise : un ulp float (2^-20 a 10,75) au-dessus ou au-dessous, ou une autre hauteur.
		{"R8", "wallArchitraveHeight", [](CellaFriezeSettings &s) { s.wallArchitraveHeight = 1.25 + std::ldexp(1.0, -20); }, kAbove},
		{"R9", "wallArchitraveHeight", [](CellaFriezeSettings &s) { s.wallArchitraveHeight = 1.25 - std::ldexp(1.0, -20); }, kAbove},
		{"R10", "wallArchitraveHeight", [](CellaFriezeSettings &s) { s.wallArchitraveHeight = 1.0; }, kAbove},
	});
	// Acceptations : moins d'un demi-ulp float au-dessus et au-dessous ; bornes de CG-1 atteintes. L'acceptation aux
	// bornes ne construit pas les pieces : la finitude des cotes en float y est assuree par le static_assert de
	// l'en-tete, non par ce test.
	CellaFriezeSettings below = Frieze();
	below.wallArchitraveHeight = 1.25 - std::ldexp(1.0, -22);
	EXPECT_EQ(RefusalOf(below), "");
	CellaFriezeSettings thin = Frieze();
	thin.friezeHeight = static_cast<double>(std::numeric_limits<float>::min());
	thin.thranosHeight = static_cast<double>(std::numeric_limits<float>::min());
	EXPECT_EQ(RefusalOf(thin), "");
	CellaFriezeSettings tall = Frieze();
	tall.friezeHeight = kKrepisMaxLength;
	tall.thranosHeight = kKrepisMaxLength;
	EXPECT_EQ(RefusalOf(tall), "");
	// Dispositions vides, porches d'une autre disposition du plan.
	EXPECT_EQ(RefusalOf(Frieze(), CellaPlanLayout {}).rfind("Cella : disposition vide", 0), 0u);
	EXPECT_EQ(RefusalOf(Frieze(), Plan(), ProstylePorchesLayout {}).rfind("Cella : porches vides", 0), 0u);
	const char *const kOther = "Cella : porches prostyles d'une autre disposition";
	const std::vector<std::pair<const char *, std::function<void(ProstylePorchesLayout &)>>> others = {
		{"front.returnEnd", [](ProstylePorchesLayout &p) { p.front.returnEnd = -20.5; }},
		{"back.returnEnd", [](ProstylePorchesLayout &p) { p.back.returnEnd = 20.0; }},
		{"returnInner", [](ProstylePorchesLayout &p) { p.returnInner = 8.0; }},
		{"returnOuter", [](ProstylePorchesLayout &p) { p.returnOuter = 9.25; }},
		// Pied de l'architrave a un ulp float (2^-20 a 9,5) du dessus des murs.
		{"foot", [](ProstylePorchesLayout &p) { p.foot = 9.5 + std::ldexp(1.0, -20); }},
		// Dos des poutres de facade sur les faces des antes (-22,5 et 22).
		{"front.inner", [](ProstylePorchesLayout &p) { p.front.inner = -22.5; }},
		{"back.inner", [](ProstylePorchesLayout &p) { p.back.inner = 22.0; }},
		// Une colonne au-dessus du sol (1,25).
		{"columns[7].z", [](ProstylePorchesLayout &p) { p.columns[7].z = 1.5; }},
	};
	for (const auto &[name, edit] : others)
	{
		ProstylePorchesLayout p = Porches();
		edit(p);
		EXPECT_EQ(RefusalOf(Frieze(), Plan(), p).rfind(kOther, 0), 0u) << name;
	}
	CellaPlanSettings bare = PorchPlan();
	bare.antae.reset();
	EXPECT_EQ(RefusalOf(Frieze(), LayoutGreekCellaPlan(bare, LayoutKrepis(Stylobate())), Porches()).rfind(kOther, 0), 0u);
	// Pied de l'architrave a moins d'un demi-ulp float du dessus des murs : accepte.
	ProstylePorchesLayout close = Porches();
	close.foot = 9.5 + std::ldexp(1.0, -23);
	EXPECT_EQ(RefusalOf(Frieze(), Plan(), close), "");
	// Scenarios de la revue : antes plus longues (faces a -24 et 23,5, au-dela des dos des poutres) ; dessus des murs
	// releve a 9,75 avec une assise de 1, qui atteint 10,75 mais que l'architrave des porches (pied 9,5) ne touche pas.
	CellaPlanSettings longAntae = PorchPlan();
	longAntae.antae->headLength = 3.0;
	EXPECT_EQ(RefusalOf(Frieze(), LayoutGreekCellaPlan(longAntae, LayoutKrepis(Stylobate())), Porches()).rfind(kOther, 0), 0u);
	CellaPlanSettings higher = PorchPlan();
	higher.wallTop = 9.25;
	CellaFriezeSettings shorter = Frieze();
	shorter.wallArchitraveHeight = 1.0;
	EXPECT_EQ(RefusalOf(shorter, LayoutGreekCellaPlan(higher, LayoutKrepis(Stylobate())), Porches()).rfind(kOther, 0), 0u);
	// Deux violations (hauteur NaN, porches d'une autre disposition) : le refus est celui du premier controle.
	ProstylePorchesLayout other = Porches();
	other.returnInner = 8.0;
	CellaFriezeSettings bad = Frieze();
	bad.wallArchitraveHeight = nan;
	EXPECT_EQ(RefusalOf(bad, Plan(), other).rfind(kOther, 0), 0u) << RefusalOf(bad, Plan(), other);
}
