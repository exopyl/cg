// Eglise romane a trois nefs voutees : grammaire romanesque-vaulted/v2
// (src/cgarchi/docs/romanesque_vaulted_implementation.md et romanesque_vaulted_finishes_belfry.md).
//
//   chaque piece fermee, sans triangle degenere aux abouts ; aucune face coplanaire superposee ; symetrie nord-sud ;
//   voutes : volume de la section exacte, appui sur les murs, distance au toit, bas-cotes et nef couverts ;
//   pieds des doubleaux et des arceaux portes, bases des colonnes sur leur socle ;
//   baies et portail degages ; limites des matieres cachees ;
//   finitions (corniches, encadrements, vantaux, vitrages) : pieces ajoutees apres les autres, sans les changer ; cotes,
//       tenue, place laissee aux baies, course des vantaux ; corbeilles des chapiteaux sans pli ;
//   clocher : pieces ajoutees ou retirees, cotes, baies et passage degages, pieces reliees au sol, cloches et beffroi ; ses
//       propres tirages ;
//   cotes mesurees, effet de chaque reglage ;
//   textures : image continue le long des voutes et des arcs, cle `deroule` de roman.prisme ;
//   refus nommes, un par contrainte, chacune necessaire ; limites exactes admises ; balayage : maillage
//       ferme, ou contrainte de la grammaire ;
//   catalogue et enveloppe.
//
// Chaque controle est aussi mene sur un edifice fautif, derive d'une grammaire alteree (Altered) : il doit le voir.

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <functional>
#include <iterator>
#include <limits>
#include <map>
#include <memory>
#include <random>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include <cgarchi/parameterized_romanesque_vaulted.h>
#include <cgarchi/romanesque_parametric_catalog.h>
#include <cgarchi/shape_grammar_core.h>
#include <cgarchi/shape_grammar_core_language.h>
#include <cgarchi/shape_grammar_roman.h>

#include "../src/cgmesh/material.h"
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/parametric_catalog.h"
#include "romanesque_matter_checks.h"
#include "romanesque_decor_checks.h"
#include "romanesque_fitting_measures.h"

namespace sg = cgarchi::shape_grammar;
namespace rc = romanesque_checks;
using cgarchi::romanesque::Matter;
using Vaulted = cgarchi::ParameterizedRomanesqueVaulted;
using rc::Facet;
using rc::Model;

namespace
{

using Tree = std::shared_ptr<const sg::GrammarTree>;
using Edits = std::vector<std::pair<std::string, std::string>>;

// Grammaire embarquee ou chaque texte `first`, qui y figure une fois, est remplace par `second`.
Tree Altered (const Edits &edits)
{
	std::string text (sg::RomanesqueVaultedGrammarText ());
	for (const auto &[from, to] : edits)
	{
		const std::size_t at = text.find (from);
		if (at == std::string::npos || text.find (from, at + 1) != std::string::npos)
		{
			ADD_FAILURE () << "texte absent ou multiple : " << from;
			continue;
		}
		text.replace (at, from.size (), to);
	}
	return sg::LoadRomanGrammar (text, "grammaire alteree");
}

// Ligne `require` de motif `motif`, saut de ligne compris.
std::string RequireLine (const std::string &motif)
{
	const std::string text (sg::RomanesqueVaultedGrammarText ());
	const std::size_t at = text.find (motif);
	if (at == std::string::npos)
	{
		ADD_FAILURE () << "aucune contrainte : " << motif;
		return "";
	}
	const std::size_t from = text.rfind ("\nrequire ", at) + 1;
	return text.substr (from, text.find ('\n', at) + 1 - from);
}

Tree Without (const std::string &motif)
{
	return Altered ({{RequireLine (motif), ""}});
}

Model ModelOf (const sg::GrammarParameters &params)
{
	return rc::ModelOf (sg::RomanesqueVaultedGrammar (), params);
}

std::vector<rc::Piece> Derive (const sg::GrammarParameters &params)
{
	return ModelOf (params).pieces;
}

// Reglages des finitions, dans l'ordre de leurs pieces.
constexpr std::array<const char *, 4> kFinishes = {"corniche", "encadrements", "vantaux", "vitrages"};

// Reglages de la tour, sans effet sans elle ; `cloches` ajoute ses pieces apres toutes les autres.
constexpr std::array<const char *, 6> kBelfry = {"clocher", "fleche", "baies", "baie", "largeurClocher", "cloches"};

template <std::size_t N>
bool IsOneOf (const std::array<const char *, N> &names, const std::string &name)
{
	return std::find (names.begin (), names.end (), name) != names.end ();
}

// `params` sans finitions, hors celles qu'il nomme : l'edifice nu, dont les pieces ont les rangs ci-dessous.
sg::GrammarParameters Bare (sg::GrammarParameters params)
{
	for (const char *finish : kFinishes)
		params.emplace (finish, "non");
	return params;
}

// Indices des pieces, ordre de la grammaire ; aux defauts, 23 pieces par ligne de piles depuis kFirstPile.
enum { kGround, kSouthNave, kNorthNave, kSouthAisle, kNorthAisle, kWest, kEast, kApse, kCrown, kBarrel, kSouthHalf, kNorthHalf, kFirstPile };

struct Box
{
	double lo[3] = {1e9, 1e9, 1e9}, hi[3] = {-1e9, -1e9, -1e9};
};

Box BoxWhere (const rc::Piece &p, const std::function<bool (const rc::V3 &)> &keep)
{
	Box b;
	for (const rc::V3 &v : p.v)
		for (int k = 0; k < 3 && keep (v); ++k)
		{
			b.lo[k] = std::min (b.lo[k], v[k]);
			b.hi[k] = std::max (b.hi[k], v[k]);
		}
	return b;
}

Box BoxOf (const rc::Piece &p)
{
	return BoxWhere (p, [] (const rc::V3 &) { return true; });
}

bool Near (double a, double b) { return std::fabs (a - b) < 1e-5; }

std::vector<rc::Piece> Of (const std::vector<rc::Piece> &pieces, const std::string &terminal)
{
	std::vector<rc::Piece> kept;
	std::copy_if (pieces.begin (), pieces.end (), std::back_inserter (kept), [&] (const rc::Piece &p) { return p.terminal == terminal; });
	return kept;
}

std::string Text (const sg::GrammarParameters &params)
{
	std::string text;
	for (const auto &[name, value] : params)
		text += name + "=" + value + " ";
	return text;
}

struct Refusal
{
	std::string category, subject, message;
};

Refusal RefusalOf (const std::function<void ()> &f)
{
	try
	{
		f ();
	}
	catch (const sg::GrammarError &e)
	{
		return {sg::CategoryId (e.Category ()), e.Subject (), e.what ()};
	}
	return {};
}

Refusal RefusalOf (const sg::GrammarParameters &params)
{
	return RefusalOf ([&] { Derive (params); });
}

// Reglages eloignes des defauts : sans saillies, plein cintre, tiers-point, nef etroite ou large, murs minces ou
// epais, deux ou douze travees, pentes extremes, voutes au plus pres du toit.
const std::vector<sg::GrammarParameters> kSettings = {
	{},
	{{"imposte", "0"}, {"saillie", "0"}, {"segments", "32"}, {"travees", "2"}},
	{{"brisure", "0.5"}, {"segments", "32"}, {"doubleau", "0.36"}},
	{{"imposte", "0.15"}, {"colonne", "0.55"}, {"travees", "3"}, {"segments", "32"}},
	{{"brisure", "1"}, {"pente", "0.8"}, {"segments", "40"}, {"travees", "3"}},
	{{"largeur", "3"}, {"abside", "2.6"}, {"fenetre", "0.4"}, {"portail", "1.2"}, {"epaisseur", "0.6"}, {"travees", "12"}, {"segments", "32"}},
	{{"largeur", "6.6"}, {"pente", "0.85"}, {"abside", "6"}, {"basCote", "2.6"}, {"fenetresAbside", "2"}, {"travees", "3"}},
	{{"epaisseur", "2"}, {"pile", "2"}, {"imposte", "0.3"}, {"saillie", "1.5"}, {"colonne", "0.6"}, {"travees", "3"}, {"segments", "32"}},
	{{"pente", "0.631"}, {"travees", "2"}},
	{{"pente", "1.2"}, {"hauteur", "11"}, {"doubleau", "0.1"}, {"fenetresAbside", "0"}, {"ressauts", "0"}, {"ebrasement", "1"}, {"travees", "3"}},
	{{"hauteur", "11.22"}, {"pente", "0.8"}, {"travees", "2"}, {"fenetresAbside", "1"}},
};

// Cotes de l'edifice, calculees des parametres.
struct Dims
{
	double vault = 0.3, bed = 0.5;   // epaisseur des voutes ; hauteur du lit de pose
	double xInt, yInt, yExt, yInner, yOuter, thickness, aisle, wall, slope, secant, spring, low, radius, centre;

	explicit Dims (const Model &m)
	{
		const auto v = [&] (const char *name) { return m.values.at (name); };
		thickness = v ("epaisseur");
		aisle = v ("basCote");
		xInt = v ("travee") * v ("travees") / 2.0;
		yInt = v ("largeur") / 2.0;
		yExt = yInt + thickness;
		yInner = yExt + aisle;
		yOuter = yInner + thickness;
		wall = v ("hauteur");
		slope = v ("pente");
		secant = std::sqrt (1.0 + slope * slope);
		spring = v ("naissance");
		low = spring - aisle;
		radius = v ("largeur") * v ("brisure");
		centre = radius - yInt;
	}

	double Rise (double r) const { return std::sqrt (r * r - centre * centre); }
	double Ridge () const { return wall + yOuter * slope; }

	// Aire sous le cercle de rayon r, de 0 a h.
	static double Under (double r, double h) { return (h * std::sqrt (r * r - h * h) + r * r * std::asin (h / r)) / 2.0; }

	// Sections exactes des voutes, arcs et non facettes.
	double BarrelArea () const
	{
		const double back = radius + vault, top = Rise (back), crown = Rise (radius);
		return 2.0 * (yInt * bed + thickness * bed / 2.0 + Under (back, top) - Under (back, bed) - centre * (top - bed) - (Under (radius, crown) - centre * crown));
	}
	double HalfBarrelArea () const { return Under (aisle + vault, aisle) - Under (aisle, aisle); }
};

// --- voutes ---

// Plus grands ecarts, en metres, entre une voute et ce qui la porte ou la borne.
struct Contacts
{
	double bed = 0.0;      // berceau sur le dessus des murs de nef
	double crown = 0.0;    // sommet des demi-berceaux au niveau de la naissance du berceau
	double sides = 0.0;    // demi-berceaux contre le mur de nef et le mur exterieur
	double ends = 0.0;     // les trois contre la facade et le mur est
	double bare = -1e9;    // hauteur d'un demi-berceau au-dessus du parement qui le porte

