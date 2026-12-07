#include <cgarchi/classical_greek_naos_colonnade.h>

#include <algorithm>
#include <array>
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
	throw std::invalid_argument ("Interieur : 'naosColonnade." + field + "' " + rule);
}

// Une longueur est dans [FLT_MIN, kKrepisMaxLength], comme celles du plan (CG-1).
void RequireLength (const std::string &field, double value)
{
	if (!(std::isfinite (value) && value > 0.0))
		Fail (field, "n'est pas une longueur finie > 0");
	if (!(value >= static_cast<double> (FLT_MIN) && value <= kKrepisMaxLength))
		Fail (field, "est hors de la plage des longueurs representables en float");
}

void RequireCount (const std::string &field, std::size_t count, std::size_t least)
{
	if (count < least)
		Fail (field, least == 1 ? "compte moins d'une colonne" : "compte moins de deux colonnes");
	if (count > kNaosColonnadeMaxColumns)
		Fail (field, "compte plus de kNaosColonnadeMaxColumns colonnes");
}

GreekDoricColumnHalfExtents ExtentsOf (const GreekDoricColumnSettings &column, const char *field)
{
	try
	{
		return ComputeGreekDoricColumnHalfExtents (column);
	}
	catch (const std::invalid_argument &e)
	{
		Fail (field, std::string ("est refusee : ") + e.what ());
	}
}

// Axes des flancs, d'avant en arriere : premier axe depuis le nu du mur avant, intervalles du milieu, dernier
// intervalle (PA-35, PA-36). Sommes successives, sans produit.
std::vector<double> FlankAxes (const NaosColonnadeFlankSettings &f, double wallFace)
{
	std::vector<double> ys (f.columnCount);
	ys[0] = wallFace + f.firstAxis;
	for (std::size_t k = 1; k + 1 < f.columnCount; ++k)
		ys[k] = ys[k - 1] + f.meanSpacing;
	ys[f.columnCount - 1] = ys[f.columnCount - 2] + f.backSpacing;
	return ys;
}

// Somme des intervalles du milieu du fond, sans produit.
double BackMiddle (const NaosColonnadeBackSettings &b)
{
	double total = 0.0;
	for (std::size_t k = 1; k < b.columnCount; ++k)
		total = total + b.meanSpacing;
	return total;
}

// Axes du fond, de gauche a droite, colonnes d'angle exclues : moitie gauche par sommes depuis -a, moitie droite
// opposee, colonne du milieu a 0 si le compte est impair (PA-36).
std::vector<double> BackAxes (const NaosColonnadeBackSettings &b, double a, double end)
{
	const std::size_t n = b.columnCount;
	std::vector<double> xs (n);
	double x = -a + end;
	for (std::size_t k = 0; k < n / 2; ++k)
	{
		xs[k] = x;
		xs[n - 1 - k] = -x;
		x = x + b.meanSpacing;
	}
	if (n % 2 == 1)
		xs[n / 2] = 0.0;
	return xs;
}

// Architrave en PI de demi-largeur h sur les axes X = -+a jusqu'a la rangee yLast, entre les murs du naos :
// faces exterieures des flancs en deca des murs longs, faces interieures au-dela de l'axe longitudinal, face
// arriere du fond devant le mur arriere, face avant du fond (yLast - h) derriere le nu arriere du mur avant, d'ou
// partent les flancs ; sans cette derniere, le profil des flancs n'est plus simple.
bool ArchitraveWithinNaos (const CellaNaos &naos, double a, double yLast, double h)
{
	return a + h < naos.inner && a - h > 0.0 && yLast + h < naos.back && yLast - h > naos.front;
}

using detail::PiPrisms;

} // namespace

