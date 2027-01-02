#pragma once

// Controles du decor de pierre communs a l'eglise et a la basilique romanes : corniches,
// bandeaux, chaperon, encadrements des baies et chaines d'angle plaques a un parement plein, hors
// des tuiles, des bois, de la maconnerie, du jour des baies et les uns des autres. Tout est lu sur le
// maillage, jamais dans la grammaire.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "romanesque_fitting_checks.h"
#include "romanesque_ridge_checks.h"
#include "romanesque_timber_checks.h"

namespace romanesque_checks
{

inline constexpr const char *kMoulding = "roman.moulure";
inline constexpr const char *kCorbel = "roman.corbeau";
inline constexpr const char *kRing = "roman.anneau";
inline constexpr const char *kArcading = "roman.arcature";

inline constexpr const char *kVoussoir = "roman.claveau";
inline constexpr const char *kJambStone = "roman.piedroit";
inline constexpr const char *kQuoin = "roman.harpe";

// Pierre d'un encadrement ou d'une chaine d'angle.
inline bool IsDressing (const std::string &terminal)
{
	return terminal == kVoussoir || terminal == kJambStone || terminal == kQuoin;
}

inline bool IsDecor (const std::string &terminal)
{
	return terminal == kMoulding || terminal == kCorbel || terminal == kRing || terminal == kArcading || IsDressing (terminal);
}

inline constexpr const char *kCourse = "roman.assise";      // socle, imposte
inline constexpr const char *kTurned = "roman.tournee";     // base, fut
inline constexpr const char *kCapital = "roman.chapiteau";
inline constexpr const char *kArchivolt = "roman.archivolte";
inline constexpr const char *kLintel = "roman.linteau";
inline constexpr const char *kTympanum = "roman.tympan";

// Piece logee dans l'ouverture du portail.
inline bool IsPortalPiece (const std::string &terminal)
{
	return terminal == kCourse || terminal == kTurned || terminal == kCapital || terminal == kArchivolt || terminal == kLintel || terminal == kTympanum;
}

// Fleche de pierre d'une tour : une assise a fruit, haute de plus d'un metre ; elle est de la maconnerie.
inline bool IsSpire (const Piece &piece)
{
	if (piece.terminal != kCourse)
		return false;
	const Bounds b = BoundsOf (piece);
	return b.hi[2] - b.lo[2] > 1.0;
}

// Sol releve ou marche du sanctuaire : une assise de dallage.
inline bool IsPaving (const Piece &piece, Matter matter) { return piece.terminal == kCourse && matter == Matter::Paving; }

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

// Toit d'une abside, lu sur son couronnement, par defaut le premier, celui de la nef : dessous de la tuile au point (x, y), sur ses facettes.
struct ApseRoof
{
	double centre = 0.0, axis = 0.0, apex = 0.0, slope = 0.0, step = 1.0, rim = 0.0;   // (centre, axis) : axe vertical ; step : angle d'une facette ; rim : rayon de l'egout

	explicit ApseRoof (const Model &m, const Piece *crown = nullptr)
	{
		for (const Piece &p : m.pieces)
			if (!crown && p.terminal == "roman.couronnement")
				crown = &p;
		centre = m.values.at ("epaisseur") + (m.values.count ("longueur") ? m.values.at ("longueur") : m.values.at ("travee") * m.values.at ("travees")) / 2.0;
		slope = m.values.at ("pente");
		step = 2.0 * 3.14159265358979323846 / (8.0 * std::ceil (m.values.at ("segments") / 8.0));
		if (!crown)
			return;
		double low = 1e9, high = -1e9, west = 1e9;
		for (const V3 &v : crown->v)
		{
			west = std::min (west, v[0]);
			low = std::min (low, v[1]);
			high = std::max (high, v[1]);
		}
		axis = std::round (1e5 * (low + high) / 2.0) / 1e5;
		centre = std::round (1e5 * west) / 1e5;   // un demi-tour, vers l'est
		for (const V3 &v : crown->v)
		{
			apex = std::max (apex, v[2]);
			rim = std::max (rim, Away (v));
		}
	}

	double Away (const V3 &q) const { return std::hypot (q[0] - centre, q[1] - axis); }

