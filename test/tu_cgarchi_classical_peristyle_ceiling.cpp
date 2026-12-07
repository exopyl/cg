#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <functional>
#include <iterator>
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
#include <cgarchi/classical_greek_entablature.h>
#include <cgarchi/classical_greek_naos_colonnade.h>
#include <cgarchi/classical_greek_pediment.h>
#include <cgarchi/classical_greek_peristyle_ceiling.h>
#include <cgarchi/classical_greek_prostyle_porches.h>
#include <cgarchi/classical_krepis.h>
#include <cgarchi/classical_monument.h>
#include <cgarchi/classical_temple.h>
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/mesh_validation.h"
#include "greek_doric_test_support.h"

// ===========================================================================
//  Plafonds des pteras de la cella generalisee (lots P9b a P9d ; registre
//  CG-20 a CG-22, CE-55, PA-44 a PA-60)
// ===========================================================================
//
// Temple dyadique, celui du test de la colonnade du naos (lot P8d), avec un
// entablement de neuf bandes de 0,25 (anneau de 8,75 a 11, face interieure a
// 0,75 des axes : |X| = 10,25, |Y| = 26,25) et le fronton synthetique. Frise de
// la cella : thranos des porches de |Y| = 23,75 a 24,75 a l'avant, de 23,5 a
// 24,5 a l'arriere, dessus a 10,9375.
// Plafonds : 3 poutres par pteron, entraxe 4, section 0,5 x 0,125, longueur
// 2,25 (bout a |Y| = 24, sur les deux thranos) ; blocs de 0,25 x 0,125 ; dalles
// de 3,75 (g = 0,125), largeurs 0,375, 0,375 et 0,5 (0,25 a l'avant),
// epaisseur 0,125 ; caissons de 0,25 (fond 0,125), marge 0,5, profondeur
// 0,03125, 2 par dalle et 2 en travers. Dessus des poutres a 11,0625, des
// dalles a 11,1875 : au-dessus de l'anneau, dans les poches du comble.
// Flancs (WithFlanks) : murs lateraux de la frise de |X| = 8 a 9,25 ; flanc de
// |Y| <= 24 (bouts des poutres) ; bloc de 0,75 x 0,125 au nu exterieur (|X| de
// 8,5 a 9,25) ; solide de |X| 8,5 a l'anneau, epais de 0,125, pas vise 6,25 :
// 48 / 6,25 = 7,68, d'ou 8 dalles-poutres au pas de 6 ; caissons de 0,25 (fond
// 0,125, profondeur 0,03125), 2 par dalle-poutre au pas de 0,5 sur la portee
// libre de 9,25 a 10,25.
// Porches (WithPorches, avec les flancs) : retours de |X| = 7,75 a 9,375 ; murs
// transversaux avant de Y = -21 a -19, arriere de 18,5 a 20,5 ; 3 poutres au pas
// de 3,75, de 0,5 x 0,03125 (dessus a 10,96875, sous l'anneau a 11) ;
// demi-poutres de 1, en saillie de 0,5 (|X| de 7,25 a 8,25) ; poutres de |Y| =
// 24 au milieu du mur (20 a l'avant, 19,5 a l'arriere) ; dalles de 0,125,
// nervure de 0,125, du nu du mur au thranos (Y de -23,75 a -21 et de 20,5 a
// 23,5) ; caissons de 0,25 (fond 0,125, profondeur 0,03125), 2 x 2 par dalle.
// Les valeurs attendues sont ecrites a la main depuis les reglages, jamais
// recalculees par une expression du test ; les gardes strictes sont eprouvees a
// egalite (refus) et a 2^-20 du cote de l'acceptation (la regle ne refuse plus).

using namespace cgarchi::classical;

namespace {

const double kStep20 = std::ldexp(1.0, -20);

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
	s.front = {Column(1.0, 0.75, 8.25), 6, 3.0, 3.5, 1.25};
	s.back = {Column(0.875, 0.625, 8.25), 4, 4.0, 4.5, 1.5};
	s.architraveHeight = 1.25;
	s.architraveDepth = 1.0;
	return s;
}

PteronCeilingSettings Ceilings ()
{
	PteronCeilingSettings s;
	s.eastBeamCount = 3;
	s.westBeamCount = 3;
	s.beamSpacing = 4.0;
	s.beamWidth = 0.5;
	s.beamHeight = 0.125;
	s.beamLength = 2.25;
	s.blockWidth = 0.25;
	s.blockHeight = 0.125;
	s.slabLength = 3.75;
	s.slabOuterWidth = 0.375;
	s.slabMiddleWidth = 0.375;
	s.slabInnerWidth = 0.5;
	s.eastInnerSlabWidth = 0.25;
	s.slabThickness = 0.125;
	s.cofferOpening = 0.25;
	s.cofferFloor = 0.125;
	s.cofferMargin = 0.5;
	s.cofferDepth = 0.03125;
	s.cofferRows = 2;
	s.cofferColumns = 2;
	return s;
}

PteronFlankSettings Flanks ()
{
	PteronFlankSettings f;
	f.slabPitch = 6.25;
	f.slabThickness = 0.125;
	f.cofferOpening = 0.25;
	f.cofferFloor = 0.125;
	f.cofferDepth = 0.03125;
	f.cofferRows = 2;
	f.blockWidth = 0.75;
	f.blockHeight = 0.125;
	return f;
}

PteronCeilingSettings WithFlanks ()
{
	PteronCeilingSettings s = Ceilings();
	s.flanks = Flanks();
	return s;
}

PorchCeilingSettings DyadicPorches ()
{
	PorchCeilingSettings p;
	p.beamCount = 3;
	p.beamSpacing = 3.75;
	p.beamWidth = 0.5;
	p.beamHeight = 0.03125;
	p.halfBeamWidth = 1.0;
	p.halfBeamOverhang = 0.5;
	p.wallBearing = 2.0;
	p.slabThickness = 0.125;
	p.slabRib = 0.125;
	p.cofferOpening = 0.25;
	p.cofferFloor = 0.125;
	// Ordre des cotes du Parthenon : dessus des poutres (10,96875) < base du comble (11) < premier ressaut
	// (11,0078125) < fond des caissons (11,046875) < dessus des dalles (11,09375).
	p.cofferDepth = 0.078125;
	p.cofferRows = 2;
	p.cofferColumns = 2;
	return p;
}

PteronCeilingSettings WithPorches ()
{
	PteronCeilingSettings s = WithFlanks();
	s.porches = DyadicPorches();
	return s;
}

// Temple dyadique avec entablement et frise ; avec `pediment`, le fronton synthetique ; avec `ceilings`, les plafonds.
TempleSettings DyadicTemple (bool pediment, std::optional<PteronCeilingSettings> ceilings = Ceilings())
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
	t.column = Column(1.0, 0.75, 8.25);
	t.cornerColumn = t.column;
	GreekEntablatureSettings e = cgarchi_test::SyntheticEntablatureSettings();
	for (EntablatureBand &b : e.bands)
		b.height = 0.25;
	e.innerFace = 0.75;
	t.entablature = e;
	if (pediment)
	{
		// Fronton synthetique a la pente 1 : 1, haut de la corniche a 11 au-dessus de la base du comble dans l'axe
		// (pied du haut a |X| = 11) : pan a 0,75 au-dessus de la base a la face interieure de l'anneau.
		t.pediment = cgarchi_test::SyntheticPedimentSettings();
		t.pediment->rakingRun = 1.0;
		t.pediment->apexRise = 11.0;
	}
	t.cellaPlan = PorchPlan();
	t.prostylePorches = Porches();
	CellaFriezeSettings frieze;
	frieze.wallArchitraveHeight = 1.25;
	frieze.friezeHeight = 0.125;
	frieze.thranosHeight = 0.0625;
	t.cellaFrieze = frieze;
	t.pteronCeilings = ceilings;
	return t;
}

template <class F>
std::string ThrownBy (F f)
{
	try
	{
		f();
	}
	catch (const std::exception &e)
	{
		return e.what();
	}
	return std::string();
}

// Frise du temple dyadique (sans plafonds), calculee une fois.
const CellaFriezeLayout &Frieze ()
{
	static const CellaFriezeLayout frieze = *LayoutTemple(DyadicTemple(false, std::nullopt)).cellaFrieze;
	return frieze;
}

std::string RefusalOf (const PteronCeilingSettings &s, double ringX = 10.25, double ringY = 26.25)
{
	return ThrownBy([&] { BuildGreekPteronCeilingPieces(s, LayoutGreekPteronCeilings(s, Frieze(), ringX, ringY)); });
}

// Vide si le refus nomme le champ de l'objet `object` et la regle ; sinon le refus obtenu.
std::string RefusalMisses (const std::string &what, const char *field, const char *rule,
                           const char *object = "pteronEastWest")
{
	const bool named = what.rfind(std::string("Plafonds des pteras : 'ceilings.") + object + "." + field + "' ", 0) == 0;
	return named && what.find(rule) != std::string::npos ? std::string() : std::string(field) + " / " + rule + " : '" + what + "'";
}

struct Guard
{
	const char *id;
	const char *field;
	const char *rule;
	std::function<void (PteronCeilingSettings &)> refused;
	std::function<void (PteronCeilingSettings &)> accepted;   // la regle ne refuse plus (vide : aucune)
};

// Gardes des pteras est et ouest (`base` sans flancs) ou des flancs (`base` avec flancs, objet pteronFlanks).
void ExpectGuards (const std::vector<Guard> &guards, const PteronCeilingSettings &base = Ceilings(),
                   const char *object = "pteronEastWest")
{
	for (const Guard &g : guards)
	{
		SCOPED_TRACE(g.id);
		PteronCeilingSettings s = base;
		g.refused(s);
		EXPECT_EQ(RefusalMisses(RefusalOf(s), g.field, g.rule, object), "");
		if (g.accepted)
		{
			PteronCeilingSettings a = base;
			g.accepted(a);
			const std::string what = RefusalOf(a);
			EXPECT_EQ(what.find(g.rule), std::string::npos) << what;
		}
	}
}

void ExpectFlankGuards (const std::vector<Guard> &guards)
{
	ExpectGuards(guards, WithFlanks(), "pteronFlanks");
}

// Temple construit : maillage, parties, disposition.
struct BuiltTemple
{
	TempleSettings settings;
	TempleLayout layout;
	std::unique_ptr<Mesh> mesh;
	std::vector<TempleMeshPart> parts;
};

BuiltTemple Build (const TempleSettings &t)
{
	BuiltTemple b;
	b.settings = t;
	b.mesh = BuildTempleMesh(t, &b.layout, &b.parts);
	return b;
}

bool IsPteronCeiling (TempleElement e)
{
	return e == TempleElement::CeilingBeam || e == TempleElement::CeilingBlock || e == TempleElement::CeilingSlab ||
	       e == TempleElement::PorchCeilingBeam || e == TempleElement::PorchCeilingHalfBeam ||
	       e == TempleElement::PorchCeilingSlab;
}

// Etiquettes du classement des contacts : le reste (anneau, comble, frise sauf le thranos), le thranos, les pieces.
enum Tag : int
{
	kBase = 0,
	kRing = 1,
	kRoof = 2,
	kThranos = 3,
	kBeam = 10,
	kBlock = 11,
	kSlab = 12,
	kFlankBlock = 13,
	kFlankSlab = 14,
	kPorchBeam = 15,
	kPorchHalfBeam = 16,
	kPorchSlab = 17,
};

int TagOf (const TempleAddress &a)
{
	const bool flank = a.side == PeristyleSide::Left || a.side == PeristyleSide::Right;
	switch (a.element)
	{
	case TempleElement::Entablature:        return kRing;
	case TempleElement::Roof:               return kRoof;
	case TempleElement::CellaThranos:
	case TempleElement::CellaThranosReturn: return kThranos;
	case TempleElement::CeilingBeam:        return kBeam;
	case TempleElement::CeilingBlock:       return flank ? kFlankBlock : kBlock;
	case TempleElement::CeilingSlab:        return flank ? kFlankSlab : kSlab;
	case TempleElement::PorchCeilingBeam:     return kPorchBeam;
	case TempleElement::PorchCeilingHalfBeam: return kPorchHalfBeam;
	case TempleElement::PorchCeilingSlab:     return kPorchSlab;
	case TempleElement::CellaWallArchitrave:
	case TempleElement::CellaFrieze:
	case TempleElement::CellaFriezeReturn:
	case TempleElement::CellaRaisedCrossWall: return kBase;
	default:                                return -1;   // hors du sous-assemblage
	}
}

struct Assembly
{
	Mesh mesh;
	std::vector<int> owner;
};

