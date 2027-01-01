// Relief des tuiles canal pour l'impression 3D (cgarchi/romanesque_tile_relief.h,
// src/cgarchi/docs/romanesque_print_relief.md).
//
//   chaque coque fermee, orientee, sans triangle degenere, prise dans le corps du toit ;
//   prise verifiee par morceau connexe ; aucun vide ferme sous les faitieres et les aretiers ;
//   relief dans son enveloppe, hors des murs, sous la crete des faitieres et des aretiers ;
//   aucune face coplanaire, de meme sens ou de sens contraire ;
//   canaux, rangs et UV de l'image `tuile`, sur un pan comme sur le demi-cone ;
//   effet mesure de l'echelle et du detail minimal, refus ;
//   pieces hors couverture et entree inchangees, resultat deterministe.

#include <gtest/gtest.h>

#include <algorithm>
#include <any>
#include <array>
#include <cmath>
#include <functional>
#include <limits>
#include <map>
#include <numeric>
#include <set>
#include <stdexcept>
#include <string>
#include <tuple>
#include <variant>
#include <vector>

#include <cgarchi/romanesque_tile_relief.h>
#include <cgarchi/shape_grammar_core.h>
#include <cgarchi/shape_grammar_roman.h>

#include "../src/cgmesh/mesh.h"
#include "romanesque_church_forms.h"
#include "romanesque_fitting_checks.h"
#include "romanesque_matter_checks.h"
#include "romanesque_mesh_checks.h"

namespace sg = cgarchi::shape_grammar;
namespace rc = romanesque_checks;
namespace rq = cgarchi::romanesque;
using rc::V3;

namespace
{

sg::MeshSink Derived (const sg::GrammarParameters &params, bool basilica = false)
{
	sg::MeshSink sink;
	sg::Derive (sg::Instantiate (basilica ? sg::RomanesqueBasilicaGrammar () : sg::RomanesqueChurchGrammar (), basilica ? params : rc::RoundChurch (params)), sink);
	return sink;
}

struct Relief
{
	sg::MeshSink         before, after;
	sg::TileReliefReport report;
};

Relief Reliefed (const sg::GrammarParameters &params, const sg::TileReliefOptions &options = {}, bool basilica = false)
{
	Relief r;
	r.before = Derived (params, basilica);
	r.report = sg::AddTileRelief (r.before, options, r.after);
	return r;
}

rc::Piece PieceAt (const sg::MeshSink &sink, std::size_t i)
{
	const sg::MeshPart &p = sink.Parts ()[i];
	return rc::PieceOf (p.terminal, sink.Vertices (), p.firstVertex, p.vertexCount, sink.Faces (), p.firstFace, p.faceCount);
}

const sg::RomanPiece &TagOf (const sg::MeshPart &part) { return std::any_cast<const sg::RomanPiece &> (part.tag); }

bool IsRidge (const sg::MeshPart &part) { return part.terminal == "roman.faitiere"; }
bool IsRelief (const sg::MeshPart &part) { return part.terminal == sg::kTileReliefPiece || part.terminal == sg::kRidgeFillPiece; }

// Piece de couverture : une face de tuile en pente, tournee vers le haut, hors des tuiles courbees.
bool IsRoof (const sg::MeshSink &sink, std::size_t i)
{
	const sg::MeshPart &part = sink.Parts ()[i];
	if (IsRidge (part) || IsRelief (part) || part.terminal == "roman.tournee")
		return false;
	const sg::FaceMatters &matters = TagOf (part).matters;
	return std::find (matters.begin (), matters.end (), rc::Matter::Tile) != matters.end ();
}

std::vector<rc::Facet> FacetsOf (const rc::Piece &piece)
{
	std::vector<rc::Facet> facets;
	for (const rc::Tri &t : piece.f)
	{
		rc::Facet f {{piece.v[t[0]], piece.v[t[1]], piece.v[t[2]]}, {}, 0.0, rc::Matter::Tile, piece.terminal};
		f.n = rc::Cross (rc::Sub (f.p[1], f.p[0]), rc::Sub (f.p[2], f.p[0]));
		const double l = rc::Length (f.n);
		for (double &c : f.n)
			c /= l;
		f.area = l / 2.0;
		facets.push_back (f);
	}
	return facets;
}

void Add (std::vector<rc::Facet> &to, const std::vector<rc::Facet> &from) { to.insert (to.end (), from.begin (), from.end ()); }

// Faces tournees vers le haut, par colonnes : celles qui passent a l'aplomb d'un point.
class Tops
{
public:
	explicit Tops (const std::vector<rc::Facet> &facets)
	{
		for (const rc::Facet &f : facets)
		{
			if (f.n[2] < 0.05)
				continue;
			const auto [x0, x1] = std::minmax ({f.p[0][0], f.p[1][0], f.p[2][0]});
			const auto [y0, y1] = std::minmax ({f.p[0][1], f.p[1][1], f.p[2][1]});
			for (long i = Cell (x0); i <= Cell (x1); ++i)
				for (long j = Cell (y0); j <= Cell (y1); ++j)
					m_cells[{i, j}].push_back (m_facets.size ());
			m_facets.push_back (f);
		}
	}

	void Visit (double x, double y, const std::function<void (const rc::Facet &)> &visit) const
	{
		const auto cell = m_cells.find ({Cell (x), Cell (y)});
		if (cell == m_cells.end ())
			return;
		for (const std::size_t i : cell->second)
		{
			const rc::Facet &f = m_facets[i];
			bool in = true;
			for (int k = 0; k < 3 && in; ++k)
			{
				const V3 &a = f.p[k], &b = f.p[(k + 1) % 3];
				in = (b[0] - a[0]) * (y - a[1]) - (b[1] - a[1]) * (x - a[0]) >= 0.0;
			}
			if (in)
				visit (f);
		}
	}

	// Hauteur de `p` au-dessus d'un toit lisse, perpendiculairement a lui ; un toit s'etend de `reach` au-dela de ses bords. La plus
	// petite en valeur absolue si plusieurs toits se superposent ; infinie s'il n'y en a pas.
	double Above (const V3 &p, double reach) const
	{
		double least = std::numeric_limits<double>::infinity ();
		for (int i = 0; i <= (reach > 0.0 ? 32 : 0); ++i)
		{
			const double r = i == 0 ? 0.0 : i <= 16 ? reach : reach / 2.0, angle = i * 0.3926990817;
			Visit (p[0] + r * std::cos (angle), p[1] + r * std::sin (angle), [&] (const rc::Facet &f) {
				const double h = rc::Dot (f.n, rc::Sub (p, f.p[0]));
				if (std::fabs (h) < std::fabs (least))
					least = h;
			});
		}
		return least;
	}

