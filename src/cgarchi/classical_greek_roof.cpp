#include <cgarchi/classical_greek_roof.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <cgarchi/classical_greek_entablature_detail.h>
#include <cgarchi/classical_greek_pediment_detail.h>
#include <cgarchi/classical_greek_roof_detail.h>
#include <cgarchi/classical_greek_section_detail.h>
#include <cgarchi/classical_mesh.h>
#include "mesh.h"

namespace cgarchi
{
namespace classical
{

namespace
{

const char *const kSection = "roof.sima.section";

[[noreturn]] void Fail (const std::string &field, const std::string &rule)
{
	throw std::invalid_argument ("Sima : '" + field + "' " + rule);
}

void PushTriangle (std::vector<std::array<unsigned, 3>> &triangles, unsigned a, unsigned b, unsigned c, bool reversed)
{
	if (reversed)
		triangles.push_back ({a, c, b});
	else
		triangles.push_back ({a, b, c});
}

// Cotes d'une sima dans le repere du fronton, par sommet de la section.
struct SimaFrame
{
	double xTop = 0.0;
	std::vector<double> depth, ridge, end;   // |y| ; z au faite ; z au bout
};

SimaFrame SimaFrameOf (const GreekSimaSettings &sima, const detail::RakingTop &top)
{
	SimaFrame f;
	f.xTop = top.xTop;
	const std::size_t n = sima.section.size ();
	f.depth.reserve (n);
	f.ridge.reserve (n);
	f.end.reserve (n);
	for (const RingSectionPoint &q : sima.section)
	{
		const double hs = detail::SlopeHeight (top, q.z);
		f.depth.push_back (detail::RakingDepth (top, q.u));
		f.ridge.push_back (top.ridge + hs);
		f.end.push_back (top.zBase + hs);
	}
	return f;
}

// Deux sommets voisins de la section confondus une fois arrondis en float, au faite ou au bout.
bool FloatCollapse (const SimaFrame &f)
{
	const std::size_t n = f.depth.size ();
	for (std::size_t k = 0; k < n; ++k)
	{
		const std::size_t j = (k + 1) % n;
		if (static_cast<float> (f.depth[k]) != static_cast<float> (f.depth[j]))
			continue;
		if (static_cast<float> (f.ridge[k]) == static_cast<float> (f.ridge[j]) ||
		    static_cast<float> (f.end[k]) == static_cast<float> (f.end[j]))
			return true;
	}
	return false;
}

// Lambda d'une facade : sommets de faite 0 .. n - 1, bout droit (x = +xTop)
// n .. 2n - 1, bout gauche 2n .. 3n - 1. Orientation de la corniche rampante :
// la face de bout, image affine (u, h) -> (|y|, z) de la section, est sortante
// retournee pour le bras droit du Front et le bras gauche du Back, comme la face
// de pied de la corniche.
std::unique_ptr<Mesh> SimaMesh (const SimaFrame &f, const std::vector<std::array<unsigned, 3>> &caps, bool back)
{
	const unsigned n = static_cast<unsigned> (f.depth.size ());
	std::vector<std::array<double, 3>> positions;
	positions.reserve (3 * static_cast<std::size_t> (n));
	std::vector<std::array<unsigned, 3>> triangles;
	triangles.reserve (6 * static_cast<std::size_t> (n) - 4);
	auto y = [&] (unsigned k) { return back ? f.depth[k] : -f.depth[k]; };
	for (unsigned k = 0; k < n; ++k)
		positions.push_back ({0.0, y (k), f.ridge[k]});
	for (const bool left : {false, true})
		for (unsigned k = 0; k < n; ++k)
			positions.push_back ({left ? -f.xTop : f.xTop, y (k), f.end[k]});
	for (const bool left : {false, true})
	{
		const unsigned end = left ? 2 * n : n;
		const bool reversed = back != left;
		for (unsigned k = 0; k < n; ++k)
		{
			const unsigned j = (k + 1) % n;
			PushTriangle (triangles, end + k, end + j, j, reversed);
			PushTriangle (triangles, end + k, j, k, reversed);
		}
		for (const std::array<unsigned, 3> &c : caps)
			PushTriangle (triangles, end + c[0], end + c[1], end + c[2], !reversed);
	}
	return MakeTriangleMesh (positions, triangles);
}

} // namespace

void detail::CheckSima (const GreekSimaSettings &sima, const CheckedPediment &pediment)
{
	const std::vector<RingSectionPoint> &s = sima.section;
	const std::size_t n = s.size ();
	if (n < 3)
		Fail (kSection, "compte " + std::to_string (n) + " sommet(s), au moins 3 attendus");
	for (std::size_t k = 0; k < n; ++k)
		if (!(std::isfinite (s[k].u) && std::isfinite (s[k].z)))
			Fail (std::string (kSection) + "[" + std::to_string (k) + "]", "n'est pas fini");
	if (!(s.front ().u == 0.0 && s.front ().z == 0.0))
		Fail (kSection, "doit commencer en (0, 0) : bas du dos, sur le lit");
	if (!(s[1].z == 0.0 && s[1].u > 0.0))
		Fail (kSection, "doit avoir un second sommet a h = 0 et u > 0 : avant du lit");
	if (!(s.back ().u == 0.0 && s.back ().z > 0.0))
		Fail (kSection, "doit finir en (0, h), h > 0 : haut du dos");
	for (std::size_t k = 2; k + 1 < n; ++k)
		if (!(s[k].u > 0.0 && s[k].z > 0.0))
			Fail (kSection, "a un sommet " + std::to_string (k) + " d'u <= 0 (au dos ou derriere) ou de h <= 0 (sur le lit "
			                "ou dessous)");
	for (std::size_t k = 0; k < n; ++k)
	{
		const RingSectionPoint &a = s[k], &b = s[(k + 1) % n];
		if (a.u == b.u && a.z == b.z)
			Fail (kSection, "a deux sommets consecutifs egaux, " + std::to_string (k) + " et " + std::to_string ((k + 1) % n));
	}
	// Simple, lit de (0, 0) vers u > 0, dos de (0, h) a (0, 0), autres sommets dans u > 0, h > 0 : sens direct.
	if (!detail::IsSimple (s))
		Fail (kSection, "n'est pas un polygone simple");
	const std::vector<RingSectionPoint> &raking = pediment.Settings ().rakingSection;
	const std::size_t m = raking.size ();
	const double topFront = raking[m - 2].z == raking[m - 1].z ? raking[m - 2].u : 0.0;
	if (!(s[1].u <= topFront))
		Fail (kSection, "met l'avant du lit au-dela du dessus plat de la corniche rampante (u " + std::to_string (topFront) +
		                ", avant-dernier sommet de 'pediment.rakingSection' a h = T)");
	double reach = 0.0;
	for (const RingSectionPoint &q : s)
		reach = std::max (reach, q.u);
	if (!(std::isfinite (sima.projection) && sima.projection == reach))
		Fail ("roof.sima.projection", "doit etre fini et egal au plus grand u de 'roof.sima.section'");
}

std::vector<std::unique_ptr<Mesh>> detail::BuildSimaPieces (const GreekSimaSettings &sima, const CheckedPediment &pediment,
                                                            const CheckedEntablature &entablature,
                                                            const PeristyleLayout &peristyle, double zFoot,
                                                            const std::function<void (const Mesh &)> &afterEach)
{
	CheckSima (sima, pediment);
	const RakingTop top = RakingTopOf (pediment, entablature, peristyle, zFoot);
	const SimaFrame f = SimaFrameOf (sima, top);
	// Lame : un sommet au-dessus du lit confondu en float avec le plan du lit, au faite ou au bout.
	for (std::size_t k = 0; k < sima.section.size (); ++k)
		if (sima.section[k].z > 0.0 && (static_cast<float> (f.ridge[k]) == static_cast<float> (top.ridge) ||
		                                static_cast<float> (f.end[k]) == static_cast<float> (top.zBase)))
			Fail (std::string (kSection) + "[" + std::to_string (k) + "]",
			      "met un sommet de h > 0 sur le plan du lit (dessus de la corniche rampante) une fois arrondi en float");
	if (FloatCollapse (f))
		throw std::invalid_argument ("Sima : sommets confondus en float : deux sommets voisins de 'roof.sima.section' se "
		                             "confondent une fois arrondis");
	std::vector<std::array<double, 2>> polygon;
	polygon.reserve (sima.section.size ());
	for (const RingSectionPoint &q : sima.section)
		polygon.push_back ({q.u, q.z});
	const std::vector<std::array<unsigned, 3>> caps = detail::EarClip (polygon);
	if (caps.size () + 2 != sima.section.size ())
		throw std::logic_error ("Sima : decoupe d'oreilles incomplete de la section");
	std::vector<std::unique_ptr<Mesh>> meshes;
	meshes.reserve (2);
	for (const bool back : {false, true})
	{
		meshes.push_back (SimaMesh (f, caps, back));
		if (afterEach)
			afterEach (*meshes.back ());
	}
	return meshes;
}

namespace
{

[[noreturn]] void FailTiles (const std::string &key, const std::string &rule)
{
	throw std::invalid_argument ("Couverture : 'roof.tiles." + key + "' " + rule);
}

bool InCount (int n, int low)
{
	return n >= low && n <= kRoofTileMaxCount;
}

// Pas des rangs de tuiles : antefixIntervals intervalles d'antefixes (flankSpacing / 4) pour tileRows rangs.
double TilePitch (const GreekRoofTileSettings &t, const PeristyleLayout &peristyle)
{
	return static_cast<double> (t.antefixIntervals) * (peristyle.flankSpacing / 4.0) / static_cast<double> (t.tileRows);
}

// Plan du tympan et du dos de la sima, |y| : l'expression du comble et de RakingDepth (u = 0).
double TympanumY (const PeristyleLayout &peristyle, const GreekPedimentSettings &pediment)
{
	return peristyle.halfDepth + pediment.tympanumFace;
}

bool IsWide (const GreekRoofTileSettings &t, int k)
{
	return (k - t.rowCount / 2) % t.wideCoverEvery == 0;
}

// Boite de 8 sommets : quadrilatere du dessous 0 .. 3, de sens direct vu du dessus, dessus 4 .. 7 au-dessus de
// chacun ; 12 triangles sortants.
std::unique_ptr<Mesh> BoxMesh (const std::array<std::array<double, 3>, 8> &p)
{
	std::vector<std::array<double, 3>> positions (p.begin (), p.end ());
	std::vector<std::array<unsigned, 3>> triangles;
	triangles.reserve (12);
	triangles.push_back ({0, 2, 1});
	triangles.push_back ({0, 3, 2});
	triangles.push_back ({4, 5, 6});
	triangles.push_back ({4, 6, 7});
	for (unsigned a = 0; a < 4; ++a)
	{
		const unsigned b = (a + 1) % 4;
		triangles.push_back ({a, b, b + 4});
		triangles.push_back ({a, b + 4, a + 4});
	}
	return MakeTriangleMesh (positions, triangles);
}

// Couvre-joint plie : anneaux x = -xTop (0 .. 2), faite (3 .. 5), x = +xTop (6 .. 8) ; dans chaque anneau, bord
// Y - w / 2 du dessous, bord Y + w / 2, sommet : triangle de sens direct dans (y, z), de normale +x. Bouts
// retourne a -xTop, direct a +xTop ; flancs de chaque troncon, de l'anneau de x moindre a l'autre.
std::unique_ptr<Mesh> CoverMesh (const std::array<std::array<double, 3>, 9> &p)
{
	std::vector<std::array<double, 3>> positions (p.begin (), p.end ());
	std::vector<std::array<unsigned, 3>> triangles;
	triangles.reserve (14);
	triangles.push_back ({0, 2, 1});
	triangles.push_back ({6, 7, 8});
	for (const unsigned ring : {0u, 3u})
		for (unsigned i = 0; i < 3; ++i)
		{
			const unsigned j = (i + 1) % 3;
			triangles.push_back ({ring + i, ring + j, ring + 3 + j});
			triangles.push_back ({ring + i, ring + 3 + j, ring + 3 + i});
		}
	return MakeTriangleMesh (positions, triangles);
}

[[noreturn]] void FailEaves (const std::string &key, const std::string &rule)
{
	throw std::invalid_argument ("Egout : 'roof.eaves." + key + "' " + rule);
}

// Profondeur de la bande depuis X_e : le trapeze de [Or], dessus a la pente 1 : r.
double EavesDepth (const GreekRoofEavesSettings &e, const GreekPedimentSettings &pediment)
{
	return (e.back - e.face) * pediment.rakingRun;
}

// z du pan du comble en x >= 0, par la droite du pied (xTop, zBase) au faite (0, ridge).
double PanZ (const detail::RakingTop &top, double x)
{
	return top.zBase + (top.ridge - top.zBase) * ((top.xTop - x) / top.xTop);
}

// Bas du dos de la bande d'egout, sur le pan, en x >= 0. Seule source du dos : la bande et le pied de la couche
// coupee en reprennent les memes doubles, quelle que soit la contraction des operations par le compilateur.
struct EavesBackFoot
{
	double x = 0.0;
	double zLow = 0.0;
};

EavesBackFoot EavesBack (const detail::RakingTop &top, const GreekRoofEavesSettings &e,
                         const GreekPedimentSettings &pediment)
{
	const double x = top.xEave - EavesDepth (e, pediment);
	return {x, PanZ (top, x)};
}

// Gardes en float du bas du dos, communes a la bande et a la couche coupee. Le dos ne peut pas atteindre le faite :
// d < X_e (CheckRoofEaves) donne x > 0.
void CheckEavesBackFloat (const detail::RakingTop &top, const EavesBackFoot &back)
{
	auto sameFloat = [] (double a, double b) { return static_cast<float> (a) == static_cast<float> (b); };
	if (sameFloat (back.x, top.xTop))
		FailEaves ("back", "met le dos de la bande sur le pied du comble une fois arrondi en float");
	if (sameFloat (back.zLow, top.zBase))
		FailEaves ("back", "met le bas du dos de la bande sur le dessus de l'anneau (zBase) une fois arrondi en float");
}

// z du dessus de la bande en x >= 0 : haut de la face en X_e, parallele au pan.
double EavesTopZ (const detail::RakingTop &top, const GreekRoofEavesSettings &e, double x)
{
	return (top.zBase + e.face) + (top.ridge - top.zBase) * ((top.xEave - x) / top.xTop);
}

// Prisme le long de Y, de y0 a y1 > y0, de section convexe `section` dans (x, z) : sommets k en y0, 5 + k en y1 ;
// bouts en eventail depuis le sommet 0 ; triangles sortants quel que soit le sens de la section.
std::unique_ptr<Mesh> EavesBandMesh (std::array<std::array<double, 2>, 5> section, double y0, double y1)
{
	double area = 0.0;
	for (std::size_t k = 0; k < section.size (); ++k)
	{
		const std::array<double, 2> &a = section[k], &b = section[(k + 1) % section.size ()];
		area += a[0] * b[1] - b[0] * a[1];
	}
	if (area < 0.0)
		std::reverse (section.begin (), section.end ());
	const unsigned n = 5;
	std::vector<std::array<double, 3>> positions;
	for (const double y : {y0, y1})
		for (const std::array<double, 2> &q : section)
			positions.push_back ({q[0], y, q[1]});
	std::vector<std::array<unsigned, 3>> triangles;
	triangles.reserve (16);
	for (unsigned k = 1; k + 1 < n; ++k)
	{
		triangles.push_back ({0, k, k + 1});
		triangles.push_back ({n, n + k + 1, n + k});
	}
	for (unsigned i = 0; i < n; ++i)
	{
		const unsigned j = (i + 1) % n;
		triangles.push_back ({i, n + i, n + j});
		triangles.push_back ({i, n + j, j});
	}
	return MakeTriangleMesh (positions, triangles);
}

} // namespace

void detail::CheckRoofTiles (const GreekRoofTileSettings &t, const CheckedPediment &pediment,
                             const PeristyleLayout &peristyle)
{
	if (!(std::isfinite (t.tileThickness) && t.tileThickness > 0.0))
		FailTiles ("tileThickness", "doit etre fini et > 0");
	if (!(InCount (t.rowCount, 2) && t.rowCount % 2 == 0))
		FailTiles ("rowCount", "doit etre un entier pair de [2, " + std::to_string (kRoofTileMaxCount) +
		                       "] : rangs centres sur le flanc, un joint au milieu");
	if (!InCount (t.tileRows, 1))
		FailTiles ("tileRows", "doit etre dans [1, " + std::to_string (kRoofTileMaxCount) + "]");
	if (!InCount (t.antefixIntervals, 1))
		FailTiles ("antefixIntervals", "doit etre dans [1, " + std::to_string (kRoofTileMaxCount) + "]");
	const std::array<std::pair<const char *, double>, 4> lengths {{{"coverWidth", t.coverWidth},
	                                                                {"coverHeight", t.coverHeight},
	                                                                {"wideCoverWidth", t.wideCoverWidth},
	                                                                {"wideCoverHeight", t.wideCoverHeight}}};
	for (const auto &[key, value] : lengths)
		if (!(std::isfinite (value) && value > 0.0))
			FailTiles (key, "doit etre fini et > 0");
	if (!InCount (t.wideCoverEvery, 1))
		FailTiles ("wideCoverEvery", "doit etre dans [1, " + std::to_string (kRoofTileMaxCount) + "]");
	const double pitch = TilePitch (t, peristyle);
	const bool wideIsWider = t.wideCoverWidth > t.coverWidth;
	if (!(std::max (t.coverWidth, t.wideCoverWidth) < pitch))
		FailTiles (wideIsWider ? "wideCoverWidth" : "coverWidth",
		           "doit etre < au pas des rangs (" + std::to_string (pitch) + " m) : deux couvre-joints voisins se touchent");
	const double yT = TympanumY (peristyle, pediment.Settings ());
	if (!(static_cast<double> (t.rowCount) * pitch <= 2.0 * yT))
		FailTiles ("rowCount", "met les rangs au-dela du plan du tympan : rowCount x pas (" +
		                       std::to_string (static_cast<double> (t.rowCount) * pitch) + " m) > 2 yT (" +
		                       std::to_string (2.0 * yT) + " m)");
}

void detail::CheckRoofEaves (const GreekRoofEavesSettings &v, const GreekRoofTileSettings &t,
                             const CheckedPediment &pediment, const PeristyleLayout &peristyle)
{
	const std::array<std::pair<const char *, double>, 7> lengths {{{"face", v.face},
	                                                                {"back", v.back},
	                                                                {"rebate", v.rebate},
	                                                                {"antefixHeight", v.antefixHeight},
	                                                                {"antefixPlinthWidth", v.antefixPlinthWidth},
	                                                                {"antefixPlinthHeight", v.antefixPlinthHeight},
	                                                                {"antefixDepth", v.antefixDepth}}};
	for (const auto &[key, value] : lengths)
		if (!(std::isfinite (value) && value > 0.0))
			FailEaves (key, "doit etre fini et > 0");
	if (!(v.back > v.face))
		FailEaves ("back", "doit etre > 'roof.eaves.face' : le dos du trapeze de la tuile d'egout est plus epais que sa face");
	if (!(v.rebate < v.back))
		FailEaves ("rebate", "doit etre < 'roof.eaves.back' : la feuillure est prise dans le dos");
	if (!(v.antefixPlinthHeight < v.antefixHeight))
		FailEaves ("antefixPlinthHeight", "doit etre < 'roof.eaves.antefixHeight' : la plinthe est le bas de l'antefixe");
	const GreekPedimentSettings &s = pediment.Settings ();
	const double xTop = PedimentFeet (pediment).back ();
	const double xEave = peristyle.halfWidth + pediment.Entablature ().bands.back ().topProjection;
	const double d = EavesDepth (v, s);
	if (!(d > xEave - xTop && d < xEave))
		FailEaves ("back", "met le dos de la bande (profondeur (back - face) x rakingRun = " + std::to_string (d) +
		                   " m depuis X_e) hors de ]X_e - xTop, X_e[ = ]" + std::to_string (xEave - xTop) + ", " +
		                   std::to_string (xEave) + "[ : la bande doit passer le pied du comble sans atteindre le faite");
	if (!(v.antefixDepth < d))
		FailEaves ("antefixDepth", "doit etre < la profondeur de la bande (" + std::to_string (d) + " m)");
	if (!(v.antefixHeight > v.antefixDepth / s.rakingRun))
		FailEaves ("antefixHeight", "doit etre > la montee du dessus de la bande sous l'antefixe (antefixDepth / rakingRun = " +
		                            std::to_string (v.antefixDepth / s.rakingRun) + " m)");
	const long long intervals = static_cast<long long> (t.rowCount) * t.antefixIntervals;
	if (intervals % (2LL * t.tileRows) != 0)
		FailTiles ("rowCount", "doit donner un nombre pair d'intervalles d'antefixes, rowCount x antefixIntervals / "
		                       "tileRows : un antefixe dans l'axe du flanc");
	// rowCount x pas <= 2 yT borne n a, pas n : la borne de n limite le nombre d'antefixes, n - 1 par flanc. Les
	// comptes sont dans [1, kRoofTileMaxCount] (CheckRoofTiles) : le produit tient en long long.
	const long long n = intervals / t.tileRows;
	if (n > kRoofTileMaxCount)
		FailTiles ("antefixIntervals", "donne n = rowCount x antefixIntervals / tileRows = " + std::to_string (n) +
		                               " intervalles d'antefixes, > " + std::to_string (kRoofTileMaxCount));
	// n a = rowCount x pas <= 2 yT (CheckRoofTiles) : avec une largeur < a, l'antefixe le plus proche d'un bout,
	// en (n / 2 - 1) a, reste en dedans du plan du tympan.
	const double a = peristyle.flankSpacing / 4.0;
	if (!(v.antefixPlinthWidth < a))
		FailEaves ("antefixPlinthWidth", "doit etre < flankSpacing / 4 (" + std::to_string (a) +
		                                 " m) : deux antefixes voisins se touchent");
}

std::vector<std::unique_ptr<Mesh>> detail::BuildRoofTilePieces (const GreekRoofTileSettings &t,
                                                                const CheckedPediment &pediment,
                                                                const CheckedEntablature &entablature,
                                                                const PeristyleLayout &peristyle, double zFoot,
                                                                const std::function<void (const Mesh &)> &afterEach,
                                                                const GreekRoofEavesSettings *eaves)
{
	CheckRoofTiles (t, pediment, peristyle);
	if (eaves)
		CheckRoofEaves (*eaves, t, pediment, peristyle);
	const RakingTop top = RakingTopOf (pediment, entablature, peristyle, zFoot);
	const double yT = RakingDepth (top, 0.0);
	auto sameFloat = [] (double a, double b) { return static_cast<float> (a) == static_cast<float> (b); };
	// Pied de la couche et des couvre-joints : en xTop sur l'anneau, ou au dos de la bande d'egout sur le pan.
	const EavesBackFoot foot = eaves ? EavesBack (top, *eaves, pediment.Settings ()) : EavesBackFoot {top.xTop, top.zBase};
	if (eaves)
		CheckEavesBackFloat (top, foot);
	const double xFoot = foot.x, zFootPan = foot.zLow;
	const double ts = SlopeHeight (top, t.tileThickness);
	const double ridgeTop = top.ridge + ts, footTop = zFootPan + ts;
	if (sameFloat (ridgeTop, top.ridge) || sameFloat (footTop, zFootPan))
		FailTiles ("tileThickness", "met le dessus de la couche sur le pan du comble une fois arrondi en float");

	std::vector<std::unique_ptr<Mesh>> meshes;
	meshes.reserve (static_cast<std::size_t> (t.rowCount) + 1);
	auto keep = [&] (std::unique_ptr<Mesh> m) {
		meshes.push_back (std::move (m));
		if (afterEach)
			afterEach (*meshes.back ());
	};
	// Couches : pan droit, puis pan gauche ; dessous de sens direct vu du dessus.
	for (const double side : {1.0, -1.0})
	{
		const double x = side * xFoot;
		const double y0 = side > 0.0 ? -yT : yT, y1 = -y0;
		keep (BoxMesh ({{{0.0, y0, top.ridge}, {x, y0, zFootPan}, {x, y1, zFootPan}, {0.0, y1, top.ridge},
		                 {0.0, y0, ridgeTop}, {x, y0, footTop}, {x, y1, footTop}, {0.0, y1, ridgeTop}}}));
	}
	// Couvre-joints, joints interieurs par Y croissants.
	const double pitch = TilePitch (t, peristyle);
	double previousYb = 0.0;
	bool previousWide = false;
	for (int k = 1; k < t.rowCount; ++k)
	{
		const bool wide = IsWide (t, k);
		const double w = wide ? t.wideCoverWidth : t.coverWidth;
		const double h = wide ? t.wideCoverHeight : t.coverHeight;
		const double y = static_cast<double> (k - t.rowCount / 2) * pitch;
		const double ya = y - w / 2.0, yb = y + w / 2.0;
		const double hs = SlopeHeight (top, h);
		const double ridgeApex = ridgeTop + hs, footApex = footTop + hs;
		if (sameFloat (ridgeApex, ridgeTop) || sameFloat (footApex, footTop))
			FailTiles (wide ? "wideCoverHeight" : "coverHeight",
			           "met le sommet d'un couvre-joint sur le dessus de la couche une fois arrondi en float");
		if (sameFloat (ya, yb) || sameFloat (ya, y) || sameFloat (y, yb))
			FailTiles (wide ? "wideCoverWidth" : "coverWidth",
			           "confond les bords du dessous d'un couvre-joint et son axe une fois arrondis en float");
		if (k > 1 && !(static_cast<float> (previousYb) < static_cast<float> (ya)))
			FailTiles (wide == previousWide ? (wide ? "wideCoverWidth" : "coverWidth")
			                                : (t.wideCoverWidth > t.coverWidth ? "wideCoverWidth" : "coverWidth"),
			           "met au contact deux couvre-joints voisins une fois arrondis en float");
		previousYb = yb;
		previousWide = wide;
		const double xc = xFoot;
		keep (CoverMesh ({{{-xc, ya, footTop}, {-xc, yb, footTop}, {-xc, y, footApex},
		                   {0.0, ya, ridgeTop}, {0.0, yb, ridgeTop}, {0.0, y, ridgeApex},
		                   {xc, ya, footTop}, {xc, yb, footTop}, {xc, y, footApex}}}));
	}
	return meshes;
}

std::vector<std::unique_ptr<Mesh>> detail::BuildRoofEavesPieces (const GreekRoofEavesSettings &v,
                                                                 const GreekRoofTileSettings &t,
                                                                 const CheckedPediment &pediment,
                                                                 const CheckedEntablature &entablature,
                                                                 const PeristyleLayout &peristyle, double zFoot,
                                                                 const std::function<void (const Mesh &)> &afterEach)
{
	CheckRoofTiles (t, pediment, peristyle);
	CheckRoofEaves (v, t, pediment, peristyle);
	const RakingTop top = RakingTopOf (pediment, entablature, peristyle, zFoot);
	const double yT = RakingDepth (top, 0.0);
	auto sameFloat = [] (double a, double b) { return static_cast<float> (a) == static_cast<float> (b); };
	if (sameFloat (top.xEave, top.xTop))
		throw std::invalid_argument ("Egout : le pied du comble (xTop) atteint l'avant de l'anneau (X_e) une fois arrondi "
		                             "en float : la bande n'a pas d'assise sur l'anneau");
	const EavesBackFoot back = EavesBack (top, v, pediment.Settings ());
	CheckEavesBackFloat (top, back);
	const double xBack = back.x, zBackLow = back.zLow, zBackHigh = EavesTopZ (top, v, xBack);
	const double zFrontHigh = EavesTopZ (top, v, top.xEave);
	if (sameFloat (zBackHigh, zBackLow))
		FailEaves ("back", "met le dessus du dos de la bande sur son dessous une fois arrondi en float");
	if (sameFloat (zFrontHigh, top.zBase))
		FailEaves ("face", "met le dessus de la face de la bande sur son dessous une fois arrondi en float");

	const long long half = static_cast<long long> (t.rowCount) * t.antefixIntervals / t.tileRows / 2;
	std::vector<std::unique_ptr<Mesh>> meshes;
	meshes.reserve (2 + 2 * static_cast<std::size_t> (half > 0 ? 2 * half - 1 : 0));
	auto keep = [&] (std::unique_ptr<Mesh> m) {
		meshes.push_back (std::move (m));
		if (afterEach)
			afterEach (*meshes.back ());
	};
	// Bandes : flanc droit, puis flanc gauche ; avant bas, pied du comble, dos bas, dos haut, avant haut.
	for (const double side : {1.0, -1.0})
		keep (EavesBandMesh ({{{side * top.xEave, top.zBase}, {side * top.xTop, top.zBase}, {side * xBack, zBackLow},
		                       {side * xBack, zBackHigh}, {side * top.xEave, zFrontHigh}}},
		                     -yT, yT));
	// Antefixes interieurs, j = -(half - 1) .. half - 1, du flanc droit puis du flanc gauche.
	const double a = peristyle.flankSpacing / 4.0;
	const double xInner = top.xEave - v.antefixDepth;
	const double zInnerLow = EavesTopZ (top, v, xInner);
	const double zHigh = zFrontHigh + v.antefixHeight;
	if (sameFloat (zHigh, zFrontHigh) || sameFloat (zHigh, zInnerLow))
		FailEaves ("antefixHeight", "met le dessus d'un antefixe sur son dessous une fois arrondi en float");
	if (sameFloat (xInner, top.xEave))
		FailEaves ("antefixDepth", "met le dos d'un antefixe sur sa face une fois arrondi en float");
	for (const double side : {1.0, -1.0})
	{
		const double xa = side > 0.0 ? xInner : -top.xEave, xb = side > 0.0 ? top.xEave : -xInner;
		const double za = side > 0.0 ? zInnerLow : zFrontHigh, zb = side > 0.0 ? zFrontHigh : zInnerLow;
		double previousYb = 0.0;
		for (long long j = 1 - half; j < half; ++j)
		{
			const double y = static_cast<double> (j) * a;
			const double ya = y - v.antefixPlinthWidth / 2.0, yb = y + v.antefixPlinthWidth / 2.0;
			if (sameFloat (ya, yb))
				FailEaves ("antefixPlinthWidth", "confond les bords d'un antefixe une fois arrondis en float");
			if (j > 1 - half && !(static_cast<float> (previousYb) < static_cast<float> (ya)))
				FailEaves ("antefixPlinthWidth", "met au contact deux antefixes voisins une fois arrondis en float");
			previousYb = yb;
			keep (BoxMesh ({{{xa, ya, za}, {xb, ya, zb}, {xb, yb, zb}, {xa, yb, za},
			                 {xa, ya, zHigh}, {xb, ya, zHigh}, {xb, yb, zHigh}, {xa, yb, zHigh}}}));
		}
	}
	return meshes;
}

void ValidateGreekRoofTileSettings (const GreekRoofTileSettings &tiles, const GreekPedimentSettings &pediment,
                                    const GreekEntablatureSettings &entablature, const PeristyleLayout &peristyle)
{
	const detail::CheckedEntablature e = detail::CheckEntablature (entablature);
	detail::CheckRoofTiles (tiles, detail::CheckPediment (pediment, e), peristyle);
}

std::vector<std::unique_ptr<Mesh>> BuildGreekRoofTilePieceMeshes (const GreekRoofTileSettings &tiles,
                                                                  const GreekPedimentSettings &pediment,
                                                                  const GreekEntablatureSettings &entablature,
                                                                  const PeristyleLayout &peristyle, double zFoot)
{
	const detail::CheckedEntablature e = detail::CheckEntablature (entablature);
	return detail::BuildRoofTilePieces (tiles, detail::CheckPediment (pediment, e), e, peristyle, zFoot);
}

std::vector<std::unique_ptr<Mesh>> BuildGreekRoofTilePieceMeshes (const GreekRoofTileSettings &tiles,
                                                                  const GreekRoofEavesSettings &eaves,
                                                                  const GreekPedimentSettings &pediment,
                                                                  const GreekEntablatureSettings &entablature,
                                                                  const PeristyleLayout &peristyle, double zFoot)
{
	const detail::CheckedEntablature e = detail::CheckEntablature (entablature);
	return detail::BuildRoofTilePieces (tiles, detail::CheckPediment (pediment, e), e, peristyle, zFoot, {}, &eaves);
}

void ValidateGreekRoofEavesSettings (const GreekRoofEavesSettings &eaves, const GreekRoofTileSettings &tiles,
                                     const GreekPedimentSettings &pediment,
                                     const GreekEntablatureSettings &entablature, const PeristyleLayout &peristyle)
{
	const detail::CheckedEntablature e = detail::CheckEntablature (entablature);
	const detail::CheckedPediment p = detail::CheckPediment (pediment, e);
	detail::CheckRoofTiles (tiles, p, peristyle);
	detail::CheckRoofEaves (eaves, tiles, p, peristyle);
}

std::vector<std::unique_ptr<Mesh>> BuildGreekRoofEavesPieceMeshes (const GreekRoofEavesSettings &eaves,
                                                                   const GreekRoofTileSettings &tiles,
                                                                   const GreekPedimentSettings &pediment,
                                                                   const GreekEntablatureSettings &entablature,
                                                                   const PeristyleLayout &peristyle, double zFoot)
{
	const detail::CheckedEntablature e = detail::CheckEntablature (entablature);
	return detail::BuildRoofEavesPieces (eaves, tiles, detail::CheckPediment (pediment, e), e, peristyle, zFoot);
}

void ValidateGreekSimaSettings (const GreekSimaSettings &sima, const GreekPedimentSettings &pediment,
                                const GreekEntablatureSettings &entablature)
{
	const detail::CheckedEntablature e = detail::CheckEntablature (entablature);
	detail::CheckSima (sima, detail::CheckPediment (pediment, e));
}

std::vector<std::unique_ptr<Mesh>> BuildGreekSimaPieceMeshes (const GreekSimaSettings &sima,
                                                              const GreekPedimentSettings &pediment,
                                                              const GreekEntablatureSettings &entablature,
                                                              const PeristyleLayout &peristyle, double zFoot)
{
	const detail::CheckedEntablature e = detail::CheckEntablature (entablature);
	return detail::BuildSimaPieces (sima, detail::CheckPediment (pediment, e), e, peristyle, zFoot);
}

} // namespace classical
} // namespace cgarchi
