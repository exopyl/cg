#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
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

#include <nlohmann/json.hpp>

#include <cgarchi/classical_greek_cella_plan.h>
#include <cgarchi/classical_greek_doric_column.h>
#include <cgarchi/classical_greek_entablature.h>
#include <cgarchi/classical_greek_prostyle_porches.h>
#include <cgarchi/classical_krepis.h>
#include <cgarchi/classical_monument.h>
#include <cgarchi/classical_monument_data.h>
#include <cgarchi/classical_temple.h>
#include <cgarchi/classical_temple_detail.h>
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/mesh_validation.h"
#include "greek_doric_test_support.h"
#include "monument_cella_plan_document.h"

// ===========================================================================
//  Cella generalisee et porches prostyles dans le format "monument/v25" et
//  dans le temple (lot P6c) ; cella et porches du Parthenon (lot P6d)
// ===========================================================================
//
// Donnees :
//   - le document synthetique CellaPlanDocument (monument_cella_plan_document.h) :
//     le temple d'Hephaistos sans sa cella in antis, avec une cella generalisee
//     et deux porches prostyles, valeurs dyadiques ;
//   - un temple dyadique (DyadicTemple) : stylobate 24 x 60, haut de 0,5 ;
//     peristyle 5 x 13, entraxes 5,5 et 4,5 (axes d'angle en X = +-11,
//     Y = +-27) ; colonne lisse de pied 0,5 et d'abaque 0,625 (demi-cotes),
//     haute de 8,25 ; avec un entablement, neuf bandes de 0,25 (dessus de
//     l'anneau a 8,75 + 2,25 = 11) et face interieure a 0,75 (anneau interieur
//     10,25 x 26,25) ; le plan et les porches du jeu d'essai des modules
//     (degre inferieur 9,75 x [-26, 26], dessus des murs 9,5, antes de 7,75 a
//     9,375, porche avant a 1,25 du degre superieur, poutre de 1 de profondeur) ;
//   - le Parthenon embarque : README sections 7.1, 7.2 et 7.4 (decision P6-15),
//     est = avant ; cotes de [P] en pieds (PA-3), les autres en metres.
// Les gardes strictes sont eprouvees a egalite (refus) et a un pas dyadique du
// cote de l'acceptation. Les valeurs attendues sont ecrites a la main, jamais
// recalculees par une expression du test.
//
// Une cote en pieds est attendue comme un produit seul par kMonumentFoot (PA-3),
// celui de MonumentMetres : c'est la seule expression admise dans une valeur
// attendue.
//
// Tolerance kCapitalTolerance (1e-12 m) : hauteur du chapiteau reduit, somme de
// quatre produits inexacts, et saillie de l'abaque, difference de deux demis, contre
// leur valeur ecrite. Tolerance kPrinted (1e-6 m) : cotes de la disposition du
// Parthenon, ecrites a six decimales.

using namespace cgarchi::classical;
using cgarchi_test::CellaPlanDocument;
using cgarchi_test::SyntheticCount;
using cgarchi_test::SyntheticLength;
using cgarchi_test::SyntheticMissingLength;
using nlohmann::json;

namespace {

constexpr double kCapitalTolerance = 1e-12;
constexpr double kPrinted = 1e-6;

MonumentData Parse (const json &doc)
{
	return ParseMonument(doc.dump());
}

const MonumentData &Synthetic ()
{
	static const MonumentData data = Parse(CellaPlanDocument());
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

// Vide si le document modifie par `edit` est refuse avec "monument/v25 <path> : <motif>" ; sinon l'ecart.
std::string EditRefusalMisses (const std::function<void (json &)> &edit, const std::string &path, const std::string &motif)
{
	json doc = CellaPlanDocument();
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

// Temple du document synthetique, construit une fois, et son exterieur.
const MonumentBuild &SyntheticBuild ()
{
	static const MonumentBuild build = BuildMonumentMesh(Synthetic());
	return build;
}

// --- Temple dyadique --------------------------------------------------------

// Colonne lisse, haute de 8,25, chapiteau du jeu d'essai de la colonne dorique.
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

// Colonne a large abaque : demi-cote 0,375 + 1,125 = 1,5, pied de demi-cote 0,5.
GreekDoricColumnSettings WideAbacusColumn ()
{
	GreekDoricColumnSettings s = Column(1.0, 0.75);
	s.abacusProjection = 1.125;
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

TempleSettings DyadicTemple (bool entablature)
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
};

struct Assembly
{
	Mesh mesh;
	std::vector<int> owner;   // etiquette de chaque face
};

// Etiquette d'une partie du temple, -1 hors de l'assemblage (stylobate, cella generalisee, porches).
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

// Liste fermee : TE5 (C1, C2, C4, C6, C7) etendue par CG-8 et CG-13 (C9 a C15), plan a deux degres.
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
	};
	for (const int tag : {kSideWall, kFirstDoorWall, kOtherDoorWall, kSolidWall, kAnta})
		listed[{top, tag, 2}] = "C2";
	return listed;
}

struct ContactReport
{
	std::map<ContactKey, std::size_t> seen;
	std::size_t outside = 0;
	std::size_t nonManifoldEdges = 0, cornerEdges = 0, returnOuterEdges = 0, returnBackEdges = 0;
	std::size_t nonManifoldVertices = 0, boundaryEdges = 0;
};

// Recouvrements classes par paire d'etiquettes et axe ; aretes non manifold classees par position (CG-8 : coins des
// murs extremes ; CG-13 : angles exterieurs du PI, bouts des retours sur le dos des antes).
ContactReport ClassifyContacts (const CellaPlanLayout &plan, const ProstylePorchesLayout &layout, const Assembly &a)
{
	MeshValidationOptions options;
	options.maxRecordsPerKind = a.mesh.GetNFaces();
	const MeshValidationReport r = ValidateMesh(a.mesh, options);
	EXPECT_TRUE(r.selfIntersectionChecked);
	EXPECT_FALSE(r.selfIntersectionTruncated);
	const std::map<ContactKey, const char *> listed = ListedContacts();
	const auto f = [](double v) { return static_cast<float>(v); };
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
			const bool alongX = p[1] == q[1] && p[2] == q[2] && p[0] != q[0];
			if (vertical && either(p[0], f(plan.naos.inner)) &&
			    (p[1] == f(plan.crossWalls.front().front) || p[1] == f(plan.crossWalls.back().back)))
				++c.cornerEdges;
			else if (vertical && either(p[0], f(layout.returnOuter)) &&
			         (p[1] == f(layout.front.inner) || p[1] == f(layout.back.inner)) &&
			         std::min(p[2], q[2]) == f(layout.foot) && std::max(p[2], q[2]) == f(layout.top))
				++c.returnOuterEdges;
			else if (alongX && p[2] == f(layout.foot) &&
			         (p[1] == f(layout.front.returnEnd) || p[1] == f(layout.back.returnEnd)) &&
			         std::min(std::abs(p[0]), std::abs(q[0])) == f(layout.returnInner) &&
			         std::max(std::abs(p[0]), std::abs(q[0])) == f(layout.returnOuter) && (p[0] < 0.0f) == (q[0] < 0.0f))
				++c.returnBackEdges;
			continue;
		}
		if (rec.kind == MeshDefect::NonManifoldVertex)
		{
			++c.nonManifoldVertices;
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
	c.boundaryEdges = r.Count(MeshDefect::BoundaryEdge);
	for (std::size_t kind = 0; kind < kMeshDefectCount; ++kind)
		if (r.counts[kind] != 0)
			std::printf("  %s : %zu\n", MeshDefectName(static_cast<MeshDefect>(kind)), r.counts[kind]);
	return c;
}

} // namespace