	// Cote la plus haute a l'aplomb du point.
	double Top (double x, double y) const
	{
		double z = -1e9;
		Visit (x, y, [&] (const rc::Facet &f) { z = std::max (z, f.p[0][2] - (f.n[0] * (x - f.p[0][0]) + f.n[1] * (y - f.p[0][1])) / f.n[2]); });
		return z;
	}

private:
	static long Cell (double x) { return static_cast<long> (std::floor (x / 0.1)); }
	std::vector<rc::Facet>                               m_facets;
	std::map<std::pair<long, long>, std::vector<std::size_t>> m_cells;
};

// Distance en plan de `p` a la face, nulle a son aplomb.
double PlanDistance (const V3 &p, const rc::Facet &f)
{
	double least = std::numeric_limits<double>::infinity ();
	bool in = true;
	for (int k = 0; k < 3; ++k)
	{
		const V3 &a = f.p[k], &b = f.p[(k + 1) % 3];
		const double ex = b[0] - a[0], ey = b[1] - a[1], dx = p[0] - a[0], dy = p[1] - a[1];
		in = in && ex * dy - ey * dx >= 0.0;
		const double t = std::clamp ((dx * ex + dy * ey) / (ex * ex + ey * ey), 0.0, 1.0);
		least = std::min (least, std::hypot (dx - t * ex, dy - t * ey));
	}
	return in ? 0.0 : least;
}

// m, PR-9 : plus grand debord en plan, au coin de deux egouts. Coupe perpendiculaire a la pente, a 46 mm de l'egout, sommet a 47 mm du pan :
// racine de 2 x (46 cos + 47 sin), au plus 93.
constexpr double kReach = 0.095;
constexpr double kInWall = 0.027;     // m, PR-10 : 2 cm, 4 mm de plus pour les couvrants, et le jeu des plans de coupe
constexpr double kDeepest = -0.052, kHighest = 0.055;

struct ReliefFaults
{
	std::size_t shells = 0, points = 0;
	std::size_t open = 0;       // coques ouvertes, mal orientees, a triangle degenere ou sans volume
	std::size_t floating = 0;   // morceaux connexes sans prise dans un corps de toit
	std::size_t astray = 0;     // sommets hors de l'enveloppe
	std::size_t deep = 0;       // sommets a plus de 2,7 cm dans un mur ou le toit n'entre pas
	std::size_t above = 0;      // sommets plus hauts que la crete de la tuile faitiere ou d'aretier voisine
	std::size_t sampled = 0, bare = 0;   // points des toits, et ceux ou le corps passe au-dessus des tuiles
	std::set<std::string> met;  // autres pieces ou entre le relief
	std::string first;          // premier defaut de fermeture

