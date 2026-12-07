#include <cgarchi/classical_greek_prostyle_porches.h>

#include <cfloat>
#include <cmath>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>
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
	throw std::invalid_argument ("Cella : 'prostylePorches." + field + "' " + rule);
}

std::string Quoted (const std::string &field)
{
	return "'prostylePorches." + field + "'";
}

// Une longueur est dans [FLT_MIN, kKrepisMaxLength], comme celles du plan (CG-1).
void RequireLength (const std::string &field, double value)
{
	if (!(std::isfinite (value) && value > 0.0))
		Fail (field, "n'est pas une longueur finie > 0");
	if (!(value >= static_cast<double> (FLT_MIN) && value <= kKrepisMaxLength))
		Fail (field, "est hors de la plage des longueurs representables en float");
}

void RequireShape (const ProstylePorchSettings &p, const std::string &name)
{
	if (p.columnCount < 2)
		Fail (name + ".columnCount", "compte moins de deux colonnes");
	if (p.columnCount > kProstylePorchMaxColumns)
		Fail (name + ".columnCount", "compte plus de kProstylePorchMaxColumns colonnes");
}

// meanSpacing n'est lu qu'a partir de quatre colonnes : il n'est controle qu'alors.
void RequireLengths (const ProstylePorchSettings &p, const std::string &name)
{
	RequireLength (name + ".endSpacing", p.endSpacing);
	if (p.columnCount >= 4)
		RequireLength (name + ".meanSpacing", p.meanSpacing);
	RequireLength (name + ".axisPosition", p.axisPosition);
}

// Intervalle k (de 0 a columnCount - 2) d'axe a axe : endSpacing aux deux bouts, meanSpacing entre eux (PA-20).
double Spacing (const ProstylePorchSettings &p, std::size_t k)
{
	return (k == 0 || k + 2 == p.columnCount) ? p.endSpacing : p.meanSpacing;
}

// Axes de gauche a droite, rangee symetrique par construction : moitie gauche par sommes des intervalles depuis
// -total / 2, moitie droite opposee, axe du milieu a 0 si le compte est impair.
std::vector<double> ColumnAxes (const ProstylePorchSettings &p)
{
	const std::size_t n = p.columnCount;
	double total = 0.0;
	for (std::size_t k = 0; k + 1 < n; ++k)
		total = total + Spacing (p, k);
	std::vector<double> xs (n);
	double x = -total / 2.0;
	for (std::size_t k = 0; k < n / 2; ++k)
	{
		xs[k] = x;
		xs[n - 1 - k] = -x;
		x = x + Spacing (p, k);
	}
	if (n % 2 == 1)
		xs[n / 2] = 0.0;
	return xs;
}

// Bout de la cella ou pose un porche, le long de Y : face du degre superieur, face des antes, nu du mur transversal
// extreme ; `front` pour le bout avant (Y < 0). Les distances depuis `stepFace` croissent vers la cella.
struct PorchEnd
{
	bool front = true;
	double stepFace = 0.0, antaFace = 0.0, wallFace = 0.0;
};

double Inward (const PorchEnd &end, double distance)
{
	return end.front ? end.stepFace + distance : end.stepFace - distance;
}

struct PlacedPorch
{
	ProstylePorchLayout layout;
	std::vector<double> axes;   // X des axes, de gauche a droite
};

// Porche place et ses gardes.
PlacedPorch PlacePorch (const ProstylePorchSettings &p, const std::string &name, double depth, const PorchEnd &end,
                        const CellaPlanLayout &plan)
{
	PlacedPorch placed;
	ProstylePorchLayout &porch = placed.layout;
	try
	{
		porch.columnExtents = ComputeGreekDoricColumnHalfExtents (p.column);
	}
	catch (const std::invalid_argument &e)
	{
		Fail (name + ".column", std::string ("est refusee : ") + e.what ());
	}
	const GreekDoricColumnHalfExtents &e = porch.columnExtents;
	if (!(static_cast<float> (static_cast<double> (static_cast<float> (p.column.height)) + plan.floor) ==
	      static_cast<float> (plan.wallTop)))
		Fail (name + ".column.height", "place le sommet des abaques ailleurs qu'au dessus des murs, en float : "
		                               "l'architrave ne peut poser a la fois sur les colonnes et sur les antes");
	if (!(p.endSpacing > e.overall + e.overall))
		Fail (name + ".endSpacing", "met deux colonnes voisines au contact");
	if (p.columnCount >= 4 && !(p.meanSpacing > e.overall + e.overall))
		Fail (name + ".meanSpacing", "met deux colonnes voisines au contact");
	placed.axes = ColumnAxes (p);
	if (!(placed.axes.back () + e.foot < plan.steps.back ().halfWidth))
		Fail (name + ".endSpacing", std::string (p.columnCount >= 4 ? "et " + Quoted (name + ".meanSpacing") + " posent" : "pose") +
		                                " le pied d'une colonne d'angle au bord du degre superieur ou au-dela");
	const double toAntae = end.front ? end.antaFace - end.stepFace : end.stepFace - end.antaFace;
	if (!(p.axisPosition > e.foot))
		Fail (name + ".axisPosition", "pose le pied des colonnes au bord du degre superieur ou au-dela");
	if (!(p.axisPosition + e.overall < toAntae))
		Fail (name + ".axisPosition", "met une colonne au contact des antes ou au-dela");
	const double half = depth / 2.0;
	if (!(p.axisPosition + half < toAntae))
		Fail ("architraveDepth", "et " + Quoted (name + ".axisPosition") +
		                            " portent le dos de la poutre de facade contre les antes ou au-dela");
	porch.axis = Inward (end, p.axisPosition);
	porch.outer = end.front ? porch.axis - half : porch.axis + half;
	porch.inner = end.front ? porch.axis + half : porch.axis - half;
	porch.returnEnd = end.wallFace;
	return placed;
}

