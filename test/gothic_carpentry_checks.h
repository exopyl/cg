#pragma once

// Controles des charpentes de l'eglise gothique : chaque piece de bois portee par la maconnerie, directement ou par d'autres bois, et des deux
// cotes de son milieu ; aucun bois au jour, ni dans un voutain, ni dans un mur plus loin que son scellement. Longueurs en metres.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <map>
#include <string>
#include <vector>

#include "gothic_vault_checks.h"

namespace gothic_checks
{

inline bool IsTimber (const Piece &p) { return p.terminal == "roman.bois" || p.terminal == "gothique.bois"; }

inline std::size_t TimberCount (const Model &m)
{
	return static_cast<std::size_t> (std::count_if (m.pieces.begin (), m.pieces.end (), IsTimber));
}

// Piece convexe a faces planes.
struct Timber
{
	std::size_t        piece = 0;
	std::vector<Facet> facets;
	V3                 low {1e9, 1e9, 1e9}, high {-1e9, -1e9, -1e9};
	V3                 axis {};          // direction de sa plus longue arete
	double             from = 1e9, to = -1e9;   // etendue le long de l'axe

	bool Contains (const V3 &q) const
	{
		for (std::size_t k = 0; k < 3; ++k)
			if (q[k] < low[k] || q[k] > high[k])
				return false;
		return std::all_of (facets.begin (), facets.end (), [&q] (const Facet &f) { return Dot (f.n, Sub (q, f.p[0])) <= 0.0; });
	}
	bool Near (const Timber &t) const
	{
		for (std::size_t k = 0; k < 3; ++k)
			if (low[k] > t.high[k] + 0.01 || t.low[k] > high[k] + 0.01)
				return false;
		return true;
	}
	double Along (const V3 &q) const { return (Dot (q, axis) - from) / (to - from); }
};

inline std::vector<Timber> TimbersOf (const Model &m)
{
	const std::vector<std::size_t> first = FirstFacets (m);
	std::vector<Timber> timbers;
	for (std::size_t i = 0; i < m.pieces.size (); ++i)
	{
		if (!IsTimber (m.pieces[i]))
			continue;
		Timber t;
		t.piece = i;
		t.facets.assign (m.facets.begin () + static_cast<std::ptrdiff_t> (first[i]), m.facets.begin () + static_cast<std::ptrdiff_t> (first[i + 1]));
		double longest = 0.0;
		for (const Facet &f : t.facets)
			for (std::size_t k = 0; k < 3; ++k)
			{
				// Une diagonale de face est plus longue qu'une arete ; son triangle voisin est dans le meme plan.
				const V3 side = Sub (f.p[(k + 1) % 3], f.p[k]);
				const double l = Length (side);
				const bool diagonal = std::any_of (t.facets.begin (), t.facets.end (), [&] (const Facet &g) {
					return &g != &f && Dot (g.n, f.n) > 1.0 - 1e-6 && std::fabs (Dot (f.n, Sub (g.p[0], f.p[0]))) < 1e-4;
				}) && l > std::max (Length (Sub (f.p[(k + 2) % 3], f.p[(k + 1) % 3])), Length (Sub (f.p[k], f.p[(k + 2) % 3]))) - 1e-9;
				if (!diagonal && l > longest)
				{
					longest = l;
					t.axis = {side[0] / l, side[1] / l, side[2] / l};
				}
			}
		for (const V3 &v : m.pieces[i].v)
		{
			for (std::size_t k = 0; k < 3; ++k)
			{
				t.low[k] = std::min (t.low[k], v[k]);
				t.high[k] = std::max (t.high[k], v[k]);
			}
			t.from = std::min (t.from, Dot (v, t.axis));
			t.to = std::max (t.to, Dot (v, t.axis));
		}
		timbers.push_back (std::move (t));
	}
	return timbers;
}

struct CarpentryFaults
{
	std::size_t timbers = 0;
	std::size_t loose = 0;      // bois qu'aucune suite de bois ne relie a un mur, toits et voutes exclus
	std::size_t leaning = 0;    // bois sans contact dans l'un de ses deux tiers extremes
	std::size_t bare = 0;       // points sans toit au-dessus
	std::size_t inVault = 0;    // points dans une piece de voute
	std::size_t buried = 0;     // points a plus de 0,16 m dans la maconnerie
	std::size_t inOpening = 0;  // points dans l'epaisseur de la facade, hors de sa matiere
	double      clearance = 1e9;   // plus petit vide d'aplomb entre un bois et le dessus d'un voutain
	double      keyClearance = 1e9;   // et le dessus d'une clef
	std::string first;          // la premiere faute

