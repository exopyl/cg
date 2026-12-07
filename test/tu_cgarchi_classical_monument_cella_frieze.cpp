#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

#include <cgarchi/classical_greek_cella_frieze.h>
#include <cgarchi/classical_greek_cella_plan.h>
#include <cgarchi/classical_greek_doric_column.h>
#include <cgarchi/classical_greek_entablature.h>
#include <cgarchi/classical_greek_prostyle_porches.h>
#include <cgarchi/classical_krepis.h>
#include <cgarchi/classical_monument.h>
#include <cgarchi/classical_temple.h>
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/mesh_validation.h"
#include "greek_doric_test_support.h"
#include "monument_cella_plan_document.h"

// ===========================================================================
//  Frise continue de la cella dans le format "monument/v25" et dans le temple
//  (decision P7-1 ; registre CG-16, PA-30 a PA-33, PA-42)
// ===========================================================================
//
// Donnees :
//   - le document synthetique CellaFriezeDocument (monument_cella_plan_document.h) :
//     celui de la cella generalisee, porches avec leur frise (assise 0,75,
//     frise 0,25, thranos 0,125) ;
//   - un temple dyadique (DyadicTemple), celui du test de la cella generalisee :
//     stylobate 24 x 60, haut de 0,5 ; dessus des murs 9,5, dessus de
//     l'architrave des porches 10,75 ; avec un entablement, dessus de l'anneau
//     a 11 et anneau interieur 10,25 x 26,25.
// Les gardes strictes sont eprouvees a egalite (refus) et a un pas dyadique du
// cote de l'acceptation. Les valeurs attendues sont ecrites a la main, jamais
// recalculees par une expression du test.

using namespace cgarchi::classical;
using cgarchi_test::CellaFriezeDocument;
using cgarchi_test::CellaPlanDocument;
using cgarchi_test::SyntheticLength;
using nlohmann::json;