	// Rayon des sommets de la facette ou est q, a la meme hauteur du toit.
	double Reach (const V3 &q) const
	{
		const double r = Away (q), a = std::atan2 (q[1] - axis, q[0] - centre) / step;
		return r * std::cos ((a - std::floor (a) - 0.5) * step) / std::cos (step / 2.0);
	}
	double Under (const V3 &q) const { return apex - 0.2 - slope * Reach (q); }
	bool Covers (const V3 &q) const
	{
		return q[0] > centre && Reach (q) < rim - 1e-3 && q[2] > Under (q) + 1e-3 && q[2] < Under (q) + 0.2 - 1e-3;
	}
};

// Toits de toutes les absides, celui de la nef d'abord.
inline std::vector<ApseRoof> ApseRoofs (const Model &m)
{
	std::vector<ApseRoof> roofs;
	for (const Piece &p : m.pieces)
		if (p.terminal == "roman.couronnement")
			roofs.emplace_back (m, &p);
	if (roofs.empty ())
		roofs.emplace_back (m);
	return roofs;
}

// Abside d'une piece de milieu `q` : celle dont elle est au bord ; entre deux, celle dont l'egout est le plus proche au-dessus d'elle, car
// aucune pierre ne depasse l'egout de son toit. Une tablette en fait le tour : celle de son axe.
inline const ApseRoof &HomeOf (const std::vector<ApseRoof> &roofs, const V3 &q, bool around)
{
	const auto cost = [&] (const ApseRoof &roof) {
		if (around)
			return std::fabs (q[1] - roof.axis);
		const double away = std::fabs (roof.Away (q) - roof.rim + 0.3);   // du nu de son mur, a 0,3 m en deca de l'egout
		const double under = roof.apex - roof.slope * roof.rim - q[2];
		return away < 0.25 ? std::min (1.0, std::fabs (under) / 100.0 + (under < 0.0 ? 0.5 : 0.0)) : 1.0 + away;
	};
	return *std::min_element (roofs.begin (), roofs.end (), [&] (const ApseRoof &a, const ApseRoof &b) { return cost (a) < cost (b); });
}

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
		const bool tile = (piece.terminal == "roman.prisme" || piece.terminal == kMoulding) && from->matter == Matter::Tile;   // un versant
		if (cap || (IsDecor (piece.terminal) && !tile))
		{
			parts.push_back ({&piece, first});
			into (decor);
		}
		else if (IsRidgePiece (piece, from->matter) || tile)
			into (tiles);
		else if (IsPaving (piece, from->matter) || IsSpire (piece))
			into (masonry);
		else if (IsPortalPiece (piece.terminal))
			into (decor);
		else if (piece.terminal == kTimber)
			into (timbers);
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
	const std::vector<ApseRoof> roofs = ApseRoofs (m);
	const bool round = roofs.front ().rim > 0.0;
	const auto everywhere = [] (const V3 &, const V3 &) { return true; };
	const auto solid = [&] (const V3 &q) { return inMasonry.From (q).winding > 0 || inMasonry.From ({q[0] + 1e-4, q[1] + 2e-4, q[2]}).winding > 0; };
	DecorFaults faults;
	std::vector<V3> points;
	for (const Part &part : parts)
	{
		++faults.pieces;
		const std::string &terminal = part.piece->terminal;
		// Une pierre plaquee au mur de l'abside entre dans ce mur ; ailleurs, elle le touche.
		const bool inApse = round && IsDressing (terminal) && std::any_of (part.piece->v.begin (), part.piece->v.end (), [&] (const V3 &p) {
			return std::any_of (roofs.begin (), roofs.end (), [&p] (const ApseRoof &r) { return p[0] > r.centre + 0.1 && std::hypot (p[0] - r.centre, p[1] - r.axis) < r.rim; });
		});
		const bool cap = terminal == "roman.prisme", curved = terminal == kRing || terminal == kCorbel || inApse;
		// Aire au contact par normale : -x, +x, -y, +y.
		std::array<double, 4> contacts {};
		// Points d'une pierre d'encadrement ou d'angle, au contact ou non, par plan : normale et position, en mm.
		std::map<std::array<long, 2>, std::array<std::size_t, 2>> planes;
		std::size_t touching = 0;
		V3 low = part.piece->v.front (), high = low, middle {};
		for (const V3 &p : part.piece->v)
			for (int k = 0; k < 3; ++k)
			{
				low[k] = std::min (low[k], p[k]);
				high[k] = std::max (high[k], p[k]);
				middle[k] += p[k] / static_cast<double> (part.piece->v.size ());
			}
		const ApseRoof &roof = HomeOf (roofs, middle, terminal == kRing);
		const auto tiled = [&] (const V3 &q) {
			return (curved && q[2] > roof.Under (q) + 1e-3) || std::any_of (roofs.begin (), roofs.end (), [&] (const ApseRoof &r) { return r.Covers (q); });
		};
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
				const bool touches = solid (q);
				if (IsDressing (terminal) && !curved && side (facet.n) >= 0)
					++planes[{side (facet.n), std::lround (1e3 * Dot (facet.n, facet.p[0]))}][touches ? 0 : 1];
				if (touches)
				{
					++touching;
					if (side (facet.n) >= 0)
						contacts[static_cast<std::size_t> (side (facet.n))] += facet.area / static_cast<double> (points.size ());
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
				faults.inTile += inTiles.From (in).winding > 0 || tiled (in) ? 1 : 0;
				faults.inTimber += inTimbers.From (in).winding > 0 ? 1 : 0;
				faults.buried += !curved && inStraight.From (in).winding > 0 ? 1 : 0;
				faults.crossed += inDecor.From (in).winding > 1 ? 1 : 0;
			}
		}
		if (IsDressing (terminal) && !curved)
		{
			// Le dos, ou les deux dos d'une equerre, est en entier contre le mur.
			std::size_t backs = 0;
			for (const auto &[plane, count] : planes)
				if (count[0] > 0)
				{
					++backs;
					faults.bared += count[1];
				}
			faults.loose += backs == (terminal == kQuoin ? 2u : 1u) ? 0 : 1;
			continue;
		}
		faults.loose += touching == 0 ? 1 : 0;
		if (cap || touching == 0)
			continue;
		const int back = static_cast<int> (std::max_element (contacts.begin (), contacts.end ()) - contacts.begin ());
		for (std::size_t f = part.first; f < part.first + part.piece->f.size (); ++f)
		{
			const Facet &facet = m.facets[f];
			const V3 radial = {facet.p[0][0] - roof.centre, facet.p[0][1] - roof.axis, 0.0};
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

// Baie ouverte sur le dehors, hors portail et arcades : milieu de l'appui au nu exterieur.
struct Opening
{
	V3     foot {}, across {}, out {};
	double width = 0.0, height = 0.0;
	double offset = 0.0;   // du centre d'une branche du cintre a l'axe ; 0 : plein cintre
	int    apse = -1;      // rang de son abside, celle de la nef d'abord ; -1 : mur droit

	// Fleche du cintre, ou de son parallele plus large de `beyond` de chaque cote.
	double Rise (double beyond = 0.0) const
	{
		const double r = width / 2.0 + beyond;
		return std::sqrt (r * (r + 2.0 * offset));
	}
	double Springing () const { return height - Rise (); }
};

// Ecart des centres d'une baie large de `width`, dont la brisure est le parametre `name` ; 0 pour un edifice sans ce parametre.
inline double OffsetOf (const Model &m, const char *name, double width)
{
	return m.values.count (name) != 0 ? width / 2.0 * (2.0 * m.values.at (name) - 1.0) : 0.0;
}

// Dessous du faite du toit : les baies de cloches, en plein cintre, sont au-dessus.
inline double BellsAbove (const Model &m)
{
	return m.values.count ("largeurClocher") != 0 ? FloorOf (m) - 0.35 : 1e9;
}

// Hauteur des fenetres de l'abside, en largeurs : celle des fenetres basses, si l'edifice les distingue des hautes.
inline double ApseWindowRatio (const Model &m)
{
	return m.values.at (m.values.count ("elancementBas") != 0 ? "elancementBas" : "elancement");
}

// Baies lues sur les murs : un appui est une face de pierre taillee tournee vers le haut, bordee par le
// nu exterieur ; la clef est le premier sommet de l'intrados au-dessus de son milieu.
inline std::vector<Opening> OpeningsOf (const Model &m)
{
	std::vector<Opening> openings;
	const ApseRoof roof (m);
	// Le dehors est du cote oppose a l'axe de l'edifice ; pour les murs de la tour, a celui de son toit : pavillon, cone, la piece
	// tournee la plus haute de toutes, fleche de pierre ou toit a deux versants.
	double tower = 0.0, summit = -1e9;
	for (const Piece &piece : m.pieces)
	{
		const Bounds b = BoundsOf (piece);
		const bool west = (b.lo[0] + b.hi[0]) / 2.0 < -roof.centre;
		const bool spire = piece.terminal == "roman.pyramide" || (b.hi[2] > summit && (piece.terminal == "roman.tournee" || (west && (IsSpire (piece) || piece.terminal == "roman.prisme"))));
		summit = std::max (summit, b.hi[2]);
		if (spire)
			tower = (b.lo[0] + b.hi[0]) / 2.0;
	}
	std::size_t first = 0;
	int apses = 0;
	for (const Piece &piece : m.pieces)
	{
		const std::size_t from = first, to = first += piece.f.size ();
		const bool apse = piece.terminal == "roman.abside";
		if (piece.terminal != "roman.mur" && !apse)
			continue;
		if (apse)
		{
			// Celle de la nef, puis les absidioles, qui n'ont qu'une fenetre au plus.
			const bool side = apses > 0;
			const Bounds around = BoundsOf (piece);
			const double axis = side ? std::round (1e5 * (around.lo[1] + around.hi[1]) / 2.0) / 1e5 : 0.0;
			const double r = m.values.at (side ? "absidiole" : "abside") / 2.0 + m.values.at ("epaisseur"), w = m.values.at ("fenetre");
			double sill = 1e9;
			for (std::size_t f = from; f < to; ++f)
				for (const V3 &p : m.facets[f].p)
					if (m.facets[f].matter == Matter::CutStone && m.facets[f].n[2] > 1e-3 && std::fabs (std::hypot (p[0] - roof.centre, p[1] - axis) - r) < 1e-3)
						sill = std::min (sill, p[2]);
			const int all = static_cast<int> (m.values.at ("fenetresAbside")), n = side ? std::min (all, 1) : all;
			for (int k = 0; k < n; ++k)
			{
				const double a = (k - (n - 1) / 2.0) * 3.14159265358979323846 / (n + 1);
				openings.push_back ({{roof.centre + r * std::cos (a), axis + r * std::sin (a), sill}, {-std::sin (a), std::cos (a), 0.0}, {std::cos (a), std::sin (a), 0.0}, w, w * ApseWindowRatio (m), OffsetOf (m, "brisureFenetres", w), apses});
			}
			++apses;
			continue;
		}
		V3 low = piece.v.front (), high = low;
		for (const V3 &p : piece.v)
			for (int k = 0; k < 3; ++k)
			{
				low[k] = std::min (low[k], p[k]);
				high[k] = std::max (high[k], p[k]);
			}
		const std::size_t normal = high[0] - low[0] < high[1] - low[1] ? 0 : 1, along = 1 - normal;
		const double middle = normal == 0 && high[0] < 1e-3 - roof.centre ? tower : 0.0;
		const double side = high[normal] + low[normal] > 2.0 * middle ? 1.0 : -1.0, plane = side > 0 ? high[normal] : low[normal];
		for (std::size_t f = from; f < to; ++f)
		{
			const Facet &facet = m.facets[f];
			if (facet.matter != Matter::CutStone || facet.n[2] < 1e-3)
				continue;
			for (int k = 0; k < 3; ++k)
			{
				const V3 &a = facet.p[k], &b = facet.p[(k + 1) % 3];
				if (std::fabs (a[normal] - plane) > 1e-4 || std::fabs (b[normal] - plane) > 1e-4 || a[2] < 0.1)
					continue;
				Opening o;
				o.width = std::fabs (a[along] - b[along]);
				o.foot = {(a[0] + b[0]) / 2.0, (a[1] + b[1]) / 2.0, a[2]};
				o.across[along] = 1.0;
				o.out[normal] = side;
				double crown = 1e9;
				for (const V3 &p : piece.v)
					if (std::fabs (p[normal] - plane) < 1e-4 && std::fabs (p[along] - o.foot[along]) < 1e-3 && p[2] > a[2] + o.width / 2.0)
						crown = std::min (crown, p[2]);
				o.height = crown - a[2];
				o.offset = a[2] > BellsAbove (m) ? 0.0 : OffsetOf (m, "brisureFenetres", o.width);
				openings.push_back (o);
			}
		}
	}
	return openings;
}

// Portail, lu sur le mur le plus a l'ouest : `mouth`, l'ouverture au nu exterieur, ressauts compris ;
// `passage`, le jour libre d'un parement a l'autre.
struct Portal
{
	Opening mouth, passage;
};

inline Portal PortalOf (const Model &m)
{
	const Piece *wall = nullptr;
	double plane = 1e9;
	for (const Piece &p : m.pieces)
		if (p.terminal == "roman.mur")
		{
			double low = 1e9, high = -1e9;
			for (const V3 &v : p.v)
			{
				low = std::min (low, v[0]);
				high = std::max (high, v[0]);
			}
			// Une facade est mince le long de X et porte un sommet dans l'axe : la clef de son portail.
			const bool facade = high - low < m.values.at ("epaisseur") + 1e-3 && std::any_of (p.v.begin (), p.v.end (), [] (const V3 &v) { return std::fabs (v[1]) < 1e-3; });
			if (facade && low < plane - 1e-3)
			{
				wall = &p;
				plane = low;
			}
		}
	Portal portal;
	if (wall == nullptr)
		return portal;
	const auto read = [&] (bool outerFace) {
		double half = 1e9, crown = 1e9;
		for (const V3 &v : wall->v)
		{
			if (outerFace && std::fabs (v[0] - plane) > 1e-4)
				continue;
			if (std::fabs (v[2]) < 1e-3)
				half = std::min (half, std::fabs (v[1]));
			else if (std::fabs (v[1]) < 1e-3)
				crown = std::min (crown, v[2]);
		}
		return Opening {{plane, 0.0, 0.0}, {0.0, 1.0, 0.0}, {-1.0, 0.0, 0.0}, 2.0 * half, crown};
	};
	portal.mouth = read (true);
	portal.passage = read (false);
	portal.mouth.offset = portal.passage.offset = OffsetOf (m, "brisurePortail", portal.passage.width);
	return portal;
}

struct ClearBays
{
	std::size_t bays = 0, rays = 0, stopped = 0, unframed = 0;   // bays : fenetres et baies de cloches ; unframed : celles sans claveau a leur clef
	std::size_t shaded = 0;                                      // rayons d'une fenetre de mur gouttereau arretes au-dessus de `eaves`, et non comptes dans `stopped`
	std::size_t portalRays = 0, portalStopped = 0;               // a travers le passage, et devant les ressauts
	double      portalWidth = 0.0, portalHeight = 0.0;           // au nu exterieur
	std::size_t tympanumRays = 0, tympanumLeaks = 0;             // au-dessus du linteau du portail ; ceux qui passent
	double      headroom = 0.0;                                  // du passage, sous son linteau ou son cintre
	std::size_t glazed = 0, glassLeaks = 0;                      // fenetres vitrees ; rayons qui les traversent
	std::size_t bellBays = 0, bellRays = 0, bellStopped = 0;     // baies de cloches ; rayons, et ceux qu'une cloche ou son mouton arrete
	std::size_t leafRays = 0, leafLeaks = 0;                     // vantaux fermes : rayons du passage, et ceux qui le traversent
	std::size_t wayRays = 0, wayStopped = 0;                     // vantaux ouverts : le passage, puis la voie entre eux
};

// Rayons normaux au mur, a travers le jour de chaque baie jusqu'a 4 mm de ses bords et des facettes de
// son cintre, de 0,4 m dehors a 0,1 m au-dela du mur ; aucune piece de l'edifice ne les arrete. Dans une fenetre
// vitree, le verre et ses barlotieres les arretent tous, et eux seuls ; dans une baie de cloches, une cloche en arrete une part ; au
// portail, des vantaux ouverts n'en arretent aucun et laissent, au-dela du mur, une voie plus etroite de 0,2 m ; des vantaux fermes les
// arretent tous, hors de leurs jeux de pose, joints des planches compris : ceux-la ont leurs propres rayons. Ceux de l'ouverture
// du portail au nu exterieur s'arretent a ce nu : derriere lui sont ses ressauts ; l'imposte, qui en
// deborde, n'y compte pas. Dans un passage a linteau, rien n'arrete ceux du dessous, tout arrete ceux du dessus.
inline ClearBays LookThroughBays (const Model &m, double eaves = 1e9)
{
	const double nave = (m.values.count ("longueur") != 0 ? m.values.at ("longueur") : m.values.at ("travee") * m.values.at ("travees")) / 2.0;   // demi-longueur
	ClearBays clear;
	const double depth = 0.5 + m.values.at ("epaisseur"), facets = std::ceil (m.values.at ("segments") / 8.0) * 2.0;   // d'un cintre
	const auto is = [&m] (const char *name, const char *value) { return m.choices.count (name) != 0 && m.choices.at (name) == value; };
	struct Seen
	{
		const Facet *facet;
		Fitting      kind;
	};
	std::vector<Seen> near;
	std::vector<Fitting> kindOf;   // par face
	{
		const std::vector<Fitting> kinds = FittingsOf (m);
		for (std::size_t i = 0; i < m.pieces.size (); ++i)
			kindOf.insert (kindOf.end (), m.pieces[i].f.size (), kinds[i]);
	}
	const double ridge = BellsAbove (m);
	std::vector<char> impost;   // par face : celles d'une assise qui ne pose pas au sol
	for (const Piece &p : m.pieces)
		impost.insert (impost.end (), p.f.size (), p.terminal == kCourse && std::all_of (p.v.begin (), p.v.end (), [] (const V3 &v) { return v[2] > 1e-3; }));
	const auto stopped = [&] (const V3 &q, const V3 &way, double reach, Fitting kind) {
		return std::any_of (near.begin (), near.end (), [&] (const Seen &seen) {
			const Facet *f = seen.facet;
			if (seen.kind != kind)
				return false;
			const double speed = Dot (f->n, way);
			if (std::fabs (speed) < 1e-6)
				return false;
			const double t = Dot (f->n, Sub (f->p[0], q)) / speed;
			if (t < 0.0 || t > reach)
				return false;
			const V3 at = {q[0] + t * way[0], q[1] + t * way[1], q[2] + t * way[2]};
			for (int k = 0; k < 3; ++k)
				if (Dot (f->n, Cross (Sub (f->p[(k + 1) % 3], f->p[k]), Sub (at, f->p[k]))) < 0.0)
					return false;
			return true;
		});
	};
	const auto gather = [&] (const Opening &o, double reach, bool imposts) {
		const double r = o.width / 2.0;
		near.clear ();
		for (std::size_t i = 0; i < m.facets.size (); ++i)
		{
			const Facet &f = m.facets[i];
			if (!imposts && impost[i])
				continue;
			double low = 1e9, high = -1e9, bottom = 1e9, top = -1e9, front = -1e9, back = 1e9;
			for (const V3 &p : f.p)
			{
				const V3 d = Sub (p, o.foot);
				low = std::min (low, Dot (d, o.across));
				high = std::max (high, Dot (d, o.across));
				bottom = std::min (bottom, d[2]);
				top = std::max (top, d[2]);
				front = std::max (front, Dot (d, o.out));
				back = std::min (back, Dot (d, o.out));
			}
			if (low < r && high > -r && bottom < o.height + 0.2 && top > 0.0 && front > 0.4 - reach - 1e-6 && back < 0.4)
				near.push_back ({&f, kindOf[i]});
		}
	};
	constexpr int kUp = 24;
	// Appelle `judge (z, depart, direction)` pour chaque rayon ; `also` : abscisses de rayons en plus de la grille.
	const auto cast = [&] (const Opening &o, int across, const auto &judge, const std::vector<double> &also = {}) {
		const double r = o.width / 2.0, springing = o.Springing ();
		const V3 in = {-o.out[0], -o.out[1], 0.0};
		const auto at = [&] (double u, double z, double d) {
			return V3 {o.foot[0] + u * o.across[0] + d * o.out[0], o.foot[1] + u * o.across[1] + d * o.out[1], o.foot[2] + z};
		};
		const double edge = 4e-3, arc = (r + o.offset) * std::cos (std::acos (o.offset / (r + o.offset)) / facets) - edge;
		std::vector<double> places = also;
		for (int i = 0; i <= across; ++i)
			places.push_back ((r - edge) * (2.0 * i / across - 1.0) + 1.3e-6);
		for (const double u : places)
		{
			if (std::fabs (u) > r - edge + 1e-5)
				continue;
			const double level = std::fabs (u) + o.offset, top = springing + std::sqrt (std::max (0.0, arc * arc - level * level));
			for (int j = 0; j <= kUp; ++j)
			{
				const double z = edge + (top - 2.0 * edge) * j / kUp;
				judge (z, at (u, z, 0.4), in);
			}
		}
	};
	const auto look = [&] (const Opening &o, double reach, int across, std::size_t &rays, std::size_t &hits, double lintel = 1e9, bool imposts = true, std::array<double, 2> corbels = {1e9, 1e9}, double under = 1e9) {
		gather (o, reach, imposts);
		cast (o, across, [&] (double z, const V3 &q, const V3 &in) {
			const bool hit = stopped (q, in, reach, Fitting::Structure);
			if (z > corbels[0] && z < lintel && std::fabs (q[1]) > corbels[1])
				return;   // devant un corbeau du linteau
			if (z > lintel)
			{
				++clear.tympanumRays;
				clear.tympanumLeaks += hit ? 0 : 1;
				return;
			}
			++rays;
			clear.shaded += hit && q[2] > under ? 1 : 0;
			hits += hit && !(q[2] > under) ? 1 : 0;
		});
	};
	for (const Opening &o : OpeningsOf (m))
	{
		++clear.bays;
		// Mur gouttereau de la nef : face au nord ou au sud, entre les deux pignons.
		const bool gutter = std::fabs (o.out[1]) > 0.5 && std::fabs (o.foot[0]) < nave;
		look (o, depth, 12, clear.rays, clear.stopped, 1e9, true, {1e9, 1e9}, gutter ? eaves : 1e9);
		const bool bells = o.foot[2] > ridge;
		const bool glass = std::any_of (near.begin (), near.end (), [] (const Seen &s) { return s.facet->matter == Matter::Glass; });
		clear.bellBays += bells ? 1 : 0;
		clear.glazed += glass ? 1 : 0;
		cast (o, 12, [&] (double, const V3 &q, const V3 &in) {
			clear.glassLeaks += glass && !stopped (q, in, depth, Fitting::Glazing) ? 1 : 0;
			const bool bell = stopped (q, in, depth, Fitting::Bells);
			clear.bellRays += bells ? 1 : 0;
			clear.bellStopped += bells && bell ? 1 : 0;
			clear.stopped += (!bells && bell) || stopped (q, in, depth, Fitting::Door) || (bells && stopped (q, in, depth, Fitting::Glazing)) ? 1 : 0;
		});
		// Au-dessus de la clef : un claveau a moins de 5 cm devant le nu ; dans un arc brise, a cote du joint de 0,015 m qui y est.
		std::vector<Seen> stones;
		std::copy_if (near.begin (), near.end (), std::back_inserter (stones), [] (const Seen &s) { return s.facet->terminal == kVoussoir; });
		near.swap (stones);
		const double beside = o.offset > 0.0 ? 0.012 : 1.3e-3;
		const V3 above = {o.foot[0] + beside * o.across[0] + 0.05 * o.out[0], o.foot[1] + beside * o.across[1] + 0.05 * o.out[1], o.foot[2] + o.height + 0.03};
		clear.unframed += stopped (above, {-o.out[0], -o.out[1], 0.0}, 0.05, Fitting::Structure) ? 0 : 1;
	}
	const Portal portal = PortalOf (m);
	clear.portalWidth = portal.mouth.width;
	clear.portalHeight = portal.mouth.height;
	double lintel = 1e9, bracket = 1e9, between = 1e9;   // `bracket` : dessous des corbeaux du linteau ; `between` : demi-largeur libre entre eux
	for (const Piece &p : m.pieces)
		if (p.terminal == kLintel)
			lintel = BoundsOf (p).lo[2];
	for (const Piece &p : m.pieces)
		if (const Bounds b = BoundsOf (p); p.terminal == kMoulding && std::fabs (b.hi[2] - lintel) < 1e-3 && b.lo[0] > portal.passage.foot[0] && b.hi[0] < portal.passage.foot[0] + m.values.at ("epaisseur"))
		{
			bracket = b.lo[2];
			between = std::min (std::fabs (b.lo[1]), std::fabs (b.hi[1]));
		}
	clear.headroom = std::min ({lintel, bracket, portal.passage.height});
	look (portal.mouth, 0.4 - 1e-3, 60, clear.portalRays, clear.portalStopped, 1e9, false);
	look (portal.passage, depth, 12, clear.portalRays, clear.portalStopped, lintel, true, {bracket, between - 1e-3});
	if (is ("vantaux", "ouverts"))
	{
		// Jusqu'au parement interieur, tout le passage ; au-dela, sur la longueur d'un vantail, la voie.
		Opening whole = portal.passage, way = whole;
		way.width -= 0.2;
		way.height = clear.headroom;
		const double leaf = depth + portal.passage.width / 2.0;
		gather (whole, depth - 0.1, true);
		cast (whole, 12, [&] (double, const V3 &q, const V3 &in) {
			++clear.wayRays;
			clear.wayStopped += stopped (q, in, depth - 0.1, Fitting::Door) ? 1 : 0;
		});
		gather (way, leaf, true);
		cast (way, 12, [&] (double, const V3 &q, const V3 &in) {
			++clear.wayRays;
			clear.wayStopped += stopped (q, in, leaf, Fitting::Door) ? 1 : 0;
		});
	}
	if (is ("vantaux", "fermes"))
	{
		// Hors des jeux de pose : 10 mm au pourtour, 15 mm au sol, 8 mm entre les planches des deux vantaux, et des 3 mm dont les
		// languettes s'arretent avant les bouts des planches. Un rayon a 1 mm de chaque bord des bois.
		std::vector<double> edges;
		std::size_t first = 0;
		for (const Piece &p : m.pieces)
		{
			if (kindOf[first] == Fitting::Door && m.facets[first].matter == Matter::Timber)
			{
				const Bounds b = BoundsOf (p);
				for (const double y : {b.lo[1], b.hi[1]})
					for (const double beside : {-1e-3, 1e-3})
						edges.push_back (y + beside);
			}
			first += p.f.size ();
		}
		Opening shut = portal.passage;
		shut.foot[2] += 0.015;
		shut.width -= 0.03;
		shut.height = clear.headroom - 0.015 - (portal.passage.Rise () - portal.passage.Rise (-0.015));
		gather (shut, depth, true);
		cast (shut, 24, [&] (double, const V3 &q, const V3 &in) {
			if (std::fabs (q[1]) < 3.1e-3)
				return;
			++clear.leafRays;
			clear.leafLeaks += stopped (q, in, depth, Fitting::Door) ? 0 : 1;
		}, edges);
	}
	return clear;
}

struct PortalFaults
{
	std::size_t pieces = 0, tested = 0;
	std::size_t buried = 0;    // points d'une piece dans un mur, hors du linteau et du tympan, qui y entrent
	std::size_t crossed = 0;   // points d'une piece dans une autre, du portail, du decor, de la charpente ou du toit
	std::size_t loose = 0;     // pieces sans appui sous elles
	std::size_t bared = 0;     // points d'un dos ou d'une prise hors du mur

	std::size_t Bad () const { return buried + crossed + loose + bared; }
	std::string Text () const
	{
		return "mur " + std::to_string (buried) + ", traverse " + std::to_string (crossed) + ", sans appui " + std::to_string (loose) + ", dos a nu " +
		       std::to_string (bared) + " ";
	}
};

// Pieces du portail : chacune repose sur le sol, sur une autre ou sur le mur ; son dos, tourne vers l'est,
// touche le mur ; un linteau y entre par ses bouts, un tympan par son bord.
inline PortalFaults PortalFaultsOf (const Model &m)
{
	// Seules comptent, pour des rayons verticaux, les faces a l'aplomb du portail.
	std::array<double, 2> low {1e9, 1e9}, high {-1e9, -1e9};
	const auto isPortal = [&m] (std::size_t i) { return IsPortalPiece (m.pieces[i].terminal) && !IsRidgeCap (m.pieces[i], m.matters[i].front ()) && !IsPaving (m.pieces[i], m.matters[i].front ()) && !IsSpire (m.pieces[i]); };
	for (std::size_t i = 0; i < m.pieces.size (); ++i)
		if (isPortal (i))
			for (const V3 &v : m.pieces[i].v)
				for (std::size_t k = 0; k < 2; ++k)
				{
					low[k] = std::min (low[k], v[k] - 0.1);
					high[k] = std::max (high[k], v[k] + 0.1);
				}
	const auto above = [&] (const Facet &f) {
		for (std::size_t k = 0; k < 2; ++k)
			if (std::max ({f.p[0][k], f.p[1][k], f.p[2][k]}) < low[k] || std::min ({f.p[0][k], f.p[1][k], f.p[2][k]}) > high[k])
				return false;
		return true;
	};
	std::vector<Facet> masonry, others;
	for (const Facet &f : m.facets)
		if (above (f))
			(f.terminal == "roman.mur" || f.terminal == "roman.sol" || f.terminal == "roman.boite" ? masonry : others).push_back (f);
	const UpRay inMasonry (masonry), inOthers (others);
	const auto everywhere = [] (const V3 &, const V3 &) { return true; };
	const auto within = [] (const UpRay &ray, const V3 &q) { return ray.From (q).winding > 0 || ray.From ({q[0] + 1e-4, q[1] + 2e-4, q[2]}).winding > 0; };
	PortalFaults faults;
	std::vector<V3> points;
	std::size_t first = 0;
	for (std::size_t i = 0; i < m.pieces.size (); ++i)
	{
		const Piece &piece = m.pieces[i];
		const std::size_t from = first, to = first += piece.f.size ();
		if (!isPortal (i))
			continue;
		++faults.pieces;
		const bool lintel = piece.terminal == kLintel, tympanum = piece.terminal == kTympanum;
		double foundation = 1e9;
		for (const V3 &v : piece.v)
			foundation = std::min (foundation, v[2]);
		double under = 0.0, held = 0.0;   // aires
		for (std::size_t f = from; f < to; ++f)
		{
			const Facet &facet = m.facets[f];
			const bool lowest = std::all_of (facet.p.begin (), facet.p.end (), [&] (const V3 &p) { return p[2] < foundation + 1e-3; });
			const bool foot = facet.n[2] < -0.9 && (tympanum || lowest);
			const bool gripped = lintel ? std::fabs (facet.n[1]) > 0.999 : tympanum ? !foot && std::fabs (facet.n[0]) < 0.5 : facet.n[0] > 0.999 && piece.terminal != kTurned;
			points.clear ();
			FinePoints (facet.p, facet.n, 0.1, everywhere, points);
			const double share = facet.area / static_cast<double> (std::max<std::size_t> (1, points.size ()));
			for (const V3 &q : points)
			{
				++faults.tested;
				const V3 in = {q[0] - 4e-3 * facet.n[0], q[1] - 4e-3 * facet.n[1], q[2] - 4e-3 * facet.n[2]};
				faults.buried += !lintel && !tympanum && inMasonry.From (in).winding > 0 ? 1 : 0;
				faults.crossed += inOthers.From (in).winding > 1 ? 1 : 0;
				faults.bared += gripped && !within (inMasonry, q) ? 1 : 0;
				if (foot)
				{
					under += share;
					held += within (inMasonry, q) || within (inOthers, q) ? share : 0.0;
				}
			}
		}
		// Un linteau ne porte que par ses bouts ; un biseau d'imposte commence un centimetre en avant.
		faults.loose += held > (lintel ? 0.02 : 0.75) * under ? 0 : 1;
	}
	return faults;
}

// Copie de `m` ou les sommets des pieces `terminal` sont deplaces.
template <class Move>
Model WithMoved (Model m, const std::string &terminal, Move move)
{
	std::size_t first = 0;
	for (Piece &piece : m.pieces)
	{
		if (piece.terminal == terminal)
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

// Corbeille d'un chapiteau, entre l'astragale et le de : ses faces, le plus grand angle entre deux voisines, en degres, et ses
// aretes rentrantes.
struct BellFolds
{
	std::size_t faces = 0, reentrant = 0;
	double      worst = 0.0;
};

inline BellFolds BellFoldsOf (const Piece &capital)
{
	const auto level = [] (const V3 &v) { return std::lround (1e5 * v[2]); };
	std::set<long> levels;
	for (const V3 &v : capital.v)
		levels.insert (level (v));
	BellFolds folds;
	if (levels.size () < 3)
		return folds;
	const long die = *std::next (levels.rbegin ()), foot = *std::next (levels.rbegin (), 2);
	struct Side
	{
		V3 normal, middle;
	};
	std::map<std::pair<unsigned, unsigned>, Side> sides;
	for (const Tri &t : capital.f)
	{
		const V3 &a = capital.v[t[0]], &b = capital.v[t[1]], &c = capital.v[t[2]];
		if (std::min ({level (a), level (b), level (c)}) != foot || std::max ({level (a), level (b), level (c)}) != die)
			continue;
		++folds.faces;
		Side side {Cross (Sub (b, a), Sub (c, a)), {}};
		const double l = Length (side.normal);
		for (std::size_t k = 0; k < 3; ++k)
		{
			side.normal[k] /= l;
			side.middle[k] = (a[k] + b[k] + c[k]) / 3.0;
		}
		for (std::size_t k = 0; k < 3; ++k)
			sides[{t[k], t[(k + 1) % 3]}] = side;
	}
	for (const auto &[edge, side] : sides)
	{
		const auto other = sides.find ({edge.second, edge.first});
		if (edge.first > edge.second || other == sides.end ())
			continue;
		folds.worst = std::max (folds.worst, std::acos (std::clamp (Dot (side.normal, other->second.normal), -1.0, 1.0)) * 180.0 / 3.14159265358979323846);
		folds.reentrant += Dot (side.normal, Sub (other->second.middle, side.middle)) > 1e-6 ? 1 : 0;
	}
	return folds;
}

} // namespace romanesque_checks
