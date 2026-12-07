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
#include <cgarchi/classical_greek_doric_column.h>
#include <cgarchi/classical_greek_prostyle_porches.h>
#include <cgarchi/classical_krepis.h>
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/mesh_validation.h"

// ===========================================================================
//  Cella generalisee : porches prostyles (registre CG-9 a CG-13)
// ===========================================================================
//
// Donnees synthetiques, aucun monument, toutes dyadiques (sommes et moities
// exactes) : un stylobate de 24 x 60 m, haut de 0,5 m ; le plan a deux degres
// PorchPlan (degre superieur de -25,5 a 25,5, demi-largeur 9,5, sol 1,25,
// dessus des murs 9,5 ; antes de 7,75 a 9,375, faces a -22,5 et 22 ; nus des
// murs extremes a -21 et 20,5) ; deux porches :
//   - avant : six colonnes, bouts 3, milieu 3,5, axes a 1,25 du degre ; colonne
//     lisse de pied 0,5 et d'abaque 0,625 (demi-cotes) ;
//   - arriere : quatre colonnes, bouts 4, milieu 4,5, axes a 1,5 ; colonne lisse
//     de pied 0,4375 et d'abaque 0,5625 ;
//   - architrave de 1,25 de haut, poutre de facade de 1 de profondeur.
// Les valeurs attendues sont ecrites a la main depuis les reglages, jamais
// recalculees par une expression du test. Colonnes lisses et peu decoupees :
// leurs demi-etendues sont exactes (cercle du pied, carre de l'abaque) et le
// maillage reste leger.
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

KrepisLayout StylobateLayout ()
{
	return LayoutKrepis(Stylobate());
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
	return LayoutGreekCellaPlan(PorchPlan(), StylobateLayout());
}

// Colonne lisse, haute de 8,25 (sol 1,25 -> dessus des murs 9,5), chapiteau du jeu d'essai de la colonne dorique.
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

