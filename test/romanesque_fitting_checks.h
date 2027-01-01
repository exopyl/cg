#pragma once

// Controles des vantaux, des vitrages et des cloches, communs a l'eglise et a la basilique romanes : place de
// chaque piece par rapport a l'edifice et aux autres, tenue, scellements, cloches libres. Tout est lu sur le
// maillage ; les cotes viennent du registre RM-55 a RM-63, jamais de la grammaire.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <string>
#include <vector>

#include "romanesque_timber_checks.h"

namespace romanesque_checks
{

inline constexpr const char *kPanel = "roman.panneau";

// Structure : tout ce qui n'est ni vantail, ni vitrage, ni cloche, ni bois ou plancher de cloches.
enum class Fitting : unsigned char { Structure, Door, Glazing, Bells };

// Parement interieur de la facade d'un edifice a clocher ; tres loin a l'ouest s'il ne peut en avoir.
inline double InnerWest (const Model &m)
{
	if (m.values.count ("largeurClocher") == 0)
		return -1e9;
	return -(m.values.count ("longueur") != 0 ? m.values.at ("longueur") : m.values.at ("travee") * m.values.at ("travees")) / 2.0;
}

// Les pieces ajoutees se suivent : vantaux, vitrages, puis cloches ; la maconnerie et le toit d'une tour peuvent les
// separer, celles des absidioles les suivre, enduit compris : elles sont de l'edifice. Un bois de cloche est a
// l'ouest du parement interieur de la facade, ou aucun bois de la charpente n'est en entier.
inline std::vector<Fitting> FittingsOf (const Model &m)
{
	std::vector<Fitting> kinds;
	const double west = InnerWest (m);
	Fitting group = Fitting::Structure;
	for (std::size_t i = 0; i < m.pieces.size (); ++i)
	{
		const Piece &p = m.pieces[i];
		const Matter matter = m.matters[i].front ();
		if (matter == Matter::Bronze ||
		    (p.terminal == kTimber && std::all_of (p.v.begin (), p.v.end (), [&] (const V3 &v) { return v[0] < west + 1e-3; })))
			group = Fitting::Bells;
		else if (matter == Matter::Glass)
			group = Fitting::Glazing;
		else if (p.terminal == kPanel && group == Fitting::Structure)
			group = Fitting::Door;
		const bool built = p.terminal != kPanel && (matter == Matter::Rubble || matter == Matter::CutStone || matter == Matter::Tile || matter == Matter::Plaster || matter == Matter::Paving);
		kinds.push_back (built ? Fitting::Structure : group);
	}
	return kinds;
}

// L'edifice sans ces pieces.
inline Model StructureOf (const Model &m)
{
	const std::vector<Fitting> kinds = FittingsOf (m);
	Model bare = m;
	bare.pieces.clear ();
	bare.matters.clear ();
	bare.facets.clear ();
	auto facet = m.facets.begin ();
	for (std::size_t i = 0; i < m.pieces.size (); ++i)
	{
		const auto next = facet + static_cast<std::ptrdiff_t> (m.pieces[i].f.size ());
		if (kinds[i] == Fitting::Structure)
		{
			bare.pieces.push_back (m.pieces[i]);
			bare.matters.push_back (m.matters[i]);
			bare.facets.insert (bare.facets.end (), facet, next);
		}
		facet = next;
	}
	return bare;
}

// Dessus du plancher de la tour : 0,05 m sous l'appui des baies de cloches, au-dessus du faite du toit, unique, qui couvre
// aussi les bas-cotes s'il y en a.
inline double FloorOf (const Model &m)
{
	const double aisle = m.values.count ("basCote") != 0 ? m.values.at ("basCote") + m.values.at ("epaisseur") : 0.0;
	return m.values.at ("hauteur") + (m.values.at ("largeur") / 2.0 + m.values.at ("epaisseur") + aisle) * m.values.at ("pente") + 0.2 + 0.35 - 0.05;
}

struct FittingFaults
{
	std::size_t pieces = 0, tested = 0;
	std::size_t buried = 0;    // points dans l'edifice, hors des scellements
	std::size_t crossed = 0;   // points dans une autre de ces pieces, hors des assemblages
	std::size_t loose = 0;     // pieces que rien ne relie a la maconnerie
	std::size_t bared = 0;     // points d'un scellement hors de la maconnerie
	std::size_t tight = 0;     // points d'une cloche a moins de 3 cm d'autre chose que son mouton ou son battant
	std::string first;         // la premiere faute de chaque sorte