using detail::BoxMesh;

} // namespace

ProstylePorchesLayout LayoutGreekProstylePorches (const ProstylePorchesSettings &settings, const CellaPlanLayout &plan)
{
	if (plan.steps.empty () || plan.crossWalls.empty ())
		throw std::invalid_argument ("Cella : disposition vide (sans degre ou sans mur transversal) : elle vient de "
		                             "LayoutGreekCellaPlan");
	if (!plan.antae)
		throw std::invalid_argument ("Cella : porches prostyles sans antes ('cellaPlan.antae') : les retours de "
		                             "l'architrave posent sur les antes");
	RequireShape (settings.front, "front");
	RequireShape (settings.back, "back");
	RequireLengths (settings.front, "front");
	RequireLengths (settings.back, "back");
	RequireLength ("architraveHeight", settings.architraveHeight);
	RequireLength ("architraveDepth", settings.architraveDepth);

	const CellaPlanAntaeLayout &antae = *plan.antae;
	const CellaPlanStep &top = plan.steps.back ();
	ProstylePorchesLayout layout;
	layout.foot = static_cast<double> (static_cast<float> (settings.front.column.height)) + plan.floor;
	layout.top = layout.foot + settings.architraveHeight;
	layout.returnInner = antae.inner;
	layout.returnOuter = antae.outer;
	const PlacedPorch front = PlacePorch (settings.front, "front", settings.architraveDepth,
	                                      {true, top.front, antae.frontFace, plan.crossWalls.front ().front}, plan);
	const PlacedPorch back = PlacePorch (settings.back, "back", settings.architraveDepth,
	                                     {false, top.back, antae.backFace, plan.crossWalls.back ().back}, plan);
	layout.front = front.layout;
	layout.back = back.layout;
	for (const auto *placed : {&front, &back})
	{
		const PeristyleSide side = placed == &front ? PeristyleSide::Front : PeristyleSide::Back;
		for (std::size_t k = 0; k < placed->axes.size (); ++k)
			layout.columns.push_back ({side, static_cast<int> (k), placed->axes[k], placed->layout.axis, plan.floor});
	}
	layout.porchEntablature = {layout.front.outer, layout.front.inner, layout.back.inner, layout.back.outer,
	                           layout.returnOuter, layout.top, layout.top};
	return layout;
}

std::vector<ProstylePorchPiece> BuildGreekProstylePorchPieces (const ProstylePorchesLayout &layout)
{
	if (layout.columns.empty ())
		throw std::invalid_argument ("Cella : porches vides (sans colonne) : ils viennent de LayoutGreekProstylePorches");
	const double wi = layout.returnInner;
	const double wo = layout.returnOuter;
	const double z0 = layout.foot;
	const double z1 = layout.top;
	std::vector<ProstylePorchPiece> pieces;
	pieces.reserve (6);
	const auto add = [&pieces] (ProstylePorchElement element, PeristyleSide side, int index, std::unique_ptr<Mesh> mesh) {
		pieces.push_back ({element, side, index, std::move (mesh)});
	};
	// Avant : facade de outer (Y le plus petit) a inner, retours de inner au nu avant du premier mur.
	const ProstylePorchLayout &f = layout.front;
	add (ProstylePorchElement::FacadeArchitrave, PeristyleSide::Front, 0, BoxMesh (-wo, wo, f.outer, f.inner, z0, z1));
	add (ProstylePorchElement::ReturnArchitrave, PeristyleSide::Front, 0, BoxMesh (-wo, -wi, f.inner, f.returnEnd, z0, z1));
	add (ProstylePorchElement::ReturnArchitrave, PeristyleSide::Front, 1, BoxMesh (wi, wo, f.inner, f.returnEnd, z0, z1));
	// Arriere : retours du nu arriere du dernier mur a inner, facade de inner a outer (Y le plus grand).
	const ProstylePorchLayout &b = layout.back;
	add (ProstylePorchElement::FacadeArchitrave, PeristyleSide::Back, 0, BoxMesh (-wo, wo, b.inner, b.outer, z0, z1));
	add (ProstylePorchElement::ReturnArchitrave, PeristyleSide::Back, 0, BoxMesh (-wo, -wi, b.returnEnd, b.inner, z0, z1));
	add (ProstylePorchElement::ReturnArchitrave, PeristyleSide::Back, 1, BoxMesh (wi, wo, b.returnEnd, b.inner, z0, z1));
	return pieces;
}

} // namespace classical
} // namespace cgarchi