// Colonne fine, chapiteau etroit (abaque de saillie 0,0125) : 64 colonnes tiennent sur le degre superieur.
GreekDoricColumnSettings ThinColumn ()
{
	GreekDoricColumnSettings s = Column(0.1, 0.075);
	s.entasisSagitta = 0.001;
	s.annulets = {{0.0113, 0.0029}, {0.0097, 0.0047}, {0.0089, 0.0071}};
	s.echinusFootProjection = 0.0;
	s.echinusJunctionHeight = 0.25;
	s.echinusJunctionProjection = 0.002;
	s.echinusTopProjection = 0.004;
	s.echinusLipRadius = 0.047;
	s.abacusProjection = 0.0125;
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

std::string RefusalOf (const ProstylePorchesSettings &s, const CellaPlanLayout &plan = Plan())
{
	try
	{
		LayoutGreekProstylePorches(s, plan);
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

// Huit coins d'une boite, au float des valeurs de la disposition.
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
};

struct Assembly
{
	Mesh mesh;
	std::vector<int> owner;   // etiquette de chaque face
};

// Stylobate, pieces du plan, pieces des porches, puis colonnes posees comme dans le temple (sommet float + translation
// double, arrondi une fois), concatenes sans soudure.
Assembly AssemblyOf (const ProstylePorchesSettings &settings, const CellaPlanLayout &plan, const ProstylePorchesLayout &layout)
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
	for (const ProstylePorchPiece &p : BuildGreekProstylePorchPieces(layout))
		append(*p.mesh, p.element == ProstylePorchElement::FacadeArchitrave ? kFacade : kReturn, 0.0, 0.0, 0.0);
	const std::unique_ptr<Mesh> front = BuildGreekDoricColumnMesh(settings.front.column);
	const std::unique_ptr<Mesh> back = BuildGreekDoricColumnMesh(settings.back.column);
	for (const ProstylePorchColumn &c : layout.columns)
		append(c.side == PeristyleSide::Front ? *front : *back, kColumn, c.x, c.y, c.z);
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

// Liste fermee du registre : CG-8 pour le plan a deux degres, puis CG-13 pour les porches.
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
	std::size_t nonManifoldVertices = 0;
	// Recouvrements abaque / retour : face de colonne dans l'abaque d'une colonne d'angle avant, ou ailleurs.
	std::size_t abacusOnFrontCornerReturn = 0, abacusOnOtherReturn = 0;
};

// Vrai si les trois sommets de la face f sont dans le carre de l'abaque d'une colonne d'angle du porche avant (axe
// en X = +-x de la derniere colonne avant, Y de la ligne des axes, demi-cote overall de la colonne avant).
bool OnFrontCornerAbacus (const Assembly &a, const ProstylePorchesLayout &layout, unsigned f)
{
	double xc = 0.0;
	for (const ProstylePorchColumn &c : layout.columns)
		if (c.side == PeristyleSide::Front)
			xc = c.x;
	const double e = layout.front.columnExtents.overall;
	for (unsigned j = 0; j < 3; ++j)
	{
		float q[3];
		a.mesh.GetVertex(static_cast<unsigned>(a.mesh.GetFaceVertex(f, j)), q);
		const double x = std::abs(static_cast<double>(q[0])), y = q[1];
		if (!(x >= xc - e - 1e-6 && x <= xc + e + 1e-6 && y >= layout.front.axis - e - 1e-6 && y <= layout.front.axis + e + 1e-6))
			return false;
	}
	return true;
}

// Classe chaque recouvrement par paire d'etiquettes et axe ; chaque arete non manifold par sa position :
//   - coin d'un mur extreme (CG-8) : X = +-nu interieur, Y = nu avant du premier mur ou arriere du dernier, verticale ;
//   - angle exterieur du PI : X = +-returnOuter, Y = dos d'une poutre de facade, verticale, du pied au dessus ;
//   - bout d'un retour sur le dos d'une ante : Y = returnEnd, z = pied, de returnInner a returnOuter.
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
		if (key == ContactKey {kColumn, kReturn, 2})
			(OnFrontCornerAbacus(a, layout, a.owner[rec.faces[0]] == kColumn ? rec.faces[0] : rec.faces[1])
			     ? c.abacusOnFrontCornerReturn
			     : c.abacusOnOtherReturn) += 1;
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

struct Refusal
{
	const char *id;
	const char *field;
	std::function<void(ProstylePorchesSettings &)> edit;
	const char *also = nullptr;   // second champ d'une contrainte conjointe
	const char *rule = nullptr;   // regle attendue dans le message, la ou une autre garde nomme le meme champ
};

void ExpectRefusals (const std::vector<Refusal> &refusals)
{
	for (const Refusal &r : refusals)
	{
		SCOPED_TRACE(r.id);
		ProstylePorchesSettings s = Porches();
		r.edit(s);
		const std::string what = RefusalOf(s);
		EXPECT_NE(what.find(std::string("'prostylePorches.") + r.field + "'"), std::string::npos) << r.field << " : " << what;
		if (r.also)
			EXPECT_NE(what.find(std::string("'prostylePorches.") + r.also + "'"), std::string::npos) << r.also << " : " << what;
		if (r.rule)
			EXPECT_NE(what.find(r.rule), std::string::npos) << r.rule << " : " << what;
	}
}

} // namespace

