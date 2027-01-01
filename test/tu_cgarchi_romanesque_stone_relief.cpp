// Relief des moellons et des pierres de taille pour l'impression 3D (cgarchi/romanesque_stone_relief.h,
// src/cgarchi/docs/romanesque_print_relief.md).
//
//   table des pierres : elles pavent le carreau, paires reciproques, refus ;
//   chaque pierre fermee, orientee, sans triangle degenere, prise dans le mur, dans son enveloppe et hors des baies ;
//   place des pierres : celle de l'image ; aucune ne manque sur une face visible ;
//   encadrements et chaines devant les pierres, autres pieces inchangees ;
//   vantaux, vitrages et cloches hors des pierres ; interieur de la tour lisse ;
//   aucune face coplanaire, aucun vide ferme ;
//   abside pliee a ses facettes ; reglages extremes, refus, poids, determinisme.

#include <gtest/gtest.h>

#include <algorithm>
#include <any>
#include <array>
#include <cmath>
#include <limits>
#include <map>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <string>
#include <tuple>
#include <variant>
#include <vector>

#include <cgarchi/romanesque_stone_relief.h>
#include <cgarchi/romanesque_stones.h>
#include <cgarchi/romanesque_tile_relief.h>
#include <cgarchi/shape_grammar_core.h>
#include <cgarchi/shape_grammar_roman.h>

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
	sg::MeshSink          before, after;
	sg::StoneReliefReport report;
};

Relief Reliefed (const sg::GrammarParameters &params, const sg::PrintReliefOptions &options = {}, bool basilica = false)
{
	Relief r;
	r.before = Derived (params, basilica);
	r.report = sg::AddStoneRelief (r.before, options, r.after);
	return r;
}

rc::Piece PieceAt (const sg::MeshSink &sink, std::size_t i)
{
	const sg::MeshPart &p = sink.Parts ()[i];
	return rc::PieceOf (p.terminal, sink.Vertices (), p.firstVertex, p.vertexCount, sink.Faces (), p.firstFace, p.faceCount);
}

const sg::RomanPiece &TagOf (const sg::MeshPart &part) { return std::any_cast<const sg::RomanPiece &> (part.tag); }

void AddFacets (std::vector<rc::Facet> &to, const rc::Piece &piece)
{
	for (const rc::Tri &t : piece.f)
	{
		rc::Facet f {{piece.v[t[0]], piece.v[t[1]], piece.v[t[2]]}, {}, 0.0, rc::Matter::Rubble, piece.terminal};
		f.n = rc::Cross (rc::Sub (f.p[1], f.p[0]), rc::Sub (f.p[2], f.p[0]));
		const double l = rc::Length (f.n);
		for (double &c : f.n)
			c /= l;
		f.area = l / 2.0;
		to.push_back (f);
	}
}

bool IsBody (const std::string &terminal) { return terminal == "roman.mur" || terminal == "roman.boite" || terminal == "roman.abside" || terminal == "roman.couronnement"; }

std::vector<rc::Facet> BodiesOf (const sg::MeshSink &sink)
{
	std::vector<rc::Facet> bodies;
	for (std::size_t i = 0; i < sink.Parts ().size (); ++i)
		if (IsBody (sink.Parts ()[i].terminal))
			AddFacets (bodies, PieceAt (sink, i));
	return bodies;
}

bool In (const rc::UpRay &ray, const V3 &p) { return ray.From ({p[0] + 7.3e-6, p[1] + 4.1e-6, p[2]}).winding > 0; }

V3 Moved (const V3 &p, double by, const V3 &along) { return {p[0] + by * along[0], p[1] + by * along[1], p[2] + by * along[2]}; }

double Modulo (double x, double step) { return x - step * std::floor (x / step); }

// Une pierre : une composante connexe d'une piece de relief.
struct Laid
{
	std::vector<V3> points;   // de l'edifice
	std::vector<V3> at;       // (U, V, d) de l'image ; d compte du dos, a 30 mm sous le parement
	V3              normal {};   // au milieu
	rc::Matter      matter = rc::Matter::Rubble;
	std::size_t     panel = 0;
	bool            round = false;

	std::array<double, 2> Range (std::size_t k) const
	{
		std::array<double, 2> r = {1e9, -1e9};
		for (const V3 &p : at)
			r = {std::min (r[0], p[k]), std::max (r[1], p[k])};
		return r;
	}
};

constexpr double kEmbed = 0.030;

std::vector<Laid> StonesOf (const Relief &r)
{
	std::vector<Laid> stones;
	for (std::size_t i = r.before.Parts ().size (); i < r.after.Parts ().size (); ++i)
	{
		const rc::Piece piece = PieceAt (r.after, i);
		const sg::RomanPiece &tag = TagOf (r.after.Parts ()[i]);
		const rq::UvSurface &surface = tag.uv.surfaces.at (0);
		const auto *flat = std::get_if<rq::AffineUv> (&surface);
		const auto *round = std::get_if<rq::CylinderUv> (&surface);
		const V3 n = flat ? V3 {flat->alongU[1], -flat->alongU[0], 0.0} : V3 {};
		const auto depth = [&] (const V3 &p) { return flat ? rc::Dot (n, p) : std::hypot (p[0] - round->centerX, p[1] - round->centerY) - round->radius; };
		double back = round ? 0.0 : 1e9;
		if (flat)
			for (const V3 &p : piece.v)
				back = std::min (back, depth (p) + kEmbed);
		std::vector<unsigned> root (piece.v.size ());
		std::iota (root.begin (), root.end (), 0u);
		const auto top = [&root] (unsigned v) {
			while (root[v] != v)
				v = root[v] = root[root[v]];
			return v;
		};
		for (const rc::Tri &t : piece.f)
		{
			root[top (t[1])] = top (t[0]);
			root[top (t[2])] = top (t[0]);
		}
		std::map<unsigned, std::size_t> rank;
		for (unsigned v = 0; v < piece.v.size (); ++v)
		{
			const auto [it, added] = rank.emplace (top (v), stones.size ());
			if (added)
			{
				stones.emplace_back ();
				stones.back ().matter = tag.matters.front ();
				stones.back ().panel = i;
				stones.back ().round = round != nullptr;
			}
			Laid &stone = stones[it->second];
			const V3 &p = piece.v[v];
			const rq::Point2 uv = rq::DevelopUv (surface, {p, p, p})[0];
			stone.points.push_back (p);
			stone.at.push_back ({uv[0], uv[1], depth (p) - back});
		}
		for (const auto &[id, s] : rank)
		{
			const std::array<double, 2> u = stones[s].Range (0);
			const double angle = round ? (u[0] + u[1]) / 2.0 / round->radius : 0.0;
			stones[s].normal = flat ? n : V3 {std::cos (angle), std::sin (angle), 0.0};
		}
	}
	return stones;
}

// Mur de moellon ou de pierre taillee, hors interieur et tableaux.
bool ShowsStones (const sg::RomanPiece &tag, std::size_t f)
{
	return !tag.roles.empty () && (tag.matters[f] == rc::Matter::Rubble || tag.matters[f] == rc::Matter::CutStone) && tag.roles[f] != rq::WallFace::Inner && tag.roles[f] != rq::WallFace::Bay;
}

// Matiere des pierres des murs.
rc::Matter WallMatter (const Relief &r)
{
	for (const sg::MeshPart &part : r.before.Parts ())
		for (std::size_t f = 0; f < TagOf (part).matters.size (); ++f)
			if (ShowsStones (TagOf (part), f))
				return TagOf (part).matters[f];
	return rc::Matter::Rubble;
}

Relief Provencal (const char *facade)
{
	Relief r;
	sg::Derive (sg::Instantiate (sg::RomanesqueProvenceGrammar (), {{"travees", "2"}, {"segments", "64"}, {"facade", facade}}), r.before);
	r.report = sg::AddStoneRelief (r.before, {}, r.after);
	return r;
}

struct Faults
{
	std::size_t stones = 0, open = 0, floating = 0, astray = 0, inBay = 0, unplaced = 0, whole = 0;
	std::string first;

	std::size_t Bad () const { return open + floating + astray + inBay + unplaced; }
	std::string Text () const
	{
		return "pierres " + std::to_string (stones) + ", pieces ouvertes " + std::to_string (open) + " (" + first + "), pierres flottantes " + std::to_string (floating) + ", hors enveloppe " +
		       std::to_string (astray) + ", dans une baie " + std::to_string (inBay) + ", hors de leur place " + std::to_string (unplaced) + ", entieres " + std::to_string (whole);
	}
};