namespace {

MonumentData Parse (const json &doc)
{
	return ParseMonument(doc.dump());
}

const MonumentData &Synthetic ()
{
	static const MonumentData data = Parse(CellaFriezeDocument());
	return data;
}

std::string RefusalOf (const json &doc)
{
	try
	{
		ParseMonument(doc.dump());
	}
	catch (const std::runtime_error &e)
	{
		return e.what();
	}
	return std::string();
}

// Vide si le document a frise modifie par `edit` est refuse avec "monument/v25 <path> : <motif>" ; sinon l'ecart.
std::string EditRefusalMisses (const std::function<void (json &)> &edit, const std::string &path, const std::string &motif)
{
	json doc = CellaFriezeDocument();
	edit(doc);
	const std::string expected = std::string(kMonumentSchema) + " " + path + " : " + motif;
	const std::string message = RefusalOf(doc);
	return message.find(expected) != std::string::npos ? std::string() : "attendu : " + expected + "\nrecu : " + message;
}

template <class F>
std::string ThrownBy (F f)
{
	try
	{
		f();
	}
	catch (const std::invalid_argument &e)
	{
		return e.what();
	}
	return std::string();
}

void MakeMissing (MonumentValue &v)
{
	v.value.reset();
	v.status = MonumentStatus::Missing;
	v.sources.clear();
}

bool Is (const TempleAddress &a, TempleElement element, PeristyleSide side, int index)
{
	return a.element == element && a.side == side && a.index == index;
}

std::size_t CountOf (const std::vector<TempleMeshPart> &parts, TempleElement element)
{
	return static_cast<std::size_t>(std::count_if(parts.begin(), parts.end(), [&](const TempleMeshPart &p) {
		return p.address.element == element;
	}));
}

const MonumentPartReport &ReportOf (const std::array<MonumentPartReport, kMonumentPartCount> &r, MonumentPart part)
{
	return r[static_cast<std::size_t>(part)];
}

// Temples du document synthetique, construits une fois : avec et sans frise.
const MonumentBuild &FriezeBuild ()
{
	static const MonumentBuild build = BuildMonumentMesh(Synthetic());
	return build;
}

const MonumentBuild &PlainBuild ()
{
	static const MonumentBuild build = BuildMonumentMesh(Parse(CellaPlanDocument()));
	return build;
}

// Vide si `prefix` est un prefixe de `full` (parties, sommets et faces) avec `extra` parties de plus ; sinon l'ecart.
std::string PrefixMisses (const MonumentBuild &prefix, const MonumentBuild &full, std::size_t extra)
{
	if (full.parts.size() != prefix.parts.size() + extra)
		return "parties : " + std::to_string(prefix.parts.size()) + " et " + std::to_string(full.parts.size());
	for (std::size_t i = 0; i < prefix.parts.size(); ++i)
	{
		const TempleMeshPart &a = prefix.parts[i], &b = full.parts[i];
		if (!Is(a.address, b.address.element, b.address.side, b.address.index) || a.firstVertex != b.firstVertex ||
		    a.vertexCount != b.vertexCount || a.firstFace != b.firstFace || a.faceCount != b.faceCount)
			return "partie " + std::to_string(i);
	}
	const std::vector<float> &va = prefix.mesh->GetVertices();
	const std::vector<float> &vb = full.mesh->GetVertices();
	if (!(va.size() < vb.size()) || !std::equal(va.begin(), va.end(), vb.begin()))
		return "sommets";
	if (!(prefix.mesh->GetNFaces() < full.mesh->GetNFaces()))
		return "faces : compte";
	for (unsigned f = 0; f < prefix.mesh->GetNFaces(); ++f)
		for (unsigned j = 0; j < 3; ++j)
			if (prefix.mesh->GetFaceVertex(f, j) != full.mesh->GetFaceVertex(f, j))
				return "face " + std::to_string(f);
	return std::string();
}

// Raffinements synthetiques du README (bloc refinements), statut convention.
json SyntheticRefinements ()
{
	return {{"northSagitta", SyntheticLength(0.015625)}, {"southSagitta", SyntheticLength(0.015625)},
	        {"eastSagitta", SyntheticLength(0.0078125)}, {"westSagitta", SyntheticLength(0.0078125)},
	        {"columnInclination", SyntheticLength(0.03125)}};
}

// Temple du document, comme le pose l'appelant d'un temple raffine (MonumentRefinementSettings) : cella generalisee,
// porches et, si le document la porte, frise.
TempleSettings RefinedTempleOf (const MonumentData &d)
{
	TempleSettings t = MonumentTempleSettings(d);
	t.cellaPlan = MonumentCellaPlanSettings(d);
	t.prostylePorches = MonumentProstylePorchesSettings(d);
	if (d.prostylePorches.frieze)
		t.cellaFrieze = MonumentCellaFriezeSettings(d);
	t.refinement = MonumentRefinementSettings(d);
	return t;
}

// --- Temple dyadique --------------------------------------------------------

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

ProstylePorchesSettings Porches ()
{
	ProstylePorchesSettings s;
	s.front = {Column(1.0, 0.75), 6, 3.0, 3.5, 1.25};
	s.back = {Column(0.875, 0.625), 4, 4.0, 4.5, 1.5};
	s.architraveHeight = 1.25;
	s.architraveDepth = 1.0;
	return s;
}

// Frise du temple dyadique : assise 1,25 (9,5 -> 10,75), frise 0,125, thranos `thranos`.
CellaFriezeSettings Frieze (double thranos)
{
	CellaFriezeSettings s;
	s.wallArchitraveHeight = 1.25;
	s.friezeHeight = 0.125;
	s.thranosHeight = thranos;
	return s;
}

TempleSettings DyadicTemple (bool entablature, double thranos = 0.0625)
{
	TempleSettings t;
	t.krepis.stylobateHalfWidth = 12.0;
	t.krepis.stylobateHalfDepth = 30.0;
	t.krepis.stylobateHeight = 0.5;
	t.peristyle.front = 5;
	t.peristyle.flank = 13;
	t.peristyle.frontSpacing = 5.5;
	t.peristyle.flankSpacing = 4.5;
	t.peristyle.frontCornerSpacing = 5.5;
	t.peristyle.flankCornerSpacing = 4.5;
	t.column = Column(1.0, 0.75);
	t.cornerColumn = t.column;
	if (entablature)
	{
		GreekEntablatureSettings e = cgarchi_test::SyntheticEntablatureSettings();
		for (EntablatureBand &b : e.bands)
			b.height = 0.25;
		e.innerFace = 0.75;
		t.entablature = e;
	}
	t.cellaPlan = PorchPlan();
	t.prostylePorches = Porches();
	t.cellaFrieze = Frieze(thranos);
	return t;
}

std::string TempleRefusal (const TempleSettings &t)
{
	return ThrownBy([&] { LayoutTemple(t); });
}

// Vide si le temple est refuse, champ entre apostrophes et regle nommes ; sinon le refus obtenu.
std::string TempleRefusalMisses (const TempleSettings &t, const char *field, const char *rule)
{
	const std::string what = TempleRefusal(t);
	const bool named = what.find(std::string("Temple : '") + field + "'") != std::string::npos;
	return named && what.find(rule) != std::string::npos ? std::string() : std::string(rule) + " : '" + what + "'";
}

// --- Contacts ---------------------------------------------------------------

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

bool OnFlank (PeristyleSide side)
{
	return side == PeristyleSide::Left || side == PeristyleSide::Right;
}

// Etiquette d'une partie du temple, -1 hors de l'assemblage (stylobate, cella generalisee, porches, frise).
int TagOf (const TempleAddress &a, const CellaPlanLayout &plan)
{
	switch (a.element)
	{
	case TempleElement::KrepisStep: return a.index == 0 ? kStylobate : -1;
	case TempleElement::CellaStep: return kStep + a.index;
	case TempleElement::LongWall: return kSideWall;
	case TempleElement::Anta: return kAnta;
	case TempleElement::PorchArchitrave: return kFacade;
	case TempleElement::PorchArchitraveReturn: return kReturn;
	case TempleElement::PorchColumn: return kColumn;
	case TempleElement::CellaWallArchitrave: return kWallArchitrave;
	case TempleElement::CellaFrieze: return OnFlank(a.side) ? kFriezeWall : kFriezeFacade;
	case TempleElement::CellaFriezeReturn: return kFriezeReturn;
	case TempleElement::CellaThranos: return OnFlank(a.side) ? kThranosWall : kThranosFacade;
	case TempleElement::CellaThranosReturn: return kThranosReturn;
	case TempleElement::CellaRaisedCrossWall: return kRaisedWall;
	case TempleElement::CrossWall:
	{
		const std::size_t i = static_cast<std::size_t>(a.index);
		if (!plan.crossWalls[i].door)
			return kSolidWall;
		for (std::size_t k = 0; k < i; ++k)
			if (plan.crossWalls[k].door)
				return kOtherDoorWall;
		return kFirstDoorWall;
	}
	default: return -1;
	}
}

struct Assembly
{
	Mesh mesh;
	std::vector<int> owner;   // etiquette de chaque face
};

// Sous-maillage des parties etiquetees, sommets et faces recopies tels quels.
Assembly AssemblyOf (const Mesh &mesh, const std::vector<TempleMeshPart> &parts, const CellaPlanLayout &plan)
{
	std::vector<float> vertices;
	std::vector<unsigned> faces;
	Assembly a;
	const std::vector<float> &v = mesh.GetVertices();
	for (const TempleMeshPart &p : parts)
	{
		const int tag = TagOf(p.address, plan);
		if (tag < 0)
			continue;
		const unsigned base = static_cast<unsigned>(vertices.size() / 3);
		vertices.insert(vertices.end(), v.begin() + 3 * static_cast<std::ptrdiff_t>(p.firstVertex),
		                v.begin() + 3 * static_cast<std::ptrdiff_t>(p.firstVertex + p.vertexCount));
		for (unsigned f = p.firstFace; f < p.firstFace + p.faceCount; ++f)
		{
			for (unsigned j = 0; j < 3; ++j)
				faces.push_back(base + static_cast<unsigned>(mesh.GetFaceVertex(f, j)) - p.firstVertex);
			a.owner.push_back(tag);
		}
	}
	a.mesh.SetVertices(static_cast<unsigned>(vertices.size() / 3), vertices.data());
	a.mesh.SetFaces(static_cast<unsigned>(faces.size() / 3), 3, faces.data());
	return a;
}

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

// Liste fermee : TE5 (C1, C2, C4, C6, C7) etendue par CG-8 et CG-13 (C9 a C15), puis par CG-16 (C16 a C25).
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

// Rectangle d'une empreinte, en float.
struct Footprint
{
	float x0, x1, y0, y1;
};

enum class FootprintEdge { None, Side, Diagonal };

// Place de l'arete de niveau (p, q) sur une empreinte de la liste : un de ses quatre cotes, ou une diagonale.
FootprintEdge OnFootprint (const std::vector<Footprint> &prints, const float p[3], const float q[3])
{
	const float xa = std::min(p[0], q[0]), xb = std::max(p[0], q[0]);
	const float ya = std::min(p[1], q[1]), yb = std::max(p[1], q[1]);
	for (const Footprint &r : prints)
	{
		if (ya == yb && (ya == r.y0 || ya == r.y1) && xa == r.x0 && xb == r.x1)
			return FootprintEdge::Side;
		if (xa == xb && (xa == r.x0 || xa == r.x1) && ya == r.y0 && yb == r.y1)
			return FootprintEdge::Side;
		if (xa == r.x0 && xb == r.x1 && ya == r.y0 && yb == r.y1)
			return FootprintEdge::Diagonal;
	}
	return FootprintEdge::None;
}

struct ContactReport
{
	std::map<ContactKey, std::size_t> seen;
	std::map<std::string, std::size_t> duplicates;   // DuplicateFace par contact nomme
	std::map<std::string, std::size_t> partials;     // SelfIntersection (recouvrement coplanaire partiel) par contact nomme
	std::size_t selfIntersections = 0;
	std::size_t outside = 0;
	std::size_t nonManifoldEdges = 0, nonManifoldVertices = 0, boundaryEdges = 0;
	std::size_t cornerEdges = 0, returnOuterEdges = 0, returnBackEdges = 0;
	std::size_t c16Edges = 0, c17Edges = 0, c19Edges = 0, c21Edges = 0, c22Edges = 0;
	std::size_t diagonalEdges = 0;   // parmi C16, C17, C19, C22
	std::size_t c24Edges = 0, c24Diagonals = 0;
	std::size_t c23Vertices = 0;   // coins hauts des murs extremes eleves, sur le coin du thranos des flancs
};

// Compte du contact nomme, 0 s'il n'apparait pas.
std::size_t CountIn (const std::map<std::string, std::size_t> &counts, const char *name)
{
	const auto it = counts.find(name);
	return it == counts.end() ? 0 : it->second;
}

// Classe chaque recouvrement par paire d'etiquettes et axe, chaque arete non manifold par sa position, aux cotes float
// de la disposition de la frise (celles des sommets) : coins des murs extremes (CG-8), angles exterieurs du PI et bouts
// des retours (CG-13), angles C21, cotes et diagonales des empreintes empilees (C16, C17, C19, C22, C24).
ContactReport ClassifyContacts (const CellaFriezeLayout &l, const Assembly &a)
{
	MeshValidationOptions options;
	options.maxRecordsPerKind = a.mesh.GetNFaces();
	const MeshValidationReport r = ValidateMesh(a.mesh, options);
	EXPECT_TRUE(r.selfIntersectionChecked);
	EXPECT_FALSE(r.selfIntersectionTruncated);
	const std::map<ContactKey, const char *> listed = ListedContacts();
	const auto f = [](double v) { return static_cast<float>(v); };
	const auto either = [](float v, float w) { return v == w || v == -w; };
	const float ri = f(l.returnInner), ro = f(l.returnOuter), wi = f(l.wallInner), wo = f(l.wallOuter);
	const float fo = f(l.front.outer), fi = f(l.front.inner), fe = f(l.front.returnEnd);
	const float bo = f(l.back.outer), bi = f(l.back.inner), be = f(l.back.returnEnd);
	const float wallTop = f(l.wallTop), architraveTop = f(l.architraveTop), friezeTop = f(l.friezeTop), top = f(l.top);
	const std::vector<Footprint> walls = {{-wo, -wi, fe, be}, {wi, wo, fe, be}};
	const std::vector<Footprint> porches = {{-ro, ro, fo, fi}, {-ro, -ri, fi, fe}, {ri, ro, fi, fe},
	                                        {-ro, ro, bi, bo}, {-ro, -ri, be, bi}, {ri, ro, be, bi}};
	std::vector<Footprint> crossWalls;
	for (const CellaFriezeCrossWall &w : l.crossWalls)
		crossWalls.push_back({-wi, wi, f(w.front), f(w.back)});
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
			const bool piBack = either(p[0], ro) && (p[1] == fi || p[1] == bi);
			const FootprintEdge wall = level ? OnFootprint(walls, p, q) : FootprintEdge::None;
			const FootprintEdge porch = level ? OnFootprint(porches, p, q) : FootprintEdge::None;
			const FootprintEdge cross = level ? OnFootprint(crossWalls, p, q) : FootprintEdge::None;
			if (vertical && either(p[0], wi) && (p[1] == fe || p[1] == be))
				++c.cornerEdges;
			else if (vertical && piBack && z0 == wallTop && z1 == architraveTop)
				++c.returnOuterEdges;
			else if (vertical && piBack && ((z0 == architraveTop && z1 == friezeTop) || (z0 == friezeTop && z1 == top)))
				++c.c21Edges;
			else if (level && p[2] == wallTop && p[1] == q[1] && (p[1] == fe || p[1] == be) &&
			         std::min(std::abs(p[0]), std::abs(q[0])) == ri && std::max(std::abs(p[0]), std::abs(q[0])) == ro &&
			         (p[0] < 0.0f) == (q[0] < 0.0f))
				++c.returnBackEdges;
			else if (p[2] == wallTop && wall != FootprintEdge::None)
				++c.c17Edges;
			else if (p[2] == architraveTop && wall != FootprintEdge::None)
				++c.c19Edges;
			else if (p[2] == architraveTop && porch != FootprintEdge::None)
				++c.c16Edges;
			else if (p[2] == friezeTop && (wall != FootprintEdge::None || porch != FootprintEdge::None))
				++c.c22Edges;
			else if (p[2] == wallTop && cross != FootprintEdge::None)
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
			if (either(p[0], wi) && (p[1] == fe || p[1] == be) && p[2] == top)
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
	c.boundaryEdges = r.Count(MeshDefect::BoundaryEdge);
	c.selfIntersections = r.Count(MeshDefect::SelfIntersection);
	for (std::size_t kind = 0; kind < kMeshDefectCount; ++kind)
		if (r.counts[kind] != 0)
			std::printf("  %s : %zu\n", MeshDefectName(static_cast<MeshDefect>(kind)), r.counts[kind]);
	return c;
}

} // namespace