// CG-9 a CG-11, PA-20, PA-23, PA-25 : six et quatre colonnes, poutres de facade et retours ; positions ecrites a la
// main.
TEST(TEST_cgarchi_classical_prostyle_porches, two_porches_of_six_and_four_columns_are_laid_out_from_their_spacings)
{
	const ProstylePorchesLayout l = LayoutGreekProstylePorches(Porches(), Plan());
	ExpectNear({{"front.axis", l.front.axis, -24.25},
	            {"front.outer", l.front.outer, -24.75},
	            {"front.inner", l.front.inner, -23.75},
	            {"front.returnEnd", l.front.returnEnd, -21.0},
	            {"back.axis", l.back.axis, 24.0},
	            {"back.outer", l.back.outer, 24.5},
	            {"back.inner", l.back.inner, 23.5},
	            {"back.returnEnd", l.back.returnEnd, 20.5}});
	ExpectNear({{"returnInner", l.returnInner, 7.75},
	            {"returnOuter", l.returnOuter, 9.375},
	            {"foot", l.foot, 9.5},
	            {"top", l.top, 10.75}});
	ExpectNear({{"front.columnExtents.foot", l.front.columnExtents.foot, 0.5},
	            {"front.columnExtents.overall", l.front.columnExtents.overall, 0.625},
	            {"back.columnExtents.foot", l.back.columnExtents.foot, 0.4375},
	            {"back.columnExtents.overall", l.back.columnExtents.overall, 0.5625}});
	ExpectNear({{"porchEntablature.front", l.porchEntablature.front, -24.75},
	            {"porchEntablature.frontBack", l.porchEntablature.frontBack, -23.75},
	            {"porchEntablature.backFront", l.porchEntablature.backFront, 23.5},
	            {"porchEntablature.back", l.porchEntablature.back, 24.5},
	            {"porchEntablature.halfWidth", l.porchEntablature.halfWidth, 9.375},
	            {"porchEntablature.architraveTop", l.porchEntablature.architraveTop, 10.75},
	            {"porchEntablature.friezeTop", l.porchEntablature.friezeTop, 10.75}});
	// Axes : bouts 3, milieu 3,5 (total 16,5) ; bouts 4, milieu 4,5 (total 12,5) ; pieds sur le sol 1,25.
	const std::vector<std::tuple<PeristyleSide, int, double, double>> expected = {
		{PeristyleSide::Front, 0, -8.25, -24.25}, {PeristyleSide::Front, 1, -5.25, -24.25},
		{PeristyleSide::Front, 2, -1.75, -24.25}, {PeristyleSide::Front, 3, 1.75, -24.25},
		{PeristyleSide::Front, 4, 5.25, -24.25},  {PeristyleSide::Front, 5, 8.25, -24.25},
		{PeristyleSide::Back, 0, -6.25, 24.0},    {PeristyleSide::Back, 1, -2.25, 24.0},
		{PeristyleSide::Back, 2, 2.25, 24.0},     {PeristyleSide::Back, 3, 6.25, 24.0}};
	ASSERT_EQ(l.columns.size(), expected.size());
	for (std::size_t k = 0; k < expected.size(); ++k)
	{
		const auto &[side, index, x, y] = expected[k];
		const ProstylePorchColumn &c = l.columns[k];
		EXPECT_EQ(c.side, side) << "colonne " << k;
		EXPECT_EQ(c.index, index) << "colonne " << k;
		EXPECT_NEAR(c.x, x, kLayoutTolerance) << "colonne " << k;
		EXPECT_NEAR(c.y, y, kLayoutTolerance) << "colonne " << k;
		EXPECT_NEAR(c.z, 1.25, kLayoutTolerance) << "colonne " << k;
	}
}

// PA-20 : trois colonnes, deux intervalles de bout ; deux colonnes, un seul intervalle, celui des bouts. L'intervalle
// du milieu n'existe pas : meanSpacing n'est ni lu ni controle, une valeur nulle est acceptee.
TEST(TEST_cgarchi_classical_prostyle_porches, porches_of_three_and_two_columns_use_only_the_end_spacing)
{
	ProstylePorchesSettings s = Porches();
	s.front.columnCount = 3;
	s.front.endSpacing = 2.5;
	s.front.meanSpacing = 0.0;
	s.back.columnCount = 2;
	s.back.endSpacing = 3.0;
	s.back.meanSpacing = 0.0;
	ASSERT_EQ(RefusalOf(s), "");
	const ProstylePorchesLayout l = LayoutGreekProstylePorches(s, Plan());
	const std::vector<double> xs = {-2.5, 0.0, 2.5, -1.5, 1.5};
	ASSERT_EQ(l.columns.size(), xs.size());
	for (std::size_t k = 0; k < xs.size(); ++k)
		EXPECT_NEAR(l.columns[k].x, xs[k], kLayoutTolerance) << "colonne " << k;
}

