#include <cgarchi/classical_tholos.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <string>

#include <cgarchi/classical_mesh.h>
#include <cgarchi/classical_orders.h>
#include <cgarchi/classical_profile.h>
#include "mesh.h"

namespace cgarchi
{
namespace classical
{

namespace
{

[[noreturn]] void Refuse (const std::string &reason)
{
	throw std::invalid_argument ("TholosEntablatureSection : " + reason);
}

std::string Number (double x)
{
	char buffer[32];
	std::snprintf (buffer, sizeof buffer, "%.9g", x);
	return buffer;
}

void RequirePositive (double v, const char *name)
{
	if (!std::isfinite (v))
		Refuse (std::string (name) + " non fini");
	if (!(v > 0.0))
		Refuse (std::string (name) + " = " + Number (v) + " <= 0");
}

} // namespace

std::vector<SectionPoint> TholosEntablatureSection (const TholosEntablatureSettings &settings)
{
	RequirePositive (settings.diameter, "diametre");
	RequirePositive (settings.axisRadius, "rayon des axes");
	RequirePositive (settings.shaftTopRadius, "rayon du haut du fut");
	if (!std::isfinite (settings.foot))
		Refuse ("pied non fini");
	RequirePositive (settings.friezeFactor, "facteur de frise");
	const bool flatBack = settings.face == TholosEntablatureFace::FlatBack;

	const OrderData *order = ClassicalOrders (OrderSource::Vitruve).Find (Order::Ionic);
	if (!order)
		throw std::logic_error ("TholosEntablatureSection : Vitruve ionique absent des donnees");
	const Block *architrave = order->FindBlock ("architrave");
	if (!architrave)
		throw std::logic_error ("TholosEntablatureSection : architrave absente de Vitruve ionique");
	ColumnOptions options;
	options.order = Order::Ionic;
	const ColumnProfile profile = BuildEntablatureProfile (*order, options);

	const double s = settings.diameter * kTholosEntablatureScale / (2.0 * order->partsPerModule);
	const double reference = architrave->axisDistance;

	// Bloc frise [friezeBottom, friezeTop] du profil (parties), haut de
	// friezeFactor fois sa hauteur ; au facteur 1, y inchange.
	const bool scaledFrieze = settings.friezeFactor != 1.0;
	double friezeBottom = std::numeric_limits<double>::infinity ();
	double friezeTop = -std::numeric_limits<double>::infinity ();
	for (const ProfileMember &m : profile.members)
		if (m.block == "frise")
		{
			friezeBottom = std::min (friezeBottom, m.y0);
			friezeTop = std::max (friezeTop, m.y1);
		}
	if (scaledFrieze && !(friezeBottom < friezeTop))
		throw std::logic_error ("TholosEntablatureSection : frise absente de Vitruve ionique");
	const auto lifted = [&] (double y) {
		if (!scaledFrieze || y <= friezeBottom)
			return y;
		if (y <= friezeTop)
			return friezeBottom + settings.friezeFactor * (y - friezeBottom);
		return y + (settings.friezeFactor - 1.0) * (friezeTop - friezeBottom);
	};

	// Demi-largeur e(y) et cote de chaque sommet du profil, de bas en haut.
	std::vector<SectionPoint> halfWidths;
	halfWidths.reserve (profile.vertices.size ());
	for (const ProfileVertex &v : profile.vertices)
	{
		if (v.ring.shape != RingShape::Circle && v.ring.shape != RingShape::Square)
			Refuse ("anneau du profil ni cercle ni carre a y = " + Number (v.y) + " parties");
		const double e = settings.shaftTopRadius + s * (v.ring.radius - reference);
		if (!(e > 0.0))
			Refuse ("demi-largeur " + Number (e) + " m <= 0 a y = " + Number (v.y) + " parties");
		if ((!flatBack || halfWidths.empty ()) && !(settings.axisRadius - e > 0.0))
			Refuse ("face interieure sur l'axe : rayon des axes " + Number (settings.axisRadius) + " m, demi-largeur " +
			        Number (e) + " m a y = " + Number (v.y) + " parties");
		halfWidths.push_back ({e, settings.foot + s * lifted (v.y)});
	}

	std::vector<SectionPoint> section;
	section.reserve (2 * halfWidths.size ());
	const auto push = [&] (SectionPoint p) {
		if (section.empty () || section.back () != p)
			section.push_back (p);
	};
	for (const SectionPoint &w : halfWidths)
		push ({settings.axisRadius + w[0], w[1]});
	if (flatBack)
	{
		const double back = settings.axisRadius - halfWidths.front ()[0];
		push ({back, halfWidths.back ()[1]});
		push ({back, halfWidths.front ()[1]});
	}
	else
		for (auto it = halfWidths.rbegin (); it != halfWidths.rend (); ++it)
			push ({settings.axisRadius - (*it)[0], (*it)[1]});
	if (section.size () > 1 && section.front () == section.back ())
		section.pop_back ();
	return section;
}

namespace
{

constexpr double kPi = 3.14159265358979323846;
constexpr double kTwoPi = 2.0 * kPi;

[[noreturn]] void RefuseWall (const std::string &reason)
{
	throw std::invalid_argument ("TholosWallMesh : " + reason);
}

// Sommet d'un cercle du mur : angle psi depuis l'axe de la baie, dans
// [0, 2 pi), position (x, y) dans le repere du temple.
struct WallStation
{
	double psi = 0.0;
	double x = 0.0, y = 0.0;
};

// Cercle de rayon r : grille 2 pi k / N privee des angles a moins d'un
// demi-pas d'un bord de la baie, plus les deux bords (psi = beta et
// 2 pi - beta, x' = +- w / 2), par psi croissant. `beta` recoit le
// demi-angle de la baie sur ce cercle.
std::vector<WallStation> WallCircle (double r, double w, double alpha, int n, double &beta)
{
	beta = std::asin (w / (2.0 * r));
	const double step = kTwoPi / n;
	const double ux = std::cos (alpha), uy = std::sin (alpha);   // axe de la baie
	const double tx = -uy, ty = ux;                              // x' croissant
	const auto circular = [] (double a, double b) {
		const double d = std::fabs (a - b);
		return std::min (d, kTwoPi - d);
	};
	std::vector<WallStation> out;
	out.reserve (static_cast<std::size_t> (n) + 2);
	for (int k = 0; k < n; ++k)
	{
		const double theta = kTwoPi * k / n;
		double psi = std::fmod (theta - alpha, kTwoPi);
		if (psi < 0.0)
			psi += kTwoPi;
		if (psi >= kTwoPi)
			psi = 0.0;
		if (circular (psi, beta) < step / 2.0 || circular (psi, kTwoPi - beta) < step / 2.0)
			continue;
		out.push_back ({psi, r * std::cos (theta), r * std::sin (theta)});
	}
	const double half = w / 2.0;
	const double along = std::sqrt (r * r - half * half);
	out.push_back ({beta, along * ux + half * tx, along * uy + half * ty});
	out.push_back ({kTwoPi - beta, along * ux - half * tx, along * uy - half * ty});
	std::sort (out.begin (), out.end (), [] (const WallStation &a, const WallStation &b) { return a.psi < b.psi; });
	return out;
}

bool InBay (double psi, double beta)
{
	return psi < beta || psi > kTwoPi - beta;
}

void ValidateWall (const TholosWallSettings &s)
{
	for (const double v : {s.innerRadius, s.outerRadius, s.foot, s.top, s.bayWidth, s.bayHeight, s.bayAngle})
		if (!std::isfinite (v))
			RefuseWall ("valeur non finie");
	if (!(s.innerRadius > 0.0))
		RefuseWall ("rayon interieur = " + Number (s.innerRadius) + " <= 0");
	if (!(s.outerRadius > s.innerRadius))
		RefuseWall ("rayon exterieur = " + Number (s.outerRadius) + " <= rayon interieur = " + Number (s.innerRadius));
	if (!(s.top > s.foot))
		RefuseWall ("dessus = " + Number (s.top) + " <= pied = " + Number (s.foot));
	if (!(s.bayWidth > 0.0))
		RefuseWall ("largeur de la baie = " + Number (s.bayWidth) + " <= 0");
	if (!(s.bayWidth < 2.0 * s.innerRadius))
		RefuseWall ("largeur de la baie = " + Number (s.bayWidth) + " >= diametre interieur = " + Number (2.0 * s.innerRadius));
	if (!(s.bayHeight > 0.0))
		RefuseWall ("hauteur de la baie = " + Number (s.bayHeight) + " <= 0");
	if (!(s.bayHeight < s.top - s.foot))
		RefuseWall ("hauteur de la baie = " + Number (s.bayHeight) + " >= hauteur du mur = " + Number (s.top - s.foot));
	if (s.fullTurnSegments < kMinRevolveSegments || s.fullTurnSegments > kMaxRevolveSegments)
		RefuseWall ("N = " + std::to_string (s.fullTurnSegments) + " hors de [" + std::to_string (kMinRevolveSegments) + ", " +
		            std::to_string (kMaxRevolveSegments) + "]");
}

} // namespace

double TholosWallInnerApothem (const TholosWallSettings &settings)
{
	ValidateWall (settings);
	double beta = 0.0;
	const std::vector<WallStation> inner =
	    WallCircle (settings.innerRadius, settings.bayWidth, settings.bayAngle, settings.fullTurnSegments, beta);
	double apothem = settings.innerRadius;
	for (std::size_t i = 0; i < inner.size (); ++i)
	{
		const WallStation &a = inner[i];
		const WallStation &b = inner[(i + 1) % inner.size ()];
		// Distance de l'axe a la droite (a, b) ; a et b sur le cercle, le
		// pied de la perpendiculaire tombe entre eux.
		const double cross = std::fabs (a.x * b.y - a.y * b.x);
		const double length = std::hypot (b.x - a.x, b.y - a.y);
		apothem = std::min (apothem, cross / length);
	}
	return apothem;
}

std::unique_ptr<Mesh> TholosWallMesh (const TholosWallSettings &settings, std::vector<TholosWallFace> *faces)
{
	const TholosWallSettings &s = settings;
	ValidateWall (s);

	const double z[3] = {s.foot, s.foot + s.bayHeight, s.top};
	double betaIn = 0.0, betaOut = 0.0;
	const std::vector<WallStation> inner = WallCircle (s.innerRadius, s.bayWidth, s.bayAngle, s.fullTurnSegments, betaIn);
	const std::vector<WallStation> outer = WallCircle (s.outerRadius, s.bayWidth, s.bayAngle, s.fullTurnSegments, betaOut);

	std::vector<std::array<double, 3>> positions;
	std::vector<std::array<unsigned, 3>> triangles;
	// Sommet (station i, rangee row) de chaque cercle, cree a la demande.
	struct Circle
	{
		const std::vector<WallStation> *stations;
		std::vector<std::array<long, 3>> index;
	};
	Circle circles[2] = {{&inner, {}}, {&outer, {}}};
	for (Circle &c : circles)
		c.index.assign (c.stations->size (), {-1, -1, -1});
	const auto at = [&] (int circle, std::size_t i, int row) -> unsigned {
		Circle &c = circles[circle];
		long &slot = c.index[i][static_cast<std::size_t> (row)];
		if (slot < 0)
		{
			const WallStation &w = (*c.stations)[i];
			slot = static_cast<long> (positions.size ());
			positions.push_back ({w.x, w.y, z[row]});
		}
		return static_cast<unsigned> (slot);
	};
	const auto triangle = [&] (unsigned a, unsigned b, unsigned c) { triangles.push_back ({a, b, c}); };

	// Cylindres : bande du pied au linteau hors de la baie, bande du linteau au
	// dessus partout. Normale sortante : +r au cercle exterieur, -r au cercle
	// interieur.
	std::vector<TholosWallFace> roles;
	for (int circle = 0; circle < 2; ++circle)
	{
		const std::vector<WallStation> &st = *circles[circle].stations;
		const double beta = circle == 0 ? betaIn : betaOut;
		const std::size_t n = st.size ();
		for (std::size_t j = 0; j < n; ++j)
		{
			const std::size_t k = (j + 1) % n;
			double b = st[k].psi;
			if (b <= st[j].psi)
				b += kTwoPi;
			const bool bay = InBay (std::fmod ((st[j].psi + b) / 2.0, kTwoPi), beta);
			for (int row = bay ? 1 : 0; row < 2; ++row)
			{
				const unsigned a0 = at (circle, j, row), b0 = at (circle, k, row);
				const unsigned b1 = at (circle, k, row + 1), a1 = at (circle, j, row + 1);
				if (circle == 1)
				{
					triangle (a0, b0, b1);
					triangle (a0, b1, a1);
				}
				else
				{
					triangle (a0, b1, b0);
					triangle (a0, a1, b1);
				}
			}
		}
		roles.resize (triangles.size (), circle == 0 ? TholosWallFace::Inner : TholosWallFace::Outer);
	}

	// Fermeture eclair entre les stations [i0, i1] du cercle interieur et
	// [o0, o1] du cercle exterieur (indices deroules, pris modulo la taille), a
	// la rangee row, par angle croissant ; `unwrap (j, size)` deroule l'angle
	// de la station d'indice deroule j. up : normale +z, sinon -z.
	const auto zip = [&] (std::size_t i0, std::size_t i1, std::size_t o0, std::size_t o1, int row, bool up,
	                      const auto &unwrap) {
		const std::size_t ni = inner.size (), no = outer.size ();
		const auto angleIn = [&] (std::size_t j) { return unwrap (inner[j % ni].psi, j, ni); };
		const auto angleOut = [&] (std::size_t j) { return unwrap (outer[j % no].psi, j, no); };
		std::size_t i = i0, o = o0;
		while (i < i1 || o < o1)
		{
			const bool advanceInner = o == o1 || (i < i1 && angleIn (i + 1) <= angleOut (o + 1));
			const unsigned vi = at (0, i % ni, row), vo = at (1, o % no, row);
			if (advanceInner)
			{
				const unsigned vn = at (0, (i + 1) % ni, row);
				if (up)
					triangle (vi, vo, vn);
				else
					triangle (vi, vn, vo);
				++i;
			}
			else
			{
				const unsigned vn = at (1, (o + 1) % no, row);
				if (up)
					triangle (vi, vo, vn);
				else
					triangle (vi, vn, vo);
				++o;
			}
		}
	};
	// Indices des bords de la baie : station beta (x' = + w / 2) et station
	// 2 pi - beta (x' = - w / 2) de chaque cercle.
	const auto edgeIndex = [] (const std::vector<WallStation> &st, double psi) {
		for (std::size_t i = 0; i < st.size (); ++i)
			if (st[i].psi == psi)
				return i;
		throw std::logic_error ("TholosWallMesh : bord de baie absent du cercle");
	};
	const std::size_t inPlus = edgeIndex (inner, betaIn), inMinus = edgeIndex (inner, kTwoPi - betaIn);
	const std::size_t outPlus = edgeIndex (outer, betaOut), outMinus = edgeIndex (outer, kTwoPi - betaOut);

	// Dessus : anneau complet, depuis la premiere station de chaque cercle
	// jusqu'a son retour, un tour plus loin.
	zip (0, inner.size (), 0, outer.size (), 2, true,
	     [] (double psi, std::size_t j, std::size_t size) { return j >= size ? psi + kTwoPi : psi; });
	// Dessous hors de la baie : de beta a 2 pi - beta.
	zip (inPlus, inMinus, outPlus, outMinus, 0, false, [] (double psi, std::size_t, std::size_t) { return psi; });
	// Sous-face du linteau : de 2 pi - beta a beta, a travers psi = 0.
	zip (inMinus, inPlus + inner.size (), outMinus, outPlus + outer.size (), 1, false,
	     [] (double psi, std::size_t j, std::size_t size) { return j < size ? psi - kTwoPi : psi; });

	// Jambages : x' = + w / 2 (normale vers - x'), x' = - w / 2 (vers + x').
	triangle (at (0, inPlus, 0), at (1, outPlus, 0), at (1, outPlus, 1));
	triangle (at (0, inPlus, 0), at (1, outPlus, 1), at (0, inPlus, 1));
	triangle (at (0, inMinus, 0), at (1, outMinus, 1), at (1, outMinus, 0));
	triangle (at (0, inMinus, 0), at (0, inMinus, 1), at (1, outMinus, 1));

	roles.resize (triangles.size (), TholosWallFace::Edge);
	if (faces)
		*faces = std::move (roles);
	return MakeTriangleMesh (positions, triangles);
}

} // namespace classical
} // namespace cgarchi