// Lecture : l'objet frieze des porches, dans le repere du README ; absent, la cella n'a pas de frise.
TEST(TEST_cgarchi_classical_monument_cella_frieze, the_frieze_object_is_read_with_the_porches)
{
	const MonumentData &d = Synthetic();
	EXPECT_TRUE(d.present.prostylePorches);
	ASSERT_TRUE(d.prostylePorches.frieze.has_value());
	const MonumentCellaFrieze &f = *d.prostylePorches.frieze;
	EXPECT_EQ(f.wallArchitraveHeight.value, 0.75);
	EXPECT_EQ(f.friezeHeight.value, 0.25);
	EXPECT_EQ(f.thranosHeight.value, 0.125);
	EXPECT_EQ(f.thranosHeight.status, MonumentStatus::Convention);
	EXPECT_EQ(f.friezeHeight.readme, cgarchi_test::kSyntheticPlace);
	EXPECT_EQ(d.prostylePorches.architraveHeight.value, 0.75);

	EXPECT_FALSE(Parse(CellaPlanDocument()).prostylePorches.frieze.has_value());
}

// Refus du lecteur, chemin nomme ; l'objet est complet ou absent.
TEST(TEST_cgarchi_classical_monument_cella_frieze, a_malformed_frieze_object_is_refused_by_name)
{
	EXPECT_EQ(RefusalOf(CellaFriezeDocument()), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["prostylePorches"]["frieze"]["extra"] = 1; }, "prostylePorches.frieze.extra",
	                            "unknown field"), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["prostylePorches"]["frieze"].erase("thranosHeight"); },
	                            "prostylePorches.frieze.thranosHeight", "required field is missing"), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["prostylePorches"]["frieze"].erase("wallArchitraveHeight"); },
	                            "prostylePorches.frieze.wallArchitraveHeight", "required field is missing"), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["prostylePorches"]["frieze"] = 1; }, "prostylePorches.frieze",
	                            "expected an object"), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["prostylePorches"]["frieze"]["friezeHeight"]["unit"] = "1"; },
	                            "prostylePorches.frieze.friezeHeight.unit", ""), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["prostylePorches"]["frieze"]["friezeHeight"]["value"] = -0.25; },
	                            "prostylePorches.frieze.friezeHeight.value", ""), "");
	// Hors des porches : cle inconnue de la cella generalisee comme de la racine.
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["cellaPlan"]["frieze"] = d["prostylePorches"]["frieze"]; }, "cellaPlan.frieze",
	                            "unknown field"), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["frieze"] = d["prostylePorches"]["frieze"]; }, "frieze", "unknown field"), "");
}