// CG-10 : rangee symetrique par construction, sur des entraxes non dyadiques dont le cumul de gauche a droite ne
// l'est pas (cinq colonnes, bouts 1,3 et milieu 1,9 ; six colonnes, bouts 1,3 et milieu 1,7) : axe oppose au bit
// pres, axe du milieu nul.
TEST(TEST_cgarchi_classical_prostyle_porches, the_row_of_axes_is_exactly_antisymmetric)
{
	ProstylePorchesSettings s = Porches();
	s.front.columnCount = 5;
	s.front.endSpacing = 1.3;
	s.front.meanSpacing = 1.9;
	s.back.columnCount = 6;
	s.back.endSpacing = 1.3;
	s.back.meanSpacing = 1.7;
	ASSERT_EQ(RefusalOf(s), "");
	const ProstylePorchesLayout l = LayoutGreekProstylePorches(s, Plan());
	ASSERT_EQ(l.columns.size(), 11u);
	for (const auto &[first, n] : {std::pair<std::size_t, std::size_t> {0, 5}, std::pair<std::size_t, std::size_t> {5, 6}})
		for (std::size_t k = 0; k < n; ++k)
			EXPECT_EQ(l.columns[first + n - 1 - k].x, -l.columns[first + k].x) << "porche " << first << ", colonne " << k;
	EXPECT_EQ(l.columns[2].x, 0.0);
}

// CG-12 : poutres de facade et retours, dans l'ordre, chacun la boite de la disposition (ses huit coins au float des
// valeurs de la disposition).
TEST(TEST_cgarchi_classical_prostyle_porches, the_pieces_are_the_facade_beams_and_returns_of_the_layout)
{
	const ProstylePorchesLayout l = LayoutGreekProstylePorches(Porches(), Plan());
	const std::vector<ProstylePorchPiece> pieces = BuildGreekProstylePorchPieces(l);
	const std::vector<std::tuple<ProstylePorchElement, PeristyleSide, int>> order = {
		{ProstylePorchElement::FacadeArchitrave, PeristyleSide::Front, 0},
		{ProstylePorchElement::ReturnArchitrave, PeristyleSide::Front, 0},
		{ProstylePorchElement::ReturnArchitrave, PeristyleSide::Front, 1},
		{ProstylePorchElement::FacadeArchitrave, PeristyleSide::Back, 0},
		{ProstylePorchElement::ReturnArchitrave, PeristyleSide::Back, 0},
		{ProstylePorchElement::ReturnArchitrave, PeristyleSide::Back, 1}};
	ASSERT_EQ(pieces.size(), order.size());
	const double wi = l.returnInner, wo = l.returnOuter, z0 = l.foot, z1 = l.top;
	const std::vector<std::set<std::array<float, 3>>> boxes = {
		CornersOf(-wo, wo, l.front.outer, l.front.inner, z0, z1),
		CornersOf(-wo, -wi, l.front.inner, l.front.returnEnd, z0, z1),
		CornersOf(wi, wo, l.front.inner, l.front.returnEnd, z0, z1),
		CornersOf(-wo, wo, l.back.inner, l.back.outer, z0, z1),
		CornersOf(-wo, -wi, l.back.returnEnd, l.back.inner, z0, z1),
		CornersOf(wi, wo, l.back.returnEnd, l.back.inner, z0, z1)};
	for (std::size_t k = 0; k < pieces.size(); ++k)
	{
		EXPECT_EQ(pieces[k].element, std::get<0>(order[k])) << "piece " << k;
		EXPECT_EQ(pieces[k].side, std::get<1>(order[k])) << "piece " << k;
		EXPECT_EQ(pieces[k].index, std::get<2>(order[k])) << "piece " << k;
		EXPECT_EQ(VertexSetOf(*pieces[k].mesh), boxes[k]) << "piece " << k;
	}
	EXPECT_THROW(BuildGreekProstylePorchPieces(ProstylePorchesLayout {}), std::invalid_argument);
}