// Lecture : les deux blocs, dans le repere du README, listes et objets facultatifs compris.
TEST(TEST_cgarchi_classical_monument_cella_plan, the_generalized_cella_blocks_are_read_in_the_readme_frame)
{
	const MonumentData &d = Synthetic();
	EXPECT_TRUE(d.present.cellaPlan);
	EXPECT_TRUE(d.present.prostylePorches);
	EXPECT_FALSE(d.present.cella);
	const MonumentCellaPlan &c = d.cellaPlan;
	ASSERT_EQ(c.stepHeights.size(), 2u);
	EXPECT_EQ(c.stepHeights[0].value, 0.125);
	EXPECT_EQ(c.stepHeights[1].value, 0.25);
	ASSERT_EQ(c.treads.size(), 1u);
	EXPECT_EQ(c.treads[0].east.value, 0.25);
	EXPECT_EQ(c.treads[0].west.value, 0.375);
	EXPECT_EQ(c.treads[0].flank.value, 0.125);
	EXPECT_EQ(c.pteronEast.value, 4.5);
	EXPECT_EQ(c.pteronWest.value, 4.25);
	EXPECT_EQ(c.eastWallPosition.value, 4.5);
	EXPECT_EQ(c.westWallPosition.value, 4.0);
	ASSERT_EQ(c.crossWalls.size(), 3u);
	ASSERT_TRUE(c.crossWalls[0].door.has_value());
	EXPECT_EQ(c.crossWalls[0].door->width.value, 2.5);
	EXPECT_EQ(c.crossWalls[0].door->lintelHeight.value, 5.0);
	EXPECT_FALSE(c.crossWalls[1].door.has_value());
	EXPECT_EQ(c.crossWalls[1].thickness.value, 0.75);
	ASSERT_TRUE(c.crossWalls[2].door.has_value());
	EXPECT_EQ(c.crossWalls[2].door->width.value, 2.0);
	ASSERT_EQ(c.roomLengths.size(), 1u);
	EXPECT_EQ(c.roomLengths[0].value, 7.5);
	EXPECT_EQ(c.deducedRoom.value, 2.0);
	EXPECT_EQ(c.naosRoom.value, 1.0);
	ASSERT_TRUE(c.antae.has_value());
	EXPECT_EQ(c.antae->headLength.value, 1.25);
	EXPECT_EQ(c.wallTop.status, MonumentStatus::Convention);
	EXPECT_EQ(c.wallTop.readme, cgarchi_test::kSyntheticPlace);

	const MonumentProstylePorches &p = d.prostylePorches;
	EXPECT_EQ(p.east.columnCount.value, 4.0);
	EXPECT_EQ(p.east.meanSpacing.value, 2.5);
	EXPECT_EQ(p.west.columnCount.value, 3.0);
	EXPECT_EQ(p.west.meanSpacing.status, MonumentStatus::Missing);
	EXPECT_FALSE(p.west.meanSpacing.value.has_value());
	EXPECT_EQ(p.west.endSpacing.value, 2.75);
	EXPECT_EQ(p.west.column.abacus.value, 0.6875);
	EXPECT_EQ(p.east.column.fluteCount.value, 16.0);
	EXPECT_EQ(p.architraveDepth.value, 1.0);

	// Sans antes : lu, objet facultatif absent.
	json noAntae = CellaPlanDocument();
	noAntae["cellaPlan"].erase("antae");
	noAntae.erase("prostylePorches");
	EXPECT_FALSE(Parse(noAntae).cellaPlan.antae.has_value());
}

// Refus du lecteur, chemin indice nomme.
TEST(TEST_cgarchi_classical_monument_cella_plan, a_malformed_generalized_cella_block_is_refused_by_indexed_name)
{
	EXPECT_EQ(RefusalOf(CellaPlanDocument()), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["cellaPlan"]["extra"] = 1; }, "cellaPlan.extra", "unknown field"), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["cellaPlan"]["stepHeights"] = SyntheticLength(0.5); }, "cellaPlan.stepHeights",
	                  "expected an array"), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["cellaPlan"]["stepHeights"][1] = 0.25; }, "cellaPlan.stepHeights[1]",
	                  "expected an object"), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["cellaPlan"]["crossWalls"][1] = 3; }, "cellaPlan.crossWalls[1]",
	                  "expected an object"), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["cellaPlan"]["crossWalls"][0]["door"]["height"] = SyntheticLength(1.0); },
	                  "cellaPlan.crossWalls[0].door.height", "unknown field"), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["cellaPlan"]["crossWalls"][2]["door"] = 1; }, "cellaPlan.crossWalls[2].door",
	                  "expected an object"), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["cellaPlan"]["treads"][0]["east"]["unit"] = "1"; },
	                  "cellaPlan.treads[0].east.unit", ""), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["cellaPlan"]["deducedRoom"]["unit"] = "m"; }, "cellaPlan.deducedRoom.unit", ""), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["cellaPlan"]["antae"].erase("headLength"); }, "cellaPlan.antae.headLength",
	                  "required field is missing"), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["cellaPlan"]["roomLengths"] = json::object(); }, "cellaPlan.roomLengths",
	                  "expected an array"), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["prostylePorches"].erase("east"); }, "prostylePorches.east",
	                  "required field is missing"), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["prostylePorches"]["west"]["column"]["extra"] = 1; },
	                  "prostylePorches.west.column.extra", "unknown field"), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["prostylePorches"]["east"]["column"] = 2; }, "prostylePorches.east.column",
	                  "expected an object"), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d.erase("cellaPlan"); }, "prostylePorches", "requires block \"cellaPlan\""), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["cella"] = json::parse(std::string(cgarchi::TempleHephaistosJson()))["cella"]; },
	                  "cellaPlan", "excludes block \"cella\""), "");
}