// Conversion : les trois hauteurs telles quelles ; valeur manquante, objet ou bloc absent nommes.
TEST(TEST_cgarchi_classical_monument_cella_frieze, the_frieze_converts_its_three_heights)
{
	ASSERT_EQ(ThrownBy([] { MonumentCellaFriezeSettings(Synthetic()); }), "");
	const CellaFriezeSettings s = MonumentCellaFriezeSettings(Synthetic());
	EXPECT_EQ(s.wallArchitraveHeight, 0.75);
	EXPECT_EQ(s.friezeHeight, 0.25);
	EXPECT_EQ(s.thranosHeight, 0.125);

	MonumentData missing = Synthetic();
	MakeMissing(missing.prostylePorches.frieze->friezeHeight);
	EXPECT_NE(ThrownBy([&] { MonumentCellaFriezeSettings(missing); }).find("'prostylePorches.frieze.friezeHeight'"),
	          std::string::npos);
	// Deux hauteurs manquantes : la premiere dans l'ordre du document.
	MonumentData two = Synthetic();
	MakeMissing(two.prostylePorches.frieze->wallArchitraveHeight);
	MakeMissing(two.prostylePorches.frieze->thranosHeight);
	EXPECT_NE(ThrownBy([&] { MonumentCellaFriezeSettings(two); }).find("'prostylePorches.frieze.wallArchitraveHeight'"),
	          std::string::npos);
	MonumentData lastMissing = Synthetic();
	MakeMissing(lastMissing.prostylePorches.frieze->thranosHeight);
	EXPECT_NE(ThrownBy([&] { MonumentCellaFriezeSettings(lastMissing); }).find("'prostylePorches.frieze.thranosHeight'"),
	          std::string::npos);
	MonumentData noFrieze = Synthetic();
	noFrieze.prostylePorches.frieze.reset();
	EXPECT_NE(ThrownBy([&] { MonumentCellaFriezeSettings(noFrieze); }).find("'prostylePorches.frieze' : objet absent"),
	          std::string::npos);
	MonumentData absent = Synthetic();
	absent.present.prostylePorches = false;
	EXPECT_NE(ThrownBy([&] { MonumentCellaFriezeSettings(absent); }).find("'prostylePorches' : bloc absent"),
	          std::string::npos);
}

// Mode partiel (MO-P7, P7-1) : la frise est consommee par la partie Porches ; manquante, les porches sont incomplets et
// rien n'est construit d'eux ; retiree avec les porches et par l'exterieur.
TEST(TEST_cgarchi_classical_monument_cella_frieze, partial_mode_consumes_the_frieze_with_the_porches)
{
	const MonumentData &d = Synthetic();
	const auto report = ReportMonumentParts(d);
	EXPECT_EQ(ReportOf(report, MonumentPart::Cella).state, MonumentPartState::Built);
	EXPECT_EQ(ReportOf(report, MonumentPart::Porches).state, MonumentPartState::Built);
	EXPECT_TRUE(MissingMonumentKeys(d, MonumentPart::Porches).empty());

	MonumentData noThranos = d;
	MakeMissing(noThranos.prostylePorches.frieze->thranosHeight);
	EXPECT_EQ(MissingMonumentKeys(noThranos, MonumentPart::Porches),
	          std::vector<std::string> {"prostylePorches.frieze.thranosHeight"});
	EXPECT_TRUE(MissingMonumentKeys(noThranos, MonumentPart::Cella).empty());
	const auto incomplete = ReportMonumentParts(noThranos);
	EXPECT_EQ(ReportOf(incomplete, MonumentPart::Porches).state, MonumentPartState::Incomplete);
	EXPECT_EQ(ReportOf(incomplete, MonumentPart::Cella).state, MonumentPartState::Built);
	MonumentBuild withoutPorches;
	EXPECT_EQ(ThrownBy([&] { withoutPorches = BuildMonumentMesh(noThranos); }), "");
	EXPECT_EQ(CountOf(withoutPorches.parts, TempleElement::CellaStep), 2u);
	EXPECT_EQ(CountOf(withoutPorches.parts, TempleElement::PorchColumn), 0u);
	EXPECT_EQ(CountOf(withoutPorches.parts, TempleElement::CellaFrieze), 0u);

	// Toutes les hauteurs manquantes : dans l'ordre du document, apres l'architrave.
	MonumentData noHeights = d;
	MakeMissing(noHeights.prostylePorches.architraveDepth);
	MakeMissing(noHeights.prostylePorches.frieze->wallArchitraveHeight);
	MakeMissing(noHeights.prostylePorches.frieze->friezeHeight);
	MakeMissing(noHeights.prostylePorches.frieze->thranosHeight);
	EXPECT_EQ(MissingMonumentKeys(noHeights, MonumentPart::Porches),
	          (std::vector<std::string> {"prostylePorches.architraveDepth", "prostylePorches.frieze.wallArchitraveHeight",
	                                     "prostylePorches.frieze.friezeHeight", "prostylePorches.frieze.thranosHeight"}));

	// Retrait : la frise part avec les porches, et avec la cella qui les porte.
	const MonumentData porchless = MonumentWithoutPart(d, MonumentPart::Porches);
	EXPECT_FALSE(porchless.present.prostylePorches);
	EXPECT_FALSE(porchless.prostylePorches.frieze.has_value());
	EXPECT_TRUE(porchless.present.cellaPlan);
	const MonumentData exterior = MonumentExterior(d);
	EXPECT_FALSE(exterior.present.prostylePorches);
	EXPECT_FALSE(exterior.prostylePorches.frieze.has_value());
	EXPECT_EQ(ReportOf(ReportMonumentParts(exterior), MonumentPart::Porches).state, MonumentPartState::Absent);
}