// `sag` : fleche admise des facettes de l'abside.
Faults FaultsOf (const Relief &r, double sag = 0.003)
{
	Faults faults;
	for (std::size_t i = r.before.Parts ().size (); i < r.after.Parts ().size (); ++i)
		if (const std::string defect = rc::Defect (PieceAt (r.after, i)); !defect.empty ())
		{
			++faults.open;
			faults.first = defect;
		}
	const std::vector<rc::Facet> facets = BodiesOf (r.before);
	const rc::UpRay body (facets);
	const rc::Matter walls = WallMatter (r);
	const auto fault = [&faults] (std::size_t &sort, const char *what, const V3 &p) {
		if (sort++ == 0)
			faults.first += std::string (what) + " en " + std::to_string (p[0]) + " " + std::to_string (p[1]) + " " + std::to_string (p[2]) + " ; ";
	};
	for (const Laid &s : StonesOf (r))
	{
		++faults.stones;
		const double low = s.round ? sag : 0.0;
		bool held = false, within = true, clear = true;
		for (std::size_t v = 0; v < s.points.size (); ++v)
		{
			const double d = s.at[v][2];
			const V3 &p = s.points[v];
			within = within && d > -kEmbed - low - 1e-5 && d < r.report.sizes.relief + 0.004 + 1e-5;
			const V3 deep = Moved (p, -0.010 - low - d, s.normal), under = Moved (p, -0.005 - low - d, s.normal);
			held = held || (d < 0.0 && In (body, deep) && In (body, p));
			for (std::size_t w = 0; w < v && d < 0.0 && !held; ++w)   // les coins d'une pierre large comme un contrefort sont tous hors de lui
				if (s.at[w][2] < 0.0)
				{
					const V3 middle = Moved (p, 0.5, rc::Sub (s.points[w], p));
					held = In (body, middle) && In (body, Moved (middle, 0.020, s.normal));
				}
			if (s.round)
			{
				clear = clear && (d > -kEmbed + 0.005 || In (body, p));   // tout le dos est dans le mur
				continue;
			}
			if (s.matter != walls || In (body, under))
				continue;
			// Hors du mur : a un angle, il n'y a plus rien au-dela ; dans une baie, il y a un jambage de chaque cote.
			const V3 along = {-s.normal[1], s.normal[0], 0.0};
			bool left = false, right = false;
			for (double t = 0.03; t < 4.0; t += 0.05)
			{
				left = left || In (body, Moved (under, -t, along));
				right = right || In (body, Moved (under, t, along));
			}
			clear = clear && !(left && right);
		}
		if (!held)
			fault (faults.floating, "flottante", s.points[0]);
		if (!within)
			fault (faults.astray, "hors enveloppe", s.points[0]);
		if (!clear)
			fault (faults.inBay, "dans une baie", s.points[0]);

		// Case de l'image, joints deduits.
		const rq::StoneBond &bond = rq::BondOf (s.matter);
		const double turned = !s.round && std::fabs (s.normal[0]) > 0.5 ? 0.0005 : 0.0;
		const double half = (s.matter == rc::Matter::Rubble ? r.report.sizes.rubbleJoint : r.report.sizes.cutJoint) / 2.0 + turned;
		const std::array<double, 2> u = s.Range (0), w = s.Range (1);
		constexpr double kSlack = 2e-4;
		// Une arete de facette attire un bord de moins de 1 mm.
		const double slack = s.round ? 0.0012 : kSlack;
		bool placed = false, whole = false;
		for (const rq::Stone &t : bond.stones)
		{
			double y0 = t.y0, y1 = t.y1;
			for (const bool joined : {false, true})
			{
				if (joined && (t.pair < 0 || r.report.merged == 0))
					continue;
				if (joined)
				{
					y0 = std::min (y0, bond.stones[static_cast<std::size_t> (t.pair)].y0);
					y1 = std::max (y1, bond.stones[static_cast<std::size_t> (t.pair)].y1);
				}
				const double a = Modulo (u[0] - t.x0 - half + slack, bond.meters) - slack, b = Modulo (w[0] - y0 - half + slack, bond.meters) - slack;
				const double wide = t.x1 - t.x0 - 2.0 * half, high = y1 - y0 - 2.0 * half;
				if (a + u[1] - u[0] > wide + slack || b + w[1] - w[0] > high + slack)
					continue;
				placed = true;
				whole = whole || (u[1] - u[0] > wide - 2.0 * slack && w[1] - w[0] > high - 2.0 * slack);
			}
		}
		if (!placed)
			fault (faults.unplaced, "hors de sa place", s.points[0]);
		faults.whole += whole ? 1 : 0;
	}
	return faults;
}

rc::Bounds BoundsOf (const sg::MeshSink &sink)
{
	rc::Bounds b;
	for (std::size_t i = 0; i < sink.Parts ().size (); ++i)
		for (const V3 &p : PieceAt (sink, i).v)
			b.Add (p);
	return b;
}

sg::GrammarParameters Small (sg::GrammarParameters params)
{
	params.insert ({{"longueur", "6"}, {"travees", "2"}, {"charpente", "non"}});
	return params;
}

void ExpectSound (const Relief &r, double sag = 0.003)
{
	const Faults faults = FaultsOf (r, sag);
	EXPECT_EQ (faults.Bad (), 0u) << faults.Text ();
	EXPECT_EQ (faults.stones, r.report.stones);
	EXPECT_GT (faults.whole, faults.stones / 2) << faults.Text ();
	const rc::Bounds before = BoundsOf (r.before), after = BoundsOf (r.after);
	EXPECT_EQ (before.lo, after.lo);
	EXPECT_EQ (before.hi, after.hi);
}

} // namespace

TEST (TEST_cgarchi_romanesque_stone_relief, the_table_tiles_its_square)
{
	const auto check = [] (rc::Matter matter, double meters, double joint, std::size_t count) {
		const rq::StoneBond &bond = rq::BondOf (matter);
		EXPECT_DOUBLE_EQ (bond.meters, meters);
		EXPECT_DOUBLE_EQ (bond.meters, rq::MatterTileMeters (matter));
		EXPECT_DOUBLE_EQ (bond.joint, joint);
		EXPECT_EQ (bond.stones.size (), count);
		double area = 0.0;
		for (const rq::Stone &s : bond.stones)
			area += (s.x1 - s.x0) * (s.y1 - s.y0);
		EXPECT_NEAR (area, meters * meters, 2e-3);
		// Chaque point du carreau est dans une seule case.
		std::size_t wrong = 0;
		for (double x = 0.0117; x < meters; x += 0.05)
			for (double y = 0.0123; y < meters; y += 0.05)
				wrong += std::count_if (bond.stones.begin (), bond.stones.end (), [&] (const rq::Stone &s) {
					return Modulo (x - s.x0, meters) < s.x1 - s.x0 && Modulo (y - s.y0, meters) < s.y1 - s.y0;
				}) == 1 ? 0 : 1;
		EXPECT_EQ (wrong, 0u);
	};
	check (rc::Matter::Rubble, 3.0, 0.018, 188);
	check (rc::Matter::CutStone, 2.4, 0.005, 32);
	EXPECT_THROW (rq::BondOf (rc::Matter::Plaster), std::invalid_argument);
	const auto parse = [] (const std::string &stones, const std::string &format = "romanesque-stones/v1") {
		return rq::ParseStoneBond ("{\"format\":\"" + format + "\",\"m\":{\"meters\":1,\"joint\":50,\"stones\":[" + stones + "]}}", "m");
	};
	EXPECT_EQ (parse ("[0,5000,0,5000,0,0,-1]").stones.size (), 1u);
	EXPECT_THROW (parse (""), std::invalid_argument);
	EXPECT_THROW (parse ("[0,5000,0,5000,0,0]"), std::invalid_argument);
	EXPECT_THROW (parse ("[0,50,0,5000,0,0,-1]"), std::invalid_argument);
	EXPECT_THROW (parse ("[0,5000,0,5000,0,0,0],[0,5000,0,5000,0,0,-1]"), std::invalid_argument);
	EXPECT_THROW (parse ("[0,5000,0,5000,0,0,-1]", "autre"), std::invalid_argument);
	EXPECT_THROW (rq::ParseStoneBond ("{", "m"), std::invalid_argument);
}

TEST (TEST_cgarchi_romanesque_stone_relief, stones_are_closed_held_and_at_their_place_in_the_image)
{
	for (const std::string belfry : {"mur", "tour", "aucun"})
		for (const std::string decor : {"oui", "non"})
		{
			SCOPED_TRACE (belfry + ", decor " + decor);
			const Relief r = Reliefed (Small ({{"clocher", belfry}, {"encadrements", decor}, {"chaines", decor}, {"bandeaux", decor}, {"corniche", decor}}));
			ExpectSound (r);
			EXPECT_GT (r.report.panels, 10u);
			EXPECT_GT (r.report.hidden, 100u);
		}
}

// Au 1/25, pans coupes aux angles ; au 1/200, joints de 40 mm et moellons refendus reunis.
TEST (TEST_cgarchi_romanesque_stone_relief, holds_at_other_scales)
{
	std::map<double, sg::StoneReliefReport> reports;
	for (const double scale : {25.0, 50.0, 150.0, 200.0})
	{
		SCOPED_TRACE ("1/" + std::to_string (scale));
		const Relief r = Reliefed (Small ({{"clocher", "mur"}}), {scale, 0.2});
		ExpectSound (r);
		reports[scale] = r.report;
		// Largeur du dessus d'une pierre entiere : au moins le detail, sauf fragments.
		double least = 1e9;
		for (const Laid &s : StonesOf (r))
		{
			std::array<double, 2> v = {1e9, -1e9};
			const double top = s.Range (2)[1];
			for (const V3 &p : s.at)
				if (p[2] > top - 1e-5)
					v = {std::min (v[0], p[1]), std::max (v[1], p[1])};
			const std::array<double, 2> w = s.Range (1);
			for (const rq::Stone &t : rq::BondOf (s.matter).stones)
				if (!s.round && std::fabs (w[1] - w[0] - (t.y1 - t.y0 - (s.matter == rc::Matter::Rubble ? r.report.sizes.rubbleJoint : r.report.sizes.cutJoint))) < 1e-5)
					least = std::min (least, v[1] - v[0]);
		}
		EXPECT_GE (least, r.report.sizes.detail - 1e-5);
	}
	EXPECT_EQ (reports[50.0].merged, 0u);
	EXPECT_GT (reports[200.0].merged, 0u);
	// 12 triangles par pierre, 28 avec des pans coupes.
	EXPECT_GT (reports[25.0].triangles, 3 * reports[150.0].triangles / 2);
}