	std::string Text () const
	{
		return "lit " + std::to_string (bed) + ", sommet " + std::to_string (crown) + ", cotes " + std::to_string (sides) + ", bouts " + std::to_string (ends) + ", au-dela du mur " + std::to_string (bare);
	}
	bool Hold () const { return std::max ({bed, crown, sides, ends, bare}) < 1e-5; }
};

Contacts ContactsOf (const Model &m)
{
	Contacts c;
	const auto widen = [] (double &worst, double a, double b) { worst = std::max (worst, std::fabs (a - b)); };
	const Box west = BoxOf (m.pieces[kWest]), east = BoxOf (m.pieces[kEast]);
	for (const int vault : {kBarrel, kSouthHalf, kNorthHalf})
	{
		const Box b = BoxOf (m.pieces[vault]);
		widen (c.ends, b.lo[0], west.hi[0]);
		widen (c.ends, b.hi[0], east.lo[0]);
	}
	for (const double side : {-1.0, 1.0})
	{
		// Distances a l'axe, comptees de ce cote.
		const auto reach = [side] (const rc::Piece &p) {
			std::array<double, 2> r = {1e9, -1e9};
			for (const rc::V3 &v : p.v)
				r = {std::min (r[0], side * v[1]), std::max (r[1], side * v[1])};
			return r;
		};
		const auto heights = [side] (const rc::Piece &p, double y) {
			const Box b = BoxWhere (p, [&] (const rc::V3 &v) { return Near (side * v[1], y); });
			return std::array<double, 2> {b.lo[2], b.hi[2]};
		};
		const rc::Piece &wall = m.pieces[side < 0 ? kSouthNave : kNorthNave], &outer = m.pieces[side < 0 ? kSouthAisle : kNorthAisle], &half = m.pieces[side < 0 ? kSouthHalf : kNorthHalf],
		                &barrel = m.pieces[kBarrel];
		const std::array<double, 2> w = reach (wall), h = reach (half);
		widen (c.bed, reach (barrel)[1], w[1]);
		widen (c.bed, heights (barrel, w[1])[0], heights (wall, w[1])[1]);
		widen (c.bed, heights (barrel, w[0])[0], heights (wall, w[0])[1]);
		widen (c.crown, heights (half, h[0])[0], heights (wall, w[0])[1]);
		widen (c.sides, h[0], w[1]);
		widen (c.sides, h[1], reach (outer)[0]);
		c.bare = std::max ({c.bare, heights (half, h[0])[1] - heights (wall, w[1])[1], heights (half, h[1])[1] - heights (outer, reach (outer)[0])[1]});
	}
	return c;
}

// Moindre distance verticale du dos des voutes au dessous du toit : berceau, puis demi-berceaux et lit de pose.
struct RoofGaps
{
	double nave = 1e9, aisles = 1e9;
};

RoofGaps RoofGapsOf (const Model &m)
{
	const rc::Piece *roof = nullptr;
	for (std::size_t i = 0; i < m.pieces.size (); ++i)
		if (m.pieces[i].terminal == "roman.prisme" && m.matters[i].front () == Matter::Tile)
			roof = &m.pieces[i];
	const double reach = BoxOf (*roof).hi[1];
	const double ridge = BoxWhere (*roof, [] (const rc::V3 &v) { return Near (v[1], 0.0); }).lo[2];
	const double eaves = BoxWhere (*roof, [&] (const rc::V3 &v) { return Near (v[1], reach); }).lo[2];
	const auto gap = [&] (const rc::V3 &v) { return ridge - (ridge - eaves) * std::fabs (v[1]) / reach - v[2]; };
	RoofGaps gaps;
	const double foot = BoxOf (m.pieces[kBarrel]).hi[1];
	for (const rc::V3 &v : m.pieces[kBarrel].v)
	{
		double &least = Near (std::fabs (v[1]), foot) ? gaps.aisles : gaps.nave;
		least = std::min (least, gap (v));
	}
	for (const int half : {kSouthHalf, kNorthHalf})
		for (const rc::V3 &v : m.pieces[half].v)
			gaps.aisles = std::min (gaps.aisles, gap (v));
	return gaps;
}

// Points a 5 mm sous le pied des doubleaux et des arceaux, bords compris a 5 mm pres ; `bad` : hors de toute piece.
rc::Tally BareFeet (const Model &m)
{
	const rc::UpRay ray (m.facets);
	rc::Tally tally;
	for (std::size_t i = 0; i < m.pieces.size (); ++i)
	{
		if (m.pieces[i].terminal != "roman.prisme" || m.matters[i].front () != Matter::CutStone)
			continue;
		const double foot = BoxOf (m.pieces[i]).lo[2];
		for (const double side : {-1.0, 1.0})
		{
			const Box b = BoxWhere (m.pieces[i], [&] (const rc::V3 &v) { return Near (v[2], foot) && side * v[1] > 0.0; });
			if (b.lo[0] > b.hi[0])
				continue;   // un arceau n'a qu'un pied
			for (int u = 0; u <= 10; ++u)
				for (int w = 0; w <= 10; ++w)
				{
					const double x = b.lo[0] + 0.005 + (b.hi[0] - b.lo[0] - 0.01) * u / 10.0, y = b.lo[1] + 0.005 + (b.hi[1] - b.lo[1] - 0.01) * w / 10.0;
					++tally.tested;
					tally.bad += ray.From ({x + 7.3e-6, y + 4.1e-6, foot - 0.005}).winding > 0 ? 0 : 1;
				}
		}
	}
	return tally;
}

// Plus grand debord d'une base de colonne hors du socle qui la precede ; -1e9 si aucune colonne.
double BaseOverhang (const std::vector<rc::Piece> &pieces)
{
	double worst = -1e9;
	for (std::size_t i = 1; i + 1 < pieces.size (); ++i)
		if (pieces[i - 1].terminal == "roman.boite" && pieces[i].terminal == "roman.tournee" && pieces[i + 1].terminal == "roman.tournee")
			for (int k = 0; k < 2; ++k)
			{
				const Box plinth = BoxOf (pieces[i - 1]), base = BoxOf (pieces[i]);
				worst = std::max ({worst, plinth.lo[k] - base.lo[k], base.hi[k] - plinth.hi[k]});
			}
	return worst;
}

// Rayons verticaux depuis z = 1, dans la nef et les bas-cotes, hors des pieces : la premiere face rencontree est un
// enduit ou une pierre ; `bad` : une tuile, un moellon ou le ciel.
rc::Tally BareCeilings (const Model &m)
{
	const Dims d (m);
	const rc::UpRay ray (m.facets);
	constexpr double kStep = 0.5;
	const long columns = static_cast<long> (std::ceil (2.0 * d.xInt / kStep));
	std::vector<std::vector<const Facet *>> at (static_cast<std::size_t> (columns));
	for (const Facet &f : m.facets)
	{
		if (std::fabs (f.n[2]) < 1e-9)
			continue;
		const double lo = std::min ({f.p[0][0], f.p[1][0], f.p[2][0]}), hi = std::max ({f.p[0][0], f.p[1][0], f.p[2][0]});
		for (long c = std::max (0L, static_cast<long> (std::floor ((lo + d.xInt) / kStep))); c <= std::min (columns - 1, static_cast<long> (std::floor ((hi + d.xInt) / kStep))); ++c)
			at[static_cast<std::size_t> (c)].push_back (&f);
	}
	rc::Tally tally;
	for (long c = 0; c < columns; ++c)
		for (const double part : {0.31, 0.77})
			for (double y = -d.yInner + 0.0531; y < d.yInner; y += 0.0973)
			{
				const rc::V3 q = {-d.xInt + (c + part) * kStep + 7.3e-6, y, 1.0};
				if (q[0] > d.xInt - 1e-3 || ray.From (q).winding != 0)
					continue;
				++tally.tested;
				const Facet *first = nullptr;
				double nearest = 1e9;
				for (const Facet *f : at[static_cast<std::size_t> (c)])
				{
					const double sign = f->n[2] > 0.0 ? 1.0 : -1.0;
					bool in = true;
					for (int k = 0; k < 3 && in; ++k)
					{
						const rc::V3 &a = f->p[k], &b = f->p[(k + 1) % 3];
						in = sign * ((b[0] - a[0]) * (q[1] - a[1]) - (b[1] - a[1]) * (q[0] - a[0])) >= 0.0;
					}
					const double up = rc::Dot (f->n, rc::Sub (f->p[0], q)) / f->n[2];
					if (in && up > 0.0 && up < nearest)
					{
						nearest = up;
						first = f;
					}
				}
				tally.bad += first && (first->matter == Matter::Plaster || first->matter == Matter::CutStone) ? 0 : 1;
			}
	return tally;
}

// Sommets sans symetrique par rapport au plan y = 0, a 10 micrometres pres.
std::size_t Unmirrored (const std::vector<rc::Piece> &pieces)
{
	std::vector<rc::V3> v;
	for (const rc::Piece &p : pieces)
		v.insert (v.end (), p.v.begin (), p.v.end ());
	std::sort (v.begin (), v.end ());
	return static_cast<std::size_t> (std::count_if (v.begin (), v.end (), [&] (const rc::V3 &p) {
		for (auto it = std::lower_bound (v.begin (), v.end (), rc::V3 {p[0] - 1e-5, -1e9, -1e9}); it != v.end () && (*it)[0] <= p[0] + 1e-5; ++it)
			if (std::fabs ((*it)[1] + p[1]) < 1e-5 && std::fabs ((*it)[2] - p[2]) < 1e-5)
				return false;
		return true;
	}));
}

} // namespace

// --- geometrie ---

TEST (TEST_cgarchi_romanesque_vaulted, every_piece_is_closed)
{
	// Sol, 6 murs, abside, couronnement, 3 voutes ; 23 par ligne de piles ; 16 contreforts de deux pieces ; toit ; 36 faitieres.
	EXPECT_EQ (Derive (Bare ({})).size (), 12u + 4 * 23 + 2 * 16 + 1 + 36);
	EXPECT_EQ (Derive (Bare ({{"imposte", "0"}})).size (), 173u - 8);
	EXPECT_EQ (Derive (Bare ({{"saillie", "0"}})).size (), 173u - 32);
	EXPECT_EQ (Derive ({}).size (), 843u);
	for (const sg::GrammarParameters &params : kSettings)
	{
		const std::vector<rc::Piece> pieces = Derive (params);
		for (std::size_t i = 0; i < pieces.size (); ++i)
			EXPECT_EQ (rc::Defect (pieces[i]), "") << i << " " << pieces[i].terminal << " " << Text (params);
	}
	// Sections dont des sommets non voisins sont alignes, a l'arrondi pres.
	for (const sg::GrammarParameters &params : std::vector<sg::GrammarParameters> {
	         {{"basCote", "2.80"}, {"epaisseur", "1.15"}, {"arcade", "7"}, {"saillie", "0.5"}, {"ressauts", "0"}, {"segments", "32"}, {"travees", "2"}},
	         {{"basCote", "2.42"}, {"travees", "2"}},
	         {{"basCote", "2.55"}, {"segments", "256"}, {"travees", "2"}},
	         {{"largeur", "6.16"}, {"segments", "32"}, {"travees", "2"}}})
		for (const rc::Piece &piece : Derive (params))
			EXPECT_EQ (rc::Defect (piece), "") << piece.terminal << " " << Text (params);
	for (const int piece : std::initializer_list<int> {kBarrel, kSouthHalf, kFirstPile + 10})
	{
		rc::Piece open = Derive ({})[static_cast<std::size_t> (piece)];
		open.f.pop_back ();
		EXPECT_NE (rc::Defect (open), "") << piece;
	}
}

TEST (TEST_cgarchi_romanesque_vaulted, no_two_pieces_show_overlapping_coplanar_faces)
{
	for (const sg::GrammarParameters &params : kSettings)
		EXPECT_LT (rc::CoplanarOverlap (Derive (params)), 1e-3) << Text (params);
	// Un dosseret aussi large que l'arceau : leurs flancs se confondent.
	EXPECT_GT (rc::CoplanarOverlap (rc::ModelOf (Altered ({{"let demiDosseret = 0.25", "let demiDosseret = 0.3"}}), {}).pieces), 0.1);
}

// A 256 segments : la voute est mince, et l'intrados a facettes d'un quart de cercle y prend deja 1 % a 96.
TEST (TEST_cgarchi_romanesque_vaulted, the_vaults_have_the_volume_of_their_exact_section)
{
	for (sg::GrammarParameters params : kSettings)
	{
		params["segments"] = "256";
		const Model m = ModelOf (params);
		const Dims d (m);
		const double length = 2.0 * d.xInt, barrel = d.BarrelArea () * length, half = d.HalfBarrelArea () * length;
		EXPECT_NEAR (rc::Volume (m.pieces[kBarrel]) / barrel, 1.0, 0.01) << Text (params);
		EXPECT_NEAR (rc::Volume (m.pieces[kSouthHalf]) / half, 1.0, 0.01) << Text (params);
		EXPECT_NEAR (rc::Volume (m.pieces[kNorthHalf]) / half, 1.0, 0.01) << Text (params);
	}
	const Model thick = rc::ModelOf (Altered ({{"let epVoute = 0.3 ", "let epVoute = 0.32 "}}), {{"segments", "256"}});
	const Dims d (thick);
	EXPECT_GT (rc::Volume (thick.pieces[kBarrel]) / (d.BarrelArea () * 2.0 * d.xInt), 1.02);
	EXPECT_GT (rc::Volume (thick.pieces[kSouthHalf]) / (d.HalfBarrelArea () * 2.0 * d.xInt), 1.02);
}

TEST (TEST_cgarchi_romanesque_vaulted, the_vaults_rest_on_the_walls)
{
	for (const sg::GrammarParameters &params : kSettings)
	{
		const Contacts c = ContactsOf (ModelOf (params));
		EXPECT_TRUE (c.Hold ()) << c.Text () << " " << Text (params);
	}
	// Berceau, puis demi-berceaux, montes de 5 mm ; demi-berceaux ecartes des murs.
	EXPECT_NEAR (ContactsOf (rc::ModelOf (Altered ({{"let zArc(r, t) = naissance + r * sn(t)", "let zArc(r, t) = naissance + 0.005 + r * sn(t)"}}), {})).bed, 0.005, 1e-5);
	EXPECT_NEAR (ContactsOf (rc::ModelOf (Altered ({{"let naissanceBas = naissance - basCote", "let naissanceBas = naissance - basCote + 0.005"}}), {})).crown, 0.005, 1e-5);
	EXPECT_NEAR (ContactsOf (rc::ModelOf (Altered ({{"c * (yExt + basCote * cs(k / n))", "c * (yExt + 0.005 + basCote * cs(k / n))"}}), {})).sides, 0.005, 1e-5);
}

// Le pied d'un doubleau ou d'un arceau repose en entier sur le chapiteau et le mur.
TEST (TEST_cgarchi_romanesque_vaulted, the_feet_of_the_ribs_rest_on_stone)
{
	for (const sg::GrammarParameters &params : kSettings)
	{
		const Model m = ModelOf (params);
		const rc::Tally feet = BareFeet (m);
		EXPECT_EQ (feet.tested, 4 * 121 * static_cast<std::size_t> (m.values.at ("travees") - 1.0)) << Text (params);
		EXPECT_EQ (feet.bad, 0u) << Text (params);
	}
	EXPECT_GT (BareFeet (rc::ModelOf (Without ("doubleaux plus saillants que leurs chapiteaux"), {{"doubleau", "0.4"}, {"travees", "2"}})).bad, 20u);
}

TEST (TEST_cgarchi_romanesque_vaulted, the_columns_stand_on_their_plinths)
{
	for (const char *diameter : {"0.2", "0.5", "0.54", "0.6"})
	{
		const double overhang = BaseOverhang (Derive ({{"colonne", diameter}, {"travees", "2"}}));
		EXPECT_GT (overhang, -1.0) << diameter;
		EXPECT_LT (overhang, -0.015) << diameter;
	}
	EXPECT_GT (BaseOverhang (rc::ModelOf (Altered ({{"let demiSocle = max(demiChapiteau, rFut + 0.11)", "let demiSocle = demiChapiteau"}}), {{"colonne", "0.6"}, {"travees", "2"}}).pieces), 0.02);
}

// Mesuree sur les sommets, la distance au toit est celle des contraintes V6 et V7, a la fleche d'une facette pres.
TEST (TEST_cgarchi_romanesque_vaulted, the_vaults_stay_under_the_roof)
{
	for (const sg::GrammarParameters &params : kSettings)
	{
		SCOPED_TRACE (Text (params));
		const Model m = ModelOf (params);
		const Dims d (m);
		const RoofGaps gaps = RoofGapsOf (m);
		const double back = d.radius + d.vault, low = d.aisle + d.vault, facets = 2.0 * std::max (4.0, std::floor (m.values.at ("segments") / 16.0 + 0.5));
		const bool leaning = back * d.slope / d.secant > d.centre;
		const double nave = leaning ? d.Ridge () + d.slope * d.centre - d.spring - back * d.secant : d.Ridge () - d.spring - d.Rise (back);
		const double wall = d.Ridge () - d.slope * d.yExt, bed = wall - d.spring - d.bed, aisles = std::min (bed, wall - d.low - low * d.secant);
		// Une facette couvre au plus 2 / n radian : angle a, a pas egaux de tan (a / 2).
		const auto sagitta = [&] (double r) { return r * d.secant * (1.0 - std::cos (1.0 / facets)); };
		EXPECT_GT (gaps.nave, nave - 1e-5);
		EXPECT_LT (gaps.nave, nave + (leaning ? sagitta (back) : 0.0) + 1e-5);
		EXPECT_GT (gaps.aisles, aisles - 1e-5);
		if (low * d.slope / d.secant < d.aisle)   // tangente au toit dans le bas-cote
			EXPECT_LT (gaps.aisles, aisles + sagitta (low) + 1e-5);
		EXPECT_GT (std::min (gaps.nave, gaps.aisles), 0.1 - 1e-5);
	}
	// Sans V6, le toit coupe le berceau ; sans V7, les demi-berceaux.
	EXPECT_LT (RoofGapsOf (rc::ModelOf (Without ("berceau de la nef pris dans le toit"), {{"pente", "0.6"}})).nave, -0.05);
	const sg::GrammarParameters wide = {{"largeur", "3.9"}, {"basCote", "5.7"}, {"hauteur", "13"}, {"pente", "0.68"}, {"naissance", "16.7"}, {"brisure", "0.5"}, {"abside", "3"}, {"portail", "1.2"}, {"fenetresAbside", "0"}};
	EXPECT_LT (RoofGapsOf (rc::ModelOf (Without ("demi-berceaux pris dans le toit"), wide)).aisles, -0.5);
}

TEST (TEST_cgarchi_romanesque_vaulted, the_nave_and_the_aisles_are_vaulted_everywhere)
{
	for (const sg::GrammarParameters &params : kSettings)
	{
		const rc::Tally ceilings = BareCeilings (ModelOf (Bare (params)));
		EXPECT_GT (ceilings.tested, 1000u) << Text (params);
		EXPECT_EQ (ceilings.bad, 0u) << Text (params);
	}
	EXPECT_GT (BareCeilings (rc::ModelOf (Altered ({{"    DemiBerceau(-1)\n", ""}}), Bare ({}))).bad, 1000u);
}