// Sous-assemblage (methode PL8) : anneau, comble, frise de la cella et plafonds, concatenes sans soudure.
Assembly SubAssemblyOf (const BuiltTemple &t)
{
	Assembly a;
	std::vector<float> vertices;
	std::vector<unsigned> faces;
	const std::vector<float> &v = t.mesh->GetVertices();
	for (const TempleMeshPart &p : t.parts)
	{
		const int tag = TagOf(p.address);
		if (tag < 0)
			continue;
		const unsigned base = static_cast<unsigned>(vertices.size() / 3);
		vertices.insert(vertices.end(), v.begin() + 3 * p.firstVertex, v.begin() + 3 * (p.firstVertex + p.vertexCount));
		for (unsigned f = p.firstFace; f < p.firstFace + p.faceCount; ++f)
		{
			for (unsigned j = 0; j < 3; ++j)
				faces.push_back(base + static_cast<unsigned>(t.mesh->GetFaceVertex(f, j)) - p.firstVertex);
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

// Liste fermee du registre (plan 4, sections 25.6, 25.18 et 25.20), contacts des plafonds des pteras, des flancs et
// des porches ; poches des porches : C37 et C38, comme celles des flancs.
std::map<ContactKey, const char *> ListedContacts ()
{
	return {
		{{kThranos, kBeam, 2}, "C33"},
		{{kRing, kBeam, 1}, "C34"},
		{{kRing, kBlock, 0}, "C34"},
		{{kRing, kBlock, 1}, "C34"},
		{{kRing, kSlab, 0}, "C34"},
		{{kThranos, kBlock, 2}, "C35"},
		{{kBeam, kBlock, 0}, "C35"},
		{{kBeam, kSlab, 2}, "C36"},
		{{kRoof, kSlab, 2}, "C37"},
		{{kRoof, kBeam, 1}, "C38"},
		{{kRoof, kBlock, 0}, "C38"},
		{{kRoof, kBlock, 1}, "C38"},
		{{kRoof, kSlab, 0}, "C38"},
		{{kRoof, kFlankSlab, 2}, "C37"},
		{{kRoof, kFlankBlock, 0}, "C38"},
		{{kRoof, kFlankSlab, 0}, "C38"},
		{{kThranos, kFlankBlock, 2}, "C39"},
		{{kFlankBlock, kFlankSlab, 2}, "C40"},
		{{kRing, kFlankSlab, 0}, "C40"},
		{{kBeam, kFlankBlock, 1}, "C41"},
		{{kBlock, kFlankBlock, 1}, "C41"},
		{{kBase, kPorchBeam, 2}, "C42"},
		{{kBase, kPorchHalfBeam, 2}, "C42"},
		{{kThranos, kPorchBeam, 2}, "C42"},
		{{kThranos, kPorchHalfBeam, 2}, "C42"},
		{{kBeam, kPorchBeam, 1}, "C43"},
		{{kBlock, kPorchBeam, 1}, "C43"},
		{{kBlock, kPorchHalfBeam, 1}, "C43"},
		{{kPorchBeam, kPorchSlab, 2}, "C44"},
		{{kPorchHalfBeam, kPorchSlab, 2}, "C44"},
		{{kRoof, kPorchSlab, 2}, "C37"},
		{{kRoof, kPorchSlab, 0}, "C38"},
		{{kRoof, kPorchSlab, 1}, "C38"},
	};
}

// Enregistrement non manifold : position de ses sommets (deux pour une arete, un pour un sommet), etiquettes des
// faces incidentes.
struct NonManifold
{
	std::vector<std::array<float, 3>> points;
	std::set<int> tags;
	bool operator< (const NonManifold &o) const { return std::tie(points, tags) < std::tie(o.points, o.tags); }
};

struct ContactReport
{
	std::map<std::string, std::size_t> byContact;   // recouvrements par contact nomme
	std::map<ContactKey, std::size_t> byKey;         // recouvrements par paire d'etiquettes et axe listee
	std::size_t base = 0;                            // entre pieces du reste
	std::map<ContactKey, std::size_t> baseByKey;     // les memes, par paire d'etiquettes et axe
	std::size_t outside = 0;
	std::size_t nonManifoldEdges = 0, nonManifoldVertices = 0, boundaryEdges = 0;
	std::multiset<NonManifold> nonManifold;
};

ContactReport ClassifyContacts (const Assembly &a)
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
		if (rec.kind == MeshDefect::NonManifoldEdge || rec.kind == MeshDefect::NonManifoldVertex)
		{
			NonManifold n;
			for (const unsigned v : rec.vertices)
			{
				std::array<float, 3> p;
				a.mesh.GetVertex(v, p.data());
				n.points.push_back(p);
			}
			std::sort(n.points.begin(), n.points.end());
			for (const unsigned f : rec.faces)
				n.tags.insert(a.owner[f]);
			c.nonManifold.insert(n);
			continue;
		}
		if (rec.kind != MeshDefect::SelfIntersection && rec.kind != MeshDefect::DuplicateFace)
			continue;
		int x = a.owner[rec.faces[0]], y = a.owner[rec.faces[1]];
		if (x < kBeam && y < kBeam)
		{
			++c.base;
			++c.baseByKey[ContactKey {std::min(x, y), std::max(x, y), CoplanarAxis(a.mesh, rec.faces[0], rec.faces[1])}];
			continue;
		}
		if (x > y)
			std::swap(x, y);
		const ContactKey key {x, y, CoplanarAxis(a.mesh, rec.faces[0], rec.faces[1])};
		const auto named = listed.find(key);
		if (named != listed.end())
		{
			++c.byContact[named->second];
			++c.byKey[key];
		}
		else
		{
			++c.outside;
			ADD_FAILURE() << "recouvrement hors liste : etiquettes " << x << " et " << y << ", axe " << std::get<2>(key);
		}
	}
	c.nonManifoldEdges = r.Count(MeshDefect::NonManifoldEdge);
	c.nonManifoldVertices = r.Count(MeshDefect::NonManifoldVertex);
	c.boundaryEdges = r.Count(MeshDefect::BoundaryEdge);
	for (std::size_t kind = 0; kind < kMeshDefectCount; ++kind)
		if (r.counts[kind] != 0)
			std::printf("  %s : %zu\n", MeshDefectName(static_cast<MeshDefect>(kind)), r.counts[kind]);
	return c;
}

} // namespace

// CG-20, PA-48 a PA-51 : disposition ; valeurs ecrites, exactes (sommes de dyadiques).
TEST(TEST_cgarchi_classical_peristyle_ceiling, the_ceilings_are_laid_out_between_the_ring_and_the_porch_thranos)
{
	const CellaFriezeLayout &f = Frieze();
	ASSERT_EQ(f.front.outer, -24.75);
	ASSERT_EQ(f.front.inner, -23.75);
	ASSERT_EQ(f.back.inner, 23.5);
	ASSERT_EQ(f.back.outer, 24.5);
	ASSERT_EQ(f.top, 10.9375);
	const PteronCeilingsLayout l = LayoutGreekPteronCeilings(Ceilings(), f, 10.25, 26.25);
	EXPECT_EQ(l.ringX, 10.25);
	EXPECT_EQ(l.beamFoot, 10.9375);
	EXPECT_EQ(l.beamTop, 11.0625);
	EXPECT_EQ(l.blockTop, 11.0625);
	EXPECT_EQ(l.slabTop, 11.1875);
	EXPECT_EQ(l.cofferPitchX, 2.5);
	EXPECT_EQ(l.cofferFrame, 0.0625);
	for (const PteronCeilingLayout *side : {&l.east, &l.west})
	{
		const bool front = side == &l.east;
		SCOPED_TRACE(front ? "avant" : "arriere");
		EXPECT_EQ(side->side, front ? PeristyleSide::Front : PeristyleSide::Back);
		EXPECT_EQ(side->beamAxes, (std::vector<double> {-4.0, 0.0, 4.0}));
		EXPECT_EQ(side->bays, (std::vector<std::array<double, 2>> {{-10.25, -4.25}, {-3.75, -0.25}, {0.25, 3.75}, {4.25, 10.25}}));
		EXPECT_EQ(side->slabs,
		          (std::vector<std::array<double, 2>> {{-10.25, -4.125}, {-3.875, -0.125}, {0.125, 3.875}, {4.125, 10.25}}));
		EXPECT_EQ(side->beams, front ? (std::array<double, 2> {-26.25, -24.0}) : (std::array<double, 2> {24.0, 26.25}));
		EXPECT_EQ(side->ringBlocks, front ? (std::array<double, 2> {-26.25, -26.0}) : (std::array<double, 2> {26.0, 26.25}));
		EXPECT_EQ(side->porchBlocks, front ? (std::array<double, 2> {-24.25, -24.0}) : (std::array<double, 2> {24.0, 24.25}));
		EXPECT_EQ(side->slabY, front ? (std::array<double, 2> {-26.0, -25.0}) : (std::array<double, 2> {24.75, 26.0}));
		EXPECT_EQ(side->cofferPitchY, front ? 0.5 : 0.625);
		EXPECT_EQ(side->pocket.x0, -10.25);
		EXPECT_EQ(side->pocket.x1, 10.25);
		EXPECT_EQ(side->pocket.y0, side->beams[0]);
		EXPECT_EQ(side->pocket.y1, side->beams[1]);
		EXPECT_EQ(side->pocket.zTop, 11.1875);
	}
}

// Pieces : par pteron, 3 poutres, 8 blocs (deux par travee), 4 dalles ; chacune fermee, une composante, F = 2 V - 4 ;
// poutres et blocs : boites de 8 sommets et 12 faces aux bornes de la disposition.
TEST(TEST_cgarchi_classical_peristyle_ceiling, the_pieces_are_closed_boxes_and_coffered_slabs_in_order)
{
	const PteronCeilingSettings s = Ceilings();
	const PteronCeilingsLayout l = LayoutGreekPteronCeilings(s, Frieze(), 10.25, 26.25);
	const std::vector<PteronCeilingPiece> pieces = BuildGreekPteronCeilingPieces(s, l);
	ASSERT_EQ(pieces.size(), 30u);
	using E = PteronCeilingElement;
	for (std::size_t k = 0; k < pieces.size(); ++k)
	{
		SCOPED_TRACE(k);
		const std::size_t local = k % 15;
		const PteronCeilingPiece &p = pieces[k];
		EXPECT_EQ(p.side, k < 15 ? PeristyleSide::Front : PeristyleSide::Back);
		EXPECT_EQ(p.element, local < 3 ? E::Beam : local < 11 ? E::Block : E::Slab);
		EXPECT_EQ(p.index, static_cast<int>(local < 3 ? local : local < 11 ? local - 3 : local - 11));
		const Mesh &m = *p.mesh;
		if (p.element != E::Slab)
		{
			EXPECT_EQ(m.GetNVertices(), 8u);
			EXPECT_EQ(m.GetNFaces(), 12u);
		}
		EXPECT_EQ(m.GetNFaces(), 2 * m.GetNVertices() - 4);
		MeshValidationOptions options;
		options.expectedComponents = 1;
		const MeshValidationReport v = ValidateMesh(m, options);
		for (std::size_t kind = 0; kind < kMeshDefectCount; ++kind)
			EXPECT_EQ(v.counts[kind], 0u) << MeshDefectName(static_cast<MeshDefect>(kind));
		EXPECT_TRUE(v.IsValid());
		EXPECT_GT(v.signedVolume, 0.0);
	}
	// Bloc du bout des poutres de la travee 2 de l'arriere (rang 5) : X de 0,25 a 3,75, Y de 24 a 24,25, Z de 10,9375 a
	// 11,0625.
	const Mesh &block = *pieces[15 + 3 + 5].mesh;
	float lo[3] = {INFINITY, INFINITY, INFINITY}, hi[3] = {-INFINITY, -INFINITY, -INFINITY};
	for (unsigned v = 0; v < block.GetNVertices(); ++v)
	{
		float q[3];
		block.GetVertex(v, q);
		for (int i = 0; i < 3; ++i)
		{
			lo[i] = std::min(lo[i], q[i]);
			hi[i] = std::max(hi[i], q[i]);
		}
	}
	EXPECT_EQ(lo[0], 0.25f);
	EXPECT_EQ(hi[0], 3.75f);
	EXPECT_EQ(lo[1], 24.0f);
	EXPECT_EQ(hi[1], 24.25f);
	EXPECT_EQ(lo[2], 10.9375f);
	EXPECT_EQ(hi[2], 11.0625f);
	EXPECT_EQ(ThrownBy([&] { BuildGreekPteronCeilingPieces(s, PteronCeilingsLayout {}); }).rfind(
	              "Plafonds des pteras : disposition vide", 0),
	          0u);
}