// Prefixes (§ 23.4) : le temple sans frise est un prefixe du temple avec frise, 18 pieces et 3 murs eleves de moins ;
// l'exterieur est un prefixe du temple avec frise, 11 pieces du plan, 6 de l'architrave, 7 colonnes, 18 pieces de la
// frise et 3 murs eleves de moins.
TEST(TEST_cgarchi_classical_monument_cella_frieze, the_temple_without_its_frieze_is_a_prefix_of_the_temple_with_it)
{
	const MonumentBuild &full = FriezeBuild();
	EXPECT_EQ(PrefixMisses(PlainBuild(), full, 18u + 3u), "");
	const MonumentBuild outside = BuildMonumentMesh(MonumentExterior(Synthetic()));
	EXPECT_EQ(PrefixMisses(outside, full, 11u + 6u + 7u + 18u + 3u), "");
	std::printf("temple synthetique a frise : %u sommets, %u faces, %zu parties ; sans frise : %u faces, %zu parties ; "
	            "exterieur : %u faces, %zu parties\n",
	            full.mesh->GetNVertices(), full.mesh->GetNFaces(), full.parts.size(), PlainBuild().mesh->GetNFaces(),
	            PlainBuild().parts.size(), outside.mesh->GetNFaces(), outside.parts.size());
}

// Adresses des pieces de la frise et des murs eleves (DG-4), toutes distinctes ; cablage : en dernier, apres les
// colonnes des porches, les murs eleves apres les 18 pieces de la frise.
TEST(TEST_cgarchi_classical_monument_cella_frieze, the_temple_wires_the_frieze_pieces_last)
{
	const MonumentData &d = Synthetic();
	const MonumentBuild &b = FriezeBuild();
	const CellaPlanLayout plan = LayoutGreekCellaPlan(MonumentCellaPlanSettings(d), LayoutKrepis(MonumentKrepisSettings(d)));
	const ProstylePorchesLayout porches = LayoutGreekProstylePorches(MonumentProstylePorchesSettings(d), plan);
	const std::vector<CellaFriezePiece> pieces =
		BuildGreekCellaFriezePieces(LayoutGreekCellaFrieze(MonumentCellaFriezeSettings(d), plan, porches));
	using E = TempleElement;
	using S = PeristyleSide;
	const std::vector<std::tuple<E, S, int>> expected = {
		{E::CellaWallArchitrave, S::Left, 0}, {E::CellaWallArchitrave, S::Right, 0},
		{E::CellaFrieze, S::Front, 0},        {E::CellaFriezeReturn, S::Front, 0},   {E::CellaFriezeReturn, S::Front, 1},
		{E::CellaFrieze, S::Back, 0},         {E::CellaFriezeReturn, S::Back, 0},    {E::CellaFriezeReturn, S::Back, 1},
		{E::CellaFrieze, S::Left, 0},         {E::CellaFrieze, S::Right, 0},
		{E::CellaThranos, S::Front, 0},       {E::CellaThranosReturn, S::Front, 0},  {E::CellaThranosReturn, S::Front, 1},
		{E::CellaThranos, S::Back, 0},        {E::CellaThranosReturn, S::Back, 0},   {E::CellaThranosReturn, S::Back, 1},
		{E::CellaThranos, S::Left, 0},        {E::CellaThranos, S::Right, 0},
		{E::CellaRaisedCrossWall, S::Front, 0}, {E::CellaRaisedCrossWall, S::Front, 1}, {E::CellaRaisedCrossWall, S::Front, 2}};
	ASSERT_EQ(pieces.size(), expected.size());
	std::set<std::tuple<E, S, int>> distinct;
	for (std::size_t i = 0; i < pieces.size(); ++i)
	{
		const TempleAddress a = TempleAddressOf(pieces[i]);
		const auto &[element, side, index] = expected[i];
		EXPECT_TRUE(Is(a, element, side, index)) << i;
		distinct.insert({a.element, a.side, a.index});
	}
	EXPECT_EQ(distinct.size(), 21u);

	ASSERT_GE(b.parts.size(), pieces.size() + 7u);
	const std::size_t first = b.parts.size() - pieces.size();
	for (std::size_t i = 0; i < pieces.size(); ++i)
	{
		const auto &[element, side, index] = expected[i];
		EXPECT_TRUE(Is(b.parts[first + i].address, element, side, index)) << i;
		EXPECT_EQ(b.parts[first + i].faceCount, 12u) << i;
		EXPECT_EQ(b.parts[first + i].vertexCount, 8u) << i;
	}
	for (std::size_t i = first - 7; i < first; ++i)
		EXPECT_EQ(b.parts[i].address.element, TempleElement::PorchColumn) << i;

	// Disposition du temple : frise presente avec ses reglages, absente sans eux ; le compte des faces avant
	// construction (CountTempleMeshFaces, reserve et borne kTempleMaxFaces) comprend celles de la frise.
	TempleLayout with;
	const std::unique_ptr<Mesh> withMesh = BuildTempleMesh(DyadicTemple(false), &with);
	ASSERT_TRUE(withMesh);
	EXPECT_EQ(CountTempleMeshFaces(DyadicTemple(false)), withMesh->GetNFaces());
	ASSERT_TRUE(with.cellaFrieze.has_value());
	EXPECT_EQ(with.cellaFrieze->architraveTop, 10.75);
	EXPECT_EQ(with.cellaFrieze->top, 10.9375);
	TempleSettings plain = DyadicTemple(false);
	plain.cellaFrieze.reset();
	EXPECT_FALSE(LayoutTemple(plain).cellaFrieze.has_value());
}