// CG-13 : seuls recouvrements, la liste fermee (C1, C2, C4, C6, C7, C9 a C15) ; aretes non manifold aux seuls coins
// des murs extremes, angles exterieurs du PI et bouts des retours ; sommets non manifold rapportes, non controles.
TEST(TEST_cgarchi_classical_prostyle_porches, the_only_overlaps_of_the_porches_are_their_listed_contacts)
{
	const ProstylePorchesSettings settings = Porches();
	const CellaPlanLayout plan = Plan();
	const ProstylePorchesLayout layout = LayoutGreekProstylePorches(settings, plan);
	const Assembly a = AssemblyOf(settings, plan, layout);
	const ContactReport r = ClassifyContacts(plan, layout, a);
	EXPECT_EQ(r.outside, 0u);
	std::set<std::string> classes;
	for (const auto &[key, name] : ListedContacts())
		if (r.seen.count(key))
			classes.insert(name);
	EXPECT_EQ(classes, (std::set<std::string> {"C1", "C2", "C4", "C6", "C7", "C9", "C10", "C11", "C12", "C13", "C14", "C15"}));
	// C14 a deux supports. Le dessus des antes : au moins un recouvrement ante / retour. L'abaque des colonnes
	// d'angle avant (Y de -24,875 a -23,625, au-dela du dos de la poutre en -23,75) : au moins un recouvrement colonne /
	// retour, et chacun a sa face de colonne dans le carre de l'abaque d'une colonne d'angle avant ; l'abaque d'angle
	// arriere (X de 5,6875 a 6,8125) reste sous la poutre.
	EXPECT_TRUE(r.seen.find({kAnta, kReturn, 2}) != r.seen.end());
	EXPECT_GT(r.abacusOnFrontCornerReturn, 0u);
	EXPECT_EQ(r.abacusOnOtherReturn, 0u);
	EXPECT_EQ(r.cornerEdges, 4u);
	EXPECT_EQ(r.returnOuterEdges, 4u);
	EXPECT_EQ(r.returnBackEdges, 4u);
	EXPECT_EQ(r.nonManifoldEdges, r.cornerEdges + r.returnOuterEdges + r.returnBackEdges);
	std::printf("PorchPlan : %u faces, %zu aretes non manifold (%zu coins, %zu angles du PI, %zu bouts de retour), "
	            "%zu sommets non manifold\n",
	            a.mesh.GetNFaces(), r.nonManifoldEdges, r.cornerEdges, r.returnOuterEdges, r.returnBackEdges,
	            r.nonManifoldVertices);
}