// Refus du module, dans l'ordre documente ; gardes strictes a egalite et a 2^-20, gardes larges a egalite (acceptee)
// et a 2^-20 au-dela (refusee).
TEST(TEST_cgarchi_classical_peristyle_ceiling, the_layout_refuses_each_guard_by_name)
{
	EXPECT_EQ(RefusalOf(Ceilings()), "");
	EXPECT_EQ(ThrownBy([] { LayoutGreekPteronCeilings(Ceilings(), CellaFriezeLayout {}, 10.25, 26.25); })
	              .rfind("Plafonds des pteras : frise de la cella vide ou hors de l'anneau", 0),
	          0u);
	// Face exterieure du thranos avant (24,75) a la face interieure de l'anneau : refus ; a 2^-20 en deca, la regle se
	// tait (le bout des poutres passe alors au-dela du thranos).
	EXPECT_EQ(RefusalOf(Ceilings(), 10.25, 24.75).rfind("Plafonds des pteras : frise de la cella vide", 0), 0u);
	EXPECT_EQ(RefusalOf(Ceilings(), 10.25, 24.75 + kStep20).find("frise de la cella vide"), std::string::npos);

	ExpectGuards({
		{"comptes est", "eastBeamCount", "compte moins de un poutre", [](PteronCeilingSettings &s) { s.eastBeamCount = 0; }, {}},
		{"comptes ouest", "westBeamCount", "compte plus de 64 poutre",
		 [](PteronCeilingSettings &s) { s.westBeamCount = 65; }, {}},
		{"rangs", "cofferRows", "compte moins de deux caissons", [](PteronCeilingSettings &s) { s.cofferRows = 1; }, {}},
		{"colonnes", "cofferColumns", "compte plus de 64 caisson", [](PteronCeilingSettings &s) { s.cofferColumns = 65; }, {}},
		{"longueur NaN", "beamSpacing", "n'est pas une longueur finie",
		 [](PteronCeilingSettings &s) { s.beamSpacing = std::numeric_limits<double>::quiet_NaN(); }, {}},
		{"longueur nulle", "cofferDepth", "n'est pas une longueur finie", [](PteronCeilingSettings &s) { s.cofferDepth = 0.0; }, {}},
		{"longueur hors plage", "slabThickness", "hors de la plage",
		 [](PteronCeilingSettings &s) { s.slabThickness = 1e-39; }, {}},
		{"poutres jointives", "beamSpacing", "ne depasse pas la largeur des poutres",
		 [](PteronCeilingSettings &s) { s.beamWidth = 4.0; }, [](PteronCeilingSettings &s) { s.beamWidth = 4.0 - kStep20; }},
		{"dalles jointives", "slabLength", "atteint le pas des poutres", [](PteronCeilingSettings &s) { s.slabLength = 4.0; },
		 [](PteronCeilingSettings &s) { s.slabLength = 4.0 - kStep20; }},
		{"dalles sans appui", "slabLength", "ne depasse pas le vide entre deux poutres",
		 [](PteronCeilingSettings &s) { s.slabLength = 3.5; }, [](PteronCeilingSettings &s) { s.slabLength = 3.5 + kStep20; }},
		{"bout au-dela du thranos", "beamLength", "au-dela de la face interieure du thranos du porche avant",
		 [](PteronCeilingSettings &s) { s.beamLength = 2.5 + kStep20; }, [](PteronCeilingSettings &s) { s.beamLength = 2.5; }},
		{"bout hors du thranos", "beamLength", "n'atteint pas le thranos du porche arriere",
		 [](PteronCeilingSettings &s) { s.beamLength = 1.75; }, [](PteronCeilingSettings &s) { s.beamLength = 1.75 + kStep20; }},
		{"blocs jointifs", "blockWidth", "met les deux blocs d'une travee au contact",
		 [](PteronCeilingSettings &s) { s.blockWidth = 1.125; }, [](PteronCeilingSettings &s) { s.blockWidth = 1.125 - kStep20; }},
		{"bloc hors du thranos", "blockWidth", "au-dela de la face exterieure du thranos du porche arriere",
		 [](PteronCeilingSettings &s) { s.blockWidth = 0.5 + kStep20; }, [](PteronCeilingSettings &s) { s.blockWidth = 0.5; }},
		{"blocs trop hauts", "blockHeight", "depasse la hauteur des poutres",
		 [](PteronCeilingSettings &s) { s.blockHeight = 0.125 + kStep20; }, [](PteronCeilingSettings &s) { s.blockHeight = 0.125; }},
		{"dalles avant", "eastInnerSlabWidth", "porte les dalles au-dela",
		 [](PteronCeilingSettings &s) { s.eastInnerSlabWidth = 0.5 + kStep20; },
		 [](PteronCeilingSettings &s) { s.eastInnerSlabWidth = 0.5; }},
		{"dalles arriere", "slabInnerWidth", "porte les dalles au-dela",
		 [](PteronCeilingSettings &s) { s.slabInnerWidth = 0.75 + kStep20; }, [](PteronCeilingSettings &s) { s.slabInnerWidth = 0.75; }},
		{"sans cadre", "cofferFloor", "pas de cadre", [](PteronCeilingSettings &s) { s.cofferFloor = 0.25; },
		 [](PteronCeilingSettings &s) { s.cofferFloor = 0.25 - kStep20; }},
		{"profondeur", "cofferDepth", "atteint l'epaisseur des dalles", [](PteronCeilingSettings &s) { s.cofferDepth = 0.125; }, {}},
		{"marge", "cofferMargin", "ne laisse pas de plein", [](PteronCeilingSettings &s) { s.cofferMargin = 1.625; },
		 [](PteronCeilingSettings &s) { s.cofferMargin = 1.625 - kStep20; }},
		{"en travers", "cofferColumns", "en travers du pteron avant", [](PteronCeilingSettings &s) { s.cofferOpening = 0.5; },
		 [](PteronCeilingSettings &s) { s.cofferOpening = 0.5 - kStep20; }},
	});
	// Boites confondues en float. Pied des poutres et des blocs a 10,9375 (pas du float 2^-20 dans [8, 16)) : une hauteur
	// de 2^-22 s'y arrondit au pied, refus ; une de 2^-20, le float suivant, est admise. Faces des blocs a 26,25 (anneau)
	// et 24 (bout des poutres), pas 2^-19 dans [16, 32) : une largeur de 2^-21 s'y arrondit, refus ; 2^-19 est admise.
	const double kStep19 = std::ldexp(1.0, -19), kStep21 = std::ldexp(1.0, -21), kStep22 = std::ldexp(1.0, -22);
	ASSERT_EQ(Frieze().top, 10.9375);
	ExpectGuards({
		{"poutres plates en float", "beamHeight", "confond le pied et le dessus des poutres",
		 [=](PteronCeilingSettings &s) { s.beamHeight = s.blockHeight = kStep22; },
		 [=](PteronCeilingSettings &s) { s.beamHeight = s.blockHeight = kStep20; }},
		{"blocs plats en float", "blockHeight", "confond le pied et le dessus des blocs",
		 [=](PteronCeilingSettings &s) { s.blockHeight = kStep22; }, [](PteronCeilingSettings &s) { s.blockHeight = kStep20; }},
		{"blocs minces en float", "blockWidth", "confond les deux faces d'un bloc",
		 [=](PteronCeilingSettings &s) { s.blockWidth = kStep21; }, [=](PteronCeilingSettings &s) { s.blockWidth = kStep19; }},
	});
	// Admises sans aucun refus, jusqu'aux pieces.
	PteronCeilingSettings flat = Ceilings();
	flat.beamHeight = flat.blockHeight = kStep20;
	EXPECT_EQ(RefusalOf(flat), "");
	PteronCeilingSettings thin = Ceilings();
	thin.blockWidth = kStep19;
	EXPECT_EQ(RefusalOf(thin), "");
	// Grille d'une ouverture de 2^-40 : ses lignes se confondent en float.
	PteronCeilingSettings tiny = Ceilings();
	tiny.cofferOpening = std::ldexp(1.0, -40);
	tiny.cofferFloor = std::ldexp(1.0, -41);
	EXPECT_NE(RefusalOf(tiny).find("confond deux lignes de la grille des caissons"), std::string::npos) << RefusalOf(tiny);
	// Face exterieure de la poutre extreme au contact de l'anneau (4,25), en float ; a 2^-20 au-dela, la regle se tait.
	EXPECT_EQ(RefusalMisses(RefusalOf(Ceilings(), 4.25), "eastBeamCount", "au contact de la face interieure de l'anneau"), "");
	EXPECT_EQ(RefusalOf(Ceilings(), 4.25 + kStep20).find("eastBeamCount"), std::string::npos);
	PteronCeilingSettings west = Ceilings();
	west.eastBeamCount = 1;
	EXPECT_EQ(RefusalMisses(RefusalOf(west, 4.25), "westBeamCount", "au contact de la face interieure de l'anneau"), "");
}

// Temple (CE-55, MO-P10) : refus dans l'ordre documente ; plafonds construits en dernier, une poche du comble par
// pteron, dessus des dalles sous les pans.
TEST(TEST_cgarchi_classical_peristyle_ceiling, the_temple_builds_the_ceilings_last_in_their_roof_pockets)
{
	const auto refusal = [](const TempleSettings &t) { return ThrownBy([&] { LayoutTemple(t); }); };
	TempleSettings refined = DyadicTemple(true);
	refined.refinement = cgarchi_test::SyntheticRefinementSettings();
	EXPECT_EQ(refusal(refined).rfind("Temple : 'ceilings' et 'refinement' ne se combinent pas", 0), 0u) << refusal(refined);
	TempleSettings both = DyadicTemple(true);
	both.eastCeiling = EastCeilingSettings {};
	EXPECT_EQ(refusal(both).rfind("Temple : 'ceilings' et 'eastCeiling' ou 'flankCeilings' s'excluent", 0), 0u) << refusal(both);
	TempleSettings flanks = DyadicTemple(true);
	flanks.flankCeilings = FlankCeilingSettings {};
	EXPECT_EQ(refusal(flanks).rfind("Temple : 'ceilings' et 'eastCeiling' ou 'flankCeilings' s'excluent", 0), 0u)
		<< refusal(flanks);
	TempleSettings noFrieze = DyadicTemple(true);
	noFrieze.cellaFrieze.reset();
	EXPECT_EQ(refusal(noFrieze).rfind("Temple : 'ceilings' demande la frise de la cella", 0), 0u) << refusal(noFrieze);
	TempleSettings noRing = DyadicTemple(false);
	noRing.entablature.reset();
	EXPECT_EQ(refusal(noRing).rfind("Temple : 'ceilings' demande un entablement", 0), 0u) << refusal(noRing);
	PteronCeilingSettings bad = Ceilings();
	bad.beamLength = 1.75;
	EXPECT_EQ(refusal(DyadicTemple(true, bad)).rfind("Plafonds des pteras : 'ceilings.pteronEastWest.beamLength'", 0), 0u);
	// Dalles epaisses de 2 : dessus a 13,0625, au-dessus des pans a |X| = 10,25 ; la poche avant est refusee la
	// premiere.
	PteronCeilingSettings thick = Ceilings();
	thick.slabThickness = 2.0;
	EXPECT_EQ(refusal(DyadicTemple(true, thick)), "Temple : 'ceilings.pteronEastWest.slabThickness' met le dessus des dalles du "
	                                             "pteron avant hors du comble : au plus a sa base, ou au contact ou au-dessus "
	                                             "d'un pan (registre CE-55)");
	EXPECT_EQ(refusal(DyadicTemple(false, thick)), "");

	const BuiltTemple without = Build(DyadicTemple(true, std::nullopt));
	const BuiltTemple with = Build(DyadicTemple(true));
	ASSERT_TRUE(with.layout.pteronCeilings.has_value());
	EXPECT_FALSE(without.layout.pteronCeilings.has_value());
	std::size_t first = with.parts.size(), count = 0;
	for (std::size_t k = 0; k < with.parts.size(); ++k)
		if (IsPteronCeiling(with.parts[k].address.element))
		{
			first = std::min(first, k);
			++count;
		}
	EXPECT_EQ(count, 30u);
	EXPECT_EQ(first, with.parts.size() - 30);
	std::size_t roofWithout = 0, roofWith = 0;
	for (const TempleMeshPart &p : without.parts)
		roofWithout += p.address.element == TempleElement::Roof ? 1 : 0;
	for (const TempleMeshPart &p : with.parts)
		roofWith += p.address.element == TempleElement::Roof ? 1 : 0;
	EXPECT_EQ(roofWithout, 1u);
	EXPECT_EQ(roofWith, 5u);
	EXPECT_EQ(with.parts.size(), without.parts.size() + 30 + 4);
	const TempleMeshPart &beam = with.parts[with.parts.size() - 30];
	EXPECT_EQ(beam.address.element, TempleElement::CeilingBeam);
	EXPECT_EQ(beam.address.side, PeristyleSide::Front);
	EXPECT_EQ(beam.address.index, 0);
	EXPECT_EQ(with.parts[with.parts.size() - 30 + 3].address.element, TempleElement::CeilingBlock);
	EXPECT_EQ(with.parts.back().address.element, TempleElement::CeilingSlab);
	EXPECT_EQ(with.parts.back().address.side, PeristyleSide::Back);
	EXPECT_EQ(with.parts.back().address.index, 3);
	EXPECT_EQ(CountTempleMeshFaces(with.settings), with.mesh->GetNFaces());
	// Pied des poutres sur le dessus du thranos de la frise, au bit pres.
	EXPECT_EQ(with.layout.pteronCeilings->beamFoot, with.layout.cellaFrieze->top);
}

// K2 (plan 4, section 25.5) : dans le sous-assemblage anneau, comble, frise et plafonds, les seuls recouvrements
// touchant les plafonds sont les contacts C33 a C38 de la liste fermee ; comptes par contact, aretes et sommets non
// manifold classes un a un.
TEST(TEST_cgarchi_classical_peristyle_ceiling, the_only_overlaps_of_the_ceilings_are_their_listed_contacts)
{
	const BuiltTemple base = Build(DyadicTemple(true, std::nullopt));
	const ContactReport b = ClassifyContacts(SubAssemblyOf(base));
	const BuiltTemple with = Build(DyadicTemple(true));
	const ContactReport r = ClassifyContacts(SubAssemblyOf(with));
	EXPECT_EQ(r.outside, 0u);
	for (const char *name : {"C33", "C34", "C35", "C36", "C37", "C38"})
		EXPECT_GT(r.byContact.count(name) ? r.byContact.at(name) : 0u, 0u) << name;
	for (const auto &[name, count] : r.byContact)
		std::printf("contact %s : %zu recouvrements\n", name.c_str(), count);
	std::printf("reste : %zu recouvrements sans plafonds, %zu avec ; aretes non manifold %zu -> %zu, sommets %zu -> %zu ; "
	            "aretes de bord %zu -> %zu\n",
	            b.base, r.base, b.nonManifoldEdges, r.nonManifoldEdges, b.nonManifoldVertices, r.nonManifoldVertices,
	            b.boundaryEdges, r.boundaryEdges);
	EXPECT_EQ(r.boundaryEdges, 0u);
	std::vector<NonManifold> added, removed;
	std::set_difference(r.nonManifold.begin(), r.nonManifold.end(), b.nonManifold.begin(), b.nonManifold.end(),
	                    std::back_inserter(added));
	std::set_difference(b.nonManifold.begin(), b.nonManifold.end(), r.nonManifold.begin(), r.nonManifold.end(),
	                    std::back_inserter(removed));
	for (const auto &[what, list] : {std::pair<const char *, const std::vector<NonManifold> *> {"ajoute", &added},
	                                 std::pair<const char *, const std::vector<NonManifold> *> {"retire", &removed}})
		for (const NonManifold &n : *list)
		{
			std::printf("non manifold %s :", what);
			for (const auto &p : n.points)
				std::printf(" (%.6f, %.6f, %.6f)", p[0], p[1], p[2]);
			std::printf(" ; etiquettes");
			for (const int t : n.tags)
				std::printf(" %d", t);
			std::printf("\n");
		}

	// Non manifold des plafonds, classe un a un (D-P9-10). Aucun du temple sans plafonds ne disparait ; s'ajoutent :
	// - 24 aretes verticales, du pied au dessus des blocs, aux arrets des faces laterales des poutres contre les blocs
	//   (C35) : 3 poutres x 2 faces x 2 blocs (cote anneau a |Y| = R, cote porche au bout des poutres) x 2 pteras ;
	// - 2 aretes horizontales au bas des parois des poches, a |Y| = R sur la base du comble, de -ringX a +ringX,
	//   entre l'anneau et le comble en tranches ;
	// - 4 sommets aux coins du dessus des blocs cote anneau des travees de bout, (+-ringX, +-(R - blockWidth),
	//   dessus des blocs), ou la dalle de bout touche le bloc par une arete.
	// D'ou 58 + 24 + 2 = 84 aretes et 8 + 4 = 12 sommets.
	EXPECT_EQ(b.nonManifoldEdges, 58u);
	EXPECT_EQ(b.nonManifoldVertices, 8u);
	EXPECT_EQ(r.nonManifoldEdges, 84u);
	EXPECT_EQ(r.nonManifoldVertices, 12u);
	EXPECT_TRUE(removed.empty());
	const PteronCeilingsLayout &l = *with.layout.pteronCeilings;
	const float R = 26.25f, roofBase = 11.0f, end = static_cast<float>(26.25 - Ceilings().beamLength);
	const float foot = static_cast<float>(l.beamFoot), blockTop = static_cast<float>(l.blockTop);
	const float ringX = static_cast<float>(l.ringX), ringBlock = static_cast<float>(26.25 - Ceilings().blockWidth);
	std::set<float> beamFaces;
	for (const double axis : l.east.beamAxes)
		for (const double face : {axis - Ceilings().beamWidth / 2.0, axis + Ceilings().beamWidth / 2.0})
			beamFaces.insert(static_cast<float>(face));
	std::size_t beamBlock = 0, pocketFoot = 0, slabCorner = 0;
	for (const NonManifold &n : added)
	{
		const auto &p = n.points;
		if (p.size() == 2 && p[0][0] == p[1][0] && p[0][1] == p[1][1] && p[0][2] == foot && p[1][2] == blockTop &&
		    beamFaces.count(p[0][0]) && (std::abs(p[0][1]) == R || std::abs(p[0][1]) == end) &&
		    n.tags == std::set<int> {kBeam, kBlock})
			++beamBlock;
		else if (p.size() == 2 && p[0][0] == -ringX && p[1][0] == ringX && p[0][1] == p[1][1] && std::abs(p[0][1]) == R &&
		         p[0][2] == roofBase && p[1][2] == roofBase && n.tags == std::set<int> {kRing, kRoof})
			++pocketFoot;
		else if (p.size() == 1 && std::abs(p[0][0]) == ringX && std::abs(p[0][1]) == ringBlock && p[0][2] == blockTop &&
		         n.tags == std::set<int> {kBlock, kSlab})
			++slabCorner;
		else
			ADD_FAILURE() << "non manifold hors classement : " << p.size() << " point(s), " << p[0][0] << ", " << p[0][1]
			              << ", " << p[0][2];
	}
	EXPECT_EQ(beamBlock, 24u);
	EXPECT_EQ(pocketFoot, 2u);
	EXPECT_EQ(slabCorner, 4u);
}