TEST (TEST_cgarchi_romanesque_vaulted, every_bay_and_the_portal_are_open)
{
	for (const sg::GrammarParameters &params : kSettings)
	{
		SCOPED_TRACE (Text (params));
		const Model m = ModelOf (params);
		const rc::ClearBays clear = rc::LookThroughBays (m);
		EXPECT_EQ (clear.bays, 2 * static_cast<std::size_t> (m.values.at ("travees")) + 5 + static_cast<std::size_t> (m.values.at ("fenetresAbside")));
		EXPECT_GT (clear.rays, 1000u);
		EXPECT_GT (clear.portalRays, 1000u);
		EXPECT_EQ (clear.stopped, 0u);
		EXPECT_EQ (clear.portalStopped, 0u);
		EXPECT_EQ (clear.wayStopped, 0u);
		EXPECT_EQ (clear.glassLeaks, 0u);
	}
	// Sans V26, un contrefort de facade ferme une part de la fenetre de bout.
	const sg::GrammarParameters narrow = {{"epaisseur", "0.6"}, {"basCote", "1.6"}, {"fenetre", "1.4"}, {"ebrasement", "1"}, {"elancement", "1.5"}, {"abside", "4"}, {"fenetresAbside", "0"}, {"hauteur", "13"}};
	EXPECT_GT (rc::LookThroughBays (rc::ModelOf (Without ("fenetre de bout prise entre les contreforts de facade"), narrow)).stopped, 0u);
}

// Arcades de la nef, un passage par travee et une pile entre deux.
TEST (TEST_cgarchi_romanesque_vaulted, one_arcade_per_bay)
{
	for (const int bays : {2, 5})
	{
		const Model m = ModelOf ({{"travees", std::to_string (bays)}});
		const rc::UpRay ray (m.facets);
		for (const double side : {-1.0, 1.0})
			for (int k = 0; k < bays; ++k)
			{
				const double axis = 4.6 * (k + 0.5 - bays / 2.0);
				const Box arcade = BoxWhere (m.pieces[side < 0 ? kSouthNave : kNorthNave], [&] (const rc::V3 &v) { return Near (v[1], side * 3.5) && std::fabs (v[0] - axis) < 2.0 && v[2] > -0.09 && v[2] < 12.0; });
				EXPECT_NEAR (arcade.lo[0], axis - 1.75, 1e-5);
				EXPECT_NEAR (arcade.hi[0], axis + 1.75, 1e-5);
				EXPECT_NEAR (arcade.lo[2], -0.05, 1e-5);
				EXPECT_NEAR (arcade.hi[2], 11.35, 1e-5);
				EXPECT_EQ (ray.From ({axis + 0.013, side * 3.0 + 0.007, 0.01}).winding, 0) << "arcade fermee, travee " << k;
				if (k > 0)
					EXPECT_GT (ray.From ({axis - 2.3 + 0.013, side * 3.0 + 0.007, 0.01}).winding, 0) << "pile absente, travee " << k;
			}
	}
}

TEST (TEST_cgarchi_romanesque_vaulted, the_church_is_symmetric_north_to_south)
{
	for (const sg::GrammarParameters &params : kSettings)
		EXPECT_EQ (Unmirrored (Derive (params)), 0u) << Text (params);
	std::vector<rc::Piece> moved = Derive ({});
	for (rc::V3 &v : moved[kNorthHalf].v)
		v[1] += 0.001;
	EXPECT_GT (Unmirrored (moved), 50u);

	Model m = ModelOf ({{"segments", "32"}, {"travees", "2"}});
	const rc::Tally mirror = rc::UnmirroredMatters (m, 3e-3);
	EXPECT_GT (mirror.tested, 2000u);
	EXPECT_EQ (mirror.bad, 0u);
	for (Facet &f : m.facets)
		if (f.terminal == "roman.mur" && f.n[1] < -0.999 && std::fabs (f.p[0][1] + 3.5) < 1e-4)
			f.matter = Matter::Rubble;
	EXPECT_GT (rc::UnmirroredMatters (m, 3e-3).bad, 10u);
}

// Dans un meme plan, enduit et moellon ne se rencontrent que sous une autre piece.
TEST (TEST_cgarchi_romanesque_vaulted, plaster_meets_rubble_in_a_plane_only_where_it_is_hidden)
{
	for (const sg::GrammarParameters &params : kSettings)
	{
		const rc::Tally seams = rc::VisibleSeams (ModelOf (Bare (params)));
		EXPECT_GT (seams.tested, 150u) << Text (params);
		EXPECT_EQ (seams.bad, 0u) << "sur " << seams.tested << " points ; " << Text (params);
	}
	EXPECT_GT (rc::VisibleSeams (rc::ModelOf (Altered ({{"else naissance + epVoute / 2 m", "else naissance - 0.3 m"}}), Bare ({}))).bad, 100u);
}

// Cotes par defaut, lues sur les sommets (romanesque_vaulted_implementation.md, par. 2).
TEST (TEST_cgarchi_romanesque_vaulted, the_default_dimensions_are_measured_on_the_mesh)
{
	const std::vector<rc::Piece> p = Derive ({});
	Box all;
	for (const rc::Piece &piece : p)
		for (int k = 0; k < 3; ++k)
		{
			all.lo[k] = std::min (all.lo[k], BoxOf (piece).lo[k]);
			all.hi[k] = std::max (all.hi[k], BoxOf (piece).hi[k]);
		}
	const double lo[3] = {-13.3, -8.4, -0.2}, hi[3] = {16.6, 8.4, 17.532};
	for (int k = 0; k < 3; ++k)
	{
		EXPECT_NEAR (all.lo[k], lo[k], 1e-3);
		EXPECT_NEAR (all.hi[k], hi[k], 1e-3);
	}
	const auto low = [] (const rc::Piece &piece, double y) { return BoxWhere (piece, [&] (const rc::V3 &v) { return Near (v[1], y); }).lo[2]; };
	EXPECT_NEAR (low (p[kBarrel], 0.0), 12.6 + std::sqrt (3.55 * 3.55 - 1.05 * 1.05), 1e-5);   // clef
	EXPECT_NEAR (low (p[kBarrel], 2.5), 12.6, 1e-5);
	EXPECT_NEAR (low (p[kBarrel], 3.5), 13.1, 1e-5);
	EXPECT_NEAR (low (p[kNorthHalf], 3.5), 12.6, 1e-5);
	EXPECT_NEAR (low (p[kNorthHalf], 6.6), 9.5, 1e-5);
	EXPECT_NEAR (BoxOf (p[kSouthAisle]).lo[1], -7.6, 1e-5);
	EXPECT_NEAR (BoxOf (p[kWest]).hi[2], 17.272, 1e-5);
	EXPECT_NEAR (BoxOf (p[kApse]).hi[2], 8.4, 1e-5);
}

// Chaque parametre de la grammaire, deplace seul, change une cote ou un compte.
TEST (TEST_cgarchi_romanesque_vaulted, each_parameter_has_a_measured_effect)
{
	using Pieces = std::vector<rc::Piece>;
	const auto lo = [] (const rc::Piece &p, int k) { return BoxOf (p).lo[k]; };
	const auto hi = [] (const rc::Piece &p, int k) { return BoxOf (p).hi[k]; };
	const auto count = [] (const char *terminal) { return [terminal] (const Pieces &p) { return static_cast<double> (Of (p, terminal).size ()); }; };
	const auto width = [&] (const rc::Piece &p) { return hi (p, 0) - lo (p, 0); };
	// Contour d'une fenetre du mur sud, premiere travee, sur le parement `y`.
	const auto bay = [] (const Pieces &p, double y) { return BoxWhere (p[kSouthAisle], [=] (const rc::V3 &v) { return Near (v[1], y) && v[0] > -11.3 && v[0] < -7.0 && v[2] > 1.0 && v[2] < 9.5; }); };
	const auto front = [] (const Pieces &p, double z0, double z1) { return BoxWhere (p[kWest], [=] (const rc::V3 &v) { return Near (v[0], -12.5) && std::fabs (v[1]) < 2.0 && v[2] > z0 && v[2] < z1; }); };
	const auto keyOf = [] (double span, double pointed) {
		const double r = span * pointed + 0.3, c = span * pointed - span / 2.0;
		return 12.6 + std::sqrt (r * r - c * c);
	};
	struct Effect
	{
		std::string name, value;
		std::function<double (const Pieces &)> measure;
		double before, after;
	};
	const std::vector<Effect> effects = {
		{"largeur", "5.2", [&] (const Pieces &p) { return lo (p[kNorthNave], 1); }, 2.5, 2.6},
		{"basCote", "3", [&] (const Pieces &p) { return lo (p[kNorthAisle], 1); }, 6.6, 6.5},
		{"travee", "4.5", [&] (const Pieces &p) { return hi (p[kSouthNave], 0); }, 11.5, 11.25},
		{"travees", "4", [&] (const Pieces &p) { return hi (p[kSouthNave], 0); }, 11.5, 9.2},
		{"pile", "1.2", [&] (const Pieces &p) { return width (p[kFirstPile]); }, 1.26, 1.36},
		{"epaisseur", "1.1", [&] (const Pieces &p) { return hi (p[kNorthNave], 1); }, 3.5, 3.6},
		{"hauteur", "12", [&] (const Pieces &p) { return hi (p[kEast], 2); }, 17.272, 17.472},
		{"pente", "0.75", [&] (const Pieces &p) { return hi (p[kEast], 2); }, 17.272, 17.5},
		{"naissance", "12.5", [&] (const Pieces &p) { return hi (p[kSouthNave], 2); }, 13.1, 13.0},
		{"brisure", "0.75", [&] (const Pieces &p) { return hi (p[kBarrel], 2); }, keyOf (5.0, 0.71), keyOf (5.0, 0.75)},
		{"brisure", "0.5", [&] (const Pieces &p) { return hi (p[kBarrel], 2); }, keyOf (5.0, 0.71), 12.6 + 2.8},
		{"arcade", "9.5", [&] (const Pieces &p) { return hi (p[kFirstPile], 2); }, 9.6, 9.5},
		{"imposte", "0.1", [&] (const Pieces &p) { return width (p[kFirstPile]); }, 1.26, 1.3},
		{"imposte", "0", count ("roman.boite"), 8 + 4 * 6 + 16, 4 * 6 + 16},
		{"colonne", "0.4", [&] (const Pieces &p) { return width (Of (p, "roman.tournee")[1]); }, 0.5, 0.4},
		{"doubleau", "0.3", [&] (const Pieces &p) { const rc::Piece rib = Of (p, "roman.prisme")[3]; const double z = lo (rib, 2); return BoxWhere (rib, [&] (const rc::V3 &v) { return Near (v[2], z) && v[1] > 0.0; }).lo[1]; }, 2.25, 2.2},
		{"abside", "4.4", [&] (const Pieces &p) { return hi (p[kApse], 1); }, 3.3, 3.2},
		{"hauteurAbside", "8", [&] (const Pieces &p) { return hi (p[kApse], 2); }, 8.4, 8.0},
		{"fenetresAbside", "0", [&] (const Pieces &p) { return BoxWhere (p[kApse], [] (const rc::V3 &v) { return v[2] > 0.1 && v[2] < 8.3; }).hi[2] > 0 ? 1.0 : 0.0; }, 1, 0},
		{"fenetre", "0.7", [&] (const Pieces &p) { const Box b = bay (p, -7.6); return b.hi[0] - b.lo[0]; }, 0.8, 0.7},
		{"elancement", "2.5", [&] (const Pieces &p) { return bay (p, -7.6).hi[2]; }, 8.0, 7.6},
		{"ebrasement", "1.5", [&] (const Pieces &p) { const Box b = bay (p, -6.6); return b.hi[0] - b.lo[0]; }, 1.36, 1.2},
		{"appui", "5", [&] (const Pieces &p) { return bay (p, -7.6).lo[2]; }, 5.6, 5.0},
		{"appuiFacade", "8.2", [&] (const Pieces &p) { return front (p, 6.0, 12.0).lo[2]; }, 8.4, 8.2},
		{"portail", "1.8", [&] (const Pieces &p) { return front (p, 0.1, 6.0).hi[2]; }, 4.44, 4.04},
		{"ressauts", "1", [&] (const Pieces &p) { return front (p, 0.1, 6.0).hi[1]; }, 1.44, 1.22},
		{"saillie", "0.5", [&] (const Pieces &p) { return lo (Of (p, "roman.boite").back (), 0); }, -13.1, -13.0},
		{"saillie", "0", count ("roman.moulure"), 16, 0},
		{"materiaux", "non", [&] (const Pieces &p) { const auto &v = p[kSouthNave].v; return static_cast<double> (std::count_if (v.begin (), v.end (), [] (const rc::V3 &q) { return Near (q[2], 12.75); })); }, 2, 0},
		{"segments", "160", [&] (const Pieces &p) { return static_cast<double> (p[kBarrel].v.size ()); }, 4 * (2 * 12 + 1) + 4, 4 * (2 * 20 + 1) + 4},
		{"corniche", "oui", count (rc::kRing), 0, 1},
		{"encadrements", "oui", count (rc::kJambStone), 0, 18 * 2 * 5},
		{"vantaux", "ouverts", count (rc::kPanel), 0, 46 - 4},   // et quatre yeux de pentures, tournes
		{"vitrages", "oui", count (rc::kPanel), 0, 18 * (1 + 4)},
		{"clocher", "tour", count ("roman.mur"), 6, 10},
	};
	// Ceux de la tour, mesures sur elle : son mur ouest est la piece 173 - 4, et finit a 0,25 m des clefs de ses baies.
	const std::size_t west = 173 - 4;
	const std::vector<Effect> towered = {
		{"fleche", "pavillon", count ("roman.pyramide"), 0, 1},
		{"baies", "1", count ("roman.tournee"), 32 + 5 + 4, 32 + 5 + 2},
		{"baie", "1", [&] (const Pieces &p) { return hi (p[west], 2); }, 17.822 + 2.7 * 1.4 + 0.25, 17.822 + 2.7 + 0.25},
		{"largeurClocher", "6", [&] (const Pieces &p) { return lo (p[west], 0); }, -19.5, -18.5},
		{"cloches", "non", count ("roman.bois"), 1 + 13 + 20 + 16 + 2, 0},
	};
	std::set<std::string> seen;
	for (const char *belfry : {"aucun", "tour"})
		for (const Effect &e : std::string (belfry) == "tour" ? towered : effects)
		{
			sg::GrammarParameters params = Bare ({{"clocher", belfry}});
			EXPECT_NEAR (e.measure (Derive (params)), e.before, 1e-5) << e.name << " avant";
			params[e.name] = e.value;
			EXPECT_NEAR (e.measure (Derive (params)), e.after, 1e-5) << e.name << " = " << e.value;
			seen.insert (e.name);
		}
	for (const auto &[name, value] : sg::Instantiate (sg::RomanesqueVaultedGrammar (), {}).parameters)
		EXPECT_EQ (seen.count (name), 1u) << "parametre sans effet mesure : " << name;
}