// Registre CE-9 etendue : la frise ne prend pas de raffinement, refus avant ceux des porches ; elle demande les porches.
TEST(TEST_cgarchi_classical_monument_cella_frieze, the_temple_refuses_the_frieze_with_refinements_or_without_porches)
{
	EXPECT_EQ(TempleRefusal(DyadicTemple(false)), "");
	EXPECT_EQ(TempleRefusal(DyadicTemple(true)), "");

	TempleSettings refined = DyadicTemple(false);
	refined.refinement = cgarchi_test::SyntheticRefinementSettings();
	EXPECT_EQ(TempleRefusalMisses(refined, "cellaFrieze", "CE-9"), "");
	TempleSettings orphan = DyadicTemple(false);
	orphan.prostylePorches.reset();
	EXPECT_EQ(TempleRefusalMisses(orphan, "cellaFrieze", "demande les porches prostyles ('prostylePorches')"), "");
	TempleSettings refinedOrphan = orphan;
	refinedOrphan.refinement = cgarchi_test::SyntheticRefinementSettings();
	EXPECT_EQ(TempleRefusalMisses(refinedOrphan, "cellaFrieze", "CE-9"), "");

	// Par le format : le document a frise et raffinements, pose comme un temple raffine, est refuse par la frise ;
	// sans frise, par les porches.
	json withRefinements = CellaFriezeDocument();
	withRefinements["refinements"] = SyntheticRefinements();
	const MonumentData refinedData = Parse(withRefinements);
	ASSERT_TRUE(refinedData.present.refinements);
	EXPECT_EQ(TempleRefusalMisses(RefinedTempleOf(refinedData), "cellaFrieze", "CE-9"), "");
	json plainRefined = CellaPlanDocument();
	plainRefined["refinements"] = SyntheticRefinements();
	EXPECT_EQ(TempleRefusalMisses(RefinedTempleOf(Parse(plainRefined)), "prostylePorches", "CE-9"), "");
}

// CE-4 etendue a la frise : dessus du thranos strictement sous le dessus de l'anneau (11) ; refus du module transmis.
TEST(TEST_cgarchi_classical_monument_cella_frieze, the_temple_keeps_the_frieze_under_the_ring_top)
{
	const TempleSettings with = DyadicTemple(true);
	ASSERT_EQ(GreekEntablatureBandBounds(*with.entablature).back(), 2.25);
	const TempleLayout base = LayoutTemple(with);
	ASSERT_EQ(base.entablatureFoot, 8.75);
	ASSERT_TRUE(base.cellaFrieze.has_value());
	ASSERT_EQ(base.cellaFrieze->friezeTop, 10.875);

	// Thranos de 0,125 : dessus a 11, refuse ; de 0,0625 : 10,9375, accepte (ci-dessus).
	EXPECT_EQ(TempleRefusalMisses(DyadicTemple(true, 0.125), "cellaFrieze", "CE-4"), "");
	EXPECT_EQ(base.cellaFrieze->top, 10.9375);
	// Sans entablement, pas d'anneau : le meme thranos est accepte.
	EXPECT_EQ(TempleRefusal(DyadicTemple(false, 0.125)), "");

	// Refus du module, tel quel : assise qui ne conduit pas au dessus de l'architrave des porches.
	TempleSettings shortCourse = DyadicTemple(false);
	shortCourse.cellaFrieze->wallArchitraveHeight = 1.0;
	EXPECT_NE(TempleRefusal(shortCourse).find("Cella : 'prostylePorches.frieze.wallArchitraveHeight'"), std::string::npos)
		<< TempleRefusal(shortCourse);
}

// Le temple synthetique a frise passe par le format, est construit, et ses pieces du plan, des porches et de la frise
// ne se touchent, avec le stylobate, que par la liste fermee : TE5 etendue par C9 a C25 ; chaque arete non manifold
// classee (CG-8, CG-13, CG-16).
TEST(TEST_cgarchi_classical_monument_cella_frieze, the_synthetic_temple_with_its_frieze_touches_only_through_listed_contacts)
{
	const MonumentData &d = Synthetic();
	const MonumentBuild &b = FriezeBuild();
	const CellaPlanLayout plan = LayoutGreekCellaPlan(MonumentCellaPlanSettings(d), LayoutKrepis(MonumentKrepisSettings(d)));
	const ProstylePorchesLayout porches = LayoutGreekProstylePorches(MonumentProstylePorchesSettings(d), plan);
	const CellaFriezeLayout frieze = LayoutGreekCellaFrieze(MonumentCellaFriezeSettings(d), plan, porches);
	const Assembly a = AssemblyOf(*b.mesh, b.parts, plan);
	ASSERT_GT(a.mesh.GetNFaces(), 0u);
	const ContactReport r = ClassifyContacts(frieze, a);
	EXPECT_EQ(r.outside, 0u);
	EXPECT_EQ(r.boundaryEdges, 0u);
	std::set<std::string> classes;
	for (const auto &[key, name] : ListedContacts())
		if (r.seen.count(key))
			classes.insert(name);
	EXPECT_EQ(classes, (std::set<std::string> {"C1", "C2", "C4", "C6", "C7", "C9", "C10", "C11", "C12", "C13", "C14",
	                                           "C15", "C16", "C17", "C18", "C19", "C20", "C21", "C22", "C23", "C24",
	                                           "C25"}));
	EXPECT_EQ(CountIn(r.duplicates, "C16"), 12u);
	EXPECT_EQ(CountIn(r.duplicates, "C17"), 4u);
	EXPECT_EQ(CountIn(r.duplicates, "C19"), 4u);
	EXPECT_EQ(CountIn(r.duplicates, "C22"), 16u);
	EXPECT_EQ(CountIn(r.partials, "C18"), 16u);
	EXPECT_EQ(CountIn(r.partials, "C20"), 32u);
	EXPECT_EQ(CountIn(r.partials, "C21"), 32u);
	EXPECT_EQ(CountIn(r.duplicates, "C24"), 2u);
	EXPECT_EQ(CountIn(r.partials, "C23"), 72u);
	EXPECT_EQ(CountIn(r.partials, "C24"), 8u);
	EXPECT_EQ(CountIn(r.partials, "C25"), 32u);
	EXPECT_EQ(r.cornerEdges, 4u);
	EXPECT_EQ(r.returnOuterEdges, 4u);
	EXPECT_EQ(r.returnBackEdges, 4u);
	EXPECT_EQ(r.c16Edges, 30u);
	EXPECT_EQ(r.c17Edges, 10u);
	EXPECT_EQ(r.c19Edges, 10u);
	EXPECT_EQ(r.c21Edges, 8u);
	EXPECT_EQ(r.c22Edges, 40u);
	EXPECT_EQ(r.diagonalEdges, 18u);
	EXPECT_EQ(r.c24Edges, 13u);
	EXPECT_EQ(r.c24Diagonals, 1u);
	EXPECT_EQ(r.nonManifoldEdges, 123u);
	EXPECT_EQ(r.nonManifoldEdges, r.cornerEdges + r.returnOuterEdges + r.returnBackEdges + r.c16Edges + r.c17Edges +
	                                  r.c19Edges + r.c21Edges + r.c22Edges + r.c24Edges);
	EXPECT_EQ(r.c23Vertices, 4u);
	EXPECT_EQ(r.nonManifoldVertices, 4u);
	EXPECT_EQ(r.selfIntersections, 3672u);
	std::printf("assemblage synthetique a frise : %u faces, %zu auto-intersections, %zu aretes non manifold, %zu sommets "
	            "non manifold\n",
	            a.mesh.GetNFaces(), r.selfIntersections, r.nonManifoldEdges, r.nonManifoldVertices);
}