// CG-21, PA-52 a PA-56 : disposition des flancs ; valeurs ecrites, exactes. Sans flancs, la disposition des pteras
// est et ouest est celle de P9b, au bit pres.
TEST(TEST_cgarchi_classical_peristyle_ceiling, the_flanks_run_between_the_ends_of_the_east_west_beams)
{
	const CellaFriezeLayout &frieze = Frieze();
	ASSERT_EQ(frieze.wallInner, 8.0);
	ASSERT_EQ(frieze.wallOuter, 9.25);
	EXPECT_FALSE(LayoutGreekPteronCeilings(Ceilings(), frieze, 10.25, 26.25).flanks.has_value());
	const PteronCeilingsLayout l = LayoutGreekPteronCeilings(WithFlanks(), frieze, 10.25, 26.25);
	ASSERT_TRUE(l.flanks.has_value());
	const PteronFlanksLayout &f = *l.flanks;
	EXPECT_EQ(f.y, (std::array<double, 2> {-24.0, 24.0}));
	EXPECT_EQ(f.y[0], l.east.beams[1]);
	EXPECT_EQ(f.y[1], l.west.beams[0]);
	EXPECT_EQ(f.slabCount, 8u);
	EXPECT_EQ(f.slabPitch, 6.0);
	EXPECT_EQ(f.blockFoot, 10.9375);
	EXPECT_EQ(f.blockTop, 11.0625);
	EXPECT_EQ(f.slabTop, 11.1875);
	EXPECT_EQ(f.slabTop, l.slabTop);
	EXPECT_EQ(f.cofferPitchX, 0.5);
	EXPECT_EQ(f.cofferFrame, 0.0625);
	EXPECT_EQ(f.left.side, PeristyleSide::Left);
	EXPECT_EQ(f.right.side, PeristyleSide::Right);
	EXPECT_EQ(f.left.block, (std::array<double, 2> {-9.25, -8.5}));
	EXPECT_EQ(f.right.block, (std::array<double, 2> {8.5, 9.25}));
	EXPECT_EQ(f.left.slab, (std::array<double, 2> {-10.25, -8.5}));
	EXPECT_EQ(f.right.slab, (std::array<double, 2> {8.5, 10.25}));
	EXPECT_EQ(f.left.span, (std::array<double, 2> {-10.25, -9.25}));
	EXPECT_EQ(f.right.span, (std::array<double, 2> {9.25, 10.25}));
	for (const PteronFlankLayout *side : {&f.left, &f.right})
	{
		EXPECT_EQ(side->pocket.x0, side->slab[0]);
		EXPECT_EQ(side->pocket.x1, side->slab[1]);
		EXPECT_EQ(side->pocket.y0, -24.0);
		EXPECT_EQ(side->pocket.y1, 24.0);
		EXPECT_EQ(side->pocket.zTop, 11.1875);
	}
	// Arrondi au plus proche : 48 / 6,9 = 6,96 -> 7 ; 48 / 7 = 6,857 -> 7 ; 48 / 7,5 = 6,4 -> 6.
	for (const auto &[pitch, count] : {std::pair<double, std::size_t> {6.9, 7u}, {7.0, 7u}, {7.5, 6u}})
	{
		PteronCeilingSettings s = WithFlanks();
		s.flanks->slabPitch = pitch;
		EXPECT_EQ(LayoutGreekPteronCeilings(s, frieze, 10.25, 26.25).flanks->slabCount, count) << pitch;
	}
}

// Pieces : les 30 des pteras est et ouest, inchangees, puis par flanc, gauche puis droite, le bloc (boite) et le
// solide (8 x 2 caissons, 1 104 sommets et 2 204 faces, predits par la replique de GridSolidMesh) ; fermes, une
// composante.
TEST(TEST_cgarchi_classical_peristyle_ceiling, the_flank_pieces_follow_the_east_west_pieces)
{
	const PteronCeilingSettings s = WithFlanks();
	const PteronCeilingsLayout l = LayoutGreekPteronCeilings(s, Frieze(), 10.25, 26.25);
	const std::vector<PteronCeilingPiece> pieces = BuildGreekPteronCeilingPieces(s, l);
	const std::vector<PteronCeilingPiece> eastWest =
		BuildGreekPteronCeilingPieces(Ceilings(), LayoutGreekPteronCeilings(Ceilings(), Frieze(), 10.25, 26.25));
	ASSERT_EQ(pieces.size(), 34u);
	ASSERT_EQ(eastWest.size(), 30u);
	for (std::size_t k = 0; k < 30; ++k)
	{
		EXPECT_EQ(pieces[k].mesh->GetVertices(), eastWest[k].mesh->GetVertices()) << k;
		EXPECT_EQ(pieces[k].mesh->GetNFaces(), eastWest[k].mesh->GetNFaces()) << k;
	}
	using E = PteronCeilingElement;
	for (std::size_t k = 30; k < 34; ++k)
	{
		SCOPED_TRACE(k);
		const PteronCeilingPiece &p = pieces[k];
		EXPECT_EQ(p.side, k < 32 ? PeristyleSide::Left : PeristyleSide::Right);
		EXPECT_EQ(p.element, k % 2 == 0 ? E::Block : E::Slab);
		EXPECT_EQ(p.index, 0);
		const Mesh &m = *p.mesh;
		EXPECT_EQ(m.GetNVertices(), p.element == E::Block ? 8u : 1104u);
		EXPECT_EQ(m.GetNFaces(), p.element == E::Block ? 12u : 2204u);
		MeshValidationOptions options;
		options.expectedComponents = 1;
		const MeshValidationReport v = ValidateMesh(m, options);
		for (std::size_t kind = 0; kind < kMeshDefectCount; ++kind)
			EXPECT_EQ(v.counts[kind], 0u) << MeshDefectName(static_cast<MeshDefect>(kind));
		EXPECT_TRUE(v.IsValid());
		EXPECT_GT(v.signedVolume, 0.0);
		float lo[3] = {INFINITY, INFINITY, INFINITY}, hi[3] = {-INFINITY, -INFINITY, -INFINITY};
		for (unsigned i = 0; i < m.GetNVertices(); ++i)
		{
			float q[3];
			m.GetVertex(i, q);
			for (int a = 0; a < 3; ++a)
			{
				lo[a] = std::min(lo[a], q[a]);
				hi[a] = std::max(hi[a], q[a]);
			}
		}
		const bool left = k < 32, block = p.element == E::Block;
		EXPECT_EQ(lo[0], left ? (block ? -9.25f : -10.25f) : 8.5f);
		EXPECT_EQ(hi[0], left ? -8.5f : (block ? 9.25f : 10.25f));
		EXPECT_EQ(lo[1], -24.0f);
		EXPECT_EQ(hi[1], 24.0f);
		EXPECT_EQ(lo[2], block ? 10.9375f : 11.0625f);
		EXPECT_EQ(hi[2], block ? 11.0625f : 11.1875f);
	}
	// Grille du solide droit : en X, bord interieur du bloc, deux caissons centres a 9,5 et 10 (ouverture 0,25, fond
	// 0,125), anneau ; en Y, les bouts et un caisson centre par dalle-poutre, a -21 + 6 k.
	std::set<float> xs, ys;
	const Mesh &solid = *pieces[33].mesh;
	for (unsigned i = 0; i < solid.GetNVertices(); ++i)
	{
		float q[3];
		solid.GetVertex(i, q);
		xs.insert(q[0]);
		ys.insert(q[1]);
	}
	EXPECT_EQ(xs, (std::set<float> {8.5f, 9.375f, 9.4375f, 9.5625f, 9.625f, 9.875f, 9.9375f, 10.0625f, 10.125f, 10.25f}));
	std::set<float> expectedY {-24.0f, 24.0f};
	for (int k = 0; k < 8; ++k)
		for (const float d : {-0.125f, -0.0625f, 0.0625f, 0.125f})
			expectedY.insert(-21.0f + 6.0f * static_cast<float>(k) + d);
	EXPECT_EQ(ys, expectedY);
}

// Refus des flancs, dans l'ordre documente, apres ceux des pteras est et ouest ; gardes strictes a egalite et a
// 2^-20, gardes larges a egalite (acceptee) et a 2^-20 au-dela (refusee).
TEST(TEST_cgarchi_classical_peristyle_ceiling, the_flank_layout_refuses_each_guard_by_name)
{
	EXPECT_EQ(RefusalOf(WithFlanks()), "");
	// Refus des pteras est et ouest d'abord.
	PteronCeilingSettings both = WithFlanks();
	both.beamLength = 1.75;
	both.flanks->cofferRows = 0;
	EXPECT_EQ(RefusalMisses(RefusalOf(both), "beamLength", "n'atteint pas le thranos"), "");
	// Nu exterieur des murs (9,25) a la face interieure de l'anneau : refus ; a 2^-20 au-dela, la regle se tait.
	EXPECT_EQ(RefusalOf(WithFlanks(), 9.25).rfind("Plafonds des pteras : murs lateraux de la frise vides ou hors de "
	                                             "l'anneau",
	                                             0),
	          0u);
	EXPECT_EQ(RefusalOf(WithFlanks(), 9.25 + kStep20).find("murs lateraux"), std::string::npos);
	// A 2^-30 au-dela, distincts en double, confondus en float : refus.
	EXPECT_EQ(RefusalOf(WithFlanks(), 9.25 + std::ldexp(1.0, -30)).rfind("Plafonds des pteras : murs lateraux", 0), 0u);
	CellaFriezeLayout noWalls = Frieze();
	noWalls.wallInner = noWalls.wallOuter;
	EXPECT_EQ(ThrownBy([&] { LayoutGreekPteronCeilings(WithFlanks(), noWalls, 10.25, 26.25); })
	              .rfind("Plafonds des pteras : murs lateraux de la frise vides", 0),
	          0u);

	const double kStep22 = std::ldexp(1.0, -22);
	ExpectFlankGuards({
		{"rangs nuls", "cofferRows", "compte moins de un caisson", [](PteronCeilingSettings &s) { s.flanks->cofferRows = 0; },
		 [](PteronCeilingSettings &s) { s.flanks->cofferRows = 1; }},
		{"rangs", "cofferRows", "compte plus de 64 caissons", [](PteronCeilingSettings &s) { s.flanks->cofferRows = 65; },
		 [](PteronCeilingSettings &s) { s.flanks->cofferRows = 64; }},
		{"longueur NaN", "slabPitch", "n'est pas une longueur finie",
		 [](PteronCeilingSettings &s) { s.flanks->slabPitch = std::numeric_limits<double>::quiet_NaN(); }, {}},
		{"longueur nulle", "cofferDepth", "n'est pas une longueur finie",
		 [](PteronCeilingSettings &s) { s.flanks->cofferDepth = 0.0; }, {}},
		{"longueur hors plage", "blockHeight", "hors de la plage",
		 [](PteronCeilingSettings &s) { s.flanks->blockHeight = 1e-39; }, {}},
		{"bloc plus large que le mur", "blockWidth", "deborde de son nu interieur",
		 [](PteronCeilingSettings &s) { s.flanks->blockWidth = 1.25 + kStep20; },
		 [](PteronCeilingSettings &s) { s.flanks->blockWidth = 1.25; }},
		{"bloc mince en float", "blockWidth", "confond les deux faces du bloc",
		 [=](PteronCeilingSettings &s) { s.flanks->blockWidth = kStep22; },
		 [](PteronCeilingSettings &s) { s.flanks->blockWidth = kStep20; }},
		{"bloc plat en float", "blockHeight", "confond le pied et le dessus du bloc",
		 [=](PteronCeilingSettings &s) { s.flanks->blockHeight = kStep22; },
		 [](PteronCeilingSettings &s) { s.flanks->blockHeight = kStep20; }},
		{"aucune dalle-poutre", "slabPitch", "aucune dalle-poutre",
		 [](PteronCeilingSettings &s) { s.flanks->slabPitch = 96.0 + kStep20; },
		 [](PteronCeilingSettings &s) { s.flanks->slabPitch = 96.0; }},
		{"trop de dalles-poutres", "slabPitch", "donne plus de 256 dalles-poutres",
		 [](PteronCeilingSettings &s) { s.flanks->slabPitch = 48.0 / 256.75; },
		 [](PteronCeilingSettings &s) { s.flanks->slabPitch = 48.0 / 256.25; }},
		{"sans cadre", "cofferFloor", "pas de cadre", [](PteronCeilingSettings &s) { s.flanks->cofferFloor = 0.25; },
		 [](PteronCeilingSettings &s) { s.flanks->cofferFloor = 0.25 - kStep20; }},
		{"profondeur", "cofferDepth", "atteint l'epaisseur des dalles-poutres",
		 [](PteronCeilingSettings &s) { s.flanks->cofferDepth = 0.125; },
		 [](PteronCeilingSettings &s) { s.flanks->cofferDepth = 0.125 - kStep20; }},
		{"plein en travers", "cofferRows", "ne laisse pas de plein entre deux caissons sur la portee libre",
		 [](PteronCeilingSettings &s) { s.flanks->cofferRows = 4; }, [](PteronCeilingSettings &s) { s.flanks->cofferRows = 3; }},
		{"plein en long", "slabPitch", "ne laisse pas de plein entre les caissons de deux dalles-poutres",
		 [](PteronCeilingSettings &s) { s.flanks->slabPitch = 0.25; },
		 [](PteronCeilingSettings &s) { s.flanks->slabPitch = 0.25 + std::ldexp(1.0, -10); }},
	});
	// Bloc d'une largeur de 2^-20 et d'une hauteur de 2^-20 : admis jusqu'aux pieces.
	PteronCeilingSettings thin = WithFlanks();
	thin.flanks->blockWidth = kStep20;
	thin.flanks->blockHeight = kStep20;
	EXPECT_EQ(RefusalOf(thin), "");
	// Ouverture de 0,5 - 2^-30 au pas de 0,5 : le plein entre deux caissons et la marge s'ecrasent en float.
	PteronCeilingSettings crushed = WithFlanks();
	crushed.flanks->cofferOpening = 0.5 - std::ldexp(1.0, -30);
	EXPECT_EQ(RefusalMisses(RefusalOf(crushed), "cofferOpening", "confond deux lignes de la grille des caissons",
	                        "pteronFlanks"),
	          "");
	// Fond de 2^-40 sous une ouverture de 0,25 : le cadre et le fond se confondent en float.
	PteronCeilingSettings flat = WithFlanks();
	flat.flanks->cofferFloor = std::ldexp(1.0, -40);
	EXPECT_EQ(RefusalMisses(RefusalOf(flat), "cofferFloor", "confond deux lignes de la grille des caissons", "pteronFlanks"),
	          "");
}