TEST (TEST_cgarchi_romanesque_vaulted, each_kind_of_face_has_the_matter_of_the_register)
{
	const Model m = ModelOf ({});
	const auto mattersOf = [&] (std::size_t piece) { return std::set<Matter> (m.matters[piece].begin (), m.matters[piece].end ()); };
	const std::set<Matter> stone {Matter::CutStone}, plaster {Matter::Plaster};
	EXPECT_EQ (mattersOf (kGround), std::set<Matter> {Matter::Paving});
	for (const std::size_t vault : {kBarrel, kSouthHalf, kNorthHalf})
		EXPECT_EQ (mattersOf (vault), plaster) << vault;
	// Colonnes, arcs et contreforts ; toit et faitieres ; corniches et encadrements ; vantaux ; vitrages.
	const std::size_t roof = kFirstPile + 4 * 23 + 32, decor = 173, doors = decor + 84 + 450, glazing = doors + 46;
	const std::set<Matter> tile {Matter::Tile}, timber {Matter::Timber}, iron {Matter::Iron}, glass {Matter::Glass};
	std::map<std::set<Matter>, std::size_t> fittings;
	for (std::size_t i = kFirstPile; i < m.pieces.size (); ++i)
		if (i < doors)
			EXPECT_EQ (mattersOf (i), i >= roof && i < decor ? tile : stone) << i;
		else
		{
			EXPECT_TRUE (i < glazing ? mattersOf (i) == timber || mattersOf (i) == iron : mattersOf (i) == glass || mattersOf (i) == iron) << i;
			++fittings[mattersOf (i)];
		}
	EXPECT_EQ (fittings, (std::map<std::set<Matter>, std::size_t> {{timber, 30}, {iron, 16 + 72}, {glass, 18}}));
}

// --- chapiteaux et finitions ---

// La corbeille se developpe : ses plis diminuent avec les facettes du cercle, et aucune arete n'y rentre.
TEST (TEST_cgarchi_romanesque_vaulted, the_bells_of_the_capitals_have_no_pleat)
{
	for (const auto &[segments, limit] : std::map<unsigned, double> {{32, 13.0}, {96, 5.0}, {256, 2.0}})
	{
		const std::vector<rc::Piece> capitals = Of (Derive (Bare ({{"segments", std::to_string (segments)}, {"travees", "2"}})), rc::kCapital);
		ASSERT_EQ (capitals.size (), 4u);
		for (const rc::Piece &capital : capitals)
		{
			const rc::BellFolds folds = rc::BellFoldsOf (capital);
			EXPECT_EQ (folds.faces, 2 * segments);
			EXPECT_EQ (folds.reentrant, 0u) << segments;
			EXPECT_LT (folds.worst, limit) << segments;
		}
		// La meme, reglee de chaque point du cercle a celui du carre de meme azimut : les coupes se suivent, de bas en haut.
		rc::Piece ruled = capitals.front ();
		const auto count = static_cast<unsigned> (ruled.v.size ()), circle = count - 3 * segments, square = count - 2 * segments;
		ruled.f.erase (std::remove_if (ruled.f.begin (), ruled.f.end (), [&] (const rc::Tri &t) {
			const auto [low, high] = std::minmax ({t[0], t[1], t[2]});
			return low >= circle && low < square && high >= square && high < square + segments;
		}), ruled.f.end ());
		for (unsigned i = 0; i < segments; ++i)
		{
			const unsigned next = (i + 1) % segments;
			ruled.f.push_back ({circle + i, circle + next, square + next});
			ruled.f.push_back ({circle + i, square + next, square + i});
		}
		EXPECT_EQ (rc::Defect (ruled), "");
		EXPECT_EQ (rc::BellFoldsOf (ruled).faces, 2 * segments);
		EXPECT_GT (rc::BellFoldsOf (ruled).worst, 35.0) << segments;
	}
}

namespace
{

// Portail bas d'arcades et piles rapprochees : un vantail ouvert rencontrerait leurs tailloirs.
const sg::GrammarParameters kCrampedDoor = {{"largeur", "4.4"}, {"abside", "3"}, {"travee", "2.5"}, {"pile", "1.1"}, {"imposte", "0.3"}, {"arcade", "7"}, {"portail", "4"}, {"ressauts", "0"},
                                            {"appuiFacade", "9"}, {"fenetre", "0.5"}, {"travees", "2"}};

// Reglages des finitions : ceux de l'edifice, un portail large ou etroit, sans contreforts, des fenetres larges de plus d'un
// metre, et une fenetre d'abside dont le cintre monte entre les modillons.
std::vector<sg::GrammarParameters> FinishedSettings ()
{
	std::vector<sg::GrammarParameters> all = kSettings;
	all.push_back (kCrampedDoor);
	all.push_back ({{"portail", "3"}, {"travees", "2"}});
	all.push_back ({{"portail", "0.8"}, {"ressauts", "3"}, {"travees", "2"}});
	all.push_back ({{"saillie", "0"}, {"fenetresAbside", "2"}, {"fenetre", "0.7"}, {"travees", "3"}});
	all.push_back ({{"fenetre", "1.2"}, {"elancement", "2"}, {"ebrasement", "1"}, {"fenetresAbside", "0"}, {"travees", "2"}});
	all.push_back ({{"pente", "1.2"}, {"hauteur", "11"}, {"abside", "4"}, {"fenetresAbside", "1"}, {"fenetre", "0.6"}, {"travees", "2"}});
	return all;
}

std::string Faults (const Model &m)
{
	const rc::DecorFaults decor = rc::DecorFaultsOf (m, false);
	const rc::FittingFaults fittings = rc::FittingFaultsOf (m);
	return (decor.Bad () > 0 ? decor.Text () : "") + (fittings.Bad () > 0 ? fittings.Text () : "");
}

} // namespace

// Dans l'ordre de kFinishes, chaque finition ajoute ses pieces apres celles qui precedent, inchangees au bit pres.
TEST (TEST_cgarchi_romanesque_vaulted, the_finishes_only_add_their_pieces)
{
	for (const sg::GrammarParameters &params : FinishedSettings ())
	{
		SCOPED_TRACE (Text (params));
		sg::GrammarParameters next = Bare (params);
		Model before = ModelOf (next);
		for (const char *finish : kFinishes)
		{
			next[finish] = std::string (finish) == "vantaux" ? "ouverts" : "oui";
			Model after = ModelOf (next);
			ASSERT_GE (after.pieces.size (), before.pieces.size ()) << finish;
			for (std::size_t i = 0; i < before.pieces.size (); ++i)
				ASSERT_TRUE (after.pieces[i].v == before.pieces[i].v && after.pieces[i].f == before.pieces[i].f && after.matters[i] == before.matters[i]) << finish << " " << i;
			before = std::move (after);
		}
		EXPECT_EQ (before.pieces.size (), Derive (params).size ());   // toutes, par defaut
	}
}

// Cotes RM-35 a RM-46 et RV-22 a RV-24.
TEST (TEST_cgarchi_romanesque_vaulted, the_cornices_and_the_surrounds_are_measured_on_the_mesh)
{
	const std::vector<rc::Piece> cornice = Derive (Bare ({{"corniche", "oui"}}));
	ASSERT_EQ (cornice.size (), 173u + 84);
	const double under = 11.8 - 0.31 * 0.72 - 0.2;
	const Box slab = BoxOf (cornice[173]), corbel = BoxOf (cornice[174]);
	EXPECT_EQ (cornice[173].terminal, rc::kMoulding);
	EXPECT_NEAR (slab.lo[0], -12.5, 1e-5);
	EXPECT_NEAR (slab.hi[0], 12.5, 1e-5);
	EXPECT_NEAR (slab.hi[1], -7.6, 1e-5);
	EXPECT_NEAR (slab.lo[1], -7.91, 1e-5);
	EXPECT_NEAR (slab.lo[2], under, 1e-5);
	EXPECT_NEAR (slab.hi[2], 11.8, 1e-5);   // dessous de la tuile au nu du mur
	EXPECT_NEAR (BoxWhere (cornice[173], [] (const rc::V3 &v) { return Near (v[1], -7.91); }).hi[2], 11.8 - 0.31 * 0.72, 1e-5);
	EXPECT_NEAR (corbel.hi[2], under, 1e-5);
	EXPECT_NEAR (corbel.hi[2] - corbel.lo[2], 0.32, 1e-5);
	EXPECT_NEAR (corbel.hi[0] - corbel.lo[0], 0.15, 1e-5);
	EXPECT_NEAR (corbel.lo[1], -7.87, 1e-5);
	// Tetes des contreforts, 0,165 m sous la tablette.
	double head = -1e9;
	for (const rc::Piece &p : Of (Derive (Bare ({})), rc::kMoulding))
		head = std::max (head, BoxOf (p).hi[2]);
	EXPECT_NEAR (under - head, 0.165, 1e-3);

	const std::vector<rc::Piece> dressed = Derive (Bare ({{"encadrements", "oui"}}));
	ASSERT_EQ (dressed.size (), 173u + 450);
	// Fenetre de la premiere travee sud : claveaux de 0,24 m, longues queues de 0,36 m, a 0,02 m du nu.
	std::size_t stones = 0;
	double longest = 0.0, top = 0.0;
	for (const rc::Piece &p : dressed)
	{
		const Box b = BoxOf (p);
		if (!rc::IsDressing (p.terminal) || !Near (b.lo[1], -7.62) || std::fabs ((b.lo[0] + b.hi[0]) / 2.0 + 9.2) > 1.5)
			continue;
		stones += p.terminal == rc::kVoussoir ? 1 : 0;
		top = p.terminal == rc::kVoussoir ? std::max (top, b.hi[2]) : top;
		longest = p.terminal == rc::kJambStone ? std::max (longest, b.hi[0] - b.lo[0]) : longest;
	}
	EXPECT_EQ (stones, 15u);
	EXPECT_NEAR (longest, 0.36, 1e-5);
	EXPECT_NEAR (top, 8.0 + 0.24, 0.01);
}

// Le decor touche les murs, hors des tuiles, des baies et des autres pieces.
TEST (TEST_cgarchi_romanesque_vaulted, the_decor_stands_on_the_walls_and_clear_of_the_bays)
{
	for (const sg::GrammarParameters &params : FinishedSettings ())
	{
		SCOPED_TRACE (Text (params));
		const Model m = ModelOf (params);
		EXPECT_EQ (Faults (m), "");
		for (const rc::Piece &p : m.pieces)
			EXPECT_EQ (rc::Defect (p), "") << p.terminal;
		EXPECT_LT (rc::CoplanarOverlap (m.pieces), 1e-3);
		const rc::ClearBays clear = rc::LookThroughBays (m);
		EXPECT_EQ (clear.stopped + clear.portalStopped + clear.wayStopped + clear.glassLeaks, 0u);
		EXPECT_EQ (Unmirrored (m.pieces), 0u);
	}
	const Model m = ModelOf ({});
	EXPECT_EQ (rc::LookThroughBays (m).unframed, 0u);
	const auto after = [&] (const std::function<rc::V3 (rc::V3)> &move) { return rc::DecorFaultsOf (rc::WithDecor (m, move), false); };
	EXPECT_GT (after ([] (rc::V3 p) { p[2] += 0.05; return p; }).inTile, 10u);
	EXPECT_GT (after ([] (rc::V3 p) { p[2] -= 0.6; return p; }).bared, 10u);
	EXPECT_GT (after ([] (rc::V3 p) { p[1] += p[1] < 0 ? -0.02 : 0.02; return p; }).loose, 50u);
	EXPECT_GT (rc::LookThroughBays (rc::WithDecor (m, [] (rc::V3 p) { p[2] -= 0.02; return p; })).stopped, 50u);
	// Sans l'ecart aux baies, un modillon passe devant le cintre de la fenetre de l'abside.
	EXPECT_GT (rc::LookThroughBays (rc::ModelOf (Altered ({{"let horsBaie(d) = ", "let horsBaie(d) = 1 == 1 or "}}), FinishedSettings ().back ())).stopped, 0u);
}

// Cotes RM-56 a RM-59, tenue et passage, pour chaque pose des vantaux.
TEST (TEST_cgarchi_romanesque_vaulted, the_doors_and_the_glazing_are_measured)
{
	struct Case
	{
		sg::GrammarParameters params;
		rc::Pose              pose;
		std::size_t           windows;
	};
	const std::vector<Case> cases = {
		{{}, rc::Pose::Folded, 18},
		{{{"vantaux", "fermes"}}, rc::Pose::Closed, 18},
		{{{"vantaux", "fermes"}, {"portail", "0.8"}, {"ressauts", "3"}, {"fenetresAbside", "0"}, {"fenetre", "1.2"}, {"elancement", "2"}, {"ebrasement", "1"}}, rc::Pose::Closed, 15},
		{{{"portail", "3"}, {"fenetresAbside", "1"}, {"travees", "2"}}, rc::Pose::Square, 10},
	};
	for (const Case &c : cases)
	{
		SCOPED_TRACE (Text (c.params));
		const Model m = ModelOf (c.params);
		EXPECT_EQ (static_cast<int> (rc::PoseOf (m)), static_cast<int> (c.pose));
		rc::ExpectDoors (m, rc::PortalOf (m), c.pose);
		EXPECT_EQ (rc::ExpectGlazing (m, rc::OpeningsOf (m)), c.windows);
		rc::ExpectApseGlazing (m, rc::OpeningsOf (m));
		EXPECT_EQ (Faults (m), "");
		const rc::ClearBays clear = rc::LookThroughBays (m);
		EXPECT_EQ (clear.glazed, c.windows);
		EXPECT_EQ (clear.leafRays > 0, c.pose == rc::Pose::Closed);
		EXPECT_EQ (clear.stopped + clear.portalStopped + clear.glassLeaks + clear.leafLeaks + clear.wayStopped, 0u);
		EXPECT_LT (rc::CoplanarOverlap (m.pieces), 1e-3);
	}
	// Un vantail descelle, un verre hors de son embrasure.
	const Model m = ModelOf ({});
	const auto after = [&] (rc::Fitting group, double dx, double dy) {
		return rc::FittingFaultsOf (rc::WithFittings (m, [=] (rc::Fitting kind, Matter, const rc::Piece &) { return kind == group; }, [=] (rc::V3 p) { return rc::V3 {p[0] + dx, p[1] + dy, p[2]}; }));
	};
	EXPECT_GT (after (rc::Fitting::Door, 0.3, 0.0).loose, 40u);
	EXPECT_GT (after (rc::Fitting::Glazing, 0.1, 0.0).bared, 10u);
}