TEST (TEST_cgarchi_romanesque_stone_relief, sizes_follow_the_detail)
{
	struct Case
	{
		double scale, detail, relief, rubble, cut;
		bool   bounded, widened;
	};
	for (const Case &c : {Case {25.0, 0.2, 0.016, 0.018, 0.005, false, false}, {50.0, 0.2, 0.016, 0.018, 0.010, false, false}, {100.0, 0.2, 0.021, 0.020, 0.020, false, true},
	                      {150.0, 0.2, 0.031, 0.030, 0.030, false, true}, {200.0, 0.2, 0.031, 0.040, 0.040, true, true}})
	{
		SCOPED_TRACE ("1/" + std::to_string (c.scale));
		const sg::StoneReliefSizes s = sg::SizeStoneRelief ({c.scale, c.detail});
		EXPECT_NEAR (s.relief, c.relief, 1e-12);
		EXPECT_NEAR (s.rubbleJoint, c.rubble, 1e-12);
		EXPECT_NEAR (s.cutJoint, c.cut, 1e-12);
		EXPECT_NEAR (s.dressingLift, c.relief + 0.002, 1e-12);
		EXPECT_EQ (s.reliefBounded, c.bounded);
		EXPECT_EQ (s.jointWidened, c.widened);
	}
	// Saillie de 31 mm : bornee au-dela seulement.
	EXPECT_FALSE (sg::SizeStoneRelief ({100.0, 0.305}).reliefBounded);
	EXPECT_FALSE (sg::SizeStoneRelief ({100.0, 0.31}).reliefBounded);
	EXPECT_TRUE (sg::SizeStoneRelief ({100.0, 0.311}).reliefBounded);
	EXPECT_NO_THROW (sg::SizeStoneRelief ({100.0, 0.4}));
	EXPECT_THROW (sg::SizeStoneRelief ({100.0, 0.401}), std::invalid_argument);
	EXPECT_THROW (sg::SizeStoneRelief ({300.0, 0.2}), std::invalid_argument);
	// Le detail que propose le refus est admis.
	for (const double scale : {21.0, 100.0, 150.0, 200.0, 300.0, 350.0, 900.0, 1000.0})
	{
		std::string motif;
		try { sg::SizeStoneRelief ({scale, 2.0}); }
		catch (const std::invalid_argument &e) { motif = e.what (); }
		const std::size_t at = motif.rfind (" a ");
		ASSERT_NE (at, std::string::npos) << scale << " " << motif;
		const double proposed = std::stod (motif.substr (at + 3));
		EXPECT_NO_THROW (sg::SizeStoneRelief ({scale, proposed})) << motif;
		EXPECT_GT (proposed * scale, 36.0) << motif;
	}
	EXPECT_NO_THROW (sg::SizeTileRelief ({300.0, 0.2}));
	const double nan = std::numeric_limits<double>::quiet_NaN (), infinite = std::numeric_limits<double>::infinity ();
	for (const double bad : {nan, infinite, -infinite, 0.0, -100.0, 0.5, 1001.0})
		EXPECT_THROW (sg::SizeStoneRelief ({bad, 0.2}), std::invalid_argument) << bad;
	for (const double bad : {nan, infinite, 0.0, -0.2, 0.009, 2.1})
		EXPECT_THROW (sg::SizeStoneRelief ({10.0, bad}), std::invalid_argument) << bad;
	const sg::MeshSink church = Derived (Small ({}));
	sg::MeshSink out;
	EXPECT_THROW (sg::AddStoneRelief (church, {300.0, 0.2}, out), std::invalid_argument);
	EXPECT_TRUE (out.Parts ().empty ());
	sg::AddStoneRelief (church, {}, out);
	EXPECT_THROW (sg::AddStoneRelief (church, {}, out), std::logic_error);
}

// Seules avancent les faces des pierres d'encadrement et d'angle.
TEST (TEST_cgarchi_romanesque_stone_relief, only_the_dressings_move)
{
	for (const std::string belfry : {"mur", "tour"})
	{
		SCOPED_TRACE (belfry);
		const Relief r = Reliefed ({{"clocher", belfry}}, {50.0, 0.3});
		const double lift = r.report.sizes.dressingLift;
		std::map<std::string, std::size_t> moved;
		std::size_t changed = 0, wrong = 0, forward = 0, retagged = 0;
		for (std::size_t i = 0; i < r.before.Parts ().size (); ++i)
		{
			const sg::MeshPart &a = r.before.Parts ()[i], &b = r.after.Parts ()[i];
			ASSERT_EQ (a.terminal, b.terminal);
			ASSERT_EQ (a.vertexCount, b.vertexCount);
			ASSERT_EQ (a.faceCount, b.faceCount);
			retagged += TagOf (a).matters == TagOf (b).matters ? 0 : 1;
			const bool dressing = a.terminal == "roman.claveau" || a.terminal == "roman.piedroit" || a.terminal == "roman.harpe";
			const rc::Piece p = PieceAt (r.before, i), q = PieceAt (r.after, i);
			if (dressing)
			{
				++moved[a.terminal];
				EXPECT_EQ (rc::Defect (q), "") << a.terminal;
			}
			const std::size_t still = forward;
			for (std::size_t v = 0; v < p.v.size (); ++v)
			{
				const double by = rc::Length (rc::Sub (q.v[v], p.v[v]));
				if (!dressing)
					changed += p.v[v] == q.v[v] ? 0 : 1;
				else if (by > 0.0)
				{
					++forward;
					// Le coin d'une harpe avance sur ses deux faces.
					wrong += std::fabs (by - lift) < 5e-4 || std::fabs (by - lift * std::sqrt (2.0)) < 2e-6 ? 0 : 1;
				}
			}
			// La face avance, pas le dos : la moitie des sommets.
			if (dressing)
				EXPECT_EQ (forward - still, p.v.size () / 2) << a.terminal;
		}
		EXPECT_EQ (moved.size (), 3u);
		EXPECT_EQ (changed, 0u);
		EXPECT_EQ (retagged, 0u);
		EXPECT_EQ (wrong, 0u);
		EXPECT_GT (forward, 500u);
		// Saillie d'origine de 20 mm : la face reste devant la pierre la plus saillante.
		EXPECT_GT (0.020 + lift, r.report.sizes.relief + 0.004 + 0.010);
	}
}