	std::size_t Bad () const { return buried + crossed + loose + bared + tight; }
	std::string Text () const
	{
		return "vantaux, vitrages, cloches : edifice " + std::to_string (buried) + ", traverse " + std::to_string (crossed) + ", sans tenue " + std::to_string (loose) +
		       ", scellement a nu " + std::to_string (bared) + ", cloche serree " + std::to_string (tight) + first + " ";
	}
};

struct Bounds
{
	V3 lo {1e9, 1e9, 1e9}, hi {-1e9, -1e9, -1e9};

	void Add (const V3 &p)
	{
		for (std::size_t k = 0; k < 3; ++k)
		{
			lo[k] = std::min (lo[k], p[k]);
			hi[k] = std::max (hi[k], p[k]);
		}
	}
	bool Meets (const Bounds &b, double gap) const
	{
		for (std::size_t k = 0; k < 3; ++k)
			if (lo[k] > b.hi[k] + gap || b.lo[k] > hi[k] + gap)
				return false;
		return true;
	}
	bool Holds (const V3 &p) const
	{
		for (std::size_t k = 0; k < 3; ++k)
			if (p[k] < lo[k] || p[k] > hi[k])
				return false;
		return true;
	}
};

inline Bounds BoundsOf (const Piece &p)
{
	Bounds b;
	for (const V3 &v : p.v)
		b.Add (v);
	return b;
}

inline FittingFaults FittingFaultsOf (const Model &m)
{
	const std::vector<Fitting> kinds = FittingsOf (m);
	FittingFaults faults;
	Bounds all;
	for (std::size_t i = 0; i < m.pieces.size (); ++i)
		if (kinds[i] != Fitting::Structure)
			for (const V3 &v : m.pieces[i].v)
				all.Add (v);

	// Matieres et groupes, une liste de faces chacun ; un pan de bois, un plancher et un mouton sont `frames`.
	std::vector<Facet> masonry, others, boards, irons, glasses, bars, bells, clappers, frames;
	std::vector<std::size_t> firsts;
	std::size_t first = 0;
	for (std::size_t i = 0; i < m.pieces.size (); first += m.pieces[i].f.size (), ++i)
	{
		firsts.push_back (first);
		const Matter matter = m.matters[i].front ();
		const std::string &t = m.pieces[i].terminal;
		std::vector<Facet> &list = kinds[i] == Fitting::Structure ? (t == "roman.mur" || t == "roman.abside" || t == "roman.boite" || t == "roman.sol" ? masonry : others)
		                           : kinds[i] == Fitting::Door    ? (matter == Matter::Timber ? boards : irons)
		                           : kinds[i] == Fitting::Glazing ? (matter == Matter::Glass ? glasses : bars)
		                           : matter == Matter::Bronze     ? bells
		                           : matter == Matter::Iron       ? clappers
		                                                          : frames;
		for (std::size_t f = first; f < first + m.pieces[i].f.size (); ++f)
		{
			Bounds b;
			for (const V3 &v : m.facets[f].p)
				b.Add (v);
			if (b.lo[0] < all.hi[0] + 0.1 && b.hi[0] > all.lo[0] - 0.1)
				list.push_back (m.facets[f]);
		}
	}
	const UpRay inMasonry (masonry), inOthers (others), inBoards (boards), inIrons (irons), inGlass (glasses), inBars (bars), inBells (bells), inClappers (clappers),
	    inFrames (frames);
	const auto within = [] (const UpRay &ray, const V3 &q, int own = 0) {
		return ray.From (q).winding > own && ray.From ({q[0] + 1e-4, q[1] + 2e-4, q[2]}).winding > own;
	};
	const auto everywhere = [] (const V3 &, const V3 &) { return true; };

	struct Part
	{
		std::size_t     piece;
		Bounds          box;
		std::vector<V3> before;   // a 1 mm devant ses faces
	};
	std::vector<Part> parts;
	std::vector<char> held;
	for (std::size_t i = 0; i < m.pieces.size (); ++i)
	{
		if (kinds[i] == Fitting::Structure)
			continue;
		const Piece &piece = m.pieces[i];
		const Matter matter = m.matters[i].front ();
		Part part {i, BoundsOf (piece), {}};
		bool anchored = false;
		// Le fer d'un gond est le seul des ferrures a entrer dans le mur ; les bois du plancher y entrent, et
		// les moutons du clocher-mur : ceux qui sont sous l'appui des baies, ou sans beffroi.
		const bool door = kinds[i] == Fitting::Door, wood = matter == Matter::Timber, bell = matter == Matter::Bronze, clapper = kinds[i] == Fitting::Bells && matter == Matter::Iron;
		const bool arm = door && !wood && piece.terminal == kPanel && part.box.hi[2] - part.box.lo[2] < 0.04;
		const V3 axis = wood ? LongestEdge (piece) : V3 {};
		bool sealed = arm || kinds[i] == Fitting::Glazing;
		if (kinds[i] == Fitting::Bells && wood)
		{
			const bool tower = m.choices.at ("clocher") == "tour";
			// Un bois du plancher qui entre dans un mur est une solive ou une poutre : 0,2 m de cote, ou plus.
			sealed = !tower || (part.box.hi[2] < FloorOf (m) - 0.02 && part.box.hi[2] - part.box.lo[2] > 0.15);
		}
		V3 facing {};   // normale des deux grandes faces
		double widest = 0.0;
		for (std::size_t f = firsts[i]; f < firsts[i] + piece.f.size (); ++f)
			if (m.facets[f].area > widest)
			{
				widest = m.facets[f].area;
				facing = m.facets[f].n;
			}
		const V3 along = kinds[i] == Fitting::Glazing ? (part.box.hi[2] - part.box.lo[2] > 0.1 ? V3 {0.0, 0.0, 1.0} : Cross (facing, {0.0, 0.0, 1.0})) : V3 {};
		const double foot = part.box.lo[2], span = part.box.hi[2] - foot;
		std::vector<V3> points;
		for (std::size_t f = firsts[i]; f < firsts[i] + piece.f.size (); ++f)
		{
			const Facet &facet = m.facets[f];
			points.clear ();
			FinePoints (facet.p, facet.n, 0.1, everywhere, points);
			// Bout ou chant scelle : le pourtour d'un verre, les bouts d'une barre ou d'un bois, le bout ouest d'un gond.
			const bool end = sealed && (arm                                   ? facet.n[0] < -0.9
			                            : matter == Matter::Glass             ? std::fabs (Dot (facet.n, facing)) < 0.5
			                            : kinds[i] == Fitting::Glazing        ? std::fabs (Dot (facet.n, facing)) < 0.5 && std::fabs (Dot (facet.n, along)) > 0.5
			                                                                  : std::fabs (Dot (facet.n, axis)) > 0.9);
			for (const V3 &q : points)
			{
				++faults.tested;
				part.before.push_back (q);
				const auto count = [&] (std::size_t &sort, bool fault, const char *what) {
					if (fault && sort++ == 0)
						faults.first += std::string (" ; ") + what + " : " + cgarchi::romanesque::MatterName (matter) + " en " + std::to_string (q[0]) + " " + std::to_string (q[1]) + " " + std::to_string (q[2]);
				};
				const bool touches = within (inMasonry, q);
				anchored = anchored || touches;
				count (faults.bared, end && !touches, "a nu");
				const V3 in = {q[0] - 5e-3 * facet.n[0], q[1] - 5e-3 * facet.n[1], q[2] - 5e-3 * facet.n[2]};   // a 4 mm sous la face
				count (faults.buried, within (inOthers, in) || (!sealed && within (inMasonry, in)), "dans l'edifice");
				// Les assemblages : une entaille de moins de 4 mm ; fer dans fer, bois de beffroi dans bois de
				// beffroi ; le tenon d'une cloche dans son mouton ; la tete d'un battant dans sa cloche.
				// Pres d'une arete, une entaille de la face voisine suffirait : le point est a 3,5 mm de toutes les faces.
				const bool deep = bell || clapper || std::all_of (piece.f.begin (), piece.f.end (), [&] (const Tri &t) {
					const Facet &g = m.facets[firsts[i] + static_cast<std::size_t> (&t - piece.f.data ())];
					return Dot (g.n, Sub (g.p[0], in)) > 3.5e-3;
				});
				bool cross = within (inBoards, in, door && wood ? 1 : 0) || within (inGlass, in, matter == Matter::Glass ? 1 : 0);
				cross = cross || (!(door && !wood) && within (inIrons, in)) || (matter != Matter::Iron && within (inBars, in));
				cross = cross || (bell ? within (inBells, in, 1) || (q[2] < foot + 0.9 * span && within (inFrames, in)) || (q[2] < foot + 0.7 * span && within (inClappers, in))
				                  : clapper ? within (inFrames, in) || (q[2] < foot + 0.8 * span && within (inBells, in))
				                  : wood && kinds[i] == Fitting::Bells ? false
				                                                       : within (inFrames, in) || within (inBells, in) || within (inClappers, in));
				count (faults.crossed, deep && cross, "traverse");
			}
		}
		// Autour de la cloche, sous son mouton : ses sommets, ecartes de 3 cm de son axe.
		if (bell)
			for (const V3 &v : piece.v)
			{
				const double x = (part.box.lo[0] + part.box.hi[0]) / 2.0, y = (part.box.lo[1] + part.box.hi[1]) / 2.0, r = std::hypot (v[0] - x, v[1] - y);
				const V3 out = {v[0] + 0.03 * (v[0] - x) / std::max (r, 1e-3) + 7.3e-6, v[1] + 0.03 * (v[1] - y) / std::max (r, 1e-3) + 4.1e-6, v[2]};
				faults.tight += v[2] < foot + 0.85 * span && (within (inMasonry, out) || within (inOthers, out) || within (inFrames, out)) ? 1 : 0;
			}
		++faults.pieces;
		parts.push_back (std::move (part));
		held.push_back (anchored ? 1 : 0);
	}

	// Contact de proche en proche, depuis la maconnerie.
	const auto holds = [&] (const Part &part, const V3 &q) {
		if (!part.box.Holds (q))
			return false;
		int winding = 0;
		for (std::size_t f = firsts[part.piece]; f < firsts[part.piece] + m.pieces[part.piece].f.size (); ++f)
		{
			const Facet &facet = m.facets[f];
			if (std::fabs (facet.n[2]) < 1e-9)
				continue;
			const double sign = facet.n[2] > 0.0 ? 1.0 : -1.0;
			bool in = Dot (facet.n, Sub (facet.p[0], q)) * sign > 0.0;
			for (std::size_t k = 0; k < 3 && in; ++k)
			{
				const V3 &a = facet.p[k], &b = facet.p[(k + 1) % 3];
				in = sign * ((b[0] - a[0]) * (q[1] - a[1]) - (b[1] - a[1]) * (q[0] - a[0])) > 0.0;
			}
			winding += in ? static_cast<int> (sign) : 0;
		}
		return winding > 0;
	};
	const auto touch = [&] (const Part &a, const Part &b) {
		return a.box.Meets (b.box, 1e-3) && (std::any_of (a.before.begin (), a.before.end (), [&] (const V3 &q) { return holds (b, q); }) ||
		                                     std::any_of (b.before.begin (), b.before.end (), [&] (const V3 &q) { return holds (a, q); }));
	};
	std::vector<std::size_t> queue;
	for (std::size_t i = 0; i < parts.size (); ++i)
		if (held[i] != 0)
			queue.push_back (i);
	while (!queue.empty ())
	{
		const std::size_t i = queue.back ();
		queue.pop_back ();
		for (std::size_t j = 0; j < parts.size (); ++j)
			if (held[j] == 0 && touch (parts[i], parts[j]))
			{
				held[j] = 1;
				queue.push_back (j);
			}
	}
	faults.loose = static_cast<std::size_t> (std::count (held.begin (), held.end (), 0));
	return faults;
}

// Copie de `m` ou les sommets des pieces que retient `keeps (groupe, matiere, piece)` sont deplaces.
template <class Keeps, class Move>
Model WithFittings (Model m, Keeps keeps, Move move)
{
	const std::vector<Fitting> kinds = FittingsOf (m);
	std::size_t first = 0;
	for (std::size_t i = 0; i < m.pieces.size (); ++i)
	{
		Piece &piece = m.pieces[i];
		if (kinds[i] != Fitting::Structure && keeps (kinds[i], m.matters[i].front (), piece))
		{
			for (std::size_t f = first; f < first + piece.f.size (); ++f)
				for (V3 &p : m.facets[f].p)
					p = move (p);
			for (V3 &p : piece.v)
				p = move (p);
		}
		first += piece.f.size ();
	}
	return m;
}

} // namespace romanesque_checks