// Course des vantaux devant la premiere pile, sa colonne et son tailloir.
TEST (TEST_cgarchi_romanesque_vaulted, an_open_leaf_swings_clear_of_the_piers)
{
	const auto with = [] (sg::GrammarParameters params, const char *name, const char *value) {
		params[name] = value;
		return params;
	};
	const std::vector<std::pair<sg::GrammarParameters, std::string>> cases = {
		{{}, "rabattu"}, {{{"portail", "3"}}, "equerre"}, {kCrampedDoor, "omis"}, {with (kCrampedDoor, "imposte", "0"), "equerre"}, {with (kCrampedDoor, "arcade", "8.4"), "equerre"}};
	for (const auto &[params, expected] : cases)
	{
		SCOPED_TRACE (Text (params));
		const Model m = ModelOf (params), shut = ModelOf (with (params, "vantaux", "fermes"));
		EXPECT_EQ (rc::FittingCount (m, rc::Fitting::Door) == 0 ? "omis" : rc::PoseOf (m) == rc::Pose::Folded ? "rabattu" : "equerre", expected);
		rc::ExpectRoomForLeaves (m, shut);
	}
	EXPECT_TRUE (rc::LeafSweep (ModelOf (with (kCrampedDoor, "vantaux", "fermes"))).Clash (0.0, 90.0));
}

// --- clocher ---

namespace
{

// Tours : aux defauts, a toit de tuiles, une a trois baies, au plus large et au plus etroit, sans saillies, murs minces ou epais, portail ferme.
const std::vector<sg::GrammarParameters> kTowers = {
	{{"clocher", "tour"}},
	{{"clocher", "tour"}, {"fleche", "pavillon"}, {"vantaux", "fermes"}, {"travees", "2"}},
	{{"clocher", "tour"}, {"baies", "1"}, {"baie", "2"}, {"travees", "2"}},
	{{"clocher", "tour"}, {"baies", "3"}, {"baie", "0.8"}, {"largeurClocher", "9.1"}, {"travees", "2"}, {"segments", "32"}},
	{{"clocher", "tour"}, {"baie", "0.5"}, {"largeurClocher", "4.2"}, {"travees", "2"}, {"segments", "32"}},
	{{"clocher", "tour"}, {"fleche", "pavillon"}, {"saillie", "0"}, {"imposte", "0"}, {"ressauts", "0"}, {"travees", "2"}, {"segments", "32"}},
	{{"clocher", "tour"}, {"largeur", "3"}, {"abside", "2.6"}, {"fenetre", "0.4"}, {"portail", "1.2"}, {"epaisseur", "0.6"}, {"baie", "0.6"}, {"travees", "3"}, {"segments", "32"}},
	{{"clocher", "tour"}, {"epaisseur", "2"}, {"pile", "2"}, {"imposte", "0.3"}, {"saillie", "1.5"}, {"colonne", "0.6"}, {"travees", "3"}, {"segments", "32"}},
	{{"clocher", "tour"}, {"pente", "1.2"}, {"hauteur", "11"}, {"fenetresAbside", "0"}, {"travees", "2"}, {"segments", "32"}},
};

// Pieces que rien ne relie au sol, de proche en proche : deux pieces se touchent si un point pris 1 mm devant une face de l'une est dans
// l'autre.
std::vector<std::size_t> Detached (const Model &m)
{
	struct Solid
	{
		rc::Bounds                  box;
		std::vector<rc::V3>         before;
		std::vector<Facet>          facets;
		std::unique_ptr<rc::UpRay>  ray;
	};
	std::vector<Solid> solids (m.pieces.size ());
	std::size_t first = 0;
	for (std::size_t i = 0; i < m.pieces.size (); ++i)
	{
		Solid &s = solids[i];
		s.box = rc::BoundsOf (m.pieces[i]);
		s.facets.assign (m.facets.begin () + static_cast<std::ptrdiff_t> (first), m.facets.begin () + static_cast<std::ptrdiff_t> (first + m.pieces[i].f.size ()));
		first += m.pieces[i].f.size ();
		for (const Facet &f : s.facets)
		{
			// Un mouton ne pose sur ses pans que de quelques centimetres : pas de 0,05 m sur les bois, de 0,3 m ailleurs.
			if (m.pieces[i].terminal == "roman.bois")
				rc::FinePoints (f.p, f.n, 0.05, [] (const rc::V3 &, const rc::V3 &) { return true; }, s.before);
			else
				for (const rc::V3 &q : rc::PointsBefore (f))
					s.before.push_back (q);
		}
	}
	const auto enters = [] (const Solid &a, Solid &b) {
		return std::any_of (a.before.begin (), a.before.end (), [&] (const rc::V3 &q) {
			if (!b.box.Holds (q))
				return false;
			if (!b.ray)
				b.ray = std::make_unique<rc::UpRay> (b.facets);
			return b.ray->From (q).winding > 0;
		});
	};
	std::vector<char> held (solids.size (), 0);
	std::vector<std::size_t> queue = {kGround};
	held[kGround] = 1;
	while (!queue.empty ())
	{
		const std::size_t i = queue.back ();
		queue.pop_back ();
		for (std::size_t j = 0; j < solids.size (); ++j)
			if (held[j] == 0 && solids[i].box.Meets (solids[j].box, 2e-3) && (enters (solids[j], solids[i]) || enters (solids[i], solids[j])))
			{
				held[j] = 1;
				queue.push_back (j);
			}
	}
	std::vector<std::size_t> loose;
	for (std::size_t i = 0; i < held.size (); ++i)
		if (held[i] == 0)
			loose.push_back (i);
	return loose;
}

// Points du passage large de `width` sous la tour et a travers la facade, dans l'axe, jusqu'a la nef ; `bad` : dans une piece.
rc::Tally BlockedWay (const Model &m, double width)
{
	const rc::Portal portal = rc::PortalOf (m);
	const double r = width / 2.0 - 0.02, springing = portal.passage.height - portal.passage.width / 2.0;
	const rc::UpRay ray (m.facets);
	rc::Tally tally;
	for (double x = portal.passage.foot[0] + 0.05; x < rc::InnerWest (m) + 0.5; x += 0.1)
		for (int i = -10; i <= 10; ++i)
			for (double z = 0.05; z < springing + r; z += 0.1)
			{
				const double y = r * i / 10.0;
				if (z > springing && std::hypot (y, z - springing) > r)
					continue;
				++tally.tested;
				tally.bad += ray.From ({x + 7.3e-6, y + 4.1e-6, z}).winding > 0 ? 1 : 0;
			}
	return tally;
}

// Pieces fermees, reliees au sol et sans faces confondues ; fenetres, baies de cloches et passage libres ; finitions et cloches a leur place.
void ExpectSoundTower (const Model &m, double minAltitude)
{
	for (const rc::Piece &p : m.pieces)
		EXPECT_EQ (rc::Defect (p, minAltitude), "") << p.terminal;
	EXPECT_LT (rc::CoplanarOverlap (m.pieces), 1e-3);
	const std::vector<std::size_t> loose = Detached (m);
	EXPECT_EQ (loose.size (), 0u) << (loose.empty () ? "" : m.pieces[loose.front ()].terminal);
	EXPECT_EQ (Faults (m), "");
	const rc::ClearBays clear = rc::LookThroughBays (m);
	// Les cloches sont en retrait des murs : aucune dans une baie.
	EXPECT_EQ (clear.stopped + clear.bellStopped + clear.portalStopped + clear.wayStopped + clear.glassLeaks + clear.leafLeaks, 0u);
	EXPECT_EQ (clear.bellBays, 4 * static_cast<std::size_t> (m.values.at ("baies")));
	EXPECT_EQ (clear.bays, clear.bellBays + 5 + 2 * static_cast<std::size_t> (m.values.at ("travees")) + static_cast<std::size_t> (m.values.at ("fenetresAbside")));
	// L'edifice, sur toute la largeur du portail ; puis, entre les vantaux ouverts, la voie.
	const rc::Tally way = BlockedWay (rc::StructureOf (m), m.values.at ("portail"));
	EXPECT_GT (way.tested, 1000u);
	EXPECT_EQ (way.bad, 0u);
	if (m.choices.at ("vantaux") == "ouverts")
		EXPECT_EQ (BlockedWay (m, m.values.at ("portail") - 0.2).bad, 0u);
	EXPECT_EQ (Unmirrored (m.pieces), 0u);
	if (m.choices.at ("vantaux") == "ouverts")
	{
		sg::GrammarParameters shut = m.choices;
		shut["vantaux"] = "fermes";
		rc::ExpectRoomForLeaves (m, ModelOf (shut));
	}
}

} // namespace

TEST (TEST_cgarchi_romanesque_vaulted, the_tower_stands_with_its_bays_and_its_way_clear)
{
	for (const sg::GrammarParameters &params : kTowers)
	{
		SCOPED_TRACE (Text (params));
		const Model m = ModelOf (params);
		ExpectSoundTower (m, 1e-5);
		const rc::Tally ceilings = BareCeilings (m);
		EXPECT_GT (ceilings.tested, 500u);
		EXPECT_EQ (ceilings.bad, 0u);
	}
	const sg::GrammarParameters tower = {{"clocher", "tour"}, {"travees", "2"}, {"segments", "32"}};
	const auto with = [&] (const char *name, const char *value) {
		sg::GrammarParameters params = tower;
		params[name] = value;
		return params;
	};
	// Pinacles hors de la dalle ; tour devant les fenetres de bout ; passage plus large que ses murs ; cloches ecartees de leurs moutons ;
	// contreforts du milieu gardes, contre une tour presque a leur nu.
	EXPECT_EQ (Detached (rc::ModelOf (Altered ({{"let axePinacle = 0.85 * demiClocher", "let axePinacle = 1.2 * demiClocher"}}), tower)).size (), 4u);
	EXPECT_GT (rc::LookThroughBays (rc::ModelOf (Without ("tour devant les fenetres des bas-cotes"), with ("largeurClocher", "9.6"))).stopped, 20u);
	const Model m = ModelOf (tower);
	EXPECT_GT (BlockedWay (m, m.values.at ("portail") + 0.2).bad, 100u);
	const auto lowered = rc::WithFittings (m, [] (rc::Fitting kind, Matter matter, const rc::Piece &) { return kind == rc::Fitting::Bells && matter == Matter::Bronze; },
	                                       [] (rc::V3 p) { return rc::V3 {p[0], p[1], p[2] - 0.3}; });
	EXPECT_GT (rc::FittingFaultsOf (lowered).loose, 0u);
	EXPECT_GT (rc::CoplanarOverlap (rc::ModelOf (Altered ({{"ContrefortsNef : not avecTour -->", "ContrefortsNef -->"}}), with ("largeurClocher", "6.9")).pieces), 1.0);
	// Une semelle qui entre dans le plancher a une face dans le plan d'une rive de planche.
	const sg::GrammarParameters sill = {
		{"basCote", "2.9151"}, {"travee", "4.5528"}, {"pile", "1.0067"}, {"epaisseur", "1.0733"}, {"hauteur", "12.8827"}, {"pente", "0.7497"},
		{"naissance", "13.7232"}, {"brisure", "0.6588"}, {"imposte", "0.0835"}, {"colonne", "0.5281"}, {"doubleau", "0.2696"}, {"abside", "4.9783"},
		{"fenetre", "0.8587"}, {"elancement", "2.8357"}, {"ebrasement", "1.845"}, {"appui", "5.1528"}, {"portail", "1.9673"}, {"saillie", "0"},
		{"baie", "1.5049"}, {"largeurClocher", "0"}, {"travees", "2"}, {"fenetresAbside", "0"}, {"baies", "2"}, {"clocher", "tour"},
		{"cloches", "oui"}, {"vitrages", "non"}, {"segments", "64"}};
	EXPECT_LT (rc::CoplanarOverlap (ModelOf (sill).pieces), 1e-3);
	EXPECT_GT (rc::CoplanarOverlap (rc::ModelOf (Altered ({{"let zSemelle = zPlancher ", "let zSemelle = zPlancher - 0.01 "}}), sill).pieces), 0.03);
}

// Cotes RV-25 a RV-31 et RV-33.
TEST (TEST_cgarchi_romanesque_vaulted, the_tower_is_measured_on_the_mesh)
{
	const std::vector<rc::Piece> plain = Derive ({}), tower = Derive ({{"clocher", "tour"}});
	EXPECT_EQ (tower.size (), 1053u);
	EXPECT_EQ (Derive ({{"clocher", "tour"}, {"fleche", "pavillon"}}).size (), 1048u);
	EXPECT_EQ (Derive ({{"clocher", "tour"}, {"cloches", "non"}}).size (), 1053u - 56);
	// L'eglise, devant sa facade et sous ses faitieres, est la meme : murs, abside, voutes, piles et contreforts des bas-cotes.
	for (std::size_t i = kSouthNave; i < kFirstPile + 4 * 23 + 24; ++i)
		if (i != kWest)
			EXPECT_TRUE (plain[i].v == tower[i].v && plain[i].f == tower[i].f) << i;
	// Sans tour, ses reglages sont sans effet.
	const std::vector<rc::Piece> idle = Derive ({{"fleche", "pavillon"}, {"baies", "3"}, {"baie", "2"}, {"largeurClocher", "12"}, {"cloches", "non"}});
	ASSERT_EQ (idle.size (), plain.size ());
	for (std::size_t i = 0; i < plain.size (); ++i)
		EXPECT_TRUE (plain[i].v == idle[i].v && plain[i].f == idle[i].f) << i;

	const double sill = 11.8 + 7.6 * 0.72 + 0.2 + 0.35, top = sill + 2.7 * 1.4 + 0.25, slab = top + 0.3;
	const auto expect = [] (const Box &b, const std::array<double, 6> &want, const char *what) {
		for (int k = 0; k < 3; ++k)
		{
			EXPECT_NEAR (b.lo[k], want[static_cast<std::size_t> (2 * k)], 1e-4) << what << ", axe " << k;
			EXPECT_NEAR (b.hi[k], want[static_cast<std::size_t> (2 * k + 1)], 1e-4) << what << ", axe " << k;
		}
	};
	const std::size_t first = 173 - 4;   // sans finitions, apres les faitieres ; deux contreforts de moins, de deux pieces
	const std::vector<rc::Piece> cone = Derive (Bare ({{"clocher", "tour"}})), roofed = Derive (Bare ({{"clocher", "tour"}, {"fleche", "pavillon"}}));
	expect (BoxOf (cone[first]), {-19.5, -18.5, -3.5, 3.5, 0.0, top}, "mur ouest");
	expect (BoxOf (cone[first + 1]), {-13.5, -12.5, -3.5, 3.5, 0.0, top}, "mur est");
	expect (BoxOf (cone[first + 2]), {-18.5, -13.5, -3.5, -2.5, 0.0, top}, "mur sud");
	expect (BoxOf (cone[first + 3]), {-18.5, -13.5, 2.5, 3.5, 0.0, top}, "mur nord");
	expect (BoxOf (cone[first + 4]), {-19.65, -12.35, -3.65, 3.65, top, slab}, "dalle");
	expect (BoxOf (cone[first + 5]), {-19.15, -12.85, -3.15, 3.15, slab, slab + 0.3 + 2.1 * 6.3}, "cone");
	expect (BoxOf (cone[first + 6]), {-16.0 - 2.975 - 0.42, -16.0 - 2.975 + 0.42, -2.975 - 0.42, -2.975 + 0.42, slab, slab + 6.7 * 0.42}, "pinacle");
	EXPECT_EQ (roofed[first + 4].terminal, "roman.pyramide");
	const Box roof = BoxOf (roofed[first + 4]);
	EXPECT_NEAR (roof.hi[0] - roof.lo[0], 7.6, 1e-4);
	EXPECT_NEAR (roof.lo[2], top, 1e-4);
	// Faitieres arretees a la tour.
	double west = 1e9;
	for (const rc::Piece &p : Of (cone, "roman.faitiere"))
		west = std::min (west, BoxOf (p).lo[0]);
	EXPECT_NEAR (west, -12.5 + 0.015, 1e-4);

	// Cloches : une par baie, dans son axe ; semelles du beffroi posees sur le plancher.
	for (const char *bays : {"1", "2", "3"})
	{
		const double n = std::stod (bays);
		const Model m = ModelOf ({{"clocher", "tour"}, {"baies", bays}, {"baie", "0.9"}, {"travees", "2"}});
		std::vector<double> axes;
		double floor = -1e9, foot = 1e9;
		for (std::size_t i = 0; i < m.pieces.size (); ++i)
		{
			const Box b = BoxOf (m.pieces[i]);
			if (m.matters[i].front () == Matter::Bronze)
			{
				axes.push_back ((b.lo[1] + b.hi[1]) / 2.0);
				EXPECT_NEAR ((b.lo[0] + b.hi[0]) / 2.0, -4.6 - 1.0 - 3.5 - 0.0, 1e-4);
				EXPECT_NEAR (b.hi[1] - b.lo[1], 0.6 * 0.9, 1e-4);
			}
			if (m.pieces[i].terminal != "roman.bois")
				continue;
			if (b.hi[2] < rc::FloorOf (m) + 1e-4)
				floor = std::max (floor, b.hi[2]);
			else
				foot = std::min (foot, b.lo[2]);
		}
		ASSERT_EQ (axes.size (), static_cast<std::size_t> (n));
		for (std::size_t k = 0; k < axes.size (); ++k)
			EXPECT_NEAR (axes[k], (static_cast<double> (k) - (n - 1.0) / 2.0) * (0.9 + 0.45), 1e-4);
		EXPECT_NEAR (floor, rc::FloorOf (m), 1e-4);
		EXPECT_NEAR (foot, floor, 1e-4);
	}
}

