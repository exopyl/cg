#include <cgarchi/romanesque_groin_vault.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <map>
#include <stdexcept>
#include <string>

#include <cgarchi/classical_mesh.h>
#include <cgarchi/romanesque_uv.h>

#include "mesh.h"

namespace cgarchi
{
namespace romanesque
{

namespace
{

constexpr double kPi = 3.14159265358979323846;
constexpr double kSlack = 1e-5;        // m : defaut admis au pas des lunettes, celui d'un arrondi
constexpr double kFarthest = 1000.0;   // m : plus grande cote
constexpr double kDeepest = 0.99;      // plus grande prise, en part de l'epaisseur

[[noreturn]] void Refuse (const std::string &motif) { throw std::invalid_argument ("voute d'aretes : " + motif); }

// Ecart de la derniere station de l'intrados a la precedente, le moindre de tous.
double Narrowest (const GroinVault &g) { return g.halfSpan * (1.0 - std::cos (2.0 * kPi / g.segments)); }

// m : deux aretes plus proches se rejoignent. Jamais deux stations voisines.
double Snap (const GroinVault &g) { return std::min (1e-4, Narrowest (g) / 4.0); }

// Demi-section facettee d'un cylindre, de la clef au mur : distance a l'axe, cote, angle depuis la clef et longueur parcourue.
struct Profile
{
	struct Station
	{
		double offset, level, angle, run;
	};
	std::vector<Station> stations;

	void Add (double offset, double level, double angle)
	{
		const double run = stations.empty () ? 0.0 : stations.back ().run + std::hypot (offset - stations.back ().offset, level - stations.back ().level);
		stations.push_back ({offset, level, angle, run});
	}
	const Station &operator[] (std::size_t i) const { return stations[i]; }
};

// Moitie d'une lunette, de son axe a la limite de sa travee : milieu de deux axes, ou bout de la voute.
struct Half
{
	double      axis = 0.0;
	double      direction = 1.0;   // 1 : vers les x croissants
	double      bound = 0.0;       // x de la limite
	double      snap = 0.0;
	std::size_t last = 0;          // rang de la derniere station de l'extrados

	double Reach () const { return std::fabs (bound - axis); }
	// Abscisse a la distance `offset` de l'axe ; a la limite, exactement elle.
	double At (double offset) const { return offset > Reach () - snap ? bound : axis + direction * offset; }
};

// Entre deux lunettes, ou entre une lunette et un bout : le berceau y file de `left` a `right`. Nul : le bout, a `bound`.
struct Gap
{
	const Half *left = nullptr, *right = nullptr;
	double      bound = 0.0;