namespace
{

// Points visibles des parements sans pierre ni joint de la table.
struct Cover
{
	std::size_t sampled = 0, round = 0, bare = 0;   // `round` : a l'abside
	std::string first;
};

Cover CoverOf (const Relief &r)
{
	Cover cover;
	std::vector<rc::Facet> others, faces;
	std::vector<const rq::CylinderUv *> cylinders;   // de `faces` ; nul pour un plan
	for (std::size_t i = 0; i < r.before.Parts ().size (); ++i)
	{
		const sg::MeshPart &part = r.after.Parts ()[i];
		const sg::RomanPiece &tag = TagOf (part);
		std::vector<rc::Facet> facets;
		AddFacets (facets, PieceAt (r.after, i));
		others.insert (others.end (), facets.begin (), facets.end ());
		const bool buttress = part.terminal == "roman.boite" && tag.matters.front () == rc::Matter::CutStone && rc::BoundsOf (PieceAt (r.after, i)).hi[2] > 1.0 && rc::BoundsOf (PieceAt (r.after, i)).lo[2] < 1.0;   // un tailloir est plus haut
		for (std::size_t f = 0; f < facets.size (); ++f)
		{
			facets[f].matter = tag.matters[f];
			const bool wall = ShowsStones (tag, f);
			const auto *cylinder = std::get_if<rq::CylinderUv> (&tag.uv.surfaces.at (tag.uv.ofFace[f]));
			const bool round = cylinder && cylinder->side == 1 && tag.matters[f] != rc::Matter::Tile && (wall || part.terminal == "roman.couronnement");
			if ((round || (!cylinder && (wall || buttress))) && std::fabs (facets[f].n[2]) < 1e-6)
			{
				faces.push_back (facets[f]);
				cylinders.push_back (cylinder);
			}
		}
	}
	const rc::UpRay solid (others);
	const std::vector<rc::Facet> bodies = BodiesOf (r.before);
	const rc::UpRay body (bodies);
	const std::vector<Laid> stones = StonesOf (r);
	const double margin = std::max (r.report.sizes.rubbleJoint, r.report.sizes.cutJoint) + r.report.sizes.detail + 0.004, ahead = r.report.sizes.relief + 0.0045;
	// Une piece ecartee du mur ne cache pas : la pierre comble l'intervalle.
	const auto covered = [&] (const V3 &p, const V3 &n) { return In (solid, Moved (p, ahead, n)) && In (solid, Moved (p, 0.005, n)); };
	const auto onFace = [&faces] (const rc::Facet &like, const V3 &p) {
		return std::any_of (faces.begin (), faces.end (), [&] (const rc::Facet &f) {
			if (f.matter != like.matter || rc::Dot (f.n, like.n) < 1.0 - 1e-9 || std::fabs (rc::Dot (f.n, rc::Sub (p, f.p[0]))) > 1e-4)
				return false;
			for (int k = 0; k < 3; ++k)
				if (rc::Dot (f.n, rc::Cross (rc::Sub (f.p[(k + 1) % 3], f.p[k]), rc::Sub (p, f.p[k]))) < -1e-9)
					return false;
			return true;
		});
	};
	for (std::size_t face = 0; face < faces.size (); ++face)
	{
		const rc::Facet &f = faces[face];
		const rq::CylinderUv *round = cylinders[face];
		// Au dos des pierres aussi : le jambage d'une baie de l'abside n'est pas d'equerre au mur.
		const auto onWall = [&] (const V3 &q) { return round ? In (body, Moved (q, -0.010, f.n)) && In (body, Moved (q, -kEmbed - 0.005, f.n)) : onFace (f, q); };
		const V3 along = {-f.n[1], f.n[0], 0.0};
		const int n = 1 + static_cast<int> (std::sqrt (f.area) / 0.12);
		for (int i = 0; i < n; ++i)
			for (int j = 0; i + j < n; ++j)
			{
				const double a = (i + 0.31) / n, b = (j + 0.37) / n;
				const V3 p = Moved (Moved (f.p[0], a, rc::Sub (f.p[1], f.p[0])), b, rc::Sub (f.p[2], f.p[0]));
				bool clear = true;
				for (int k = 0; k <= 8 && clear; ++k)
				{
					const double reach = k == 0 ? 0.0 : margin, angle = k * 0.785398;
					V3 q = Moved (p, reach * std::cos (angle), along);
					q[2] += reach * std::sin (angle);
					clear = onWall (q) && !covered (q, f.n);
				}
				if (!clear)
					continue;
				const rq::StoneBond &bond = rq::BondOf (f.matter);
				const double half = (f.matter == rc::Matter::Rubble ? r.report.sizes.rubbleJoint : r.report.sizes.cutJoint) / 2.0 + 0.0015;
				const rq::Point2 uv = round ? rq::DevelopUv (*round, {p, p, p})[0] : rq::Point2 {rc::Dot (along, p), -p[2]};
				const double u = uv[0], v = uv[1];
				const bool inStone = std::any_of (bond.stones.begin (), bond.stones.end (), [&] (const rq::Stone &s) {
					const double x = Modulo (u - s.x0, bond.meters), y = Modulo (v - s.y0, bond.meters);
					return x > half && x < s.x1 - s.x0 - half && y > half && y < s.y1 - s.y0 - half;
				});
				if (!inStone)
					continue;
				++(round ? cover.round : cover.sampled);
				if (std::any_of (stones.begin (), stones.end (), [&] (const Laid &s) {
					    if (round ? !s.round : s.round || s.matter != f.matter || rc::Dot (s.normal, f.n) < 1.0 - 1e-9 || std::fabs (rc::Dot (f.n, rc::Sub (s.points[0], p)) - s.at[0][2]) > 1e-4)
						    return false;
					    const std::array<double, 2> x = s.Range (0), y = s.Range (1);
					    return u > x[0] && u < x[1] && v > y[0] && v < y[1];
				    }))
					continue;
				if (cover.bare++ == 0)
					cover.first = std::to_string (p[0]) + " " + std::to_string (p[1]) + " " + std::to_string (p[2]);
			}
	}
	return cover;
}

} // namespace

TEST (TEST_cgarchi_romanesque_stone_relief, no_stone_is_missing_where_the_wall_shows)
{
	for (const std::string belfry : {"mur", "tour"})
	{
		SCOPED_TRACE (belfry);
		const Cover cover = CoverOf (Reliefed (Small ({{"clocher", belfry}})));
		EXPECT_GT (cover.sampled, 1000u);
		EXPECT_GT (cover.round, 300u);
		EXPECT_EQ (cover.bare, 0u) << cover.first;
	}
}

TEST (TEST_cgarchi_romanesque_stone_relief, no_cut_stone_is_missing_on_the_provencal_walls)
{
	const Cover cover = CoverOf (Provencal ("nue"));
	EXPECT_GT (cover.sampled, 1000u);
	EXPECT_GT (cover.round, 300u);
	EXPECT_EQ (cover.bare, 0u) << cover.first;
}

// Eglise des defauts : murs droits, batiere et fleche de pierre du Beauvaisis.
const std::vector<sg::GrammarParameters> kSquare = {
    {{"chevet", "carre"}},
    {{"chevet", "carre"}, {"clocher", "tour"}},
    {{"chevet", "carre"}, {"clocher", "tour"}, {"fleche", "batiere"}},
    {{"chevet", "carre"}, {"clocher", "aucun"}, {"pignonPortail", "oui"}}};

TEST (TEST_cgarchi_romanesque_stone_relief, no_stone_is_missing_on_the_church_of_the_beauvaisis)
{
	for (const sg::GrammarParameters &params : kSquare)
	{
		SCOPED_TRACE (params.size () > 1 ? params.rbegin ()->second + " " + params.at ("clocher") : "defauts");
		const Relief r = Reliefed (Small (params));
		ExpectSound (r);
		const Cover cover = CoverOf (r);
		EXPECT_GT (cover.sampled, 1000u);
		EXPECT_EQ (cover.round, 0u);
		EXPECT_EQ (cover.bare, 0u) << cover.first;
	}
}

// Une cloche, un gond ou un verre ne touche pas une pierre hors du mur ou il est scelle.
TEST (TEST_cgarchi_romanesque_stone_relief, fittings_stay_clear_of_the_stones)
{
	for (sg::GrammarParameters params : {sg::GrammarParameters {{"clocher", "mur"}}, {{"clocher", "tour"}, {"vantaux", "fermes"}}, {{"clocher", "mur"}, {"ressauts", "0"}, {"portail", "0.8"}, {"epaisseur", "0.5"}},
	                                     {{"clocher", "mur"}, {"baies", "3"}, {"baie", "0.4"}, {"encadrements", "non"}}})
	{
		params.insert ({{"longueur", "8"}, {"travees", "2"}, {"charpente", "non"}});
		const Relief r = Reliefed (params);
		std::vector<rc::Facet> stones, bodies = BodiesOf (r.before);
		for (std::size_t i = r.before.Parts ().size (); i < r.after.Parts ().size (); ++i)
			AddFacets (stones, PieceAt (r.after, i));
		const rc::UpRay inStones (stones), inBodies (bodies);
		std::map<rc::Matter, std::size_t> tested;
		std::vector<rc::Facet> fittings;
		std::size_t met = 0;
		std::string first;
		for (std::size_t i = 0; i < r.before.Parts ().size (); ++i)
		{
			const rc::Matter matter = TagOf (r.before.Parts ()[i]).matters.front ();
			if (matter != rc::Matter::Glass && matter != rc::Matter::Iron && matter != rc::Matter::Bronze && matter != rc::Matter::Timber)
				continue;
			std::vector<rc::Facet> facets;
			AddFacets (facets, PieceAt (r.after, i));
			for (const rc::Facet &f : facets)
			{
				const int n = 1 + static_cast<int> (std::sqrt (f.area) / 0.03);
				for (int a = 0; a < n; ++a)
					for (int b = 0; a + b < n; ++b)
					{
						const V3 p = Moved (Moved (f.p[0], (a + 0.3) / n, rc::Sub (f.p[1], f.p[0])), (b + 0.3) / n, rc::Sub (f.p[2], f.p[0]));
						if (In (inBodies, p))
							continue;
						++tested[matter];
						if (In (inStones, p) && met++ == 0)
							first = std::string (rq::MatterName (matter)) + " en " + std::to_string (p[0]) + " " + std::to_string (p[1]) + " " + std::to_string (p[2]);
					}
			}
			fittings.insert (fittings.end (), facets.begin (), facets.end ());
		}
		const rc::UpRay inFittings (fittings);
		for (const Laid &s : StonesOf (r))
			for (const V3 &p : s.points)
				met += !In (inBodies, p) && In (inFittings, p) ? 1 : 0;
		EXPECT_EQ (tested.size (), 4u);
		EXPECT_EQ (met, 0u) << first;
	}
}