// Temple (CE-55) : poche de chaque flanc sous les pans, refus nomme ; pieces des flancs apres celles des pteras est et
// ouest ; poches des flancs sans borne Y nouvelle : comble en 5 tranches.
TEST(TEST_cgarchi_classical_peristyle_ceiling, the_temple_builds_the_flanks_last_in_their_roof_pockets)
{
	const auto refusal = [](const TempleSettings &t) { return ThrownBy([&] { LayoutTemple(t); }); };
	// Solide epais de 1 : dessus a 12,0625, au-dessus du pan a |X| = 10,25 (11,75) ; le flanc gauche est refuse le
	// premier, les poches des pteras est et ouest passent.
	PteronCeilingSettings thick = WithFlanks();
	thick.flanks->slabThickness = 1.0;
	EXPECT_EQ(refusal(DyadicTemple(true, thick)), "Temple : 'ceilings.pteronFlanks.slabThickness' met le dessus des "
	                                             "dalles-poutres du flanc gauche hors du comble : au plus a sa base, ou au "
	                                             "contact ou au-dessus d'un pan (registre CE-55)");
	EXPECT_EQ(refusal(DyadicTemple(false, thick)), "");

	const BuiltTemple eastWest = Build(DyadicTemple(true));
	const BuiltTemple with = Build(DyadicTemple(true, WithFlanks()));
	ASSERT_TRUE(with.layout.pteronCeilings->flanks.has_value());
	EXPECT_EQ(with.parts.size(), eastWest.parts.size() + 4);
	std::size_t first = with.parts.size(), count = 0, roofs = 0;
	for (std::size_t k = 0; k < with.parts.size(); ++k)
	{
		if (IsPteronCeiling(with.parts[k].address.element))
		{
			first = std::min(first, k);
			++count;
		}
		roofs += with.parts[k].address.element == TempleElement::Roof ? 1 : 0;
	}
	EXPECT_EQ(count, 34u);
	EXPECT_EQ(first, with.parts.size() - 34);
	EXPECT_EQ(roofs, 5u);
	const std::size_t n = with.parts.size();
	for (std::size_t k = 0; k < 4; ++k)
	{
		const TempleAddress &a = with.parts[n - 4 + k].address;
		EXPECT_EQ(a.element, k % 2 == 0 ? TempleElement::CeilingBlock : TempleElement::CeilingSlab) << k;
		EXPECT_EQ(a.side, k < 2 ? PeristyleSide::Left : PeristyleSide::Right) << k;
		EXPECT_EQ(a.index, 0) << k;
	}
	EXPECT_EQ(CountTempleMeshFaces(with.settings), with.mesh->GetNFaces());
	EXPECT_EQ(with.layout.pteronCeilings->flanks->blockFoot, with.layout.cellaFrieze->top);
}

// K2 (plan 4, sections 25.5 et 25.18) : avec les flancs, les seuls recouvrements touchant les plafonds sont ceux de la
// liste fermee, C33 a C41 ; comptes par contact ; non manifold ajoute aux pteras est et ouest, classe un a un.
TEST(TEST_cgarchi_classical_peristyle_ceiling, the_only_overlaps_of_the_flanks_are_their_listed_contacts)
{
	const BuiltTemple base = Build(DyadicTemple(true));
	const ContactReport b = ClassifyContacts(SubAssemblyOf(base));
	const BuiltTemple with = Build(DyadicTemple(true, WithFlanks()));
	const ContactReport r = ClassifyContacts(SubAssemblyOf(with));
	EXPECT_EQ(r.outside, 0u);
	for (const char *name : {"C37", "C38", "C39", "C40", "C41"})
		EXPECT_GT(r.byContact.count(name) ? r.byContact.at(name) : 0u, 0u) << name;
	for (const auto &[name, count] : r.byContact)
		std::printf("contact %s : %zu recouvrements (%zu sans les flancs)\n", name.c_str(), count,
		            b.byContact.count(name) ? b.byContact.at(name) : 0u);
	std::printf("reste : %zu -> %zu recouvrements ; aretes non manifold %zu -> %zu, sommets %zu -> %zu ; aretes de bord "
	            "%zu -> %zu\n",
	            b.base, r.base, b.nonManifoldEdges, r.nonManifoldEdges, b.nonManifoldVertices, r.nonManifoldVertices,
	            b.boundaryEdges, r.boundaryEdges);
	EXPECT_EQ(r.boundaryEdges, 0u);
	std::vector<NonManifold> added, removed;
	std::set_difference(r.nonManifold.begin(), r.nonManifold.end(), b.nonManifold.begin(), b.nonManifold.end(),
	                    std::back_inserter(added));
	std::set_difference(b.nonManifold.begin(), b.nonManifold.end(), r.nonManifold.begin(), r.nonManifold.end(),
	                    std::back_inserter(removed));
	for (const auto &[what, list] : {std::pair<const char *, const std::vector<NonManifold> *> {"ajoute", &added},
	                                 std::pair<const char *, const std::vector<NonManifold> *> {"retire", &removed}})
		for (const NonManifold &n : *list)
		{
			std::printf("non manifold %s :", what);
			for (const auto &p : n.points)
				std::printf(" (%.6f, %.6f, %.6f)", p[0], p[1], p[2]);
			std::printf(" ; etiquettes");
			for (const int t : n.tags)
				std::printf(" %d", t);
			std::printf("\n");
		}
	// Non manifold des flancs, classe un a un. Aucun de P9b ne disparait ; aucune arete ne s'ajoute (les bords des
	// pieces au contact ne portent pas les memes sommets : les lignes de la grille du solide coupent ses aretes) ;
	// s'ajoutent 16 sommets, aux bouts du flanc (|Y| = 24) :
	// - 4 a (+-ringX, +-24, dessus des blocs), ou le dessous du solide touche par une arete le dessus du bloc E-O cote
	//   porche de la travee de bout (ouverture d'angle, D-P9-9) ;
	// - 4 a (+-8,5, +-24, dessus des blocs), coins communs du bloc du flanc et du dessous du solide (C40) ;
	// - 8 a (+-8,5 et +-ringX, +-24, dessus du solide), coins communs du solide et du plafond de sa poche (C37).
	// D'ou 84 aretes et 12 + 16 = 28 sommets.
	EXPECT_EQ(b.nonManifoldEdges, 84u);
	EXPECT_EQ(b.nonManifoldVertices, 12u);
	EXPECT_EQ(r.nonManifoldEdges, 84u);
	EXPECT_EQ(r.nonManifoldVertices, 28u);
	EXPECT_TRUE(removed.empty());
	std::size_t eastWestBlock = 0, flankBlock = 0, pocketCeiling = 0;
	for (const NonManifold &n : added)
	{
		const auto &p = n.points;
		const bool end = p.size() == 1 && std::abs(p[0][1]) == 24.0f;
		const float x = end ? std::abs(p[0][0]) : -1.0f, z = end ? p[0][2] : -1.0f;
		if (end && x == 10.25f && z == 11.0625f && n.tags == std::set<int> {kBlock, kFlankSlab})
			++eastWestBlock;
		else if (end && x == 8.5f && z == 11.0625f && n.tags == std::set<int> {kFlankBlock, kFlankSlab})
			++flankBlock;
		else if (end && (x == 8.5f || x == 10.25f) && z == 11.1875f && n.tags == std::set<int> {kRoof, kFlankSlab})
			++pocketCeiling;
		else
			ADD_FAILURE() << "non manifold hors classement : " << p.size() << " point(s), " << p[0][0] << ", " << p[0][1]
			              << ", " << p[0][2];
	}
	EXPECT_EQ(eastWestBlock, 4u);
	EXPECT_EQ(flankBlock, 4u);
	EXPECT_EQ(pocketCeiling, 8u);
	// C41 : le bloc du flanc contre le bout du bloc E-O de la travee de bout, seul ici (la poutre E-O extreme, de |X|
	// 3,75 a 4,25, n'atteint pas le bloc du flanc). Poutre sous le bloc :
	// the_extreme_east_west_beam_runs_under_the_flank_block ; au Parthenon :
	// the_parthenon_ceilings_rest_on_the_frieze_under_the_roof_pans.
	EXPECT_EQ(r.byContact.at("C41"), 16u);
}

namespace
{

// Angle a la maniere du Parthenon : 7 poutres par pteron au pas de 2,875, larges de 1 ; la poutre extreme, de |X| 8,125
// a 9,125, passe sous le bloc du flanc (8,5 a 9,25) sans atteindre l'anneau (10,25), et le bloc E-O de la travee de
// bout (9,125 a 10,25) chevauche le bloc du flanc sur 0,125 (Parthenon : 0,8749 et 0,0311).
PteronCeilingSettings CornerCeilings ()
{
	PteronCeilingSettings s = WithFlanks();
	s.eastBeamCount = 7;
	s.westBeamCount = 7;
	s.beamSpacing = 2.875;
	s.beamWidth = 1.0;
	s.slabLength = 2.375;
	s.cofferMargin = 0.75;
	return s;
}

} // namespace

// C41, CG-21 : a l'angle, le bloc du flanc contre les bouts de la poutre E-O extreme et du bloc E-O de la travee de bout,
// par des faces verticales (axe Y) ; comptes par paire d'etiquettes. Non manifold classe un a un : celui du temple sans
// flancs, plus les 16 sommets des bouts des flancs ; rien d'ajoute au coin de la poutre extreme (|X| 9,125, |Y| 24) :
// l'arete basse du solide y est colineaire a l'arete haute de la poutre, sans sommet commun.
TEST(TEST_cgarchi_classical_peristyle_ceiling, the_extreme_east_west_beam_runs_under_the_flank_block)
{
	PteronCeilingSettings eastWest = CornerCeilings();
	eastWest.flanks.reset();
	const BuiltTemple base = Build(DyadicTemple(true, eastWest));
	const ContactReport b = ClassifyContacts(SubAssemblyOf(base));
	const BuiltTemple with = Build(DyadicTemple(true, CornerCeilings()));
	const ContactReport r = ClassifyContacts(SubAssemblyOf(with));

	const PteronCeilingsLayout &l = *with.layout.pteronCeilings;
	ASSERT_EQ(l.east.beamAxes.size(), 7u);
	EXPECT_EQ(l.east.beamAxes.back(), 8.625);
	EXPECT_EQ(l.west.beamAxes.front(), -8.625);
	ASSERT_TRUE(l.flanks.has_value());
	EXPECT_EQ(l.flanks->right.block, (std::array<double, 2> {8.5, 9.25}));
	EXPECT_EQ(l.ringX, 10.25);
	EXPECT_EQ(l.flanks->blockTop, l.beamTop);

	EXPECT_EQ(r.outside, 0u);
	EXPECT_EQ(r.base, b.base);
	EXPECT_EQ(r.boundaryEdges, 0u);
	const auto count = [&r](int x, int y, int axis) {
		const auto it = r.byKey.find(ContactKey {x, y, axis});
		return it == r.byKey.end() ? std::size_t {0} : it->second;
	};
	EXPECT_EQ(count(kBeam, kFlankBlock, 1), 16u);
	EXPECT_EQ(count(kBlock, kFlankBlock, 1), 16u);
	EXPECT_EQ(r.byContact.at("C41"), 32u);
	EXPECT_EQ(r.byContact.at("C39"), 36u);
	EXPECT_EQ(r.byContact.at("C40"), 264u);
	EXPECT_EQ(b.byContact.count("C41"), 0u);

	EXPECT_EQ(b.nonManifoldEdges, 116u);
	EXPECT_EQ(b.nonManifoldVertices, 16u);
	EXPECT_EQ(r.nonManifoldEdges, 116u);
	EXPECT_EQ(r.nonManifoldVertices, 32u);
	std::vector<NonManifold> added, removed;
	std::set_difference(r.nonManifold.begin(), r.nonManifold.end(), b.nonManifold.begin(), b.nonManifold.end(),
	                    std::back_inserter(added));
	std::set_difference(b.nonManifold.begin(), b.nonManifold.end(), r.nonManifold.begin(), r.nonManifold.end(),
	                    std::back_inserter(removed));
	EXPECT_TRUE(removed.empty());
	std::size_t eastWestBlock = 0, flankBlock = 0, pocketCeiling = 0;
	for (const NonManifold &n : added)
	{
		const auto &p = n.points;
		const bool end = p.size() == 1 && std::abs(p[0][1]) == 24.0f;
		const float x = end ? std::abs(p[0][0]) : -1.0f, z = end ? p[0][2] : -1.0f;
		if (end && x == 10.25f && z == 11.0625f && n.tags == std::set<int> {kBlock, kFlankSlab})
			++eastWestBlock;
		else if (end && x == 8.5f && z == 11.0625f && n.tags == std::set<int> {kFlankBlock, kFlankSlab})
			++flankBlock;
		else if (end && (x == 8.5f || x == 10.25f) && z == 11.1875f && n.tags == std::set<int> {kRoof, kFlankSlab})
			++pocketCeiling;
		else
			ADD_FAILURE() << "non manifold hors classement : " << p.size() << " point(s), " << p[0][0] << ", " << p[0][1]
			              << ", " << p[0][2];
	}
	EXPECT_EQ(eastWestBlock, 4u);
	EXPECT_EQ(flankBlock, 4u);
	EXPECT_EQ(pocketCeiling, 8u);
	// Au coin de la poutre extreme, seules les 4 aretes verticales poutre / bloc E-O du temple sans flancs (C35), du pied
	// au dessus des poutres ; les flancs n'y ajoutent rien.
	std::size_t atBeamCorner = 0;
	for (const NonManifold &n : r.nonManifold)
	{
		bool corner = false;
		for (const auto &p : n.points)
			corner = corner || (std::abs(p[0]) == 9.125f && std::abs(p[1]) == 24.0f);
		if (!corner)
			continue;
		++atBeamCorner;
		EXPECT_EQ(n.tags, (std::set<int> {kBeam, kBlock}));
		ASSERT_EQ(n.points.size(), 2u);
		EXPECT_EQ(n.points[0][2], 10.9375f);
		EXPECT_EQ(n.points[1][2], 11.0625f);
		EXPECT_EQ(b.nonManifold.count(n), 1u);
	}
	EXPECT_EQ(atBeamCorner, 4u);
}