// Conversion de la cella generalisee : est -> avant, ouest -> arriere, flanc -> cote ; salle deduite inseree a son
// rang ; naos au rang 0.
TEST(TEST_cgarchi_classical_monument_cella_plan, the_cella_plan_converts_east_to_front_and_inserts_the_deduced_room)
{
	ASSERT_EQ(ThrownBy([] { MonumentCellaPlanSettings(Synthetic()); }), "");
	const CellaPlanSettings s = MonumentCellaPlanSettings(Synthetic());
	EXPECT_EQ(s.stepHeights, (std::vector<double> {0.125, 0.25}));
	ASSERT_EQ(s.treads.size(), 1u);
	EXPECT_EQ(s.treads[0].front, 0.25);
	EXPECT_EQ(s.treads[0].back, 0.375);
	EXPECT_EQ(s.treads[0].side, 0.125);
	EXPECT_EQ(s.frontPteron, 4.5);
	EXPECT_EQ(s.backPteron, 4.25);
	EXPECT_EQ(s.wallRetreat, 0.25);
	EXPECT_EQ(s.sideWallThickness, 0.75);
	EXPECT_EQ(s.sideWallSpan, 6.0);
	EXPECT_EQ(s.wallTop, 6.375);
	EXPECT_EQ(s.frontWallPosition, 4.5);
	EXPECT_EQ(s.backWallPosition, 4.0);
	ASSERT_EQ(s.crossWalls.size(), 3u);
	EXPECT_EQ(s.crossWalls[0].thickness, 1.0);
	ASSERT_TRUE(s.crossWalls[0].door.has_value());
	EXPECT_EQ(s.crossWalls[0].door->width, 2.5);
	EXPECT_EQ(s.crossWalls[0].door->lintelHeight, 5.0);
	EXPECT_EQ(s.crossWalls[1].thickness, 0.75);
	EXPECT_FALSE(s.crossWalls[1].door.has_value());
	ASSERT_TRUE(s.crossWalls[2].door.has_value());
	EXPECT_EQ(s.crossWalls[2].door->width, 2.0);
	EXPECT_EQ(s.crossWalls[2].door->lintelHeight, 4.5);
	EXPECT_EQ(s.roomLengths, (std::vector<std::optional<double>> {7.5, std::nullopt}));
	EXPECT_EQ(s.naosRoom, 0u);
	ASSERT_TRUE(s.antae.has_value());
	EXPECT_EQ(s.antae->innerProjection, 0.25);
	EXPECT_EQ(s.antae->outerProjection, 0.125);
	EXPECT_EQ(s.antae->headLength, 1.25);

	// Salle deduite au premier rang, naos au second ; rang au-dela des salles refuse (la salle deduite au dernier rang est
	// le document lui-meme, accepte ci-dessus).
	MonumentData first = Synthetic();
	first.cellaPlan.deducedRoom.value = 1.0;
	first.cellaPlan.naosRoom.value = 2.0;
	const CellaPlanSettings f = MonumentCellaPlanSettings(first);
	EXPECT_EQ(f.roomLengths, (std::vector<std::optional<double>> {std::nullopt, 7.5}));
	EXPECT_EQ(f.naosRoom, 1u);
	MonumentData beyond = Synthetic();
	beyond.cellaPlan.deducedRoom.value = 3.0;
	EXPECT_NE(ThrownBy([&] { MonumentCellaPlanSettings(beyond); }).find("'cellaPlan.deducedRoom'"), std::string::npos);

	// Valeur manquante : refus nomme, chemin indice.
	MonumentData missing = Synthetic();
	MakeMissing(missing.cellaPlan.stepHeights[1]);
	EXPECT_NE(ThrownBy([&] { MonumentCellaPlanSettings(missing); }).find("'cellaPlan.stepHeights[1]'"), std::string::npos);
	MonumentData noDoor = Synthetic();
	MakeMissing(noDoor.cellaPlan.crossWalls[2].door->lintelHeight);
	EXPECT_NE(ThrownBy([&] { MonumentCellaPlanSettings(noDoor); }).find("'cellaPlan.crossWalls[2].door.lintelHeight'"),
	          std::string::npos);
	MonumentData absent = Synthetic();
	absent.present.cellaPlan = false;
	EXPECT_NE(ThrownBy([&] { MonumentCellaPlanSettings(absent); }).find("'cellaPlan'"), std::string::npos);
}

// Conversion des porches : colonnes reduites de la colonne du peristyle (CE-16/17), entraxe du milieu lu seulement
// avec au moins quatre colonnes.
TEST(TEST_cgarchi_classical_monument_cella_plan, the_prostyle_porches_convert_with_scaled_columns_and_skip_an_unused_mean_spacing)
{
	ASSERT_EQ(ThrownBy([] { MonumentProstylePorchesSettings(Synthetic()); }), "");
	const ProstylePorchesSettings s = MonumentProstylePorchesSettings(Synthetic());
	EXPECT_EQ(s.front.columnCount, 4u);
	EXPECT_EQ(s.front.endSpacing, 2.0);
	EXPECT_EQ(s.front.meanSpacing, 2.5);
	EXPECT_EQ(s.front.axisPosition, 1.0);
	EXPECT_EQ(s.back.columnCount, 3u);
	EXPECT_EQ(s.back.endSpacing, 2.75);
	EXPECT_EQ(s.back.meanSpacing, 0.0);
	EXPECT_EQ(s.back.axisPosition, 1.0);
	EXPECT_EQ(s.architraveHeight, 0.75);
	EXPECT_EQ(s.architraveDepth, 1.0);

	const GreekDoricColumnSettings peristyle = MonumentColumnSettings(Synthetic(), false);
	const GreekDoricColumnSettings &front = s.front.column;
	EXPECT_EQ(front.height, 6.0);
	EXPECT_EQ(front.lowerDiameter, 0.75);
	EXPECT_EQ(front.upperDiameter, 0.5625);
	EXPECT_EQ(front.fluteCount, 16);
	EXPECT_EQ(front.abacusProjection, 0.09375);   // 0,75 / 2 - 0,5625 / 2
	double capital = front.hypotrachelionHeight + front.echinusHeight + front.abacusHeight;
	for (const GreekDoricAnnulet &a : front.annulets)
		capital += a.height;
	EXPECT_NEAR(capital, 0.375, kCapitalTolerance);
	EXPECT_NEAR(front.entasisSagitta / peristyle.entasisSagitta, front.lowerDiameter / peristyle.lowerDiameter, 1e-15);
	double peristyleCapital = peristyle.hypotrachelionHeight + peristyle.echinusHeight + peristyle.abacusHeight;
	for (const GreekDoricAnnulet &a : peristyle.annulets)
		peristyleCapital += a.height;
	EXPECT_NEAR(front.entasisHeight / peristyle.entasisHeight, (6.0 - 0.375) / (peristyle.height - peristyleCapital),
	            1e-15);
	const GreekDoricColumnSettings &back = s.back.column;
	EXPECT_EQ(back.lowerDiameter, 0.6875);
	EXPECT_EQ(back.upperDiameter, 0.5);
	EXPECT_EQ(back.abacusProjection, 0.09375);   // 0,6875 / 2 - 0,5 / 2

	// Entraxe du milieu manquant avec quatre colonnes : refus nomme ; avec trois, ignore.
	MonumentData eastMissing = Synthetic();
	MakeMissing(eastMissing.prostylePorches.east.meanSpacing);
	EXPECT_NE(ThrownBy([&] { MonumentProstylePorchesSettings(eastMissing); }).find("'prostylePorches.east.meanSpacing'"),
	          std::string::npos);
	MonumentData westFour = Synthetic();
	westFour.prostylePorches.west.columnCount.value = 4.0;
	EXPECT_NE(ThrownBy([&] { MonumentProstylePorchesSettings(westFour); }).find("'prostylePorches.west.meanSpacing'"),
	          std::string::npos);
	MonumentData noFlutes = Synthetic();
	MakeMissing(noFlutes.prostylePorches.west.column.fluteCount);
	EXPECT_NE(ThrownBy([&] { MonumentProstylePorchesSettings(noFlutes); }).find("'prostylePorches.west.column.fluteCount'"),
	          std::string::npos);
	// Deux longueurs de colonne manquantes : le refus nomme la premiere dans l'ordre du document, porches comme interieur.
	MonumentData twoMissing = Synthetic();
	MakeMissing(twoMissing.prostylePorches.east.column.lowerDiameter);
	MakeMissing(twoMissing.prostylePorches.east.column.abacus);
	EXPECT_NE(ThrownBy([&] { MonumentProstylePorchesSettings(twoMissing); }).find("'prostylePorches.east.column.lowerDiameter'"),
	          std::string::npos);
	MonumentData interior = HephaistosMonument();
	MakeMissing(interior.interior.lowerColumnLowerDiameter);
	MakeMissing(interior.interior.lowerAbacus);
	EXPECT_NE(ThrownBy([&] { MonumentInteriorSettings(interior); }).find("'interior.lowerColumnLowerDiameter'"),
	          std::string::npos);
	MonumentData absent = Synthetic();
	absent.present.prostylePorches = false;
	EXPECT_NE(ThrownBy([&] { MonumentProstylePorchesSettings(absent); }).find("'prostylePorches'"), std::string::npos);
}

