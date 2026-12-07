#include <cgarchi/classical_greek_peristyle_ceiling.h>

#include <array>
#include <cfloat>
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <cgarchi/classical_greek_ceiling_detail.h>
#include <cgarchi/classical_greek_prism_detail.h>
#include "mesh.h"

namespace cgarchi
{
namespace classical
{

namespace
{

using detail::CofferAxis;
using detail::CofferAxisOf;
using detail::CollapsedCofferField;
using detail::Product;
using detail::SlabLayersDistinctInFloat;
using detail::SlabMesh;

// Refus nomme 'ceilings.<block>.<field>'.
[[noreturn]] void FailIn (const char *block, const std::string &field, const std::string &rule)
{
	throw std::invalid_argument (std::string ("Plafonds des pteras : 'ceilings.") + block + "." + field + "' " + rule);
}

[[noreturn]] void Fail (const std::string &field, const std::string &rule)
{
	FailIn ("pteronEastWest", field, rule);
}

// Chaque longueur d'un bloc est dans [FLT_MIN, kKrepisMaxLength], comme celles du plan (CG-1) ; la premiere hors
// regle, dans l'ordre donne, est refusee.
void RequireLengths (const char *block, std::initializer_list<std::pair<const char *, double>> lengths)
{
	for (const auto &[field, value] : lengths)
	{
		if (!(std::isfinite (value) && value > 0.0))
			FailIn (block, field, "n'est pas une longueur finie > 0");
		if (!(value >= static_cast<double> (FLT_MIN) && value <= kKrepisMaxLength))
			FailIn (block, field, "est hors de la plage des longueurs representables en float");
	}
}

void RequireCount (const char *field, std::size_t count, std::size_t least, std::size_t most, const char *what)
{
	if (count < least)
		Fail (field, std::string ("compte moins de ") + (least == 1 ? "un " : "deux ") + what);
	if (count > most)
		Fail (field, std::string ("compte plus de ") + std::to_string (most) + " " + what);
}

// Faces du thranos d'un porche, en |Y| : interieure (cote naos) et exterieure (cote anneau).
struct ThranosFaces
{
	double inner = 0.0, outer = 0.0;
};

// Un pteron mis en place : bornes Y calculees en |Y|, puis signees (Front : Y < 0, par negation exacte).
PteronCeilingLayout LayoutPteron (const PteronCeilingSettings &s, PeristyleSide side, std::size_t beamCount,
                                  double slabWidth, double ringX, double ringY)
{
	PteronCeilingLayout l;
	l.side = side;
	const double halfBeam = s.beamWidth / 2.0, g = (s.beamSpacing - s.slabLength) / 2.0;
	const double middle = (static_cast<double> (beamCount) - 1.0) / 2.0;
	for (std::size_t k = 0; k < beamCount; ++k)
		l.beamAxes.push_back (Product (static_cast<double> (k) - middle, s.beamSpacing));
	l.bays.push_back ({-ringX, l.beamAxes.front () - halfBeam});
	l.slabs.push_back ({-ringX, l.beamAxes.front () - g});
	for (std::size_t k = 1; k < beamCount; ++k)
	{
		l.bays.push_back ({l.beamAxes[k - 1] + halfBeam, l.beamAxes[k] - halfBeam});
		l.slabs.push_back ({l.beamAxes[k - 1] + g, l.beamAxes[k] - g});
	}
	l.bays.push_back ({l.beamAxes.back () + halfBeam, ringX});
	l.slabs.push_back ({l.beamAxes.back () + g, ringX});

	const double end = ringY - s.beamLength, ringBlock = ringY - s.blockWidth;
	const std::array<double, 2> beams {end, ringY}, ringBlocks {ringBlock, ringY}, porchBlocks {end, end + s.blockWidth},
		slabY {ringBlock - slabWidth, ringBlock};
	const bool front = side == PeristyleSide::Front;
	const auto signedOf = [front] (const std::array<double, 2> &y) {
		return front ? std::array<double, 2> {-y[1], -y[0]} : y;
	};
	l.beams = signedOf (beams);
	l.ringBlocks = signedOf (ringBlocks);
	l.porchBlocks = signedOf (porchBlocks);
	l.slabY = signedOf (slabY);
	l.cofferPitchY = slabWidth / static_cast<double> (s.cofferColumns);
	return l;
}

CofferSettings CoffersOf (const PteronCeilingSettings &s, double pitch)
{
	return {pitch, s.cofferOpening, (s.cofferOpening - s.cofferFloor) / 2.0, s.cofferDepth};
}

const char *CollapsedField (const CofferAxis &axis)
{
	const char *field = CollapsedCofferField (axis);
	if (!field)
		return nullptr;
	return std::string (field) == "cofferFrame" ? "cofferFloor" : "cofferOpening";
}

[[noreturn]] void FailFlank (const std::string &field, const std::string &rule)
{
	FailIn ("pteronFlanks", field, rule);
}

CofferSettings FlankCoffersOf (const PteronFlankSettings &s, double pitch)
{
	return {pitch, s.cofferOpening, (s.cofferOpening - s.cofferFloor) / 2.0, s.cofferDepth};
}

// Grille d'un flanc : en X, du solide, caissons sur la portee libre ; en Y, du flanc, un caisson par dalle-poutre.
std::array<CofferAxis, 2> FlankAxes (const PteronFlankSettings &s, const PteronFlanksLayout &f, const PteronFlankLayout &side)
{
	return {CofferAxisOf (side.slab[0], side.slab[1], side.span[0], side.span[1], static_cast<int> (s.cofferRows),
	                      FlankCoffersOf (s, f.cofferPitchX)),
	        CofferAxisOf (f.y[0], f.y[1], f.y[0], f.y[1], static_cast<int> (f.slabCount), FlankCoffersOf (s, f.slabPitch))};
}

// Flancs (PA-52 a PA-56) : bornes calculees en |X|, puis signees (Left : X < 0, par negation exacte).
PteronFlanksLayout LayoutFlanks (const PteronFlankSettings &s, const CellaFriezeLayout &frieze, double ringX, double end)
{
	if (!(0.0 < frieze.wallInner && frieze.wallInner < frieze.wallOuter &&
	      static_cast<float> (frieze.wallOuter) < static_cast<float> (ringX)))
		throw std::invalid_argument ("Plafonds des pteras : murs lateraux de la frise vides ou hors de l'anneau "
		                             "(LayoutGreekCellaFrieze, face interieure de l'anneau)");
	if (s.cofferRows < 1)
		FailFlank ("cofferRows", "compte moins de un caisson");
	if (s.cofferRows > kPteronCeilingMaxCoffers)
		FailFlank ("cofferRows", "compte plus de " + std::to_string (kPteronCeilingMaxCoffers) + " caissons");
	RequireLengths ("pteronFlanks", {
		{"slabPitch", s.slabPitch},         {"slabThickness", s.slabThickness}, {"cofferOpening", s.cofferOpening},
		{"cofferFloor", s.cofferFloor},     {"cofferDepth", s.cofferDepth},     {"blockWidth", s.blockWidth},
		{"blockHeight", s.blockHeight},
	});
	const double wall = frieze.wallOuter, blockInner = wall - s.blockWidth;
	if (!(blockInner >= frieze.wallInner))
		FailFlank ("blockWidth", "depasse l'epaisseur du mur lateral : le bloc deborde de son nu interieur");
	if (!(static_cast<float> (blockInner) < static_cast<float> (wall)))
		FailFlank ("blockWidth", "confond les deux faces du bloc une fois arrondies en float");
	if (!(static_cast<float> (frieze.top) < static_cast<float> (frieze.top + s.blockHeight)))
		FailFlank ("blockHeight", "confond le pied et le dessus du bloc une fois arrondis en float");
	const double length = 2.0 * end, ratio = length / s.slabPitch;
	if (!(ratio >= 0.5))
		FailFlank ("slabPitch", "depasse le double de la longueur du flanc : aucune dalle-poutre");
	if (!(ratio < static_cast<double> (kPteronFlankMaxSlabs) + 0.5))
		FailFlank ("slabPitch", "donne plus de " + std::to_string (kPteronFlankMaxSlabs) + " dalles-poutres");

	PteronFlanksLayout f;
	f.y = {-end, end};
	f.slabCount = static_cast<std::size_t> (std::round (ratio));
	f.slabPitch = length / static_cast<double> (f.slabCount);
	f.blockFoot = frieze.top;
	f.blockTop = frieze.top + s.blockHeight;
	f.slabTop = f.blockTop + s.slabThickness;
	f.cofferPitchX = (ringX - wall) / static_cast<double> (s.cofferRows);
	f.cofferFrame = (s.cofferOpening - s.cofferFloor) / 2.0;
	const std::pair<PteronFlankLayout *, bool> sides[] = {{&f.left, true}, {&f.right, false}};
	for (const auto &[side, left] : sides)
	{
		const auto signedOf = [left = left] (double a, double b) {
			return left ? std::array<double, 2> {-b, -a} : std::array<double, 2> {a, b};
		};
		side->side = left ? PeristyleSide::Left : PeristyleSide::Right;
		side->block = signedOf (blockInner, wall);
		side->slab = signedOf (blockInner, ringX);
		side->span = signedOf (wall, ringX);
		side->pocket = {side->slab[0], side->slab[1], f.y[0], f.y[1], f.slabTop};
	}
	if (!(s.cofferFloor < s.cofferOpening))
		FailFlank ("cofferFloor", "atteint l'ouverture des caissons : pas de cadre");
	if (!SlabLayersDistinctInFloat (f.blockTop, f.slabTop, s.cofferDepth))
		FailFlank ("cofferDepth", "atteint l'epaisseur des dalles-poutres, ou confond deux cotes des ressauts, en float");
	if (!(f.cofferPitchX > s.cofferOpening))
		FailFlank ("cofferRows", "ne laisse pas de plein entre deux caissons sur la portee libre");
	if (!(f.slabPitch > s.cofferOpening))
		FailFlank ("slabPitch", "ne laisse pas de plein entre les caissons de deux dalles-poutres");
	for (const PteronFlankLayout *side : {&f.left, &f.right})
		for (const CofferAxis &axis : FlankAxes (s, f, *side))
			if (const char *field = CollapsedField (axis))
				FailFlank (field, "confond deux lignes de la grille des caissons une fois arrondies en float");
	return f;
}

[[noreturn]] void FailPorch (const std::string &field, const std::string &rule)
{
	FailIn ("porches", field, rule);
}

CofferSettings PorchCoffersOf (const PorchCeilingSettings &s, double pitch)
{
	return {pitch, s.cofferOpening, (s.cofferOpening - s.cofferFloor) / 2.0, s.cofferDepth};
}

// Grille d'une dalle de porche : en X, cofferRows caissons au pas uniforme sur la dalle ; en Y, cofferColumns
// caissons au pas uniforme sur la dalle.
std::array<CofferAxis, 2> PorchAxes (const PorchCeilingSettings &s, const PorchCeilingLayout &porch,
                                     const std::array<double, 2> &slab)
{
	const double pitchX = (slab[1] - slab[0]) / static_cast<double> (s.cofferRows);
	return {CofferAxisOf (slab[0], slab[1], slab[0], slab[1], static_cast<int> (s.cofferRows), PorchCoffersOf (s, pitchX)),
	        CofferAxisOf (porch.slabY[0], porch.slabY[1], porch.slabY[0], porch.slabY[1], static_cast<int> (s.cofferColumns),
	                      PorchCoffersOf (s, porch.cofferPitchY))};
}

// Un porche : bornes calculees en |Y|, puis signees (Front : Y < 0, par negation exacte). `wallFace` : nu du mur
// cote porche, `wallThickness` : epaisseur du mur, `thranosInner` : face interieure du thranos du porche, en |Y|.
PorchCeilingLayout LayoutPorch (const PorchCeilingSettings &s, PeristyleSide side, double wallFace, double wallThickness,
                                double thranosInner, double end, double slabTop)
{
	PorchCeilingLayout p;
	p.side = side;
	const double beamEnd = wallFace - wallThickness / s.wallBearing;
	const bool front = side == PeristyleSide::Front;
	const auto signedOf = [front] (double a, double b) {
		return front ? std::array<double, 2> {-b, -a} : std::array<double, 2> {a, b};
	};
	p.beams = signedOf (beamEnd, end);
	p.slabY = signedOf (wallFace, thranosInner);
	p.cofferPitchY = (thranosInner - wallFace) / static_cast<double> (s.cofferColumns);
	const std::array<double, 2> pocketY = signedOf (wallFace, end);
	p.pocket = {0.0, 0.0, pocketY[0], pocketY[1], slabTop};
	return p;
}

// Porches (PA-46, PA-47, PA-57 a PA-60) : bornes calculees en |X|, puis signees (X < 0, par negation exacte).
// `end` : bouts des poutres des pteras est et ouest, en |Y| ; `flanks` : flancs mis en place, s'il y en a.
PorchCeilingsLayout LayoutPorches (const PorchCeilingSettings &s, const CellaFriezeLayout &frieze, double end,
                                   const std::optional<PteronFlanksLayout> &flanks)
{
	const std::size_t walls = frieze.crossWalls.size ();
	if (!(0.0 < frieze.returnInner && frieze.returnInner < frieze.returnOuter && walls >= 2 &&
	      frieze.crossWalls.front ().front < frieze.crossWalls.front ().back && frieze.crossWalls.front ().back < 0.0 &&
	      frieze.front.inner < frieze.crossWalls.front ().front && 0.0 < frieze.crossWalls.back ().front &&
	      frieze.crossWalls.back ().front < frieze.crossWalls.back ().back && frieze.crossWalls.back ().back < frieze.back.inner))
		throw std::invalid_argument ("Plafonds des pteras : retours ou murs transversaux de la frise vides ou hors des porches "
		                             "(LayoutGreekCellaFrieze, CellaFriezeLayout::crossWalls)");
	if (s.beamCount < 1)
		FailPorch ("beamCount", "compte moins de une poutre");
	if (s.beamCount > kPteronCeilingMaxBeams)
		FailPorch ("beamCount", "compte plus de " + std::to_string (kPteronCeilingMaxBeams) + " poutres");
	const std::pair<const char *, std::size_t> counts[] = {{"cofferRows", s.cofferRows}, {"cofferColumns", s.cofferColumns}};
	for (const auto &[field, count] : counts)
	{
		if (count < 1)
			FailPorch (field, "compte moins de un caisson");
		if (count > kPteronCeilingMaxCoffers)
			FailPorch (field, "compte plus de " + std::to_string (kPteronCeilingMaxCoffers) + " caissons");
	}
	RequireLengths ("porches", {
		{"beamSpacing", s.beamSpacing},       {"beamWidth", s.beamWidth},         {"beamHeight", s.beamHeight},
		{"halfBeamWidth", s.halfBeamWidth},   {"halfBeamOverhang", s.halfBeamOverhang},
		{"slabThickness", s.slabThickness},   {"slabRib", s.slabRib},             {"cofferOpening", s.cofferOpening},
		{"cofferFloor", s.cofferFloor},       {"cofferDepth", s.cofferDepth},
	});
	if (!(std::isfinite (s.wallBearing) && s.wallBearing >= 1.0))
		FailPorch ("wallBearing", "n'est pas un rapport fini >= 1 : l'appui depasse l'epaisseur du mur transversal");
	if (!(s.beamSpacing > s.beamWidth))
		FailPorch ("beamSpacing", "ne depasse pas la largeur des poutres : les poutres se touchent");

	const double halfInner = frieze.returnInner - s.halfBeamOverhang, halfOuter = halfInner + s.halfBeamWidth;
	// Appui : la face exterieure de la demi-poutre passe celle, interieure, des retours en float ; une saillie au moins
	// egale a la largeur l'y ramene (arrondi monotone).
	if (!(static_cast<float> (frieze.returnInner) < static_cast<float> (halfOuter)))
		FailPorch ("halfBeamOverhang", "atteint la largeur des demi-poutres : aucun appui sur les retours, une fois "
		                               "arrondis en float");
	if (!(halfOuter <= frieze.returnOuter))
		FailPorch ("halfBeamWidth", "porte la demi-poutre au-dela de la face exterieure des retours");
	if (flanks && !(static_cast<float> (halfOuter) < static_cast<float> (flanks->right.block[0])))
		FailPorch ("halfBeamWidth", "porte la demi-poutre au contact du bloc du flanc ou au-dela, une fois arrondie en float");

	PorchCeilingsLayout l;
	const double halfBeam = s.beamWidth / 2.0, middle = (static_cast<double> (s.beamCount) - 1.0) / 2.0;
	for (std::size_t k = 0; k < s.beamCount; ++k)
		l.beamAxes.push_back (Product (static_cast<double> (k) - middle, s.beamSpacing));
	if (!(static_cast<float> (l.beamAxes.back () + halfBeam) < static_cast<float> (halfInner)))
		FailPorch ("beamSpacing", "porte la poutre extreme au contact de la demi-poutre ou au-dela, une fois arrondies en float");
	for (const double axis : l.beamAxes)
		if (!(static_cast<float> (axis - halfBeam) < static_cast<float> (axis + halfBeam)))
			FailPorch ("beamWidth", "confond les deux faces d'une poutre une fois arrondies en float");
	if (!(static_cast<float> (frieze.top) < static_cast<float> (frieze.top + s.beamHeight)))
		FailPorch ("beamHeight", "confond le pied et le dessus des poutres une fois arrondis en float");
	l.rightHalfBeam = {halfInner, halfOuter};
	l.leftHalfBeam = {-halfOuter, -halfInner};

	l.beamFoot = frieze.top;
	l.beamTop = frieze.top + s.beamHeight;
	l.slabTop = l.beamTop + s.slabThickness;
	l.cofferFrame = (s.cofferOpening - s.cofferFloor) / 2.0;
	const CellaFriezeCrossWall &frontWall = frieze.crossWalls.front (), &backWall = frieze.crossWalls.back ();
	l.front = LayoutPorch (s, PeristyleSide::Front, -frontWall.front, frontWall.back - frontWall.front, -frieze.front.inner, end,
	                       l.slabTop);
	l.back = LayoutPorch (s, PeristyleSide::Back, backWall.back, backWall.back - backWall.front, frieze.back.inner, end,
	                      l.slabTop);
	const std::pair<const PorchCeilingLayout *, double> faces[] = {{&l.front, frontWall.front}, {&l.back, backWall.back}};
	for (const auto &[porch, face] : faces)
	{
		const double beamEnd = porch->side == PeristyleSide::Front ? porch->beams[1] : porch->beams[0];
		if (!(static_cast<float> (beamEnd) != static_cast<float> (face)))
			FailPorch ("wallBearing", "confond le bout des poutres et le nu du mur transversal une fois arrondis en float");
	}

	// Chaque bord de dalle tombe strictement entre les faces de sa poutre ou de sa demi-poutre, en float ; cote poutre,
	// l'ecart en float entraine slabRib < halfBeam (arrondi monotone).
	const double halfAxis = halfInner + s.halfBeamWidth / 2.0;
	bool ribInside = s.slabRib < s.halfBeamWidth / 2.0 &&
	                 static_cast<float> (halfInner) < static_cast<float> (halfAxis - s.slabRib);
	for (const double axis : l.beamAxes)
		ribInside = ribInside && static_cast<float> (axis - halfBeam) < static_cast<float> (axis - s.slabRib) &&
		            static_cast<float> (axis + s.slabRib) < static_cast<float> (axis + halfBeam);
	if (!ribInside)
		FailPorch ("slabRib", "atteint la demi-largeur d'une poutre ou d'une demi-poutre : la dalle n'y porte pas, en "
		                      "double ou une fois arrondie en float");
	l.slabs.push_back ({-halfAxis + s.slabRib, l.beamAxes.front () - s.slabRib});
	for (std::size_t k = 1; k < s.beamCount; ++k)
		l.slabs.push_back ({l.beamAxes[k - 1] + s.slabRib, l.beamAxes[k] - s.slabRib});
	l.slabs.push_back ({l.beamAxes.back () + s.slabRib, halfAxis - s.slabRib});
	for (PorchCeilingLayout *porch : {&l.front, &l.back})
	{
		porch->pocket.x0 = l.slabs.front ()[0];
		porch->pocket.x1 = l.slabs.back ()[1];
	}

	if (!(s.cofferFloor < s.cofferOpening))
		FailPorch ("cofferFloor", "atteint l'ouverture des caissons : pas de cadre");
	if (!SlabLayersDistinctInFloat (l.beamTop, l.slabTop, s.cofferDepth))
		FailPorch ("cofferDepth", "atteint l'epaisseur des dalles, ou confond deux cotes des ressauts, en float");
	for (const std::array<double, 2> &slab : l.slabs)
		if (!((slab[1] - slab[0]) / static_cast<double> (s.cofferRows) > s.cofferOpening))
			FailPorch ("cofferRows", "ne laisse pas de plein entre deux caissons en travers d'une dalle");
	for (const PorchCeilingLayout *porch : {&l.front, &l.back})
		if (!(porch->cofferPitchY > s.cofferOpening))
			FailPorch ("cofferColumns", std::string ("ne laisse pas de plein entre deux caissons en long du porche ") +
			                                (porch->side == PeristyleSide::Front ? "avant" : "arriere"));
	for (const PorchCeilingLayout *porch : {&l.front, &l.back})
		for (const std::array<double, 2> &slab : l.slabs)
			for (const CofferAxis &axis : PorchAxes (s, *porch, slab))
				if (const char *field = CollapsedField (axis))
					FailPorch (field, "confond deux lignes de la grille des caissons une fois arrondies en float");
	return l;
}

} // namespace

PteronCeilingsLayout LayoutGreekPteronCeilings (const PteronCeilingSettings &s, const CellaFriezeLayout &frieze,
                                                double ringInnerHalfWidth, double ringInnerHalfDepth)
{
	const ThranosFaces eastThranos {-frieze.front.inner, -frieze.front.outer};
	const ThranosFaces westThranos {frieze.back.inner, frieze.back.outer};
	if (!(frieze.front.outer < frieze.front.inner && frieze.front.inner < 0.0 && 0.0 < frieze.back.inner &&
	      frieze.back.inner < frieze.back.outer && std::isfinite (ringInnerHalfWidth) && std::isfinite (ringInnerHalfDepth) &&
	      eastThranos.outer < ringInnerHalfDepth && westThranos.outer < ringInnerHalfDepth && 0.0 < ringInnerHalfWidth))
		throw std::invalid_argument ("Plafonds des pteras : frise de la cella vide ou hors de l'anneau "
		                             "(LayoutGreekCellaFrieze, face interieure de l'anneau)");

	RequireCount ("eastBeamCount", s.eastBeamCount, 1, kPteronCeilingMaxBeams, "poutre");
	RequireCount ("westBeamCount", s.westBeamCount, 1, kPteronCeilingMaxBeams, "poutre");
	RequireCount ("cofferRows", s.cofferRows, 2, kPteronCeilingMaxCoffers, "caissons");
	RequireCount ("cofferColumns", s.cofferColumns, 1, kPteronCeilingMaxCoffers, "caisson");
	RequireLengths ("pteronEastWest", {
		{"beamSpacing", s.beamSpacing},           {"beamWidth", s.beamWidth},
		{"beamHeight", s.beamHeight},             {"beamLength", s.beamLength},
		{"blockWidth", s.blockWidth},             {"blockHeight", s.blockHeight},
		{"slabLength", s.slabLength},             {"slabOuterWidth", s.slabOuterWidth},
		{"slabMiddleWidth", s.slabMiddleWidth},   {"slabInnerWidth", s.slabInnerWidth},
		{"eastInnerSlabWidth", s.eastInnerSlabWidth}, {"slabThickness", s.slabThickness},
		{"cofferOpening", s.cofferOpening},       {"cofferFloor", s.cofferFloor},
		{"cofferMargin", s.cofferMargin},         {"cofferDepth", s.cofferDepth},
	});
	if (!(s.beamSpacing > s.beamWidth))
		Fail ("beamSpacing", "ne depasse pas la largeur des poutres : les poutres se touchent");
	if (!(static_cast<float> (frieze.top) < static_cast<float> (frieze.top + s.beamHeight)))
		Fail ("beamHeight", "confond le pied et le dessus des poutres une fois arrondis en float");

	PteronCeilingsLayout l;
	l.ringX = ringInnerHalfWidth;
	const double halfBeam = s.beamWidth / 2.0;
	const double R = ringInnerHalfDepth;
	const double westWidth = s.slabOuterWidth + s.slabMiddleWidth + s.slabInnerWidth;
	const double eastWidth = s.slabOuterWidth + s.slabMiddleWidth + s.eastInnerSlabWidth;
	l.east = LayoutPteron (s, PeristyleSide::Front, s.eastBeamCount, eastWidth, l.ringX, R);
	l.west = LayoutPteron (s, PeristyleSide::Back, s.westBeamCount, westWidth, l.ringX, R);
	const std::pair<const char *, const PteronCeilingLayout *> sides[] = {{"eastBeamCount", &l.east},
	                                                                      {"westBeamCount", &l.west}};
	for (const auto &[field, side] : sides)
		if (!(static_cast<float> (side->beamAxes.back () + halfBeam) < static_cast<float> (l.ringX)))
			Fail (field, "porte la face exterieure de la poutre extreme au contact de la face interieure de l'anneau ou "
			             "au-dela");
	if (!(s.slabLength < s.beamSpacing))
		Fail ("slabLength", "atteint le pas des poutres : deux dalles voisines se touchent");
	if (!(s.slabLength > s.beamSpacing - s.beamWidth))
		Fail ("slabLength", "ne depasse pas le vide entre deux poutres : les dalles ne portent pas sur les poutres");

	const std::pair<const char *, ThranosFaces> thranos[] = {{"avant", eastThranos}, {"arriere", westThranos}};
	const double end = R - s.beamLength;
	for (const auto &[name, t] : thranos)
	{
		if (!(end >= t.inner))
			Fail ("beamLength", std::string ("porte le bout des poutres au-dela de la face interieure du thranos du porche ") + name);
		if (!(end < t.outer))
			Fail ("beamLength", std::string ("n'atteint pas le thranos du porche ") + name + " : le bout des poutres ne porte pas");
	}
	if (!(end + s.blockWidth < R - s.blockWidth))
		Fail ("blockWidth", "met les deux blocs d'une travee au contact, ou les recouvre");
	if (!(static_cast<float> (R - s.blockWidth) < static_cast<float> (R) &&
	      static_cast<float> (end) < static_cast<float> (end + s.blockWidth)))
		Fail ("blockWidth", "confond les deux faces d'un bloc une fois arrondies en float");
	for (const auto &[name, t] : thranos)
		if (!(end + s.blockWidth <= t.outer))
			Fail ("blockWidth", std::string ("porte le bloc du bout des poutres au-dela de la face exterieure du thranos du "
			                                 "porche ") + name);
	if (!(s.blockHeight <= s.beamHeight))
		Fail ("blockHeight", "depasse la hauteur des poutres");
	if (!(static_cast<float> (frieze.top) < static_cast<float> (frieze.top + s.blockHeight)))
		Fail ("blockHeight", "confond le pied et le dessus des blocs une fois arrondis en float");
	const std::pair<const char *, std::pair<double, double>> slabEnds[] = {
		{"eastInnerSlabWidth", {R - s.blockWidth - eastWidth, eastThranos.outer}},
		{"slabInnerWidth", {R - s.blockWidth - westWidth, westThranos.outer}}};
	for (const auto &[field, ends] : slabEnds)
		if (!(ends.first >= ends.second))
			Fail (field, "porte les dalles au-dela de la face exterieure du thranos du porche");

	l.beamFoot = frieze.top;
	l.beamTop = frieze.top + s.beamHeight;
	l.blockTop = frieze.top + s.blockHeight;
	l.slabTop = l.beamTop + s.slabThickness;
	if (!(s.cofferFloor < s.cofferOpening))
		Fail ("cofferFloor", "atteint l'ouverture des caissons : pas de cadre");
	if (!SlabLayersDistinctInFloat (l.beamTop, l.slabTop, s.cofferDepth))
		Fail ("cofferDepth", "atteint l'epaisseur des dalles, ou confond deux cotes des ressauts, en float");
	l.cofferFrame = (s.cofferOpening - s.cofferFloor) / 2.0;
	l.cofferPitchX = (s.slabLength - s.cofferOpening - 2.0 * s.cofferMargin) / static_cast<double> (s.cofferRows - 1);
	if (!(l.cofferPitchX > s.cofferOpening))
		Fail ("cofferMargin", "ne laisse pas de plein entre deux caissons d'une dalle");
	for (const PteronCeilingLayout *side : {&l.east, &l.west})
		if (!(side->cofferPitchY > s.cofferOpening))
			Fail ("cofferColumns", std::string ("ne laisse pas de plein entre deux caissons en travers du pteron ") +
			                           (side->side == PeristyleSide::Front ? "avant" : "arriere"));
	for (const PteronCeilingLayout *side : {&l.east, &l.west})
	{
		std::vector<CofferAxis> axes {CofferAxisOf (side->slabY[0], side->slabY[1], side->slabY[0], side->slabY[1],
		                                            static_cast<int> (s.cofferColumns), CoffersOf (s, side->cofferPitchY))};
		for (const std::array<double, 2> &slab : side->slabs)
			axes.push_back (CofferAxisOf (slab[0], slab[1], slab[0], slab[1], static_cast<int> (s.cofferRows),
			                              CoffersOf (s, l.cofferPitchX)));
		for (const CofferAxis &axis : axes)
			if (const char *field = CollapsedField (axis))
				Fail (field, "confond deux lignes de la grille des caissons une fois arrondies en float");
	}

	for (PteronCeilingLayout *side : {&l.east, &l.west})
		side->pocket = {-l.ringX, l.ringX, side->beams[0], side->beams[1], l.slabTop};
	if (s.flanks)
		l.flanks = LayoutFlanks (*s.flanks, frieze, l.ringX, end);
	if (s.porches)
		l.porches = LayoutPorches (*s.porches, frieze, end, l.flanks);
	return l;
}

std::vector<PteronCeilingPiece> BuildGreekPteronCeilingPieces (const PteronCeilingSettings &s, const PteronCeilingsLayout &l)
{
	if (l.east.beamAxes.empty () || l.west.beamAxes.empty ())
		throw std::invalid_argument ("Plafonds des pteras : disposition vide (LayoutGreekPteronCeilings)");
	const double halfBeam = s.beamWidth / 2.0;
	std::vector<PteronCeilingPiece> pieces;
	pieces.reserve (4 * (l.east.beamAxes.size () + l.west.beamAxes.size ()) + 10);
	using E = PteronCeilingElement;
	for (const PteronCeilingLayout *side : {&l.east, &l.west})
	{
		const auto add = [&pieces, side] (E element, std::size_t index, std::unique_ptr<Mesh> mesh) {
			pieces.push_back ({element, side->side, static_cast<int> (index), std::move (mesh)});
		};
		for (std::size_t k = 0; k < side->beamAxes.size (); ++k)
			add (E::Beam, k,
			     detail::BoxMesh (side->beamAxes[k] - halfBeam, side->beamAxes[k] + halfBeam, side->beams[0], side->beams[1],
			                      l.beamFoot, l.beamTop));
		for (std::size_t b = 0; b < side->bays.size (); ++b)
		{
			const std::array<double, 2> &bay = side->bays[b];
			add (E::Block, 2 * b,
			     detail::BoxMesh (bay[0], bay[1], side->ringBlocks[0], side->ringBlocks[1], l.beamFoot, l.blockTop));
			add (E::Block, 2 * b + 1,
			     detail::BoxMesh (bay[0], bay[1], side->porchBlocks[0], side->porchBlocks[1], l.beamFoot, l.blockTop));
		}
		const CofferAxis across = CofferAxisOf (side->slabY[0], side->slabY[1], side->slabY[0], side->slabY[1],
		                                        static_cast<int> (s.cofferColumns), CoffersOf (s, side->cofferPitchY));
		for (std::size_t b = 0; b < side->slabs.size (); ++b)
		{
			const std::array<double, 2> &slab = side->slabs[b];
			const CofferAxis along = CofferAxisOf (slab[0], slab[1], slab[0], slab[1], static_cast<int> (s.cofferRows),
			                                       CoffersOf (s, l.cofferPitchX));
			add (E::Slab, b, SlabMesh (along, across, l.beamTop, l.slabTop, s.cofferDepth));
		}
	}
	if (s.flanks && l.flanks)
	{
		const PteronFlanksLayout &f = *l.flanks;
		for (const PteronFlankLayout *side : {&f.left, &f.right})
		{
			pieces.push_back ({E::Block, side->side, 0,
			                   detail::BoxMesh (side->block[0], side->block[1], f.y[0], f.y[1], f.blockFoot, f.blockTop)});
			const std::array<CofferAxis, 2> axes = FlankAxes (*s.flanks, f, *side);
			pieces.push_back ({E::Slab, side->side, 0, SlabMesh (axes[0], axes[1], f.blockTop, f.slabTop, s.flanks->cofferDepth)});
		}
	}
	if (s.porches && l.porches)
	{
		const PorchCeilingsLayout &p = *l.porches;
		const double porchHalfBeam = s.porches->beamWidth / 2.0;
		for (const PorchCeilingLayout *porch : {&p.front, &p.back})
		{
			const auto add = [&pieces, porch] (E element, std::size_t index, std::unique_ptr<Mesh> mesh) {
				pieces.push_back ({element, porch->side, static_cast<int> (index), std::move (mesh)});
			};
			for (std::size_t k = 0; k < p.beamAxes.size (); ++k)
				add (E::PorchBeam, k,
				     detail::BoxMesh (p.beamAxes[k] - porchHalfBeam, p.beamAxes[k] + porchHalfBeam, porch->beams[0],
				                      porch->beams[1], p.beamFoot, p.beamTop));
			const std::array<double, 2> *halves[] = {&p.leftHalfBeam, &p.rightHalfBeam};
			for (std::size_t h = 0; h < 2; ++h)
				add (E::PorchHalfBeam, h,
				     detail::BoxMesh ((*halves[h])[0], (*halves[h])[1], porch->beams[0], porch->beams[1], p.beamFoot, p.beamTop));
			for (std::size_t b = 0; b < p.slabs.size (); ++b)
			{
				const std::array<CofferAxis, 2> axes = PorchAxes (*s.porches, *porch, p.slabs[b]);
				add (E::PorchSlab, b, SlabMesh (axes[0], axes[1], p.beamTop, p.slabTop, s.porches->cofferDepth));
			}
		}
	}
	return pieces;
}

} // namespace classical
} // namespace cgarchi
