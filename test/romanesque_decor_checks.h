#pragma once

// Controles du decor de pierre communs a l'eglise et a la basilique romanes : corniches,
// bandeaux et chaperon plaques a un parement plein, hors des tuiles, des bois, de la
// maconnerie et les uns des autres. Tout est lu sur le maillage, jamais dans la grammaire.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <string>
#include <vector>

#include "romanesque_timber_checks.h"

namespace romanesque_checks
{

inline constexpr const char *kMoulding = "roman.moulure";
inline constexpr const char *kCorbel = "roman.corbeau";
inline constexpr const char *kRing = "roman.anneau";

inline bool IsDecor (const std::string &terminal)
{
	return terminal == kMoulding || terminal == kCorbel || terminal == kRing;
}

struct DecorFaults
{
	std::size_t pieces = 0, tested = 0;
	std::size_t loose = 0;     // pieces sans contact avec un mur
	std::size_t bared = 0;     // points du dos d'une piece devant une baie ou le vide
	std::size_t inTile = 0;    // points d'une piece dans une couverture
	std::size_t inTimber = 0;
	std::size_t buried = 0;    // points d'une piece droite dans un mur, un contrefort ou un solin
	std::size_t crossed = 0;   // points d'une piece dans une autre piece du decor

	std::size_t Bad () const { return loose + bared + inTile + inTimber + buried + crossed; }
	std::string Text () const
	{
		return "sans contact " + std::to_string (loose) + ", dos a nu " + std::to_string (bared) + ", tuile " + std::to_string (inTile) + ", bois " +
		       std::to_string (inTimber) + ", mur " + std::to_string (buried) + ", decor " + std::to_string (crossed);
	}
};

// Toit de l'abside, lu sur le couronnement : dessous de la tuile au point (x, y), sur ses facettes.
struct ApseRoof
{
	double centre = 0.0, apex = 0.0, slope = 0.0, step = 1.0, rim = 0.0;   // step : angle d'une facette ; rim : rayon de l'egout

	explicit ApseRoof (const Model &m)
	{
		centre = m.values.at ("epaisseur") + (m.values.count ("longueur") ? m.values.at ("longueur") : m.values.at ("travee") * m.values.at ("travees")) / 2.0;
		slope = m.values.at ("pente");
		step = 2.0 * 3.14159265358979323846 / (8.0 * std::ceil (m.values.at ("segments") / 8.0));
		for (const Piece &p : m.pieces)
			if (p.terminal == "roman.couronnement")
				for (const V3 &v : p.v)
				{
					apex = std::max (apex, v[2]);
					rim = std::max (rim, std::hypot (v[0] - centre, v[1]));
				}
	}