// Gardes de la disposition, chacune eprouvee sur un cas qui la viole, puis a egalite (valeurs dyadiques).
TEST(TEST_cgarchi_classical_prostyle_porches, the_layout_refuses_porches_that_would_overlap_and_names_the_field)
{
	EXPECT_EQ(RefusalOf(Porches()), "");
	// Hauteur egale en float, differente en double : acceptee.
	ProstylePorchesSettings nearly = Porches();
	nearly.front.column.height = 8.25 + 1e-9;
	EXPECT_EQ(RefusalOf(nearly), "");
	const double nan = std::numeric_limits<double>::quiet_NaN();
	const double inf = std::numeric_limits<double>::infinity();
	const char *const kNotLength = "n'est pas une longueur finie > 0";
	const char *const kOutOfRange = "est hors de la plage des longueurs representables en float";
	ExpectRefusals({
		// Forme et longueurs.
		{"R1", "front.columnCount", [](ProstylePorchesSettings &s) { s.front.columnCount = 1; }},
		{"R2", "back.columnCount", [](ProstylePorchesSettings &s) { s.back.columnCount = kProstylePorchMaxColumns + 1; }},
		{"R3", "front.endSpacing", [nan](ProstylePorchesSettings &s) { s.front.endSpacing = nan; }, nullptr, kNotLength},
		{"R4", "back.meanSpacing", [](ProstylePorchesSettings &s) { s.back.meanSpacing = -1.0; }, nullptr, kNotLength},
		{"R5", "front.axisPosition", [](ProstylePorchesSettings &s) { s.front.axisPosition = 1e31; }, nullptr, kOutOfRange},
		{"R6", "architraveHeight", [](ProstylePorchesSettings &s) { s.architraveHeight = 0.0; }, nullptr, kNotLength},
		{"R7", "architraveDepth", [inf](ProstylePorchesSettings &s) { s.architraveDepth = inf; }, nullptr, kNotLength},
		{"R8", "back.axisPosition", [](ProstylePorchesSettings &s) { s.back.axisPosition = 1e-39; }, nullptr, kOutOfRange},
		{"R22", "architraveDepth", [](ProstylePorchesSettings &s) { s.architraveDepth = 1e-39; }, nullptr, kOutOfRange},
		{"R23", "front.meanSpacing", [](ProstylePorchesSettings &s) { s.front.meanSpacing = 1e31; }, nullptr, kOutOfRange},
		{"R24", "back.endSpacing", [](ProstylePorchesSettings &s) { s.back.endSpacing = 0.0; }, nullptr, kNotLength},
		// Sommet des abaques au dessus des murs.
		{"R9", "front.column.height", [](ProstylePorchesSettings &s) { s.front.column.height = 8.0; }},
		{"R10", "back.column.height", [](ProstylePorchesSettings &s) { s.back.column.height = 8.5; }},
		// Colonnes voisines.
		{"R11", "front.endSpacing", [](ProstylePorchesSettings &s) { s.front.endSpacing = 1.0; }},
		{"R12", "front.meanSpacing", [](ProstylePorchesSettings &s) { s.front.meanSpacing = 1.0; }},
		{"R13", "back.endSpacing", [](ProstylePorchesSettings &s) { s.back.endSpacing = 1.0; }},
		// Pied des colonnes d'angle le long de X : 9,75 + 0,5 et 10 + 0,4375 au-dela de 9,5.
		{"R14", "front.endSpacing", [](ProstylePorchesSettings &s) { s.front.endSpacing = 4.5; }, "front.meanSpacing"},
		{"R15", "back.endSpacing", [](ProstylePorchesSettings &s) { s.back.meanSpacing = 12.0; }, "back.meanSpacing"},
		// Le long de Y : pied sur le degre, colonnes et poutre devant les antes (3 et 3,5 du degre aux antes).
		{"R16", "front.axisPosition", [](ProstylePorchesSettings &s) { s.front.axisPosition = 0.25; }},
		{"R17", "back.axisPosition", [](ProstylePorchesSettings &s) { s.back.axisPosition = 0.25; }},
		{"R18", "front.axisPosition", [](ProstylePorchesSettings &s) { s.front.axisPosition = 2.5; }},
		{"R19", "back.axisPosition", [](ProstylePorchesSettings &s) { s.back.axisPosition = 3.0; }},
		{"R20", "architraveDepth", [](ProstylePorchesSettings &s) { s.architraveDepth = 4.0; }, "front.axisPosition"},
		{"R21", "architraveDepth",
		 [](ProstylePorchesSettings &s) {
			 s.back.axisPosition = 2.5;
			 s.architraveDepth = 2.25;
		 },
		 "back.axisPosition"},
	});
	// Trois colonnes : le pied d'angle ne depend que de l'intervalle des bouts, seul nomme (9,25 + 0,5).
	ProstylePorchesSettings three = Porches();
	three.front.columnCount = 3;
	three.front.endSpacing = 9.25;
	const std::string corner = RefusalOf(three);
	EXPECT_NE(corner.find("'prostylePorches.front.endSpacing' pose"), std::string::npos) << corner;
	EXPECT_EQ(corner.find("meanSpacing"), std::string::npos) << corner;
	// Reglages de la colonne : refus nommant le porche, suivi du message de la colonne.
	ProstylePorchesSettings frontColumn = Porches();
	frontColumn.front.column.abacusProjection = 0.1;
	EXPECT_EQ(RefusalOf(frontColumn).rfind("Cella : 'prostylePorches.front.column' est refusee : GreekDoricColumn : ", 0), 0u)
	    << RefusalOf(frontColumn);
	ProstylePorchesSettings backColumn = Porches();
	backColumn.back.column.abacusProjection = 0.1;
	EXPECT_EQ(RefusalOf(backColumn).rfind("Cella : 'prostylePorches.back.column' est refusee : GreekDoricColumn : ", 0), 0u)
	    << RefusalOf(backColumn);
	// Acceptations au plus pres des gardes, valeurs dyadiques : chaque garde compare le pied, et non l'abaque, ou la
	// demi-profondeur, et non la profondeur.
	ProstylePorchesSettings cornerFoot = Porches();
	cornerFoot.front.endSpacing = 3.6875;   // angle 8,9375 : pied 9,4375 < 9,5, abaque 9,5625
	EXPECT_EQ(RefusalOf(cornerFoot), "");
	ProstylePorchesSettings axisFoot = Porches();
	axisFoot.front.axisPosition = 0.5625;   // entre le pied 0,5 et l'abaque 0,625
	EXPECT_EQ(RefusalOf(axisFoot), "");
	ProstylePorchesSettings deep = Porches();
	deep.architraveDepth = 3.25;   // 1,25 + 1,625 = 2,875 < 3 ; 1,5 + 1,625 = 3,125 < 3,5
	EXPECT_EQ(RefusalOf(deep), "");
	// Bornes atteintes : 64 colonnes fines (entraxe 0,25, angle 7,875), longueurs FLT_MIN et kKrepisMaxLength.
	ProstylePorchesSettings many = Porches();
	many.front.column = ThinColumn();
	many.front.columnCount = kProstylePorchMaxColumns;
	many.front.endSpacing = 0.25;
	many.front.meanSpacing = 0.25;
	EXPECT_EQ(RefusalOf(many), "");
	ProstylePorchesSettings thin = Porches();
	thin.architraveHeight = static_cast<double>(std::numeric_limits<float>::min());
	EXPECT_EQ(RefusalOf(thin), "");
	ProstylePorchesSettings tall = Porches();
	tall.architraveHeight = kKrepisMaxLength;
	EXPECT_EQ(RefusalOf(tall), "");
	// Plan sans antes, disposition vide.
	CellaPlanSettings bare = PorchPlan();
	bare.antae.reset();
	EXPECT_EQ(RefusalOf(Porches(), LayoutGreekCellaPlan(bare, StylobateLayout())).rfind("Cella : porches prostyles sans antes", 0),
	          0u);
	EXPECT_EQ(RefusalOf(Porches(), CellaPlanLayout {}).rfind("Cella : disposition vide", 0), 0u);
	// Gardes strictes a egalite : chaque cas touche la borne exactement.
	ExpectRefusals({
		{"E1", "front.endSpacing", [](ProstylePorchesSettings &s) { s.front.endSpacing = 1.25; }},   // 2 x 0,625
		{"E2", "front.meanSpacing", [](ProstylePorchesSettings &s) { s.front.meanSpacing = 1.25; }},
		{"E3", "front.endSpacing", [](ProstylePorchesSettings &s) { s.front.endSpacing = 3.75; }, "front.meanSpacing"},   // 9 + 0,5
		{"E4", "back.endSpacing", [](ProstylePorchesSettings &s) { s.back.meanSpacing = 10.125; }, "back.meanSpacing"},   // 9,0625 + 0,4375
		{"E5", "front.axisPosition", [](ProstylePorchesSettings &s) { s.front.axisPosition = 0.5; }},
		{"E6", "back.axisPosition", [](ProstylePorchesSettings &s) { s.back.axisPosition = 0.4375; }},
		{"E7", "front.axisPosition", [](ProstylePorchesSettings &s) { s.front.axisPosition = 2.375; }},   // 2,375 + 0,625 = 3
		{"E8", "back.axisPosition", [](ProstylePorchesSettings &s) { s.back.axisPosition = 2.9375; }},    // + 0,5625 = 3,5
		{"E9", "architraveDepth", [](ProstylePorchesSettings &s) { s.architraveDepth = 3.5; }, "front.axisPosition"},   // 1,25 + 1,75
		{"E10", "architraveDepth",
		 [](ProstylePorchesSettings &s) {
			 s.back.axisPosition = 2.5;
			 s.architraveDepth = 2.0;
		 },
		 "back.axisPosition"},   // 2,5 + 1 = 3,5
	});
}