// Mode partiel : parties Cella et Porches portees par `cellaPlan` et `prostylePorches`, cles consommees, retrait d'une
// partie, exterieur prefixe du temple complet, exclusivite.
TEST(TEST_cgarchi_classical_monument_cella_plan, partial_mode_routes_the_generalized_cella_and_its_porches)
{
	const MonumentData &d = Synthetic();
	const auto report = ReportMonumentParts(d);
	EXPECT_EQ(ReportOf(report, MonumentPart::Cella).state, MonumentPartState::Built);
	EXPECT_EQ(ReportOf(report, MonumentPart::Porches).state, MonumentPartState::Built);
	EXPECT_EQ(ReportOf(report, MonumentPart::Interior).state, MonumentPartState::Absent);
	EXPECT_TRUE(MissingMonumentKeys(d, MonumentPart::Cella).empty());
	EXPECT_TRUE(MissingMonumentKeys(d, MonumentPart::Porches).empty());

	// Quatre colonnes a l'ouest : l'entraxe du milieu, manquant, devient consomme ; porches incomplets, plan construit.
	MonumentData westFour = d;
	westFour.prostylePorches.west.columnCount.value = 4.0;
	EXPECT_EQ(MissingMonumentKeys(westFour, MonumentPart::Porches),
	          std::vector<std::string> {"prostylePorches.west.meanSpacing"});
	EXPECT_EQ(ReportOf(ReportMonumentParts(westFour), MonumentPart::Porches).state, MonumentPartState::Incomplete);
	// Porches incomplets non convertis : leur conversion refuserait l'entraxe manquant.
	MonumentBuild noPorches;
	EXPECT_EQ(ThrownBy([&] { noPorches = BuildMonumentMesh(westFour); }), "");
	EXPECT_EQ(CountOf(noPorches.parts, TempleElement::CellaStep), 2u);

	// Degre manquant : cella incomplete, cle indicee ; porches bloques par la cella.
	MonumentData noStep = d;
	MakeMissing(noStep.cellaPlan.stepHeights[1]);
	EXPECT_EQ(MissingMonumentKeys(noStep, MonumentPart::Cella), std::vector<std::string> {"cellaPlan.stepHeights[1]"});
	const auto blocked = ReportMonumentParts(noStep);
	EXPECT_EQ(ReportOf(blocked, MonumentPart::Cella).state, MonumentPartState::Incomplete);
	EXPECT_EQ(ReportOf(blocked, MonumentPart::Porches).state, MonumentPartState::Blocked);
	EXPECT_TRUE(ReportOf(blocked, MonumentPart::Porches).blockedBy == std::optional<MonumentPart>(MonumentPart::Cella));
	MonumentData noLintel = d;
	MakeMissing(noLintel.cellaPlan.crossWalls[0].door->lintelHeight);
	EXPECT_EQ(MissingMonumentKeys(noLintel, MonumentPart::Cella),
	          std::vector<std::string> {"cellaPlan.crossWalls[0].door.lintelHeight"});
	MonumentData noColumnHeight = d;
	MakeMissing(noColumnHeight.prostylePorches.east.column.height);
	EXPECT_EQ(MissingMonumentKeys(noColumnHeight, MonumentPart::Porches),
	          std::vector<std::string> {"prostylePorches.east.column.height"});

	// Retrait : les porches seuls ; la cella emporte les porches qui la demandent ; l'exterieur de meme.
	const MonumentData withoutPorches = MonumentWithoutPart(d, MonumentPart::Porches);
	EXPECT_TRUE(withoutPorches.present.cellaPlan);
	EXPECT_FALSE(withoutPorches.present.prostylePorches);
	const MonumentData withoutCella = MonumentWithoutPart(d, MonumentPart::Cella);
	EXPECT_FALSE(withoutCella.present.cellaPlan);
	EXPECT_FALSE(withoutCella.present.prostylePorches);
	const MonumentData exterior = MonumentExterior(d);
	EXPECT_FALSE(exterior.present.cellaPlan);
	EXPECT_FALSE(exterior.present.prostylePorches);
	EXPECT_EQ(ReportOf(ReportMonumentParts(exterior), MonumentPart::Cella).state, MonumentPartState::Absent);

	// L'exterieur est un prefixe du temple complet : memes parties, memes sommets, memes faces.
	const MonumentBuild &full = SyntheticBuild();
	const MonumentBuild outside = BuildMonumentMesh(exterior);
	ASSERT_LT(outside.parts.size(), full.parts.size());
	EXPECT_EQ(full.parts.size() - outside.parts.size(), 11u + 6u + 7u);
	for (std::size_t i = 0; i < outside.parts.size(); ++i)
		ASSERT_TRUE(Is(outside.parts[i].address, full.parts[i].address.element, full.parts[i].address.side,
		               full.parts[i].address.index) &&
		            outside.parts[i].firstFace == full.parts[i].firstFace &&
		            outside.parts[i].faceCount == full.parts[i].faceCount)
			<< "partie " << i;
	const std::vector<float> &a = outside.mesh->GetVertices();
	const std::vector<float> &b = full.mesh->GetVertices();
	ASSERT_LT(a.size(), b.size());
	EXPECT_TRUE(std::equal(a.begin(), a.end(), b.begin()));
	std::size_t differentFaces = 0;
	for (unsigned f = 0; f < outside.mesh->GetNFaces(); ++f)
		for (unsigned j = 0; j < 3; ++j)
			differentFaces += outside.mesh->GetFaceVertex(f, j) != full.mesh->GetFaceVertex(f, j);
	EXPECT_EQ(differentFaces, 0u);
	std::printf("temple synthetique : %u sommets, %u faces, %zu parties ; exterieur : %u faces, %zu parties\n",
	            full.mesh->GetNVertices(), full.mesh->GetNFaces(), full.parts.size(), outside.mesh->GetNFaces(),
	            outside.parts.size());

	// Exclusivite : la cella in antis et la cella generalisee ensemble sont refusees par le rapport.
	MonumentData both = d;
	both.present.cella = true;
	both.cella = HephaistosMonument().cella;
	EXPECT_NE(ThrownBy([&] { ReportMonumentParts(both); }).find("'cellaPlan' et 'cella' s'excluent"), std::string::npos);
}

// Sans colonnes : la cella generalisee pose sur la krepis seule, ses pieces apres les degres ; porches bloques.
TEST(TEST_cgarchi_classical_monument_cella_plan, without_columns_the_cella_plan_is_built_on_the_krepis)
{
	const MonumentData noColumns = MonumentWithoutPart(Synthetic(), MonumentPart::Columns);
	const MonumentBuild b = BuildMonumentMesh(noColumns);
	EXPECT_EQ(ReportOf(b.report, MonumentPart::Cella).state, MonumentPartState::Built);
	EXPECT_EQ(ReportOf(b.report, MonumentPart::Porches).state, MonumentPartState::Blocked);
	const CellaPlanLayout plan =
		LayoutGreekCellaPlan(MonumentCellaPlanSettings(noColumns), LayoutKrepis(MonumentKrepisSettings(noColumns)));
	const std::vector<CellaPlanPiece> pieces = BuildGreekCellaPlanPieces(plan);
	ASSERT_EQ(pieces.size(), 11u);
	ASSERT_GE(b.parts.size(), pieces.size());
	const std::size_t first = b.parts.size() - pieces.size();
	for (std::size_t i = 0; i < first; ++i)
		EXPECT_EQ(b.parts[i].address.element, TempleElement::KrepisStep) << i;
	for (std::size_t i = 0; i < pieces.size(); ++i)
	{
		const TempleAddress expected = TempleAddressOf(pieces[i]);
		EXPECT_TRUE(Is(b.parts[first + i].address, expected.element, expected.side, expected.index)) << i;
		EXPECT_EQ(b.parts[first + i].faceCount, pieces[i].mesh->GetNFaces()) << i;
	}
}