NaosColonnadeLayout LayoutGreekNaosColonnade (const NaosColonnadeSettings &settings, const CellaPlanLayout &plan)
{
	if (plan.steps.empty () || plan.crossWalls.empty ())
		throw std::invalid_argument ("Interieur : disposition vide (sans degre ou sans mur transversal) : elle vient de "
		                             "LayoutGreekCellaPlan");
	const NaosColonnadeFlankSettings &flank = settings.flank;
	const NaosColonnadeBackSettings &back = settings.back;
	RequireCount ("flank.columnCount", flank.columnCount, 2);
	RequireCount ("back.columnCount", back.columnCount, 1);
	RequireLength ("axisSpan", settings.axisSpan);
	RequireLength ("flank.firstAxis", flank.firstAxis);
	if (flank.columnCount >= 3)
		RequireLength ("flank.meanSpacing", flank.meanSpacing);
	RequireLength ("flank.backSpacing", flank.backSpacing);
	if (back.columnCount >= 2)
		RequireLength ("back.meanSpacing", back.meanSpacing);
	RequireLength ("lowerArchitraveHeight", settings.lowerArchitraveHeight);
	RequireLength ("lowerArchitraveSoffit", settings.lowerArchitraveSoffit);
	RequireLength ("upperArchitraveHeight", settings.upperArchitraveHeight);
	RequireLength ("upperArchitraveSoffit", settings.upperArchitraveSoffit);
	if (settings.thranosHeight)
		RequireLength ("thranosHeight", *settings.thranosHeight);

	NaosColonnadeLayout l;
	l.naos = plan.naos;
	l.lowerExtents = ExtentsOf (settings.lowerColumn, "lowerColumn");
	l.upperExtents = ExtentsOf (settings.upperColumn, "upperColumn");

	const CellaNaos &naos = l.naos;
	l.axisX = settings.axisSpan / 2.0;
	l.backEndSpacing = (settings.axisSpan - BackMiddle (back)) / 2.0;
	if (!(l.backEndSpacing > 0.0))
		Fail ("back.meanSpacing", "et 'naosColonnade.axisSpan' ne ferment pas le fond : les intervalles du milieu "
		                          "occupent tout l'ecart des flancs ou davantage");
	l.flankAxes = FlankAxes (flank, naos.front);
	l.backAxes = BackAxes (back, l.axisX, l.backEndSpacing);
	const double yLast = l.flankAxes.back ();

	const double e = std::max (l.lowerExtents.overall, l.upperExtents.overall);
	if (!(l.axisX + e < naos.inner))
		Fail ("axisSpan", "met une colonne des flancs au contact d'un mur long ou au-dela");
	if (!(l.flankAxes.front () - e > naos.front))
		Fail ("flank.firstAxis", "met la premiere colonne des flancs au contact du mur avant ou au-dela");
	if (!(yLast + e < naos.back))
		Fail ("flank.backSpacing", "met la rangee du fond au contact du mur arriere ou au-dela");
	if (flank.columnCount >= 3 && !(flank.meanSpacing > e + e))
		Fail ("flank.meanSpacing", "met deux colonnes voisines au contact");
	if (!(flank.backSpacing > e + e))
		Fail ("flank.backSpacing", "met deux colonnes voisines au contact");
	if (back.columnCount >= 2 && !(back.meanSpacing > e + e))
		Fail ("back.meanSpacing", "met deux colonnes voisines au contact");
	if (!(l.backEndSpacing > e + e))
		Fail ("axisSpan", "met une colonne du fond au contact d'une colonne d'angle");

	l.lowerHalfSoffit = settings.lowerArchitraveSoffit / 2.0;
	l.upperHalfSoffit = settings.upperArchitraveSoffit / 2.0;
	if (!ArchitraveWithinNaos (naos, l.axisX, yLast, l.lowerHalfSoffit))
		Fail ("lowerArchitraveSoffit", "met l'architrave intermediaire au contact d'un mur long, du mur avant ou du "
		                               "mur arriere, ou "
		                               "au-dela de l'axe longitudinal");
	if (!ArchitraveWithinNaos (naos, l.axisX, yLast, l.upperHalfSoffit))
		Fail ("upperArchitraveSoffit", "met l'architrave superieure au contact d'un mur long, du mur avant ou du "
		                               "mur arriere, ou "
		                               "au-dela de l'axe longitudinal");
	if (!(l.upperExtents.foot < l.lowerHalfSoffit))
		Fail ("upperColumn", "pose le pied des colonnes superieures au bord du dessus de l'architrave intermediaire "
		                     "('naosColonnade.lowerArchitraveSoffit') ou au-dela");

	l.lowerFoot = plan.floor;
	l.lowerArchitraveFoot = static_cast<double> (static_cast<float> (settings.lowerColumn.height)) + l.lowerFoot;
	l.upperFoot = l.lowerArchitraveFoot + settings.lowerArchitraveHeight;
	l.upperArchitraveFoot = static_cast<double> (static_cast<float> (settings.upperColumn.height)) + l.upperFoot;
	l.upperArchitraveTop = l.upperArchitraveFoot + settings.upperArchitraveHeight;
	l.thranos = settings.thranosHeight.has_value ();
	l.top = l.thranos ? l.upperArchitraveTop + *settings.thranosHeight : l.upperArchitraveTop;

	l.columns.reserve (2 * (2 * l.flankAxes.size () + l.backAxes.size ()));
	for (const NaosColonnadeStorey storey : {NaosColonnadeStorey::Lower, NaosColonnadeStorey::Upper})
	{
		const double z = storey == NaosColonnadeStorey::Lower ? l.lowerFoot : l.upperFoot;
		for (std::size_t k = 0; k < l.flankAxes.size (); ++k)
			l.columns.push_back ({storey, PeristyleSide::Left, static_cast<int> (k), -l.axisX, l.flankAxes[k], z});
		for (std::size_t j = 0; j < l.backAxes.size (); ++j)
			l.columns.push_back ({storey, PeristyleSide::Back, static_cast<int> (j), l.backAxes[j], yLast, z});
		for (std::size_t k = 0; k < l.flankAxes.size (); ++k)
			l.columns.push_back ({storey, PeristyleSide::Right, static_cast<int> (k), l.axisX, l.flankAxes[k], z});
	}
	return l;
}