	bool        None () const { return loose + leaning + bare + inVault + buried + inOpening == 0; }
	std::string Text () const
	{
		return std::to_string (timbers) + " bois : " + std::to_string (loose) + " en l'air, " + std::to_string (leaning) + " en porte-a-faux ; points au jour " + std::to_string (bare) +
		       ", dans une voute " + std::to_string (inVault) + ", trop loin dans un mur " + std::to_string (buried) + ", dans un jour " + std::to_string (inOpening) + " ; vide sur voutain " +
		       std::to_string (clearance) + ", sur clef " + std::to_string (keyClearance) + (first.empty () ? "" : " ; " + first);
	}
};

// Hauteur de la plus haute face au-dessous de `q` ; -1e9 s'il n'y en a pas.
class Floors
{
public:
	explicit Floors (const std::vector<Facet> &facets)
	{
		for (const Facet &f : facets)
			if (f.n[2] > 1e-9)
				for (long x = Cell (std::min ({f.p[0][0], f.p[1][0], f.p[2][0]})); x <= Cell (std::max ({f.p[0][0], f.p[1][0], f.p[2][0]})); ++x)
					for (long y = Cell (std::min ({f.p[0][1], f.p[1][1], f.p[2][1]})); y <= Cell (std::max ({f.p[0][1], f.p[1][1], f.p[2][1]})); ++y)
						m_cells[{x, y}].push_back (f);
	}

	double Under (const V3 &q) const
	{
		double highest = -1e9;
		const auto cell = m_cells.find ({Cell (q[0]), Cell (q[1])});
		if (cell == m_cells.end ())
			return highest;
		for (const Facet &f : cell->second)
		{
			bool in = true;
			for (std::size_t k = 0; k < 3 && in; ++k)
			{
				const V3 &a = f.p[k], &b = f.p[(k + 1) % 3];
				in = (b[0] - a[0]) * (q[1] - a[1]) - (b[1] - a[1]) * (q[0] - a[0]) >= 0.0;
			}
			const double z = f.p[0][2] - (f.n[0] * (q[0] - f.p[0][0]) + f.n[1] * (q[1] - f.p[0][1])) / f.n[2];
			if (in && z <= q[2])
				highest = std::max (highest, z);
		}
		return highest;
	}

private:
	static long Cell (double x) { return static_cast<long> (std::floor (x / 0.25)); }