// --- textures ---

namespace
{

using P2 = std::array<double, 2>;

// Edifice en `materiaux=textures` : ses faces, et les UV de leurs coins, en metres d'image.
struct Textured
{
	Model model;
	std::vector<std::array<P2, 3>> uv;
};

Textured TexturedOf (const Tree &tree, sg::GrammarParameters params)
{
	params["materiaux"] = "textures";
	Textured t;
	t.model = rc::ModelOf (tree, params);
	const sg::Instance instance = sg::Instantiate (tree, params);
	sg::MeshSink sink;
	sg::Derive (instance, sink);
	std::vector<unsigned> faces = sink.Faces ();
	Mesh mesh;
	mesh.SetVertices (static_cast<unsigned> (sink.VertexCount ()), sink.Vertices ().data ());
	mesh.SetFaces (static_cast<unsigned> (sink.FaceCount ()), 3, faces.data ());
	sg::ApplyRomanUv (instance, sink.Parts (), mesh);
	for (unsigned f = 0; f < mesh.GetNFaces (); ++f)
	{
		std::array<P2, 3> at {};
		for (unsigned k = 0; k < 3; ++k)
			for (unsigned a = 0; a < 2; ++a)
				at[k][a] = mesh.GetTextureCoordinates ().at (2 * static_cast<std::size_t> (mesh.FaceAt (f)->GetTexCoordIndex (k)) + a) * cgarchi::romanesque::MatterTileMeters (t.model.facets[f].matter);
		t.uv.push_back (at);
	}
	return t;
}

// Aretes entre faces laterales des voutes et des arcs.
struct Seams
{
	std::size_t pieces = 0, edges = 0;
	std::size_t broken = 0;       // image rompue ou inversee d'une face a l'autre
	std::size_t shown = 0;        // dont aucune des deux faces n'est contre une autre piece ou dedans
	std::size_t mirrored = 0;     // faces vues en miroir
	std::size_t stretched = 0;    // faces a plus de 0,1 % de l'echelle
};

Seams SeamsOf (const Textured &t)
{
	const Model &m = t.model;
	const rc::UpRay ray (m.facets);
	Seams seams;
	std::size_t first = 0;
	for (const rc::Piece &piece : m.pieces)
	{
		const std::size_t from = first;
		first += piece.f.size ();
		if (piece.terminal != "roman.prisme" || m.facets[from].matter == Matter::Tile)
			continue;
		++seams.pieces;
		std::map<std::pair<unsigned, unsigned>, std::pair<std::size_t, int>> sides;
		for (std::size_t f = 0; f < piece.f.size (); ++f)
		{
			const Facet &facet = m.facets[from + f];
			if (std::fabs (facet.n[0]) > 0.5)
				continue;
			for (int k = 0; k < 3; ++k)
				sides[{piece.f[f][k], piece.f[f][(k + 1) % 3]}] = {from + f, k};
			// Aire signee de l'image : V vers le bas, donc negative vue de dehors, a l'echelle 1.
			const auto &uv = t.uv[from + f];
			const double area = ((uv[1][0] - uv[0][0]) * (uv[2][1] - uv[0][1]) - (uv[2][0] - uv[0][0]) * (uv[1][1] - uv[0][1])) / 2.0;
			seams.mirrored += area < 0.0 ? 0 : 1;
			for (int k = 0; k < 3; ++k)
			{
				const double length = rc::Length (rc::Sub (facet.p[(k + 1) % 3], facet.p[k]));
				if (std::fabs (std::hypot (uv[(k + 1) % 3][0] - uv[k][0], uv[(k + 1) % 3][1] - uv[k][1]) - length) > 1e-3 * length + 1e-5)
				{
					++seams.stretched;
					break;
				}
			}
		}
		const auto hidden = [&] (std::size_t face) {
			const Facet &f = m.facets[face];
			rc::V3 q;
			for (int k = 0; k < 3; ++k)
				q[k] = (f.p[0][k] + f.p[1][k] + f.p[2][k]) / 3.0 + 1e-3 * f.n[k];
			return ray.From ({q[0] + 7.3e-6, q[1] + 4.1e-6, q[2]}).winding > 0;
		};
		for (const auto &[edge, a] : sides)
		{
			const auto other = sides.find ({edge.second, edge.first});
			if (edge.first > edge.second || other == sides.end ())
				continue;
			++seams.edges;
			const auto &b = other->second;
			const P2 &a0 = t.uv[a.first][a.second], &a1 = t.uv[a.first][(a.second + 1) % 3], &b0 = t.uv[b.first][(b.second + 1) % 3], &b1 = t.uv[b.first][b.second];
			if (std::max ({std::fabs (a0[0] - b0[0]), std::fabs (a0[1] - b0[1]), std::fabs (a1[0] - b1[0]), std::fabs (a1[1] - b1[1])}) < 1e-4)
				continue;
			++seams.broken;
			seams.shown += hidden (a.first) || hidden (b.first) ? 0 : 1;
		}
	}
	return seams;
}

// Grammaire embarquee sans la cle `deroule`.
Tree Rolled ()
{
	const std::string line = "    deroule = 1 1\n";
	std::string text (sg::RomanesqueVaultedGrammarText ());
	std::size_t removed = 0;
	for (std::size_t at = text.find (line); at != std::string::npos; at = text.find (line, at), ++removed)
		text.erase (at, line.size ());
	EXPECT_EQ (removed, 4u);
	return sg::LoadRomanGrammar (text, "sans deroule");
}

} // namespace

// Sur chaque voute et chaque arc, une seule couture, contre un mur ou une pile ; image a l'echelle, jamais en miroir.
TEST (TEST_cgarchi_romanesque_vaulted, the_image_runs_unbroken_along_every_vault_and_arch)
{
	for (const sg::GrammarParameters &params : kSettings)
	{
		SCOPED_TRACE (Text (params));
		const Textured t = TexturedOf (sg::RomanesqueVaultedGrammar (), params);
		const Seams seams = SeamsOf (t);
		EXPECT_EQ (seams.pieces, 3u + 3u * static_cast<std::size_t> (t.model.values.at ("travees") - 1.0));
		EXPECT_GT (seams.edges, 30 * seams.pieces);
		EXPECT_EQ (seams.broken, seams.pieces);
		EXPECT_EQ (seams.shown, 0u);
		EXPECT_EQ (seams.mirrored, 0u);
		EXPECT_EQ (seams.stretched, 0u);
	}
	const Seams flat = SeamsOf (TexturedOf (Rolled (), {}));
	EXPECT_GT (flat.broken, 10 * flat.pieces);
	EXPECT_GT (flat.shown, 5 * flat.pieces);
}

// La cle `deroule` ne change que les UV : memes sommets, faces et matieres ; 0 vaut son absence.
TEST (TEST_cgarchi_romanesque_vaulted, unrolling_only_changes_the_image)
{
	const Tree rolled = Rolled ();
	for (const sg::GrammarParameters &params : kSettings)
	{
		const Model a = ModelOf (params), b = rc::ModelOf (rolled, params);
		ASSERT_EQ (a.pieces.size (), b.pieces.size ());
		for (std::size_t i = 0; i < a.pieces.size (); ++i)
		{
			EXPECT_EQ (a.pieces[i].v, b.pieces[i].v) << i;
			EXPECT_EQ (a.pieces[i].f, b.pieces[i].f) << i;
			EXPECT_EQ (a.matters[i], b.matters[i]) << i;
		}
	}
	const auto prism = [] (const std::string &key) {
		return sg::LoadRomanGrammar ("grammar essai/v2\nuses roman\nparam materiaux enum { oui, textures } = oui \"\"\naxiom A\nA --> roman.prisme(\"enduit\") {\n"
		                             " section = polygone u [0, 2, 3, 1] h [0, 0, 1, 2] m\n debut = 1 m\n fin = 4 m\n" + key + "}\n", "essai");
	};
	const Textured none = TexturedOf (prism (""), {}), zero = TexturedOf (prism (" deroule = 0 1\n"), {}), one = TexturedOf (prism (" deroule = 1 1\n"), {});
	EXPECT_EQ (none.uv, zero.uv);
	EXPECT_NE (none.uv, one.uv);
	// Quatre triangles d'abouts, inchanges ; puis V court de 0 au perimetre, U = x.
	for (std::size_t f = 0; f < one.uv.size (); ++f)
	{
		if (f < 4)
			EXPECT_EQ (one.uv[f], none.uv[f]) << f;
		for (int k = 0; k < 3 && f >= 4; ++k)
			EXPECT_NEAR (one.uv[f][k][0], one.model.facets[f].p[k][0], 1e-5) << f;
	}
	double longest = 0.0;
	for (std::size_t f = 4; f < one.uv.size (); ++f)
		for (const P2 &p : one.uv[f])
			longest = std::max (longest, p[1]);
	EXPECT_NEAR (longest, 2.0 + std::sqrt (2.0) + std::sqrt (5.0) + std::sqrt (5.0), 1e-5);
	const Refusal two = RefusalOf ([&] { TexturedOf (prism (" deroule = 2 1\n"), {}); });
	EXPECT_EQ (two.category, "primitive");
	EXPECT_NE (two.message.find ("deroule"), std::string::npos) << two.message;
}

// --- refus ---

// Un cas par contrainte, dans l'ordre de la grammaire. Sans elle, il est admis : aucune autre ne le refuse.
TEST (TEST_cgarchi_romanesque_vaulted, impossible_settings_are_refused_by_name)
{
	struct Case
	{
		sg::GrammarParameters params;
		const char *subject, *motif;
	};
	const std::vector<Case> cases = {
		{{{"imposte", "0.0099"}}, "imposte", "saillie des tailloirs trop faible"},
		{{{"saillie", "0.0099"}}, "saillie", "saillie des contreforts trop faible"},
		{{{"travee", "2.6"}, {"pile", "2"}}, "pile", "trop larges pour la travee"},
		{{{"pile", "0.8"}}, "pile", "trop etroite pour ses colonnes"},
		{{{"travee", "7.5"}}, "arcade", "plus hautes que la naissance du berceau"},
		{{{"naissance", "5"}, {"basCote", "3.2"}, {"travee", "2.5"}, {"pile", "1"}, {"arcade", "2"}, {"imposte", "0"}, {"hauteur", "5"}, {"pente", "1.2"}, {"largeur", "3"}, {"brisure", "0.5"}, {"abside", "2"},
		  {"hauteurAbside", "2"}, {"fenetresAbside", "0"}, {"portail", "0.8"}, {"ressauts", "0"}, {"appuiFacade", "2"}, {"fenetre", "0.3"}, {"elancement", "2"}, {"appui", "0.5"}}, "naissance", "naissance trop basse"},
		{{{"brisure", "0.97"}}, "pente", "berceau de la nef pris dans le toit"},
		{{{"basCote", "5.46"}, {"naissance", "14.86"}}, "hauteur", "demi-berceaux pris dans le toit"},
		{{{"basCote", "1.7"}, {"epaisseur", "1.3"}}, "hauteur", "plus bas que le pied des demi-berceaux"},
		{{{"doubleau", "0.37"}}, "doubleau", "doubleaux plus saillants que leurs chapiteaux"},
		{{{"appui", "0.5"}, {"ebrasement", "1.8"}}, "appui", "appui des fenetres des bas-cotes trop bas"},
		{{{"basCote", "4.4"}}, "appui", "prises dans les demi-berceaux"},
		{{{"travee", "2.54"}, {"fenetre", "1.1"}, {"fenetresAbside", "2"}}, "fenetre", "entre deux colonnes"},
		{{{"basCote", "1.53"}, {"hauteur", "16.04"}, {"imposte", "0.2"}}, "fenetre", "trop large pour le bas-cote"},
		{{{"travee", "3"}, {"fenetre", "2"}, {"elancement", "1"}, {"ebrasement", "1"}, {"fenetresAbside", "0"}}, "fenetre", "entre deux contreforts"},
		{{{"abside", "6.3"}}, "abside", "plus large que la nef"},
		{{{"abside", "5"}, {"basCote", "1.5"}, {"fenetre", "0.9"}, {"ebrasement", "1.1"}, {"elancement", "2"}, {"hauteur", "13"}}, "abside", "devant les fenetres est"},
		{{{"hauteurAbside", "12.62"}}, "hauteurAbside", "arc triomphal plus haut"},
		{{{"abside", "2.4"}}, "fenetre", "trop larges pour l'abside"},
		{{{"hauteurAbside", "3.4"}}, "hauteurAbside", "trop basse pour ses fenetres"},
		{{{"epaisseur", "0.72"}, {"ressauts", "3"}}, "ressauts", "plus profonds que le mur"},
		{{{"largeur", "3"}, {"abside", "2"}, {"fenetresAbside", "0"}, {"saillie", "0"}, {"portail", "3"}, {"appuiFacade", "9"}}, "portail", "portail plus large que la nef"},
		{{{"epaisseur", "0.87"}, {"portail", "3.68"}, {"ressauts", "3"}}, "portail", "entre les contreforts de facade"},
		{{{"appuiFacade", "4.6"}}, "appuiFacade", "trop pres du portail"},
		{{{"appuiFacade", "10.71"}}, "appuiFacade", "plus haute que la naissance du berceau"},
		{{{"largeur", "3"}, {"abside", "2.5"}, {"fenetresAbside", "0"}, {"fenetre", "1.5"}, {"elancement", "1"}, {"ebrasement", "2"}, {"basCote", "3.5"}, {"naissance", "13"}}, "fenetre", "fenetre de facade plus large que la nef"},
		{{{"epaisseur", "0.6"}, {"basCote", "1.6"}, {"fenetre", "0.9"}, {"ebrasement", "1"}, {"elancement", "2"}, {"fenetresAbside", "0"}, {"hauteur", "13"}}, "fenetre", "fenetre de bout prise"},
		{{{"clocher", "tour"}, {"largeurClocher", "5"}}, "baie", "baies de cloches trop larges pour la tour : les reduire (baie, baies) ou elargir la tour (largeurClocher)"},
		{{{"clocher", "tour"}, {"largeur", "3"}, {"abside", "2.6"}, {"epaisseur", "0.8"}, {"ressauts", "3"}, {"portail", "2.75"}, {"fenetre", "0.4"}, {"baie", "0.8"}}, "portail", "portail trop large pour la tour"},
		{{{"clocher", "tour"}, {"largeurClocher", "4"}, {"baie", "0.5"}}, "largeurClocher", "trop etroite pour le portail ou la fenetre"},
		{{{"clocher", "tour"}, {"largeurClocher", "9.6"}}, "largeurClocher", "tour devant les fenetres des bas-cotes"},
	};
	std::size_t requires_ = 0;
	const std::string text (sg::RomanesqueVaultedGrammarText ());
	for (std::size_t at = text.find ("\nrequire "); at != std::string::npos; at = text.find ("\nrequire ", at + 1))
		++requires_;
	EXPECT_EQ (cases.size (), requires_) << "un cas par contrainte de la grammaire";
	for (const Case &c : cases)
	{
		const Refusal r = RefusalOf (c.params);
		EXPECT_EQ (r.category, "contrainte") << c.motif;
		EXPECT_EQ (r.subject, c.subject) << c.motif << " : " << r.message;
		EXPECT_NE (r.message.find (c.motif), std::string::npos) << c.motif << " / " << r.message;
		const Refusal freed = RefusalOf ([&] { sg::Instantiate (Without (c.motif), c.params); });
		EXPECT_EQ (freed.message, "") << "une autre contrainte refuse le cas de : " << c.motif;
		// Sans tour, ses contraintes ne jugent rien.
		if (c.params.count ("clocher") != 0)
		{
			sg::GrammarParameters without = c.params;
			without["clocher"] = "aucun";
			without["portail"] = "1";
			EXPECT_EQ (RefusalOf ([&] { sg::Instantiate (sg::RomanesqueVaultedGrammar (), without); }).message, "") << c.motif;
		}
	}
}

