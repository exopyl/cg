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
#include <cgarchi/classical_greek_naos_colonnade.h>
#include <cgarchi/classical_greek_prostyle_porches.h>
#include <cgarchi/classical_krepis.h>
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/mesh_validation.h"

// ===========================================================================
//  Cella generalisee : colonnade interieure du naos (registre CG-18, PA-35,
//  PA-36, PA-39, PA-41)
// ===========================================================================
//
// Donnees synthetiques, celles du test de la frise de la cella, toutes
// dyadiques : naos de Y = -19 (nu arriere du mur avant, perce d'une porte de
// demi-baie 2 sous un linteau a 8,75) a 6 (nu avant du mur plein), nus
// interieurs des murs longs a X = +-8, sol 1,25, dessus des murs 9,5.
// Colonnade : axes des flancs a X = +-5 (ecart 10) ; cinq colonnes par flanc,
// premier axe a 2 du mur avant, intervalles de 4 puis 5 (Y = -17, -13, -9, -5,
// 0) ; trois colonnes au fond, intervalles du milieu de 2, bouts de 3 (X = -2,
// 0, 2). Colonnes inferieures lisses de 3,5 (diametres 1 et 0,75, abaque de
// demi-cote 0,625), architrave intermediaire de 0,75 de haut et de large
// (4,75 a 5,5), colonnes superieures de 2,75 (diametres 0,6875 et 0,5, abaque
// de demi-cote 0,5), architrave superieure de 0,5 de haut et de large (8,25 a
// 8,75), thranos de 0,25 (dessus 9). Toute la colonnade est sous le dessus
// des murs : les bouts avant des trois PI touchent le mur avant (C31).
// Variante relevee (colonnes inferieures de 5) : architrave intermediaire de
// 6,25 a 7, architrave superieure de 9,75 a 10,25, thranos jusqu'a 10,5 ; au-
// dessus du dessus des murs, les bouts avant des deux PI superieurs touchent le
// mur avant eleve par la frise (C32).
// Les valeurs attendues sont ecrites a la main depuis les reglages, jamais
// recalculees par une expression du test.

using namespace cgarchi::classical;

namespace {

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

// Colonne lisse, celle du test de la frise, de hauteur donnee.
GreekDoricColumnSettings Column (double lowerDiameter, double upperDiameter, double height)
{
	GreekDoricColumnSettings s;
	s.height = height;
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
	s.front = {Column(1.0, 0.75, 8.25), 6, 3.0, 3.5, 1.25};
	s.back = {Column(0.875, 0.625, 8.25), 4, 4.0, 4.5, 1.5};
	s.architraveHeight = 1.25;
	s.architraveDepth = 1.0;
	return s;
}

CellaFriezeSettings Frieze ()
{
	CellaFriezeSettings s;
	s.wallArchitraveHeight = 1.25;
	s.friezeHeight = 1.0;
	s.thranosHeight = 0.375;
	return s;
}

NaosColonnadeSettings Colonnade ()
{
	NaosColonnadeSettings s;
	s.flank = {5, 2.0, 4.0, 5.0};
	s.back = {3, 2.0};
	s.axisSpan = 10.0;
	s.lowerColumn = Column(1.0, 0.75, 3.5);
	s.upperColumn = Column(0.6875, 0.5, 2.75);
	s.lowerArchitraveHeight = 0.75;
	s.lowerArchitraveSoffit = 0.75;
	s.upperArchitraveHeight = 0.5;
	s.upperArchitraveSoffit = 0.5;
	s.thranosHeight = 0.25;
	return s;
}

// Flancs de deux colonnes, fond d'une colonne a 2,25 du nu arriere du mur avant (Y = -16,75).
void ShortFlanks (NaosColonnadeSettings &s)
{
	s.flank.columnCount = 2;
	s.flank.firstAxis = 0.75;
	s.flank.backSpacing = 1.5;
	s.back.columnCount = 1;
}

std::string RefusalOf (const NaosColonnadeSettings &s, const CellaPlanLayout &plan = Plan())
{
	try
	{
		LayoutGreekNaosColonnade(s, plan);
	}
	catch (const std::invalid_argument &e)
	{
		return e.what();
	}
	return std::string();
}

using Point = std::array<float, 3>;

std::set<Point> VertexSetOf (const Mesh &m)
{
	std::set<Point> vertices;
	for (unsigned v = 0; v < m.GetNVertices(); ++v)
	{
		float q[3];
		m.GetVertex(v, q);
		vertices.insert({q[0], q[1], q[2]});
	}
	return vertices;
}

// Huit sommets d'un prisme droit d'un quadrilatere de valeurs ecrites (dyadiques : exactes en float).
std::set<Point> CornersOf (const std::vector<std::array<double, 2>> &outline, double z0, double z1)
{
	std::set<Point> corners;
	for (const auto &[x, y] : outline)
		for (const double z : {z0, z1})
			corners.insert({static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)});
	return corners;
}

// Etiquette d'une face pour le classement des contacts : la colonnade, et les seules pieces du reste qu'elle touche.
enum Tag : int
{
	kBase = 0,       // stylobate, degre inferieur, murs, antes, porches et leurs colonnes, frise
	kTopStep = 1,    // degre superieur : sol du naos
	kFrontWall = 2,  // mur avant du naos (premier mur transversal)
	kRaisedFrontWall = 3,   // mur avant eleve par la frise (premier mur eleve)
	kLowerColumn = 10,
	kUpperColumn = 11,
	kLowerArchitrave = 20,
	kUpperArchitrave = 21,
	kThranos = 22,
};

int TagOf (const NaosColonnadePiece &p)
{
	switch (p.element)
	{
	case NaosColonnadeElement::LowerArchitrave: return kLowerArchitrave;
	case NaosColonnadeElement::UpperArchitrave: return kUpperArchitrave;
	case NaosColonnadeElement::Thranos: return kThranos;
	}
	return -1;
}

struct Assembly
{
	Mesh mesh;
	std::vector<int> owner;   // etiquette de chaque face
};