	std::map<std::array<long, 2>, std::vector<Facet>> m_cells;
};

// `pitch` : ecart des points pris sur chaque face des bois.
inline CarpentryFaults CarpentryOf (const Model &m, double pitch)
{
	constexpr double kInner = 0.05, kGrip = 0.16;   // nu interieur de la facade ; plus long scellement, et 1 cm
	const std::vector<std::size_t> first = FirstFacets (m);
	std::vector<Facet> masonry, roofs, webs, keys, vaults;
	for (std::size_t i = 0; i < m.pieces.size (); ++i)
		if (!IsTimber (m.pieces[i]) && m.pieces[i].terminal != "gothique.voute" && m.pieces[i].terminal != "gothique.voute_abside")
		{
			std::vector<Facet> &group = m.facets[first[i]].matter == Matter::Slate ? roofs : masonry;
			group.insert (group.end (), m.facets.begin () + static_cast<std::ptrdiff_t> (first[i]), m.facets.begin () + static_cast<std::ptrdiff_t> (first[i + 1]));
		}
	for (const VaultRange &v : VaultsOf (m))
	{
		const auto take = [&] (std::vector<Facet> &group, std::size_t from, std::size_t to) {
			group.insert (group.end (), m.facets.begin () + static_cast<std::ptrdiff_t> (first[from]), m.facets.begin () + static_cast<std::ptrdiff_t> (first[to]));
		};
		take (vaults, v.first, v.first + v.Size ());
		take (webs, v.Web (0), v.Web (v.Webs ()));
		take (keys, v.first + v.Size () - 1, v.first + v.Size ());
	}
	const UpRay inMasonry (masonry), inRoof (roofs), inVault (vaults);
	const Floors onWebs (webs), onKeys (keys);
	const std::vector<Timber> timbers = TimbersOf (m);

	CarpentryFaults faults;
	faults.timbers = timbers.size ();
	const auto note = [&] (const std::string &what, const Timber &t, const V3 &q) {
		if (faults.first.empty ())
			faults.first = what + ", piece " + std::to_string (t.piece) + " en " + std::to_string (q[0]) + " " + std::to_string (q[1]) + " " + std::to_string (q[2]);
	};
	std::vector<std::vector<std::size_t>> touching (timbers.size ());
	std::vector<bool> held (timbers.size (), false);
	std::vector<std::array<double, 2>> reach (timbers.size (), {1e9, -1e9});   // etendue des contacts, le long de l'axe
	const auto contact = [&] (std::size_t i, const V3 &q) {
		const double t = timbers[i].Along (q);
		reach[i] = {std::min (reach[i][0], t), std::max (reach[i][1], t)};
	};
	std::map<long, std::vector<std::size_t>> byX;
	for (std::size_t i = 0; i < timbers.size (); ++i)
		for (long x = std::lround (std::floor (timbers[i].low[0] - 0.02)); x <= std::lround (std::floor (timbers[i].high[0] + 0.02)); ++x)
			byX[x].push_back (i);
	for (std::size_t i = 0; i < timbers.size (); ++i)
	{
		const Timber &t = timbers[i];
		for (const Facet &f : t.facets)
			for (const V3 &q : Before (f, pitch))
			{
				if (inRoof.From (q).winding <= 0 && inRoof.From (q).sky && faults.bare++ == 0)
					note ("au jour", t, q);
				if (inVault.From (q).winding > 0 && faults.inVault++ == 0)
					note ("dans une voute", t, q);
				const bool inStone = inMasonry.From (q).winding > 0;
				if (inStone)
				{
					held[i] = true;
					contact (i, q);
					bool shallow = false;
					const V3 along = {kGrip * t.axis[0], kGrip * t.axis[1], kGrip * t.axis[2]};
					for (const V3 &way : {along, V3 {-along[0], -along[1], -along[2]}, V3 {kGrip, 0.0, 0.0}, V3 {-kGrip, 0.0, 0.0}, V3 {0.0, kGrip, 0.0}, V3 {0.0, -kGrip, 0.0}, V3 {0.0, 0.0, kGrip}, V3 {kGrip, kGrip, 0.0},
					                      V3 {kGrip, -kGrip, 0.0}, V3 {-kGrip, kGrip, 0.0}, V3 {-kGrip, -kGrip, 0.0}})
						shallow = shallow || inMasonry.From ({q[0] + way[0], q[1] + way[1], q[2] + way[2]}).winding <= 0;
					if (!shallow && faults.buried++ == 0)
						note ("trop loin dans un mur", t, q);
				}
				else if (q[0] < kInner && faults.inOpening++ == 0)
					note ("dans un jour", t, q);
				if (f.n[2] < -0.1)
				{
					faults.clearance = std::min (faults.clearance, q[2] - onWebs.Under (q));
					faults.keyClearance = std::min (faults.keyClearance, q[2] - onKeys.Under (q));
				}
				for (const std::size_t j : byX.at (std::lround (std::floor (q[0]))))
					if (j != i && timbers[j].Contains (q))
					{
						touching[i].push_back (j);
						touching[j].push_back (i);
						contact (i, q);
						contact (j, q);
					}
			}
	}
	std::vector<std::size_t> next;
	for (std::size_t i = 0; i < timbers.size (); ++i)
		if (held[i])
			next.push_back (i);
	while (!next.empty ())
	{
		const std::size_t i = next.back ();
		next.pop_back ();
		for (const std::size_t j : touching[i])
			if (!held[j])
			{
				held[j] = true;
				next.push_back (j);
			}
	}
	for (std::size_t i = 0; i < timbers.size (); ++i)
	{
		if (!held[i] && faults.loose++ == 0)
			note ("en l'air", timbers[i], timbers[i].low);
		if (!(reach[i][0] <= 1.0 / 3.0 && reach[i][1] >= 2.0 / 3.0) && faults.leaning++ == 0)
			note ("en porte-a-faux", timbers[i], timbers[i].low);
	}
	return faults;
}

} // namespace gothic_checks