namespace
{

void ExpectPorchGuards (const std::vector<Guard> &guards)
{
	ExpectGuards(guards, WithPorches(), "porches");
}

std::array<float, 6> BoundsOf (const Mesh &m)
{
	std::array<float, 6> b {INFINITY, INFINITY, INFINITY, -INFINITY, -INFINITY, -INFINITY};
	for (unsigned i = 0; i < m.GetNVertices(); ++i)
	{
		float q[3];
		m.GetVertex(i, q);
		for (int a = 0; a < 3; ++a)
		{
			b[a] = std::min(b[a], q[a]);
			b[3 + a] = std::max(b[3 + a], q[a]);
		}
	}
	return b;
}

void PrintNonManifold (const std::vector<NonManifold> &list, const char *what)
{
	for (const NonManifold &n : list)
	{
		std::printf("non manifold %s :", what);
		for (const auto &p : n.points)
			std::printf(" (%.6f, %.6f, %.6f)", p[0], p[1], p[2]);
		std::printf(" ; etiquettes");
		for (const int t : n.tags)
			std::printf(" %d", t);
		std::printf("\n");
	}
}

} // namespace

// CG-22, PA-57 a PA-60 : disposition des porches ; valeurs ecrites, exactes. Poutres des bouts des poutres E-O (|Y| =
// 24) au milieu du mur transversal ; dalles du nu du mur au thranos ; poche contigue a celle du pteron.
TEST(TEST_cgarchi_classical_peristyle_ceiling, the_porch_ceilings_span_from_the_east_west_beam_ends_to_the_cross_walls)
{
	const CellaFriezeLayout &frieze = Frieze();
	ASSERT_EQ(frieze.returnInner, 7.75);
	ASSERT_EQ(frieze.returnOuter, 9.375);
	ASSERT_EQ(frieze.crossWalls.size(), 3u);
	ASSERT_EQ(frieze.crossWalls.front().front, -21.0);
	ASSERT_EQ(frieze.crossWalls.front().back, -19.0);
	ASSERT_EQ(frieze.crossWalls.back().front, 18.5);
	ASSERT_EQ(frieze.crossWalls.back().back, 20.5);
	EXPECT_FALSE(LayoutGreekPteronCeilings(WithFlanks(), frieze, 10.25, 26.25).porches.has_value());
	const PteronCeilingsLayout l = LayoutGreekPteronCeilings(WithPorches(), frieze, 10.25, 26.25);
	ASSERT_TRUE(l.porches.has_value());
	const PorchCeilingsLayout &p = *l.porches;
	EXPECT_EQ(p.beamAxes, (std::vector<double> {-3.75, 0.0, 3.75}));
	EXPECT_EQ(p.leftHalfBeam, (std::array<double, 2> {-8.25, -7.25}));
	EXPECT_EQ(p.rightHalfBeam, (std::array<double, 2> {7.25, 8.25}));
	EXPECT_EQ(p.slabs,
	          (std::vector<std::array<double, 2>> {{-7.625, -3.875}, {-3.625, -0.125}, {0.125, 3.625}, {3.875, 7.625}}));
	EXPECT_EQ(p.beamFoot, 10.9375);
	EXPECT_EQ(p.beamTop, 10.96875);
	EXPECT_EQ(p.slabTop, 11.09375);
	EXPECT_EQ(p.cofferFrame, 0.0625);
	EXPECT_EQ(p.front.side, PeristyleSide::Front);
	EXPECT_EQ(p.back.side, PeristyleSide::Back);
	EXPECT_EQ(p.front.beams, (std::array<double, 2> {-24.0, -20.0}));
	EXPECT_EQ(p.back.beams, (std::array<double, 2> {19.5, 24.0}));
	EXPECT_EQ(p.front.beams[0], l.east.beams[1]);
	EXPECT_EQ(p.back.beams[1], l.west.beams[0]);
	EXPECT_EQ(p.front.slabY, (std::array<double, 2> {-23.75, -21.0}));
	EXPECT_EQ(p.back.slabY, (std::array<double, 2> {20.5, 23.5}));
	EXPECT_EQ(p.front.cofferPitchY, 1.375);
	EXPECT_EQ(p.back.cofferPitchY, 1.5);
	for (const PorchCeilingLayout *porch : {&p.front, &p.back})
	{
		const bool front = porch == &p.front;
		EXPECT_EQ(porch->pocket.x0, -7.625);
		EXPECT_EQ(porch->pocket.x1, 7.625);
		EXPECT_EQ(porch->pocket.y0, front ? -24.0 : 20.5);
		EXPECT_EQ(porch->pocket.y1, front ? -21.0 : 24.0);
		EXPECT_EQ(porch->pocket.zTop, 11.09375);
	}
	// Contigues aux poches des pteras est et ouest par une face (|Y| = 24) ; plafonds distincts en float.
	EXPECT_EQ(p.front.pocket.y0, l.east.pocket.y1);
	EXPECT_EQ(p.back.pocket.y1, l.west.pocket.y0);
	EXPECT_LT(static_cast<float>(p.slabTop), static_cast<float>(l.slabTop));
	// Sans flancs, la meme disposition.
	PteronCeilingSettings alone = Ceilings();
	alone.porches = DyadicPorches();
	const PteronCeilingsLayout a = LayoutGreekPteronCeilings(alone, frieze, 10.25, 26.25);
	EXPECT_EQ(a.porches->slabs, p.slabs);
	EXPECT_EQ(a.porches->front.beams, p.front.beams);
}

// Pieces : les 34 des pteras et des flancs, inchangees, puis par porche, avant puis arriere, 3 poutres, 2 demi-poutres
// (boites) et 4 dalles de 2 x 2 caissons (336 sommets et 668 faces, replique de GridSolidMesh) ; fermees, une
// composante.
TEST(TEST_cgarchi_classical_peristyle_ceiling, the_porch_pieces_follow_the_flank_pieces)
{
	const PteronCeilingSettings s = WithPorches();
	const std::vector<PteronCeilingPiece> pieces = BuildGreekPteronCeilingPieces(s, LayoutGreekPteronCeilings(s, Frieze(), 10.25, 26.25));
	const std::vector<PteronCeilingPiece> flanks =
		BuildGreekPteronCeilingPieces(WithFlanks(), LayoutGreekPteronCeilings(WithFlanks(), Frieze(), 10.25, 26.25));
	ASSERT_EQ(pieces.size(), 52u);
	ASSERT_EQ(flanks.size(), 34u);
	for (std::size_t k = 0; k < 34; ++k)
	{
		EXPECT_EQ(pieces[k].mesh->GetVertices(), flanks[k].mesh->GetVertices()) << k;
		EXPECT_EQ(pieces[k].mesh->GetNFaces(), flanks[k].mesh->GetNFaces()) << k;
	}
	using E = PteronCeilingElement;
	for (std::size_t k = 34; k < 52; ++k)
	{
		SCOPED_TRACE(k);
		const std::size_t local = (k - 34) % 9;
		const PteronCeilingPiece &p = pieces[k];
		EXPECT_EQ(p.side, k < 43 ? PeristyleSide::Front : PeristyleSide::Back);
		EXPECT_EQ(p.element, local < 3 ? E::PorchBeam : local < 5 ? E::PorchHalfBeam : E::PorchSlab);
		EXPECT_EQ(p.index, static_cast<int>(local < 3 ? local : local < 5 ? local - 3 : local - 5));
		const Mesh &m = *p.mesh;
		EXPECT_EQ(m.GetNVertices(), p.element == E::PorchSlab ? 336u : 8u);
		EXPECT_EQ(m.GetNFaces(), p.element == E::PorchSlab ? 668u : 12u);
		MeshValidationOptions options;
		options.expectedComponents = 1;
		const MeshValidationReport v = ValidateMesh(m, options);
		for (std::size_t kind = 0; kind < kMeshDefectCount; ++kind)
			EXPECT_EQ(v.counts[kind], 0u) << MeshDefectName(static_cast<MeshDefect>(kind));
		EXPECT_TRUE(v.IsValid());
		EXPECT_GT(v.signedVolume, 0.0);
	}
	// Poutre 0 de l'avant, demi-poutre droite de l'arriere, dalle 3 de l'arriere.
	EXPECT_EQ(BoundsOf(*pieces[34].mesh), (std::array<float, 6> {-4.0f, -24.0f, 10.9375f, -3.5f, -20.0f, 10.96875f}));
	EXPECT_EQ(BoundsOf(*pieces[43 + 4].mesh), (std::array<float, 6> {7.25f, 19.5f, 10.9375f, 8.25f, 24.0f, 10.96875f}));
	EXPECT_EQ(BoundsOf(*pieces[51].mesh), (std::array<float, 6> {3.875f, 20.5f, 10.96875f, 7.625f, 23.5f, 11.09375f}));
	// Grille de la dalle 3 de l'arriere : caissons centres a 4,8125 et 6,6875 en X (pas 1,875), a 21,25 et 22,75 en Y
	// (pas 1,5) ; ouverture 0,25, fond 0,125.
	std::set<float> xs, ys;
	const Mesh &slab = *pieces[51].mesh;
	for (unsigned i = 0; i < slab.GetNVertices(); ++i)
	{
		float q[3];
		slab.GetVertex(i, q);
		xs.insert(q[0]);
		ys.insert(q[1]);
	}
	EXPECT_EQ(xs, (std::set<float> {3.875f, 4.6875f, 4.75f, 4.875f, 4.9375f, 6.5625f, 6.625f, 6.75f, 6.8125f, 7.625f}));
	EXPECT_EQ(ys, (std::set<float> {20.5f, 21.125f, 21.1875f, 21.3125f, 21.375f, 22.625f, 22.6875f, 22.8125f, 22.875f,
	                                23.5f}));
}