	std::size_t Bad () const { return open + floating + astray + deep + above; }
	std::string Text () const
	{
		std::string names;
		for (const std::string &name : met)
			names += " " + name;
		return "coques " + std::to_string (shells) + ", ouvertes " + std::to_string (open) + " (" + first + "), morceaux flottants " + std::to_string (floating) + ", sommets hors enveloppe " +
		       std::to_string (astray) + ", dans un mur " + std::to_string (deep) + ", au-dessus d'une crete " + std::to_string (above) + ", corps a nu " + std::to_string (bare) + " / " + std::to_string (sampled) + ", rencontre :" + names;
	}
};

ReliefFaults FaultsOf (const Relief &r)
{
	ReliefFaults faults;
	std::vector<rc::Facet> smooth, bodies, walls, others, tiles;
	std::vector<std::array<V3, 2>> crests;
	const std::size_t kept = r.before.Parts ().size ();
	for (std::size_t i = 0; i < kept; ++i)
	{
		const sg::MeshPart &part = r.before.Parts ()[i];
		if (IsRoof (r.before, i))
		{
			std::vector<rc::Facet> facets = FacetsOf (PieceAt (r.before, i));
			for (std::size_t f = 0; f < facets.size (); ++f)
				if (TagOf (part).matters[f] == rc::Matter::Tile)
					smooth.push_back (facets[f]);
			Add (bodies, FacetsOf (PieceAt (r.after, i)));
		}
		else if (IsRidge (part))
		{
			// Coupes de huit sommets, la crete au cinquieme.
			const rc::Piece piece = PieceAt (r.before, i);
			crests.push_back ({piece.v[4], piece.v[piece.v.size () - 4]});
			Add (tiles, FacetsOf (piece));
		}
		else if (part.terminal != "roman.tournee")
		{
			const std::vector<rc::Facet> facets = FacetsOf (PieceAt (r.before, i));
			if (part.terminal == "roman.mur" || part.terminal == "roman.boite")   // un contrefort d'angle affleure le mur
				Add (walls, facets);
			if (part.terminal != "roman.mur")
				Add (others, facets);
		}
	}
	const Tops roofs (smooth);
	const rc::UpRay inBody (bodies), inWalls (walls);
	for (std::size_t i = kept; i < r.after.Parts ().size (); ++i)
	{
		const rc::Piece shell = PieceAt (r.after, i);
		++faults.shells;
		const std::string defect = rc::Defect (shell);
		if (!defect.empty ())
		{
			++faults.open;
			if (faults.first.empty ())
				faults.first = defect;
		}
		std::vector<unsigned> root (shell.v.size ());
		std::iota (root.begin (), root.end (), 0u);
		const auto top = [&root] (unsigned v) {
			while (root[v] != v)
				v = root[v] = root[root[v]];
			return v;
		};
		for (const rc::Tri &t : shell.f)
		{
			root[top (t[1])] = top (t[0]);
			root[top (t[2])] = top (t[0]);
		}
		std::map<unsigned, std::size_t> held;   // sommets pris, par morceau
		// Faces lisses du pan de la coque ; un remplissage en a deux.
		std::vector<rc::Facet> own;
		const auto &image = std::get<rq::AffineUv> (TagOf (r.after.Parts ()[i]).uv.surfaces.at (0));
		rc::Facet plane;
		plane.p[0] = image.point;
		plane.n = rc::Cross (image.alongU, image.alongV);
		const double size = rc::Length (plane.n) * (plane.n[2] < 0.0 ? -1.0 : 1.0);
		for (double &c : plane.n)
			c /= size;
		for (const rc::Facet &f : smooth)
			if (f.n[2] > 0.05 && rc::Dot (plane.n, f.n) > 1.0 - 1e-6 && std::fabs (rc::Dot (f.n, rc::Sub (plane.p[0], f.p[0]))) < 2e-3)
				own.push_back (f);
		for (std::size_t v = 0; v < shell.v.size (); ++v)
		{
			const V3 &p = shell.v[v];
			++faults.points;
			const V3 q = {p[0] + 7.3e-6, p[1] + 4.1e-6, p[2]};
			// Prise franche : encore dans le corps un centimetre plus haut.
			held[top (static_cast<unsigned> (v))] += inBody.From (q).winding > 0 && inBody.From ({q[0], q[1], q[2] + 0.01}).winding > 0 ? 1 : 0;
			const double h = roofs.Above (p, 0.0);
			const bool over = h >= kDeepest && h <= kHighest;
			const double near = shell.terminal == sg::kRidgeFillPiece ? roofs.Above (p, 0.01) : 0.0;
			bool within = shell.terminal == sg::kRidgeFillPiece && near >= kDeepest && near <= 0.005;
			for (std::size_t f = 0; f < own.size () && !within; ++f)
			{
				const double rise = rc::Dot (own[f].n, rc::Sub (p, own[f].p[0]));
				within = rise >= kDeepest && rise <= kHighest && PlanDistance (p, own[f]) <= kReach;
			}
			faults.astray += within ? 0 : 1;
			if (!over && inWalls.From (q).winding > 0 && std::isinf (roofs.Above (p, kInWall)))
			{
				bool shallow = false;
				for (const std::array<double, 2> &d : {std::array<double, 2> {kInWall, 0.0}, {-kInWall, 0.0}, {0.0, kInWall}, {0.0, -kInWall}})
					shallow = shallow || inWalls.From ({q[0] + d[0], q[1] + d[1], q[2]}).winding <= 0;
				faults.deep += shallow ? 0 : 1;
			}
			for (const auto &[a, b] : crests)
			{
				const double dx = b[0] - a[0], dy = b[1] - a[1], run2 = dx * dx + dy * dy;
				const double t = ((p[0] - a[0]) * dx + (p[1] - a[1]) * dy) / run2, off = std::fabs ((p[0] - a[0]) * dy - (p[1] - a[1]) * dx) / std::sqrt (run2);
				faults.above += t >= 0.0 && t <= 1.0 && off < 0.2 && p[2] > a[2] + t * (b[2] - a[2]) && p[2] < a[2] + 1.0 ? 1 : 0;
			}
		}
		for (const auto &[piece, count] : held)
			faults.floating += count == 0 ? 1 : 0;
		Add (tiles, FacetsOf (shell));
	}
	const Tops tops (tiles), under (bodies);
	for (const rc::Facet &f : smooth)
	{
		if (f.n[2] < 0.05)
			continue;
		const int n = 1 + static_cast<int> (std::sqrt (f.area) / 0.05);
		for (int i = 0; i < n; ++i)
			for (int j = 0; i + j < n; ++j)
			{
				const double a = (i + 1.0 / 3.0) / n, b = (j + 1.0 / 3.0) / n;
				const V3 e = rc::Sub (f.p[1], f.p[0]), g = rc::Sub (f.p[2], f.p[0]);
				const double x = f.p[0][0] + a * e[0] + b * g[0], y = f.p[0][1] + a * e[1] + b * g[1];
				++faults.sampled;
				faults.bare += tops.Top (x, y) > under.Top (x, y) ? 0 : 1;
			}
	}
	if (!others.empty ())
	{
		std::map<std::string, std::vector<rc::Facet>> byName;
		for (const rc::Facet &f : others)
			if (std::max ({f.p[0][2], f.p[1][2], f.p[2][2]}) > 2.0)
				byName[f.terminal].push_back (f);
		for (const auto &[name, facets] : byName)
		{
			const rc::UpRay in (facets);
			for (std::size_t i = kept; i < r.after.Parts ().size () && faults.met.count (name) == 0; ++i)
				for (const V3 &p : PieceAt (r.after, i).v)
					if (in.From ({p[0] + 7.3e-6, p[1] + 4.1e-6, p[2]}).winding > 0)
						faults.met.insert (name);
		}
	}
	return faults;
}

// Petite nef, sans les pieces qui ne touchent pas aux toits.
sg::GrammarParameters Small (sg::GrammarParameters params)
{
	params.insert ({{"longueur", "6"}, {"travees", "2"}, {"charpente", "non"}, {"vantaux", "non"}, {"vitrages", "non"}, {"cloches", "non"}});
	return params;
}

} // namespace

TEST (TEST_cgarchi_romanesque_tile_relief, shells_are_closed_held_and_inside_their_envelope)
{
	for (const std::string belfry : {"mur", "tour", "aucun"})
		for (const std::string ridges : {"oui", "non"})
			for (const std::string slope : {"0.2", "0.4", "1.2"})
			{
				SCOPED_TRACE (belfry + ", faitieres " + ridges + ", pente " + slope);
				const Relief r = Reliefed (Small ({{"clocher", belfry}, {"faitieres", ridges}, {"pente", slope}, {"hauteur", "8"}}), {100.0, 0.3});
				const ReliefFaults faults = FaultsOf (r);
				EXPECT_EQ (faults.Bad (), 0u) << faults.Text ();
				EXPECT_TRUE (faults.met.empty ()) << faults.Text ();
				// Joints des faitieres, et coins trop etroits pour une tuile.
				EXPECT_GT (faults.sampled, 10000u);
				EXPECT_LT (faults.bare, faults.sampled / 200) << faults.Text ();
				// Nef et demi-cone, puis les deux versants du clocher-mur ou les quatre pans de la tour.
				EXPECT_EQ (r.report.panels, 50u + (belfry == "mur" ? 2u : belfry == "tour" ? 4u : 0u));
				EXPECT_EQ (r.report.shells + r.report.fills, faults.shells);
				EXPECT_EQ (r.report.fills, ridges == "non" ? 0u : belfry == "mur" ? 2u : belfry == "tour" ? 5u : 1u);
				EXPECT_GT (faults.shells, 300u);
			}
}