// L'interieur de la tour est de moellon, comme son dehors : seul le role de la face les distingue.
TEST (TEST_cgarchi_romanesque_stone_relief, the_inside_of_the_tower_stays_smooth)
{
	const Relief r = Reliefed (Small ({{"clocher", "tour"}}));
	std::array<double, 2> x = {1e9, -1e9}, y = x;   // entre les parements qui se font face
	std::size_t inner = 0;
	for (std::size_t i = 0; i < r.before.Parts ().size (); ++i)
	{
		const sg::RomanPiece &tag = TagOf (r.before.Parts ()[i]);
		const rc::Piece piece = PieceAt (r.before, i);
		for (std::size_t f = 0; f < tag.roles.size (); ++f)
			if (tag.roles[f] == rq::WallFace::Inner && tag.matters[f] == rc::Matter::Rubble)
			{
				++inner;
				const rc::Tri &t = piece.f[f];
				const V3 n = rc::Cross (rc::Sub (piece.v[t[1]], piece.v[t[0]]), rc::Sub (piece.v[t[2]], piece.v[t[0]]));
				std::array<double, 2> &range = std::fabs (n[0]) > std::fabs (n[1]) ? x : y;
				const double at = piece.v[t[0]][&range == &x ? 0 : 1];
				range = {std::min (range[0], at), std::max (range[1], at)};
			}
	}
	ASSERT_GT (inner, 8u);
	ASSERT_GT (x[1] - x[0], 1.0);
	ASSERT_GT (y[1] - y[0], 1.0);
	std::size_t within = 0;
	for (const Laid &s : StonesOf (r))
		for (const V3 &p : s.points)
			within += p[0] > x[0] + 1e-3 && p[0] < x[1] - 1e-3 && p[1] > y[0] + 1e-3 && p[1] < y[1] - 1e-3 ? 1 : 0;
	EXPECT_EQ (within, 0u);
}

TEST (TEST_cgarchi_romanesque_stone_relief, no_face_lies_in_the_plane_of_another)
{
	for (const auto &[belfry, detail] : {std::pair<std::string, double> {"mur", 0.2}, {"tour", 0.2}, {"mur", 0.17}, {"mur", 0.4}})
	{
		SCOPED_TRACE (belfry + ", " + std::to_string (detail));
		const Relief r = Reliefed (Small ({{"clocher", belfry}}), {100.0, detail});
		// Pieces d'origine telles quelles, puis avancees et avec les pierres : seules des superpositions d'origine restent.
		std::vector<rc::Piece> before, after, stones, back;
		for (std::size_t i = 0; i < r.after.Parts ().size (); ++i)
		{
			const bool building = i < r.before.Parts ().size ();
			if (building)
				before.push_back (PieceAt (r.before, i));
			after.push_back (PieceAt (r.after, i));
			if (building)
				continue;
			stones.push_back (after.back ());
			back.push_back (after.back ());
			for (rc::Tri &t : back.back ().f)
				std::swap (t[1], t[2]);
		}
		EXPECT_LE (rc::CoplanarOverlap (after), rc::CoplanarOverlap (before) + 1e-9);
		stones.insert (stones.end (), back.begin (), back.end ());
		EXPECT_NEAR (rc::CoplanarOverlap (stones), 0.0, 1e-9);
	}
}

namespace
{

// Vides fermes de l'union de `facets` dans une fenetre : droites d'axe `axis` au pas de 5 mm, vides voisins joints s'ils se
// touchent. Un vide qui atteint un bord de la fenetre est ouvert. Rend leur volume, en m3.
double ClosedVoids (const std::vector<rc::Facet> &facets, std::size_t axis, const V3 &lo, const V3 &hi)
{
	constexpr double kStep = 0.005;
	const std::size_t ka = (axis + 1) % 3, kb = (axis + 2) % 3;
	const long na = std::lround ((hi[ka] - lo[ka]) / kStep), nb = std::lround ((hi[kb] - lo[kb]) / kStep);
	std::vector<std::vector<std::pair<double, int>>> hits (static_cast<std::size_t> (na * nb));
	const auto at = [&] (double from, long i) { return from + (static_cast<double> (i) + 0.5) * kStep + 1.7e-5; };
	for (const rc::Facet &f : facets)
	{
		if (std::fabs (f.n[axis]) < 1e-9)
			continue;
		const auto [a0, a1] = std::minmax ({f.p[0][ka], f.p[1][ka], f.p[2][ka]});
		const auto [b0, b1] = std::minmax ({f.p[0][kb], f.p[1][kb], f.p[2][kb]});
		const double sign = f.n[axis] > 0.0 ? 1.0 : -1.0;
		for (long a = std::max (0L, static_cast<long> (std::floor ((a0 - lo[ka]) / kStep)) - 1); a < na && at (lo[ka], a) <= a1; ++a)
			for (long b = std::max (0L, static_cast<long> (std::floor ((b0 - lo[kb]) / kStep)) - 1); b < nb && at (lo[kb], b) <= b1; ++b)
			{
				const double x = at (lo[ka], a), y = at (lo[kb], b);
				bool in = true;
				for (int k = 0; k < 3 && in; ++k)
				{
					const V3 &p = f.p[k], &q = f.p[(k + 1) % 3];
					in = sign * ((q[ka] - p[ka]) * (y - p[kb]) - (q[kb] - p[kb]) * (x - p[ka])) > 0.0;
				}
				if (in)
					hits[static_cast<std::size_t> (a * nb + b)].push_back ({f.p[0][axis] - (f.n[ka] * (x - f.p[0][ka]) + f.n[kb] * (y - f.p[0][kb])) / f.n[axis], f.n[axis] > 0.0 ? 1 : -1});
			}
	}
	std::vector<std::array<double, 2>> gaps = {{0.0, 0.0}};   // 0 : le dehors
	std::vector<std::vector<unsigned>> of (hits.size ());
	for (std::size_t c = 0; c < hits.size (); ++c)
	{
		std::sort (hits[c].begin (), hits[c].end (), [] (const auto &a, const auto &b) { return a.first > b.first; });
		double upper = 1e9;
		int inside = 0;
		const auto open = [&] (double low) {
			if (upper - low < 1e-5)
				return;
			of[c].push_back (static_cast<unsigned> (gaps.size ()));
			gaps.push_back ({low, upper});
		};
		for (const auto &[z, turn] : hits[c])
		{
			if (inside == 0 && turn > 0)
				open (z);
			inside += turn;
			if (inside == 0)
				upper = z;
		}
		open (-1e9);
	}
	std::vector<unsigned> root (gaps.size ());
	std::iota (root.begin (), root.end (), 0u);
	const auto top = [&root] (unsigned v) {
		while (root[v] != v)
			v = root[v] = root[root[v]];
		return v;
	};
	for (long a = 0; a < na; ++a)
		for (long b = 0; b < nb; ++b)
			for (const unsigned g : of[static_cast<std::size_t> (a * nb + b)])
			{
				if (gaps[g][1] > hi[axis] || gaps[g][0] < lo[axis] || a == 0 || b == 0 || a + 1 == na || b + 1 == nb)
					root[top (g)] = top (0);
				for (const auto &[da, db] : {std::pair<long, long> {1, 0}, {0, 1}})
					if (a + da < na && b + db < nb)
						for (const unsigned h : of[static_cast<std::size_t> ((a + da) * nb + b + db)])
							if (std::min (gaps[g][1], gaps[h][1]) > std::max (gaps[g][0], gaps[h][0]))
								root[top (g)] = top (h);
			}
	double volume = 0.0;
	for (unsigned g = 1; g < gaps.size (); ++g)
		if (top (g) != top (0))
			volume += (gaps[g][1] - gaps[g][0]) * kStep * kStep;
	return volume;
}

} // namespace

// Fenetres ou des pieces s'ecartent du mur ou se rencontrent : faitiere contre le clocher, chaine d'angle, contrefort sous la corniche,
// encadrement et bandeau, angle nu.
TEST (TEST_cgarchi_romanesque_stone_relief, no_pocket_is_closed)
{
	struct Window
	{
		const char *name;
		std::size_t axis;
		V3          lo, hi;
	};
	for (const bool decor : {true, false})
	{
		const std::string yes = decor ? "oui" : "non";
		const Relief r = Reliefed ({{"clocher", "mur"}, {"longueur", "8"}, {"travees", "2"}, {"encadrements", yes}, {"chaines", yes}, {"bandeaux", yes}, {"corniche", yes}});
		std::vector<rc::Facet> before, after;
		for (std::size_t i = 0; i < r.after.Parts ().size (); ++i)
		{
			AddFacets (after, PieceAt (r.after, i));
			if (i < r.before.Parts ().size ())
				AddFacets (before, PieceAt (r.before, i));
		}
		const double west = -4.9, south = -3.9;   // nus de la nef : longueur / 2 et largeur / 2, plus l'epaisseur
		for (const Window &w : {Window {"faitiere contre le clocher", 0, {west - 1.0, -0.7, 6.8}, {west + 3.0, 0.7, 8.4}}, {"angle sud-ouest", 1, {west - 0.2, south - 0.5, 0.5}, {west + 1.2, south + 0.4, 2.0}},
		                        {"haut d'un contrefort", 1, {-0.8, south - 0.7, 4.6}, {0.8, south + 0.4, 6.1}}, {"fenetre", 1, {-2.8, south - 0.5, 2.6}, {-1.2, south + 0.4, 4.4}}})
		{
			SCOPED_TRACE (std::string (w.name) + ", decor " + yes);
			EXPECT_LE (ClosedVoids (after, w.axis, w.lo, w.hi), ClosedVoids (before, w.axis, w.lo, w.hi) + 1e-7);
		}
	}
	// Le detecteur voit une boite creuse.
	std::vector<rc::Facet> hollow;
	for (const double half : {0.05, 0.03})
	{
		rc::Piece box;
		for (int v = 0; v < 8; ++v)
			box.v.push_back ({v & 1 ? half : -half, v & 2 ? half : -half, v & 4 ? half : -half});
		box.f = {{0, 2, 1}, {1, 2, 3}, {4, 5, 6}, {5, 7, 6}, {0, 1, 4}, {1, 5, 4}, {2, 6, 3}, {3, 6, 7}, {0, 4, 2}, {2, 4, 6}, {1, 3, 5}, {3, 7, 5}};
		if (half < 0.04)
			for (rc::Tri &t : box.f)
				std::swap (t[1], t[2]);
		AddFacets (hollow, box);
	}
	EXPECT_NEAR (ClosedVoids (hollow, 1, {-0.1, -0.1, -0.1}, {0.1, 0.1, 0.1}), 0.06 * 0.06 * 0.06, 2e-5);
}