	double From (double offset) const { return left ? left->At (offset) : bound; }
	double To (double offset) const { return right ? right->At (offset) : bound; }
	std::size_t Last () const { return left ? left->last : right->last; }
};

double Dot (const Point3 &a, const Point3 &b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

Point3 Cross (const Point3 &a, const Point3 &b)
{
	return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
}

Point3 Unit (const Point3 &a)
{
	const double length = std::sqrt (Dot (a, a));
	return {a[0] / length, a[1] / length, a[2] / length};
}

// Faces planes, chacune posee sur une surface ; un sommet par position.
class Builder
{
public:
	// Polygone convexe et plan, dans un sens quelconque, tourne vers `outward`. Ses sommets consecutifs confondus n'en font qu'un : une
	// bande qui finit en pointe donne un triangle, une bande de largeur nulle ne donne rien.
	void Polygon (const std::vector<Point3> &corners, const Point3 &outward, const UvSurface &surface)
	{
		std::vector<unsigned> ring;
		for (const Point3 &p : corners)
			if (const unsigned v = VertexOf (p); ring.empty () || ring.back () != v)
				ring.push_back (v);
		while (ring.size () > 1 && ring.front () == ring.back ())
			ring.pop_back ();
		if (ring.size () < 3)
			return;
		const Point3 &a = m_positions[ring[0]], &b = m_positions[ring[1]], &c = m_positions[ring[2]];
		const Point3 normal = Cross ({b[0] - a[0], b[1] - a[1], b[2] - a[2]}, {c[0] - a[0], c[1] - a[1], c[2] - a[2]});
		if (Dot (normal, outward) < 0.0)
			std::reverse (ring.begin (), ring.end ());
		for (std::size_t i = 1; i + 1 < ring.size (); ++i)
		{
			m_triangles.push_back ({ring[0], ring[i], ring[i + 1]});
			m_uv.ofFace.push_back (static_cast<unsigned> (m_uv.surfaces.size ()));
		}
		m_uv.surfaces.push_back (surface);
	}

	std::unique_ptr<Mesh> Finish (UvMap *uv)
	{
		if (uv)
			*uv = std::move (m_uv);
		return classical::MakeTriangleMesh (m_positions, m_triangles);
	}

private:
	// Une meme position est toujours calculee par la meme expression : l'egalite exacte suffit.
	unsigned VertexOf (const Point3 &p)
	{
		const auto [at, added] = m_index.try_emplace (p, static_cast<unsigned> (m_positions.size ()));
		if (added)
			m_positions.push_back (p);
		return at->second;
	}

	std::map<Point3, unsigned>           m_index;
	std::vector<Point3>                  m_positions;
	std::vector<std::array<unsigned, 3>> m_triangles;
	UvMap                                m_uv;
};

void Check (const GroinVault &g)
{
	for (const double v : {g.start, g.end, g.axis, g.springing})
		if (!std::isfinite (v))
			Refuse ("cote non finie");
	for (const double v : {g.halfSpan, g.thickness, g.embed})
		if (!std::isfinite (v) || !(v > 0.0))
			Refuse ("demi-largeur, epaisseur ou prise non finie ou <= 0");
	if (g.segments < 16 || g.segments % 4 != 0)
		Refuse ("segments < 16, ou non multiple de 4");
	for (const double v : {g.start, g.end, g.axis, g.springing, g.halfSpan, g.thickness})
		if (std::fabs (v) > kFarthest)
			Refuse ("cote au-dela de 1 000 m");
	if (Narrowest (g) < 2.0 * kSlack)
		Refuse ("trop de segments pour cette largeur");
	if (g.embed > kDeepest * g.thickness + 1e-12)
		Refuse ("prise > 99 % de l'epaisseur");
	if (g.lunettes.empty ())
		Refuse ("aucune lunette");
	for (std::size_t k = 0; k < g.lunettes.size (); ++k)
	{
		const double x = g.lunettes[k];
		if (!std::isfinite (x))
			Refuse ("axe de lunette non fini");
		if (x - g.halfSpan < g.start - kSlack || x + g.halfSpan > g.end + kSlack)
			Refuse ("lunette " + std::to_string (k) + " hors de la voute");
		if (k > 0 && x - g.lunettes[k - 1] < 2.0 * g.halfSpan - kSlack)
			Refuse ("lunettes " + std::to_string (k - 1) + " et " + std::to_string (k) + " a un pas inferieur a la largeur de la voute");
	}
	// Une facette de l'extrados couvre au plus un pas et quart.
	if ((g.thickness + g.halfSpan) * std::cos (1.25 * kPi / g.segments) <= g.halfSpan)
		Refuse ("epaisseur trop faible pour ces segments");
}

Profile Intrados (const GroinVault &g)
{
	const int quarter = g.segments / 4;
	Profile p;
	for (int j = 0; j < quarter; ++j)
	{
		const double a = kPi / 2.0 * j / quarter;
		p.Add (g.halfSpan * std::sin (a), g.springing + g.halfSpan * std::cos (a), a);
	}
	p.Add (g.halfSpan, g.springing, kPi / 2.0);
	return p;
}

// Stations du meme pas que l'intrados, et une a chaque distance de `limits`, ou un cylindre s'arrete, a `snap` pres ; une station ordinaire
// trop pres d'elle lui cede la place.
Profile Extrados (const GroinVault &g, std::vector<double> limits)
{
	const double radius = g.halfSpan + g.thickness, step = 2.0 * kPi / g.segments, snap = Snap (g);
	std::sort (limits.begin (), limits.end ());
	limits.erase (std::unique (limits.begin (), limits.end (), [&] (double kept, double limit) { return limit - kept < snap; }), limits.end ());
	std::vector<double> angles;
	for (const double limit : limits)
		angles.push_back (std::asin (limit / radius));
	const double last = angles.back ();
	Profile p;
	std::size_t next = 0;
	for (int i = 0; next < limits.size (); ++i)
	{
		const double a = step * i;
		for (; next < limits.size () && angles[next] <= a + step / 4.0; ++next)
			p.Add (limits[next], g.springing + std::sqrt (radius * radius - limits[next] * limits[next]), angles[next]);
		const bool crowded = std::any_of (angles.begin (), angles.end (), [&] (double limit) { return std::fabs (limit - a) <= step / 4.0; });
		if (a < last && !crowded)
			p.Add (radius * std::sin (a), g.springing + radius * std::cos (a), a);
	}
	return p;
}

} // namespace

std::unique_ptr<Mesh> GroinVaultMesh (const GroinVault &g, UvMap *uv)
{
	Check (g);
	const double reach = g.halfSpan + g.embed, snap = Snap (g);

	// Deux moities par lunette, celle des x decroissants d'abord.
	std::vector<Half> halves;
	for (std::size_t k = 0; k < g.lunettes.size (); ++k)
	{
		const double x = g.lunettes[k];
		halves.push_back ({x, -1.0, k == 0 ? g.start : (g.lunettes[k - 1] + x) / 2.0, snap});
		halves.push_back ({x, 1.0, k + 1 == g.lunettes.size () ? g.end : (x + g.lunettes[k + 1]) / 2.0, snap});
	}
	// Distance a l'axe ou finit l'extrados d'une moitie : au mur, ou plus tot a la limite de sa travee.
	const auto limitOf = [&] (const Half &h) { return h.Reach () < reach - snap ? h.Reach () : reach; };
	std::vector<double> limits = {reach};
	for (const Half &h : halves)
		limits.push_back (limitOf (h));
	const Profile under = Intrados (g), back = Extrados (g, limits);
	for (Half &h : halves)
		while (std::fabs (back[h.last].offset - limitOf (h)) >= snap)
			++h.last;
	std::vector<Gap> gaps = {{nullptr, &halves.front (), g.start}};
	for (std::size_t i = 1; i + 1 < halves.size (); i += 2)
		gaps.push_back ({&halves[i], &halves[i + 1], halves[i].bound});
	gaps.push_back ({&halves.back (), nullptr, g.end});

	Builder out;
	const std::size_t foot = under.stations.size () - 1;
	const auto y = [&] (double side, double offset) { return g.axis + side * offset; };

	// Bandes d'un cylindre, `facing` : 1, vu d'en haut ; -1, d'en bas. L'image suit la section, de la clef vers les deux cotes.
	const auto bands = [&] (const Profile &p, double facing, const auto &lastOf) {
		const auto surface = [&] (const Point3 &from, const Point3 &to, double sense, double run, Point3 &outward) {
			const Point3 down = Unit ({to[0] - from[0], to[1] - from[1], to[2] - from[2]});
			const Point3 along = {sense * down[0], sense * down[1], sense * down[2]};
			const Point3 level = Unit ({down[1], -down[0], 0.0});   // generatrice
			outward = Cross (level, down);
			if (outward[2] * facing < 0.0)
				outward = {-outward[0], -outward[1], -outward[2]};
			const Point3 right = Cross (outward, along);
			return AffineUv {from, {Dot (right, from), sense * run}, right, along};
		};
		Point3 outward {};
		for (const Half &h : halves)
			for (std::size_t j = 0; j < lastOf (h); ++j)
			{
				const double xa = h.At (p[j].offset), xb = h.At (p[j + 1].offset), za = p[j].level, zb = p[j + 1].level;
				const AffineUv image = surface ({xa, g.axis, za}, {xb, g.axis, zb}, h.direction, p[j].run, outward);
				for (const double side : {-1.0, 1.0})
					out.Polygon ({{xa, y (side, p[j].offset), za}, {xb, y (side, p[j + 1].offset), zb}, {xb, y (side, reach), zb}, {xa, y (side, reach), za}}, outward, image);
			}
		for (const Gap &gap : gaps)
			for (std::size_t j = 0; j < lastOf (gap.left ? *gap.left : *gap.right); ++j)
				for (const double side : {-1.0, 1.0})
				{
					const double ya = y (side, p[j].offset), yb = y (side, p[j + 1].offset), za = p[j].level, zb = p[j + 1].level;
					const AffineUv image = surface ({0.0, ya, za}, {0.0, yb, zb}, side, p[j].run, outward);
					out.Polygon ({{gap.From (p[j].offset), ya, za}, {gap.To (p[j].offset), ya, za}, {gap.To (p[j + 1].offset), yb, zb}, {gap.From (p[j + 1].offset), yb, zb}}, outward, image);
				}
	};
	bands (under, -1.0, [&] (const Half &) { return foot; });
	for (const Gap &gap : gaps)
		for (const double side : {-1.0, 1.0})
		{
			const double xa = gap.From (g.halfSpan), xb = gap.To (g.halfSpan);
			const Point3 down = {0.0, 0.0, -1.0};
			out.Polygon ({{xa, y (side, g.halfSpan), g.springing}, {xb, y (side, g.halfSpan), g.springing}, {xb, y (side, reach), g.springing}, {xa, y (side, reach), g.springing}}, down, PlaneUv {down});
		}
	bands (back, 1.0, [] (const Half &h) { return h.last; });

	// Rive entre les deux demi-sections, de la clef au pied : chaque triangle avance sur celle dont l'angle suivant est le moindre.
	// `place` envoie (distance a l'axe, cote) dans le plan de la rive.
	const auto rim = [&] (std::size_t last, const Point3 &outward, const auto &place) {
		std::size_t i = 0, j = 0;
		while (i < last || j < foot)
		{
			const Point3 a = place (under[j].offset, under[j].level), b = place (back[i].offset, back[i].level);
			const bool lower = i == last || (j < foot && under[j + 1].angle <= back[i + 1].angle);
			const Profile::Station &next = lower ? under[++j] : back[++i];
			out.Polygon ({a, b, place (next.offset, next.level)}, outward, PlaneUv {outward});
		}
	};
	for (const double side : {-1.0, 1.0})
	{
		const Point3 outward = {0.0, side, 0.0};
		const double at = y (side, reach);
		for (const Half &h : halves)
			rim (h.last, outward, [&] (double offset, double level) { return Point3 {h.At (offset), at, level}; });
		for (const Gap &gap : gaps)
		{
			const Profile::Station &top = back[gap.Last ()];
			out.Polygon ({{gap.From (g.halfSpan), at, g.springing}, {gap.To (g.halfSpan), at, g.springing}, {gap.To (top.offset), at, top.level}, {gap.From (top.offset), at, top.level}}, outward, PlaneUv {outward});
		}
	}
	for (const Gap *gap : {&gaps.front (), &gaps.back ()})
	{
		const Point3 outward = {gap->left ? 1.0 : -1.0, 0.0, 0.0};
		const Profile::Station &top = back[gap->Last ()];
		for (const double side : {-1.0, 1.0})
		{
			rim (gap->Last (), outward, [&] (double offset, double level) { return Point3 {gap->bound, y (side, offset), level}; });
			out.Polygon ({{gap->bound, y (side, g.halfSpan), g.springing}, {gap->bound, y (side, reach), g.springing}, {gap->bound, y (side, reach), top.level}, {gap->bound, y (side, top.offset), top.level}}, outward, PlaneUv {outward});
		}
	}
	return out.Finish (uv);
}

} // namespace romanesque
} // namespace cgarchi