// Sans faitieres, le plan de coupe d'une arete detache le bout d'un rang, au-dessus du ressaut, a certaines pentes.
TEST (TEST_cgarchi_romanesque_tile_relief, nothing_floats_along_a_bare_ridge)
{
	struct Case
	{
		std::string belfry, slope, height;
	};
	for (const Case &c : {Case {"mur", "1.0", "9"}, {"mur", "0.7", "8"}, {"tour", "0.4", "8"}, {"tour", "0.6", "8"}, {"tour", "1.148", "8"}})
	{
		SCOPED_TRACE (c.belfry + ", pente " + c.slope);
		const ReliefFaults faults = FaultsOf (Reliefed (Small ({{"clocher", c.belfry}, {"faitieres", "non"}, {"pente", c.slope}, {"hauteur", c.height}})));
		EXPECT_EQ (faults.Bad (), 0u) << faults.Text ();
		EXPECT_LT (faults.bare, faults.sampled / 200) << faults.Text ();
	}
}

// Toit de l'abside aussi large que la nef : ses tuiles entrent dans les contreforts d'angle, qui affleurent le mur, comme dans celui-ci.
TEST (TEST_cgarchi_romanesque_tile_relief, a_wide_apse_enters_the_corner_buttresses_like_the_wall)
{
	const ReliefFaults faults = FaultsOf (Reliefed ({{"clocher", "aucun"}, {"largeur", "3.3"}, {"abside", "2.7"}, {"hauteurAbside", "3"}, {"hauteur", "7"}, {"baies", "1"}, {"fenetresAbside", "1"}, {"portail", "1"}}));
	EXPECT_EQ (faults.Bad (), 0u) << faults.Text ();
	EXPECT_EQ (faults.met, (std::set<std::string> {"roman.boite"})) << faults.Text ();
}

namespace
{

struct Voids
{
	std::size_t closed = 0;     // vides sans issue
	double      volume = 0.0, largest = 0.0;   // m3
};

// Vides fermes entre les toits, les faitieres et le relief, sur l'emprise des faitieres et des aretiers : union des pieces sur des
// verticales au pas `step`, vides voisins joints s'ils se touchent. Un vide qui atteint le ciel, le dessous des toits ou le bord de l'emprise est ouvert.
Voids VoidsOf (const Relief &r, double step)
{
	rc::Bounds ridges;
	for (std::size_t i = 0; i < r.before.Parts ().size (); ++i)
		if (IsRidge (r.before.Parts ()[i]))
			for (const V3 &p : PieceAt (r.before, i).v)
				ridges.Add (p);
	const std::array<double, 2> lo = {ridges.lo[0] - 0.1013, ridges.lo[1] - 0.1037}, hi = {ridges.hi[0] + 0.1, ridges.hi[1] + 0.1};
	// Decalages inegaux : aucune verticale sur la diagonale d'un aretier.
	const long nx = std::lround ((hi[0] - lo[0]) / step), ny = std::lround ((hi[1] - lo[1]) / step);
	std::vector<std::vector<std::pair<double, int>>> hits (static_cast<std::size_t> (nx * ny));
	const auto at = [step] (double from, long i) { return from + (static_cast<double> (i) + 0.5) * step + 1.7e-5; };
	for (std::size_t i = 0; i < r.after.Parts ().size (); ++i)
	{
		const sg::MeshPart &part = r.after.Parts ()[i];
		const bool building = i < r.before.Parts ().size ();
		const bool cap = part.terminal == "roman.tournee" && TagOf (part).matters.front () == rc::Matter::Tile;
		if (building && !cap && !IsRidge (part) && !IsRoof (r.before, i))
			continue;
		for (const rc::Facet &f : FacetsOf (PieceAt (r.after, i)))
		{
			if (std::fabs (f.n[2]) < 1e-9)
				continue;
			const auto [x0, x1] = std::minmax ({f.p[0][0], f.p[1][0], f.p[2][0]});
			const auto [y0, y1] = std::minmax ({f.p[0][1], f.p[1][1], f.p[2][1]});
			const double sign = f.n[2] > 0.0 ? 1.0 : -1.0;
			for (long a = std::max (0L, static_cast<long> (std::floor ((x0 - lo[0]) / step)) - 1); a < nx && at (lo[0], a) <= x1; ++a)
				for (long b = std::max (0L, static_cast<long> (std::floor ((y0 - lo[1]) / step)) - 1); b < ny && at (lo[1], b) <= y1; ++b)
				{
					const double x = at (lo[0], a), y = at (lo[1], b);
					bool in = true;
					for (int k = 0; k < 3 && in; ++k)
					{
						const V3 &p = f.p[k], &q = f.p[(k + 1) % 3];
						in = sign * ((q[0] - p[0]) * (y - p[1]) - (q[1] - p[1]) * (x - p[0])) > 0.0;
					}
					if (in)
						hits[static_cast<std::size_t> (a * ny + b)].push_back ({f.p[0][2] - (f.n[0] * (x - f.p[0][0]) + f.n[1] * (y - f.p[0][1])) / f.n[2], f.n[2] > 0.0 ? 1 : -1});
				}
		}
	}
	struct Gap
	{
		double lo, hi;
	};
	std::vector<Gap> gaps = {{0.0, 0.0}};   // 0 : le dehors
	std::vector<std::vector<unsigned>> of (hits.size ());
	for (std::size_t c = 0; c < hits.size (); ++c)
	{
		std::sort (hits[c].begin (), hits[c].end (), [] (const auto &a, const auto &b) { return a.first > b.first; });
		double upper = 1e9;
		int inside = 0;
		const auto open = [&] (double low, double high) {
			if (high - low < 1e-5)
				return;
			of[c].push_back (static_cast<unsigned> (gaps.size ()));
			gaps.push_back ({low, high});
		};
		for (const auto &[z, turn] : hits[c])
		{
			if (inside == 0 && turn > 0)
				open (z, upper);
			inside += turn;
			if (inside == 0)
				upper = z;
		}
		open (-1e9, upper);
	}
	std::vector<unsigned> root (gaps.size ());
	std::iota (root.begin (), root.end (), 0u);
	const auto top = [&root] (unsigned v) {
		while (root[v] != v)
			v = root[v] = root[root[v]];
		return v;
	};
	const auto join = [&] (unsigned a, unsigned b) { root[top (a)] = top (b); };
	for (long a = 0; a < nx; ++a)
		for (long b = 0; b < ny; ++b)
			for (const unsigned g : of[static_cast<std::size_t> (a * ny + b)])
			{
				if (gaps[g].hi > 1e8 || gaps[g].lo < -1e8 || a == 0 || b == 0 || a + 1 == nx || b + 1 == ny)
					join (g, 0);
				for (const auto &[da, db] : {std::pair<long, long> {1, 0}, {0, 1}})
					if (a + da < nx && b + db < ny)
						for (const unsigned h : of[static_cast<std::size_t> ((a + da) * ny + b + db)])
							if (std::min (gaps[g].hi, gaps[h].hi) > std::max (gaps[g].lo, gaps[h].lo))
								join (g, h);
			}
	std::map<unsigned, double> volumes;
	for (unsigned g = 1; g < gaps.size (); ++g)
		if (top (g) != top (0))
			volumes[top (g)] += (gaps[g].hi - gaps[g].lo) * step * step;
	Voids voids;
	for (const auto &[id, volume] : volumes)
	{
		++voids.closed;
		voids.volume += volume;
		voids.largest = std::max (voids.largest, volume);
	}
	return voids;
}

} // namespace