	// Rayon des sommets de la facette ou est q, a la meme hauteur du toit.
	double Reach (const V3 &q) const
	{
		const double r = std::hypot (q[0] - centre, q[1]), a = std::atan2 (q[1], q[0] - centre) / step;
		return r * std::cos ((a - std::floor (a) - 0.5) * step) / std::cos (step / 2.0);
	}
	double Under (const V3 &q) const { return apex - 0.2 - slope * Reach (q); }
	bool Covers (const V3 &q) const
	{
		return q[0] > centre && Reach (q) < rim - 1e-3 && q[2] > Under (q) + 1e-3 && q[2] < Under (q) + 0.2 - 1e-3;
	}
};

// `capping` : les prismes de pierre taillee sont des chaperons, et comptent dans le decor.
inline DecorFaults DecorFaultsOf (const Model &m, bool capping)
{
	struct Part
	{
		const Piece *piece;
		std::size_t  first;
	};
	std::vector<Part> parts;
	std::vector<Facet> masonry, straight, tiles, timbers, decor;
	std::size_t first = 0;
	for (const Piece &piece : m.pieces)
	{
		const auto from = m.facets.begin () + static_cast<std::ptrdiff_t> (first), to = from + static_cast<std::ptrdiff_t> (piece.f.size ());
		const bool cap = capping && piece.terminal == "roman.prisme" && from->matter == Matter::CutStone;
		const auto into = [&] (std::vector<Facet> &list) { list.insert (list.end (), from, to); };
		if (cap || IsDecor (piece.terminal))
		{
			parts.push_back ({&piece, first});
			into (decor);
		}
		else if (piece.terminal == kTimber)
			into (timbers);
		else if (piece.terminal == "roman.prisme" && from->matter == Matter::Tile)
			into (tiles);
		else
		{
			into (masonry);
			// Prisme de pierre qui n'est pas un chaperon : solin.
			if (piece.terminal == "roman.mur" || piece.terminal == "roman.boite" || piece.terminal == "roman.prisme")
				into (straight);
		}
		first += piece.f.size ();
	}
	const UpRay inMasonry (masonry), inStraight (straight), inTiles (tiles), inTimbers (timbers), inDecor (decor);
	const ApseRoof roof (m);
	const auto everywhere = [] (const V3 &, const V3 &) { return true; };
	const auto solid = [&] (const V3 &q) { return inMasonry.From (q).winding > 0 || inMasonry.From ({q[0] + 1e-4, q[1] + 2e-4, q[2]}).winding > 0; };
	DecorFaults faults;
	std::vector<V3> points;
	for (const Part &part : parts)
	{
		++faults.pieces;
		const std::string &terminal = part.piece->terminal;
		const bool cap = terminal == "roman.prisme", curved = terminal == kRing || terminal == kCorbel;
		// Contacts par normale : -x, +x, -y, +y ; ou vers l'axe de l'abside.
		std::array<std::size_t, 4> contacts {};
		std::size_t touching = 0;
		V3 low = part.piece->v.front (), high = low, middle {};
		for (const V3 &p : part.piece->v)
			for (int k = 0; k < 3; ++k)
			{
				low[k] = std::min (low[k], p[k]);
				high[k] = std::max (high[k], p[k]);
				middle[k] += p[k] / static_cast<double> (part.piece->v.size ());
			}
		const std::size_t along = high[0] - low[0] > high[1] - low[1] ? 0 : 1;
		const auto side = [] (const V3 &n) { return n[0] < -0.999 ? 0 : n[0] > 0.999 ? 1 : n[1] < -0.999 ? 2 : n[1] > 0.999 ? 3 : -1; };
		for (std::size_t f = part.first; f < part.first + part.piece->f.size (); ++f)
		{
			const Facet &facet = m.facets[f];
			points.clear ();
			FinePoints (facet.p, facet.n, 0.3, everywhere, points);
			for (const V3 &q : points)
			{
				++faults.tested;
				if (solid (q))
				{
					++touching;
					if (side (facet.n) >= 0)
						++contacts[static_cast<std::size_t> (side (facet.n))];
				}
				// Dans la piece, a 3 mm sous la face ; pour une moulure droite, convexe, vers le
				// milieu de sa section, et plus encore loin de ses bouts, qui peuvent etre a onglet :
				// un point voisin du parement y resterait colle.
				V3 in = {q[0] - 4e-3 * facet.n[0], q[1] - 4e-3 * facet.n[1], q[2] - 4e-3 * facet.n[2]};
				if (terminal == kMoulding)
				{
					V3 toward = Sub (middle, q);
					const double lengthwise = std::clamp (toward[along], -15e-3, 15e-3);
					toward[along] = 0.0;
					const double step = std::min (1.0, 9e-3 / Length (toward));
					in = {q[0] + step * toward[0], q[1] + step * toward[1], q[2] + step * toward[2]};
					in[along] += lengthwise;
				}
				faults.inTile += inTiles.From (in).winding > 0 || (curved ? in[2] > roof.Under (in) + 1e-3 : roof.Covers (in)) ? 1 : 0;
				faults.inTimber += inTimbers.From (in).winding > 0 ? 1 : 0;
				faults.buried += !curved && inStraight.From (in).winding > 0 ? 1 : 0;
				faults.crossed += inDecor.From (in).winding > 1 ? 1 : 0;
			}
		}
		faults.loose += touching == 0 ? 1 : 0;
		if (cap || touching == 0)
			continue;
		const int back = static_cast<int> (std::max_element (contacts.begin (), contacts.end ()) - contacts.begin ());
		for (std::size_t f = part.first; f < part.first + part.piece->f.size (); ++f)
		{
			const Facet &facet = m.facets[f];
			const V3 radial = {facet.p[0][0] - roof.centre, facet.p[0][1], 0.0};
			if (curved ? Dot (facet.n, radial) > -0.9 * Length (radial) : side (facet.n) != back)
				continue;
			points.clear ();
			FinePoints (facet.p, facet.n, 0.1, everywhere, points);
			for (const V3 &q : points)
				faults.bared += solid (q) ? 0 : 1;
		}
	}
	return faults;
}

// Copie de `m` ou les sommets du decor sont deplaces.
template <class Move>
Model WithDecor (Model m, Move move)
{
	std::size_t first = 0;
	for (Piece &piece : m.pieces)
	{
		if (IsDecor (piece.terminal))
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

inline std::size_t DecorCount (const std::vector<Piece> &pieces, const std::string &terminal)
{
	return static_cast<std::size_t> (std::count_if (pieces.begin (), pieces.end (), [&] (const Piece &p) { return p.terminal == terminal; }));
}

} // namespace romanesque_checks