std::string Tenths (int n) { return std::to_string (n / 10) + "." + std::to_string (n % 10); }

// Une combinaison a la limite exacte d'une contrainte est admise ; a 1 mm au-dela, refusee.
TEST (TEST_cgarchi_romanesque_vaulted, limits_met_exactly_are_accepted)
{
	const auto judge = [] (const sg::GrammarParameters &params) { return RefusalOf ([&] { sg::Instantiate (sg::RomanesqueVaultedGrammar (), params); }); };
	const auto limit = [&] (sg::GrammarParameters params, const char *name, const std::string &beyond, const char *motif) {
		EXPECT_EQ (judge (params).message, "") << Text (params);
		params[name] = beyond;
		EXPECT_NE (judge (params).message.find (motif), std::string::npos) << Text (params) << " / " << judge (params).message;
	};
	for (int bay = 30; bay <= 60; ++bay)   // V1, tailloirs de 0,1 m ; V4
	{
		const std::string pier = Tenths (std::min (25, bay - 10));
		if (bay <= 34)
			limit ({{"travee", Tenths (bay)}, {"pile", pier}, {"imposte", "0.1"}, {"fenetre", "0.4"}}, "pile", pier + "01", "trop larges pour la travee");
		const int wide = 2 * (bay / 2);
		limit ({{"travee", Tenths (wide)}, {"pile", "1"}, {"arcade", Tenths (125 - (wide - 10) / 2)}}, "arcade", Tenths (125 - (wide - 10) / 2) + "01", "plus hautes que la naissance");
	}
	for (int aisle = 28; aisle <= 40; ++aisle)   // V10, fenetres de 0,5 x 1 m sans ebrasement
	{
		const std::string sill = Tenths (126 - aisle - 11);
		limit ({{"basCote", Tenths (aisle)}, {"fenetre", "0.5"}, {"elancement", "2"}, {"ebrasement", "1"}, {"appui", sill}}, "appui", sill + "01", "prises dans les demi-berceaux");
	}
	for (int span = 40; span <= 60; ++span)   // V14, V21
	{
		limit ({{"largeur", Tenths (span)}, {"abside", Tenths (span)}, {"fenetresAbside", "0"}, {"hauteurAbside", "6"}, {"pente", "0.8"}}, "abside", Tenths (span) + "01", "plus large que la nef");
		if (span <= 41)
			limit ({{"largeur", Tenths (span)}, {"portail", Tenths (span - 2)}, {"abside", "3"}, {"fenetresAbside", "0"}, {"saillie", "0"}, {"appuiFacade", "9.2"}}, "portail", Tenths (span - 2) + "01", "portail plus large que la nef");
	}
	limit ({{"pile", "0.92"}}, "pile", "0.919", "trop etroite pour ses colonnes");
	limit ({{"ressauts", "3"}, {"epaisseur", "0.76"}}, "epaisseur", "0.759", "plus profonds que le mur");
	limit ({{"clocher", "tour"}, {"largeurClocher", "5.45"}}, "largeurClocher", "5.449", "baies de cloches trop larges");
	limit ({{"clocher", "tour"}, {"largeur", "3"}, {"abside", "2.6"}, {"epaisseur", "0.8"}, {"ressauts", "3"}, {"portail", "2.75"}, {"fenetre", "0.4"}, {"baie", "0.8"}, {"largeurClocher", "4.67"}},
	       "largeurClocher", "4.669", "portail trop large pour la tour");
	limit ({{"clocher", "tour"}, {"largeurClocher", "4.2"}, {"baie", "0.5"}}, "largeurClocher", "4.199", "trop etroite pour le portail");
	limit ({{"clocher", "tour"}, {"largeurClocher", "9.1"}}, "largeurClocher", "9.101", "tour devant les fenetres");
	limit ({{"doubleau", "0.36"}}, "doubleau", "0.361", "doubleaux plus saillants que leurs chapiteaux");
}

TEST (TEST_cgarchi_romanesque_vaulted, nearly_null_values_give_a_closed_mesh)
{
	for (const char *name : {"imposte", "saillie"})
	{
		const std::vector<rc::Piece> pieces = Derive ({{name, "0.01"}});
		for (const rc::Piece &p : pieces)
			EXPECT_EQ (rc::Defect (p), "") << name << " " << p.terminal;
		EXPECT_LT (rc::CoplanarOverlap (pieces), 1e-3) << name;
		EXPECT_EQ (RefusalOf ({{name, "0.0000001"}}).subject, name);
	}
	for (const char *pointed : {"0.500001", "0.5001"})
		for (const rc::Piece &p : Derive ({{"brisure", pointed}, {"ebrasement", "1.00001"}}))
			EXPECT_EQ (rc::Defect (p), "") << p.terminal;
}

// Bornes de chaque reglage, puis tirages : un maillage ferme, dont les voutes sont portees et sous le toit et les
// baies libres, ou une contrainte de la grammaire. Un refus d'un terminal (primitive) serait une contrainte manquante.
namespace
{

std::string Decimal (double v)
{
	char text[32];
	std::snprintf (text, sizeof text, "%.4f", v);
	return text;
}

std::vector<sg::GrammarParameters> DomainCases ()
{
	const std::vector<sg::ParameterDeclaration> &declared = sg::RomanesqueVaultedGrammar ()->parameters;
	using Kind = sg::ParameterDomain::Kind;
	std::vector<sg::GrammarParameters> cases;
	const auto written = [] (const sg::ParameterDomain &d, double v) { return d.kind == Kind::Int ? std::to_string (std::lround (v)) : Decimal (v); };
	// Une finition est tiree sur trois : les autres gardent leur defaut, actif. Suite a part, pour que les cotes tirees n'en dependent pas.
	std::mt19937 finish (20270102u);
	for (const sg::ParameterDeclaration &p : declared)
		if (p.domain.kind != Kind::Enum && !IsOneOf (kBelfry, p.domain.name))
			for (const double bound : {p.domain.min, p.domain.max})
				cases.push_back ({{p.domain.name, written (p.domain, bound)}});

	// mt19937 est le meme partout ; les distributions de la bibliotheque standard
	// ne le sont pas. Un reglage sur deux garde son defaut.
	std::mt19937 random (20261231u);
	const auto unit = [&] { return static_cast<double> (random () % 100001u) / 100000.0; };
	for (int i = 0; i < 1000; ++i)
	{
		const double spread = i % 8 == 0 ? 0.4 : i % 2 == 0 ? 0.2 : 0.1;
		sg::GrammarParameters params;
		for (const sg::ParameterDeclaration &p : declared)
		{
			const sg::ParameterDomain &d = p.domain;
			if (IsOneOf (kBelfry, d.name))   // TowerCases
				continue;
			if (IsOneOf (kFinishes, d.name))
			{
				if (finish () % 3u == 0)
					params[d.name] = d.choices[finish () % d.choices.size ()];
				continue;
			}
			const double u = unit (), usual = d.kind == Kind::Enum ? 0.0 : std::stod (p.defaultText);
			if (d.kind == Kind::Enum || random () % 2u != 0)
				continue;
			const double drawn = d.kind == Kind::Int || random () % 16u == 0 ? d.min + u * (d.max - d.min) : usual * (1.0 + spread * (2.0 * u - 1.0));
			params[d.name] = written (d, std::clamp (drawn, d.min, d.max));
		}
		params["segments"] = std::to_string (32 + static_cast<int> (random () % 3u) * 23);
		cases.push_back (std::move (params));
	}
	return cases;
}

// Tirages ronds, au pas de 0,05 ou de 0,1 : ceux d'un curseur ou d'une saisie, ou des sommets s'alignent et des plans se confondent.
std::vector<sg::GrammarParameters> RoundCases ()
{
	std::mt19937 random (20270101u);
	std::vector<sg::GrammarParameters> cases;
	for (int i = 0; i < 12000; ++i)
	{
		const double step = i % 2 == 0 ? 0.05 : 0.1;
		sg::GrammarParameters params = {{"travees", "2"}, {"segments", i % 4 < 3 ? "32" : "96"}};
		for (const sg::ParameterDeclaration &p : sg::RomanesqueVaultedGrammar ()->parameters)
		{
			if (IsOneOf (kFinishes, p.domain.name) || IsOneOf (kBelfry, p.domain.name))
				continue;
			const double u = static_cast<double> (random () % 100001u) / 100000.0;
			if (p.domain.kind != sg::ParameterDomain::Kind::Real || random () % 2u != 0)
				continue;
			const double drawn = i % 8 == 0 && random () % 8u == 0 ? p.domain.min + u * (p.domain.max - p.domain.min) : std::stod (p.defaultText) * (1.0 + 0.3 * (2.0 * u - 1.0));
			params[p.domain.name] = Decimal (std::clamp (std::round (drawn / step) * step, p.domain.min, p.domain.max));
		}
		cases.push_back (std::move (params));
	}
	return cases;
}

// Tour, toujours : ses reglages dans tout leur domaine ou au pas d'un curseur, les autres pres de leurs defauts, une finition sur trois tiree.
std::vector<sg::GrammarParameters> TowerCases ()
{
	std::mt19937 random (20270103u);
	const auto unit = [&] { return static_cast<double> (random () % 100001u) / 100000.0; };
	std::vector<sg::GrammarParameters> cases;
	for (int i = 0; i < 400; ++i)
	{
		sg::GrammarParameters params;
		for (const sg::ParameterDeclaration &p : sg::RomanesqueVaultedGrammar ()->parameters)
		{
			const sg::ParameterDomain &d = p.domain;
			const double u = unit ();
			const bool tower = IsOneOf (kBelfry, d.name);
			if (d.kind == sg::ParameterDomain::Kind::Enum)
			{
				if (random () % 3u == 0)
					params[d.name] = d.choices[random () % d.choices.size ()];
			}
			else if (d.kind == sg::ParameterDomain::Kind::Int)
			{
				if (tower || random () % 3u == 0)
					params[d.name] = std::to_string (std::lround (d.min + u * (d.max - d.min)));
			}
			else if (random () % 3u == 0)
			{
				const double usual = std::stod (p.defaultText);
				const double drawn = d.name == "largeurClocher" ? 4.0 + 6.0 * u : tower ? 0.3 + 1.2 * u : usual * (1.0 + 0.3 * (u - 0.5));
				params[d.name] = Decimal (std::clamp (i % 2 == 0 ? drawn : std::round (drawn / 0.05) * 0.05, d.min, d.max));
			}
		}
		params["clocher"] = "tour";
		params["travees"] = "2";
		params["segments"] = i % 4 == 0 ? "96" : "32";
		cases.push_back (std::move (params));
	}
	return cases;
}

} // namespace

// Le balayage est partage en tests independants ; ensemble, ils jugent chaque cas une fois.
constexpr std::size_t kDomainParts = 8;

class RomanesqueVaultedDomain : public testing::TestWithParam<std::size_t>
{
};