// Le corps descend, le dessous des tuiles faitieres reste : sans remplissage, l'intervalle est une poche que la resine ne quitte pas.
TEST (TEST_cgarchi_romanesque_tile_relief, no_pocket_is_left_under_the_ridges)
{
	for (const std::string belfry : {"tour", "mur"})
		for (const std::string slope : {"0.2", "0.4", "1.2"})
		{
			SCOPED_TRACE (belfry + ", pente " + slope);
			const Voids voids = VoidsOf (Reliefed (Small ({{"clocher", belfry}, {"pente", slope}, {"hauteur", "8"}})), 0.005);
			EXPECT_LT (voids.volume, 1e-7) << voids.closed << " poches, " << voids.volume * 1e6 << " cm3, la plus grande de " << voids.largest * 1e6;
		}
}

// Eglise des defauts : murs droits, batiere et fleche de pierre du Beauvaisis.
const std::vector<sg::GrammarParameters> kSquare = {
    {{"chevet", "carre"}},
    {{"chevet", "carre"}, {"clocher", "tour"}},
    {{"chevet", "carre"}, {"clocher", "tour"}, {"fleche", "batiere"}},
    {{"chevet", "carre"}, {"clocher", "aucun"}, {"pignonPortail", "oui"}}};

TEST (TEST_cgarchi_romanesque_tile_relief, holds_on_the_church_of_the_beauvaisis)
{
	for (const sg::GrammarParameters &params : kSquare)
	{
		const bool tower = params.count ("clocher") != 0 && params.at ("clocher") == "tour", saddle = params.count ("fleche") != 0, wall = params.count ("clocher") == 0;
		SCOPED_TRACE (std::string (saddle ? "batiere" : tower ? "fleche" : wall ? "clocher-mur" : "sans clocher"));
		const Relief r = Reliefed (Small (params), {100.0, 0.3});
		const ReliefFaults faults = FaultsOf (r);
		EXPECT_EQ (faults.Bad (), 0u) << faults.Text ();
		EXPECT_TRUE (faults.met.empty ()) << faults.Text ();
		EXPECT_LT (faults.bare, faults.sampled / 200) << faults.Text ();
		// Deux versants par toit : la nef, le sanctuaire, le clocher-mur ou la batiere.
		EXPECT_EQ (r.report.panels, 4u + (wall || saddle ? 2u : 0u));
		const Voids voids = VoidsOf (r, 0.005);
		EXPECT_LT (voids.volume, 1e-7) << voids.closed << " poches, " << voids.volume * 1e6 << " cm3";
	}
}

// Le demi-cone a d'autres facettes, les toits de la basilique d'autres murs : les memes controles.
TEST (TEST_cgarchi_romanesque_tile_relief, holds_at_other_segments_and_on_the_basilica)
{
	for (const std::string segments : {"32", "200", "512"})
	{
		SCOPED_TRACE ("segments " + segments);
		const Relief r = Reliefed (Small ({{"clocher", "aucun"}, {"segments", segments}}), {100.0, 0.3});
		const ReliefFaults faults = FaultsOf (r);
		EXPECT_EQ (faults.Bad (), 0u) << faults.Text ();
		EXPECT_TRUE (faults.met.empty ()) << faults.Text ();
		EXPECT_EQ (r.report.panels, 2u + std::stoul (segments) / 2u);
	}
	const Relief basilica = Reliefed ({{"travees", "2"}, {"charpente", "non"}}, {100.0, 0.3}, true);
	const ReliefFaults faults = FaultsOf (basilica);
	EXPECT_EQ (faults.Bad (), 0u) << faults.Text ();
	EXPECT_EQ (basilica.report.panels, 52u);   // nef, deux appentis, demi-cone
	// Le haut d'un appentis entre sous le solin qui le couvre.
	EXPECT_EQ (faults.met, (std::set<std::string> {"roman.prisme"})) << faults.Text ();
}

// Un toit a deux versants et un demi-cone : rien d'autre n'y touche.
TEST (TEST_cgarchi_romanesque_tile_relief, holds_on_the_vaulted_church)
{
	for (const auto &[cornice, pointed, facade] : {std::tuple {"oui", "0.5", "nue"}, {"non", "0.5", "nue"}, {"oui", "1", "poitevine"}})
	{
		SCOPED_TRACE (std::string ("corniche : ") + cornice + ", brisure des baies " + pointed + ", facade " + facade);
		Relief r;
		sg::Derive (sg::Instantiate (sg::RomanesqueVaultedGrammar (), {{"travees", "2"}, {"corniche", cornice}, {"brisureFenetres", pointed}, {"brisurePortail", pointed}, {"facade", facade}}), r.before);
		r.report = sg::AddTileRelief (r.before, {100.0, 0.3}, r.after);
		const ReliefFaults faults = FaultsOf (r);
		EXPECT_EQ (faults.Bad (), 0u) << faults.Text ();
		EXPECT_TRUE (faults.met.empty ()) << faults.Text ();
		EXPECT_EQ (r.report.panels, 50u);
	}
}