// Refus des porches, dans l'ordre documente, apres ceux des pteras est et ouest et des flancs ; gardes strictes a
// egalite et a 2^-20 (ou au float voisin), gardes larges a egalite (acceptee) et au-dela (refusee).
TEST(TEST_cgarchi_classical_peristyle_ceiling, the_porch_layout_refuses_each_guard_by_name)
{
	EXPECT_EQ(RefusalOf(WithPorches()), "");
	PteronCeilingSettings both = WithPorches();
	both.flanks->cofferRows = 0;
	both.porches->beamCount = 0;
	EXPECT_EQ(RefusalMisses(RefusalOf(both), "cofferRows", "compte moins de un caisson", "pteronFlanks"), "");
	const auto frameRefusal = [](const CellaFriezeLayout &f) {
		return ThrownBy([&] { LayoutGreekPteronCeilings(WithPorches(), f, 10.25, 26.25); });
	};
	const char *frame = "Plafonds des pteras : retours ou murs transversaux de la frise vides ou hors des porches";
	CellaFriezeLayout one = Frieze();
	one.crossWalls.resize(1);
	EXPECT_EQ(frameRefusal(one).rfind(frame, 0), 0u) << frameRefusal(one);
	CellaFriezeLayout noReturns = Frieze();
	noReturns.returnInner = noReturns.returnOuter;
	EXPECT_EQ(frameRefusal(noReturns).rfind(frame, 0), 0u);
	// Premier mur au thranos avant (-23,75) : refus ; a 2^-20 en deca, la regle se tait.
	CellaFriezeLayout far = Frieze();
	far.crossWalls.front().front = -23.75;
	EXPECT_EQ(frameRefusal(far).rfind(frame, 0), 0u);
	far.crossWalls.front().front = -23.75 + kStep20;
	EXPECT_EQ(frameRefusal(far).find("murs transversaux"), std::string::npos);
	CellaFriezeLayout farBack = Frieze();
	farBack.crossWalls.back().back = 23.5;
	EXPECT_EQ(frameRefusal(farBack).rfind(frame, 0), 0u);
	CellaFriezeLayout crossing = Frieze();
	crossing.crossWalls.front().back = 0.0;
	EXPECT_EQ(frameRefusal(crossing).rfind(frame, 0), 0u);

	const double kStep21 = std::ldexp(1.0, -21), kStep22 = std::ldexp(1.0, -22), kStep23 = std::ldexp(1.0, -23),
	             kStep24 = std::ldexp(1.0, -24);
	using S = PteronCeilingSettings;
	ExpectPorchGuards({
		{"poutres nulles", "beamCount", "compte moins de une poutre", [](S &s) { s.porches->beamCount = 0; },
		 [](S &s) { s.porches->beamCount = 1; }},
		{"poutres", "beamCount", "compte plus de 64 poutres", [](S &s) { s.porches->beamCount = 65; },
		 [](S &s) { s.porches->beamCount = 64; }},
		{"rangs nuls", "cofferRows", "compte moins de un caisson", [](S &s) { s.porches->cofferRows = 0; },
		 [](S &s) { s.porches->cofferRows = 1; }},
		{"colonnes nulles", "cofferColumns", "compte moins de un caisson", [](S &s) { s.porches->cofferColumns = 0; },
		 [](S &s) { s.porches->cofferColumns = 1; }},
		{"colonnes", "cofferColumns", "compte plus de 64 caissons", [](S &s) { s.porches->cofferColumns = 65; },
		 [](S &s) { s.porches->cofferColumns = 64; }},
		{"rangs", "cofferRows", "compte plus de 64 caissons", [](S &s) { s.porches->cofferRows = 65; },
		 [](S &s) { s.porches->cofferRows = 64; }},
		{"longueur NaN", "beamSpacing", "n'est pas une longueur finie",
		 [](S &s) { s.porches->beamSpacing = std::numeric_limits<double>::quiet_NaN(); }, {}},
		{"longueur nulle", "slabRib", "n'est pas une longueur finie", [](S &s) { s.porches->slabRib = 0.0; }, {}},
		{"longueur hors plage", "halfBeamOverhang", "hors de la plage",
		 [](S &s) { s.porches->halfBeamOverhang = 1e-39; }, {}},
		{"appui au-dela du mur", "wallBearing", "n'est pas un rapport fini >= 1",
		 [](S &s) { s.porches->wallBearing = 1.0 - kStep20; }, [](S &s) { s.porches->wallBearing = 1.0; }},
		{"appui NaN", "wallBearing", "n'est pas un rapport fini >= 1",
		 [](S &s) { s.porches->wallBearing = std::numeric_limits<double>::quiet_NaN(); }, {}},
		{"appui infini", "wallBearing", "n'est pas un rapport fini >= 1",
		 [](S &s) { s.porches->wallBearing = std::numeric_limits<double>::infinity(); }, {}},
		{"poutres jointives", "beamSpacing", "ne depasse pas la largeur des poutres",
		 [](S &s) { s.porches->beamWidth = 3.75; }, [](S &s) { s.porches->beamWidth = 3.75 - kStep20; }},
		{"demi-poutre sans appui", "halfBeamOverhang", "aucun appui sur les retours",
		 [](S &s) { s.porches->halfBeamOverhang = 1.0; }, [](S &s) { s.porches->halfBeamOverhang = 1.0 - kStep20; }},
		// Face exterieure de la demi-poutre a 7,75 + 2^-30 : sur la face interieure des retours en float.
		{"demi-poutre sans appui en float", "halfBeamOverhang", "aucun appui sur les retours",
		 [](S &s) { s.porches->halfBeamOverhang = 1.0 - std::ldexp(1.0, -30); }, {}},
		// Demi-poutre de 2^-23 en saillie de 2^-24 : ses faces, et sa face exterieure et celle des retours, se
		// confondent en float ; refus de l'appui. A 2^-20 en saillie de 2^-21, admise.
		{"demi-poutre mince en float", "halfBeamOverhang", "aucun appui sur les retours",
		 [=](S &s) {
			 s.porches->halfBeamOverhang = kStep24;
			 s.porches->halfBeamWidth = kStep23;
		 },
		 [=](S &s) {
			 s.porches->halfBeamOverhang = kStep21;
			 s.porches->halfBeamWidth = kStep20;
		 }},
		{"demi-poutre hors du retour", "halfBeamWidth", "au-dela de la face exterieure des retours",
		 [](S &s) {
			 s.flanks.reset();
			 s.porches->halfBeamWidth = 2.125 + kStep20;
		 },
		 [](S &s) {
			 s.flanks.reset();
			 s.porches->halfBeamWidth = 2.125;
		 }},
		{"demi-poutre au bloc du flanc", "halfBeamWidth", "au contact du bloc du flanc",
		 [](S &s) { s.porches->halfBeamWidth = 1.25; }, [](S &s) { s.porches->halfBeamWidth = 1.25 - kStep20; }},
		{"demi-poutre au bloc du flanc en float", "halfBeamWidth", "au contact du bloc du flanc",
		 [](S &s) { s.porches->halfBeamWidth = 1.25 - std::ldexp(1.0, -30); }, {}},
		{"poutre extreme a la demi-poutre", "beamSpacing", "porte la poutre extreme au contact de la demi-poutre",
		 [](S &s) { s.porches->beamSpacing = 7.0; }, [](S &s) { s.porches->beamSpacing = 7.0 - kStep20; }},
		{"poutre extreme a la demi-poutre en float", "beamSpacing", "porte la poutre extreme au contact de la demi-poutre",
		 [](S &s) { s.porches->beamSpacing = 7.0 - std::ldexp(1.0, -30); }, {}},
		{"poutre mince en float", "beamWidth", "confond les deux faces d'une poutre",
		 [=](S &s) { s.porches->beamWidth = kStep23; }, [=](S &s) { s.porches->beamWidth = kStep21; }},
		{"poutres plates en float", "beamHeight", "confond le pied et le dessus des poutres",
		 [=](S &s) { s.porches->beamHeight = kStep22; }, [](S &s) { s.porches->beamHeight = kStep20; }},
		{"bout au nu du mur en float", "wallBearing", "confond le bout des poutres et le nu du mur",
		 [](S &s) { s.porches->wallBearing = std::ldexp(1.0, 22); },
		 [](S &s) { s.porches->wallBearing = std::ldexp(1.0, 20); }},
		{"nervure a la poutre", "slabRib", "atteint la demi-largeur d'une poutre",
		 [](S &s) { s.porches->slabRib = 0.25; }, [](S &s) { s.porches->slabRib = 0.25 - kStep20; }},
		// Bord de la dalle a 3,75 + 0,25 - 2^-30 : sur la face de la poutre d'axe 3,75 en float.
		{"nervure a la poutre en float", "slabRib", "atteint la demi-largeur d'une poutre",
		 [](S &s) { s.porches->slabRib = 0.25 - std::ldexp(1.0, -30); }, {}},
		// Bord de la dalle de bout a 7,75 - 0,5 + 2^-30 : sur la face interieure de la demi-poutre (7,25) en float.
		{"nervure a la demi-poutre en float", "slabRib", "atteint la demi-largeur d'une poutre ou d'une demi-poutre",
		 [](S &s) {
			 s.porches->beamWidth = 1.5;
			 s.porches->slabRib = 0.5 - std::ldexp(1.0, -30);
		 },
		 {}},
		{"nervure a la demi-poutre", "slabRib", "atteint la demi-largeur d'une poutre ou d'une demi-poutre",
		 [](S &s) {
			 s.porches->beamWidth = 1.5;
			 s.porches->slabRib = 0.5;
		 },
		 [](S &s) {
			 s.porches->beamWidth = 1.5;
			 s.porches->slabRib = 0.5 - kStep20;
		 }},
		{"sans cadre", "cofferFloor", "pas de cadre", [](S &s) { s.porches->cofferFloor = 0.25; },
		 [](S &s) { s.porches->cofferFloor = 0.25 - kStep20; }},
		{"profondeur", "cofferDepth", "atteint l'epaisseur des dalles", [](S &s) { s.porches->cofferDepth = 0.125; }, {}},
		{"plein en travers", "cofferRows", "ne laisse pas de plein entre deux caissons en travers d'une dalle",
		 [](S &s) { s.porches->cofferRows = 14; }, [](S &s) { s.porches->cofferRows = 13; }},
		{"plein en long", "cofferColumns", "ne laisse pas de plein entre deux caissons en long du porche avant",
		 [](S &s) { s.porches->cofferColumns = 11; }, [](S &s) { s.porches->cofferColumns = 10; }},
	});
	// Admises jusqu'aux pieces : appui sur tout le mur, poutres de 2^-20 de haut.
	PteronCeilingSettings whole = WithPorches();
	whole.porches->wallBearing = 1.0;
	EXPECT_EQ(RefusalOf(whole), "");
	PteronCeilingSettings flat = WithPorches();
	flat.porches->beamHeight = kStep20;
	EXPECT_EQ(RefusalOf(flat), "");
	// Ouverture de 1,375 - 2^-30 au pas de 1,375 (en long, porche avant) : le plein entre deux caissons et la marge
	// s'ecrasent en float.
	PteronCeilingSettings tiny = WithPorches();
	tiny.porches->cofferOpening = 1.375 - std::ldexp(1.0, -30);
	EXPECT_EQ(RefusalMisses(RefusalOf(tiny), "cofferOpening", "confond deux lignes de la grille des caissons", "porches"), "");
	// Fond de 2^-40 sous une ouverture de 0,25 : le cadre et le fond se confondent en float.
	PteronCeilingSettings crushed = WithPorches();
	crushed.porches->cofferFloor = std::ldexp(1.0, -40);
	EXPECT_EQ(RefusalMisses(RefusalOf(crushed), "cofferFloor", "confond deux lignes de la grille des caissons", "porches"),
	          "");
}

// Temple (CE-55 etendue) : dessus des poutres des porches strictement sous celui de l'anneau en float, refus nomme ;
// poche de chaque porche sous les pans ; pieces des porches apres celles des flancs.
TEST(TEST_cgarchi_classical_peristyle_ceiling, the_temple_builds_the_porches_last_under_the_ring_top)
{
	const auto refusal = [](const TempleSettings &t) { return ThrownBy([&] { LayoutTemple(t); }); };
	// Dessus des poutres a 11, dessus de l'anneau : refus, avec ou sans fronton, et a 2^-30 en deca (confondus en
	// float) ; au float precedent, admis.
	PteronCeilingSettings high = WithPorches();
	high.porches->beamHeight = 0.0625;
	const char *ring = "Temple : 'ceilings.porches.beamHeight' met le dessus des poutres des porches au contact du dessus "
	                   "de l'anneau ou au-dessus, une fois arrondis en float : hors des poches, les poutres entrent dans le "
	                   "comble (registre CE-55)";
	EXPECT_EQ(refusal(DyadicTemple(true, high)), ring);
	EXPECT_EQ(refusal(DyadicTemple(false, high)), ring);
	high.porches->beamHeight = 0.0625 - std::ldexp(1.0, -30);
	EXPECT_EQ(refusal(DyadicTemple(true, high)), ring);
	high.porches->beamHeight = 0.0625 - kStep20;
	EXPECT_EQ(refusal(DyadicTemple(true, high)), "");
	// Dalles epaisses de 3,5 : dessus a 14,46875, au-dessus du pan a |X| = 7,625 (14,375) ; le porche avant est refuse.
	PteronCeilingSettings thick = WithPorches();
	thick.porches->slabThickness = 3.5;
	EXPECT_EQ(refusal(DyadicTemple(true, thick)), "Temple : 'ceilings.porches.slabThickness' met le dessus des dalles du "
	                                             "porche avant hors du comble : au plus a sa base, ou au contact ou au-dessus "
	                                             "d'un pan (registre CE-55)");
	EXPECT_EQ(refusal(DyadicTemple(false, thick)), "");

	const BuiltTemple flanks = Build(DyadicTemple(true, WithFlanks()));
	const BuiltTemple with = Build(DyadicTemple(true, WithPorches()));
	ASSERT_TRUE(with.layout.pteronCeilings->porches.has_value());
	std::size_t first = with.parts.size(), count = 0, roofs = 0, roofsBefore = 0;
	for (std::size_t k = 0; k < with.parts.size(); ++k)
	{
		if (IsPteronCeiling(with.parts[k].address.element))
		{
			first = std::min(first, k);
			++count;
		}
		roofs += with.parts[k].address.element == TempleElement::Roof ? 1 : 0;
	}
	for (const TempleMeshPart &p : flanks.parts)
		roofsBefore += p.address.element == TempleElement::Roof ? 1 : 0;
	std::printf("comble : %zu -> %zu tranches\n", roofsBefore, roofs);
	EXPECT_EQ(count, 52u);
	EXPECT_EQ(first, with.parts.size() - 52);
	EXPECT_EQ(roofsBefore, 5u);
	EXPECT_EQ(roofs, 7u);
	EXPECT_EQ(with.parts.size(), flanks.parts.size() + 18 + 2);
	const std::size_t n = with.parts.size();
	for (std::size_t k = 0; k < 18; ++k)
	{
		const TempleAddress &a = with.parts[n - 18 + k].address;
		const std::size_t local = k % 9;
		EXPECT_EQ(a.element, local < 3   ? TempleElement::PorchCeilingBeam
		                     : local < 5 ? TempleElement::PorchCeilingHalfBeam
		                                 : TempleElement::PorchCeilingSlab)
			<< k;
		EXPECT_EQ(a.side, k < 9 ? PeristyleSide::Front : PeristyleSide::Back) << k;
		EXPECT_EQ(a.index, static_cast<int>(local < 3 ? local : local < 5 ? local - 3 : local - 5)) << k;
	}
	EXPECT_EQ(CountTempleMeshFaces(with.settings), with.mesh->GetNFaces());
	EXPECT_EQ(with.layout.pteronCeilings->porches->beamFoot, with.layout.cellaFrieze->top);
}