// Abside : pierres d'une seule coque a travers les facettes et le lit du couronnement, qui couvrent le mur.
TEST (TEST_cgarchi_romanesque_stone_relief, the_apse_is_covered_by_folded_stones)
{
	for (const std::string segments : {"32", "96", "512"})
	{
		SCOPED_TRACE ("segments " + segments);
		const Relief r = Reliefed (Small ({{"clocher", "aucun"}, {"segments", segments}, {"corniche", "non"}, {"bandeaux", "non"}}));
		// Au 32e de tour, le couronnement et le mur n'ont pas les memes facettes : 15 mm d'ecart.
		ExpectSound (r, segments == "32" ? 0.016 : 0.003);
		std::size_t round = 0, folded = 0, across = 0;
		double area = 0.0;
		for (const Laid &s : StonesOf (r))
		{
			if (!s.round)
				continue;
			++round;
			const std::array<double, 2> u = s.Range (0), v = s.Range (1);
			folded += s.points.size () > 8 ? 1 : 0;
			across += v[0] < -3.6 && v[1] > -3.6 ? 1 : 0;   // naissance du cul-de-four
			area += (u[1] - u[0]) * (v[1] - v[0]);
		}
		EXPECT_GT (round, 400u);
		EXPECT_GT (folded, round / 3);
		EXPECT_GT (across, 10u);
		// Demi-cylindre de 3,15 m de rayon sur 4,2 m environ, moins trois fenetres et les joints.
		EXPECT_GT (area, 0.75 * (3.14159 * 3.15 * 4.2 - 3.0 * 1.0));
	}
}

// Abside sans fenetre, de rayons varies : des aretes de facettes tombent au ras des pierres, et aucune ne manque.
TEST (TEST_cgarchi_romanesque_stone_relief, no_stone_is_missing_on_the_apse)
{
	// Au detail le plus fin : 0,1 mm a l'echelle de l'edifice.
	{
		const Relief fine = Reliefed (Small ({{"clocher", "aucun"}, {"abside", "5"}, {"fenetresAbside", "0"}}), {10.0, 0.01});
		const Cover cover = CoverOf (fine);
		EXPECT_GT (cover.round, 300u);
		EXPECT_EQ (cover.bare, 0u) << cover.first;
	}
	const rq::StoneBond &bond = rq::BondOf (rc::Matter::Rubble);
	std::size_t wanted = 0, missing = 0;
	for (int k = 0; k < 12; ++k)
	{
		const double radius = 2.0 + 0.0137 * k + 0.9;
		const Relief r = Reliefed (Small ({{"clocher", "aucun"}, {"abside", std::to_string (2.0 * (radius - 0.9))}, {"fenetresAbside", "0"}, {"corniche", "non"}, {"bandeaux", "non"}}));
		std::vector<rq::Point2> centres;
		for (const Laid &s : StonesOf (r))
			if (s.round)
				centres.push_back ({(s.Range (0)[0] + s.Range (0)[1]) / 2.0, (s.Range (1)[0] + s.Range (1)[1]) / 2.0});
		for (const rq::Stone &s : bond.stones)
			for (int i = -4; i <= 4; ++i)
				for (int j = -2; j <= 0; ++j)
				{
					const double x0 = s.x0 + i * bond.meters, x1 = s.x1 + i * bond.meters, y0 = s.y0 + j * bond.meters, y1 = s.y1 + j * bond.meters;
					if (std::max (-x0, x1) > 1.5707 * radius - 0.03 || y0 < -3.5 || y1 > -0.03)
						continue;
					++wanted;
					missing += std::any_of (centres.begin (), centres.end (), [&] (const rq::Point2 &c) { return std::fabs (c[0] - (x0 + x1) / 2.0) < 2e-3 && std::fabs (c[1] - (y0 + y1) / 2.0) < 2e-3; }) ? 0 : 1;
				}
	}
	EXPECT_GT (wanted, 5000u);
	EXPECT_EQ (missing, 0u);
}

// Jour d'une baie de l'abside : son jambage est parallele a l'axe de la fenetre, non au rayon. Large baie, mur courbe et mince.
TEST (TEST_cgarchi_romanesque_stone_relief, apse_stones_stay_out_of_the_windows)
{
	const sg::GrammarParameters tight {{"abside", "2"}, {"epaisseur", "0.5"}, {"fenetre", "1.2"}, {"fenetresAbside", "1"}, {"ebrasement", "1"}, {"elancement", "1"}, {"hauteurAbside", "3"}, {"encadrements", "non"},
	                                   {"clocher", "aucun"}, {"bandeaux", "non"}, {"corniche", "non"}, {"ressauts", "0"}, {"fenetreFacade", "non"}, {"appui", "2"}};
	const sg::GrammarParameters pierced {{"fenetresAbside", "3"}, {"fenetre", "0.6"}, {"encadrements", "non"}, {"clocher", "aucun"}};
	for (const auto &[params, options] : {std::pair<sg::GrammarParameters, sg::PrintReliefOptions> {tight, {}}, {tight, {100.0, 0.05}}, {tight, {100.0, 0.4}}, {pierced, {}}, {pierced, {25.0, 0.1}}})
	{
		SCOPED_TRACE (params.at ("fenetresAbside") + " fenetres, 1/" + std::to_string (options.scale) + ", " + std::to_string (options.minDetail) + " mm");
		const Relief r = Reliefed (Small (params), options);
		ExpectSound (r);
		const Cover cover = CoverOf (r);
		EXPECT_GT (cover.round, 100u);
		EXPECT_EQ (cover.bare, 0u) << cover.first;
		if (params.at ("fenetresAbside") != "1")
			continue;
		// La fenetre est dans l'axe : vu par elle, rien de la face avant ne passe devant le jour.
		const std::vector<rc::Facet> facets = BodiesOf (r.before);
		const rc::UpRay body (facets);
		std::size_t front = 0, across = 0;
		for (const Laid &s : StonesOf (r))
			for (std::size_t v = 0; v < s.points.size (); ++v)
				if (s.round && s.at[v][2] > 0.0 && std::fabs (s.points[v][1]) < 0.8)
				{
					++front;
					across += In (body, Moved (s.points[v], -0.060 - s.at[v][2], {1.0, 0.0, 0.0})) ? 0 : 1;
				}
		EXPECT_GT (front, 100u);
		EXPECT_EQ (across, 0u);
	}
}

// Reglages extremes : rien ne leve, rien ne s'ouvre, meme quand un parement n'a pas de place pour une pierre.
TEST (TEST_cgarchi_romanesque_stone_relief, holds_at_extreme_settings)
{
	for (const sg::GrammarParameters &params :
	     {sg::GrammarParameters {{"saillie", "0.01"}}, {{"fenetre", "0.15"}, {"elancement", "4"}, {"encadrements", "non"}}, {{"epaisseur", "0.5"}, {"ressauts", "0"}, {"clocher", "tour"}},
	      {{"pente", "1.2"}, {"hauteur", "8"}, {"segments", "32"}}, {{"materiaux", "non"}}, {{"abside", "2"}, {"hauteurAbside", "1.5"}, {"fenetresAbside", "0"}},
	      {{"largeur", "3.3"}, {"abside", "2.7"}, {"hauteurAbside", "3"}, {"hauteur", "7"}, {"baies", "1"}, {"fenetresAbside", "1"}, {"portail", "1"}, {"clocher", "aucun"}}})
	{
		std::string name;
		for (const auto &[key, value] : params)
			name += key + "=" + value + " ";
		SCOPED_TRACE (name);
		ExpectSound (Reliefed (Small (params), {100.0, 0.3}), 0.016);
	}
	const Relief fine = Reliefed (Small ({}), {1.0, 0.01});
	ExpectSound (fine);
	// Une boite de pierre plus basse qu'un contrefort n'est pas un parement.
	const auto tree = [] (const std::string &matter, const std::string &top) {
		sg::MeshSink sink;
		sg::Derive (sg::Instantiate (sg::LoadRomanGrammar ("grammar essai/v2\nuses roman\naxiom A\nA --> roman.boite(\"" + matter + "\") {\nx0 = 0 m\nx1 = 0.03 m\ny0 = 0 m\ny1 = 0.03 m\nz0 = 0 m\nz1 = " + top + " m\n}\n", "essai"), {}), sink);
		return sink;
	};
	for (const auto &[matter, top] : {std::pair<std::string, std::string> {"pierre_taillee", "0.9"}, {"pierre_taillee", "1.1"}, {"moellon", "2"}})
	{
		const sg::MeshSink in = tree (matter, top);
		sg::MeshSink out;
		// Boite de 3 cm : les parements existent, aucune pierre n'y tient sans depasser.
		EXPECT_NO_THROW (sg::AddStoneRelief (in, {100.0, 0.4}, out));
		EXPECT_EQ (out.Parts ().size (), 1u) << matter << " " << top;
		EXPECT_EQ (out.Vertices (), in.Vertices ());
	}
}