std::vector<NaosColonnadePiece> BuildGreekNaosColonnadePieces (const NaosColonnadeLayout &layout)
{
	if (layout.flankAxes.empty ())
		throw std::invalid_argument ("Interieur : colonnade vide (sans axe de flanc) : elle vient de "
		                             "LayoutGreekNaosColonnade");
	const double a = layout.axisX;
	const double yE = layout.naos.front;
	const double yW = layout.flankAxes.back ();
	const PeristyleSide sides[3] = {PeristyleSide::Left, PeristyleSide::Right, PeristyleSide::Back};
	struct Row
	{
		NaosColonnadeElement element;
		double h, z0, z1;
	};
	std::vector<Row> rows = {
		{NaosColonnadeElement::LowerArchitrave, layout.lowerHalfSoffit, layout.lowerArchitraveFoot, layout.upperFoot},
		{NaosColonnadeElement::UpperArchitrave, layout.upperHalfSoffit, layout.upperArchitraveFoot, layout.upperArchitraveTop}};
	if (layout.thranos)
		rows.push_back ({NaosColonnadeElement::Thranos, layout.upperHalfSoffit, layout.upperArchitraveTop, layout.top});
	std::vector<NaosColonnadePiece> pieces;
	pieces.reserve (3 * rows.size ());
	for (const Row &row : rows)
	{
		std::array<std::unique_ptr<Mesh>, 3> pi = PiPrisms (a, yE, yW, row.h, row.h, row.z0, row.z1);
		for (std::size_t k = 0; k < 3; ++k)
			pieces.push_back ({row.element, sides[k], std::move (pi[k])});
	}
	return pieces;
}

} // namespace classical
} // namespace cgarchi