// Un toit sans faitieres, a crete de pierre, arrete contre le pignon ; un demi-cone.
TEST (TEST_cgarchi_romanesque_tile_relief, holds_on_the_provencal_church)
{
	for (const char *facade : {"saintGabriel", "nue"})
	{
		SCOPED_TRACE (facade);
		Relief r;
		sg::Derive (sg::Instantiate (sg::RomanesqueProvenceGrammar (), {{"travees", "2"}, {"facade", facade}}), r.before);
		r.report = sg::AddTileRelief (r.before, {100.0, 0.3}, r.after);
		const ReliefFaults faults = FaultsOf (r);
		EXPECT_EQ (faults.Bad (), 0u) << faults.Text ();
		EXPECT_EQ (faults.met, (std::set<std::string> {"roman.prisme"})) << faults.Text ();   // la crete, qui couvre le haut des rangs
		EXPECT_EQ (r.report.panels, 50u);
	}
}

// Voutes d'aretes : les memes tuiles que sur des demi-berceaux.
TEST (TEST_cgarchi_romanesque_tile_relief, is_the_same_above_groin_vaults)
{
	std::vector<std::size_t> added;
	for (const char *vaults : {"demiBerceaux", "aretes", "aretesDoubleaux"})
	{
		SCOPED_TRACE (vaults);
		Relief r;
		sg::Derive (sg::Instantiate (sg::RomanesqueVaultedGrammar (), {{"travees", "2"}, {"voutesBasCotes", vaults}}), r.before);
		r.report = sg::AddTileRelief (r.before, {100.0, 0.3}, r.after);
		const ReliefFaults faults = FaultsOf (r);
		EXPECT_EQ (faults.Bad (), 0u) << faults.Text ();
		added.push_back (r.after.Parts ().size () - r.before.Parts ().size ());
	}
	EXPECT_GT (added[0], 0u);
	EXPECT_EQ (added, std::vector<std::size_t> (3, added[0]));
}

// Toits des absidioles : leurs tuiles courent jusque dans le mur de l'abside, sans bande nue et sans atteindre son vide ; celles de
// l'abside passent au-dessus.
TEST (TEST_cgarchi_romanesque_tile_relief, holds_where_three_apse_roofs_meet)
{
	for (const auto &[cornice, height] : {std::tuple {"oui", "6.6"}, {"non", "6.6"}, {"oui", "7.44"}, {"oui", "3.5"}})
	{
		SCOPED_TRACE (std::string ("corniche : ") + cornice + ", naissance " + height);
		Relief r;
		sg::Derive (sg::Instantiate (sg::RomanesqueVaultedGrammar (), {{"travees", "2"}, {"absidioles", "oui"}, {"hauteurAbsidioles", height}, {"corniche", cornice}}), r.before);
		r.report = sg::AddTileRelief (r.before, {100.0, 0.3}, r.after);
		const ReliefFaults faults = FaultsOf (r);
		EXPECT_EQ (faults.Bad (), 0u) << faults.Text ();
		EXPECT_LT (faults.bare, faults.sampled / 200) << faults.Text ();
		EXPECT_EQ (faults.met, (std::set<std::string> {"roman.abside"})) << faults.Text ();
		EXPECT_EQ (r.report.panels, 2u + 3u * 48u);
		std::size_t inVoid = 0;
		for (std::size_t i = r.before.Parts ().size (); i < r.after.Parts ().size (); ++i)
			for (const V3 &p : PieceAt (r.after, i).v)
				inVoid += p[0] > 5.6 && p[2] < 8.4 && std::hypot (p[0] - 5.6, p[1]) < 2.3 ? 1 : 0;
		EXPECT_EQ (inVoid, 0u);
	}
}

// Le toit de tuiles de la tour a quatre pans de plus ; le cone de pierre, aucun.
TEST (TEST_cgarchi_romanesque_tile_relief, holds_on_the_vaulted_church_with_a_tower)
{
	for (const auto &[spire, panels] : {std::pair {"cone", std::size_t {50}}, {"pavillon", std::size_t {54}}})
	{
		SCOPED_TRACE (spire);
		Relief r;
		sg::Derive (sg::Instantiate (sg::RomanesqueVaultedGrammar (), {{"clocher", "tour"}, {"fleche", spire}, {"travees", "2"}}), r.before);
		r.report = sg::AddTileRelief (r.before, {100.0, 0.3}, r.after);
		const ReliefFaults faults = FaultsOf (r);
		EXPECT_EQ (faults.Bad (), 0u) << faults.Text ();
		EXPECT_EQ (r.report.panels, panels);
	}
}

TEST (TEST_cgarchi_romanesque_tile_relief, no_face_lies_in_the_plane_of_another)
{
	for (const sg::GrammarParameters &params : {sg::GrammarParameters {{"clocher", "tour"}}, sg::GrammarParameters {{"clocher", "mur"}, {"faitieres", "non"}},
	                                              sg::GrammarParameters {{"clocher", "tour"}, {"faitieres", "non"}, {"pente", "1.2"}, {"hauteur", "8"}}})
	{
		const Relief r = Reliefed (Small (params), {100.0, 0.4});
		const std::size_t kept = r.before.Parts ().size ();
		// CoplanarOverlap compare des distances a l'origine : elle est mise au sommet du relief, ou les pans se croisent.
		V3 summit {0.0, 0.0, -1e9};
		for (std::size_t i = kept; i < r.after.Parts ().size (); ++i)
			for (const V3 &p : PieceAt (r.after, i).v)
				summit = p[2] > summit[2] ? p : summit;
		// Les pieces de l'edifice, telles quelles puis retournees : faces de meme sens, et faces en contact.
		std::vector<rc::Piece> building, turned, relief;
		for (std::size_t i = 0; i < r.after.Parts ().size (); ++i)
		{
			rc::Piece piece = PieceAt (r.after, i);
			for (V3 &p : piece.v)
				p = rc::Sub (p, summit);
			if (i >= kept)
			{
				relief.push_back (piece);
				continue;
			}
			building.push_back (piece);
			for (rc::Tri &t : piece.f)
				std::swap (t[1], t[2]);
			turned.push_back (std::move (piece));
		}
		const auto with = [] (std::vector<rc::Piece> a, const std::vector<rc::Piece> &b) {
			a.insert (a.end (), b.begin (), b.end ());
			return a;
		};
		EXPECT_NEAR (rc::CoplanarOverlap (with (building, relief)), rc::CoplanarOverlap (building), 1e-9);
		EXPECT_NEAR (rc::CoplanarOverlap (with (turned, relief)), rc::CoplanarOverlap (turned), 1e-9);
		std::vector<rc::Piece> back = relief;
		for (rc::Piece &piece : back)
			for (rc::Tri &t : piece.f)
				std::swap (t[1], t[2]);
		EXPECT_NEAR (rc::CoplanarOverlap (with (relief, back)), 0.0, 1e-9);
	}
}