// ===========================================================================
//  Parthenon (lot P7c) : frise de la cella lue au README (section 7.4, registre PA-30 a PA-33)
// ===========================================================================

namespace {

const char *StatusName (MonumentStatus s)
{
	switch (s)
	{
	case MonumentStatus::Read: return "lu";
	case MonumentStatus::Deduced: return "deduit";
	case MonumentStatus::Measured: return "mesure";
	case MonumentStatus::Convention: return "convention";
	case MonumentStatus::Missing: return "manquant";
	case MonumentStatus::Restitution: return "restitution";
	}
	return "?";
}

// Numero de ligne d'un lieu de la forme "<section>, l. <n>", n >= 1 ; 0 si le lieu n'a pas cette forme.
int PlaceLine (const std::string &readme, const std::string &section)
{
	const std::string head = section + ", l. ";
	if (readme.rfind(head, 0) != 0 || readme.size() == head.size() || readme.size() > head.size() + 6)
		return 0;
	int line = 0;
	for (std::size_t k = head.size(); k < readme.size(); ++k)
	{
		if (readme[k] < '0' || readme[k] > '9')
			return 0;
		line = 10 * line + (readme[k] - '0');
	}
	return line;
}

// Valeur, unite (metre ou non), statut, sources et section du lieu d'une valeur du document, en une ligne ; le numero
// de ligne, que toute ecriture du README au-dessus deplace, est remplace par '#' (D-P9-8).
std::string Described (const MonumentValue &v)
{
	std::string out = v.value ? std::to_string(*v.value) : std::string("vide");
	out += v.unit == MonumentUnit::Metre ? " m " : " ? ";
	out += StatusName(v.status);
	out += " [";
	for (const std::string &s : v.sources)
		out += s + ";";
	const std::size_t comma = v.readme.find(", l. ");
	const std::string section = comma == std::string::npos ? v.readme : v.readme.substr(0, comma);
	return out + "] " + (PlaceLine(v.readme, section) > 0 ? section + ", l. #" : v.readme);
}

} // namespace

// PA-30 a PA-33 : les trois hauteurs du README, avec statut, sources et section du lieu (7.4) ; dans le README, la
// frise precede l'assise, qui precede le thranos, a trois lignes distinctes (numeros non figes, D-P9-8) ; la
// conversion les rend telles quelles.
TEST(TEST_cgarchi_classical_monument_cella_frieze, the_parthenon_document_carries_its_frieze)
{
	const MonumentData &d = EmbeddedMonument("temple-parthenon");
	ASSERT_TRUE(d.prostylePorches.frieze.has_value());
	const MonumentCellaFrieze &f = *d.prostylePorches.frieze;
	EXPECT_EQ(Described(f.wallArchitraveHeight), std::to_string(1.043) + " m convention [] §7.4, l. #");
	EXPECT_EQ(Described(f.friezeHeight), std::to_string(1.014) + " m lu [O;] §7.4, l. #");
	EXPECT_EQ(Described(f.thranosHeight), std::to_string(0.352) + " m deduit [] §7.4, l. #");
	const int frieze = PlaceLine(f.friezeHeight.readme, "§7.4"), course = PlaceLine(f.wallArchitraveHeight.readme, "§7.4"),
	          thranos = PlaceLine(f.thranosHeight.readme, "§7.4");
	EXPECT_GT(frieze, 0);
	EXPECT_LT(frieze, course);
	EXPECT_LT(course, thranos);

	const CellaFriezeSettings s = MonumentCellaFriezeSettings(d);
	EXPECT_EQ(std::make_tuple(s.wallArchitraveHeight, s.friezeHeight, s.thranosHeight), std::make_tuple(1.043, 1.014, 0.352));
}