// Une boite d'un metre contre le mur cache les pierres qu'elle couvre ; ecartee de 12 mm, aucune : elles comblent l'intervalle.
TEST (TEST_cgarchi_romanesque_stone_relief, only_a_piece_against_the_wall_hides_stones)
{
	const auto relief = [] (const std::string &gap) {
		sg::MeshSink in, out;
		sg::Derive (sg::Instantiate (sg::LoadRomanGrammar ("grammar essai/v2\nuses roman\nparam jeu real 0..1 m = 0\naxiom A\nA --> {\n"
		                                                   "roman.mur(\"sud\", \"moellon\") {\ncontour = polygone u [-1.5, 1.5, 1.5, -1.5] h [0, 0, 2, 2] m\ncontourInterieur = polygone u [-1.5, 1.5, 1.5, -1.5] h [0, 0, 2, 2] m\n"
		                                                   "position = 0 m\nepaisseur = 0.5 m\nsegments = 32 1\n}\n"
		                                                   "roman.boite(\"enduit\") {\nx0 = -0.5 m\nx1 = 0.5 m\ny0 = -0.3 - jeu m\ny1 = 0 - jeu m\nz0 = 0.5 m\nz1 = 1.5 m\n}\n}\n", "essai"),
		                             {{"jeu", gap}}),
		            in);
		return sg::AddStoneRelief (in, {}, out);
	};
	const sg::StoneReliefReport against = relief ("0"), apart = relief ("0.012");
	EXPECT_GT (against.hidden, 5u);
	EXPECT_EQ (apart.hidden, 0u);
	EXPECT_EQ (apart.stones, against.stones + against.hidden);
}

// Un bord de baie qui ne retire que le coin d'une pierre, a 17 m du sol : elle n'est pas prise pour une pierre entiere.
TEST (TEST_cgarchi_romanesque_stone_relief, a_nicked_corner_does_not_enter_a_bay)
{
	const Relief r = Reliefed ({{"abside", "3.919038"}, {"appui", "4.856157"}, {"baie", "1.061611"}, {"charpente", "non"}, {"clocher", "tour"}, {"colonnettes", "non"}, {"corniche", "non"}, {"ebrasement", "1.777711"},
	                            {"elancement", "3.241503"}, {"epaisseur", "1.680878"}, {"fenetre", "0.236884"}, {"hauteur", "11.441587"}, {"hauteurAbside", "2.359044"}, {"largeur", "6.937005"},
	                            {"longueur", "9.850096"}, {"pente", "0.539050"}, {"portail", "1.941812"}, {"ressauts", "1"}, {"saillie", "0"}, {"segments", "475"}, {"travees", "3"}, {"tympan", "non"}, {"chaines", "non"}},
	                           {100.0, 0.366973});
	ExpectSound (r);
}

// Au sommet d'un contrefort d'angle, une pierre qui ne le depasse que de 2 mm n'est pas omise.
TEST (TEST_cgarchi_romanesque_stone_relief, a_thin_lip_does_not_remove_the_stone)
{
	const Relief r = Reliefed ({{"abside", "3.286606"}, {"appui", "4.199874"}, {"baie", "0.852366"}, {"baies", "2"}, {"charpente", "non"}, {"clocher", "tour"}, {"colonnettes", "non"}, {"ebrasement", "1.421004"},
	                            {"elancement", "2.343104"}, {"encadrements", "non"}, {"epaisseur", "1.711681"}, {"faitieres", "non"}, {"fenetre", "1.050791"}, {"fenetreFacade", "non"}, {"fenetresAbside", "0"},
	                            {"hauteur", "13.497524"}, {"hauteurAbside", "7.739346"}, {"largeur", "6.974926"}, {"longueur", "5.920374"}, {"pente", "0.697129"}, {"portail", "1.123906"}, {"ressauts", "1"},
	                            {"saillie", "0.968981"}, {"segments", "164"}, {"travees", "2"}, {"tympan", "non"}},
	                           {100.0, 0.078774});
	ExpectSound (r);
	const Cover c = CoverOf (r);
	EXPECT_EQ (c.bare, 0u) << c.first;
}

TEST (TEST_cgarchi_romanesque_stone_relief, holds_on_the_basilica)
{
	const Relief r = Reliefed ({{"travees", "2"}, {"charpente", "non"}, {"encadrements", "oui"}, {"chaines", "oui"}, {"bandeaux", "oui"}, {"corniche", "oui"}, {"vitrages", "oui"}}, {}, true);
	ExpectSound (r);
	EXPECT_GT (r.report.stones, 5000u);
}

TEST (TEST_cgarchi_romanesque_stone_relief, holds_on_the_vaulted_church)
{
	for (const char *finish : {"oui", "non"})
	{
		SCOPED_TRACE (std::string ("finitions : ") + finish);
		Relief r;
		sg::Derive (sg::Instantiate (sg::RomanesqueVaultedGrammar (), {{"travees", "2"}, {"segments", "64"}, {"corniche", finish}, {"encadrements", finish}, {"vitrages", finish},
		                                                               {"vantaux", std::string (finish) == "oui" ? "ouverts" : "non"}}), r.before);
		r.report = sg::AddStoneRelief (r.before, {}, r.after);
		ExpectSound (r, 0.0041);   // abside de 3,3 m de rayon : 4,0 mm de fleche au 64e de tour
		EXPECT_GT (r.report.stones, 5000u);
	}
}

TEST (TEST_cgarchi_romanesque_stone_relief, holds_on_the_provencal_church)
{
	for (const char *facade : {"saintGabriel", "nue"})
	{
		SCOPED_TRACE (facade);
		const Relief r = Provencal (facade);
		EXPECT_EQ (WallMatter (r), rc::Matter::CutStone);
		ExpectSound (r, 0.0045);   // abside de 3,55 m de rayon : 4,3 mm de fleche au 64e de tour
		EXPECT_GT (r.report.stones, 4000u);
	}
}

// Joints annonces : ceux de la pierre des murs, 5 mm pour la pierre taillee et 18 pour le moellon, ou le detail s'il est plus large.
TEST (TEST_cgarchi_romanesque_stone_relief, the_joint_announced_is_that_of_the_walls)
{
	const auto announced = [] (const Relief &model, double scale) {
		sg::MeshSink out;
		return sg::AddStoneRelief (model.before, {scale, 0.2}, out);
	};
	const Relief cut = Provencal ("nue"), rubble = Reliefed (Small ({}));
	struct Case
	{
		const Relief *model;
		double scale;
		bool dressed;
		double joint;
		bool widened;
	};
	for (const Case &c : {Case {&cut, 20, true, 0.005, false}, {&cut, 50, true, 0.010, true}, {&rubble, 50, false, 0.018, false}, {&rubble, 100, false, 0.020, true}})
	{
		const sg::StoneReliefReport r = announced (*c.model, c.scale);
		EXPECT_EQ (r.dressed, c.dressed);
		EXPECT_NEAR (r.joint, c.joint, 1e-9);
		EXPECT_EQ (r.jointWidened, c.widened);
	}
}

// Points du jour des fenetres laterales de la voutee, grossi de `grow` et rogne de 5 mm, pris dans une pierre du relief : de part
// et d'autre du parement, jusqu'a la pointe du cintre.
std::size_t StonesAcrossBays (const Relief &r, const sg::GrammarParameters &params, double grow = 0.0)
{
	std::vector<rc::Facet> facets;
	for (std::size_t i = r.before.Parts ().size (); i < r.after.Parts ().size (); ++i)
		AddFacets (facets, PieceAt (r.after, i));
	const rc::UpRay relief (facets);
	const double b = std::stod (params.at ("brisureFenetres")), face = 2.5 + 1.0 + 3.1 + 1.0, half = 0.4, offset = half * (2.0 * b - 1.0);
	const double springing = 8.0 - half * std::sqrt (4.0 * b - 1.0), reach = half + offset + grow - 0.005;
	std::size_t across = 0;
	for (const double side : {-1.0, 1.0})
		for (const double axis : {-2.3, 2.3})
			for (double u = -half - grow; u <= half + grow; u += 0.01)
				for (double z = 5.61; z < springing + reach; z += 0.01)
				{
					if (std::hypot (std::fabs (u) + offset, std::max (0.0, z - springing)) > reach)
						continue;
					for (const double depth : {-0.01, 0.002})
						across += In (relief, {axis + u, side * (face + depth), z}) ? 1 : 0;
				}
	return across;
}