// K2 (plan 4, sections 25.5, 25.18 et 25.20) : avec les porches, les seuls recouvrements touchant les plafonds sont
// ceux de la liste fermee : C42 (poutres et demi-poutres sur le thranos, les murs transversaux eleves et les murs),
// C43 (bouts contre les bouts des poutres et des blocs E-O), C44 (dalles sur les poutres et les demi-poutres), et les
// poches des porches comme celles des flancs (C37, C38) ; comptes par paire d'etiquettes. C45 (poches des porches
// contre celles des pteras E-O, a |Y| = 24) : aucun recouvrement, aucune paroi entre elles ; le comble passe de 5 a 7
// tranches, et seul le contact du comble sur l'anneau, retaille, change dans le reste. Non manifold ajoute aux flancs,
// classe un a un.
TEST(TEST_cgarchi_classical_peristyle_ceiling, the_only_overlaps_of_the_porches_are_their_listed_contacts)
{
	const BuiltTemple base = Build(DyadicTemple(true, WithFlanks()));
	const ContactReport b = ClassifyContacts(SubAssemblyOf(base));
	const BuiltTemple with = Build(DyadicTemple(true, WithPorches()));
	const ContactReport r = ClassifyContacts(SubAssemblyOf(with));
	EXPECT_EQ(r.outside, 0u);
	EXPECT_EQ(r.boundaryEdges, 0u);
	for (const auto &[key, count] : r.byKey)
		std::printf("contact {%d, %d, %d} : %zu recouvrements (%zu sans les porches)\n", std::get<0>(key),
		            std::get<1>(key), std::get<2>(key), count, b.byKey.count(key) ? b.byKey.at(key) : 0u);
	std::printf("reste : %zu -> %zu recouvrements ; aretes non manifold %zu -> %zu, sommets %zu -> %zu\n", b.base, r.base,
	            b.nonManifoldEdges, r.nonManifoldEdges, b.nonManifoldVertices, r.nonManifoldVertices);

	const auto count = [](const ContactReport &c, int x, int y, int axis) {
		const auto it = c.byKey.find(ContactKey {x, y, axis});
		return it == c.byKey.end() ? std::size_t {0} : it->second;
	};
	// Comptes en paires de triangles coplanaires dont les interieurs se recouvrent : une face rectangulaire (2
	// triangles) posee sur une autre en donne 2 quand elle tient dans un triangle de l'autre, jusqu'a 4 quand la
	// diagonale de l'autre la traverse ; le sens des diagonales s'inverse d'un porche a l'autre.
	// C42 = 18 + 10 + 15 + 32 = 75 :
	// - poutres sur les murs transversaux eleves (dessus de X -8 a 8, pied du bout des poutres dans le mur) : 2, 3 et
	//   4 par porche, 9 x 2 = 18 ;
	// - demi-poutres sur ces murs : 1 et 4 par porche, 10 ;
	// - poutres sur le thranos du porche (de |Y| 23,75 ou 23,5 a 24) : 2, 2, 2 a l'avant, 2, 3, 4 a l'arriere, 15 ;
	// - demi-poutres sur le thranos du porche (4 et 2 par porche, 12), sur ses retours (3 chacune, 12) et sur le
	//   thranos des murs lateraux (|X| 8 a 8,25 ; 3 et 1 par porche, 8), 32.
	// C43 = 20 + 12 + 8 = 40 :
	// - poutres contre les bouts des poutres E-O (|Y| = 24) : poutre d'axe contre poutre d'axe, meme largeur, 4 par
	//   porche ; poutre extreme (|X| 3,5 a 4) contre poutre E-O extreme (3,75 a 4,25), 4 et 2 par porche ; 20 ;
	// - poutres extremes contre les blocs E-O voisins (|X| 3,5 a 3,75) : 2 et 4 par porche, 12 ;
	// - demi-poutres (|X| 7,25 a 8,25) contre les blocs E-O des travees de bout, dans un triangle : 2 x 4 = 8.
	const std::map<ContactKey, std::size_t> porches {
		{{kBase, kPorchBeam, 2}, 18u},       {{kBase, kPorchHalfBeam, 2}, 10u},   {{kThranos, kPorchBeam, 2}, 15u},
		{{kThranos, kPorchHalfBeam, 2}, 32u}, {{kBeam, kPorchBeam, 1}, 20u},       {{kBlock, kPorchBeam, 1}, 12u},
		{{kBlock, kPorchHalfBeam, 1}, 8u},   {{kPorchBeam, kPorchSlab, 2}, 246u}, {{kPorchHalfBeam, kPorchSlab, 2}, 98u},
		{{kRoof, kPorchSlab, 0}, 300u},      {{kRoof, kPorchSlab, 1}, 580u},      {{kRoof, kPorchSlab, 2}, 1452u},
	};
	for (const auto &[key, expected] : porches)
		EXPECT_EQ(count(r, std::get<0>(key), std::get<1>(key), std::get<2>(key)), expected)
			<< std::get<0>(key) << " " << std::get<1>(key) << " " << std::get<2>(key);
	// Etiquetage : 6 poutres, 4 demi-poutres et 8 dalles portent les etiquettes des porches, et elles seules.
	std::map<int, std::size_t> porchParts;
	for (const TempleMeshPart &p : with.parts)
	{
		const TempleElement e = p.address.element;
		const int tag = TagOf(p.address);
		if (tag >= kPorchBeam || e == TempleElement::PorchCeilingBeam || e == TempleElement::PorchCeilingHalfBeam ||
		    e == TempleElement::PorchCeilingSlab)
			++porchParts[tag];
	}
	EXPECT_EQ(porchParts, (std::map<int, std::size_t> {{kPorchBeam, 6u}, {kPorchHalfBeam, 4u}, {kPorchSlab, 8u}}));
	std::size_t porchOverlaps = 0;
	for (const auto &[key, n] : r.byKey)
		if (std::get<1>(key) >= kPorchBeam)
			porchOverlaps += n;
	EXPECT_EQ(porchOverlaps, 2791u);
	for (const char *name : {"C42", "C43", "C44"})
		EXPECT_GT(r.byContact.count(name) ? r.byContact.at(name) : 0u, 0u) << name;
	EXPECT_EQ(r.byContact.at("C42"), 75u);
	EXPECT_EQ(r.byContact.at("C43"), 40u);
	EXPECT_EQ(r.byContact.at("C44"), 344u);
	// Hors des pieces des porches, seuls changent les contacts du comble, retaille en 7 tranches.
	for (const auto &[key, n] : b.byKey)
		if (std::get<0>(key) != kRoof && std::get<1>(key) != kRoof)
			EXPECT_EQ(count(r, std::get<0>(key), std::get<1>(key), std::get<2>(key)), n)
				<< std::get<0>(key) << " " << std::get<1>(key) << " " << std::get<2>(key);
	// C45 : aucun recouvrement entre pieces du comble ; dans le reste, seul l'appui du comble sur l'anneau change.
	for (const auto &[key, n] : r.baseByKey)
	{
		EXPECT_FALSE(std::get<0>(key) == kRoof && std::get<1>(key) == kRoof);
		const bool ringRoof = key == ContactKey {kRing, kRoof, 2};
		EXPECT_EQ(n, ringRoof ? 45u : b.baseByKey.at(key)) << std::get<0>(key) << " " << std::get<1>(key);
	}
	EXPECT_EQ(b.baseByKey.at(ContactKey {kRing, kRoof, 2}), 33u);
	EXPECT_EQ(r.baseByKey.size(), b.baseByKey.size());

	// Non manifold des porches, classe un a un. Aucun des flancs ne disparait ; s'ajoutent :
	// - 4 sommets aux coins hauts des poches cote mur (|X| = 7,625, Y = -21 et 20,5, Z = 11,09375) : le coin du plafond
	//   de la poche et le coin haut de la dalle de bout se confondent, sans arete commune ; l'arete verticale de la
	//   poche part de la base du comble (11), en T sur l'arete du coin de la dalle (10,96875 a 11,0078125), comme au
	//   Parthenon (the_parthenon_porch_ceilings_add_only_their_listed_contacts) ;
	// - 2 aretes horizontales au pied des bouts des poutres d'axe (X de -0,25 a 0,25, |Y| = 24, Z = 10,9375), communes
	//   aux poutres d'axe des porches et des pteras E-O, de meme largeur ici seulement (C43) : propres au plan d'essai.
	// D'ou 84 + 2 = 86 aretes et 28 + 4 = 32 sommets.
	EXPECT_EQ(b.nonManifoldEdges, 84u);
	EXPECT_EQ(b.nonManifoldVertices, 28u);
	EXPECT_EQ(r.nonManifoldEdges, 86u);
	EXPECT_EQ(r.nonManifoldVertices, 32u);
	std::vector<NonManifold> added, removed;
	std::set_difference(r.nonManifold.begin(), r.nonManifold.end(), b.nonManifold.begin(), b.nonManifold.end(),
	                    std::back_inserter(added));
	std::set_difference(b.nonManifold.begin(), b.nonManifold.end(), r.nonManifold.begin(), r.nonManifold.end(),
	                    std::back_inserter(removed));
	PrintNonManifold(added, "ajoute");
	EXPECT_TRUE(removed.empty());
	std::size_t pocketCorner = 0, axisBeamFoot = 0;
	for (const NonManifold &n : added)
	{
		const auto &p = n.points;
		if (p.size() == 1 && std::abs(p[0][0]) == 7.625f && (p[0][1] == -21.0f || p[0][1] == 20.5f) &&
		    p[0][2] == 11.09375f && n.tags == std::set<int> {kRoof, kPorchSlab})
			++pocketCorner;
		else if (p.size() == 2 && p[0][0] == -0.25f && p[1][0] == 0.25f && p[0][1] == p[1][1] && std::abs(p[0][1]) == 24.0f &&
		         p[0][2] == 10.9375f && p[1][2] == 10.9375f && n.tags == std::set<int> {kBeam, kPorchBeam})
			++axisBeamFoot;
		else
			ADD_FAILURE() << "non manifold hors classement : " << p.size() << " point(s), " << p[0][0] << ", " << p[0][1]
			              << ", " << p[0][2];
	}
	EXPECT_EQ(pocketCorner, 4u);
	EXPECT_EQ(axisBeamFoot, 2u);
}

// Parthenon (plan 4, section 25.22) : sous-assemblage des plafonds, du comble, de l'anneau et de la frise, avec et
// sans l'objet porches. Les recouvrements des porches sont tous dans la liste fermee ; aucun recouvrement hors liste ;
// le non manifold ajoute par les porches se reduit aux 4 sommets des coins hauts des poches cote mur, ceux du plan
// d'essai : les poutres des porches (0,735) et des pteras (1,018) n'ont pas la meme largeur, aucune arete commune.
TEST(TEST_cgarchi_classical_peristyle_ceiling, the_parthenon_porch_ceilings_add_only_their_listed_contacts)
{
	const MonumentData &d = EmbeddedMonument("temple-parthenon");
	TempleSettings t = MonumentTempleSettings(d);
	t.cellaPlan = MonumentCellaPlanSettings(d);
	t.prostylePorches = MonumentProstylePorchesSettings(d);
	t.cellaFrieze = MonumentCellaFriezeSettings(d);
	t.naosColonnade = MonumentNaosColonnadeSettings(d);
	t.pteronCeilings = MonumentCeilingsSettings(d);
	ASSERT_TRUE(t.pteronCeilings->porches.has_value());
	TempleSettings without = t;
	without.pteronCeilings->porches.reset();
	ContactReport b, r;
	float slabTop = -INFINITY;
	std::optional<PorchCeilingsLayout> layout;
	{
		const BuiltTemple base = Build(without);
		b = ClassifyContacts(SubAssemblyOf(base));
	}
	{
		const BuiltTemple with = Build(t);
		r = ClassifyContacts(SubAssemblyOf(with));
		layout = with.layout.pteronCeilings->porches;
		for (const TempleMeshPart &p : with.parts)
			if (p.address.element == TempleElement::PorchCeilingSlab)
				for (unsigned v = p.firstVertex; v < p.firstVertex + p.vertexCount; ++v)
				{
					float q[3];
					with.mesh->GetVertex(v, q);
					slabTop = std::max(slabTop, q[2]);
				}
	}
	EXPECT_EQ(r.outside, 0u);
	EXPECT_EQ(b.outside, 0u);
	EXPECT_EQ(r.boundaryEdges, 0u);
	for (const auto &[key, count] : r.byKey)
		std::printf("contact {%d, %d, %d} : %zu recouvrements (%zu sans les porches)\n", std::get<0>(key),
		            std::get<1>(key), std::get<2>(key), count, b.byKey.count(key) ? b.byKey.at(key) : 0u);
	for (const auto &[key, count] : r.baseByKey)
		std::printf("reste {%d, %d, %d} : %zu (%zu sans les porches)\n", std::get<0>(key), std::get<1>(key),
		            std::get<2>(key), count, b.baseByKey.count(key) ? b.baseByKey.at(key) : 0u);
	std::printf("aretes non manifold %zu -> %zu, sommets %zu -> %zu\n", b.nonManifoldEdges, r.nonManifoldEdges,
	            b.nonManifoldVertices, r.nonManifoldVertices);
	std::vector<NonManifold> added, removed;
	std::set_difference(r.nonManifold.begin(), r.nonManifold.end(), b.nonManifold.begin(), b.nonManifold.end(),
	                    std::back_inserter(added));
	std::set_difference(b.nonManifold.begin(), b.nonManifold.end(), r.nonManifold.begin(), r.nonManifold.end(),
	                    std::back_inserter(removed));
	PrintNonManifold(added, "ajoute");
	PrintNonManifold(removed, "retire");

	const auto count = [](const ContactReport &c, int x, int y, int axis) {
		const auto it = c.byKey.find(ContactKey {x, y, axis});
		return it == c.byKey.end() ? std::size_t {0} : it->second;
	};
	// C42 = 42 + 12 + 46 + 34 = 134, C43 = 24 + 32 + 16 = 72, C44 = 1 386 + 204 = 1 590 ; poches (C37, C38).
	const std::map<ContactKey, std::size_t> porches {
		{{kBase, kPorchBeam, 2}, 42u},         {{kBase, kPorchHalfBeam, 2}, 12u},    {{kThranos, kPorchBeam, 2}, 46u},
		{{kThranos, kPorchHalfBeam, 2}, 34u},   {{kBeam, kPorchBeam, 1}, 24u},        {{kBlock, kPorchBeam, 1}, 32u},
		{{kBlock, kPorchHalfBeam, 1}, 16u},     {{kPorchBeam, kPorchSlab, 2}, 1386u}, {{kPorchHalfBeam, kPorchSlab, 2}, 204u},
		{{kRoof, kPorchSlab, 0}, 686u},         {{kRoof, kPorchSlab, 1}, 1152u},      {{kRoof, kPorchSlab, 2}, 6343u},
	};
	for (const auto &[key, expected] : porches)
		EXPECT_EQ(count(r, std::get<0>(key), std::get<1>(key), std::get<2>(key)), expected)
			<< std::get<0>(key) << " " << std::get<1>(key) << " " << std::get<2>(key);
	EXPECT_EQ(r.byContact.at("C42"), 134u);
	EXPECT_EQ(r.byContact.at("C43"), 72u);
	EXPECT_EQ(r.byContact.at("C44"), 1590u);
	std::size_t porchOverlaps = 0;
	for (const auto &[key, n] : r.byKey)
		if (std::get<1>(key) >= kPorchBeam)
			porchOverlaps += n;
	EXPECT_EQ(porchOverlaps, 9977u);
	// Hors des pieces des porches, seuls changent les contacts du comble, retaille ; dans le reste, seul l'appui du
	// comble sur l'anneau (46 -> 62) ; aucun recouvrement entre pieces du comble (C45).
	for (const auto &[key, n] : b.byKey)
		if (std::get<0>(key) != kRoof && std::get<1>(key) != kRoof)
			EXPECT_EQ(count(r, std::get<0>(key), std::get<1>(key), std::get<2>(key)), n)
				<< std::get<0>(key) << " " << std::get<1>(key) << " " << std::get<2>(key);
	for (const auto &[key, n] : r.baseByKey)
	{
		EXPECT_FALSE(std::get<0>(key) == kRoof && std::get<1>(key) == kRoof);
		const bool ringRoof = key == ContactKey {kRing, kRoof, 2};
		EXPECT_EQ(n, ringRoof ? 62u : b.baseByKey.at(key)) << std::get<0>(key) << " " << std::get<1>(key);
	}
	EXPECT_EQ(b.baseByKey.at(ContactKey {kRing, kRoof, 2}), 46u);
	EXPECT_EQ(r.baseByKey.size(), b.baseByKey.size());

	// Non manifold : 116 aretes et 28 sommets sans les porches ; aucun retire ; 4 sommets ajoutes, aux coins hauts des
	// poches cote mur (|X| = 9,0987244 ; Y = -24,1250725 et 24,2226086, nus des murs transversaux), au dessus des dalles.
	EXPECT_EQ(b.nonManifoldEdges, 116u);
	EXPECT_EQ(b.nonManifoldVertices, 28u);
	EXPECT_EQ(r.nonManifoldEdges, 116u);
	EXPECT_EQ(r.nonManifoldVertices, 32u);
	EXPECT_TRUE(removed.empty());
	ASSERT_EQ(added.size(), 4u);
	ASSERT_TRUE(layout.has_value());
	EXPECT_EQ(layout->front.pocket.x1, layout->slabs.back()[1]);
	for (const NonManifold &n : added)
	{
		ASSERT_EQ(n.points.size(), 1u);
		const auto &p = n.points[0];
		EXPECT_EQ(std::abs(p[0]), static_cast<float>(layout->front.pocket.x1));
		EXPECT_TRUE(p[1] == static_cast<float>(layout->front.pocket.y1) || p[1] == static_cast<float>(layout->back.pocket.y0))
			<< p[1];
		EXPECT_EQ(p[2], slabTop);
		EXPECT_EQ(n.tags, (std::set<int> {kRoof, kPorchSlab}));
	}
}