namespace
{

// Sommets d'une coque dans le repere de son image : U, V et hauteur au-dessus du pan lisse.
std::vector<V3> InImage (const Relief &r, std::size_t i)
{
	const auto &image = std::get<rq::AffineUv> (TagOf (r.after.Parts ()[i]).uv.surfaces.at (0));
	V3 n = rc::Cross (image.alongU, image.alongV);
	const double l = rc::Length (n) * (n[2] < 0.0 ? -1.0 : 1.0);
	std::vector<V3> points;
	for (const V3 &p : PieceAt (r.after, i).v)
	{
		const rq::Point2 uv = rq::DevelopUv (image, {p, p, p})[0];
		points.push_back ({uv[0], uv[1], rc::Dot (n, rc::Sub (p, image.point)) / l});
	}
	return points;
}

double Modulo (double x, double step) { return x - step * std::floor (x / step); }

// Hauteur au bord bas d'un couvrant et en tete du suivant, sur son axe, au V ou l'image met le bord d'un rang.
struct CoverLap
{
	double      low = 1e9, high = -1e9;
	std::size_t vertices = 0;
};

CoverLap CoverLapOf (const Relief &r)
{
	CoverLap lap;
	for (std::size_t i = r.before.Parts ().size (); i < r.after.Parts ().size (); ++i)
		for (const V3 &p : InImage (r, i))
			if (std::fabs (Modulo (p[0], 0.2) - 0.1) < 1e-5 && std::fabs (Modulo (p[1], 1.0 / 3.0) - 0.1 / 3.0) < 1e-5 && p[2] > 0.0)
			{
				++lap.vertices;
				lap.low = std::min (lap.low, p[2]);
				lap.high = std::max (lap.high, p[2]);
			}
	return lap;
}

} // namespace

// Image `tuile` (tools/make_romanesque_textures.py) : dix canaux et six rangs sur 2 m, axe d'un couvrant au milieu d'un canal, bord bas
// des couvrants a 0,1 rang sous la limite du rang, sur l'axe ; courants decales d'un demi-canal et d'un demi-rang, a 0,1 rang au-dessus.
TEST (TEST_cgarchi_romanesque_tile_relief, channels_and_rows_are_those_of_the_image)
{
	const Relief r = Reliefed (Small ({{"clocher", "tour"}, {"materiaux", "textures"}}));
	const double lap = r.report.sizes.lap;
	std::size_t crests = 0, floors = 0, misplaced = 0;
	for (std::size_t i = r.before.Parts ().size (); i < r.after.Parts ().size (); ++i)
		for (const V3 &p : InImage (r, i))
		{
			const double u = Modulo (p[0], 0.2), v = Modulo (p[1], 1.0 / 3.0);
			if (p[2] > 0.047 - 1e-5)   // sommet d'un couvrant, a son bord bas
			{
				++crests;
				misplaced += std::fabs (u - 0.1) > 1e-5 || std::fabs (v - 0.1 / 3.0) > 1e-5 ? 1 : 0;
			}
			if (std::fabs (p[2] - (-0.01 + lap)) < 1e-6 && std::min (u, 0.2 - u) < 1e-3)   // fond d'un courant, de meme
			{
				++floors;
				misplaced += std::min (u, 0.2 - u) > 1e-5 || std::fabs (v - 0.4 / 3.0) > 1e-5 ? 1 : 0;
			}
		}
	EXPECT_GT (crests, 1000u);
	EXPECT_GT (floors, 1000u);
	EXPECT_EQ (misplaced, 0u);

	// L'image d'une coque est celle de son pan : sur les trois coins de la face ou elle est prise.
	std::map<V3, std::vector<const rq::AffineUv *>> images;
	for (std::size_t i = r.before.Parts ().size (); i < r.after.Parts ().size (); ++i)
	{
		const auto &image = std::get<rq::AffineUv> (TagOf (r.after.Parts ()[i]).uv.surfaces.at (0));
		images[image.point].push_back (&image);
	}
	std::set<const rq::AffineUv *> seen;
	for (std::size_t i = 0; i < r.before.Parts ().size (); ++i)
	{
		if (!IsRoof (r.before, i))
			continue;
		const sg::RomanPiece &tag = TagOf (r.before.Parts ()[i]);
		const std::vector<rc::Facet> facets = FacetsOf (PieceAt (r.before, i));
		for (std::size_t f = 0; f < facets.size (); ++f)
		{
			if (tag.matters[f] != rc::Matter::Tile || facets[f].n[2] < 0.1)
				continue;
			const std::array<rq::Point2, 3> wanted = rq::DevelopUv (tag.uv.surfaces[tag.uv.ofFace[f]], facets[f].p);
			for (const rq::AffineUv *image : images[facets[f].p[0]])
			{
				const V3 n = rc::Cross (image->alongU, image->alongV);
				if (std::fabs (rc::Dot (n, facets[f].n)) < (1.0 - 1e-7) * rc::Length (n))
					continue;   // autre pan au meme sommet
				seen.insert (image);
				const std::array<rq::Point2, 3> got = rq::DevelopUv (*image, facets[f].p);
				for (std::size_t k = 0; k < 3; ++k)
				{
					EXPECT_NEAR (got[k][0], wanted[k][0], 1e-5);
					EXPECT_NEAR (got[k][1], wanted[k][1], 1e-5);
				}
			}
		}
	}
	EXPECT_EQ (seen.size (), r.report.shells + r.report.fills);

	const sg::Instance instance = sg::Instantiate (sg::RomanesqueChurchGrammar (), {{"materiaux", "textures"}});
	Mesh mesh;
	std::vector<unsigned> faces = r.after.Faces ();
	mesh.SetVertices (static_cast<unsigned> (r.after.VertexCount ()), r.after.Vertices ().data ());
	mesh.SetFaces (static_cast<unsigned> (r.after.FaceCount ()), 3, faces.data ());
	EXPECT_NO_THROW (sg::ApplyRomanMaterials (instance, r.after.Parts (), mesh));
}