// Adresses des pieces (DG-4) et cablage du temple : pieces du plan, puis de l'architrave des porches, puis colonnes
// avant et arriere, apres toutes les autres parties.
TEST(TEST_cgarchi_classical_monument_cella_plan, the_temple_wires_the_plan_and_porch_pieces_after_the_other_parts)
{
	const auto address = [](CellaPlanElement e, PeristyleSide side, int index) {
		CellaPlanPiece p;
		p.element = e;
		p.side = side;
		p.index = index;
		return TempleAddressOf(p);
	};
	const TempleAddress step = address(CellaPlanElement::Step, PeristyleSide::Front, 1);
	EXPECT_TRUE(Is(step, TempleElement::CellaStep, PeristyleSide::Front, 1));
	const TempleAddress side = address(CellaPlanElement::SideWall, PeristyleSide::Right, 0);
	EXPECT_TRUE(Is(side, TempleElement::LongWall, PeristyleSide::Right, 0));
	const TempleAddress cross = address(CellaPlanElement::CrossWall, PeristyleSide::Front, 2);
	EXPECT_TRUE(Is(cross, TempleElement::CrossWall, PeristyleSide::Front, 2));
	const TempleAddress anta = address(CellaPlanElement::Anta, PeristyleSide::Back, 1);
	EXPECT_TRUE(Is(anta, TempleElement::Anta, PeristyleSide::Back, 1));
	ProstylePorchPiece facade;
	facade.element = ProstylePorchElement::FacadeArchitrave;
	facade.side = PeristyleSide::Back;
	EXPECT_TRUE(Is(TempleAddressOf(facade), TempleElement::PorchArchitrave, PeristyleSide::Back, 0));
	ProstylePorchPiece ret;
	ret.element = ProstylePorchElement::ReturnArchitrave;
	ret.side = PeristyleSide::Front;
	ret.index = 1;
	EXPECT_TRUE(Is(TempleAddressOf(ret), TempleElement::PorchArchitraveReturn, PeristyleSide::Front, 1));

	const MonumentData &d = Synthetic();
	const MonumentBuild &b = SyntheticBuild();
	const CellaPlanLayout plan = LayoutGreekCellaPlan(MonumentCellaPlanSettings(d), LayoutKrepis(MonumentKrepisSettings(d)));
	const ProstylePorchesLayout porches = LayoutGreekProstylePorches(MonumentProstylePorchesSettings(d), plan);
	std::vector<TempleAddress> expected;
	std::vector<unsigned> faces;
	for (const CellaPlanPiece &p : BuildGreekCellaPlanPieces(plan))
	{
		expected.push_back(TempleAddressOf(p));
		faces.push_back(p.mesh->GetNFaces());
	}
	for (const ProstylePorchPiece &p : BuildGreekProstylePorchPieces(porches))
	{
		expected.push_back(TempleAddressOf(p));
		faces.push_back(p.mesh->GetNFaces());
	}
	for (int i = 0; i < 4; ++i)
		expected.push_back({TempleElement::PorchColumn, PeristyleSide::Front, i});
	for (int i = 0; i < 3; ++i)
		expected.push_back({TempleElement::PorchColumn, PeristyleSide::Back, i});
	ASSERT_EQ(expected.size(), 11u + 6u + 7u);
	ASSERT_GE(b.parts.size(), expected.size());
	const std::size_t first = b.parts.size() - expected.size();
	for (std::size_t i = 0; i < expected.size(); ++i)
	{
		EXPECT_TRUE(Is(b.parts[first + i].address, expected[i].element, expected[i].side, expected[i].index)) << i;
		if (i < faces.size())
			EXPECT_EQ(b.parts[first + i].faceCount, faces[i]) << i;
	}
	// Colonnes des porches : pied sur le sol de la cella, a l'axe place.
	for (std::size_t i = 0; i < porches.columns.size(); ++i)
	{
		const TempleMeshPart &part = b.parts[first + 17 + i];
		float lo = std::numeric_limits<float>::max();
		for (unsigned v = part.firstVertex; v < part.firstVertex + part.vertexCount; ++v)
		{
			float q[3];
			b.mesh->GetVertex(v, q);
			lo = std::min(lo, q[2]);
		}
		EXPECT_EQ(lo, static_cast<float>(plan.floor)) << i;
	}
	for (std::size_t i = 0; i < first; ++i)
	{
		const TempleElement e = b.parts[i].address.element;
		EXPECT_TRUE(e == TempleElement::KrepisStep || e == TempleElement::Column || e == TempleElement::Entablature ||
		            e == TempleElement::Triglyph || e == TempleElement::Regula || e == TempleElement::Mutule ||
		            e == TempleElement::RakingCornice || e == TempleElement::Roof)
			<< i;
	}
}

// Decision P6-2 et registre CE-9 : la cella generalisee exclut la cella in antis ; ni elle ni ses porches ne prennent
// de raffinement ; les porches demandent la cella generalisee.
TEST(TEST_cgarchi_classical_monument_cella_plan, the_temple_refuses_mixing_the_generalized_cella_with_the_cella_or_refinements)
{
	EXPECT_EQ(TempleRefusal(DyadicTemple(true)), "");
	EXPECT_EQ(TempleRefusal(DyadicTemple(false)), "");

	TempleSettings both = DyadicTemple(false);
	both.cella = CellaSettings {};
	EXPECT_EQ(TempleRefusalMisses(both, "cellaPlan", "s'excluent"), "");

	TempleSettings refinedPorches = DyadicTemple(false);
	refinedPorches.refinement = cgarchi_test::SyntheticRefinementSettings();
	EXPECT_EQ(TempleRefusalMisses(refinedPorches, "prostylePorches", "CE-9"), "");
	TempleSettings refinedPlan = DyadicTemple(false);
	refinedPlan.prostylePorches.reset();
	refinedPlan.refinement = cgarchi_test::SyntheticRefinementSettings();
	EXPECT_EQ(TempleRefusalMisses(refinedPlan, "cellaPlan", "CE-9"), "");

	TempleSettings orphan = DyadicTemple(false);
	orphan.cellaPlan.reset();
	EXPECT_EQ(TempleRefusalMisses(orphan, "prostylePorches", "demande la cella generalisee ('cellaPlan')"), "");
}

