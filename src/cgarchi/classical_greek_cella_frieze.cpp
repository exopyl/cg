#include <cgarchi/classical_greek_cella_frieze.h>

#include <cfloat>
#include <cmath>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include <cgarchi/classical_greek_prism_detail.h>
#include "mesh.h"

namespace cgarchi
{
namespace classical
{

namespace
{

[[noreturn]] void Fail (const std::string &field, const std::string &rule)
{
	throw std::invalid_argument ("Cella : 'prostylePorches.frieze." + field + "' " + rule);
}

// Une hauteur est dans [FLT_MIN, kKrepisMaxLength], comme les longueurs du plan et des porches (CG-1).
void RequireLength (const std::string &field, double value)
{
	if (!(std::isfinite (value) && value > 0.0))
		Fail (field, "n'est pas une longueur finie > 0");
	if (!(value >= static_cast<double> (FLT_MIN) && value <= kKrepisMaxLength))
		Fail (field, "est hors de la plage des longueurs representables en float");
}

// Les porches copient du plan les bouts des retours (nus des murs extremes), les faces des antes et le sol des
// colonnes ; leur architrave pose sur le dessus des murs (en float) et ses poutres de facade restent devant les antes.
bool PorchesOfPlan (const CellaPlanLayout &plan, const ProstylePorchesLayout &porches)
{
	if (!plan.antae)
		return false;
	const CellaPlanAntaeLayout &antae = *plan.antae;
	if (!(porches.front.returnEnd == plan.crossWalls.front ().front &&
	      porches.back.returnEnd == plan.crossWalls.back ().back && porches.returnInner == antae.inner &&
	      porches.returnOuter == antae.outer))
		return false;
	if (!(static_cast<float> (porches.foot) == static_cast<float> (plan.wallTop)))
		return false;
	if (!(porches.front.inner < antae.frontFace && porches.back.inner > antae.backFace))
		return false;
	for (const ProstylePorchColumn &c : porches.columns)
		if (!(c.z == plan.floor))
			return false;
	return true;
}

using detail::BoxMesh;

} // namespace

CellaFriezeLayout LayoutGreekCellaFrieze (const CellaFriezeSettings &settings, const CellaPlanLayout &plan,
                                          const ProstylePorchesLayout &porches)
{
	if (plan.steps.empty () || plan.crossWalls.empty ())
		throw std::invalid_argument ("Cella : disposition vide (sans degre ou sans mur transversal) : elle vient de "
		                             "LayoutGreekCellaPlan");
	if (porches.columns.empty ())
		throw std::invalid_argument ("Cella : porches vides (sans colonne) : ils viennent de LayoutGreekProstylePorches");
	if (!PorchesOfPlan (plan, porches))
		throw std::invalid_argument ("Cella : porches prostyles d'une autre disposition du plan (antes ou nus des murs "
		                             "extremes differents) : la frise pose sur les deux");
	RequireLength ("wallArchitraveHeight", settings.wallArchitraveHeight);
	RequireLength ("friezeHeight", settings.friezeHeight);
	RequireLength ("thranosHeight", settings.thranosHeight);
	if (!(static_cast<float> (plan.wallTop + settings.wallArchitraveHeight) == static_cast<float> (porches.top)))
		Fail ("wallArchitraveHeight", "place le dessus de l'assise des murs ailleurs qu'au dessus de l'architrave des "
		                              "porches, en float : la frise ne peut poser a la fois sur l'une et sur l'autre");

	CellaFriezeLayout layout;
	layout.front = {porches.front.outer, porches.front.inner, porches.front.returnEnd};
	layout.back = {porches.back.outer, porches.back.inner, porches.back.returnEnd};
	layout.returnInner = porches.returnInner;
	layout.returnOuter = porches.returnOuter;
	layout.wallInner = plan.naos.inner;
	layout.wallOuter = plan.naos.outer;
	layout.wallTop = plan.wallTop;
	layout.architraveTop = porches.top;
	layout.friezeTop = layout.architraveTop + settings.friezeHeight;
	layout.top = layout.friezeTop + settings.thranosHeight;
	layout.crossWalls.reserve (plan.crossWalls.size ());
	for (const CellaPlanCrossWall &c : plan.crossWalls)
		layout.crossWalls.push_back ({c.front, c.back});
	return layout;
}

std::vector<CellaFriezePiece> BuildGreekCellaFriezePieces (const CellaFriezeLayout &layout)
{
	if (!(layout.front.returnEnd < layout.back.returnEnd))
		throw std::invalid_argument ("Cella : frise vide (bouts des flancs dans le desordre) : elle vient de "
		                             "LayoutGreekCellaFrieze");
	const double ri = layout.returnInner;
	const double ro = layout.returnOuter;
	const double wi = layout.wallInner;
	const double wo = layout.wallOuter;
	const CellaFriezePorch &f = layout.front;
	const CellaFriezePorch &b = layout.back;
	std::vector<CellaFriezePiece> pieces;
	pieces.reserve (18 + layout.crossWalls.size ());
	const auto add = [&pieces] (CellaFriezeCourse course, CellaFriezeSegment segment, PeristyleSide side, int index,
	                            std::unique_ptr<Mesh> mesh) {
		pieces.push_back ({course, segment, side, index, std::move (mesh)});
	};
	using Course = CellaFriezeCourse;
	using Segment = CellaFriezeSegment;
	add (Course::WallArchitrave, Segment::Wall, PeristyleSide::Left, 0,
	     BoxMesh (-wo, -wi, f.returnEnd, b.returnEnd, layout.wallTop, layout.architraveTop));
	add (Course::WallArchitrave, Segment::Wall, PeristyleSide::Right, 0,
	     BoxMesh (wi, wo, f.returnEnd, b.returnEnd, layout.wallTop, layout.architraveTop));
	for (const auto &[course, z0, z1] : {std::tuple<Course, double, double> {Course::Frieze, layout.architraveTop, layout.friezeTop},
	                                     std::tuple<Course, double, double> {Course::Thranos, layout.friezeTop, layout.top}})
	{
		// Avant : facade de outer (Y le plus petit) a inner, retours de inner au nu avant du premier mur ; arriere
		// symetrique ; flancs d'un bout des retours a l'autre.
		add (course, Segment::Facade, PeristyleSide::Front, 0, BoxMesh (-ro, ro, f.outer, f.inner, z0, z1));
		add (course, Segment::Return, PeristyleSide::Front, 0, BoxMesh (-ro, -ri, f.inner, f.returnEnd, z0, z1));
		add (course, Segment::Return, PeristyleSide::Front, 1, BoxMesh (ri, ro, f.inner, f.returnEnd, z0, z1));
		add (course, Segment::Facade, PeristyleSide::Back, 0, BoxMesh (-ro, ro, b.inner, b.outer, z0, z1));
		add (course, Segment::Return, PeristyleSide::Back, 0, BoxMesh (-ro, -ri, b.returnEnd, b.inner, z0, z1));
		add (course, Segment::Return, PeristyleSide::Back, 1, BoxMesh (ri, ro, b.returnEnd, b.inner, z0, z1));
		add (course, Segment::Wall, PeristyleSide::Left, 0, BoxMesh (-wo, -wi, f.returnEnd, b.returnEnd, z0, z1));
		add (course, Segment::Wall, PeristyleSide::Right, 0, BoxMesh (wi, wo, f.returnEnd, b.returnEnd, z0, z1));
	}
	for (std::size_t i = 0; i < layout.crossWalls.size (); ++i)
	{
		const CellaFriezeCrossWall &c = layout.crossWalls[i];
		add (Course::RaisedWall, Segment::CrossWall, PeristyleSide::Front, static_cast<int> (i),
		     BoxMesh (-wi, wi, c.front, c.back, layout.wallTop, layout.top));
	}
	return pieces;
}

} // namespace classical
} // namespace cgarchi