TEST (TEST_cgarchi_romanesque_tile_relief, scale_and_detail_set_the_laps_and_the_facets)
{
	struct Case
	{
		double scale, detail, lap;
		bool   bounded;
	};
	std::size_t coarse = 0;
	for (const Case &c : {Case {50.0, 0.2, 0.0175, false}, {100.0, 0.2, 0.02, false}, {100.0, 0.25, 0.025, false}, {200.0, 0.2, 0.03, true}})
	{
		SCOPED_TRACE ("1/" + std::to_string (c.scale) + ", " + std::to_string (c.detail) + " mm");
		const Relief r = Reliefed (Small ({{"clocher", "aucun"}}), {c.scale, c.detail});
		EXPECT_DOUBLE_EQ (r.report.sizes.lap, c.lap);
		EXPECT_EQ (r.report.sizes.lapBounded, c.bounded);
		const CoverLap lap = CoverLapOf (r);
		EXPECT_GT (lap.vertices, 500u);
		EXPECT_NEAR (lap.high - lap.low, c.lap, 2e-6);
		EXPECT_EQ (r.report.triangles + r.before.FaceCount (), r.after.FaceCount ());
		// Plus le detail est grossier, moins il y a de facettes.
		if (coarse != 0)
			EXPECT_LE (r.report.triangles, coarse);
		coarse = r.report.triangles;
	}
	EXPECT_LT (sg::SizeTileRelief ({100.0, 0.4}).coverFacets, sg::SizeTileRelief ({100.0, 0.1}).coverFacets);
	EXPECT_EQ (sg::SizeTileRelief ({1.0, 0.01}).coverFacets, 24);
}

TEST (TEST_cgarchi_romanesque_tile_relief, absurd_options_are_refused)
{
	const double nan = std::numeric_limits<double>::quiet_NaN (), infinite = std::numeric_limits<double>::infinity ();
	for (const double bad : {nan, infinite, -infinite, 0.0, -100.0, 0.5, 1001.0, 1e300})
		EXPECT_THROW (sg::SizeTileRelief ({bad, 0.2}), std::invalid_argument) << bad;
	for (const double bad : {nan, infinite, -infinite, 0.0, -0.2, 0.009, 2.1, 1e300})
		EXPECT_THROW (sg::SizeTileRelief ({100.0, bad}), std::invalid_argument) << bad;
	EXPECT_NO_THROW (sg::SizeTileRelief ({300.0, 0.2}));
	EXPECT_THROW (sg::SizeTileRelief ({301.0, 0.2}), std::invalid_argument);   // un couvrant a 0,06 m de demi-largeur
	const sg::MeshSink church = Derived (Small ({}));
	sg::MeshSink out;
	EXPECT_THROW (sg::AddTileRelief (church, {0.0, 0.2}, out), std::invalid_argument);
	EXPECT_TRUE (out.Parts ().empty ());
	sg::AddTileRelief (church, {}, out);
	EXPECT_THROW (sg::AddTileRelief (church, {}, out), std::logic_error);
}

TEST (TEST_cgarchi_romanesque_tile_relief, only_the_roofs_change_and_only_downwards)
{
	const sg::GrammarParameters params = {{"clocher", "tour"}};
	const Relief r = Reliefed (params);
	const sg::MeshSink again = Derived (params);
	EXPECT_EQ (r.before.Vertices (), again.Vertices ());
	EXPECT_EQ (r.before.Faces (), again.Faces ());
	const std::size_t kept = r.before.Parts ().size ();
	ASSERT_EQ (r.after.Parts ().size (), kept + r.report.shells + r.report.fills);
	EXPECT_TRUE (std::equal (r.before.Faces ().begin (), r.before.Faces ().end (), r.after.Faces ().begin ()));
	std::size_t roofs = 0;
	for (std::size_t i = 0; i < kept; ++i)
	{
		const sg::MeshPart &a = r.before.Parts ()[i], &b = r.after.Parts ()[i];
		ASSERT_EQ (a.terminal, b.terminal);
		ASSERT_EQ (a.vertexCount, b.vertexCount);
		ASSERT_EQ (a.faceCount, b.faceCount);
		EXPECT_EQ (TagOf (a).matters, TagOf (b).matters);
		const rc::Piece p = PieceAt (r.before, i), q = PieceAt (r.after, i);
		if (!IsRoof (r.before, i))
		{
			EXPECT_EQ (p.v, q.v) << a.terminal;
			continue;
		}
		++roofs;
		double lowest = 0.0;
		for (std::size_t v = 0; v < p.v.size (); ++v)
		{
			EXPECT_EQ (p.v[v][0], q.v[v][0]);
			EXPECT_EQ (p.v[v][1], q.v[v][1]);
			EXPECT_GE (p.v[v][2], q.v[v][2]);
			lowest = std::max (lowest, p.v[v][2] - q.v[v][2]);
		}
		EXPECT_NEAR (lowest, 0.015 * std::hypot (1.0, 0.4), 2e-5) << a.terminal;   // 1,5 cm perpendiculairement a la pente de 0,4
		EXPECT_EQ (rc::Defect (q), "") << a.terminal;
	}
	EXPECT_EQ (roofs, 3u);   // nef, demi-cone, pyramide
	const Relief twice = Reliefed (params);
	EXPECT_EQ (r.after.Vertices (), twice.after.Vertices ());
	EXPECT_EQ (r.after.Faces (), twice.after.Faces ());
}

// Une couverture sans pan de tuile ne recoit rien.
TEST (TEST_cgarchi_romanesque_tile_relief, a_model_without_tiled_roof_is_copied)
{
	const auto tree = sg::LoadRomanGrammar ("grammar essai/v2\nuses roman\naxiom A\nA --> roman.boite(\"moellon\") {\nx0 = 0 m\nx1 = 1 m\ny0 = 0 m\ny1 = 1 m\nz0 = 0 m\nz1 = 1 m\n}\n", "essai");
	sg::MeshSink in, out;
	sg::Derive (sg::Instantiate (tree, {}), in);
	EXPECT_EQ (sg::AddTileRelief (in, {}, out).panels, 0u);
	EXPECT_EQ (in.Vertices (), out.Vertices ());
	EXPECT_EQ (in.Faces (), out.Faces ());
	EXPECT_EQ (out.Parts ().size (), 1u);
}