// CE-4 etendue : degre inferieur hors des colonnes du peristyle ; avec un entablement, strictement dans la face
// interieure de l'anneau, dessus des murs sous le dessus de l'anneau. Egalite refusee, pas dyadique accepte.
TEST(TEST_cgarchi_classical_monument_cella_plan, the_temple_keeps_the_plan_off_the_peristyle_and_inside_the_ring)
{
	const TempleSettings with = DyadicTemple(true);
	ASSERT_EQ(GreekEntablatureBandBounds(*with.entablature).back(), 2.25);
	const TempleLayout base = LayoutTemple(with);
	ASSERT_EQ(base.entablatureFoot, 8.75);
	ASSERT_TRUE(base.cellaPlan.has_value());
	ASSERT_EQ(base.cellaPlan->halfWidth, 9.75);
	ASSERT_EQ(base.cellaPlan->back, 26.0);

	// Colonnes du peristyle (X = +-11, demi-cote 0,625) : demi-largeur 10,375 refusee, 10,25 acceptee (sans anneau).
	TempleSettings touching = DyadicTemple(false);
	touching.cellaPlan->wallRetreat = 0.875;
	EXPECT_EQ(TempleRefusalMisses(touching, "cellaPlan", "au contact d'une colonne du peristyle"), "");
	TempleSettings near = DyadicTemple(false);
	near.cellaPlan->wallRetreat = 0.75;
	EXPECT_EQ(TempleRefusal(near), "");

	// Anneau interieur 10,25 x 26,25 : demi-largeur, face arriere et face avant a egalite refusees.
	TempleSettings wide = DyadicTemple(true);
	wide.cellaPlan->wallRetreat = 0.75;
	EXPECT_EQ(TempleRefusalMisses(wide, "cellaPlan", "face interieure de l'anneau"), "");
	TempleSettings narrower = DyadicTemple(true);
	narrower.cellaPlan->wallRetreat = 0.625;
	EXPECT_EQ(TempleRefusal(narrower), "");
	TempleSettings deepBack = DyadicTemple(true);
	deepBack.cellaPlan->backPteron = 3.75;
	EXPECT_EQ(TempleRefusalMisses(deepBack, "cellaPlan", "face interieure de l'anneau"), "");
	TempleSettings deepFront = DyadicTemple(true);
	deepFront.cellaPlan->frontPteron = 3.75;
	EXPECT_EQ(TempleRefusalMisses(deepFront, "cellaPlan", "face interieure de l'anneau"), "");
	TempleSettings shallow = DyadicTemple(true);
	shallow.cellaPlan->frontPteron = 3.875;
	shallow.cellaPlan->backPteron = 3.875;
	EXPECT_EQ(TempleRefusal(shallow), "");

	// Dessus de l'anneau a 11 : dessus des murs a 0,5 + 10,5 refuse, a 0,5 + 10,375 accepte (sans porches).
	TempleSettings high = DyadicTemple(true);
	high.prostylePorches.reset();
	high.cellaPlan->wallTop = 10.5;
	EXPECT_EQ(TempleRefusalMisses(high, "cellaPlan", "CE-4"), "");
	TempleSettings lower = DyadicTemple(true);
	lower.prostylePorches.reset();
	lower.cellaPlan->wallTop = 10.375;
	EXPECT_EQ(TempleRefusal(lower), "");
}

// TE4 et CE-4 etendues aux porches : colonnes et poutres de facade hors des colonnes du peristyle ; avec un
// entablement, dans la face interieure de l'anneau, dessus de l'architrave sous le dessus de l'anneau.
TEST(TEST_cgarchi_classical_monument_cella_plan, the_temple_keeps_the_porches_off_the_peristyle_and_inside_the_ring)
{
	// Dessus de l'architrave : 9,5 + 1,5 = 11 refuse, 9,5 + 1,375 accepte.
	TempleSettings high = DyadicTemple(true);
	high.prostylePorches->architraveHeight = 1.5;
	EXPECT_EQ(TempleRefusalMisses(high, "prostylePorches", "CE-4"), "");
	TempleSettings lower = DyadicTemple(true);
	lower.prostylePorches->architraveHeight = 1.375;
	EXPECT_EQ(TempleRefusal(lower), "");

	// TE4 : porche avant de deux colonnes a large abaque (demi-cote 1,5) en X = +-5,5, devant les colonnes de facade
	// (Y = -27, demi-cote 0,625) ; axe a -25,5 + 0,625 : abaque jusqu'a -26,375, refuse ; axe a 0,75 : accepte.
	const auto wideFront = [](bool entablature, double axisPosition) {
		TempleSettings t = DyadicTemple(entablature);
		t.prostylePorches->front = {WideAbacusColumn(), 2, 11.0, 0.0, axisPosition};
		return t;
	};
	EXPECT_EQ(TempleRefusalMisses(wideFront(false, 0.625), "prostylePorches", "registre TE4"), "");
	EXPECT_EQ(TempleRefusal(wideFront(false, 0.75)), "");
	// Meme garde a l'arriere, porche arriere contre les colonnes de facade arriere (Y = 27) : axe a 25,5 - 0,625, abaque
	// jusqu'a 26,375, refuse ; axe a 0,75 : accepte.
	const auto wideBack = [](double axisPosition) {
		TempleSettings t = DyadicTemple(false);
		t.prostylePorches->back = {WideAbacusColumn(), 2, 11.0, 0.0, axisPosition};
		return t;
	};
	EXPECT_EQ(TempleRefusalMisses(wideBack(0.625), "prostylePorches", "registre TE4"), "");
	EXPECT_EQ(TempleRefusal(wideBack(0.75)), "");
	// Anneau interieur en Y = -26,25 : abaque jusqu'a -26,25 refuse, jusqu'a -26,125 accepte.
	EXPECT_EQ(TempleRefusalMisses(wideFront(true, 0.75), "prostylePorches", "colonne d'un porche hors de la face interieure"), "");
	EXPECT_EQ(TempleRefusal(wideFront(true, 0.875)), "");

	// Poutre de facade : axe avant a -24,75, profondeur 3,25 (face a -26,375) refusee contre les colonnes de facade ;
	// 3 acceptee sans anneau, refusee contre l'anneau ; 2,75 acceptee avec l'anneau.
	const auto deepBeam = [](bool entablature, double depth) {
		TempleSettings t = DyadicTemple(entablature);
		t.prostylePorches->front.axisPosition = 0.75;
		t.prostylePorches->architraveDepth = depth;
		return t;
	};
	EXPECT_EQ(TempleRefusalMisses(deepBeam(false, 3.25), "prostylePorches", "poutre de facade d'un porche au contact"), "");
	EXPECT_EQ(TempleRefusal(deepBeam(false, 3.0)), "");
	EXPECT_EQ(TempleRefusalMisses(deepBeam(true, 3.0), "prostylePorches", "poutre de facade d'un porche hors de la face interieure"), "");
	EXPECT_EQ(TempleRefusal(deepBeam(true, 2.75)), "");
}

// Separation stricte d'une boite et d'une colonne du peristyle (TE4 et CE-4 etendues) : chaque cote decide seul,
// contact refuse, pas dyadique accepte. Colonne en (2, 3), demi-cote 0,5 ; la boite recouvre l'autre axe.
TEST(TEST_cgarchi_classical_monument_cella_plan, a_box_is_apart_from_a_column_only_strictly_on_each_side)
{
	using cgarchi::classical::detail::ApartFromColumn;
	// X inferieur : bord droit de la boite a 1,5 refuse, a 1,375 accepte.
	EXPECT_FALSE(ApartFromColumn(0.0, 1.5, 2.5, 3.5, 2.0, 3.0, 0.5));
	EXPECT_TRUE(ApartFromColumn(0.0, 1.375, 2.5, 3.5, 2.0, 3.0, 0.5));
	// X superieur : bord gauche a 2,5 refuse, a 2,625 accepte.
	EXPECT_FALSE(ApartFromColumn(2.5, 4.0, 2.5, 3.5, 2.0, 3.0, 0.5));
	EXPECT_TRUE(ApartFromColumn(2.625, 4.0, 2.5, 3.5, 2.0, 3.0, 0.5));
	// Y inferieur : bord arriere a 2,5 refuse, a 2,375 accepte.
	EXPECT_FALSE(ApartFromColumn(1.5, 2.5, 1.0, 2.5, 2.0, 3.0, 0.5));
	EXPECT_TRUE(ApartFromColumn(1.5, 2.5, 1.0, 2.375, 2.0, 3.0, 0.5));
	// Y superieur : bord avant a 3,5 refuse, a 3,625 accepte.
	EXPECT_FALSE(ApartFromColumn(1.5, 2.5, 3.5, 5.0, 2.0, 3.0, 0.5));
	EXPECT_TRUE(ApartFromColumn(1.5, 2.5, 3.625, 5.0, 2.0, 3.0, 0.5));
}