TEST_P (RomanesqueVaultedDomain, every_setting_gives_a_closed_mesh_or_a_named_constraint)
{
	std::size_t meshes = 0, refusals = 0, open = 0, omitted = 0, glazed = 0, framed = 0, corniced = 0;
	std::map<std::string, std::size_t> motifs;
	const std::vector<sg::GrammarParameters> cases = DomainCases ();
	for (std::size_t i = 0; i < cases.size (); ++i)
	{
		if (i / 4 % kDomainParts != GetParam ())
			continue;
		SCOPED_TRACE (Text (cases[i]));
		sg::GrammarParameters plain = cases[i];
		for (const char *finish : kFinishes)
			plain[finish] = "non";
		Model full, m;
		const Refusal r = RefusalOf ([&] { full = ModelOf (cases[i]); });
		// Aucune finition n'est la cause d'un refus.
		EXPECT_EQ (RefusalOf ([&] { m = ModelOf (plain); }).message, r.message);
		if (!r.message.empty ())
		{
			EXPECT_EQ (r.category, "contrainte") << r.message;
			++refusals;
			++motifs[r.subject];
			continue;
		}
		++meshes;
		for (const rc::Piece &p : m.pieces)
			EXPECT_EQ (rc::Defect (p, 1e-6), "") << p.terminal;
		EXPECT_LT (rc::CoplanarOverlap (m.pieces), 1e-2);
		const Contacts contacts = ContactsOf (m);
		EXPECT_TRUE (contacts.Hold ()) << contacts.Text ();
		const RoofGaps gaps = RoofGapsOf (m);
		EXPECT_GT (std::min (gaps.nave, gaps.aisles), 0.1 - 1e-5);
		const rc::ClearBays clear = rc::LookThroughBays (m);
		EXPECT_EQ (clear.stopped + clear.portalStopped, 0u);
		EXPECT_EQ (rc::VisibleSeams (m).bad, 0u);

		// Avec ses finitions : l'edifice nu, puis des pieces saines.
		ASSERT_GE (full.pieces.size (), m.pieces.size ());
		for (std::size_t k = 0; k < full.pieces.size (); ++k)
			if (k < m.pieces.size ())
				EXPECT_TRUE (full.pieces[k].v == m.pieces[k].v && full.pieces[k].f == m.pieces[k].f) << k;
			else
				EXPECT_EQ (rc::Defect (full.pieces[k], 1e-6), "") << full.pieces[k].terminal;
		EXPECT_LT (rc::CoplanarOverlap (full.pieces), 1e-2);
		EXPECT_EQ (Faults (full), "");
		const rc::ClearBays finished = rc::LookThroughBays (full);
		EXPECT_EQ (finished.stopped + finished.portalStopped + finished.wayStopped + finished.leafLeaks + finished.glassLeaks, 0u);
		if (full.choices.at ("vitrages") == "oui")
			rc::ExpectApseGlazing (full, rc::OpeningsOf (full));
		const bool doors = rc::FittingCount (full, rc::Fitting::Door) > 0;
		if (full.choices.at ("vantaux") == "ouverts")
		{
			sg::GrammarParameters shut = cases[i];
			shut["vantaux"] = "fermes";
			rc::ExpectRoomForLeaves (full, ModelOf (shut));
			(doors ? open : omitted) += 1;
		}
		else
			EXPECT_EQ (doors, full.choices.at ("vantaux") == "fermes");
		glazed += finished.glazed > 0 ? 1 : 0;
		framed += finished.unframed < finished.bays ? 1 : 0;
		corniced += rc::DecorCount (full.pieces, rc::kRing) > 0 ? 1 : 0;
	}
	RecordProperty ("meshes", static_cast<int> (meshes));
	RecordProperty ("refusals", static_cast<int> (refusals));
	std::printf ("balayage : %zu maillages, %zu refus ; vantaux ouverts %zu, omis %zu ; vitrages %zu, encadrements %zu, corniches de l'abside %zu\n", meshes, refusals, open, omitted, glazed, framed, corniced);
	for (const auto &[subject, count] : motifs)
		std::printf ("  %s : %zu\n", subject.c_str (), count);
	EXPECT_GT (meshes, 14u);
	EXPECT_GT (std::min ({open, glazed, framed, corniced}), 7u);
	EXPECT_GT (refusals, 18u);
}

TEST_P (RomanesqueVaultedDomain, round_settings_give_sound_pieces)
{
	std::size_t meshes = 0;
	const std::vector<sg::GrammarParameters> cases = RoundCases ();
	for (std::size_t i = 0; i < cases.size (); ++i)
	{
		if (i / 4 % kDomainParts != GetParam ())
			continue;
		SCOPED_TRACE (Text (cases[i]));
		Model m;
		const Refusal r = RefusalOf ([&] { m = ModelOf (cases[i]); });
		if (!r.message.empty ())
		{
			EXPECT_EQ (r.category, "contrainte") << r.message;
			continue;
		}
		++meshes;
		// Le couronnement, coupe par le plan du mur, a des triangles de quelques micrometres de haut.
		for (const rc::Piece &p : m.pieces)
			EXPECT_EQ (rc::Defect (p, p.terminal == "roman.couronnement" ? 1e-6 : 1e-5), "") << p.terminal;
		EXPECT_LT (rc::CoplanarOverlap (m.pieces), 1e-3);
		EXPECT_EQ (BareFeet (m).bad, 0u);
		EXPECT_LT (BaseOverhang (m.pieces), 0.0);
	}
	std::printf ("balayage rond : %zu maillages\n", meshes);
	EXPECT_GT (meshes, 100u);
}

TEST_P (RomanesqueVaultedDomain, a_drawn_tower_stands_with_its_bays_and_its_way_clear)
{
	std::size_t meshes = 0, cones = 0, belled = 0;
	const std::vector<sg::GrammarParameters> cases = TowerCases ();
	for (std::size_t i = GetParam (); i < cases.size (); i += kDomainParts)
	{
		SCOPED_TRACE (Text (cases[i]));
		Model m;
		const Refusal r = RefusalOf ([&] { m = ModelOf (cases[i]); });
		if (!r.message.empty ())
		{
			EXPECT_EQ (r.category, "contrainte") << r.message;
			continue;
		}
		++meshes;
		cones += m.choices.at ("fleche") == "cone" ? 1 : 0;
		belled += m.choices.at ("cloches") == "oui" ? 1 : 0;
		ExpectSoundTower (m, 1e-6);
	}
	std::printf ("tours : %zu maillages, %zu cones, %zu a cloches\n", meshes, cones, belled);
	EXPECT_GT (meshes, 7u);
	EXPECT_GT (std::min ({cones, belled, meshes - cones}), 0u);
}

INSTANTIATE_TEST_SUITE_P (TEST_cgarchi_romanesque_vaulted, RomanesqueVaultedDomain, testing::Range (std::size_t {0}, kDomainParts));

// --- forme et catalogue ---

TEST (TEST_cgarchi_romanesque_vaulted, the_catalogue_entry_mirrors_the_grammar)
{
	const std::vector<ParametricShapeEntry> &shapes = cgarchi::RomanesqueParametricShapes ();
	const ParametricShapeEntry &entry = shapes.back ();
	EXPECT_STREQ (entry.id, "shape.romanesque.vaulted");
	EXPECT_STREQ (entry.name, "Romanesque Vaulted Church");
	EXPECT_STREQ (entry.category, "romanesque");
	std::unique_ptr<IParameterized> made = entry.make ();
	auto *vaulted = dynamic_cast<Vaulted *> (made.get ());
	ASSERT_NE (vaulted, nullptr);
	EXPECT_EQ (vaulted->GetName (), "Romanesque Vaulted Church");
	EXPECT_EQ (vaulted->LastError (), "");
	EXPECT_EQ (vaulted->PieceCount (), 843u);

	// Defauts de la forme : ceux de la grammaire, tous ecrits ; meme maillage.
	const sg::Instance byDefault = sg::Instantiate (sg::RomanesqueVaultedGrammar (), {});
	EXPECT_EQ (cgarchi::RomanesqueVaultedGrammarParameters (Vaulted::Settings ()), byDefault.parameters);
	EXPECT_EQ (vaulted->GetParameters ().size (), byDefault.parameters.size ());
	sg::MeshSink sink;
	sg::Derive (byDefault, sink);
	const Mesh &mesh = *vaulted->GetMesh ();
	EXPECT_EQ (mesh.GetVertices (), sink.Vertices ());
	const std::vector<unsigned> faces = sink.Faces ();
	ASSERT_EQ (mesh.GetNFaces (), sink.FaceCount ());
	std::size_t moved = 0;
	for (unsigned f = 0; f < mesh.GetNFaces (); ++f)
		for (unsigned k = 0; k < 3; ++k)
			moved += static_cast<unsigned> (mesh.GetFaceVertex (f, k)) == faces[3 * static_cast<std::size_t> (f) + k] ? 0 : 1;
	EXPECT_EQ (moved, 0u);

	// Bornes de la forme : admises par la grammaire, refusees juste au-dela.
	const auto domain = [] (const char *name, const std::string &value) {
		return RefusalOf ([&] { sg::Instantiate (sg::RomanesqueVaultedGrammar (), {{name, value}}); }).category != "parametre-domaine";
	};
	for (const Vaulted::FloatRange &r : Vaulted::FloatRanges ())
	{
		EXPECT_TRUE (domain (r.grammar, std::to_string (r.min))) << r.name;
		EXPECT_TRUE (domain (r.grammar, std::to_string (r.max))) << r.name;
		EXPECT_FALSE (domain (r.grammar, std::to_string (r.min - 0.01f))) << r.name;
		EXPECT_FALSE (domain (r.grammar, std::to_string (r.max + 0.01f))) << r.name;
	}
	for (const Vaulted::IntRange &r : Vaulted::IntRanges ())
	{
		EXPECT_TRUE (domain (r.grammar, std::to_string (r.min)) && domain (r.grammar, std::to_string (r.max))) << r.name;
		EXPECT_FALSE (domain (r.grammar, std::to_string (r.min - 1)) || domain (r.grammar, std::to_string (r.max + 1))) << r.name;
	}
}

// Chaque parametre expose atteint la derivation ; un refus vide le maillage et se
// nomme ; un reglage repare rend le maillage.
TEST (TEST_cgarchi_romanesque_vaulted, the_shape_applies_its_parameters_and_reports_refusals)
{
	Vaulted vaulted;
	const std::vector<float> reference = vaulted.GetMesh ()->GetVertices ();
	const std::size_t count = vaulted.GetParameters ().size ();
	EXPECT_EQ (count, 37u);
	Vaulted::Settings towered;
	towered.belfry = 1;
	vaulted.SetSettings (towered);
	vaulted.Regenerate ();
	EXPECT_EQ (vaulted.PieceCount (), 1053u);
	const std::vector<float> withTower = vaulted.GetMesh ()->GetVertices ();
	const std::set<std::string> ofTower = {"Spire", "Bell openings", "Bell opening width", "Belfry width", "Bells"};
	std::size_t judged = 0;
	for (std::size_t i = 0; i < count; ++i)
		for (const bool tower : {false, true})
		{
			Vaulted changed;
			if (tower)
				changed.SetSettings (towered);
			std::vector<Parameter> parameters = changed.GetParameters ();
			Parameter &p = parameters[i];
			const bool idle = !tower && ofTower.count (p.GetName ()) != 0;
			if (tower && ofTower.count (p.GetName ()) == 0)
				continue;
			if (p.GetType () == Parameter::FLOAT)
				p.SetFloat (p.GetFloat () == 0.f ? 6.f : p.GetFloat () * 0.99f);
			else
				p.SetInt (p.GetInt () == 0 ? 1 : p.GetInt () == 96 ? 64 : p.GetInt () - 1);
			changed.Regenerate ();
			EXPECT_EQ (changed.LastError (), "") << p.GetName ();
			EXPECT_EQ (changed.GetMesh ()->GetVertices () == (tower ? withTower : reference), idle) << p.GetName () << (tower ? ", avec la tour" : "");
			++judged;
		}
	EXPECT_EQ (judged, count + ofTower.size ());

	Vaulted::Settings s;
	s.apseDiameter = 5.5f;
	vaulted.SetSettings (s);
	vaulted.Regenerate ();
	EXPECT_EQ (vaulted.GetMesh ()->GetNFaces (), 0u);
	EXPECT_EQ (vaulted.PieceCount (), 0u);
	EXPECT_EQ (vaulted.LastError ().find ("contrainte (abside) : "), 0u) << vaulted.LastError ();

	// Une saillie non nulle est portee au minimum de la grammaire, jamais refusee.
	s = Vaulted::Settings ();
	s.impostProjection = s.buttressProjection = 0.001f;
	vaulted.SetSettings (s);
	vaulted.Regenerate ();
	EXPECT_EQ (vaulted.LastError (), "");
	EXPECT_EQ (vaulted.PieceCount (), 843u);

	s.apseDiameter = std::numeric_limits<float>::quiet_NaN ();
	s.segments = 1 << 20;
	s.materials = s.doorLeaves = s.belfry = s.spire = s.bells = 9;
	s.belfryWidth = 40.f;
	s.bellOpeningWidth = std::numeric_limits<float>::infinity ();
	s.cornices = -1;
	vaulted.SetSettings (s);
	vaulted.Regenerate ();
	EXPECT_EQ (vaulted.LastError ().find ("contrainte (largeurClocher) : "), 0u) << vaulted.LastError ();
	EXPECT_EQ (vaulted.GetSettings ().belfry, 1);
	EXPECT_EQ (vaulted.GetSettings ().spire, 1);
	EXPECT_EQ (vaulted.GetSettings ().bells, 1);
	EXPECT_EQ (vaulted.GetSettings ().belfryWidth, 12.f);
	EXPECT_EQ (vaulted.GetSettings ().bellOpeningWidth, 1.4f);
	EXPECT_EQ (vaulted.GetSettings ().apseDiameter, 4.6f);
	EXPECT_EQ (vaulted.GetSettings ().segments, 512);
	EXPECT_EQ (vaulted.GetSettings ().materials, 2);
	EXPECT_EQ (vaulted.GetSettings ().doorLeaves, 2);
	EXPECT_EQ (vaulted.GetSettings ().cornices, 0);
	s = vaulted.GetSettings ();
	s.belfryWidth = 0.f;
	vaulted.SetSettings (s);
	vaulted.Regenerate ();
	EXPECT_EQ (vaulted.LastError (), "");
}

// Les materiaux de la forme sont ceux des pieces ; Materials = No n'en pose aucun.
TEST (TEST_cgarchi_romanesque_vaulted, the_shape_carries_the_matters_of_the_pieces)
{
	Vaulted vaulted;
	const Mesh &mesh = *vaulted.GetMesh ();
	const Model m = ModelOf ({});
	ASSERT_EQ (mesh.GetNFaces (), m.facets.size ());
	EXPECT_EQ (mesh.GetNMaterials (), 8u);   // toutes, hors le bronze des cloches
	std::size_t wrong = 0;
	for (unsigned f = 0; f < mesh.GetNFaces (); ++f)
	{
		const Material *material = mesh.GetMaterial (static_cast<unsigned> (mesh.GetFaceMaterialId (f)));
		wrong += material && material->GetName () == cgarchi::romanesque::MatterName (m.facets[f].matter) ? 0 : 1;
	}
	EXPECT_EQ (wrong, 0u);

	Vaulted::Settings s;
	s.belfry = 1;
	vaulted.SetSettings (s);
	vaulted.Regenerate ();
	EXPECT_EQ (vaulted.GetMesh ()->GetNMaterials (), 9u);
	s.materials = 1;
	vaulted.SetSettings (s);
	vaulted.Regenerate ();
	EXPECT_EQ (vaulted.LastError (), "");
	EXPECT_GT (vaulted.GetMesh ()->GetNFaces (), 0u);
	EXPECT_EQ (vaulted.GetMesh ()->GetNMaterials (), 0u);
}