// Stylobate, pieces du plan, des porches, leurs colonnes, frise, puis, si `colonnade`, ses pieces et les colonnes
// de `settings` posees comme dans le temple ; concatenes sans soudure.
Assembly AssemblyOf (const NaosColonnadeLayout *colonnade, const NaosColonnadeSettings &settings = Colonnade())
{
	const CellaPlanLayout plan = Plan();
	const ProstylePorchesSettings porchSettings = PorchSettings();
	const ProstylePorchesLayout porches = LayoutGreekProstylePorches(porchSettings, plan);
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
	append(*BuildKrepisMesh(Stylobate()), kBase, 0.0, 0.0, 0.0);
	for (const CellaPlanPiece &p : BuildGreekCellaPlanPieces(plan))
	{
		int tag = kBase;
		if (p.element == CellaPlanElement::Step && p.index == 1)
			tag = kTopStep;
		else if (p.element == CellaPlanElement::CrossWall && p.index == 0)
			tag = kFrontWall;
		append(*p.mesh, tag, 0.0, 0.0, 0.0);
	}
	for (const ProstylePorchPiece &p : BuildGreekProstylePorchPieces(porches))
		append(*p.mesh, kBase, 0.0, 0.0, 0.0);
	const std::unique_ptr<Mesh> front = BuildGreekDoricColumnMesh(porchSettings.front.column);
	const std::unique_ptr<Mesh> back = BuildGreekDoricColumnMesh(porchSettings.back.column);
	for (const ProstylePorchColumn &c : porches.columns)
		append(c.side == PeristyleSide::Front ? *front : *back, kBase, c.x, c.y, c.z);
	for (const CellaFriezePiece &p : BuildGreekCellaFriezePieces(LayoutGreekCellaFrieze(Frieze(), plan, porches)))
	{
		const bool raisedFront = p.course == CellaFriezeCourse::RaisedWall && p.index == 0;
		append(*p.mesh, raisedFront ? kRaisedFrontWall : kBase, 0.0, 0.0, 0.0);
	}
	if (colonnade)
	{
		for (const NaosColonnadePiece &p : BuildGreekNaosColonnadePieces(*colonnade))
			append(*p.mesh, TagOf(p), 0.0, 0.0, 0.0);
		const std::unique_ptr<Mesh> lower = BuildGreekDoricColumnMesh(settings.lowerColumn);
		const std::unique_ptr<Mesh> upper = BuildGreekDoricColumnMesh(settings.upperColumn);
		for (const NaosColonnadeColumn &c : colonnade->columns)
		{
			const bool isLower = c.storey == NaosColonnadeStorey::Lower;
			append(isLower ? *lower : *upper, isLower ? kLowerColumn : kUpperColumn, c.x, c.y, c.z);
		}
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

// Section d'un PI, valeurs ecrites : faces cote nef (X = +-xn) et cote mur (+-xb), cote fond (Y = yn, yb).
struct PiSection
{
	float xn, xb, yn, yb;
};

constexpr PiSection kLowerSection {4.625f, 5.375f, -0.375f, 0.375f};
constexpr PiSection kUpperSection {4.75f, 5.25f, -0.25f, 0.25f};   // architrave superieure et thranos

// Sommet sur une arete verticale d'onglet de la section : (+-xn, yn) ou (+-xb, yb).
bool OnMitreLine (const PiSection &s, const float p[3])
{
	const float x = std::abs(p[0]);
	return (x == s.xn && p[1] == s.yn) || (x == s.xb && p[1] == s.yb);
}

// Face dans un plan d'onglet de la section : ses trois sommets sur les aretes d'onglet d'un meme angle.
bool OnMitre (const Mesh &m, unsigned f, const PiSection &s)
{
	float p[3];
	m.GetVertex(static_cast<unsigned>(m.GetFaceVertex(f, 0)), p);
	const bool negative = p[0] < 0.0f;
	for (unsigned j = 0; j < 3; ++j)
	{
		m.GetVertex(static_cast<unsigned>(m.GetFaceVertex(f, j)), p);
		if (!OnMitreLine(s, p) || (p[0] < 0.0f) != negative)
			return false;
	}
	return true;
}

const PiSection *SectionOf (int tag)
{
	return tag == kLowerArchitrave ? &kLowerSection : (tag == kUpperArchitrave || tag == kThranos) ? &kUpperSection : nullptr;
}

constexpr int kMitrePlane = 3;   // axe de cle des faces d'onglet (plan vertical a 45 degres)

using ContactKey = std::tuple<int, int, int>;   // etiquettes croissantes, axe du plan commun

// Liste fermee du registre, contacts de la colonnade (CG-18).
std::map<ContactKey, const char *> ListedContacts ()
{
	return {
		{{kTopStep, kLowerColumn, 2}, "C26"},
		{{kLowerColumn, kLowerArchitrave, 2}, "C27"},
		{{kUpperColumn, kUpperArchitrave, 2}, "C27"},
		{{kUpperColumn, kLowerArchitrave, 2}, "C28"},
		{{kUpperArchitrave, kThranos, 2}, "C29"},
		{{kLowerArchitrave, kLowerArchitrave, kMitrePlane}, "C30"},
		{{kUpperArchitrave, kUpperArchitrave, kMitrePlane}, "C30"},
		{{kThranos, kThranos, kMitrePlane}, "C30"},
		{{kFrontWall, kLowerArchitrave, 1}, "C31"},
		{{kFrontWall, kUpperArchitrave, 1}, "C31"},
		{{kFrontWall, kThranos, 1}, "C31"},
		{{kRaisedFrontWall, kLowerArchitrave, 1}, "C32"},
		{{kRaisedFrontWall, kUpperArchitrave, 1}, "C32"},
		{{kRaisedFrontWall, kThranos, 1}, "C32"},
	};
}

using Edge = std::pair<Point, Point>;   // extremites dans l'ordre lexicographique

Edge EdgeOf (const Mesh &m, const MeshDefectRecord &rec)
{
	float p[3], q[3];
	m.GetVertex(rec.vertices[0], p);
	m.GetVertex(rec.vertices[1], q);
	const Point a {p[0], p[1], p[2]}, b {q[0], q[1], q[2]};
	return a < b ? Edge {a, b} : Edge {b, a};
}

// Cotes des assises de la colonnade, valeurs ecrites : architrave intermediaire, superieure, thranos.
struct Levels
{
	float lowerFoot, lowerTop, upperFoot, upperTop, top;
};

constexpr Levels kLevels {4.75f, 5.5f, 8.25f, 8.75f, 9.0f};
constexpr Levels kRaisedLevels {6.25f, 7.0f, 9.75f, 10.25f, 10.5f};

// Coins, en plan, des trois prismes de l'architrave superieure (et du thranos) : Left, Right, Back.
const std::vector<std::vector<std::array<float, 2>>> &UpperFootprints ()
{
	static const std::vector<std::vector<std::array<float, 2>>> prints = {
		{{-4.75f, -19.0f}, {-4.75f, -0.25f}, {-5.25f, 0.25f}, {-5.25f, -19.0f}},
		{{4.75f, -19.0f}, {5.25f, -19.0f}, {5.25f, 0.25f}, {4.75f, -0.25f}},
		{{-4.75f, -0.25f}, {4.75f, -0.25f}, {5.25f, 0.25f}, {-5.25f, 0.25f}}};
	return prints;
}

bool IsCorner (const std::vector<std::array<float, 2>> &print, const Point &p)
{
	for (const auto &[x, y] : print)
		if (p[0] == x && p[1] == y)
			return true;
	return false;
}

struct ContactReport
{
	std::map<ContactKey, std::size_t> seen;
	std::map<std::string, std::size_t> duplicates;   // DuplicateFace par contact nomme
	std::map<std::string, std::size_t> partials;     // SelfIntersection (recouvrement coplanaire) par contact nomme
	std::size_t baseDuplicates = 0, basePartials = 0;   // entre pieces du reste, classees par le test de la frise
	std::size_t selfIntersections = 0, duplicateFaces = 0;
	std::size_t outside = 0;
	std::size_t nonManifoldEdges = 0, nonManifoldVertices = 0;
	std::size_t baseEdges = 0;                      // aretes non manifold du reste (CG-8, CG-13, CG-16)
	std::size_t c29Edges = 0, c30Edges = 0, c29Diagonals = 0;
	std::set<Edge> edges;                           // toutes les aretes non manifold
};

// Classe chaque recouvrement par paire d'etiquettes et axe (plan d'onglet pour deux faces d'onglet d'une meme assise) ;
// chaque arete non manifold par sa position, en valeurs ecrites :
//   - du reste : presente dans l'assemblage sans colonnade (`baseEdges`) ;
//   - C30 : ses deux extremites sur les aretes verticales d'onglet d'un meme angle, aux cotes de l'assise
//     (`levels` : pied et dessus de l'architrave intermediaire ; pied et dessus de l'architrave superieure et dessus
//     du thranos) ;
//   - C29 : au dessus de l'architrave superieure, ses deux extremites aux coins d'un meme prisme de cette architrave
//     (cote ou diagonale du plan commun).
ContactReport ClassifyContacts (const Assembly &a, const std::set<Edge> &baseEdges, const Levels &levels = kLevels)
{
	MeshValidationOptions options;
	options.maxRecordsPerKind = a.mesh.GetNFaces();
	const MeshValidationReport r = ValidateMesh(a.mesh, options);
	EXPECT_TRUE(r.selfIntersectionChecked);
	EXPECT_FALSE(r.selfIntersectionTruncated);
	const std::map<ContactKey, const char *> listed = ListedContacts();
	ContactReport c;
	for (const MeshDefectRecord &rec : r.records)
	{
		if (rec.kind == MeshDefect::NonManifoldEdge)
		{
			++c.nonManifoldEdges;
			if (rec.vertices.size() != 2)
				continue;
			const Edge e = EdgeOf(a.mesh, rec);
			c.edges.insert(e);
			const float p[3] = {e.first[0], e.first[1], e.first[2]};
			const float q[3] = {e.second[0], e.second[1], e.second[2]};
			const auto lowerLevel = [&](float z) { return z == levels.lowerFoot || z == levels.lowerTop; };
			const auto upperLevel = [&](float z) { return z == levels.upperFoot || z == levels.upperTop || z == levels.top; };
			const bool lowerZ = lowerLevel(p[2]) && lowerLevel(q[2]);
			const bool upperZ = upperLevel(p[2]) && upperLevel(q[2]);
			const bool sameAngle = (p[0] < 0.0f) == (q[0] < 0.0f);
			if (baseEdges.count(e))
				++c.baseEdges;
			else if (sameAngle && ((lowerZ && OnMitreLine(kLowerSection, p) && OnMitreLine(kLowerSection, q)) ||
			                       (upperZ && OnMitreLine(kUpperSection, p) && OnMitreLine(kUpperSection, q))))
				++c.c30Edges;
			else if (p[2] == levels.upperTop && q[2] == levels.upperTop)
			{
				for (const auto &print : UpperFootprints())
					if (IsCorner(print, e.first) && IsCorner(print, e.second))
					{
						++c.c29Edges;
						if (p[0] != q[0] && p[1] != q[1] && std::abs(p[0]) != std::abs(q[0]))
							++c.c29Diagonals;
						break;
					}
			}
			continue;
		}
		if (rec.kind == MeshDefect::NonManifoldVertex)
		{
			++c.nonManifoldVertices;
			continue;
		}
		if (rec.kind != MeshDefect::SelfIntersection && rec.kind != MeshDefect::DuplicateFace)
			continue;
		const bool duplicate = rec.kind == MeshDefect::DuplicateFace;
		int x = a.owner[rec.faces[0]], y = a.owner[rec.faces[1]];
		if (x < kLowerColumn && y < kLowerColumn)
		{
			++(duplicate ? c.baseDuplicates : c.basePartials);
			continue;
		}
		if (x > y)
			std::swap(x, y);
		int axis = CoplanarAxis(a.mesh, rec.faces[0], rec.faces[1]);
		const PiSection *section = SectionOf(x);
		if (x == y && section && OnMitre(a.mesh, rec.faces[0], *section) && OnMitre(a.mesh, rec.faces[1], *section))
			axis = kMitrePlane;
		const ContactKey key {x, y, axis};
		const auto named = listed.find(key);
		if (named != listed.end())
		{
			++c.seen[key];
			++(duplicate ? c.duplicates[named->second] : c.partials[named->second]);
		}
		else
		{
			++c.outside;
			ADD_FAILURE() << "recouvrement hors liste : etiquettes " << x << " et " << y << ", axe " << axis;
		}
	}
	EXPECT_EQ(r.Count(MeshDefect::BoundaryEdge), 0u);
	c.selfIntersections = r.Count(MeshDefect::SelfIntersection);
	c.duplicateFaces = r.Count(MeshDefect::DuplicateFace);
	for (std::size_t kind = 0; kind < kMeshDefectCount; ++kind)
		if (r.counts[kind] != 0)
			std::printf("  %s : %zu\n", MeshDefectName(static_cast<MeshDefect>(kind)), r.counts[kind]);
	return c;
}

std::size_t CountOf (const std::map<std::string, std::size_t> &counts, const char *name)
{
	const auto found = counts.find(name);
	return found == counts.end() ? 0u : found->second;
}

struct Refusal
{
	const char *id;
	const char *field;
	std::function<void(NaosColonnadeSettings &)> edit;
	const char *rule = nullptr;   // regle attendue dans le message
};

void ExpectRefusals (const std::vector<Refusal> &refusals)
{
	for (const Refusal &r : refusals)
	{
		SCOPED_TRACE(r.id);
		NaosColonnadeSettings s = Colonnade();
		r.edit(s);
		const std::string what = RefusalOf(s);
		EXPECT_EQ(what.rfind("Interieur : 'naosColonnade.", 0), 0u) << what;
		EXPECT_NE(what.find(std::string("'naosColonnade.") + r.field + "' "), std::string::npos) << r.field << " : " << what;
		if (r.rule)
			EXPECT_NE(what.find(r.rule), std::string::npos) << r.rule << " : " << what;
	}
}

struct Acceptance
{
	const char *id;
	std::function<void(NaosColonnadeSettings &)> edit;
};

void ExpectAcceptances (const std::vector<Acceptance> &acceptances)
{
	for (const Acceptance &r : acceptances)
	{
		NaosColonnadeSettings s = Colonnade();
		r.edit(s);
		EXPECT_EQ(RefusalOf(s), "") << r.id;
		if (RefusalOf(s).empty())
			EXPECT_NO_THROW(BuildGreekNaosColonnadePieces(LayoutGreekNaosColonnade(s, Plan()))) << r.id;
	}
}

const double kStep20 = std::ldexp(1.0, -20);

} // namespace

// CG-18, PA-35, PA-36, PA-41 : axes, cotes et placements ; valeurs ecrites, exactes (sommes de dyadiques).
TEST(TEST_cgarchi_classical_naos_colonnade, the_colonnade_is_laid_out_in_the_naos)
{
	const NaosColonnadeLayout l = LayoutGreekNaosColonnade(Colonnade(), Plan());
	EXPECT_EQ(l.naos.inner, 8.0);
	EXPECT_EQ(l.naos.front, -19.0);
	EXPECT_EQ(l.naos.back, 6.0);
	EXPECT_EQ(l.axisX, 5.0);
	EXPECT_EQ(l.flankAxes, (std::vector<double> {-17.0, -13.0, -9.0, -5.0, 0.0}));
	EXPECT_EQ(l.backAxes, (std::vector<double> {-2.0, 0.0, 2.0}));
	EXPECT_EQ(l.backEndSpacing, 3.0);
	EXPECT_EQ(l.lowerFoot, 1.25);
	EXPECT_EQ(l.lowerArchitraveFoot, 4.75);
	EXPECT_EQ(l.upperFoot, 5.5);
	EXPECT_EQ(l.upperArchitraveFoot, 8.25);
	EXPECT_EQ(l.upperArchitraveTop, 8.75);
	EXPECT_EQ(l.top, 9.0);
	EXPECT_TRUE(l.thranos);
	EXPECT_EQ(l.lowerHalfSoffit, 0.375);
	EXPECT_EQ(l.upperHalfSoffit, 0.25);
	EXPECT_EQ(l.lowerExtents.foot, 0.5);
	EXPECT_EQ(l.lowerExtents.overall, 0.625);
	EXPECT_EQ(l.upperExtents.foot, 0.34375);
	EXPECT_EQ(l.upperExtents.overall, 0.5);
	// Placements : deux etages, chacun Left (avant -> arriere), Back (X croissant), Right ; 2 (2 x 5 + 3) = 26.
	using S = NaosColonnadeStorey;
	using P = PeristyleSide;
	std::vector<NaosColonnadeColumn> expected;
	for (const auto &[storey, z] : {std::pair<S, double> {S::Lower, 1.25}, std::pair<S, double> {S::Upper, 5.5}})
	{
		const double ys[] = {-17.0, -13.0, -9.0, -5.0, 0.0};
		for (int k = 0; k < 5; ++k)
			expected.push_back({storey, P::Left, k, -5.0, ys[k], z});
		const double xs[] = {-2.0, 0.0, 2.0};
		for (int j = 0; j < 3; ++j)
			expected.push_back({storey, P::Back, j, xs[j], 0.0, z});
		for (int k = 0; k < 5; ++k)
			expected.push_back({storey, P::Right, k, 5.0, ys[k], z});
	}
	ASSERT_EQ(l.columns.size(), expected.size());
	for (std::size_t i = 0; i < expected.size(); ++i)
	{
		const NaosColonnadeColumn &c = l.columns[i], &e = expected[i];
		EXPECT_EQ(c.storey, e.storey) << "colonne " << i;
		EXPECT_EQ(c.side, e.side) << "colonne " << i;
		EXPECT_EQ(c.index, e.index) << "colonne " << i;
		EXPECT_EQ(c.x, e.x) << "colonne " << i;
		EXPECT_EQ(c.y, e.y) << "colonne " << i;
		EXPECT_EQ(c.z, e.z) << "colonne " << i;
	}
	// Sans thranos : le dessus est celui de l'architrave superieure.
	NaosColonnadeSettings bare = Colonnade();
	bare.thranosHeight.reset();
	const NaosColonnadeLayout b = LayoutGreekNaosColonnade(bare, Plan());
	EXPECT_FALSE(b.thranos);
	EXPECT_EQ(b.top, 8.75);
	// Une colonne de deux par flanc et une au fond : pas d'intervalle du milieu.
	NaosColonnadeSettings few = Colonnade();
	few.flank.columnCount = 2;
	few.back.columnCount = 1;
	const NaosColonnadeLayout f = LayoutGreekNaosColonnade(few, Plan());
	EXPECT_EQ(f.flankAxes, (std::vector<double> {-17.0, -12.0}));
	EXPECT_EQ(f.backAxes, (std::vector<double> {0.0}));
	EXPECT_EQ(f.backEndSpacing, 5.0);
	EXPECT_EQ(f.columns.size(), 10u);
	// Quatre colonnes au fond : rangee symetrique, sans colonne au milieu.
	NaosColonnadeSettings even = Colonnade();
	even.back = {4, 2.0};
	EXPECT_EQ(LayoutGreekNaosColonnade(even, Plan()).backAxes, (std::vector<double> {-3.0, -1.0, 1.0, 3.0}));
}

// Les pieds des architraves sont les cotes float des abaques : une hauteur de colonne qui n'est pas un float (3,5 +
// 2^-30) donne le meme pied que 3,5.
TEST(TEST_cgarchi_classical_naos_colonnade, the_architraves_rest_on_the_float_top_of_the_abaci)
{
	NaosColonnadeSettings s = Colonnade();
	s.lowerColumn.height = 3.5 + std::ldexp(1.0, -30);
	s.upperColumn.height = 2.75 + std::ldexp(1.0, -30);
	const NaosColonnadeLayout l = LayoutGreekNaosColonnade(s, Plan());
	EXPECT_EQ(l.lowerArchitraveFoot, 4.75);
	EXPECT_EQ(l.upperFoot, 5.5);
	EXPECT_EQ(l.upperArchitraveFoot, 8.25);
	EXPECT_EQ(l.top, 9.0);
}

// CG-18, PA-39 : neuf prismes en PI dans l'ordre, chacun ses huit sommets ecrits a la main ; six sans thranos.
TEST(TEST_cgarchi_classical_naos_colonnade, the_pieces_are_the_three_pi_courses_in_order)
{
	using E = NaosColonnadeElement;
	using P = PeristyleSide;
	struct Prism
	{
		E element;
		P side;
		std::vector<std::array<double, 2>> outline;
		double z0, z1;
	};
	// Section inferieure : X = +-4,625 et +-5,375, fond Y = -0,375 et 0,375 ; superieure : +-4,75, +-5,25, -0,25, 0,25.
	const auto course = [](E element, double xn, double xb, double yn, double yb, double z0, double z1) {
		return std::vector<Prism> {
			{element, P::Left, {{-xn, -19.0}, {-xn, yn}, {-xb, yb}, {-xb, -19.0}}, z0, z1},
			{element, P::Right, {{xn, -19.0}, {xb, -19.0}, {xb, yb}, {xn, yn}}, z0, z1},
			{element, P::Back, {{-xn, yn}, {xn, yn}, {xb, yb}, {-xb, yb}}, z0, z1}};
	};
	std::vector<Prism> expected = course(E::LowerArchitrave, 4.625, 5.375, -0.375, 0.375, 4.75, 5.5);
	for (const Prism &p : course(E::UpperArchitrave, 4.75, 5.25, -0.25, 0.25, 8.25, 8.75))
		expected.push_back(p);
	for (const Prism &p : course(E::Thranos, 4.75, 5.25, -0.25, 0.25, 8.75, 9.0))
		expected.push_back(p);

	const std::vector<NaosColonnadePiece> pieces = BuildGreekNaosColonnadePieces(LayoutGreekNaosColonnade(Colonnade(), Plan()));
	ASSERT_EQ(pieces.size(), 9u);
	unsigned vertices = 0, faces = 0;
	for (std::size_t k = 0; k < pieces.size(); ++k)
	{
		const Prism &e = expected[k];
		EXPECT_EQ(pieces[k].element, e.element) << "piece " << k;
		EXPECT_EQ(pieces[k].side, e.side) << "piece " << k;
		EXPECT_EQ(VertexSetOf(*pieces[k].mesh), CornersOf(e.outline, e.z0, e.z1)) << "piece " << k;
		// Orientation : chaque piece seule est un solide ferme, sans defaut, de volume signe positif.
		const MeshValidationReport v = ValidateMesh(*pieces[k].mesh);
		for (std::size_t kind = 0; kind < kMeshDefectCount; ++kind)
			EXPECT_EQ(v.counts[kind], 0u) << "piece " << k << ", " << MeshDefectName(static_cast<MeshDefect>(kind));
		EXPECT_GT(v.signedVolume, 0.0) << "piece " << k;
		vertices += pieces[k].mesh->GetNVertices();
		faces += pieces[k].mesh->GetNFaces();
	}
	EXPECT_EQ(vertices, 72u);
	EXPECT_EQ(faces, 108u);

	NaosColonnadeSettings bare = Colonnade();
	bare.thranosHeight.reset();
	const std::vector<NaosColonnadePiece> six = BuildGreekNaosColonnadePieces(LayoutGreekNaosColonnade(bare, Plan()));
	ASSERT_EQ(six.size(), 6u);
	for (std::size_t k = 0; k < six.size(); ++k)
	{
		EXPECT_EQ(six[k].element, expected[k].element) << "piece " << k;
		EXPECT_EQ(six[k].side, expected[k].side) << "piece " << k;
		EXPECT_EQ(VertexSetOf(*six[k].mesh), CornersOf(expected[k].outline, expected[k].z0, expected[k].z1)) << "piece " << k;
	}
	EXPECT_THROW(BuildGreekNaosColonnadePieces(NaosColonnadeLayout {}), std::invalid_argument);
}

// CG-18 : seuls recouvrements de la colonnade, la liste fermee C26 a C31, comptes par contact ; ceux du reste
// inchanges ; aretes non manifold toutes classees ; aucun sommet non manifold de la colonnade, aucune arete de bord.
// Les jonctions en T (abaques sous les architraves, pieds sur le sol et sur l'architrave intermediaire) n'ont pas
// d'arete soudee : ValidateMesh ne les signale que par leurs recouvrements.
TEST(TEST_cgarchi_classical_naos_colonnade, the_only_overlaps_of_the_colonnade_are_its_listed_contacts)
{
	const Assembly base = AssemblyOf(nullptr);
	const ContactReport b = ClassifyContacts(base, {});
	// Assemblage de la frise et des murs eleves (lots P7a et P8c) : 7 860 faces, 38 faces confondues, 719 recouvrements,
	// 123 aretes.
	EXPECT_EQ(base.mesh.GetNFaces(), 7860u);
	EXPECT_EQ(b.baseDuplicates, 38u);
	EXPECT_EQ(b.basePartials, 719u);
	EXPECT_EQ(b.nonManifoldEdges, 123u);

	const NaosColonnadeLayout layout = LayoutGreekNaosColonnade(Colonnade(), Plan());
	const Assembly a = AssemblyOf(&layout);
	const ContactReport r = ClassifyContacts(a, b.edges);
	EXPECT_EQ(a.mesh.GetNFaces(), 27104u);
	EXPECT_EQ(a.mesh.GetNVertices(), base.mesh.GetNVertices() + 9692u);
	EXPECT_EQ(r.outside, 0u);
	EXPECT_EQ(r.baseDuplicates, b.baseDuplicates);
	EXPECT_EQ(r.basePartials, b.basePartials);
	std::set<std::string> classes;
	for (const auto &[key, name] : ListedContacts())
		if (r.seen.count(key))
			classes.insert(name);
	EXPECT_EQ(classes, (std::set<std::string> {"C26", "C27", "C28", "C29", "C30", "C31"}));
	for (const ContactKey &key : {ContactKey {kLowerColumn, kLowerArchitrave, 2}, ContactKey {kUpperColumn, kUpperArchitrave, 2},
	                              ContactKey {kLowerArchitrave, kLowerArchitrave, kMitrePlane},
	                              ContactKey {kUpperArchitrave, kUpperArchitrave, kMitrePlane},
	                              ContactKey {kThranos, kThranos, kMitrePlane}, ContactKey {kFrontWall, kLowerArchitrave, 1},
	                              ContactKey {kFrontWall, kUpperArchitrave, 1}, ContactKey {kFrontWall, kThranos, 1}})
		EXPECT_NE(r.seen.count(key), 0u) << std::get<0>(key) << " " << std::get<1>(key) << " " << std::get<2>(key);
	// Faces confondues : deux par prisme du thranos sur l'architrave superieure (C29) ; aucune ailleurs.
	EXPECT_EQ(CountOf(r.duplicates, "C29"), 6u);
	EXPECT_EQ(r.duplicateFaces, b.duplicateFaces + 6u);
	// Recouvrements partiels comptes par contact : pieds inferieurs sur le sol (C26), abaques sous les deux architraves
	// (C27), pieds superieurs sur l'architrave intermediaire (C28), faces d'onglet a diagonales croisees, 4 par onglet
	// (C30), bouts avant contre le mur avant (C31 : 8 pour l'architrave intermediaire, 4 et 4 au-dessus) ; 1 141 de plus
	// que l'assemblage de la frise.
	EXPECT_EQ(CountOf(r.partials, "C26"), 218u);
	EXPECT_EQ(CountOf(r.partials, "C27"), 604u);
	EXPECT_EQ(CountOf(r.partials, "C28"), 279u);
	EXPECT_EQ(CountOf(r.partials, "C29"), 0u);
	EXPECT_EQ(CountOf(r.partials, "C30"), 24u);
	EXPECT_EQ(CountOf(r.partials, "C31"), 16u);
	EXPECT_EQ(r.seen.count({kFrontWall, kLowerArchitrave, 1}) ? r.seen.at({kFrontWall, kLowerArchitrave, 1}) : 0u, 8u);
	EXPECT_EQ(r.selfIntersections, b.selfIntersections + 1141u);
	// Sommets : les quatre du reste (coins hauts des murs extremes eleves, C23) ; aucun de la colonnade.
	EXPECT_EQ(b.nonManifoldVertices, 4u);
	EXPECT_EQ(r.nonManifoldVertices, 4u);
	// Aretes : celles du reste ; par onglet, les quatre cotes de la face d'onglet (diagonales croisees) ; par prisme
	// empile, les cotes et la diagonale du plan commun hors onglet.
	EXPECT_EQ(r.baseEdges, 123u);
	EXPECT_EQ(r.c30Edges, 22u);
	EXPECT_EQ(r.c29Edges, 11u);
	EXPECT_EQ(r.c29Diagonals, 3u);
	EXPECT_EQ(r.nonManifoldEdges, 156u);
	EXPECT_EQ(r.nonManifoldEdges, r.baseEdges + r.c29Edges + r.c30Edges);
	std::printf("Colonnade : %u sommets, %u faces, %zu aretes non manifold (reste %zu, C29 %zu dont %zu diagonales, C30 "
	            "%zu), %zu sommets non manifold\n",
	            a.mesh.GetNVertices(), a.mesh.GetNFaces(), r.nonManifoldEdges, r.baseEdges, r.c29Edges, r.c29Diagonals,
	            r.c30Edges, r.nonManifoldVertices);
	for (const auto &[name, n] : r.duplicates)
		std::printf("  faces confondues %s : %zu\n", name.c_str(), n);
	for (const auto &[name, n] : r.partials)
		std::printf("  recouvrements partiels %s : %zu\n", name.c_str(), n);
	for (const auto &[key, n] : r.seen)
		std::printf("  contact %d %d axe %d : %zu\n", std::get<0>(key), std::get<1>(key), std::get<2>(key), n);
}

// M1 (dette D-P8-21) : colonnade relevee de 1,5, l'etage superieur au-dessus du dessus des murs (9,5). Les bouts
// avant de l'architrave superieure et du thranos touchent le mur avant eleve (C32 : 6 et 4 recouvrements, cote
// et diagonales des faces croisees) ; celui de l'architrave intermediaire reste contre le mur avant perce (C31 : 4).
// Les autres contacts sont ceux du plan de base, translates ; aucune arete ni aucun sommet non manifold de C32 :
// les bouts des PI ne partagent aucun sommet avec le mur eleve.
TEST(TEST_cgarchi_classical_naos_colonnade, the_upper_storey_above_the_wall_top_meets_the_raised_front_wall)
{
	const Assembly base = AssemblyOf(nullptr);
	const ContactReport b = ClassifyContacts(base, {});
	NaosColonnadeSettings s = Colonnade();
	s.lowerColumn.height = 5.0;
	const NaosColonnadeLayout layout = LayoutGreekNaosColonnade(s, Plan());
	ASSERT_EQ(layout.lowerArchitraveFoot, 6.25);
	ASSERT_EQ(layout.upperFoot, 7.0);
	ASSERT_EQ(layout.upperArchitraveFoot, 9.75);
	ASSERT_EQ(layout.upperArchitraveTop, 10.25);
	ASSERT_EQ(layout.top, 10.5);
	ASSERT_EQ(Plan().wallTop, 9.5);

	const Assembly a = AssemblyOf(&layout, s);
	const ContactReport r = ClassifyContacts(a, b.edges, kRaisedLevels);
	EXPECT_EQ(a.mesh.GetNFaces(), 27104u);
	EXPECT_EQ(a.mesh.GetNVertices(), base.mesh.GetNVertices() + 9692u);
	EXPECT_EQ(r.outside, 0u);
	EXPECT_EQ(r.baseDuplicates, b.baseDuplicates);
	EXPECT_EQ(r.basePartials, b.basePartials);
	std::set<std::string> classes;
	for (const auto &[key, name] : ListedContacts())
		if (r.seen.count(key))
			classes.insert(name);
	EXPECT_EQ(classes, (std::set<std::string> {"C26", "C27", "C28", "C29", "C30", "C31", "C32"}));
	const auto seen = [&](int x, int y) {
		const ContactKey key {x, y, 1};
		return r.seen.count(key) ? r.seen.at(key) : 0u;
	};
	EXPECT_EQ(seen(kFrontWall, kLowerArchitrave), 4u);
	EXPECT_EQ(seen(kFrontWall, kUpperArchitrave), 0u);
	EXPECT_EQ(seen(kFrontWall, kThranos), 0u);
	EXPECT_EQ(seen(kRaisedFrontWall, kLowerArchitrave), 0u);
	EXPECT_EQ(seen(kRaisedFrontWall, kUpperArchitrave), 6u);
	EXPECT_EQ(seen(kRaisedFrontWall, kThranos), 4u);
	EXPECT_EQ(CountOf(r.partials, "C26"), 218u);
	EXPECT_EQ(CountOf(r.partials, "C27"), 604u);
	EXPECT_EQ(CountOf(r.partials, "C28"), 279u);
	EXPECT_EQ(CountOf(r.partials, "C29"), 0u);
	EXPECT_EQ(CountOf(r.partials, "C30"), 24u);
	EXPECT_EQ(CountOf(r.partials, "C31"), 4u);
	EXPECT_EQ(CountOf(r.partials, "C32"), 10u);
	EXPECT_EQ(CountOf(r.duplicates, "C29"), 6u);
	EXPECT_EQ(CountOf(r.duplicates, "C32"), 0u);
	EXPECT_EQ(r.duplicateFaces, b.duplicateFaces + 6u);
	EXPECT_EQ(r.selfIntersections, b.selfIntersections + 1139u);
	EXPECT_EQ(r.nonManifoldVertices, 4u);
	EXPECT_EQ(r.baseEdges, 123u);
	EXPECT_EQ(r.c30Edges, 22u);
	EXPECT_EQ(r.c29Edges, 11u);
	EXPECT_EQ(r.c29Diagonals, 3u);
	EXPECT_EQ(r.nonManifoldEdges, 156u);
	EXPECT_EQ(r.nonManifoldEdges, r.baseEdges + r.c29Edges + r.c30Edges);
	for (const auto &[name, n] : r.partials)
		std::printf("  recouvrements partiels %s : %zu\n", name.c_str(), n);
	for (const auto &[key, n] : r.seen)
		std::printf("  contact %d %d axe %d : %zu\n", std::get<0>(key), std::get<1>(key), std::get<2>(key), n);
}

// Gardes de la disposition, chacune eprouvee sur un cas qui la viole, puis a egalite et du cote de l'acceptation
// (valeurs dyadiques ; 2^-20 a la place d'un ulp double, assez grand pour rester visible aux cotes du plan d'essai).
TEST(TEST_cgarchi_classical_naos_colonnade, the_layout_refuses_a_colonnade_that_touches_a_wall_a_neighbour_or_leaves_its_architrave)
{
	EXPECT_EQ(RefusalOf(Colonnade()), "");
	const double nan = std::numeric_limits<double>::quiet_NaN();
	const double inf = std::numeric_limits<double>::infinity();
	const char *const kNotLength = "n'est pas une longueur finie > 0";
	const char *const kOutOfRange = "est hors de la plage des longueurs representables en float";
	const char *const kNeighbours = "met deux colonnes voisines au contact";
	const char *const kArchitrave = "au contact d'un mur long, du mur avant ou du mur arriere, ou au-dela de l'axe longitudinal";
	ExpectRefusals({
		// Forme.
		{"N1", "flank.columnCount", [](NaosColonnadeSettings &s) { s.flank.columnCount = 1; }, "moins de deux colonnes"},
		{"N2", "flank.columnCount", [](NaosColonnadeSettings &s) { s.flank.columnCount = 65; }, "plus de kNaosColonnadeMaxColumns"},
		{"N3", "back.columnCount", [](NaosColonnadeSettings &s) { s.back.columnCount = 0; }, "moins d'une colonne"},
		{"N4", "back.columnCount", [](NaosColonnadeSettings &s) { s.back.columnCount = 65; }, "plus de kNaosColonnadeMaxColumns"},
		// Longueurs.
		{"L1", "axisSpan", [nan](NaosColonnadeSettings &s) { s.axisSpan = nan; }, kNotLength},
		{"L2", "flank.firstAxis", [](NaosColonnadeSettings &s) { s.flank.firstAxis = 0.0; }, kNotLength},
		{"L3", "flank.meanSpacing", [inf](NaosColonnadeSettings &s) { s.flank.meanSpacing = inf; }, kNotLength},
		{"L4", "flank.backSpacing", [](NaosColonnadeSettings &s) { s.flank.backSpacing = -5.0; }, kNotLength},
		{"L5", "back.meanSpacing", [](NaosColonnadeSettings &s) { s.back.meanSpacing = 1e-39; }, kOutOfRange},
		{"L6", "lowerArchitraveHeight", [](NaosColonnadeSettings &s) { s.lowerArchitraveHeight = 1e31; }, kOutOfRange},
		{"L7", "lowerArchitraveSoffit", [nan](NaosColonnadeSettings &s) { s.lowerArchitraveSoffit = nan; }, kNotLength},
		{"L8", "upperArchitraveHeight", [](NaosColonnadeSettings &s) { s.upperArchitraveHeight = 0.0; }, kNotLength},
		{"L9", "upperArchitraveSoffit", [](NaosColonnadeSettings &s) { s.upperArchitraveSoffit = -0.5; }, kNotLength},
		{"L10", "thranosHeight", [nan](NaosColonnadeSettings &s) { s.thranosHeight = nan; }, kNotLength},
		{"L11", "thranosHeight", [](NaosColonnadeSettings &s) { s.thranosHeight = 1e-39; }, kOutOfRange},
		// Colonnes.
		{"K1", "lowerColumn", [nan](NaosColonnadeSettings &s) { s.lowerColumn.height = nan; }, "est refusee : "},
		{"K2", "upperColumn", [nan](NaosColonnadeSettings &s) { s.upperColumn.height = nan; }, "est refusee : "},
		// Fond qui ne ferme pas : intervalles du milieu egaux a l'ecart des flancs (bouts nuls), ou au-dela.
		{"F1", "back.meanSpacing", [](NaosColonnadeSettings &s) { s.back.meanSpacing = 5.0; }, "ne ferment pas le fond"},
		{"F2", "back.meanSpacing", [](NaosColonnadeSettings &s) { s.back.meanSpacing = 6.0; }, "ne ferment pas le fond"},
		// Colonnes contre les murs, a egalite (demi-cote 0,625) : flancs a 7,375 du milieu (nu 8), premiere colonne a
		// 0,625 du mur avant, rangee du fond a 5,375 (nu 6).
		{"W1", "axisSpan", [](NaosColonnadeSettings &s) { s.axisSpan = 14.75; }, "au contact d'un mur long"},
		{"W2", "flank.firstAxis", [](NaosColonnadeSettings &s) { s.flank.firstAxis = 0.625; }, "au contact du mur avant"},
		{"W3", "flank.backSpacing", [](NaosColonnadeSettings &s) { s.flank.backSpacing = 10.375; }, "au contact du mur arriere"},
		// Abaque superieur plus large que l'inferieur (demi-cote 0,75) : la garde lit le plus grand des deux etages.
		{"W4", "axisSpan", [](NaosColonnadeSettings &s) { s.upperColumn.abacusProjection = 0.5; s.axisSpan = 14.5; }, "au contact d'un mur long"},
		// Colonnes voisines a egalite : intervalles de 1,25 ; bouts du fond de 1,25 (ecart 6,5).
		{"V1", "flank.meanSpacing", [](NaosColonnadeSettings &s) { s.flank.meanSpacing = 1.25; }, kNeighbours},
		{"V2", "flank.backSpacing", [](NaosColonnadeSettings &s) { s.flank.backSpacing = 1.25; }, kNeighbours},
		{"V3", "back.meanSpacing", [](NaosColonnadeSettings &s) { s.back.meanSpacing = 1.25; }, kNeighbours},
		{"V4", "axisSpan", [](NaosColonnadeSettings &s) { s.axisSpan = 6.5; }, "au contact d'une colonne d'angle"},
		// Architrave intermediaire de 1,5 (plus large que les colonnes) a egalite : contre un mur long (axes a 7,25),
		// sur l'axe longitudinal (axes a 1,5, sous-face de 3, une colonne au fond), contre le mur arriere (fond a 5,25).
		{"A1", "lowerArchitraveSoffit", [](NaosColonnadeSettings &s) { s.lowerArchitraveSoffit = 1.5; s.axisSpan = 14.5; }, kArchitrave},
		{"A2", "lowerArchitraveSoffit", [](NaosColonnadeSettings &s) { s.lowerArchitraveSoffit = 3.0; s.axisSpan = 3.0; s.back.columnCount = 1; }, kArchitrave},
		{"A3", "lowerArchitraveSoffit", [](NaosColonnadeSettings &s) { s.lowerArchitraveSoffit = 1.5; s.flank.backSpacing = 10.25; }, kArchitrave},
		// Architrave superieure (et thranos), de meme, l'intermediaire restant de 0,75.
		{"A4", "upperArchitraveSoffit", [](NaosColonnadeSettings &s) { s.upperArchitraveSoffit = 1.5; s.axisSpan = 14.5; }, kArchitrave},
		{"A5", "upperArchitraveSoffit", [](NaosColonnadeSettings &s) { s.upperArchitraveSoffit = 3.0; s.axisSpan = 3.0; s.back.columnCount = 1; }, kArchitrave},
		{"A6", "upperArchitraveSoffit", [](NaosColonnadeSettings &s) { s.upperArchitraveSoffit = 1.5; s.flank.backSpacing = 10.25; }, kArchitrave},
		// Face avant du fond sur le nu arriere du mur avant : flancs de deux colonnes, fond a 2,25 de ce nu
		// (0,75 + 1,5), une colonne au fond, sous-face de 4,5.
		{"A7", "lowerArchitraveSoffit", [](NaosColonnadeSettings &s) { ShortFlanks(s); s.lowerArchitraveSoffit = 4.5; }, kArchitrave},
		{"A8", "upperArchitraveSoffit", [](NaosColonnadeSettings &s) { ShortFlanks(s); s.upperArchitraveSoffit = 4.5; }, kArchitrave},
		// Pied superieur au bord du dessus de l'architrave intermediaire : rayon 0,375, demi-largeur 0,375.
		{"P1", "upperColumn", [](NaosColonnadeSettings &s) { s.upperColumn.lowerDiameter = 0.75; }, "pose le pied des colonnes superieures"},
		{"P2", "upperColumn", [](NaosColonnadeSettings &s) { s.upperColumn.lowerDiameter = 0.75; s.lowerArchitraveSoffit = 0.625; }, "pose le pied des colonnes superieures"},
	});
	// Fond qui ferme a peine : le refus est celui du contact, non de la fermeture.
	{
		NaosColonnadeSettings s = Colonnade();
		s.back.meanSpacing = 5.0 - kStep20;
		EXPECT_NE(RefusalOf(s).find("au contact d'une colonne d'angle"), std::string::npos) << RefusalOf(s);
	}
	// Acceptations a 2^-20 du cote sur de chaque garde ; reglages non lus (intervalles du milieu absents) ; sans thranos.
	ExpectAcceptances({
		{"W1", [](NaosColonnadeSettings &s) { s.axisSpan = 14.75 - kStep20; }},
		{"W2", [](NaosColonnadeSettings &s) { s.flank.firstAxis = 0.625 + kStep20; }},
		{"W3", [](NaosColonnadeSettings &s) { s.flank.backSpacing = 10.375 - kStep20; }},
		{"W4", [](NaosColonnadeSettings &s) { s.upperColumn.abacusProjection = 0.5; s.axisSpan = 14.5 - kStep20; }},
		{"V1", [](NaosColonnadeSettings &s) { s.flank.meanSpacing = 1.25 + kStep20; }},
		{"V2", [](NaosColonnadeSettings &s) { s.flank.backSpacing = 1.25 + kStep20; }},
		{"V3", [](NaosColonnadeSettings &s) { s.back.meanSpacing = 1.25 + kStep20; }},
		{"V4", [](NaosColonnadeSettings &s) { s.axisSpan = 6.5 + kStep20; }},
		{"A1", [](NaosColonnadeSettings &s) { s.lowerArchitraveSoffit = 1.5; s.axisSpan = 14.5 - kStep20; }},
		{"A2", [](NaosColonnadeSettings &s) { s.lowerArchitraveSoffit = 3.0; s.axisSpan = 3.0 + kStep20; s.back.columnCount = 1; }},
		{"A3", [](NaosColonnadeSettings &s) { s.lowerArchitraveSoffit = 1.5; s.flank.backSpacing = 10.25 - kStep20; }},
		{"A4", [](NaosColonnadeSettings &s) { s.upperArchitraveSoffit = 1.5; s.axisSpan = 14.5 - kStep20; }},
		{"A5", [](NaosColonnadeSettings &s) { s.upperArchitraveSoffit = 3.0; s.axisSpan = 3.0 + kStep20; s.back.columnCount = 1; }},
		{"A6", [](NaosColonnadeSettings &s) { s.upperArchitraveSoffit = 1.5; s.flank.backSpacing = 10.25 - kStep20; }},
		{"A7", [](NaosColonnadeSettings &s) { ShortFlanks(s); s.flank.backSpacing = 1.5 + kStep20; s.lowerArchitraveSoffit = 4.5; }},
		{"A8", [](NaosColonnadeSettings &s) { ShortFlanks(s); s.flank.backSpacing = 1.5 + kStep20; s.upperArchitraveSoffit = 4.5; }},
		{"P1", [](NaosColonnadeSettings &s) { s.upperColumn.lowerDiameter = 0.75 - kStep20; }},
		{"flank.meanSpacing non lu", [nan](NaosColonnadeSettings &s) { s.flank.columnCount = 2; s.flank.meanSpacing = nan; }},
		{"back.meanSpacing non lu", [nan](NaosColonnadeSettings &s) { s.back.columnCount = 1; s.back.meanSpacing = nan; }},
		{"sans thranos", [](NaosColonnadeSettings &s) { s.thranosHeight.reset(); }},
		// Bornes de CG-1 atteintes, sur des hauteurs qu'aucune garde ne compare.
		{"FLT_MIN", [](NaosColonnadeSettings &s) { s.lowerArchitraveHeight = static_cast<double>(std::numeric_limits<float>::min()); s.thranosHeight = static_cast<double>(std::numeric_limits<float>::min()); }},
		{"kKrepisMaxLength", [](NaosColonnadeSettings &s) { s.upperArchitraveHeight = kKrepisMaxLength; s.thranosHeight = kKrepisMaxLength; }},
	});
	// Comptes a la borne : acceptes par la garde de forme, refuses plus loin (64 colonnes ne tiennent pas dans le naos).
	{
		NaosColonnadeSettings s = Colonnade();
		s.flank.columnCount = 64;
		EXPECT_NE(RefusalOf(s).find("'naosColonnade.flank.backSpacing' met la rangee du fond au contact du mur arriere"),
		          std::string::npos) << RefusalOf(s);
		s = Colonnade();
		s.back.columnCount = 64;
		EXPECT_NE(RefusalOf(s).find("'naosColonnade.back.meanSpacing' et 'naosColonnade.axisSpan' ne ferment pas le fond"),
		          std::string::npos) << RefusalOf(s);
	}
	// Disposition vide ; plan sans antes accepte (la colonnade ne les lit pas).
	EXPECT_EQ(RefusalOf(Colonnade(), CellaPlanLayout {}).rfind("Interieur : disposition vide", 0), 0u);
	CellaPlanSettings bare = PorchPlan();
	bare.antae.reset();
	EXPECT_EQ(RefusalOf(Colonnade(), LayoutGreekCellaPlan(bare, LayoutKrepis(Stylobate()))), "");
	// Deux violations (compte et longueur) : le refus est celui du premier controle.
	NaosColonnadeSettings two = Colonnade();
	two.flank.columnCount = 1;
	two.axisSpan = nan;
	EXPECT_NE(RefusalOf(two).find("'naosColonnade.flank.columnCount'"), std::string::npos) << RefusalOf(two);
}