// Le temple synthetique passe par le format, est construit, et ses pieces du plan et des porches ne se touchent, avec
// le stylobate, que par la liste fermee : TE5 (C1, C2, C4, C6, C7) etendue par C9 a C15 ; aretes non manifold aux
// seuls coins des murs extremes (CG-8), angles exterieurs du PI et bouts des retours (CG-13).
TEST(TEST_cgarchi_classical_monument_cella_plan, the_synthetic_temple_touches_only_through_listed_contacts)
{
	const MonumentData &d = Synthetic();
	const MonumentBuild &b = SyntheticBuild();
	const CellaPlanLayout plan = LayoutGreekCellaPlan(MonumentCellaPlanSettings(d), LayoutKrepis(MonumentKrepisSettings(d)));
	const ProstylePorchesLayout porches = LayoutGreekProstylePorches(MonumentProstylePorchesSettings(d), plan);
	const Assembly a = AssemblyOf(*b.mesh, b.parts, plan);
	ASSERT_GT(a.mesh.GetNFaces(), 0u);
	const ContactReport r = ClassifyContacts(plan, porches, a);
	EXPECT_EQ(r.outside, 0u);
	EXPECT_EQ(r.boundaryEdges, 0u);
	std::set<std::string> classes;
	for (const auto &[key, name] : ListedContacts())
		if (r.seen.count(key))
			classes.insert(name);
	// Abaque des colonnes (demi-cote 0,375 et 0,34375) sous la poutre de facade (demi-profondeur 0,5) : aucun
	// recouvrement colonne / retour.
	EXPECT_EQ(classes, (std::set<std::string> {"C1", "C2", "C4", "C6", "C7", "C9", "C10", "C11", "C12", "C13", "C14", "C15"}));
	EXPECT_TRUE(r.seen.find({kAnta, kReturn, 2}) != r.seen.end());
	EXPECT_TRUE(r.seen.find({kColumn, kReturn, 2}) == r.seen.end());
	EXPECT_EQ(r.cornerEdges, 4u);
	EXPECT_EQ(r.returnOuterEdges, 4u);
	EXPECT_EQ(r.returnBackEdges, 4u);
	EXPECT_EQ(r.nonManifoldEdges, r.cornerEdges + r.returnOuterEdges + r.returnBackEdges);
	std::printf("assemblage synthetique : %u faces, %zu aretes non manifold (%zu coins, %zu angles du PI, %zu bouts de "
	            "retour), %zu sommets non manifold\n",
	            a.mesh.GetNFaces(), r.nonManifoldEdges, r.cornerEdges, r.returnOuterEdges, r.returnBackEdges,
	            r.nonManifoldVertices);
}

// Parthenon (lot P6d) : cella generalisee et porches prostyles lus au README, est = avant ; un produit par cote en
// pieds de [P] (PA-3), metres recopies. Le temple raffine reste exterieur (CE-9).
TEST(TEST_cgarchi_classical_monument_cella_plan, the_parthenon_reads_its_generalized_cella_and_its_prostyle_porches)
{
	const MonumentData &d = EmbeddedMonument("temple-parthenon");
	ASSERT_TRUE(d.present.cellaPlan && d.present.prostylePorches);
	EXPECT_FALSE(d.present.cella);

	const CellaPlanSettings c = MonumentCellaPlanSettings(d);
	EXPECT_EQ(c.stepHeights, (std::vector<double> {1.1455 * kMonumentFoot, 1.1455 * kMonumentFoot}));   // PA-24
	ASSERT_EQ(c.treads.size(), 1u);
	EXPECT_EQ(c.treads[0].front, 0.384);
	EXPECT_EQ(c.treads[0].back, 0.424);
	EXPECT_EQ(c.treads[0].side, 1.036 * kMonumentFoot);
	EXPECT_EQ(c.frontPteron, 15.88 * kMonumentFoot);
	EXPECT_EQ(c.backPteron, 15.88 * kMonumentFoot);
	EXPECT_EQ(c.wallRetreat, 0.330 * kMonumentFoot);   // PA-18
	EXPECT_EQ(c.sideWallThickness, 3.830 * kMonumentFoot);
	EXPECT_EQ(c.sideWallSpan, 63.01 * kMonumentFoot);
	EXPECT_EQ(c.wallTop, 35.402 * kMonumentFoot);   // PA-25
	EXPECT_EQ(c.frontWallPosition, 19.040 * kMonumentFoot);
	EXPECT_EQ(c.backWallPosition, 18.72 * kMonumentFoot);
	ASSERT_EQ(c.crossWalls.size(), 3u);
	EXPECT_EQ(c.crossWalls[0].thickness, 6.760 * kMonumentFoot);
	ASSERT_TRUE(c.crossWalls[0].door.has_value());
	EXPECT_EQ(c.crossWalls[0].door->width, 4.93);
	EXPECT_EQ(c.crossWalls[0].door->lintelHeight, 10.0);
	EXPECT_EQ(c.crossWalls[1].thickness, 3.025 * kMonumentFoot);
	EXPECT_FALSE(c.crossWalls[1].door.has_value());   // PA-28
	EXPECT_EQ(c.crossWalls[2].thickness, 6.760 * kMonumentFoot);
	ASSERT_TRUE(c.crossWalls[2].door.has_value());
	EXPECT_EQ(c.crossWalls[2].door->width, 5.10);
	EXPECT_EQ(c.crossWalls[2].door->lintelHeight, 10.05);
	EXPECT_EQ(c.roomLengths, (std::vector<std::optional<double>> {98.145 * kMonumentFoot, std::nullopt}));   // PA-19
	EXPECT_EQ(c.naosRoom, 0u);
	ASSERT_TRUE(c.antae.has_value());
	EXPECT_EQ(c.antae->innerProjection, 0.280);   // PA-27
	EXPECT_EQ(c.antae->outerProjection, 0.087);
	EXPECT_EQ(c.antae->headLength, 1.531);

	const ProstylePorchesSettings p = MonumentProstylePorchesSettings(d);
	EXPECT_EQ(p.front.columnCount, 6u);
	EXPECT_EQ(p.front.endSpacing, 3.667);   // PA-20
	EXPECT_EQ(p.front.meanSpacing, 4.187);
	EXPECT_EQ(p.front.axisPosition, 1.207);   // PA-26
	EXPECT_EQ(p.front.column.lowerDiameter, 5.402 * kMonumentFoot);
	EXPECT_EQ(p.front.column.upperDiameter, 1.276);
	EXPECT_EQ(p.front.column.height, 33.111 * kMonumentFoot);
	EXPECT_EQ(p.front.column.fluteCount, 20);
	EXPECT_EQ(p.back.columnCount, 6u);
	EXPECT_EQ(p.back.endSpacing, 3.716);
	EXPECT_EQ(p.back.meanSpacing, 4.193);
	EXPECT_EQ(p.back.axisPosition, 1.282);
	EXPECT_EQ(p.back.column.lowerDiameter, 5.632 * kMonumentFoot);
	EXPECT_EQ(p.back.column.upperDiameter, 1.314);
	EXPECT_EQ(p.back.column.height, 33.111 * kMonumentFoot);
	EXPECT_EQ(p.back.column.fluteCount, 20);
	EXPECT_EQ(p.architraveHeight, 1.043);   // PA-22
	EXPECT_EQ(p.architraveDepth, 1.475);   // PA-29 : porche ouest, applique au pronaos

	// Abaques lus (1,708 et 1,756 m) : saillie sur le fut, 1,708 / 2 - 1,276 / 2 et 1,756 / 2 - 1,314 / 2 ; chapiteau
	// reduit a 0,704 m ([Or]), aux deux porches (PA-21).
	EXPECT_NEAR(p.front.column.abacusProjection, 0.216, kCapitalTolerance);
	EXPECT_NEAR(p.back.column.abacusProjection, 0.221, kCapitalTolerance);
	for (const GreekDoricColumnSettings *column : {&p.front.column, &p.back.column})
	{
		double capital = column->hypotrachelionHeight + column->echinusHeight + column->abacusHeight;
		for (const GreekDoricAnnulet &a : column->annulets)
			capital += a.height;
		EXPECT_NEAR(capital, 0.704, kCapitalTolerance) << (column == &p.front.column ? "pronaos" : "porche ouest");
	}

	const TempleSettings plain = MonumentTempleSettings(d);
	EXPECT_FALSE(plain.cellaPlan.has_value());
	EXPECT_FALSE(plain.prostylePorches.has_value());
}