// Baies brisees : aucune pierre n'avance dans un jour, sans et avec encadrements.
TEST (TEST_cgarchi_romanesque_stone_relief, holds_around_pointed_bays)
{
	for (const auto &[pointed, belfry] : {std::pair {"0.71", "aucun"}, {"1", "tour"}})
		for (const char *dressed : {"oui", "non"})
		{
			SCOPED_TRACE (std::string (pointed) + ", clocher " + belfry + ", encadrements " + dressed);
			const sg::GrammarParameters params = {{"brisureFenetres", pointed}, {"brisurePortail", pointed}, {"brisureArcades", pointed}, {"arcade", "9.4"}, {"clocher", belfry},
			                                      {"encadrements", dressed}, {"travees", "2"}, {"segments", "64"}};
			Relief r;
			sg::Derive (sg::Instantiate (sg::RomanesqueVaultedGrammar (), params), r.before);
			r.report = sg::AddStoneRelief (r.before, {}, r.after);
			ExpectSound (r, 0.0041);
			EXPECT_GT (r.report.stones, 5000u);
			EXPECT_EQ (StonesAcrossBays (r, params), 0u);
			// La meme mesure sur des baies qui seraient plus larges voit les pierres qui les bordent.
			if (dressed == std::string ("non"))
				EXPECT_GT (StonesAcrossBays (r, params, 0.06), 100u);
		}
}

// Facade a arcatures : ses bandeaux et ses bancs cachent des pierres, aucune n'avance dans l'ouverture du portail, colonnettes comprises.
TEST (TEST_cgarchi_romanesque_stone_relief, holds_behind_an_arcaded_front)
{
	for (const auto &[pointed, belfry] : {std::pair {"0.5", "aucun"}, {"1", "aucun"}, {"0.5", "tour"}})
	{
		SCOPED_TRACE (std::string (pointed) + ", clocher " + belfry);
		std::size_t hidden[2] = {0, 0};
		for (const bool arcaded : {false, true})
		{
			Relief r;
			sg::Derive (sg::Instantiate (sg::RomanesqueVaultedGrammar (), {{"facade", arcaded ? "poitevine" : "nue"}, {"brisurePortail", pointed}, {"clocher", belfry}, {"travees", "2"}, {"segments", "64"}}), r.before);
			r.report = sg::AddStoneRelief (r.before, {}, r.after);
			ExpectSound (r, 0.0041);
			hidden[arcaded ? 1 : 0] = r.report.hidden;
			std::vector<rc::Facet> facets;
			for (std::size_t i = r.before.Parts ().size (); i < r.after.Parts ().size (); ++i)
				AddFacets (facets, PieceAt (r.after, i));
			const rc::UpRay relief (facets);
			const double plane = -4.6 - 1.0 - (std::string (belfry) == "tour" ? 7.0 : 0.0);
			// Jambages a 1,44 m de l'axe, et la meme mesure a 0,1 m au-dela, sur le parement.
			std::size_t inside = 0, beside = 0;
			for (const double side : {-1.0, 1.0})
				for (double z = 0.05; z < 2.0; z += 0.02)
				{
					for (double u = 0.0; u < 1.435; u += 0.02)
						inside += In (relief, {plane - 0.01, side * u, z}) ? 1 : 0;
					beside += In (relief, {plane - 0.01, side * 1.54, z}) ? 1 : 0;
				}
			EXPECT_EQ (inside, 0u);
			EXPECT_GT (beside, 20u);
		}
		EXPECT_GT (hidden[1], hidden[0]);
	}
}

// Voutes d'aretes : aucune pierre en relief dans l'edifice, et les memes dehors, avec ou sans doubleaux. Sous des demi-berceaux, la meme
// mesure voit celles des dosserets.
TEST (TEST_cgarchi_romanesque_stone_relief, holds_around_groin_vaults)
{
	std::size_t stones = 0;
	for (const char *vaults : {"demiBerceaux", "aretes", "aretesDoubleaux"})
	{
		SCOPED_TRACE (vaults);
		Relief r;
		sg::Derive (sg::Instantiate (sg::RomanesqueVaultedGrammar (), {{"voutesBasCotes", vaults}, {"travees", "2"}, {"segments", "64"}}), r.before);
		r.report = sg::AddStoneRelief (r.before, {}, r.after);
		ExpectSound (r, 0.0041);
		// Murs exterieurs : aucune pierre en deca de leur nu interieur.
		std::size_t inside = 0;
		for (const Laid &s : StonesOf (r))
			for (const V3 &p : s.points)
				inside += std::fabs (p[0]) < 4.6 && std::fabs (p[1]) < 6.6 && p[2] < 12.0 ? 1 : 0;
		if (vaults == std::string ("demiBerceaux"))
		{
			EXPECT_GT (inside, 1000u);
			continue;
		}
		EXPECT_EQ (inside, 0u);
		stones = stones == 0 ? r.report.stones : stones;
		EXPECT_EQ (r.report.stones, stones);
	}
	EXPECT_GT (stones, 10000u);
}

// Murs courbes qui se coupent : aucune pierre visible ne manque, aucune n'avance dans le vide d'une abside ou de l'arc d'une absidiole.
TEST (TEST_cgarchi_romanesque_stone_relief, holds_where_three_apses_meet)
{
	for (const auto &[finish, pointed, belfry, diameter] : {std::tuple {"oui", "0.5", "aucun", "2.4"}, {"non", "0.5", "aucun", "2.4"}, {"oui", "0.71", "tour", "2.4"}, {"oui", "0.5", "aucun", "1.86"}})
	{
		SCOPED_TRACE (std::string ("finitions ") + finish + ", brisure " + pointed + ", clocher " + belfry + ", absidioles de " + diameter);
		const double radius = std::stod (diameter) / 2.0;
		std::size_t round[2] = {0, 0};
		for (const char *chapels : {"non", "oui"})
		{
			Relief r;
			sg::Derive (sg::Instantiate (sg::RomanesqueVaultedGrammar (), {{"absidioles", chapels}, {"absidiole", diameter}, {"clocher", belfry}, {"brisureFenetres", pointed}, {"travees", "2"}, {"segments", "64"}, {"corniche", finish},
			                                                               {"encadrements", finish}, {"vitrages", finish}, {"vantaux", finish == std::string ("oui") ? "ouverts" : "non"}}), r.before);
			r.report = sg::AddStoneRelief (r.before, {}, r.after);
			ExpectSound (r, 0.0041);
			const Cover cover = CoverOf (r);
			EXPECT_GT (cover.round, 300u);
			EXPECT_EQ (cover.bare, 0u) << cover.first;
			round[chapels == std::string ("oui") ? 1 : 0] = cover.round;
			std::size_t inVoid = 0;
			for (const Laid &s : StonesOf (r))
				for (const V3 &p : s.points)
				{
					inVoid += p[0] > 5.62 && p[2] < 8.4 && std::hypot (p[0] - 5.6, p[1]) < 2.29 ? 1 : 0;
					if (chapels == std::string ("oui"))
						inVoid += p[2] < 6.6 && ((p[0] > 5.62 && std::hypot (p[0] - 5.6, std::fabs (p[1]) - 5.05) < radius - 0.01) || (p[0] > 4.5 && p[0] < 5.7 && std::fabs (std::fabs (p[1]) - 5.05) < radius - 0.26)) ? 1 : 0;
				}
			EXPECT_EQ (inVoid, 0u);
		}
		EXPECT_GT (round[1], round[0] + 200);
	}
}

TEST (TEST_cgarchi_romanesque_stone_relief, holds_on_the_vaulted_church_with_a_tower)
{
	for (const char *spire : {"cone", "pavillon"})
	{
		SCOPED_TRACE (spire);
		Relief r;
		sg::Derive (sg::Instantiate (sg::RomanesqueVaultedGrammar (), {{"clocher", "tour"}, {"fleche", spire}, {"travees", "2"}, {"segments", "64"}}), r.before);
		r.report = sg::AddStoneRelief (r.before, {}, r.after);
		ExpectSound (r, 0.0041);
		EXPECT_GT (r.report.stones, 10000u);
	}
}

// Les pierres et les tuiles : les secondes d'abord, sans que les premieres les retouchent.
TEST (TEST_cgarchi_romanesque_stone_relief, tiles_and_stones_add_up)
{
	const sg::MeshSink church = Derived ({});
	sg::MeshSink tiled, both, again, alone;
	const sg::TileReliefReport tiles = sg::AddTileRelief (church, {}, tiled);
	const sg::StoneReliefReport stones = sg::AddStoneRelief (tiled, {}, both);
	sg::AddStoneRelief (tiled, {}, again);
	EXPECT_EQ (both.Vertices (), again.Vertices ());
	EXPECT_EQ (both.Faces (), again.Faces ());
	EXPECT_EQ (both.FaceCount (), church.FaceCount () + tiles.triangles + stones.triangles);
	EXPECT_EQ (both.Parts ().size (), tiled.Parts ().size () + stones.panels);
	std::size_t shells = 0;
	for (std::size_t i = 0; i < tiled.Parts ().size (); ++i)
		if (tiled.Parts ()[i].terminal == sg::kTileReliefPiece)
		{
			++shells;
			ASSERT_EQ (PieceAt (tiled, i).v, PieceAt (both, i).v);
		}
	EXPECT_EQ (shells, tiles.shells);
	// Poids d'une eglise au 1/100.
	const sg::StoneReliefReport report = sg::AddStoneRelief (church, {}, alone);
	EXPECT_GT (report.triangles, 80000u);
	EXPECT_LT (report.triangles, 120000u);
}