// CE-4 sur les cotes reelles : assise jusqu'au dessus de l'architrave des porches (11,83353), frise a 12,84753,
// thranos a 13,19953 au-dessus du stylobate (plan 4, section 23.3), plus d'un demi-metre sous le dessus de l'anneau.
TEST(TEST_cgarchi_classical_monument_cella_frieze, the_parthenon_frieze_stays_under_the_ring_top)
{
	const MonumentData &d = EmbeddedMonument("temple-parthenon");
	TempleSettings t = MonumentTempleSettings(d);
	t.cellaPlan = MonumentCellaPlanSettings(d);
	t.prostylePorches = MonumentProstylePorchesSettings(d);
	t.cellaFrieze = MonumentCellaFriezeSettings(d);
	const TempleLayout l = LayoutTemple(t);
	ASSERT_TRUE(l.cellaFrieze.has_value() && l.cellaPlan.has_value() && t.entablature.has_value());
	// Cotes au-dessus du stylobate : murs 35,402 ft = 10,7905296 m, puis + 1,043, + 1,014, + 0,352. L'assise conduit au
	// dessus de l'architrave des porches en float (P7-3) : tolerance d'un ulp float a 13 m (9,5e-7).
	constexpr double kFloatUlpAt13m = 1e-6;
	const double z0 = l.cellaPlan->stylobateTop;
	EXPECT_NEAR(l.cellaFrieze->architraveTop - z0, 11.8335296, kFloatUlpAt13m);
	EXPECT_NEAR(l.cellaFrieze->friezeTop - z0, 12.8475296, kFloatUlpAt13m);
	EXPECT_NEAR(l.cellaFrieze->top - z0, 13.1995296, kFloatUlpAt13m);
	const double ringTop = l.entablatureFoot + GreekEntablatureBandBounds(*t.entablature).back();
	EXPECT_GT(ringTop - l.cellaFrieze->top, 0.5);
	std::printf("Parthenon : dessus du thranos %.6f, dessus de l'anneau %.6f, marge %.6f\n", l.cellaFrieze->top, ringTop,
	            ringTop - l.cellaFrieze->top);
	// PA-42 : les trois murs eleves sont pleins ; les deux portes (sol a 2 x 1,1455 ft = 0,6982968 m, linteaux a 10 et
	// 10,05 m du sol) ferment sous le dessus des murs, a 0,0922328 et 0,0422328 m.
	ASSERT_EQ(l.cellaFrieze->crossWalls.size(), 3u);
	ASSERT_EQ(l.cellaPlan->crossWalls.size(), 3u);
	EXPECT_TRUE(l.cellaPlan->crossWalls[0].door && !l.cellaPlan->crossWalls[1].door && l.cellaPlan->crossWalls[2].door);
	EXPECT_NEAR(l.cellaPlan->wallTop - l.cellaPlan->crossWalls[0].lintel, 0.0922328, 1e-6);
	EXPECT_NEAR(l.cellaPlan->wallTop - l.cellaPlan->crossWalls[2].lintel, 0.0422328, 1e-6);
	for (std::size_t i = 0; i < 3; ++i)
	{
		EXPECT_EQ(l.cellaFrieze->crossWalls[i].front, l.cellaPlan->crossWalls[i].front) << i;
		EXPECT_EQ(l.cellaFrieze->crossWalls[i].back, l.cellaPlan->crossWalls[i].back) << i;
		std::printf("Parthenon : mur transversal %zu, Y %.6f a %.6f, eleve de %.6f a %.6f, linteau %.6f\n", i,
		            l.cellaFrieze->crossWalls[i].front, l.cellaFrieze->crossWalls[i].back, l.cellaFrieze->wallTop,
		            l.cellaFrieze->top, l.cellaPlan->crossWalls[i].lintel);
	}
}

// Parthenon sans sa colonnade (partie Interior) : 18 pieces de la frise et 3 murs eleves ajoutes en dernier, boites de
// 8 sommets et 12 faces ; sans l'objet frieze, le meme maillage est un prefixe a 21 parties pres ; l'exterieur en reste
// un a 29 + 21 parties pres. Le Parthenon sans ses plafonds le prolonge de sa colonnade (9 prismes et 46 colonnes, lot P8d).
// Sans frise ni murs eleves, la colonnade, plus haute que les murs, serait refusee (decision D2) : le document sans
// frise est aussi sans colonnade.
TEST(TEST_cgarchi_classical_monument_cella_frieze, the_parthenon_builds_its_frieze_last)
{
	// Sans les plafonds des pteras ni la sima, construits apres la frise (CG-20, CG-23).
	const MonumentData parthenon = MonumentWithoutPart(EmbeddedMonument("temple-parthenon"), MonumentPart::Roof);
	const MonumentData d =
	    MonumentWithoutPart(MonumentWithoutPart(parthenon, MonumentPart::Interior), MonumentPart::Ceilings);
	ASSERT_FALSE(d.present.naosColonnade);
	const MonumentBuild b = BuildMonumentMesh(d);
	ASSERT_TRUE(b.mesh);
	EXPECT_EQ(b.parts.size(), 476u);
	EXPECT_EQ(b.mesh->GetNVertices(), 918210);
	EXPECT_EQ(b.mesh->GetNFaces(), 1818616u);
	std::size_t frieze = 0;
	for (std::size_t i = b.parts.size() >= 21u ? b.parts.size() - 21u : 0u; i < b.parts.size(); ++i)
	{
		const TempleElement e = b.parts[i].address.element;
		frieze += (e == TempleElement::CellaWallArchitrave || e == TempleElement::CellaFrieze ||
		           e == TempleElement::CellaFriezeReturn || e == TempleElement::CellaThranos ||
		           e == TempleElement::CellaThranosReturn || e == TempleElement::CellaRaisedCrossWall) &&
		                  b.parts[i].vertexCount == 8u && b.parts[i].faceCount == 12u
		              ? 1u
		              : 0u;
	}
	EXPECT_EQ(frieze, 21u);
	// Par element : 2 assises des murs, 4 frises (facades avant et arriere, flancs) et 4 retours, 4 thranos et 4 retours,
	// les 3 murs eleves en dernier, d'est en ouest.
	std::map<TempleElement, std::size_t> byElement;
	for (std::size_t i = b.parts.size() >= 21u ? b.parts.size() - 21u : 0u; i < b.parts.size(); ++i)
		++byElement[b.parts[i].address.element];
	EXPECT_EQ(byElement, (std::map<TempleElement, std::size_t> {{TempleElement::CellaWallArchitrave, 2u},
	                                                            {TempleElement::CellaFrieze, 4u},
	                                                            {TempleElement::CellaFriezeReturn, 4u},
	                                                            {TempleElement::CellaThranos, 4u},
	                                                            {TempleElement::CellaThranosReturn, 4u},
	                                                            {TempleElement::CellaRaisedCrossWall, 3u}}));
	for (int k = 0; k < 3; ++k)
		EXPECT_TRUE(Is(b.parts[b.parts.size() - 3u + static_cast<std::size_t>(k)].address,
		               TempleElement::CellaRaisedCrossWall, PeristyleSide::Front, k)) << k;
	{
		MonumentData plain = d;
		plain.prostylePorches.frieze.reset();
		EXPECT_EQ(PrefixMisses(BuildMonumentMesh(plain), b, 21u), "");
	}
	EXPECT_EQ(PrefixMisses(BuildMonumentMesh(MonumentExterior(d)), b, 29u + 21u), "");
	EXPECT_EQ(PrefixMisses(b, BuildMonumentMesh(MonumentWithoutPart(parthenon, MonumentPart::Ceilings)), 9u + 46u), "");
}