// Parthenon (lot P6d) : plan et porches acceptes dans le temple, marges des gardes strictes positives : pied des
// colonnes d'angle (PA-26, CG-12), saillie des antes sous le retrait (CG-6) ; salle ouest deduite (PA-19) ; sommet
// des abaques au dessus des murs en float (D-P6-19).
TEST(TEST_cgarchi_classical_monument_cella_plan, the_parthenon_places_its_cella_and_porches_with_positive_margins)
{
	const MonumentData &d = EmbeddedMonument("temple-parthenon");
	TempleSettings t = MonumentTempleSettings(d);
	t.cellaPlan = MonumentCellaPlanSettings(d);
	t.prostylePorches = MonumentProstylePorchesSettings(d);
	const TempleLayout l = LayoutTemple(t);
	ASSERT_TRUE(l.cellaPlan.has_value() && l.prostylePorches.has_value());
	const CellaPlanLayout &plan = *l.cellaPlan;
	const ProstylePorchesLayout &porches = *l.prostylePorches;
	const CellaPlanStep &top = plan.steps.back();

	EXPECT_NEAR(top.halfWidth, 10.870692, kPrinted);
	ASSERT_EQ(plan.rooms.size(), 2u);
	EXPECT_FALSE(plan.rooms[0].deduced);
	EXPECT_TRUE(plan.rooms[1].deduced);
	EXPECT_NEAR(plan.rooms[1].back - plan.rooms[1].front, 13.390169, kPrinted);
	ASSERT_TRUE(plan.antae.has_value());
	EXPECT_NEAR(top.halfWidth - plan.antae->outer, 0.013584, kPrinted);

	double frontX = 0.0, backX = 0.0;
	for (const ProstylePorchColumn &col : porches.columns)
	{
		double &x = col.side == PeristyleSide::Front ? frontX : backX;
		x = std::max(x, std::fabs(col.x));
	}
	EXPECT_NEAR(frontX, 9.9475, kPrinted);
	EXPECT_NEAR(backX, 10.0055, kPrinted);
	EXPECT_NEAR(top.halfWidth - frontX - porches.front.columnExtents.foot, 0.110063, kPrinted);
	EXPECT_NEAR(top.halfWidth - backX - porches.back.columnExtents.foot, 0.017443, kPrinted);
	EXPECT_NEAR(t.prostylePorches->front.axisPosition - porches.front.columnExtents.foot, 0.393871, kPrinted);
	EXPECT_NEAR(t.prostylePorches->back.axisPosition - porches.back.columnExtents.foot, 0.434251, kPrinted);

	EXPECT_EQ(static_cast<float>(porches.foot), static_cast<float>(plan.wallTop));
}

// Parthenon (lot P6d) : complet = exterieur au bit pres, puis 29 parties du plan et des porches, les 18 de la frise
// (lot P7c), les 3 murs eleves (lot P8c) et les 9 prismes et 46 colonnes de la colonnade (lot P8d) ; hors de
// l'assemblage ci-dessous, contacts de la frise, des murs eleves et de la colonnade classes sur les temples d'essai ;
// ces pieces et
// le stylobate ne se touchent que par TE5 etendue (C1, C2, C4, C6, C7, C9 a C15) ; aretes non manifold aux seuls coins
// des murs extremes (CG-8), angles exterieurs du PI et bouts des retours (CG-13).
TEST(TEST_cgarchi_classical_monument_cella_plan, the_parthenon_cella_touches_only_through_listed_contacts)
{
	// Sans les plafonds des pteras : leurs poches decoupent le comble, qui precede la cella, et l'exterieur ne serait
	// plus un prefixe (D-P9-5) ; leurs contacts sont classes sur le temple d'essai (CG-20).
	const MonumentData d =
		MonumentWithoutPart(MonumentWithoutPart(EmbeddedMonument("temple-parthenon"), MonumentPart::Roof), MonumentPart::Ceilings);
	const MonumentBuild b = BuildMonumentMesh(d);
	EXPECT_EQ(ReportOf(b.report, MonumentPart::Cella).state, MonumentPartState::Built);
	EXPECT_EQ(ReportOf(b.report, MonumentPart::Porches).state, MonumentPartState::Built);
	EXPECT_EQ(CountOf(b.parts, TempleElement::CellaStep), 2u);
	EXPECT_EQ(CountOf(b.parts, TempleElement::LongWall), 2u);
	EXPECT_EQ(CountOf(b.parts, TempleElement::CrossWall), 3u);
	EXPECT_EQ(CountOf(b.parts, TempleElement::Anta), 4u);
	EXPECT_EQ(CountOf(b.parts, TempleElement::PorchArchitrave), 2u);
	EXPECT_EQ(CountOf(b.parts, TempleElement::PorchArchitraveReturn), 4u);
	EXPECT_EQ(CountOf(b.parts, TempleElement::PorchColumn), 12u);
	{
		const MonumentBuild x = BuildMonumentMesh(MonumentExterior(d));
		ASSERT_EQ(x.parts.size(), 426u);
		ASSERT_EQ(b.parts.size(), 426u + 29u + 18u + 3u + 9u + 46u);
		const std::vector<float> &v = b.mesh->GetVertices(), &xv = x.mesh->GetVertices();
		ASSERT_EQ(xv.size(), 3u * 756586u);
		EXPECT_EQ(std::memcmp(v.data(), xv.data(), xv.size() * sizeof(float)), 0);
		ASSERT_EQ(x.mesh->GetNFaces(), 1495568u);
		bool sameFaces = true;
		for (unsigned f = 0; sameFaces && f < x.mesh->GetNFaces(); ++f)
			for (unsigned j = 0; j < 3; ++j)
				sameFaces = sameFaces && b.mesh->GetFaceVertex(f, j) == x.mesh->GetFaceVertex(f, j);
		EXPECT_TRUE(sameFaces);
	}

	TempleSettings t = MonumentTempleSettings(d);
	t.cellaPlan = MonumentCellaPlanSettings(d);
	t.prostylePorches = MonumentProstylePorchesSettings(d);
	const TempleLayout l = LayoutTemple(t);
	const Assembly a = AssemblyOf(*b.mesh, b.parts, *l.cellaPlan);
	EXPECT_EQ(a.mesh.GetNFaces(), 322808u);
	const ContactReport r = ClassifyContacts(*l.cellaPlan, *l.prostylePorches, a);
	EXPECT_EQ(r.outside, 0u);
	EXPECT_EQ(r.boundaryEdges, 0u);
	std::set<std::string> classes;
	for (const auto &[key, name] : ListedContacts())
		if (r.seen.count(key))
			classes.insert(name);
	EXPECT_EQ(classes, (std::set<std::string> {"C1", "C2", "C4", "C6", "C7", "C9", "C10", "C11", "C12", "C13", "C14", "C15"}));
	EXPECT_EQ(r.cornerEdges, 4u);
	EXPECT_EQ(r.returnOuterEdges, 4u);
	EXPECT_EQ(r.returnBackEdges, 4u);
	EXPECT_EQ(r.nonManifoldEdges, r.cornerEdges + r.returnOuterEdges + r.returnBackEdges);
	EXPECT_EQ(r.nonManifoldVertices, 0u);
}
