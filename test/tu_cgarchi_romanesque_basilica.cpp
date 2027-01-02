// Basilique romane charpentee : grammaire romanesque-basilica/v2, cles `arcades`
// et `sousToit` de roman.mur, matieres, forme au catalogue
// (src/cgarchi/docs/romanesque_basilica_implementation.md).
//
//   mur a arcades : volume analytique, parement partage sous l'appentis, refus ;
//   chaque piece fermee ; aucune face coplanaire superposee ; symetrie nord-sud ;
//       rien ne traverse un toit ; cotes mesurees, effet de chaque reglage ;
//   matieres vues : ni moellon dedans, ni enduit dehors ;
//   refus nommes, un par contrainte ; limites exactes admises ; balayage : maillage
//       ferme, ou contrainte de la grammaire ;
//   charpente : cotes, place des bois, dosserets sous les entraits ;
//   decor de pierre : cotes, appui sur les murs, baies degagees, pieces omises ;
//   vantaux et vitrages : cotes, tenue, passage ; ils n'ajoutent que leurs pieces ;
//   colonnes : arcades ouvertes au pied du mur, chapiteau cubique, cotes des deux modeles regionaux, appui de chaque piece,
//       jour des arcades ; pente propre des appentis, plafond, cadres ;
//   catalogue et enveloppe.
//
// Transept : tu_cgarchi_romanesque_transept.cpp ; les modeles de ce fichier n'en ont pas.

#include <gtest/gtest.h>

#include <algorithm>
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
#include <vector>

#include <cgarchi/parameterized_romanesque_basilica.h>
#include <cgarchi/romanesque_parametric_catalog.h>
#include <cgarchi/shape_grammar_core.h>
#include <cgarchi/shape_grammar_core_language.h>
#include <cgarchi/shape_grammar_roman.h>

#include "../src/cgmesh/material.h"
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/parametric_catalog.h"
#include "romanesque_matter_checks.h"
#include "romanesque_decor_checks.h"
#include "romanesque_fitting_checks.h"
#include "romanesque_fitting_measures.h"
#include "romanesque_ridge_checks.h"
#include "romanesque_sanctuary_checks.h"
#include "romanesque_timber_checks.h"

namespace sg = cgarchi::shape_grammar;
namespace rc = romanesque_checks;
using cgarchi::romanesque::Matter;
using Basilica = cgarchi::ParameterizedRomanesqueBasilica;
using rc::Facet;
using rc::Model;

namespace
{

using rc::ModelOf;

Model ModelOf (const sg::GrammarParameters &params)
{
	return rc::ModelOf (sg::RomanesqueBasilicaGrammar (), params);
}

// `params` sur une nef de 13 m, sans marches, ses fenetres d'un seul elancement : base des reglages serres, ecrits au plus pres des contraintes.
sg::GrammarParameters OnLowNave (sg::GrammarParameters params)
{
	params.insert ({{"hauteur", "13"}, {"appuiHaut", "9.1"}, {"elancement", "2.4"}, {"marches", "0"}});
	params.emplace ("elancementBas", params.at ("elancement"));
	return params;
}

std::vector<rc::Piece> Derive (const sg::GrammarParameters &params)
{
	return ModelOf (params).pieces;
}

// Indices des pieces, ordre de la grammaire.
enum { kGround, kSouthNave, kNorthNave, kSouthAisle, kNorthAisle, kWest, kEast, kApse, kCrown, kFirstBlock };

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

// Modeles de la page maker (maker/web/js/church_models.js) : Santi Apostoli de Florence, et Paulinzella.
const sg::GrammarParameters kSantiApostoli = {{"largeur", "5.9"}, {"basCote", "2.9"}, {"travee", "3.45"}, {"travees", "7"}, {"epaisseur", "0.55"}, {"hauteur", "12.3"}, {"hauteurBasCote", "7.6"}, {"pente", "0.38"}, {"penteBasCote", "0.36"},
	                                      {"supports", "colonnes"}, {"colonne", "0.6"}, {"hauteurChapiteau", "0.78"}, {"naissance", "5.2"}, {"pile", "0.6"}, {"surhaussement", "0.175"}, {"imposte", "0.17"},
	                                      {"abside", "5.2"}, {"hauteurAbside", "6.5"}, {"fenetresAbside", "1"}, {"fenetre", "0.5"}, {"ebrasement", "1.45"}, {"elancement", "3.5"}, {"elancementBas", "3.2"},
	                                      {"appuiHaut", "9.4"}, {"fenetresBasCote", "non"}, {"portail", "1.7"}, {"ressauts", "0"}, {"saillie", "0"}};
const sg::GrammarParameters kPaulinzella = {{"largeur", "7.7"}, {"basCote", "4"}, {"travee", "4.5"}, {"travees", "8"}, {"epaisseur", "1.1"}, {"hauteur", "17.9"}, {"hauteurBasCote", "9.5"}, {"pente", "0.7"}, {"penteBasCote", "0.7"},
	                                    {"plafond", "oui"}, {"supports", "colonnes"}, {"chapiteau", "cubique"}, {"colonne", "0.9"}, {"hauteurChapiteau", "1.1"}, {"naissance", "6.3"}, {"surhaussement", "0.15"},
	                                    {"cadres", "oui"}, {"pile", "1"}, {"imposte", "0.1"}, {"abside", "6.3"}, {"hauteurAbside", "13.2"}, {"fenetre", "1.1"}, {"elancement", "2.64"}, {"elancementBas", "1.1"},
	                                    {"ebrasement", "1.35"}, {"appuiHaut", "13.5"}, {"appuiBasCote", "6.95"}, {"portail", "2.8"}, {"ressauts", "3"}, {"saillie", "0"}};

// Reglages eloignes des defauts : nef etroite ou large, pentes extremes, sans
// saillies, bas-cotes larges, murs minces ou epais, deux ou douze travees.
const std::vector<sg::GrammarParameters> kSettings = {
	{},
	{{"dosseret", "0"}, {"imposte", "0"}, {"saillie", "0"}, {"segments", "32"}, {"travees", "2"}},
	{{"dosseret", "0"}, {"pente", "0.2"}, {"appuiHaut", "8.2"}},
	{{"imposte", "0"}, {"dosseret", "0.5"}, {"saillie", "1"}, {"pente", "0.8"}, {"appuiHaut", "11.1"}, {"hauteur", "15"}, {"segments", "32"}},
	{{"epaisseur", "0.6"}, {"ressauts", "0"}, {"ebrasement", "1"}, {"fenetresAbside", "1"}, {"pile", "0.7"}},
	{{"epaisseur", "2"}, {"dosseret", "0.4"}, {"imposte", "0.3"}, {"appuiHaut", "10"}, {"hauteur", "14"}, {"segments", "32"}},
	{{"largeur", "14"}, {"basCote", "8"}, {"abside", "12"}, {"appuiHaut", "11"}, {"hauteur", "15"}, {"travees", "3"}, {"fenetresAbside", "2"}},
	{{"travee", "2.6"}, {"travees", "12"}, {"pile", "0.8"}, {"naissance", "4.5"}, {"ebrasement", "1.2"}, {"segments", "32"}},
	{{"corniche", "oui"}, {"bandeaux", "oui"}},
	{{"corniche", "oui"}, {"bandeaux", "oui"}, {"saillie", "0"}, {"travees", "3"}, {"segments", "32"}, {"portail", "1.2"}, {"appuiBasCote", "3.6"}},
	{{"corniche", "oui"}, {"bandeaux", "oui"}, {"saillie", "1"}, {"pente", "0.8"}, {"appuiHaut", "11.1"}, {"hauteur", "15"}, {"segments", "32"}},
	{{"encadrements", "oui"}, {"chaines", "oui"}, {"saillie", "0"}},
	kSantiApostoli,
	kPaulinzella,
	{{"fenetresBasCote", "non"}, {"corniche", "oui"}, {"bandeaux", "oui"}, {"encadrements", "oui"}, {"vitrages", "oui"}, {"segments", "32"}, {"travees", "3"}},
	{{"supports", "colonnes"}, {"penteBasCote", "0.2"}, {"corniche", "oui"}, {"bandeaux", "oui"}, {"encadrements", "oui"}, {"chaines", "oui"}, {"cadres", "oui"}, {"saillie", "0"}},
	{{"supports", "colonnes"}, {"chapiteau", "cubique"}, {"pile", "0.5"}, {"epaisseur", "1.4"}, {"hauteurChapiteau", "1.3"}, {"naissance", "4.1"}, {"penteBasCote", "0.7"}, {"appuiHaut", "11.4"}, {"hauteur", "17.2"}, {"corniche", "oui"}, {"bandeaux", "oui"}, {"segments", "32"}, {"travees", "3"}},
	{{"dosseret", "0"}, {"cadres", "oui"}, {"plafond", "oui"}, {"appuiHaut", "10.5"}, {"hauteur", "17"}, {"penteBasCote", "0.3"}, {"travees", "3"}},
};

// Cotes de l'edifice, calculees des parametres.
struct Dims
{
	double xInt, yInt, yExt, yAisle, yOuter, slope, aisleSlope, wall, aisleWall, lean, dome, apseFoot, thickness;

	explicit Dims (const Model &m)
	{
		const auto v = [&] (const char *name) { return m.values.at (name); };
		thickness = v ("epaisseur");
		xInt = v ("travee") * v ("travees") / 2.0;
		yInt = v ("largeur") / 2.0;
		yExt = yInt + thickness;
		yAisle = yExt + v ("basCote");
		yOuter = yAisle + thickness;
		slope = v ("pente");
		aisleSlope = v ("penteBasCote") > 0.0 ? v ("penteBasCote") : slope;
		wall = v ("hauteur");
		aisleWall = v ("hauteurBasCote");
		lean = aisleWall + (yOuter - yExt) * aisleSlope;
		dome = v ("abside") / 2.0;
		apseFoot = v ("hauteurAbside");
	}

	// Dessous du toit de la nef, ou de l'appentis au-dela du nu de son mur.
	double RoofAt (double y) const
	{
		return std::fabs (y) <= yExt + 1e-6 ? wall + (yExt - std::fabs (y)) * slope : lean - (std::fabs (y) - yExt) * aisleSlope;
	}
};

rc::Shell ShellOf (const Model &m)
{
	const Dims d (m);
	rc::Shell s;
	s.xInt = d.xInt;
	s.thickness = d.thickness;
	s.slope = d.slope;
	s.nave = {0.0, d.RoofAt (0.0), d.yExt + 0.4, d.yInt, d.yExt, rc::TieTop (d.RoofAt (d.yInt), d.slope) - 0.25};
	s.aisle = {{d.yExt, d.lean, d.yOuter + 0.4, d.yAisle, d.yOuter, rc::TieTop (d.RoofAt (d.yAisle), d.aisleSlope) - 0.25, d.aisleSlope}};
	s.walls = {{d.yInt, d.yExt}, {d.yAisle, d.yOuter}};
	return s;
}

// Marge aux baies, 0,10 m : a 4 mm pres quand elle est tenue ; quand elle est refusee, 1,5 cm
// de plus pour les facettes d'un cintre.
constexpr double kKeptReach = 0.096, kRefusedReach = 0.115;

const std::shared_ptr<const sg::GrammarTree> &Unconstrained ()
{
	static const std::shared_ptr<const sg::GrammarTree> tree = rc::WithoutTimberConstraints (std::string (sg::RomanesqueBasilicaGrammarText ()));
	return tree;
}

// Bloc de pierre, ou tailloir d'une colonne.
bool IsBlock (const Model &m, std::size_t piece) { return m.pieces[piece].terminal == "roman.boite" || (m.pieces[piece].terminal == rc::kCourse && m.matters[piece].front () == Matter::CutStone); }

// Un tailloir, bloc dont le dessus est a `naissance`, a moins de 0,10 m d'un entrait, ou du
// dessous des arbaletriers de bas-cote.
bool TimberNearImpost (const Model &m)
{
	const auto low = [] (const rc::Piece &p, int k) { return (*std::min_element (p.v.begin (), p.v.end (), [k] (const rc::V3 &a, const rc::V3 &b) { return a[k] < b[k]; }))[k]; };
	const auto high = [] (const rc::Piece &p, int k) { return (*std::max_element (p.v.begin (), p.v.end (), [k] (const rc::V3 &a, const rc::V3 &b) { return a[k] < b[k]; }))[k]; };
	const rc::Shell shell = ShellOf (m);
	const rc::Slope &aisle = shell.aisle[0];
	for (std::size_t i = 0; i < m.pieces.size (); ++i)
		for (const rc::Piece &b : m.pieces)
		{
			const rc::Piece &a = m.pieces[i];
			if (!IsBlock (m, i) || b.terminal != rc::kTimber || std::fabs (high (a, 2) - m.values.at ("naissance")) > 1e-4 || std::fabs (high (b, 2) - low (b, 2) - 0.25) > 1e-4)
				continue;
			const double outer = std::max (high (a, 1), -low (a, 1));
			if (high (a, 2) + 0.0999 > rc::TieTop (aisle.top - aisle.pitch * (outer - aisle.start), aisle.pitch))
				return true;
			bool near = true;
			for (int k = 0; k < 3; ++k)
				near = near && low (a, k) < high (b, k) + 0.0999 && low (b, k) < high (a, k) + 0.0999;
			if (near)
				return true;
		}
	return false;
}

// --- contrefiches des demi-fermes (RB-35) ---

struct StrutFaults
{
	std::size_t ties = 0, struts = 0, tested = 0;
	std::size_t wrong = 0;      // demi-fermes a contrefiche sans place, ou sans contrefiche malgre la place
	std::size_t astray = 0;     // face haute ailleurs qu'entre l'angle de l'entrait et le tiers de l'arbaletrier
	std::size_t bared = 0;      // points d'un about hors du bois qui le recoit, ou a moins de 0,045 m dedans
	std::size_t crossed = 0;    // points dans une autre piece que ces deux bois et le mur sous le dessus de l'entrait
	std::size_t tight = 0;      // a moins de 9 cm d'un tailloir, le long du mur

	std::size_t Bad () const { return wrong + astray + bared + crossed + tight; }
	std::string Text () const
	{
		return "contrefiches " + std::to_string (struts) + " pour " + std::to_string (ties) + " : place " + std::to_string (wrong) + ", trace " + std::to_string (astray) + ", about nu " +
		       std::to_string (bared) + ", traverse " + std::to_string (crossed) + ", tailloir " + std::to_string (tight) + " ";
	}
};

double WidthOf (const rc::Piece &p) { return p.terminal == rc::kTimber ? std::fabs (p.v.back ()[0] - p.v.front ()[0]) : 0.0; }

// Chaque demi-ferme est retrouvee par son entrait, large de 0,25 m, hors de la nef ; son arbaletrier, large de 0,20 m, et sa
// contrefiche, de 0,18 m, ont le meme axe et le meme cote.
StrutFaults StrutFaultsOf (const Model &m)
{
	const Dims d (m);
	StrutFaults faults;
	std::vector<rc::Bounds> boxes;
	std::vector<std::size_t> firsts;
	for (std::size_t i = 0, first = 0; i < m.pieces.size (); first += m.pieces[i].f.size (), ++i)
	{
		boxes.push_back (rc::BoundsOf (m.pieces[i]));
		firsts.push_back (first);
	}
	const auto facetsOf = [&] (std::size_t i) { return std::vector<Facet> (m.facets.begin () + static_cast<std::ptrdiff_t> (firsts[i]), m.facets.begin () + static_cast<std::ptrdiff_t> (firsts[i] + m.pieces[i].f.size ())); };
	const auto within = [] (const rc::UpRay &ray, const rc::V3 &q) { return ray.From (q).winding > 0 && ray.From ({q[0] + 1e-4, q[1] + 2e-4, q[2]}).winding > 0; };
	std::size_t claimed = 0;
	for (std::size_t tie = 0; tie < m.pieces.size (); ++tie)
	{
		const double side = boxes[tie].lo[1] > 0.0 ? 1.0 : -1.0, x = (boxes[tie].lo[0] + boxes[tie].hi[0]) / 2.0;
		if (std::fabs (WidthOf (m.pieces[tie]) - 0.25) > 1e-4 || boxes[tie].lo[1] * boxes[tie].hi[1] < 0.0)
			continue;
		++faults.ties;
		std::size_t rafter = m.pieces.size (), strut = rafter;
		for (std::size_t i = 0; i < m.pieces.size (); ++i)
			if (std::fabs ((boxes[i].lo[0] + boxes[i].hi[0]) / 2.0 - x) < 1e-3 && boxes[i].lo[1] * side > 0.0 && boxes[i].lo[2] < d.lean)
			{
				const double width = WidthOf (m.pieces[i]);
				rafter = std::fabs (width - 0.20) < 1e-4 ? i : rafter;
				strut = std::fabs (width - 0.18) < 1e-4 ? i : strut;
			}
		if (rafter == m.pieces.size ())
		{
			++faults.wrong;
			continue;
		}
		// Dessous de l'arbaletrier : du plus bas des sommets du bout haut au plus bas de tous.
		rc::V3 head = m.pieces[rafter].v.front (), foot = head;
		for (const rc::V3 &v : m.pieces[rafter].v)
		{
			foot = v[2] < foot[2] ? v : foot;
			head = std::fabs (v[1]) < std::fabs (head[1]) - 1e-5 || (std::fabs (v[1]) < std::fabs (head[1]) + 1e-5 && v[2] < head[2]) ? v : head;
		}
		const double lean = (head[2] - foot[2]) / (std::fabs (foot[1]) - std::fabs (head[1])), top = boxes[tie].hi[2];
		const auto under = [&] (double y) { return foot[2] + (std::fabs (foot[1]) - y) * lean; };
		const bool room = under (d.yExt) - top > 0.6 - 1e-4;
		if (strut == m.pieces.size ())
		{
			faults.wrong += room ? 1 : 0;
			continue;
		}
		++faults.struts;
		++claimed;
		faults.wrong += under (d.yExt) - top > 0.6 - 2e-4 ? 0 : 1;
		// Tailloir au-dessus de l'entrait : la contrefiche part au-dela.
		double start = d.yExt;
		rc::Bounds impost;
		for (std::size_t i = 0; i < m.pieces.size (); ++i)
			if (IsBlock (m, i) && std::max (std::fabs (boxes[i].lo[1]), std::fabs (boxes[i].hi[1])) > d.yExt + 1e-4 && boxes[i].Meets (boxes[tie], 3.0) && boxes[i].lo[2] > top && boxes[i].hi[2] < d.lean && boxes[i].hi[1] * side > 0.0 &&
			    boxes[i].lo[0] < x && boxes[i].hi[0] > x)
			{
				impost = boxes[i];
				start = std::max (std::fabs (boxes[i].lo[1]), std::fabs (boxes[i].hi[1])) + 0.1;
			}
		const double span = d.yAisle - d.yExt, y1 = std::max (d.yExt + span / 3.0, start + 0.2), z1 = under (y1), length = std::hypot (y1 - start, z1 - top);
		const rc::V3 out = {0.0, side * (z1 - top) / length, -(y1 - start) / length};   // de la face haute vers la basse
		double nearest = 1e9, farthest = -1e9;
		for (const rc::V3 &v : m.pieces[strut].v)
		{
			const double e = (std::fabs (v[1]) - start) * side * out[1] + (v[2] - top) * out[2];
			nearest = std::min (nearest, e);
			farthest = std::max (farthest, e);
		}
		faults.astray += std::fabs (nearest) < 2e-5 && std::fabs (farthest - 0.16) < 2e-5 ? 0 : 1;
		std::vector<Facet> around;
		for (std::size_t i = 0; i < m.pieces.size (); ++i)
			if (i != tie && i != rafter && i != strut && boxes[i].Meets (boxes[strut], 0.0))
				for (const Facet &f : facetsOf (i))
					if (std::min ({f.p[0][0], f.p[1][0], f.p[2][0]}) < boxes[strut].hi[0] && std::max ({f.p[0][0], f.p[1][0], f.p[2][0]}) > boxes[strut].lo[0])
						around.push_back (f);
		const std::vector<Facet> tieFacets = facetsOf (tie), rafterFacets = facetsOf (rafter);
		const rc::UpRay inOthers (around), inTie (tieFacets), inRafter (rafterFacets);
		std::vector<rc::V3> points;
		for (const Facet &f : facetsOf (strut))
		{
			points.clear ();
			rc::FinePoints (f.p, f.n, 0.08, [] (const rc::V3 &, const rc::V3 &) { return true; }, points);
			const rc::V3 way = {0.0, side * (y1 - start) / length, (z1 - top) / length};
			const double along = rc::Dot (f.n, way);
			const bool end = std::fabs (f.n[0]) < 0.5 && std::fabs (rc::Dot (f.n, out)) < 1.0 - 1e-5;
			for (const rc::V3 &q : points)
			{
				++faults.tested;
				// Bout pris de 0,05 m : encore dans le bois a 0,045 m en arriere.
				const rc::V3 back = {q[0], q[1] - 0.045 * f.n[1], q[2] - 0.045 * f.n[2]};
				const rc::UpRay &holder = along < 0.0 ? inTie : inRafter;
				faults.bared += end && !(within (holder, q) && within (holder, back)) ? 1 : 0;
				const rc::V3 in = {q[0] - 4e-3 * f.n[0], q[1] - 4e-3 * f.n[1], q[2] - 4e-3 * f.n[2]};
				const bool inWall = std::fabs (in[1]) < d.yExt && in[2] < top;
				faults.crossed += !inWall && !around.empty () && within (inOthers, in) ? 1 : 0;
				faults.tight += impost.Holds ({q[0], q[1] - 0.09 * side, q[2]}) ? 1 : 0;
			}
		}
	}
	for (const rc::Piece &p : m.pieces)
		faults.wrong += std::fabs (WidthOf (p) - 0.18) < 1e-4 ? 1 : 0;
	faults.wrong -= std::min (faults.wrong, claimed);
	faults.wrong += faults.struts % 2;   // des deux cotes, ou d'aucun
	return faults;
}

enum class Where { Nave, Aisle, Apse, Outside };

Where Locate (const Dims &d, const rc::V3 &q)
{
	const double y = std::fabs (q[1]);
	if (std::fabs (q[0]) < d.xInt && q[2] < d.RoofAt (y))
	{
		if (y < d.yInt)
			return Where::Nave;
		if (y > d.yExt && y < d.yAisle)
			return Where::Aisle;
	}
	const double dx = q[0] - d.xInt - d.thickness, up = std::max (0.0, q[2] - d.apseFoot);
	return dx > 0.0 && dx * dx + y * y + up * up < d.dome * d.dome ? Where::Apse : Where::Outside;
}

// Points visibles de moellon et d'enduit, par lieu.
struct Seen
{
	std::map<Where, std::size_t> rubble, plaster;
	std::size_t plasterUnderSky = 0;

	std::size_t RubbleInside () { return rubble[Where::Nave] + rubble[Where::Aisle] + rubble[Where::Apse]; }
};

Seen Look (const Model &m)
{
	const rc::UpRay ray (m.facets);
	const Dims d (m);
	Seen seen;
	for (const Facet &f : m.facets)
	{
		if (f.matter != Matter::Plaster && f.matter != Matter::Rubble)
			continue;
		for (const rc::V3 &q : rc::PointsBefore (f))
		{
			const rc::UpRay::Result up = ray.From (q);
			if (up.winding > 0)
				continue;
			++(f.matter == Matter::Plaster ? seen.plaster : seen.rubble)[Locate (d, q)];
			seen.plasterUnderSky += f.matter == Matter::Plaster && up.sky ? 1 : 0;
		}
	}
	return seen;
}

// Plus grande hauteur d'un sommet au-dessus du dessous de son toit, par famille de
// pieces : murs, blocs (dosserets, tailloirs, contreforts, dont la part au-dela de l'egout
// est comparee a l'egout).
struct Rise
{
	double walls = -1e9, blocks = -1e9;
};

Rise RiseOf (const Model &m)
{
	const Dims d (m);
	Rise rise;
	for (std::size_t i = kSouthNave; i < m.pieces.size (); ++i)
	{
		const bool block = IsBlock (m, i);
		if (!block && i > kEast)
			continue;
		double &most = block ? rise.blocks : rise.walls;
		for (const rc::V3 &v : m.pieces[i].v)
			most = std::max (most, v[2] - d.RoofAt (std::min (std::fabs (v[1]), d.yOuter + 0.4)));
	}
	return rise;
}

// Colonnes, retrouvees par leur fut : du sol au mur, chaque piece porte la suivante, centree sur l'axe de la file ; vide : aucun defaut.
std::string ColumnFaults (const Model &m)
{
	const Dims d (m);
	const double axis = (d.yInt + d.yExt) / 2.0, bays = m.values.at ("travees");
	std::string faults;
	std::size_t columns = 0;
	std::vector<rc::Bounds> boxes;
	for (const rc::Piece &p : m.pieces)
		boxes.push_back (rc::BoundsOf (p));
	for (std::size_t i = 0; i < m.pieces.size (); ++i)
	{
		const std::string &t = m.pieces[i].terminal;
		if (t != rc::kCapital && t != "roman.cubique")
			continue;
		++columns;
		const double x = (boxes[i].lo[0] + boxes[i].hi[0]) / 2.0, y = (boxes[i].lo[1] + boxes[i].hi[1]) / 2.0;
		const auto say = [&] (const std::string &what) { faults += what + " en " + std::to_string (x) + " " + std::to_string (y) + " ; "; };
		if (std::fabs (std::fabs (y) - axis) > 1e-4 || std::fabs (x / m.values.at ("travee") + bays / 2.0 - std::round (x / m.values.at ("travee") + bays / 2.0)) > 1e-4)
			say ("hors de la file");
		// Plinthe, base, fut, chapiteau, tailloir : les cinq pieces qui se suivent.
		double top = 0.0;
		for (std::size_t k = i - 3; k <= i + 1; ++k)
		{
			const rc::Bounds &b = boxes[k];
			if (std::fabs ((b.lo[0] + b.hi[0]) / 2.0 - x) > 1e-4 || std::fabs ((b.lo[1] + b.hi[1]) / 2.0 - y) > 1e-4)
				say ("piece " + std::to_string (k + 3 - i) + " desaxee");
			if (b.lo[2] > top + 1e-5)
				say ("piece " + std::to_string (k + 3 - i) + " au-dessus du vide");
			top = b.hi[2];
			// Chaque piece couvre celle qu'elle porte, ou en est couverte, jusqu'au tailloir, plus large que toutes au-dessus du fut.
			if (k == i + 1 && !(b.hi[0] - b.lo[0] > boxes[i].hi[0] - boxes[i].lo[0]))
				say ("tailloir plus etroit que le chapiteau");
		}
		if (std::fabs (top - m.values.at ("naissance")) > 1e-4)
			say ("dessus du tailloir hors de la naissance");
		const rc::Bounds &wall = boxes[y < 0.0 ? kSouthNave : kNorthNave], &slab = boxes[i + 1];
		if (!(wall.lo[2] < top - 0.01 && wall.lo[2] > slab.lo[2]) || !(slab.lo[1] < wall.lo[1] - 0.009 && slab.hi[1] > wall.hi[1] + 0.009))
			say ("mur hors du tailloir");
	}
	if (columns != 2 * static_cast<std::size_t> (bays - 1.0 + 0.5))
		faults += std::to_string (columns) + " colonnes ; ";
	return faults;
}

// Rayons nord-sud a travers chaque grande arcade, jusqu'a 0,3 m du mur de part et d'autre, qu'une piece arrete : du sol a la clef, entre les deux tailloirs
// ou les deux dosserets, puis sous le cintre ; 1 cm des bords.
std::size_t ArcadesStopped (const Model &m)
{
	const Dims d (m);
	const auto v = [&] (const char *name) { return m.values.at (name); };
	const bool columns = m.choices.at ("supports") == "colonnes";
	const double half = (v ("travee") - v ("pile")) / 2.0, flat = v ("naissance") + v ("surhaussement");
	const double slab = columns ? std::max (std::max (v ("pile"), d.thickness) / 2.0 + v ("imposte") - v ("pile") / 2.0, (m.choices.at ("chapiteau") == "cubique" ? 0.77 : 0.665) * v ("colonne") - v ("pile") / 2.0) : v ("imposte");
	std::vector<const Facet *> near;
	for (const Facet &f : m.facets)
	{
		const double y = std::min ({std::fabs (f.p[0][1]), std::fabs (f.p[1][1]), std::fabs (f.p[2][1])}), far = std::max ({std::fabs (f.p[0][1]), std::fabs (f.p[1][1]), std::fabs (f.p[2][1])});
		if (far > d.yInt - 0.05 && y < d.yExt + 0.05 && f.terminal != rc::kTimber && std::fabs (f.n[1]) > 1e-3)
			near.push_back (&f);
	}
	const auto hit = [&] (double x, double z, double side) {
		for (const Facet *f : near)
		{
			if (f->p[0][1] * side < 0.0)
				continue;
			bool in = true;
			const double turn = f->n[1] > 0.0 ? -1.0 : 1.0;   // sens du triangle vu du sud
			for (int k = 0; k < 3 && in; ++k)
			{
				const rc::V3 &a = f->p[k], &b = f->p[(k + 1) % 3];
				in = turn * ((b[0] - a[0]) * (z - a[2]) - (b[2] - a[2]) * (x - a[0])) >= 0.0;
			}
			const double y = f->p[0][1] - (f->n[0] * (x - f->p[0][0]) + f->n[2] * (z - f->p[0][2])) / f->n[1];
			if (in && std::fabs (y) > d.yInt - 0.3 && std::fabs (y) < d.yExt + 0.3)
				return true;
		}
		return false;
	};
	std::size_t stopped = 0;
	for (int k = 0; k < static_cast<int> (v ("travees") + 0.5); ++k)
		for (const double side : {-1.0, 1.0})
			for (int i = -6; i <= 6; ++i)
				for (int j = 0; j <= 16; ++j)
				{
					const double x = (k + 0.5 - v ("travees") / 2.0) * v ("travee"), z = 0.01 + (flat + half - 0.02) * j / 16.0;
					const double reach = z > flat ? std::sqrt (std::max (0.0, 0.95 * half * half - (z - flat) * (z - flat))) - 0.02 : z > v ("naissance") + 0.005 ? half - 0.01 : half - slab - 0.01;
					stopped += reach > 0.0 && hit (x + reach * i / 6.0 + 1.7e-5, z + 1.3e-5, side) ? 1 : 0;
				}
	return stopped;
}

// Montants des cadres des grandes arcades : blocs saillants de 0,045 m sur le nu de la nef.
std::size_t FramePosts (const Model &m)
{
	const Dims d (m);
	std::size_t posts = 0;
	for (const rc::Piece &p : m.pieces)
	{
		const rc::Bounds b = rc::BoundsOf (p);
		posts += p.terminal == "roman.boite" && std::fabs (b.hi[1] - b.lo[1] - 0.065) < 1e-4 && std::fabs (std::min (std::fabs (b.lo[1]), std::fabs (b.hi[1])) - d.yInt + 0.045) < 1e-4 ? 1 : 0;
	}
	return posts;
}

std::string Tenths (int n) { return std::to_string (n / 10) + "." + std::to_string (n % 10); }

} // namespace

// --- cles `arcades` et `sousToit` de roman.mur ---

namespace
{

// Mur sud de 10 x 8 x 0,9 m, pied a z = 0.
Model Wall (const std::string &keys)
{
	return rc::ModelOf (sg::LoadRomanGrammar ("grammar essai/v2\nuses roman\naxiom A\nA --> roman.mur(\"sud\", \"enduit\") {\n"
	                                          " contour = polygone u [0, 10, 10, 0] h [0, 0, 8, 8] m\n position = 0 m\n epaisseur = 0.9 m\n"
	                                          " segments = 96 1\n" + keys + "}\n", "essai"), {});
}

const std::string kArcades = " arcades = polygone u [2.5, 7.5] h [0.5, 0.5] m\n largeurArcade = 3 m\n hauteurArcade = 4 m\n";

// Aire du parement exterieur (y = 0) par matiere.
double OuterArea (const Model &m, Matter matter)
{
	double sum = 0.0;
	for (const Facet &f : m.facets)
		if (f.n[1] < -0.999 && std::fabs (f.p[0][1]) < 1e-9)
			sum += f.matter == matter ? f.area : 0.0;
	return sum;
}

} // namespace

TEST (TEST_cgarchi_romanesque_basilica, a_wall_with_arcades_has_the_analytic_volume)
{
	// Baie de 3 m, naissance a 3 m, cintre de 24 segments, seuil a 0,5 m.
	const double bay = 3.0 * 2.5 + 0.5 * 24 * 1.5 * 1.5 * std::sin (3.14159265358979323846 / 24), face = 80.0 - 2.0 * bay;
	const Model plain = Wall (kArcades), shared = Wall (kArcades + " sousToit = 6 m\n"), none = Wall (kArcades + " sousToit = 0 m\n");
	for (const Model *m : {&plain, &shared, &none})
	{
		ASSERT_EQ (m->pieces.size (), 1u);
		EXPECT_EQ (rc::Defect (m->pieces[0]), "");
		EXPECT_NEAR (rc::Volume (m->pieces[0]), 0.9 * face, 2e-5);
	}
	EXPECT_NEAR (OuterArea (plain, Matter::Rubble), face, 1e-4);
	EXPECT_EQ (OuterArea (plain, Matter::Plaster), 0.0);
	// Jusqu'au dessus du mur : tout le parement en enduit, et le meme maillage que sans la cle.
	const Model plastered = Wall (kArcades + " sousToit = 8 m\n");
	EXPECT_EQ (plastered.pieces[0].v, plain.pieces[0].v);
	EXPECT_NEAR (OuterArea (plastered, Matter::Plaster), face, 1e-4);
	EXPECT_EQ (OuterArea (plastered, Matter::Rubble), 0.0);
	// Enduit sous la ligne, moellon au-dessus.
	EXPECT_NEAR (OuterArea (shared, Matter::Rubble), 20.0, 1e-4);
	EXPECT_NEAR (OuterArea (shared, Matter::Plaster), face - 20.0, 1e-4);
	EXPECT_EQ (none.pieces[0].v, plain.pieces[0].v);
	EXPECT_EQ (none.pieces[0].f, plain.pieces[0].f);
	EXPECT_EQ (none.matters, plain.matters);

	// `arcades` et `cloches` percent les memes baies droites.
	std::string bells = kArcades;
	for (const auto &[from, to] : std::vector<std::pair<std::string, std::string>> {{"arcades", "cloches"}, {"largeurArcade", "largeurCloche"}, {"hauteurArcade", "hauteurCloche"}})
		bells.replace (bells.find (from), from.size (), to);
	EXPECT_EQ (Wall (bells).pieces[0].v, plain.pieces[0].v);
	EXPECT_EQ (Wall (bells).pieces[0].f, plain.pieces[0].f);
}

TEST (TEST_cgarchi_romanesque_basilica, the_new_wall_keys_name_their_refusals)
{
	const auto message = [] (const std::string &keys) { return RefusalOf ([&] { Wall (keys); }).message; };
	const auto has = [] (const std::string &text, const char *motif) { return text.find (motif) != std::string::npos; };
	EXPECT_EQ (message (kArcades), "");
	EXPECT_TRUE (has (message (" arcades = polygone u [2.5] h [0.5] m\n largeurArcade = 3 m\n"), "groupe de baies incomplet"));
	EXPECT_TRUE (has (message (" hauteurArcade = 3 m\n"), "groupe de baies incomplet"));
	EXPECT_TRUE (has (message (" sousToit = -1 m\n"), "sousToit < 0"));
	EXPECT_TRUE (has (message (" sousToit = 5 m\n abside = 0.2 m\n largeurPortail = 2 m\n hauteurPortail = 3 m\n ressauts = 0 1\n ressaut = 0.2 m\n"), "donne avec abside"));
	EXPECT_EQ (message (" sousToit = 5 m\n abside = 0 m\n"), "");
	EXPECT_TRUE (has (message (" sousToit = 8.01 m\n"), "n'est pas sur un bord"));
	EXPECT_TRUE (has (message (kArcades + " sousToit = 4 m\n"), "hors du mur"));   // coupe les arcades
}

// Arcades ouvertes au pied : le mur ne pose que sur les pleins entre elles.
TEST (TEST_cgarchi_romanesque_basilica, a_wall_on_columns_is_open_at_its_foot)
{
	const std::string open = " arcades = polygone u [8.2, 1.8, 5] h [0, 0, 0] m\n largeurArcade = 2.6 m\n hauteurArcade = 3 m\n arcadesOuvertes = 1 1\n";
	const double bay = 2.6 * 1.7 + 0.5 * 24 * 1.3 * 1.3 * std::sin (3.14159265358979323846 / 24), face = 80.0 - 3.0 * bay;
	for (const std::string &keys : {open, open + " sousToit = 6 m\n"})
	{
		const Model m = Wall (keys);
		ASSERT_EQ (m.pieces.size (), 1u);
		EXPECT_EQ (rc::Defect (m.pieces[0]), "");
		EXPECT_NEAR (rc::Volume (m.pieces[0]), 0.9 * face, 2e-5);
		double foot = 0.0;
		for (const Facet &f : m.facets)
			if (f.n[2] < -0.999 && std::fabs (f.p[0][2]) < 1e-9)
			{
				foot += f.area;
				EXPECT_EQ (f.matter, Matter::Rubble);
			}
		EXPECT_NEAR (foot, 0.9 * (10.0 - 3.0 * 2.6), 1e-5);
	}
	EXPECT_NEAR (OuterArea (Wall (open + " sousToit = 6 m\n"), Matter::Rubble), 20.0, 1e-4);

	const auto message = [] (const std::string &keys) { return RefusalOf ([&] { Wall (keys); }).message; };
	const auto has = [] (const std::string &text, const char *motif) { return text.find (motif) != std::string::npos; };
	EXPECT_EQ (message (open), "");
	EXPECT_TRUE (has (message (" arcadesOuvertes = 1 1\n"), "donne sans arcades"));
	EXPECT_EQ (message (kArcades + " arcadesOuvertes = 0 1\n"), "");
	EXPECT_TRUE (has (message (kArcades + " arcadesOuvertes = 1 1\n"), "seuil est hors du pied"));
	EXPECT_TRUE (has (message (open + " largeurPortail = 0.3 m\n hauteurPortail = 2 m\n ressauts = 0 1\n ressaut = 0.2 m\n"), "portail et arcades au pied"));
	EXPECT_TRUE (has (message (" arcades = polygone u [3, 5] h [0, 0] m\n largeurArcade = 2 m\n hauteurArcade = 3 m\n arcadesOuvertes = 1 1\n"), "trop resserre"));
}

// Sur la partie spherique d'un chapiteau, au-dessus de `foot` : plus grand angle entre deux faces voisines, et entre une face et la
// normale de la sphere en son milieu, en degres.
struct SphereFolds
{
	unsigned faces = 0;
	double   fold = 0.0, normal = 0.0;
};
SphereFolds SphereFoldsOf (const Model &m, const rc::V3 &centre, double radius, double foot)
{
	const auto angle = [] (const rc::V3 &a, const rc::V3 &b) { return std::acos (std::clamp (rc::Dot (a, b) / std::sqrt (rc::Dot (a, a) * rc::Dot (b, b)), -1.0, 1.0)) * 180.0 / 3.14159265358979323846; };
	SphereFolds folds;
	std::map<std::array<std::array<long, 3>, 2>, rc::V3> edges;
	for (const Facet &f : m.facets)
	{
		const bool on = std::all_of (f.p.begin (), f.p.end (), [&] (const rc::V3 &p) {
			const rc::V3 d = rc::Sub (p, centre);
			return p[2] > foot - 1e-5 && std::fabs (std::sqrt (rc::Dot (d, d)) - radius) < 1e-4;
		});
		if (!on || std::max ({std::fabs (f.n[0]), std::fabs (f.n[1]), std::fabs (f.n[2])}) > 1.0 - 1e-6)
			continue;
		++folds.faces;
		rc::V3 out = {-centre[0], -centre[1], -centre[2]};
		for (const rc::V3 &p : f.p)
			for (int k = 0; k < 3; ++k)
				out[k] += p[k] / 3.0;
		folds.normal = std::max (folds.normal, angle (out, f.n));
		for (int k = 0; k < 3; ++k)
		{
			std::array<std::array<long, 3>, 2> edge;
			for (int end = 0; end < 2; ++end)
				for (int axis = 0; axis < 3; ++axis)
					edge[end][axis] = std::lround (f.p[(k + end) % 3][axis] * 2e4);
			if (edge[1] < edge[0])
				std::swap (edge[0], edge[1]);
			if (const auto [at, added] = edges.emplace (edge, f.n); !added)
				folds.fold = std::max (folds.fold, angle (at->second, f.n));
		}
	}
	return folds;
}

// Chapiteau cubique : un de dont une sphere, qui passe par ses quatre angles, arrondit le dessous.
TEST (TEST_cgarchi_romanesque_basilica, a_cushion_capital_is_a_cube_rounded_by_a_sphere)
{
	const auto capital = [] (const std::string &half, const std::string &head, int segments) {
		return rc::ModelOf (sg::LoadRomanGrammar ("grammar essai/v2\nuses roman\naxiom A\nA --> roman.cubique(\"pierre_taillee\") {\n x = 3 m\n y = -2 m\n astragale = polygone u [0.42, 0.44, 0.4] h [1, 1.03, 1.1] m\n"
		                                          " demiCote = " + half + " m\n tete = " + head + " m\n segments = " + std::to_string (segments) + " 1\n}\n", "essai"), {});
	};
	const double radius = 0.5 * std::sqrt (2.0), centre = 1.1 + std::sqrt (0.5 - 0.16);
	for (const int segments : {32, 96, 200})
	{
		const Model m = capital ("0.5", "1.8", segments);
		ASSERT_EQ (m.pieces.size (), 1u);
		const rc::Piece &p = m.pieces[0];
		EXPECT_EQ (rc::Defect (p), "") << segments;
		std::size_t corners = 0;
		double tip = 1e9, off = 0.0;
		for (const rc::V3 &v : p.v)
		{
			const double u = std::fabs (v[0] - 3.0), w = std::fabs (v[1] + 2.0);
			EXPECT_LT (std::max (u, w), 0.5 + 1e-6);
			if (v[2] < 1.1 - 1e-6)
				continue;
			if (std::max (u, w) > 0.5 - 1e-6)
				tip = std::min (tip, v[2]);
			corners += std::min (u, w) > 0.5 - 1e-6 ? 1 : 0;
			if (v[2] < 1.8 - 1e-6)
				off = std::max (off, std::fabs (std::sqrt (u * u + w * w + (v[2] - centre) * (v[2] - centre)) - radius));
		}
		EXPECT_EQ (corners, 8u);
		EXPECT_NEAR (tip, centre - 0.5, 1e-5);   // ecusson demi-circulaire
		EXPECT_LT (off, 1e-5);
		// Sur la sphere, deux faces voisines se suivent sans pli, bien sous les 22 degres du lissage de la page, et chacune a sa normale.
		const SphereFolds folds = SphereFoldsOf (m, {3.0, -2.0, centre}, radius, 1.1);
		EXPECT_GT (folds.faces, 4u * static_cast<unsigned> (segments));
		EXPECT_LT (folds.fold, segments == 32 ? 15.0 : 6.5) << segments;
		EXPECT_LT (folds.normal, 5.5) << segments;
		// Faces planes verticales : quatre ecussons et leur de.
		double flat = 0.0;
		for (const Facet &f : m.facets)
			flat += std::fabs (f.n[2]) < 1e-9 && std::max (std::fabs (f.n[0]), std::fabs (f.n[1])) > 1.0 - 1e-9 ? f.area : 0.0;
		const double half = 0.5 * 3.14159265358979323846 * 0.25 + (1.8 - centre);
		EXPECT_LT (flat, 4.0 * half + 1e-6);
		EXPECT_GT (flat, 4.0 * half * (segments == 32 ? 0.965 : segments == 96 ? 0.994 : 0.997));
	}
	const auto message = [&] (const char *half, const char *head) { return RefusalOf ([&] { capital (half, head, 32); }).message; };
	EXPECT_EQ (message ("0.5", "1.7"), "");
	EXPECT_NE (message ("0.5", "1.68").find ("trop bas pour son de"), std::string::npos) << message ("0.5", "1.68");
	EXPECT_NE (message ("0.4", "1.8").find ("plus etroit que lui"), std::string::npos);
}

// --- colonnes, plafond et cadres ---

// Cotes des deux modeles regionaux, lues sur le maillage, et leurs sources : § 18.7 et suivant du README roman, ou planche.
TEST (TEST_cgarchi_romanesque_basilica, the_regional_models_keep_the_measures_of_their_sources)
{
	struct Measure
	{
		const char *what;
		double      seen, source, slack;
	};
	const auto measures = [] (const Model &m, bool florence) {
		const std::vector<rc::Piece> turned = Of (m.pieces, rc::kTurned), slabs = Of (m.pieces, rc::kCourse), capitals = Of (m.pieces, florence ? rc::kCapital : "roman.cubique");
		const Box nave = BoxOf (m.pieces[kSouthNave]), aisle = BoxOf (m.pieces[kSouthAisle]), shaft = BoxOf (turned.at (1)), base = BoxOf (turned.at (0)), capital = BoxOf (capitals.at (0)), slab = BoxOf (slabs.at (0));
		const Box plinth = BoxOf (Of (m.pieces, "roman.boite").at (2));
		// Intrados d'une arcade et jour d'une fenetre haute, au nu exterieur du mur sud.
		const double bay = m.values.at ("travee");
		const auto near = [&] (double z0, double z1) {
			return BoxWhere (m.pieces[kSouthNave], [&] (const rc::V3 &v) { return Near (v[1], nave.lo[1]) && std::fabs (v[0] - (florence ? 0.0 : bay / 2.0)) < bay / 2.0 - 0.1 && v[2] > z0 && v[2] < z1; });
		};
		const Box arch = near (3.0, florence ? 7.5 : 9.0), window = near (florence ? 9.3 : 13.45, florence ? 11.5 : 17.0);
		const Box lean = BoxOf (Of (m.pieces, "roman.prisme")[1]);
		std::vector<Measure> all = {
			{"vide de la nef", -2.0 * nave.hi[1], florence ? 5.9 : 7.7, 0.01},
			{"vide du bas-cote", nave.lo[1] - aisle.hi[1], florence ? 2.9 : 4.0, 0.01},
			{"largeur hors oeuvre", -2.0 * aisle.lo[1], florence ? 13.9 : 20.3, florence ? 0.02 : 0.25},
			{"imposte des arcades", slab.hi[2], florence ? 5.2 : 6.3, 0.01},
			{"clef des arcades", arch.hi[2], florence ? 6.8 : 8.2, 0.02},
			{"largeur d'une arcade", arch.hi[0] - arch.lo[0], florence ? 2.85 : 3.46, 0.05},
			{"fut au pied", shaft.hi[0] - shaft.lo[0], florence ? 0.6 : 0.9, 0.01},
			{"hauteur du fut", shaft.hi[2] - shaft.lo[2], florence ? 4.1 : 4.5, 0.06},
			{"chapiteau et tailloir", slab.hi[2] - capital.lo[2], florence ? 0.78 : 1.1, 0.01},
			{"largeur du tailloir", slab.hi[0] - slab.lo[0], florence ? 0.94 : 1.3, 0.02},
			{"largeur du chapiteau", capital.hi[0] - capital.lo[0], florence ? 0.79 : 1.07, 0.04},
			{"plinthe et base", base.hi[2], florence ? 0.3 : 0.73, 0.02},
			{"largeur de la plinthe", plinth.hi[0] - plinth.lo[0], florence ? 0.8 : 1.39, 0.02},
			{"appui des fenetres hautes", window.lo[2], florence ? 9.4 : 13.5, 0.01},
			{"sommet des fenetres hautes", window.hi[2], florence ? 11.15 : 16.4, 0.03},
			{"egout du bas-cote, sur la tuile", lean.lo[2] + 0.2, florence ? 7.7 : 9.55, 0.15},
			{"toit contre la nef", lean.hi[2], florence ? 9.0 : 13.4, 0.15},
		};
		if (!florence)
		{
			const Box ceiling = BoxOf (Of (m.pieces, "roman.prisme").back ());
			all.push_back ({"plafond", ceiling.lo[2], 17.9, 0.18});
		}
		return all;
	};
	for (const bool florence : {true, false})
	{
		const Model m = ModelOf (florence ? kSantiApostoli : kPaulinzella);
		for (const Measure &e : measures (m, florence))
			EXPECT_NEAR (e.seen, e.source, e.slack) << (florence ? "Santi Apostoli, " : "Paulinzella, ") << e.what;
		EXPECT_EQ (Of (m.pieces, florence ? rc::kCapital : "roman.cubique").size (), florence ? 12u : 14u);
		EXPECT_EQ (FramePosts (m), florence ? 0u : 18u);
	}
	// Une arcade sans surhaussement manque la clef de la source.
	sg::GrammarParameters round = kSantiApostoli;
	round["surhaussement"] = "0";
	std::size_t wrong = 0;
	for (const Measure &e : measures (ModelOf (round), true))
		wrong += std::fabs (e.seen - e.source) > e.slack ? 1 : 0;
	EXPECT_EQ (wrong, 1u);
}

TEST (TEST_cgarchi_romanesque_basilica, every_column_stands_and_leaves_its_arcades_open)
{
	std::vector<sg::GrammarParameters> cases = {{{"supports", "colonnes"}}, {{"supports", "colonnes"}, {"chapiteau", "cubique"}, {"travees", "2"}}, {{"supports", "colonnes"}, {"imposte", "0.01"}, {"colonne", "0.5"}},
	                                            {{"supports", "colonnes"}, {"imposte", "0.045"}, {"cadres", "oui"}, {"travees", "8"}}};   // nu des tailloirs dans celui des montants
	for (const sg::GrammarParameters &params : kSettings)
		cases.push_back (params);
	std::size_t columned = 0;
	for (const sg::GrammarParameters &params : cases)
	{
		const Model m = ModelOf (params);
		EXPECT_EQ (ArcadesStopped (m), 0u) << Text (params);
		if (m.choices.at ("supports") != "colonnes")
			continue;
		++columned;
		EXPECT_EQ (ColumnFaults (m), "") << Text (params);
		for (const rc::Piece &p : m.pieces)
			EXPECT_EQ (rc::Defect (p), "") << p.terminal << " " << Text (params);
		EXPECT_LT (rc::CoplanarOverlap (m.pieces), 1e-3) << Text (params);
	}
	EXPECT_EQ (columned, 8u);

	// Les controles voient un fut raccourci, une colonne avancee, et une colonne poussee dans l'arcade.
	const Model good = ModelOf ({{"supports", "colonnes"}});
	std::vector<std::size_t> shafts;
	for (std::size_t i = 0; i < good.pieces.size (); ++i)
		if (good.pieces[i].terminal == rc::kCapital)
			shafts.push_back (i - 1);
	Model shortened = good, forward = good, pushed = good;
	for (rc::V3 &v : shortened.pieces[shafts[0]].v)
		v[2] -= v[2] > 2.0 ? 0.01 : 0.0;
	EXPECT_NE (ColumnFaults (shortened).find ("au-dessus du vide"), std::string::npos);
	for (std::size_t k = shafts[0] - 2; k <= shafts[0] + 2; ++k)
		for (rc::V3 &v : forward.pieces[k].v)
			v[1] += 0.02;
	EXPECT_NE (ColumnFaults (forward).find ("hors de la file"), std::string::npos);
	std::size_t first = 0;
	for (std::size_t i = 0; i < shafts[0]; ++i)
		first += pushed.pieces[i].f.size ();
	for (std::size_t f = first; f < first + pushed.pieces[shafts[0]].f.size (); ++f)
		for (rc::V3 &v : pushed.facets[f].p)
			v[0] += 1.0;
	EXPECT_GT (ArcadesStopped (pushed), 10u);
}

// Plafond : ses rives sont dans les murs, son dessus dans les entraits ; il cache la charpente vue du sol et laisse les fenetres libres.
TEST (TEST_cgarchi_romanesque_basilica, the_flat_ceiling_hides_the_roof_framing)
{
	const Model m = ModelOf (kPaulinzella);
	const Dims d (m);
	const Box ceiling = BoxOf (Of (m.pieces, "roman.prisme").back ());
	const double tie = rc::TieTop (d.RoofAt (d.yInt), d.slope) - 0.25;
	EXPECT_NEAR (ceiling.lo[1], -d.yInt - 0.05, 1e-5);
	EXPECT_NEAR (ceiling.hi[0], d.xInt + 0.05, 1e-5);
	EXPECT_NEAR (ceiling.hi[2], tie + 0.01, 1e-4);
	EXPECT_NEAR (ceiling.lo[2], tie - 0.04, 1e-4);
	for (const rc::Piece &p : rc::Timbers (m.pieces))
		if (const Box b = BoxOf (p); std::max (std::fabs (b.lo[1]), std::fabs (b.hi[1])) < d.yInt + 0.5)
			EXPECT_GT (b.lo[2], ceiling.lo[2] + 0.03);
	const rc::ClearBays clear = rc::LookThroughBays (m);
	EXPECT_EQ (clear.stopped, 0u);
	EXPECT_EQ (clear.bays, 1u + 4 * 8 + 4 + 3);
}

// --- geometrie ---

TEST (TEST_cgarchi_romanesque_basilica, every_piece_is_closed)
{
	// 50 pieces de maconnerie et de couverture ; nef : 4 fermes de 9 pieces, faitage, 4 pannes,
	// 104 chevrons ; par bas-cote : 4 demi-fermes de 5 pieces, muraillere, 2 pannes, 52 chevrons ;
	// 40 tuiles faitieres. Sanctuaire : son sol et une marche devant lui.
	EXPECT_EQ (Derive ({{"charpente", "non"}, {"faitieres", "non"}, {"marches", "0"}}).size (), 50u);
	EXPECT_EQ (Derive ({}).size (), 50u + 145 + 2 * 75 + 40 + 2);
	for (const sg::GrammarParameters &params : kSettings)
	{
		const std::vector<rc::Piece> pieces = Derive (params);
		for (std::size_t i = 0; i < pieces.size (); ++i)
			EXPECT_EQ (rc::Defect (pieces[i]), "") << i << " " << pieces[i].terminal << " " << Text (params);
	}
	rc::Piece open = Derive ({})[kSouthNave];
	open.f.pop_back ();
	EXPECT_NE (rc::Defect (open), "");
}

TEST (TEST_cgarchi_romanesque_basilica, no_two_pieces_show_overlapping_coplanar_faces)
{
	for (const sg::GrammarParameters &params : kSettings)
		EXPECT_LT (rc::CoplanarOverlap (Derive (params)), 1e-3) << Text (params);

	// Le controle voit un dosseret double, et un tailloir ramene au nu de la pile.
	std::vector<rc::Piece> twice = Derive ({});
	twice.push_back (twice[kFirstBlock]);
	EXPECT_GT (rc::CoplanarOverlap (twice), 1.0);
	std::vector<rc::Piece> flush = Derive ({{"dosseret", "0"}});
	for (rc::V3 &v : flush[kFirstBlock].v)
		v[1] += v[1] > -5.0 ? -0.08 : 0.08;
	EXPECT_GT (rc::CoplanarOverlap (flush), 0.1);
}

TEST (TEST_cgarchi_romanesque_basilica, the_basilica_is_symmetric_north_to_south)
{
	const auto alone = [] (const std::vector<rc::Piece> &pieces) {
		std::vector<rc::V3> v;
		for (const rc::Piece &p : pieces)
			v.insert (v.end (), p.v.begin (), p.v.end ());
		std::sort (v.begin (), v.end ());
		return std::count_if (v.begin (), v.end (), [&] (const rc::V3 &p) {
			for (auto it = std::lower_bound (v.begin (), v.end (), rc::V3 {p[0] - 1e-5, -1e9, -1e9}); it != v.end () && (*it)[0] <= p[0] + 1e-5; ++it)
				if (std::fabs ((*it)[1] + p[1]) < 1e-5 && std::fabs ((*it)[2] - p[2]) < 1e-5)
					return false;
			return true;
		});
	};
	for (const sg::GrammarParameters &params : kSettings)
		EXPECT_EQ (alone (Derive (params)), 0) << Text (params);
	std::vector<rc::Piece> moved = Derive ({});
	for (rc::V3 &v : moved[kNorthAisle].v)
		v[1] += 0.001;
	EXPECT_GT (alone (moved), 100);

	const Model m = ModelOf ({});
	const rc::Tally mirror = rc::UnmirroredMatters (m, 3e-3);
	EXPECT_GT (mirror.tested, 4000u);
	EXPECT_EQ (mirror.bad, 0u);
}

// Murs au contact du dessous des toits ; dosserets, tailloirs et contreforts
// dessous, avec 0,1 m au moins.
TEST (TEST_cgarchi_romanesque_basilica, nothing_pierces_a_roof)
{
	std::vector<sg::GrammarParameters> cases = kSettings;
	for (sg::GrammarParameters params : kSettings)
	{
		params["charpente"] = "non";
		cases.push_back (params);
	}
	// Tailloirs au plus haut sous un appentis raide : C19 a sa limite, sans charpente.
	cases.push_back ({{"pente", "1.2"}, {"dosseret", "0.5"}, {"imposte", "0.3"}, {"travee", "2.6"}, {"naissance", "9.86"}, {"hauteurBasCote", "5"},
	                  {"appuiBasCote", "3"}, {"appuiHaut", "13"}, {"hauteur", "16"}, {"fenetre", "0.6"}, {"charpente", "non"}});
	for (const sg::GrammarParameters &params : cases)
	{
		const Rise rise = RiseOf (ModelOf (params));
		EXPECT_NEAR (rise.walls, 0.0, 1e-5) << Text (params);
		EXPECT_LT (rise.blocks, -0.1 + 1e-5) << Text (params);
	}
	// Le controle voit un bloc releve de 1 m.
	Model m = ModelOf ({});
	for (rc::V3 &v : m.pieces[kFirstBlock].v)
		v[2] += 1.0;
	EXPECT_GT (RiseOf (m).blocks, 0.0);
}

// Cotes par defaut, lues sur les sommets.
TEST (TEST_cgarchi_romanesque_basilica, the_default_dimensions_are_measured_on_the_mesh)
{
	const std::vector<rc::Piece> p = Derive ({});
	Box all;
	for (const rc::Piece &piece : p)
		for (int k = 0; k < 3; ++k)
		{
			all.lo[k] = std::min (all.lo[k], BoxOf (piece).lo[k]);
			all.hi[k] = std::max (all.hi[k], BoxOf (piece).hi[k]);
		}
	const std::vector<double> bounds = {all.lo[0], all.hi[0], all.lo[1], all.hi[1], all.lo[2], all.hi[2]};
	const std::vector<double> expected = {-14.4, 18.8, -11.0, 11.0, -0.2, 18.86 + 0.17 * 0.475};   // faitieres : 0,475 demi-largeur au-dessus du faite
	for (std::size_t i = 0; i < expected.size (); ++i)
		EXPECT_NEAR (bounds[i], expected[i], 1e-5) << i;

	// Mur de nef : 5 travees de 5,2 m, nu interieur a 4,5 m, 16,5 m sous le toit.
	const Box nave = BoxOf (p[kSouthNave]), aisle = BoxOf (p[kSouthAisle]);
	EXPECT_NEAR (nave.lo[0], -13.0, 1e-5);
	EXPECT_NEAR (nave.lo[1], -5.4, 1e-5);
	EXPECT_NEAR (nave.hi[1], -4.5, 1e-5);
	EXPECT_NEAR (nave.hi[2], 16.86, 1e-5);
	EXPECT_NEAR (aisle.lo[1], -10.5, 1e-5);
	EXPECT_NEAR (aisle.hi[1], -9.6, 1e-5);

	// Toits : faite, puis appentis a 8,44 m au nu du mur de nef ; solin au-dessus.
	const std::vector<rc::Piece> roofs = Of (p, "roman.prisme");
	ASSERT_EQ (roofs.size (), 5u);
	EXPECT_NEAR (BoxOf (roofs[1]).hi[1], -5.4, 1e-5);
	EXPECT_NEAR (BoxOf (roofs[1]).lo[1], -10.9, 1e-5);
	EXPECT_NEAR (BoxOf (roofs[1]).hi[2], 8.64, 1e-5);
	EXPECT_NEAR (BoxWhere (roofs[1], [] (const rc::V3 &v) { return Near (v[1], -5.4); }).lo[2], 8.44, 1e-5);
	EXPECT_NEAR (BoxOf (roofs[2]).lo[1], -5.52, 1e-5);
	EXPECT_NEAR (BoxOf (roofs[2]).hi[1], -5.35, 1e-5);

	// Arc triomphal de 6,5 m, abside de 4,4 m de rayon dehors.
	const Box arch = BoxWhere (p[kEast], [] (const rc::V3 &v) { return Near (v[0], 13.0) && std::fabs (v[1]) < 3.4 && v[2] < 10.0; });
	EXPECT_NEAR (arch.hi[1] - arch.lo[1], 6.5, 1e-5);
	EXPECT_NEAR (arch.hi[2], 9.25, 1e-5);
	EXPECT_NEAR (BoxOf (p[kApse]).hi[0], 13.9 + 4.4, 1e-5);
}

// Coupe des basiliques du Beauvaisis : entraits a 1,75 fois la largeur de la nef au moins, murs de la nef hauts de
// 2,4 a 2,8 fois ceux des bas-cotes.
TEST (TEST_cgarchi_romanesque_basilica, the_section_has_the_proportions_of_the_beauvaisis)
{
	struct Section
	{
		double ridge = 0.0, ties = 0.0, walls = 0.0;
		bool Tall () const { return ties >= 1.75 && walls >= 2.4 && walls <= 2.8; }
	};
	const auto measured = [] (const sg::GrammarParameters &params) {
		const std::vector<rc::Piece> p = Derive (params);
		const double width = BoxOf (p[kNorthNave]).lo[1] - BoxOf (p[kSouthNave]).hi[1];
		const auto face = [&p] (std::size_t i, double y) { return BoxWhere (p[i], [y] (const rc::V3 &v) { return Near (v[1], y); }).hi[2]; };
		return Section {BoxOf (Of (p, "roman.prisme")[0]).hi[2], BoxOf (rc::Timbers (p)[0]).lo[2] / width, face (kNorthNave, 5.4) / face (kNorthAisle, 10.5)};
	};
	const Section section = measured ({});
	EXPECT_NEAR (section.ridge, 18.86, 0.01);
	EXPECT_TRUE (section.Tall ()) << section.ties << " " << section.walls;
	const Section low = measured (OnLowNave ({}));
	EXPECT_FALSE (low.Tall ());
	EXPECT_LT (low.ties, 1.75);
	EXPECT_LT (low.walls, 2.4);
}

// Marches de 0,16 x 0,32 m devant l'arc triomphal, et sol de l'abside a leur hauteur, d'un mur a l'autre ; le reste de
// l'edifice n'en depend pas.
TEST (TEST_cgarchi_romanesque_basilica, the_sanctuary_floor_is_raised_by_its_steps)
{
	const std::vector<rc::Piece> level = Derive ({{"marches", "0"}});
	for (int steps = 0; steps <= 3; ++steps)
		for (const char *segments : {"32", "96"})
		{
			SCOPED_TRACE (std::to_string (steps) + " marches, segments " + segments);
			const Model m = ModelOf ({{"marches", std::to_string (steps)}, {"segments", segments}});
			EXPECT_EQ (rc::PavingPieces (m), static_cast<std::size_t> (steps));
			// Arc de 3,25 m de rayon, abside de 3,5 m.
			const rc::SanctuaryFloor floor = rc::SanctuaryFloorOf (m, 11.0, 13.0 + 0.05 + 0.32 * std::max (0, steps - 1), 13.9 + 3.49, 3.5,
			                                                      [] (double x, double y) { return x < 13.9 ? std::fabs (y) < 3.25 : std::hypot (x - 13.9, y) < 3.5; });
			ASSERT_EQ (floor.rises.size (), static_cast<std::size_t> (steps));
			for (const double rise : floor.rises)
				EXPECT_NEAR (rise, 0.16, 1e-5);
			for (const double tread : floor.treads)
				EXPECT_NEAR (tread, 0.32, 3e-3);
			EXPECT_NEAR (floor.level, 0.16 * steps, 1e-5);
			EXPECT_GT (floor.tested, 1000u);
			EXPECT_EQ (floor.low, 0u);
			EXPECT_EQ (rc::UnmirroredMatters (m, 3e-3).bad, 0u);
			EXPECT_LT (rc::CoplanarOverlap (m.pieces), 1e-3);
		}
	std::vector<rc::Piece> raised = Derive ({});
	raised.erase (std::remove_if (raised.begin (), raised.end (), [] (const rc::Piece &p) { return p.terminal == rc::kCourse; }), raised.end ());
	ASSERT_EQ (raised.size (), level.size ());
	for (std::size_t i = 0; i < level.size (); ++i)
		EXPECT_TRUE (raised[i].v == level[i].v && raised[i].f == level[i].f) << i;
	EXPECT_EQ (RefusalOf ({{"marches", "3"}, {"hauteurAbside", "2.3"}, {"fenetresAbside", "0"}}).subject, "marches");
}

// Linteau et tympan, a la demande : poses dans l'ouverture, jointifs, au-dessus du passage ; les vantaux se ferment dessous. Omis si
// le passage serait plus bas que 1,9 m.
TEST (TEST_cgarchi_romanesque_basilica, the_tympanum_closes_the_portal_arch)
{
	EXPECT_EQ (Basilica::Settings ().tympanum, 1);
	EXPECT_EQ (Of (Derive ({}), rc::kTympanum).size (), 0u);
	for (const char *leaves : {"non", "ouverts", "fermes"})
		for (const sg::GrammarParameters &more : {sg::GrammarParameters {}, {{"ressauts", "0"}}, {{"ressauts", "3"}, {"portail", "2.6"}, {"segments", "32"}}, {{"epaisseur", "0.7"}}})
		{
			sg::GrammarParameters params = more;
			params["tympan"] = "oui";
			params["vantaux"] = leaves;
			SCOPED_TRACE (Text (params));
			const Model m = ModelOf (params);
			EXPECT_EQ (Of (m.pieces, rc::kLintel).size (), 1u);
			EXPECT_EQ (Of (m.pieces, rc::kTympanum).size (), 1u);
			const rc::PortalFaults faults = rc::PortalFaultsOf (rc::StructureOf (m));
			EXPECT_EQ (faults.pieces, 2u);
			EXPECT_EQ (faults.Bad (), 0u) << faults.Text ();
			const rc::ClearBays clear = rc::LookThroughBays (m);
			EXPECT_GT (clear.tympanumRays, 20u);
			EXPECT_EQ (clear.tympanumLeaks + clear.portalStopped + clear.wayStopped + clear.leafLeaks, 0u);
			EXPECT_NEAR (clear.headroom, 1.5 * m.values.at ("portail"), 1e-4);
			const rc::FittingFaults fittings = rc::FittingFaultsOf (m);
			EXPECT_EQ (fittings.Bad (), 0u) << fittings.Text ();
			EXPECT_LT (rc::CoplanarOverlap (m.pieces), 1e-3);
		}
	EXPECT_EQ (Of (Derive ({{"tympan", "oui"}, {"portail", "1.2"}}), rc::kTympanum).size (), 0u);
	const Model m = ModelOf ({{"tympan", "oui"}});
	EXPECT_GT (rc::PortalFaultsOf (rc::WithMoved (m, rc::kTympanum, [] (rc::V3 p) { p[2] += 0.1; return p; })).Bad (), 0u);
}

// --- charpente ---

// Cotes par defaut : entraits, dosserets qui les portent, pannes et murailleres.
TEST (TEST_cgarchi_romanesque_basilica, the_default_roof_framing_is_measured_on_the_mesh)
{
	const std::vector<rc::Piece> p = Derive ({}), t = rc::Timbers (p);
	ASSERT_EQ (t.size (), 145u + 2 * 75);
	const double s = std::sqrt (1.16), high = 16.86 - 0.52 * s, low = 6.76 - 0.52 * s;
	for (std::size_t k = 0; k < 4; ++k)
	{
		const Box beam = BoxOf (t[9 * k]);
		EXPECT_NEAR ((beam.lo[0] + beam.hi[0]) / 2.0, 5.2 * (static_cast<double> (k) - 1.5), 1e-5);
		EXPECT_NEAR (beam.hi[1], 4.8, 1e-5);
		EXPECT_NEAR (beam.hi[2], high, 1e-5);
		EXPECT_NEAR (beam.hi[2], 16.29994, 1e-5);
		EXPECT_NEAR (beam.lo[2], high - 0.25, 1e-5);
		// Bas-cotes : demi-fermes, du mur de nef au mur de bas-cote.
		for (const std::size_t first : {std::size_t {145}, std::size_t {145 + 75}})
		{
			const Box half = BoxOf (t[first + 5 * k]), rafter = BoxOf (t[first + 5 * k + 1]);
			const bool south = first == 145;
			EXPECT_NEAR (south ? -half.hi[1] : half.lo[1], 5.1, 1e-5);
			EXPECT_NEAR (south ? -half.lo[1] : half.hi[1], 9.9, 1e-5);
			EXPECT_NEAR (half.hi[2], low, 1e-5);
			EXPECT_NEAR (half.hi[2], 6.19994, 1e-5);
			EXPECT_NEAR (rafter.hi[2], 8.44 + 0.27 * 0.4 - 0.32 * s, 1e-5);
		}
	}
	// Dosserets : dessus au contact des entraits, dans l'axe des fermes.
	const std::vector<rc::Piece> blocks = Of (p, "roman.boite");
	for (std::size_t k = 0; k < 8; ++k)
	{
		EXPECT_NEAR (BoxOf (blocks[3 * k]).hi[2], high - 0.25, 1e-5) << k;
		EXPECT_NEAR (BoxOf (blocks[3 * k + 1]).hi[2], low - 0.25, 1e-5) << k;
	}
	const std::vector<rc::Piece> bare = Of (Derive ({{"charpente", "non"}}), "roman.boite");
	EXPECT_NEAR (BoxOf (bare[0]).hi[2], 16.3, 1e-5);
	EXPECT_NEAR (BoxOf (bare[1]).hi[2], 8.44 - 0.06 - 0.2, 1e-5);
	// Muraillere sud, puis deux pannes aux tiers des 4,2 m.
	const Box plate = BoxOf (t[145 + 20]);
	EXPECT_NEAR (plate.hi[1], -5.35, 1e-5);
	EXPECT_NEAR (plate.lo[1], -5.55, 1e-5);
	EXPECT_NEAR (plate.lo[2], 8.44 - 0.06 - 0.12 * s - 0.12, 1e-5);
	for (const int k : {1, 2})
	{
		const Box purlin = BoxOf (t[145 + 20 + static_cast<std::size_t> (k)]);
		EXPECT_NEAR ((purlin.lo[1] + purlin.hi[1]) / 2.0, -5.4 - 1.4 * k, 1e-5);
		EXPECT_NEAR (purlin.hi[0], 13.3, 1e-5);
	}
	// Faitage, pannes et murailleres : pris de 0,30 m dans la facade et dans le mur est.
	std::size_t beams = 0;
	for (const rc::Piece &piece : t)
	{
		const Box b = BoxOf (piece);
		if (b.hi[0] - b.lo[0] < 1.0)
			continue;
		++beams;
		EXPECT_NEAR (b.lo[0], -13.3, 1e-5);
		EXPECT_NEAR (b.hi[0], 13.3, 1e-5);
	}
	EXPECT_EQ (beams, 5u + 2 * 3);
	// Chevrons du bas-cote sud : du mur de nef a 8 cm de l'egout.
	const Box rafter = BoxOf (t[145 + 75 - 1]);
	EXPECT_NEAR (rafter.hi[1], -5.36, 1e-5);
	EXPECT_NEAR (rafter.lo[1], -10.82, 1e-5);
	// Bas-cote de moins de 3 m : une seule panne, une chantignole par demi-ferme.
	EXPECT_EQ (rc::Timbers (Derive ({{"basCote", "2.9"}})).size (), 145u + 2 * (4 * 4 + 1 + 1 + 52));
}

// Aucun bois au-dessus d'un toit, dehors, dans une baie, ni dans la nef sous ses entraits.
TEST (TEST_cgarchi_romanesque_basilica, the_timbers_stay_under_the_roofs_and_out_of_the_bays)
{
	std::vector<sg::GrammarParameters> cases = kSettings;
	cases.push_back ({{"pente", "1.2"}, {"appuiHaut", "13"}, {"hauteur", "17"}});
	cases.push_back ({{"epaisseur", "0.5"}, {"ressauts", "0"}, {"basCote", "2"}});
	// Arcades a 0,1 m de la muraillere ; tailloirs a 0,1 m des entraits ; fenetres au ras des bois.
	cases.push_back ({{"dosseret", "0"}, {"imposte", "0"}, {"naissance", "5.98"}});
	cases.push_back ({{"naissance", "5.84"}});
	cases.push_back ({{"naissance", "5.9"}, {"imposte", "0"}});   // pas de tailloir
	cases.push_back ({{"pente", "0.8"}, {"naissance", "6.9"}, {"travee", "6"}, {"appuiHaut", "11.1"}, {"hauteur", "14.1"}, {"elancement", "2.4"}, {"ressauts", "1"}});   // tailloirs entre entraits et arbaletriers
	cases.push_back ({{"travee", "2"}, {"pile", "0.7"}, {"dosseret", "0"}, {"saillie", "0"}, {"fenetre", "0.95"}, {"appuiBasCote", "3.2"}});
	for (const sg::GrammarParameters &params : cases)
	{
		const Model m = ModelOf (params);
		const rc::TimberFaults faults = rc::FaultsOf (m, ShellOf (m));
		EXPECT_GT (faults.tested, 10000u) << Text (params);
		EXPECT_EQ (faults.above, 0u) << Text (params);
		EXPECT_EQ (faults.outside, 0u) << Text (params);
		EXPECT_EQ (faults.bared, 0u) << Text (params);
		EXPECT_EQ (faults.low, 0u) << Text (params);
		EXPECT_EQ (rc::NearBays (m, ShellOf (m), kKeptReach, 0.1), 0u) << Text (params);
		EXPECT_EQ (rc::Unsupported (m), std::vector<std::size_t> ()) << Text (params);
	}
	// Le controle voit des bois releves, ecartes de l'axe, et amenes devant les fenetres.
	const Model m = ModelOf ({});
	const rc::Shell shell = ShellOf (m);
	EXPECT_GT (rc::FaultsOf (rc::WithTimbers (m, [] (rc::V3 p) { p[2] += 0.05; return p; }), shell).above, 100u);
	EXPECT_GT (rc::FaultsOf (rc::WithTimbers (m, [] (rc::V3 p) { p[1] *= 1.1; return p; }), shell).outside, 100u);
	EXPECT_GT (rc::FaultsOf (rc::WithTimbers (m, [] (rc::V3 p) { p[0] += 2.6; p[2] -= 1.0; return p; }), shell).bared, 10u);
}

// Contrefiche : de l'angle de l'entrait et du mur de nef au tiers de l'arbaletrier, prise dans l'un et dans l'autre.
TEST (TEST_cgarchi_romanesque_basilica, every_half_truss_has_its_strut)
{
	std::vector<sg::GrammarParameters> cases = kSettings;
	cases.push_back ({{"pente", "1.2"}, {"appuiHaut", "13"}, {"hauteur", "17"}});
	cases.push_back ({{"pente", "1.2"}, {"appuiHaut", "18"}, {"hauteur", "25"}, {"basCote", "8"}});
	cases.push_back ({{"pente", "0.2"}, {"appuiHaut", "8.6"}, {"basCote", "8"}});
	cases.push_back ({{"pente", "0.2"}, {"appuiHaut", "8.2"}, {"basCote", "3"}});     // 0,6 m juste sous l'arbaletrier
	cases.push_back ({{"basCote", "1.5"}, {"epaisseur", "0.5"}, {"ressauts", "0"}, {"fenetre", "0.5"}});
	cases.push_back ({{"travee", "2.6"}, {"travees", "12"}, {"pile", "0.8"}, {"naissance", "5.4"}, {"ebrasement", "1.2"}, {"segments", "32"}});
	cases.push_back ({{"vantaux", "ouverts"}, {"vitrages", "oui"}, {"corniche", "oui"}, {"bandeaux", "oui"}, {"encadrements", "oui"}, {"appuiBasCote", "3.2"}});
	const sg::GrammarParameters between = {{"pente", "0.8"}, {"naissance", "6.9"}, {"travee", "6"}, {"appuiHaut", "11.1"}, {"hauteur", "14.1"}, {"elancement", "2.4"}, {"ressauts", "1"}};   // tailloirs entre les bois
	cases.push_back (between);
	cases.push_back ({{"pente", "0.8"}, {"naissance", "6.9"}, {"travee", "6"}, {"appuiHaut", "11.1"}, {"hauteur", "14.1"}, {"elancement", "2.4"}, {"ressauts", "1"}, {"imposte", "0"}});
	// Tailloir qui prend plus du tiers de la portee : la course minimale de la contrefiche joue.
	const sg::GrammarParameters stub = {{"pente", "0.55"}, {"basCote", "1.5"}, {"imposte", "0.08"}, {"dosseret", "0.5"}, {"naissance", "6.7"}, {"travee", "2"}, {"pile", "1"}, {"ressauts", "1"},
	                                    {"appuiHaut", "8.9"}, {"hauteur", "12.3"}, {"fenetre", "0.3"}, {"travees", "3"}};
	cases.push_back (stub);
	for (const sg::GrammarParameters &params : cases)
	{
		const Model m = ModelOf (params);
		const StrutFaults faults = StrutFaultsOf (m);
		EXPECT_EQ (faults.Bad (), 0u) << faults.Text () << Text (params);
		EXPECT_EQ (faults.ties, 2u * static_cast<unsigned> (m.values.at ("travees") - 0.5)) << Text (params);
		EXPECT_EQ (faults.struts, faults.ties) << Text (params);
	}
	// Moins de 0,6 m entre l'entrait et l'arbaletrier : aucune, d'aucun cote.
	for (const sg::GrammarParameters &params : std::vector<sg::GrammarParameters> {{{"pente", "0.2"}, {"appuiHaut", "8.2"}, {"basCote", "2.9"}}, {{"pente", "0.35"}, {"basCote", "1.6"}, {"fenetre", "0.5"}}})
	{
		const StrutFaults faults = StrutFaultsOf (ModelOf (params));
		EXPECT_EQ (faults.struts, 0u) << Text (params);
		EXPECT_EQ (faults.Bad (), 0u) << faults.Text () << Text (params);
	}

	// Cotes par defaut, au sud : 0,16 m x 0,18 m ; portee 4,2 m, 1,68 m du dessus de l'entrait a l'arbaletrier au nu du mur.
	const std::vector<rc::Piece> t = rc::Timbers (Derive ({}));
	const Box strut = BoxOf (t[145 + 2]);
	const double top = 6.76 - 0.52 * std::sqrt (1.16);
	EXPECT_NEAR (strut.hi[0] - strut.lo[0], 0.18, 1e-5);
	EXPECT_NEAR (strut.lo[2], top - 0.05, 1e-5);                       // tenon dans l'entrait
	EXPECT_NEAR (strut.hi[1], -5.4 + 0.05 * 1.4 / 1.12, 1e-5);         // 1,40 m vers le bas-cote pour 1,12 m de montee : 38,7 degres
	EXPECT_EQ (Of (Derive ({}), rc::kTimber)[145 + 2].f.size (), 12u);

	// Course minimale : la face haute va de 0,68 m du nu du mur, dessus de l'entrait, a 0,88 m, 0,341 m plus haut ; soit 0,395 m.
	std::size_t stubs = 0;
	const std::vector<rc::Piece> narrow = rc::Timbers (Derive (stub));
	for (const rc::Piece &p : narrow)
	{
		if (std::fabs (WidthOf (p) - 0.18) > 1e-4)
			continue;
		++stubs;
		// Dessus de l'entrait : le bout bas de la contrefiche y entre de 0,05 m.
		const double entrait = BoxOf (p).lo[2] + 0.05;
		std::size_t upper = 0, lower = 0;
		for (const rc::V3 &v : p.v)
		{
			const double e = ((std::fabs (v[1]) - 5.4 - 0.68) * 0.341 - (v[2] - entrait) * 0.2) / std::hypot (0.2, 0.341);
			upper += std::fabs (e) < 1e-5 ? 1 : 0;
			lower += std::fabs (e - 0.16) < 1e-5 ? 1 : 0;
		}
		EXPECT_EQ (upper, 4u);
		EXPECT_EQ (lower, 4u);
	}
	EXPECT_EQ (stubs, 4u);

	// Le controle voit une contrefiche montee, glissee vers le bas-cote, vers le mur, ou d'une ferme a l'autre.
	const auto moved = [] (const std::function<rc::V3 (rc::V3)> &move, const sg::GrammarParameters &params) {
		Model m = ModelOf (params);
		std::size_t first = 0;
		for (rc::Piece &p : m.pieces)
		{
			const bool strut = std::fabs (WidthOf (p) - 0.18) < 1e-4;
			for (std::size_t f = first; f < first + p.f.size () && strut; ++f)
				for (rc::V3 &v : m.facets[f].p)
					v = move (v);
			for (rc::V3 &v : p.v)
				v = strut ? move (v) : v;
			first += p.f.size ();
		}
		return StrutFaultsOf (m);
	};
	EXPECT_EQ (moved ([] (rc::V3 p) { return p; }, {}).Bad (), 0u);
	EXPECT_GT (moved ([] (rc::V3 p) { p[2] += 0.06; return p; }, {}).bared, 5u);
	EXPECT_EQ (moved ([] (rc::V3 p) { p[2] += 0.001; return p; }, {}).astray, 8u);
	EXPECT_GT (moved ([] (rc::V3 p) { p[1] -= std::copysign (0.4, p[1]); return p; }, {}).crossed, 20u);
	EXPECT_GT (moved ([] (rc::V3 p) { p[0] += 2.6; return p; }, {}).wrong, 8u);
	EXPECT_GT (moved ([] (rc::V3 p) { p[1] -= std::copysign (0.4, p[1]); return p; }, between).tight, 5u);
	EXPECT_GT (moved ([] (rc::V3 p) { p[1] -= std::copysign (0.3, p[1]); return p; }, between).crossed, 5u);
}

// Tuiles faitieres de la nef, d'une rive a l'autre ; les appentis et le demi-cone de l'abside n'ont pas de faite.
TEST (TEST_cgarchi_romanesque_basilica, the_ridge_tiles_cover_the_nave)
{
	std::vector<sg::GrammarParameters> cases = kSettings;
	cases.push_back ({{"pente", "1.2"}, {"appuiHaut", "13"}, {"hauteur", "17"}});
	cases.push_back ({{"travees", "2"}, {"travee", "2"}, {"pile", "0.7"}, {"dosseret", "0"}, {"saillie", "0"}, {"fenetre", "0.95"}, {"appuiBasCote", "3.2"}});
	for (const sg::GrammarParameters &params : cases)
	{
		const Model m = ModelOf (params);
		const rc::RidgeFaults faults = rc::RidgeFaultsOf (m);
		EXPECT_EQ (faults.Bad (), 0u) << faults.Text () << Text (params);
		EXPECT_EQ (faults.lines, 1u) << Text (params);
		EXPECT_EQ (faults.hips + faults.caps, 0u) << Text (params);
		// Les autres pieces ne dependent pas d'elles.
		sg::GrammarParameters off = params;
		off["faitieres"] = "non";
		const std::vector<rc::Piece> without = Derive (off);
		std::vector<rc::Piece> others = m.pieces;
		others.erase (std::remove_if (others.begin (), others.end (), [] (const rc::Piece &p) { return p.terminal == rc::kRidge; }), others.end ());
		ASSERT_EQ (others.size (), without.size ()) << Text (params);
		for (std::size_t i = 0; i < others.size (); ++i)
			EXPECT_TRUE (others[i].terminal == without[i].terminal && others[i].v == without[i].v && others[i].f == without[i].f) << i << " " << Text (params);
	}
	const std::vector<rc::Piece> tiles = Of (Derive ({}), rc::kRidge);
	ASSERT_EQ (tiles.size (), 40u);
	const double length = (28.3 - 0.03 - 39 * 0.015) / 40.0;
	for (std::size_t k = 0; k < tiles.size (); ++k)
	{
		const rc::RidgeTile tile = rc::RidgeTileOf (tiles[k]);
		const rc::Bounds &b = tile.whole;
		EXPECT_NEAR (b.lo[0], -14.15 + 0.015 + static_cast<double> (k) * (length + 0.015), 1e-5) << k;
		EXPECT_NEAR (b.hi[0] - b.lo[0], length, 1e-5);
		EXPECT_NEAR (tile.Width (), 0.34, 1e-5);
		EXPECT_NEAR (tile.BodyWidth (), 0.30, 1e-5);
		EXPECT_NEAR (tile.LowLip (), 0.05, 1e-5);
		EXPECT_NEAR (tile.HighLip (), 0.05, 1e-5);
		EXPECT_NEAR (b.hi[2], 18.86 + 0.17 * 0.475, 1e-5);
		EXPECT_NEAR (tile.body.hi[2], 18.86 + 0.15 * 0.475, 1e-5);
		EXPECT_EQ (tiles[k].f.size (), 60u);
	}
	EXPECT_GT (rc::RidgeFaultsOf (ModelOf ({{"faitieres", "non"}})).bare, 28.0);
	EXPECT_GT (rc::RidgeFaultsOf (rc::WithRidges (ModelOf ({}), [] (rc::V3 p) { p[2] += 0.04; return p; })).floating, 50u);
}

// Sans charpente : les memes pieces, hors du dessus des dosserets.
TEST (TEST_cgarchi_romanesque_basilica, only_the_pilasters_depend_on_the_roof_framing)
{
	std::vector<rc::Piece> with = Derive ({});
	const std::vector<rc::Piece> without = Derive ({{"charpente", "non"}});
	EXPECT_TRUE (rc::Timbers (without).empty ());
	with.erase (std::remove_if (with.begin (), with.end (), [] (const rc::Piece &p) { return p.terminal == rc::kTimber; }), with.end ());
	ASSERT_EQ (with.size (), without.size ());
	std::size_t changed = 0;
	for (std::size_t i = 0; i < without.size (); ++i)
	{
		EXPECT_EQ (with[i].f, without[i].f) << i;
		if (with[i].v == without[i].v)
			continue;
		++changed;
		EXPECT_EQ (with[i].terminal, "roman.boite") << i;
		for (int k = 0; k < 2; ++k)
			EXPECT_EQ (BoxOf (with[i]).lo[k], BoxOf (without[i]).lo[k]) << i;
		EXPECT_LT (BoxOf (with[i]).hi[2], BoxOf (without[i]).hi[2]) << i;
	}
	EXPECT_EQ (changed, 16u);   // deux par pile libre
}

// --- decor de pierre ---

// Cotes et comptes par defaut du decor, qui est a la demande.
TEST (TEST_cgarchi_romanesque_basilica, the_decor_is_measured_on_the_mesh)
{
	EXPECT_EQ (Basilica::Settings ().cornices, 1);
	EXPECT_EQ (Basilica::Settings ().stringCourses, 1);
	for (const char *terminal : {rc::kMoulding, rc::kCorbel, rc::kRing})
		EXPECT_EQ (rc::DecorCount (Derive ({}), terminal), 0u) << terminal;

	const std::vector<rc::Piece> cornice = Of (Derive ({{"corniche", "oui"}}), rc::kMoulding);
	const double secant = std::sqrt (1.16), drop = 0.12 * secant + 0.31 * 0.4 + 0.2;
	// Nef : 10 modillons par travee des bouts, 9 au milieu ; bas-cotes, entre contreforts :
	// 9 puis 8.
	const std::size_t nave = 2 * 10 + 3 * 9, aisle = 2 * 9 + 3 * 8;
	ASSERT_EQ (cornice.size (), 2 * (nave + 1) + 2 * (aisle + 1));
	for (const auto &[first, y, wall] : {std::array<double, 3> {0.0, 5.4, 16.5}, std::array<double, 3> {2.0 * (nave + 1), 10.5, 6.4}})
	{
		const Box slab = BoxOf (cornice[static_cast<std::size_t> (first)]), corbel = BoxOf (cornice[static_cast<std::size_t> (first) + 1]);
		EXPECT_NEAR (slab.lo[0], -13.9, 1e-5);
		EXPECT_NEAR (slab.hi[0], 13.9, 1e-5);
		EXPECT_NEAR (slab.hi[1], -y, 1e-6);
		EXPECT_NEAR (slab.lo[1], -y - 0.31, 1e-5);
		EXPECT_NEAR (slab.lo[2], wall - drop, 1e-5);
		EXPECT_NEAR (slab.hi[2], wall - 0.12 * secant, 1e-5);
		EXPECT_NEAR (corbel.hi[2], slab.lo[2], 1e-6);
		EXPECT_NEAR (corbel.hi[2] - corbel.lo[2], 0.32, 1e-5);
		EXPECT_NEAR (corbel.lo[1], -y - 0.27, 1e-5);
	}
	EXPECT_NEAR (BoxOf (Of (Derive ({{"corniche", "oui"}}), "roman.boite")[24]).hi[2], 6.4 - drop, 1e-5);   // contrefort

	std::map<long, std::size_t> levels;
	for (const rc::Piece &p : Of (Derive ({{"bandeaux", "oui"}}), rc::kMoulding))
	{
		EXPECT_NEAR (BoxOf (p).hi[2] - BoxOf (p).lo[2], 0.15, 1e-5);
		++levels[std::lround (BoxOf (p).hi[2] * 1000.0)];
	}
	EXPECT_EQ (levels, (std::map<long, std::size_t> {{3400, 46}, {10900, 3}}));

	// Onglets : chaque face de contrefort avance de la saillie du bandeau a ses deux aretes.
	std::size_t fronts = 0;
	for (const rc::Piece &p : Of (Derive ({{"bandeaux", "oui"}}), rc::kMoulding))
	{
		const Box b = BoxOf (p);
		if (!Near (b.lo[1], -10.89) || b.hi[0] - b.lo[0] < 0.2)
			continue;
		++fronts;
		EXPECT_NEAR (b.hi[0] - b.lo[0], 0.78, 1e-5);
	}
	EXPECT_EQ (fronts, 6u);

	// Mur est : le bandeau s'arrete a 0,05 m de ce qui saille de l'abside a sa hauteur, contre
	// son mur s'il n'y a rien, sur la pente de son toit, ou passe au-dessus de son sommet.
	const auto stop = [] (sg::GrammarParameters params) {
		params["bandeaux"] = "oui";
		double nearest = 1e9;
		for (const rc::Piece &p : Of (Derive (params), rc::kMoulding))
			if (const Box b = BoxOf (p); b.hi[0] - b.lo[0] < 0.2 && b.lo[0] > 13.8 && b.hi[1] - b.lo[1] > 1.0)
				nearest = std::min (nearest, b.lo[1] < 0 && b.hi[1] > 0 ? 0.0 : std::min (std::fabs (b.lo[1]), std::fabs (b.hi[1])));
		return nearest;
	};
	EXPECT_NEAR (stop ({}), 4.4 + 0.09 + 0.05, 1e-5);
	EXPECT_NEAR (stop ({{"appuiBasCote", "3"}, {"fenetresAbside", "0"}}), 4.4, 1e-5);
	const sg::GrammarParameters roofed = {{"fenetresAbside", "0"}, {"hauteurAbside", "1.8"}, {"fenetre", "0.6"}, {"appuiBasCote", "4.1"}, {"marches", "0"}};
	EXPECT_NEAR (stop (roofed), 4.4 + 0.3 + 0.05, 1e-5);
	// Sommet du toit a hauteurAbside + 3,5 x racine (1 + pente^2) + 0,3.
	const double apex = 1.5 + 3.5 * std::sqrt (1.16) + 0.3;
	const sg::GrammarParameters low = {{"fenetresAbside", "0"}, {"hauteurAbside", "1.5"}, {"hauteurBasCote", "11"}, {"appuiHaut", "14"}, {"hauteur", "18"}, {"marches", "0"}};
	sg::GrammarParameters slope = low, over = low;
	slope["appuiBasCote"] = "5";
	over["appuiBasCote"] = "6";
	EXPECT_NEAR (stop (slope), (apex + 0.05 - 4.85) / 0.4, 1e-4);
	EXPECT_EQ (stop (over), 0.0);
	for (const sg::GrammarParameters &p : {slope, over})
	{
		sg::GrammarParameters params = p;
		params["bandeaux"] = "oui";
		const rc::DecorFaults faults = rc::DecorFaultsOf (ModelOf (params), false);
		EXPECT_EQ (faults.Bad (), 0u) << faults.Text () << Text (params);
	}
}

TEST (TEST_cgarchi_romanesque_basilica, the_decor_stands_on_the_walls_and_clear_of_the_bays)
{
	for (sg::GrammarParameters params : kSettings)
		for (const char *framing : {"oui", "non"})
		{
			params["corniche"] = params["bandeaux"] = "oui";
			params["charpente"] = framing;
			const rc::DecorFaults faults = rc::DecorFaultsOf (ModelOf (params), false);
			EXPECT_GT (faults.pieces, 60u) << Text (params);
			EXPECT_EQ (faults.Bad (), 0u) << faults.Text () << "\n" << Text (params);
		}
	// Bandeau des bas-cotes a la hauteur du toit de l'abside, puis au-dessus de lui.
	const std::vector<sg::GrammarParameters> besideTheApseRoof = {
		{{"fenetresAbside", "0"}, {"hauteurAbside", "1.8"}, {"appuiBasCote", "4.1"}, {"fenetre", "0.6"}, {"marches", "0"}},
		{{"hauteurBasCote", "11"}, {"appuiBasCote", "8.25"}, {"appuiHaut", "14"}, {"hauteur", "18"}},
		{{"hauteurAbside", "1.8"}, {"fenetresAbside", "0"}, {"fenetre", "0.4"}, {"appuiBasCote", "4.8"}, {"marches", "0"}},
	};
	for (sg::GrammarParameters params : besideTheApseRoof)
		for (const char *cornice : {"oui", "non"})
		{
			params["corniche"] = cornice;
			params["bandeaux"] = "oui";
			const rc::DecorFaults faults = rc::DecorFaultsOf (ModelOf (params), false);
			EXPECT_EQ (faults.Bad (), 0u) << faults.Text () << "\n" << Text (params);
		}
	const Model m = ModelOf ({{"corniche", "oui"}, {"bandeaux", "oui"}});
	const auto after = [&] (const std::function<rc::V3 (rc::V3)> &move) { return rc::DecorFaultsOf (rc::WithDecor (m, move), false); };
	EXPECT_GT (after ([] (rc::V3 p) { p[2] += 0.02; return p; }).inTimber, 10u);
	EXPECT_GT (after ([] (rc::V3 p) { p[2] += 0.05; return p; }).bared, 10u);
	EXPECT_GT (after ([] (rc::V3 p) { p[2] -= 0.6; return p; }).bared, 10u);
	EXPECT_GT (after ([] (rc::V3 p) { p[1] += p[1] < 0 ? -0.02 : 0.02; return p; }).loose, 50u);
	// Bandeau de la nef descendu dans le solin, au-dessus de la tuile ; retour du mur est avance
	// jusqu'au mur de l'abside, dans la tuile de son toit.
	const auto lowered = after ([] (rc::V3 p) { p[2] -= std::fabs (p[1]) < 5.6 && std::fabs (p[2] - 10.85) < 0.2 ? 2.1 : 0.0; return p; });
	EXPECT_GT (lowered.buried, 10u);
	EXPECT_EQ (lowered.inTile, 0u);
	sg::GrammarParameters beside = besideTheApseRoof.front ();
	beside["bandeaux"] = "oui";
	const auto tiled = rc::DecorFaultsOf (rc::WithDecor (ModelOf (beside), [] (rc::V3 p) {
		if (p[0] > 13.8 && std::fabs (std::fabs (p[1]) - 4.75) < 1e-3)
			p[1] += p[1] < 0 ? 0.35 : -0.35;
		return p;
	}), false);
	EXPECT_GT (tiled.inTile, 10u);
	EXPECT_EQ (tiled.Bad (), tiled.inTile) << tiled.Text ();
}

// Encadrements et chaines, a la demande : pierres posees sur les murs, hors du jour des baies.
TEST (TEST_cgarchi_romanesque_basilica, the_dressings_are_measured_and_leave_every_bay_open)
{
	EXPECT_EQ (Basilica::Settings ().openingSurrounds, 1);
	EXPECT_EQ (Basilica::Settings ().quoins, 1);
	for (const char *terminal : {rc::kVoussoir, rc::kJambStone, rc::kQuoin})
		EXPECT_EQ (rc::DecorCount (Derive ({}), terminal), 0u) << terminal;
	const sg::GrammarParameters dressed = {{"encadrements", "oui"}, {"chaines", "oui"}};
	const std::vector<rc::Piece> p = Derive (dressed);
	// 10 fenetres hautes et celle de la facade, a 7 assises par jambage ; les autres, a 3 : 10 des bas-cotes, 2 en facade, 2 a l'est, 3 dans l'abside.
	EXPECT_EQ (rc::DecorCount (p, rc::kJambStone), 11u * 2 * 7 + 17u * 2 * 3);
	EXPECT_EQ (rc::DecorCount (p, rc::kVoussoir) % 2, 0u);
	// Fenetre haute de la premiere travee sud : claveaux de 0,27 m, longues queues de 0,405 m.
	std::size_t stones = 0;
	double longest = 0.0, top = 0.0;
	for (const rc::Piece &q : p)
	{
		const Box b = BoxOf (q);
		if (!Near (b.lo[1], -5.42) || std::fabs ((b.lo[0] + b.hi[0]) / 2.0 + 10.4) > 1.5)
			continue;
		stones += q.terminal == rc::kVoussoir ? 1 : 0;
		top = q.terminal == rc::kVoussoir ? std::max (top, b.hi[2]) : top;
		longest = q.terminal == rc::kJambStone ? std::max (longest, b.hi[0] - b.lo[0]) : longest;
	}
	EXPECT_EQ (stones, 15u);
	EXPECT_NEAR (longest, 0.405, 1e-5);
	EXPECT_NEAR (top, 10.9 + 2.88 + 0.27, 0.01);
	// Chaines de la nef au-dessus du solin ; celles des bas-cotes, sans contrefort.
	const auto quoins = [] (const std::vector<rc::Piece> &pieces, bool aisle) {
		return std::count_if (pieces.begin (), pieces.end (), [aisle] (const rc::Piece &q) { return q.terminal == rc::kQuoin && (BoxOf (q).hi[1] > 7.0 || BoxOf (q).lo[1] < -7.0) == aisle; });
	};
	EXPECT_GE (quoins (p, false), 4 * 8);
	EXPECT_EQ (quoins (p, true), 0);
	sg::GrammarParameters flat = dressed;
	flat["saillie"] = "0";
	EXPECT_GE (quoins (Derive (flat), true), 4 * 13);

	for (sg::GrammarParameters params : kSettings)
		for (const char *other : {"oui", "non"})
		{
			params["encadrements"] = params["chaines"] = "oui";
			params["corniche"] = params["bandeaux"] = other;
			if (std::string (other) == "non")
				params["saillie"] = "0";   // chaines aux angles des bas-cotes
			const Model m = ModelOf (params);
			const rc::ClearBays clear = rc::LookThroughBays (m);
			const bool low = m.choices.at ("fenetresBasCote") == "oui";
			EXPECT_GE (clear.bays, (low ? 4u : 2u) * static_cast<std::size_t> (m.values.at ("travees")) + (low ? 5 : 1)) << Text (params);
			EXPECT_EQ (clear.stopped, 0u) << Text (params);
			EXPECT_EQ (clear.portalStopped, 0u) << Text (params);
			EXPECT_LT (clear.unframed, clear.bays) << Text (params);
			const rc::DecorFaults faults = rc::DecorFaultsOf (m, false);
			EXPECT_EQ (faults.Bad (), 0u) << faults.Text () << "\n" << Text (params);
			EXPECT_LT (rc::CoplanarOverlap (m.pieces), 1e-3) << Text (params);
			for (const rc::Piece &q : m.pieces)
				EXPECT_EQ (rc::Defect (q), "") << q.terminal << " " << Text (params);
		}
	const Model m = ModelOf (dressed);
	EXPECT_GT (rc::LookThroughBays (rc::WithDecor (m, [] (rc::V3 q) { q[2] -= 0.02; return q; })).stopped, 50u);
	EXPECT_GT (rc::DecorFaultsOf (rc::WithDecor (m, [] (rc::V3 q) { q[1] += q[1] < 0 ? -0.02 : 0.02; return q; }), false).loose, 50u);
}

// Portail large et haut entre des bas-cotes bas : les chaines de la facade, au-dessus des solins, restent a
// 0,05 m de ses ressauts, dont C18 les ecarte de 0,30 m au moins. Un portail plus bas que les solins ne les raccourcit pas.
TEST (TEST_cgarchi_romanesque_basilica, the_dressings_spare_the_portal)
{
	const sg::GrammarParameters low = {{"encadrements", "oui"}, {"chaines", "oui"}, {"largeur", "4"}, {"abside", "3"}, {"ressauts", "3"}, {"hauteurBasCote", "4"},
	                                   {"basCote", "1.5"}, {"naissance", "1.5"}, {"appuiBasCote", "1"}, {"fenetre", "0.5"}};
	const auto with = [&low] (sg::GrammarParameters more) {
		more.insert (low.begin (), low.end ());
		return more;
	};
	// Longueur, le long de la facade, de la plus longue harpe de l'ouest de la nef ; 0 : aucune chaine.
	const auto longest = [] (const Model &m) {
		double length = 0.0;
		for (const rc::Piece &q : m.pieces)
			if (const Box b = BoxOf (q); q.terminal == rc::kQuoin && b.lo[0] < 0.0 && b.lo[1] > 0.0)
				length = std::max (length, b.hi[1] - b.lo[1] - 0.02);
		return length;
	};
	const auto judged = [] (const sg::GrammarParameters &params) {
		const Model m = ModelOf (params);
		const rc::ClearBays clear = rc::LookThroughBays (m);
		EXPECT_NEAR (clear.portalWidth, 2.0 * (m.values.at ("portail") / 2.0 + m.values.at ("ressauts") * 0.22), 1e-5) << Text (params);
		EXPECT_NEAR (clear.portalHeight, 2.0 * m.values.at ("portail") + m.values.at ("ressauts") * 0.22, 1e-5) << Text (params);
		EXPECT_EQ (clear.portalStopped, 0u) << Text (params);
		EXPECT_EQ (clear.stopped, 0u) << Text (params);
		const rc::DecorFaults faults = rc::DecorFaultsOf (m, false);
		EXPECT_EQ (faults.Bad (), 0u) << faults.Text () << Text (params);
		return m;
	};
	for (const char *other : {"oui", "non"})
		EXPECT_NEAR (longest (judged (with ({{"portail", "3.8"}, {"corniche", other}, {"bandeaux", other}}))), 2.9 - 2.56 - 0.05, 1e-5);
	EXPECT_NEAR (longest (judged (with ({{"portail", "4"}, {"ressauts", "2"}, {"epaisseur", "0.7"}, {"largeur", "4.4"}}))), 2.9 - 2.44 - 0.05, 1e-5);
	EXPECT_NEAR (longest (judged (with ({{"portail", "4"}, {"ressauts", "2"}, {"epaisseur", "0.6"}, {"largeur", "4.28"}, {"charpente", "non"}}))), 0.25, 1e-5);
	// Le meme portail, haut de 7,26 m, au-dessus puis au-dessous du dessus des solins, a 6,78 et 7,48 m.
	EXPECT_NEAR (longest (judged (with ({{"portail", "3.3"}, {"hauteurBasCote", "5.5"}}))), 2.9 - 2.31 - 0.05, 1e-5);
	EXPECT_NEAR (longest (judged (with ({{"portail", "3.3"}, {"hauteurBasCote", "6.2"}}))), 0.6, 1e-5);
	// Le controle voit une chaine poussee devant les ressauts.
	const Model m = ModelOf (with ({{"portail", "3.8"}}));
	EXPECT_GT (rc::LookThroughBays (rc::WithDecor (m, [] (rc::V3 q) { q[1] -= std::copysign (std::fabs (q[1]) < 2.93 ? 0.3 : 0.0, q[1]); return q; })).portalStopped, 5u);

	// Tirages autour de cette zone : nef etroite, grand portail, bas-cotes bas.
	std::mt19937 random (20261229u);
	const auto between = [&random] (double a, double b) { return std::to_string (a + (b - a) * static_cast<double> (random () % 1001u) / 1000.0); };
	std::size_t meshes = 0, refusals = 0, shortened = 0;
	for (int i = 0; i < 80; ++i)
	{
		const sg::GrammarParameters params = with ({{"largeur", between (4.0, 4.8)}, {"portail", between (3.2, 4.0)}, {"epaisseur", between (0.6, 1.0)}, {"hauteurBasCote", between (3.2, 5.0)},
		                                            {"ressauts", std::to_string (1 + random () % 3u)}, {"corniche", i % 2 == 0 ? "oui" : "non"}, {"bandeaux", i % 3 == 0 ? "oui" : "non"},
		                                            {"saillie", i % 4 == 0 ? "0" : "0.3"}, {"charpente", "non"}, {"segments", "32"}});
		if (const Refusal r = RefusalOf (params); !r.message.empty ())
		{
			EXPECT_EQ (r.category, "contrainte") << r.message;
			++refusals;
			continue;
		}
		++meshes;
		const double length = longest (judged (params));
		EXPECT_GE (length, 0.2499) << Text (params);
		shortened += length < 0.59 ? 1 : 0;
	}
	std::printf ("tirages : %zu maillages, %zu refus, %zu chaines raccourcies\n", meshes, refusals, shortened);
	EXPECT_GT (meshes, 20u);
	EXPECT_GT (shortened, 5u);
}

// Sous la corniche, les fenetres des bas-cotes n'ont la place d'un encadrement que plus bas ;
// celles des murs de bout, sous le rampant de l'appentis, le gardent.
TEST (TEST_cgarchi_romanesque_basilica, a_dressing_without_room_is_left_out)
{
	const auto unframed = [] (sg::GrammarParameters params) {
		params["encadrements"] = "oui";
		return rc::LookThroughBays (ModelOf (params)).unframed;
	};
	EXPECT_EQ (unframed ({}), 0u);
	EXPECT_EQ (unframed ({{"corniche", "oui"}, {"elancementBas", "2.4"}}), 10u);
	EXPECT_EQ (unframed ({{"corniche", "oui"}}), 0u);
	EXPECT_EQ (unframed ({{"corniche", "oui"}, {"elancementBas", "2.4"}, {"appuiBasCote", "3.2"}, {"ebrasement", "1.5"}}), 0u);
	// Bas-cotes etroits contre une abside large : au mur est, les longues queues s'arretent a 0,05 m du
	// debord de son toit, a 3,9 m de l'axe.
	const sg::GrammarParameters narrow = {{"encadrements", "oui"}, {"largeur", "6"}, {"basCote", "1.5"}, {"abside", "5.4"}, {"ebrasement", "1"}};
	double nearest = 1e9;
	for (const rc::Piece &p : Of (Derive (narrow), rc::kJambStone))
		if (const Box b = BoxOf (p); Near (b.lo[0], 13.9) && b.lo[1] > 0.0)
			nearest = std::min (nearest, b.lo[1]);
	EXPECT_NEAR (nearest, 3.95, 1e-5);
	EXPECT_EQ (unframed (narrow), 0u);
}

// Une piece sans place manque ; les autres restent.
TEST (TEST_cgarchi_romanesque_basilica, a_decor_piece_without_room_is_left_out)
{
	const auto levels = [] (sg::GrammarParameters params, double z) {
		params["bandeaux"] = "oui";
		const std::vector<rc::Piece> p = Of (Derive (params), rc::kMoulding);
		return std::count_if (p.begin (), p.end (), [&] (const rc::Piece &q) { return Near (BoxOf (q).hi[2], z); });
	};
	// Le bandeau de la nef demande 0,20 m au-dessus du solin, a 8,76 m.
	EXPECT_EQ (levels ({{"appuiHaut", "8.97"}}, 8.97), 3);
	EXPECT_EQ (levels ({{"appuiHaut", "8.95"}}, 8.95), 0);
	// Celui des bas-cotes passe au-dessus d'un portail bas, d'un seul tenant sur la facade.
	EXPECT_EQ (levels ({{"portail", "1.2"}, {"appuiBasCote", "3.6"}}, 3.6), 45);
	EXPECT_EQ (levels ({}, 3.4), 46);
	// Fenetres des bas-cotes au plus haut : 5,86 m sous une tablette a 5,95 m.
	const sg::GrammarParameters high = {{"appuiBasCote", "3.7"}, {"elancementBas", "2.4"}, {"ebrasement", "1.0"}, {"corniche", "oui"}};
	// Contreforts trop bas pour etre contournes : arret contre leurs joues, ou passage au-dessus.
	// 5 travees par cote, ou un bandeau d'un seul tenant ; 1 retour sur la facade, 2 a l'est.
	const sg::GrammarParameters steep = {{"saillie", "1"}, {"pente", "1"}, {"abside", "4"}, {"fenetresAbside", "0"}, {"fenetre", "0.3"}, {"elancement", "2"}, {"appuiHaut", "13"}, {"hauteur", "16"}};
	for (const auto &[sill, straight] : {std::pair<const char *, std::ptrdiff_t> {"5.2", 10}, {"5.45", 2}})
	{
		sg::GrammarParameters params = OnLowNave (steep);
		params["appuiBasCote"] = sill;
		EXPECT_EQ (levels (params, std::stod (sill)), straight + 3) << sill;
		params["bandeaux"] = "oui";
		const rc::DecorFaults faults = rc::DecorFaultsOf (ModelOf (params), false);
		EXPECT_EQ (faults.Bad (), 0u) << faults.Text () << sill;
	}
	// Le retour de la facade commence a l'angle du mur, et avance de la saillie du bandeau quand il
	// rencontre celui du mur de bas-cote.
	for (const auto &[sill, reach] : {std::pair<const char *, double> {"5.2", 10.5}, {"5.45", 10.59}})
	{
		sg::GrammarParameters params = OnLowNave (steep);
		params["appuiBasCote"] = sill;
		params["bandeaux"] = "oui";
		double widest = 0.0;
		for (const rc::Piece &p : Of (Derive (params), rc::kMoulding))
			if (const Box b = BoxOf (p); Near (b.hi[2], std::stod (sill)) && b.hi[0] - b.lo[0] < 0.2)
				widest = std::max (widest, b.hi[1]);
		EXPECT_NEAR (widest, reach, 1e-5) << sill;
	}
	const std::size_t corbels = rc::DecorCount (Derive (high), rc::kMoulding), all = 2u * (20 + 27 + 1) + 2 * (18 + 24 + 1);
	EXPECT_LT (corbels, all);
	EXPECT_GT (corbels, all - 40);
}

// Vantaux et vitrages, a non par defaut : ils n'ajoutent que leurs pieces ; cotes du registre, tenue, passage. Leurs
// vantaux sont cintres, la basilique n'ayant ni linteau ni tympan.
TEST (TEST_cgarchi_romanesque_basilica, the_doors_and_the_glazing_are_measured_and_only_add_their_pieces)
{
	struct Case
	{
		sg::GrammarParameters params;
		rc::Pose              pose;
		std::size_t           windows;
	};
	const std::vector<Case> cases = {
		{{{"vantaux", "ouverts"}}, rc::Pose::Folded, 28},
		{{{"vantaux", "fermes"}, {"portail", "0.8"}, {"fenetre", "1.2"}, {"elancement", "1.6"}}, rc::Pose::Closed, 28},
		{{{"vantaux", "ouverts"}, {"portail", "3.2"}, {"largeur", "5.4"}, {"abside", "4"}, {"fenetresAbside", "0"}, {"ressauts", "0"}, {"dosseret", "0"}, {"imposte", "0"}}, rc::Pose::Square, 25},
		{{{"vantaux", "ouverts"}, {"ressauts", "3"}, {"epaisseur", "0.76"}, {"fenetresAbside", "0"}, {"travees", "2"}}, rc::Pose::Folded, 13},
	};
	for (const Case &c : cases)
	{
		SCOPED_TRACE (Text (c.params));
		sg::GrammarParameters params = OnLowNave (c.params);
		params["vitrages"] = "oui";
		const Model m = ModelOf (params), cut = rc::StructureOf (m);
		params["vantaux"] = params["vitrages"] = "non";
		const Model bare = ModelOf (params);
		ASSERT_EQ (cut.pieces.size (), bare.pieces.size ());
		for (std::size_t i = 0; i < cut.pieces.size (); ++i)
			EXPECT_TRUE (cut.pieces[i].v == bare.pieces[i].v && cut.pieces[i].f == bare.pieces[i].f && cut.matters[i] == bare.matters[i]) << i;
		EXPECT_EQ (static_cast<int> (rc::PoseOf (m)), static_cast<int> (c.pose));
		rc::ExpectDoors (m, rc::PortalOf (m), c.pose);
		EXPECT_EQ (rc::ExpectGlazing (m, rc::OpeningsOf (m)), c.windows);
		const rc::FittingFaults faults = rc::FittingFaultsOf (m);
		EXPECT_EQ (faults.Bad (), 0u) << faults.Text ();
		const rc::ClearBays clear = rc::LookThroughBays (m);
		EXPECT_EQ (clear.glazed, c.windows);
		EXPECT_EQ (clear.stopped + clear.portalStopped + clear.glassLeaks + clear.leafLeaks + clear.wayStopped, 0u);
		EXPECT_LT (rc::CoplanarOverlap (m.pieces), 1e-3);
		EXPECT_EQ (rc::UnmirroredMatters (m).bad, rc::UnmirroredMatters (bare).bad);   // les appuis gauches de l'abside, sans plus
		for (const rc::Piece &p : m.pieces)
			EXPECT_EQ (rc::Defect (p), "") << p.terminal;
	}
}

// Course des vantaux entre les premieres piles, leurs dosserets et leurs tailloirs, sous la premiere ferme : chaque pose rendue est
// libre de bout en bout, chaque pose ecartee rencontre l'un d'eux.
TEST (TEST_cgarchi_romanesque_basilica, an_open_leaf_swings_clear_of_the_piers)
{
	const sg::GrammarParameters narrow = {{"portail", "4"}, {"largeur", "4.4"}, {"travee", "2.4"}, {"pile", "0.9"}, {"abside", "2.5"}, {"fenetre", "0.4"}, {"charpente", "non"}};
	const sg::GrammarParameters imposts = {{"portail", "4"}, {"ressauts", "0"}, {"epaisseur", "0.6"}, {"largeur", "8.2"}, {"travee", "2.1"}, {"travees", "3"}, {"pile", "0.7"}, {"imposte", "0.3"}, {"dosseret", "0.5"}, {"naissance", "3"}, {"hauteur", "14"},
	                                       {"appuiHaut", "10"}, {"hauteurBasCote", "5"}, {"fenetre", "0.3"}, {"abside", "3"}, {"hauteurAbside", "4"}, {"fenetresAbside", "0"}};
	const sg::GrammarParameters pilasters = {{"largeur", "4"}, {"basCote", "4.62"}, {"travee", "2.23"}, {"travees", "2"}, {"pile", "1.22"}, {"epaisseur", "0.96"}, {"hauteur", "12.69"}, {"hauteurBasCote", "5.94"}, {"pente", "0.56"}, {"naissance", "1.31"},
	                                         {"dosseret", "0.4"}, {"imposte", "0"}, {"abside", "3"}, {"hauteurAbside", "4"}, {"fenetresAbside", "1"}, {"fenetre", "0.257"}, {"appuiHaut", "10.38"}, {"appuiBasCote", "1.44"}, {"portail", "3.338"}, {"ressauts", "3"},
	                                         {"saillie", "0"}, {"segments", "32"}};
	const sg::GrammarParameters low = {{"portail", "4"}, {"ressauts", "0"}, {"epaisseur", "0.6"}, {"largeur", "4.4"}, {"travee", "2.4"}, {"pile", "0.9"}, {"dosseret", "0"}, {"imposte", "0"}, {"naissance", "2"}, {"abside", "2"}, {"hauteurAbside", "3"},
	                                   {"fenetresAbside", "0"}, {"fenetre", "0.15"}, {"elancement", "1"}, {"ebrasement", "1"}, {"pente", "0.2"}, {"charpente", "non"}, {"hauteurBasCote", "4.5"}, {"appuiBasCote", "3"}, {"appuiHaut", "8.1"},
	                                   {"hauteur", "8.5"}};
	const auto with = [] (sg::GrammarParameters params, const sg::GrammarParameters &more) {
		for (const auto &[name, value] : more)
			params[name] = value;
		return params;
	};
	struct Case
	{
		sg::GrammarParameters params;
		std::string           pose;
	};
	const std::vector<Case> cases = {
		{{}, "rabattu"},
		{narrow, "omis"},                                               // d'equerre, il rencontrerait les tailloirs
		{with (narrow, {{"dosseret", "0"}, {"imposte", "0"}}), "equerre"},
		{imposts, "equerre"},                                           // rabattu, il rencontrerait un tailloir au passage
		{with (imposts, {{"imposte", "0"}, {"dosseret", "0"}}), "rabattu"},
		{pilasters, "equerre"},                                         // le dosseret, plus etroit que la pile, lui laisse la place
		{with (pilasters, {{"travee", "2.1"}}), "omis"},                // plus pres, le dosseret seul l'arrete
		{low, "equerre"},                                               // 0,6 m sous le toit
		{with (kSantiApostoli, {{"marches", "0"}}), "rabattu"},
		{with (kPaulinzella, {{"marches", "0"}}), "rabattu"},
	};
	for (const Case &c : cases)
	{
		SCOPED_TRACE (Text (c.params));
		const Model m = ModelOf (OnLowNave (with (c.params, {{"vantaux", "ouverts"}}))), shut = ModelOf (OnLowNave (with (c.params, {{"vantaux", "fermes"}})));
		const std::string pose = rc::FittingCount (m, rc::Fitting::Door) == 0 ? "omis" : rc::PoseOf (m) == rc::Pose::Folded ? "rabattu" : "equerre";
		EXPECT_EQ (pose, c.pose);
		rc::ExpectRoomForLeaves (m, shut);
		EXPECT_EQ (rc::FittingFaultsOf (m).Bad (), 0u) << rc::FittingFaultsOf (m).Text ();
	}
	EXPECT_TRUE (rc::LeafSweep (ModelOf (OnLowNave (with (imposts, {{"vantaux", "fermes"}})))).Clash (0.0, 180.0));
}

// Une arcade ouverte jusqu'au sol, une fenetre haute et une fenetre de bas-cote par
// travee de chaque cote ; une pile pleine entre deux arcades.
TEST (TEST_cgarchi_romanesque_basilica, one_arcade_and_two_windows_per_bay)
{
	for (const int bays : {2, 5, 8})
	{
		const Model m = ModelOf ({{"travees", std::to_string (bays)}});
		const rc::UpRay ray (m.facets);
		for (const double side : {-1.0, 1.0})
		{
			const rc::Piece &nave = m.pieces[side < 0 ? kSouthNave : kNorthNave], &aisle = m.pieces[side < 0 ? kSouthAisle : kNorthAisle];
			for (int k = 0; k < bays; ++k)
			{
				const double axis = 5.2 * (k + 0.5 - bays / 2.0);
				const auto at = [&] (const rc::Piece &p, double y, double lo, double hi) {
					return BoxWhere (p, [&] (const rc::V3 &v) { return Near (v[1], side * y) && std::fabs (v[0] - axis) < 2.3 && v[2] > lo && v[2] < hi; });
				};
				const Box arcade = at (nave, 5.4, -0.09, 8.0), high = at (nave, 5.4, 10.0, 15.5), low = at (aisle, 10.5, 1.0, 6.0);
				EXPECT_NEAR (arcade.lo[0], axis - 2.05, 1e-5);
				EXPECT_NEAR (arcade.hi[0], axis + 2.05, 1e-5);
				EXPECT_NEAR (arcade.lo[2], -0.05, 1e-5);
				EXPECT_NEAR (arcade.hi[2], 5.9, 1e-5);
				EXPECT_NEAR (high.hi[0] - high.lo[0], 0.9, 1e-5);
				EXPECT_NEAR (high.lo[2], 10.9, 1e-5);
				EXPECT_NEAR (high.hi[2], 13.78, 1e-5);
				EXPECT_NEAR (low.lo[2], 3.4, 1e-5);
				EXPECT_NEAR (low.hi[2], 5.2, 1e-5);
				EXPECT_EQ (ray.From ({axis + 0.013, side * 4.95 + 0.007, 0.01}).winding, 0) << "arcade fermee, travee " << k;
				if (k > 0)
					EXPECT_GT (ray.From ({axis - 2.6 + 0.013, side * 4.95 + 0.007, 0.01}).winding, 0) << "pile absente, travee " << k;
			}
		}
		EXPECT_EQ (Of (m.pieces, "roman.boite").size (), static_cast<std::size_t> (6 * (bays - 1) + 2 * (bays + 1)));
	}
}

// Sans fenetre aux bas-cotes : murs pleins sur tout le pourtour, le reste inchange ; aucune contrainte de ces fenetres ne joue plus.
TEST (TEST_cgarchi_romanesque_basilica, the_aisle_windows_can_be_left_out)
{
	for (const sg::GrammarParameters &params : {sg::GrammarParameters {}, sg::GrammarParameters {{"corniche", "oui"}, {"encadrements", "oui"}, {"vitrages", "oui"}, {"travees", "3"}}, kPaulinzella})
	{
		sg::GrammarParameters without = params;
		without["fenetresBasCote"] = "non";
		const Model with = ModelOf (params), blind = ModelOf (without);
		const std::size_t bays = static_cast<std::size_t> (with.values.at ("travees") + 0.5);
		const std::vector<rc::Opening> all = rc::OpeningsOf (with), left = rc::OpeningsOf (blind);
		EXPECT_EQ (all.size (), left.size () + 2 * bays + 4) << Text (params);
		// Il ne reste que les fenetres hautes, celle de la facade et celles de l'abside.
		const Dims d (blind);
		for (const rc::Opening &o : left)
			EXPECT_TRUE (std::fabs (o.foot[1]) < d.yExt + 1e-3) << o.foot[1] << " " << Text (params);
		for (const rc::Piece &p : blind.pieces)
			EXPECT_EQ (rc::Defect (p), "") << p.terminal << " " << Text (params);
		EXPECT_EQ (rc::LookThroughBays (blind).stopped, 0u) << Text (params);
		// Chaque mur de bas-cote est un prisme plein.
		const double height = blind.values.at ("hauteurBasCote"), e = blind.values.at ("epaisseur");
		EXPECT_NEAR (rc::Volume (blind.pieces[kSouthAisle]), 2.0 * d.xInt * e * (height + e * d.aisleSlope / 2.0), 1e-3) << Text (params);
		EXPECT_LT (rc::Volume (with.pieces[kSouthAisle]), rc::Volume (blind.pieces[kSouthAisle]) - 1.0) << Text (params);
		for (const std::size_t piece : {kSouthNave, kNorthNave, kApse})
			EXPECT_TRUE (with.pieces[piece].v == blind.pieces[piece].v && with.pieces[piece].f == blind.pieces[piece].f) << piece << " " << Text (params);
	}
	EXPECT_EQ (RefusalOf ({{"basCote", "1.5"}}).subject, "fenetre");
	for (const sg::GrammarParameters &params : {sg::GrammarParameters {{"basCote", "1.5"}}, sg::GrammarParameters {{"appuiBasCote", "0.5"}}, sg::GrammarParameters {{"appuiBasCote", "12"}}})
	{
		sg::GrammarParameters without = params;
		without["fenetresBasCote"] = "non";
		EXPECT_EQ (RefusalOf (without).message, "") << Text (params);
	}
}

// Chaque parametre de la grammaire, deplace seul, change une cote ou un compte.
TEST (TEST_cgarchi_romanesque_basilica, each_parameter_has_a_measured_effect)
{
	using Pieces = std::vector<rc::Piece>;
	const auto lo = [] (const rc::Piece &p, int k) { return BoxOf (p).lo[k]; };
	const auto hi = [] (const rc::Piece &p, int k) { return BoxOf (p).hi[k]; };
	const auto blocks = [] (const Pieces &p) { return static_cast<double> (Of (p, "roman.boite").size ()); };
	const auto door = [] (const rc::V3 &v) { return std::fabs (v[1]) < 2.2 && v[2] < 6.0; };
	// Contour exterieur d'une baie d'un mur sud, entre deux hauteurs, premiere travee.
	const auto bay = [] (const rc::Piece &p, double y, double z0, double z1) {
		return BoxWhere (p, [=] (const rc::V3 &v) { return Near (v[1], y) && v[0] > -12.9 && v[0] < -7.9 && v[2] > z0 && v[2] < z1; });
	};
	struct Effect
	{
		std::string name, value;
		std::function<double (const Pieces &)> measure;
		double before, after;
		sg::GrammarParameters with {};   // ou le reglage a un effet
	};
	const auto turned = [&] (const Pieces &p, std::size_t i) { const Box b = BoxOf (Of (p, rc::kTurned).at (i)); return b.hi[0] - b.lo[0]; };
	const sg::GrammarParameters columns = {{"supports", "colonnes"}}, crossed = {{"transept", "oui"}};
	// Murs, dans l'ordre : nef, bas-cotes, facade, puis ceux du transept, ouest, est, croisee, pignons, choeur, et le mur est.
	const auto wall = [&] (const Pieces &p, std::size_t i) { return Of (p, "roman.mur").at (i); };
	const auto west = [] (double lo, double hi, double x) { return [=] (const rc::V3 &v) { return Near (v[0], x) && v[2] > lo && v[2] < hi; }; };
	const std::vector<Effect> effects = {
		{"transept", "oui", [&] (const Pieces &p) { return static_cast<double> (Of (p, "roman.mur").size ()); }, 6, 14},
		{"bras", "5", [&] (const Pieces &p) { return hi (wall (p, 10), 1); }, 14.5, 15.5, crossed},
		{"choeur", "7", [&] (const Pieces &p) { return hi (wall (p, 13), 0); }, 30.7, 31.7, crossed},
		{"arcCroisee", "11", [&] (const Pieces &p) { return hi (Of (p, rc::kCourse).at (1), 2); }, 10, 11, crossed},
		{"retraitCroisee", "0.3", [&] (const Pieces &p) { return BoxWhere (wall (p, 5), [] (const rc::V3 &v) { return std::fabs (v[1]) < 4.4 && v[2] < 1.0; }).hi[1]; }, 4.3, 4.2, crossed},
		{"absidiole", "3", [&] (const Pieces &p) { return static_cast<double> (Of (p, "roman.abside").size ()); }, 1, 3, crossed},
		{"fenetresBras", "non", [&] (const Pieces &p) { return BoxWhere (wall (p, 5), [] (const rc::V3 &v) { return Near (v[0], 13.0) && v[1] > 11.0 && v[2] > 10.0 && v[2] < 15.0; }).hi[2]; }, 10.9 + 2.88, -1e9, crossed},
		{"fenetresPignon", "1", [&] (const Pieces &p) { return wall (p, 10).f.size () > 20 ? 1.0 : 0.0; }, 0, 1, crossed},
		{"panneaux", "oui", [&] (const Pieces &p) { return BoxWhere (wall (p, 5), west (10.0, 17.0, 13.1)).lo[2]; }, 1e9, 10.7, crossed},
		{"penteBasCote", "0.3", [&] (const Pieces &p) { return hi (Of (p, "roman.prisme")[1], 2); }, 8.64, 6.4 + 5.1 * 0.3 + 0.2},
		{"supports", "colonnes", [&] (const Pieces &p) { return static_cast<double> (Of (p, rc::kCapital).size ()); }, 0, 8},
		{"colonne", "0.7", [&] (const Pieces &p) { return turned (p, 1); }, 0.8, 0.7, columns},
		{"chapiteau", "cubique", [&] (const Pieces &p) { return static_cast<double> (Of (p, "roman.cubique").size ()); }, 0, 8, columns},
		{"hauteurChapiteau", "0.9", [&] (const Pieces &p) { return hi (Of (p, rc::kTurned).at (1), 2); }, 2.85, 2.95, columns},
		{"surhaussement", "0.2", [&] (const Pieces &p) { return bay (p[kSouthNave], -5.4, -0.09, 8.0).hi[2]; }, 5.9, 6.1},
		{"fenetresBasCote", "non", [&] (const Pieces &p) { return static_cast<double> (p[kSouthAisle].f.size () > 12); }, 1, 0},
		{"cadres", "oui", blocks, 20, 20 + 2 * 7, {{"dosseret", "0"}}},
		{"plafond", "oui", [&] (const Pieces &p) { return static_cast<double> (Of (p, "roman.prisme").size ()); }, 5, 6, {{"hauteur", "17"}}},
		{"largeur", "10", [&] (const Pieces &p) { return lo (p[kNorthNave], 1); }, 4.5, 5.0},
		{"basCote", "4.5", [&] (const Pieces &p) { return lo (p[kNorthAisle], 1); }, 9.6, 9.9},
		{"travee", "5", [&] (const Pieces &p) { return hi (p[kSouthNave], 0); }, 13.0, 12.5},
		{"travees", "4", [&] (const Pieces &p) { return hi (p[kSouthNave], 0); }, 13.0, 10.4},
		{"pile", "1.3", [&] (const Pieces &p) { return hi (p[kFirstBlock], 0) - lo (p[kFirstBlock], 0); }, 0.7, 0.9},
		{"epaisseur", "1", [&] (const Pieces &p) { return hi (p[kNorthNave], 1); }, 5.4, 5.5},
		{"hauteur", "17.5", [&] (const Pieces &p) { return hi (p[kEast], 2); }, 18.66, 19.66},
		{"hauteurBasCote", "6.5", [&] (const Pieces &p) { return hi (Of (p, "roman.prisme")[1], 2); }, 8.64, 8.74},
		{"pente", "0.35", [&] (const Pieces &p) { return hi (p[kEast], 2); }, 18.66, 16.5 + 5.4 * 0.35},
		{"naissance", "3.5", [&] (const Pieces &p) { return bay (p[kSouthNave], -5.4, -0.09, 8.0).hi[2]; }, 5.9, 5.55},
		{"dosseret", "0.2", [&] (const Pieces &p) { return hi (p[kFirstBlock], 1); }, -4.35, -4.3},
		{"dosseret", "0", blocks, 36, 20},
		{"imposte", "0.1", [&] (const Pieces &p) { return hi (p[kFirstBlock + 2], 1); }, -4.27, -4.25},
		{"imposte", "0", blocks, 36, 28},
		{"abside", "6", [&] (const Pieces &p) { return hi (p[kApse], 1); }, 4.4, 3.9},
		{"hauteurAbside", "5.5", [&] (const Pieces &p) { return hi (p[kApse], 2); }, 6.0, 5.5},
		{"fenetresAbside", "0", [&] (const Pieces &p) { return BoxWhere (p[kApse], [] (const rc::V3 &v) { return v[2] > 0.1 && v[2] < 5.9; }).hi[2] > 0 ? 1.0 : 0.0; }, 1, 0},
		{"fenetre", "0.8", [&] (const Pieces &p) { const Box b = bay (p[kSouthAisle], -10.5, 1.0, 6.0); return b.hi[0] - b.lo[0]; }, 0.9, 0.8},
		{"elancement", "2", [&] (const Pieces &p) { return bay (p[kSouthNave], -5.4, 10.0, 15.5).hi[2]; }, 13.78, 12.7},
		{"elancementBas", "2.4", [&] (const Pieces &p) { return bay (p[kSouthAisle], -10.5, 1.0, 6.0).hi[2]; }, 5.2, 5.56},
		{"appuiHaut", "11.2", [&] (const Pieces &p) { return bay (p[kSouthNave], -5.4, 10.0, 15.5).lo[2]; }, 10.9, 11.2},
		{"appuiBasCote", "3", [&] (const Pieces &p) { return bay (p[kSouthAisle], -10.5, 1.0, 6.0).lo[2]; }, 3.4, 3.0},
		{"ebrasement", "1.5", [&] (const Pieces &p) { const Box b = bay (p[kSouthAisle], -9.6, 1.0, 6.2); return b.hi[0] - b.lo[0]; }, 1.53, 1.35},
		{"portail", "1.8", [&] (const Pieces &p) { return BoxWhere (p[kWest], [&] (const rc::V3 &v) { return Near (v[0], -13.0) && door (v); }).hi[2]; }, 4.0, 3.6},
		{"ressauts", "1", [&] (const Pieces &p) { return BoxWhere (p[kWest], door).hi[1]; }, 1.44, 1.22},
		{"marches", "3", [&] (const Pieces &p) { return hi (Of (p, rc::kCourse).back (), 2); }, 0.32, 0.48},
		{"marches", "0", [&] (const Pieces &p) { return static_cast<double> (Of (p, rc::kCourse).size ()); }, 2, 0},
		{"tympan", "oui", [&] (const Pieces &p) { return static_cast<double> (Of (p, rc::kLintel).size () + Of (p, rc::kTympanum).size ()); }, 0, 2},
		{"saillie", "0.5", [&] (const Pieces &p) { return lo (Of (p, "roman.boite")[24], 1); }, -10.8, -11.0},
		{"saillie", "0", blocks, 36, 24},
		{"charpente", "non", [&] (const Pieces &p) { return static_cast<double> (rc::Timbers (p).size ()); }, 295, 0},
		{"faitieres", "non", [&] (const Pieces &p) { return static_cast<double> (rc::DecorCount (p, rc::kRidge)); }, 40, 0},
		{"corniche", "oui", [&] (const Pieces &p) { return static_cast<double> (rc::DecorCount (p, rc::kCorbel)); }, 0, 23},
		{"bandeaux", "oui", [&] (const Pieces &p) { return static_cast<double> (rc::DecorCount (p, rc::kMoulding)); }, 0, 3 + 2 * 21 + 4},
		{"encadrements", "oui", [&] (const Pieces &p) { return static_cast<double> (rc::DecorCount (p, rc::kJambStone)); }, 0, 256},
		{"chaines", "oui", [&] (const Pieces &p) { return static_cast<double> (rc::DecorCount (p, rc::kQuoin)); }, 0, 76},
		{"vantaux", "ouverts", [&] (const Pieces &p) { const Pieces q = Of (p, rc::kPanel); return q.empty () ? 0.0 : lo (q[0], 0); }, 0, -13.0 + 0.084},
		{"vantaux", "fermes", [&] (const Pieces &p) { const Pieces q = Of (p, rc::kPanel); return q.empty () ? 0.0 : lo (q[0], 0); }, 0, -13.0 - 0.079},
		{"vitrages", "oui", [&] (const Pieces &p) { return static_cast<double> (rc::DecorCount (p, rc::kPanel)); }, 0, 11 * 6 + 17 * 4},
		{"materiaux", "non", [&] (const Pieces &p) { const auto &v = p[kSouthNave].v; return static_cast<double> (std::count_if (v.begin (), v.end (), [] (const rc::V3 &q) { return Near (q[2], 8.54); })); }, 2, 0},
		{"segments", "160", [&] (const Pieces &p) { return p[kCrown].f.size () > 5000 ? 1.0 : 0.0; }, 0, 1},
	};
	std::set<std::string> seen;
	for (const Effect &e : effects)
	{
		sg::GrammarParameters changed = e.with;
		changed[e.name] = e.value;
		EXPECT_NEAR (e.measure (Derive (e.with)), e.before, 1e-5) << e.name << " avant";
		EXPECT_NEAR (e.measure (Derive (changed)), e.after, 1e-5) << e.name << " = " << e.value;
		seen.insert (e.name);
	}
	for (const auto &[name, value] : sg::Instantiate (sg::RomanesqueBasilicaGrammar (), {}).parameters)
		EXPECT_EQ (seen.count (name), 1u) << "parametre sans effet mesure : " << name;
}

// --- matieres ---

TEST (TEST_cgarchi_romanesque_basilica, each_kind_of_face_has_the_matter_of_the_register)
{
	const Model m = ModelOf ({});
	const auto matterOf = [&] (const std::string &terminal, const std::function<bool (const Facet &)> &which) {
		std::set<Matter> found;
		for (const Facet &f : m.facets)
			if (f.terminal == terminal && which (f))
				found.insert (f.matter);
		return found;
	};
	const auto on = [] (const Facet &f, int k, double at) {
		return std::all_of (f.p.begin (), f.p.end (), [&] (const rc::V3 &p) { return std::fabs (std::fabs (p[k]) - at) < 1e-4; });
	};
	const auto below = [] (const Facet &f, double z) { return (f.p[0][2] + f.p[1][2] + f.p[2][2]) / 3.0 < z; };
	const std::set<Matter> stone {Matter::CutStone}, rubble {Matter::Rubble}, plaster {Matter::Plaster}, tile {Matter::Tile};
	EXPECT_EQ (matterOf ("roman.sol", [] (const Facet &) { return true; }), std::set<Matter> {Matter::Paving});
	EXPECT_EQ (matterOf (rc::kCourse, [] (const Facet &) { return true; }), std::set<Matter> {Matter::Paving});
	EXPECT_EQ (matterOf ("roman.boite", [] (const Facet &) { return true; }), stone);
	EXPECT_EQ (matterOf ("roman.bois", [] (const Facet &) { return true; }), std::set<Matter> {Matter::Timber});
	EXPECT_EQ (matterOf ("roman.prisme", [] (const Facet &) { return true; }), (std::set<Matter> {Matter::CutStone, Matter::Tile}));
	EXPECT_EQ (matterOf ("roman.prisme", [&] (const Facet &f) { return on (f, 0, 14.15); }), tile);
	EXPECT_EQ (matterOf ("roman.prisme", [&] (const Facet &f) { return on (f, 0, 13.85); }), stone);   // solins
	// Mur de nef : enduit vers la nef et sous l'appentis, moellon au-dessus.
	EXPECT_EQ (matterOf ("roman.mur", [&] (const Facet &f) { return on (f, 1, 4.5); }), plaster);
	EXPECT_EQ (matterOf ("roman.mur", [&] (const Facet &f) { return on (f, 1, 5.4) && std::fabs (f.p[0][0]) < 13.001 && below (f, 8.54); }), plaster);
	EXPECT_EQ (matterOf ("roman.mur", [&] (const Facet &f) { return on (f, 1, 5.4) && !below (f, 8.54); }), rubble);
	// Bas-cote : enduit dedans, moellon dehors.
	EXPECT_EQ (matterOf ("roman.mur", [&] (const Facet &f) { return on (f, 1, 9.6); }), plaster);
	EXPECT_EQ (matterOf ("roman.mur", [&] (const Facet &f) { return on (f, 1, 10.5); }), rubble);
	EXPECT_EQ (matterOf ("roman.mur", [&] (const Facet &f) { return on (f, 0, 13.0) && std::fabs (f.n[0]) > 0.999 && std::fabs (f.p[0][1]) < 10.4 && std::fabs (f.p[0][1]) > 5.5; }), plaster);
	EXPECT_EQ (matterOf ("roman.mur", [&] (const Facet &f) { return on (f, 0, 13.9) && f.n[0] < 0.0; }), rubble);
	// Joues des arcades et des fenetres.
	EXPECT_EQ (matterOf ("roman.mur", [&] (const Facet &f) {
		           return std::fabs (f.n[1]) < 0.9 && std::fabs (f.p[0][0]) < 12.9 && f.p[0][2] > -0.09 && f.p[0][2] < 16.0 && std::fabs (f.p[0][1]) > 4.4;
	           }), stone);
}

// Une face non enfouie dans une autre piece est vue de dedans ou de dehors : dans la
// nef, les bas-cotes et l'abside, jamais de moellon ; dehors, jamais d'enduit, et un
// enduit n'a jamais le ciel au-dessus de lui.
TEST (TEST_cgarchi_romanesque_basilica, no_plaster_is_seen_outside_and_no_rubble_inside)
{
	for (const sg::GrammarParameters &params : kSettings)
	{
		SCOPED_TRACE (Text (params));
		Seen seen = Look (ModelOf (params));
		EXPECT_GT (seen.plaster[Where::Nave], 1000u);
		EXPECT_GT (seen.plaster[Where::Aisle], 1000u);
		EXPECT_GT (seen.plaster[Where::Apse], 100u);
		EXPECT_GT (seen.rubble[Where::Outside], 1000u);
		EXPECT_EQ (seen.rubble[Where::Nave], 0u);
		EXPECT_EQ (seen.rubble[Where::Aisle], 0u);
		EXPECT_EQ (seen.rubble[Where::Apse], 0u);
		EXPECT_EQ (seen.plaster[Where::Outside], 0u);
		EXPECT_EQ (seen.plasterUnderSky, 0u);
	}
}

// Dans un meme plan, enduit et moellon ne se rencontrent que sous une autre piece.
TEST (TEST_cgarchi_romanesque_basilica, plaster_meets_rubble_in_a_plane_only_where_it_is_hidden)
{
	for (const sg::GrammarParameters &params : kSettings)
	{
		const rc::Tally seams = rc::VisibleSeams (ModelOf (params));
		EXPECT_GT (seams.tested, 200u) << Text (params);
		EXPECT_EQ (seams.bad, 0u) << "sur " << seams.tested << " points ; " << Text (params);
	}
}

// Les controles des matieres voient un parement de nef tout en moellon ou tout en
// enduit, et une ligne de partage au-dessus de l'appentis.
TEST (TEST_cgarchi_romanesque_basilica, the_matter_checks_fail_on_misplaced_matters)
{
	const Model good = ModelOf ({});
	const auto naveWall = [] (const Facet &f) { return f.terminal == "roman.mur" && f.n[1] < -0.999 && std::fabs (f.p[0][1] + 5.4) < 1e-4; };
	for (const Matter matter : {Matter::Rubble, Matter::Plaster})
	{
		Model m = good;
		for (Facet &f : m.facets)
			if (naveWall (f))
				f.matter = matter;
		Seen seen = Look (m);
		EXPECT_GT (matter == Matter::Rubble ? seen.rubble[Where::Aisle] : seen.plaster[Where::Outside], 500u);
		EXPECT_GT (rc::UnmirroredMatters (m, 3e-3).bad, 100u);
	}
	// Sans l'appentis sud, la ligne se voit, et l'enduit du bas-cote est sous le ciel.
	Model bare;
	std::size_t first = 0, roofs = 0;
	for (std::size_t i = 0; i < good.pieces.size (); ++i)
	{
		const std::size_t count = good.pieces[i].f.size ();
		if (good.pieces[i].terminal != "roman.prisme" || ++roofs != 2)
		{
			bare.pieces.push_back (good.pieces[i]);
			bare.facets.insert (bare.facets.end (), good.facets.begin () + static_cast<std::ptrdiff_t> (first), good.facets.begin () + static_cast<std::ptrdiff_t> (first + count));
		}
		first += count;
	}
	EXPECT_GT (rc::VisibleSeams (bare).bad, 100u);
	bare.values = good.values;
	EXPECT_GT (Look (bare).plasterUnderSky, 100u);
}

// Sans materiaux, memes pieces, hors des trois parements partages : murs de nef et
// mur est, de meme volume.
TEST (TEST_cgarchi_romanesque_basilica, the_plain_model_only_joins_the_shared_faces)
{
	for (sg::GrammarParameters params : kSettings)
	{
		const Model with = ModelOf (params);
		params["materiaux"] = "non";
		const Model without = ModelOf (params);
		ASSERT_EQ (with.pieces.size (), without.pieces.size ());
		for (std::size_t i = 0; i < with.pieces.size (); ++i)
		{
			SCOPED_TRACE (Text (params) + "piece " + std::to_string (i));
			const rc::Piece &a = with.pieces[i], &b = without.pieces[i];
			if (i != kSouthNave && i != kNorthNave && i != kEast)
			{
				EXPECT_EQ (a.v, b.v);
				EXPECT_EQ (a.f, b.f);
				continue;
			}
			EXPECT_EQ (rc::Defect (b), "");
			EXPECT_NEAR (rc::Volume (a), rc::Volume (b), 1e-4);
			const std::set<rc::V3> cut (a.v.begin (), a.v.end ()), whole (b.v.begin (), b.v.end ());
			EXPECT_TRUE (std::includes (cut.begin (), cut.end (), whole.begin (), whole.end ()));
			EXPECT_EQ (cut.size () - whole.size (), i == kEast ? static_cast<std::size_t> (with.values.at ("segments")) / 2 + 3 : 2u);
		}
	}
}

// --- refus ---

TEST (TEST_cgarchi_romanesque_basilica, impossible_settings_are_refused_by_name)
{
	struct Case
	{
		sg::GrammarParameters params;
		const char *subject, *motif;
	};
	// Dans l'ordre des contraintes de la grammaire.
	const std::vector<Case> cases = {
		{{{"dosseret", "0.0099"}}, "dosseret", "saillie des dosserets trop faible"},
		{{{"imposte", "0.0099"}}, "imposte", "saillie des tailloirs trop faible"},
		{{{"saillie", "0.0099"}}, "saillie", "saillie des contreforts trop faible"},
		{{{"penteBasCote", "0.19"}}, "penteBasCote", "trop plat"},
		{{{"travee", "2"}, {"pile", "1.1"}}, "pile", "trop larges pour la travee"},
		{{{"pile", "0.5"}}, "pile", "trop etroite pour ses dosserets"},
		{{{"naissance", "6.4"}}, "naissance", "plus hautes que l'appentis"},
		{{{"pente", "1.2"}, {"dosseret", "0.5"}, {"imposte", "0.3"}, {"travee", "2.6"}, {"basCote", "1.5"}, {"naissance", "8.2"}}, "naissance", "tailloirs trop pres de l'appentis"},
		{{{"supports", "colonnes"}, {"imposte", "0"}}, "imposte", "colonnes sans tailloir"},
		{{{"supports", "colonnes"}, {"naissance", "2.5"}}, "naissance", "colonnes trop courtes"},
		{{{"supports", "colonnes"}, {"colonne", "1.2"}, {"naissance", "5"}}, "colonne", "colonnes trop grosses"},
		{{{"supports", "colonnes"}, {"chapiteau", "cubique"}, {"hauteurChapiteau", "0.8"}}, "hauteurChapiteau", "chapiteau cubique trop bas"},
		{{{"appuiHaut", "8.8"}}, "appuiHaut", "prises dans l'appentis"},
		{{{"naissance", "6.2"}, {"travee", "5.2"}, {"dosseret", "0"}, {"imposte", "0"}, {"appuiHaut", "8.9"}, {"ebrasement", "2.5"}, {"fenetre", "1.5"}}, "appuiHaut", "trop pres des arcades"},
		{{{"hauteur", "11.7"}}, "hauteur", "mur de la nef trop bas"},
		{{{"appuiBasCote", "3.8"}}, "hauteurBasCote", "mur de bas-cote trop bas"},
		{{{"appuiBasCote", "0.5"}}, "appuiBasCote", "appui des fenetres des bas-cotes trop bas"},
		{{{"travee", "2"}, {"pile", "0.7"}, {"fenetre", "1.1"}, {"elancement", "1"}, {"ebrasement", "1.7"}}, "fenetre", "trop large pour la travee, ebrasement compris"},
		{{{"pile", "3"}, {"fenetre", "1.5"}, {"elancement", "1"}}, "fenetre", "entre deux dosserets"},
		{{{"travee", "2"}, {"pile", "0.7"}, {"dosseret", "0"}, {"fenetre", "1.5"}, {"elancement", "1"}, {"ebrasement", "1"}}, "fenetre", "entre deux contreforts"},
		{{{"basCote", "1.5"}}, "fenetre", "trop large pour le bas-cote"},
		{{{"abside", "8.6"}}, "abside", "plus large que la nef"},
		{{{"hauteurAbside", "11.1"}}, "hauteurAbside", "plus haute que le pignon est"},
		{{{"abside", "4"}}, "fenetre", "trop larges pour l'abside"},
		{{{"hauteurAbside", "3"}}, "fenetre", "trop haute pour l'abside"},
		{{{"epaisseur", "0.5"}}, "ressauts", "plus profonds que le mur"},
		{{{"largeur", "4"}, {"abside", "3"}, {"fenetresAbside", "0"}, {"portail", "4"}}, "portail", "plus large que la nef"},
		{{{"largeur", "4"}, {"abside", "3"}, {"fenetresAbside", "0"}, {"portail", "3.8"}, {"ressauts", "3"}, {"epaisseur", "0.8"}}, "portail", "trop large pour la facade"},
		{{{"portail", "4"}, {"ebrasement", "2"}, {"ressauts", "3"}, {"hauteurBasCote", "6.3"}, {"pente", "0.2"}, {"naissance", "3"}, {"appuiHaut", "8.6"}, {"appuiBasCote", "3"}}, "portail", "trop haut sous la fenetre de facade"},
		{{{"largeur", "4"}, {"basCote", "5"}, {"abside", "3"}, {"fenetresAbside", "0"}, {"fenetre", "2"}, {"elancement", "1"}, {"ebrasement", "2"}, {"saillie", "0"}, {"appuiHaut", "9.8"}, {"hauteurBasCote", "6.8"}}, "fenetre", "fenetre de facade plus large que la nef"},
		{{{"plafond", "oui"}, {"appuiHaut", "10.3"}}, "plafond", "plus hauts que le plafond"},
		{{{"travee", "2"}, {"travees", "10"}, {"pile", "0.7"}, {"dosseret", "0"}, {"imposte", "0"}, {"saillie", "0"}, {"pente", "0.2"}, {"epaisseur", "0.5"}, {"ressauts", "1"}, {"fenetre", "1.2"}, {"elancement", "1"}, {"ebrasement", "1.5"}, {"fenetresAbside", "0"}, {"naissance", "3"}, {"hauteur", "10.8"}}, "fenetre", "fenetre haute prise dans l'appui d'une ferme"},
		{{{"travee", "2"}, {"travees", "10"}, {"pile", "0.7"}, {"dosseret", "0"}, {"imposte", "0"}, {"saillie", "0"}, {"pente", "0.2"}, {"epaisseur", "0.5"}, {"ressauts", "1"}, {"fenetre", "1.2"}, {"elancement", "1"}, {"ebrasement", "1.5"}, {"fenetresAbside", "0"}, {"naissance", "3"}, {"appuiBasCote", "4.7"}}, "fenetre", "fenetre de bas-cote prise dans l'appui d'une demi-ferme"},
		{{{"naissance", "6"}}, "naissance", "tailloirs trop pres des entraits"},
		{{{"naissance", "6.1"}, {"dosseret", "0"}, {"imposte", "0"}}, "naissance", "prises dans la muraillere"},
		{{{"marches", "3"}, {"hauteurAbside", "2.3"}, {"fenetresAbside", "0"}}, "marches", "cul-de-four trop bas"},
		{{{"marches", "3"}, {"hauteurAbside", "3.5"}}, "marches", "trop pres du sol du sanctuaire"},
	};
	std::size_t requires_ = 0;
	std::string text (sg::RomanesqueBasilicaGrammarText ());
	text.resize (text.find ("\n# Transept et choeur"));   // les contraintes suivantes sont celles du transept
	for (std::size_t at = text.find ("\nrequire "); at != std::string::npos; at = text.find ("\nrequire ", at + 1))
		++requires_;
	EXPECT_EQ (cases.size (), requires_) << "un cas par contrainte de la grammaire";
	for (const Case &c : cases)
	{
		const Refusal r = RefusalOf (OnLowNave (c.params));
		EXPECT_EQ (r.category, "contrainte") << c.motif;
		EXPECT_EQ (r.subject, c.subject) << c.motif << " : " << r.message;
		EXPECT_NE (r.message.find (c.motif), std::string::npos) << c.motif << " / " << r.message;
		// Les refus dus a la charpente, avant les deux du sanctuaire, cessent avec elle.
		if (&c >= &cases[cases.size () - 6] && &c < &cases[cases.size () - 2])
		{
			sg::GrammarParameters bare = OnLowNave (c.params);
			bare["charpente"] = "non";
			EXPECT_EQ (RefusalOf (bare).message, "") << c.motif;
			const Model free = ModelOf (Unconstrained (), OnLowNave (c.params));
			EXPECT_TRUE (rc::NearBays (free, ShellOf (free), kRefusedReach, 0.02, 1) > 0 || TimberNearImpost (free)) << c.motif << " : refus sans bois pres d'une baie ni d'un tailloir";
		}
	}
}

// Le tailloir d'une colonne suit le plus large de la pile et du mur : chaque reglage que ces deux refus conseillent en sort.
TEST (TEST_cgarchi_romanesque_basilica, the_advice_of_the_capital_refusals_leads_to_a_model)
{
	struct Advice
	{
		sg::GrammarParameters refused;
		const char *subject;
		std::vector<sg::GrammarParameters> cures;
	};
	sg::GrammarParameters wide = kPaulinzella;
	wide["imposte"] = "0.2";
	wide["pile"] = "0.5";
	sg::GrammarParameters wall = kPaulinzella;
	wall["imposte"] = "0.2";
	wall["epaisseur"] = "0.9";
	const sg::GrammarParameters stout = {{"supports", "colonnes"}, {"colonne", "1.2"}, {"naissance", "5"}, {"pile", "0.9"}};
	const std::vector<Advice> cases = {
		{wide, "hauteurChapiteau", {{{"hauteurChapiteau", "1.3"}}, {{"imposte", "0.1"}}, {{"epaisseur", "0.9"}}}},
		{[&] { sg::GrammarParameters p = wall; p["pile"] = "1.3"; return p; } (), "hauteurChapiteau", {{{"pile", "0.9"}}}},
		{stout, "colonne", {{{"colonne", "0.8"}}, {{"imposte", "0.3"}}, {{"pile", "1.4"}}, {{"epaisseur", "1.4"}}}},
	};
	for (const Advice &a : cases)
	{
		const Refusal r = RefusalOf (a.refused);
		EXPECT_EQ (r.subject, a.subject) << r.message;
		for (const sg::GrammarParameters &cure : a.cures)
		{
			sg::GrammarParameters params = a.refused;
			for (const auto &[name, value] : cure)
			{
				params[name] = value;
				EXPECT_NE (r.message.find (name), std::string::npos) << name << " tu par : " << r.message;
			}
			EXPECT_EQ (RefusalOf (params).message, "") << Text (params);
		}
	}
}

// Une combinaison a la limite exacte d'une contrainte est admise : cotes au dixieme.
TEST (TEST_cgarchi_romanesque_basilica, limits_met_exactly_are_accepted)
{
	const sg::GrammarParameters bare = {{"segments", "32"}, {"travees", "2"}, {"fenetresAbside", "0"}, {"ressauts", "0"}};
	const auto accepted = [&] (sg::GrammarParameters params) {
		params.insert (bare.begin (), bare.end ());
		EXPECT_EQ (RefusalOf (OnLowNave (params)).message, "") << Text (params);
	};
	for (int width = 40; width <= 125; ++width)
		for (const int thickness : {5, 7, 9, 11})   // C14
			accepted ({{"largeur", Tenths (width)}, {"abside", Tenths (width - 6)}, {"epaisseur", Tenths (thickness)}, {"hauteur", "25"}});
	for (int bay = 21; bay <= 80; ++bay)   // C1, tailloirs de 0,1 m
		accepted ({{"travee", Tenths (bay)}, {"pile", Tenths (std::min (30, bay - 10))}, {"imposte", "0.1"}, {"dosseret", "0"}, {"naissance", "2"}, {"fenetre", "0.4"}});
	for (int height = 35; height <= 90; ++height)   // C7 et C8, fenetres de 0,5 x 1 m
	{
		const sg::GrammarParameters windows = {{"fenetre", "0.5"}, {"elancement", "2"}, {"ebrasement", "1"}, {"naissance", "2"}};
		sg::GrammarParameters low = windows, high = windows;
		low.insert ({{"hauteurBasCote", Tenths (height)}, {"appuiBasCote", Tenths (height - 12)}, {"appuiHaut", "11.6"}, {"hauteur", "25"}});
		high.insert ({{"hauteur", Tenths (height + 65)}, {"appuiHaut", Tenths (height + 53)}, {"hauteurBasCote", "5"}, {"appuiBasCote", "2"}, {"hauteurAbside", "2"}});
		accepted (low);
		if (height >= 40)
			accepted (high);
	}
}

TEST (TEST_cgarchi_romanesque_basilica, nearly_null_values_give_a_closed_mesh)
{
	for (const char *name : {"dosseret", "imposte", "saillie"})
	{
		const std::vector<rc::Piece> pieces = Derive ({{name, "0.01"}});
		for (const rc::Piece &p : pieces)
			EXPECT_EQ (rc::Defect (p), "") << name << " " << p.terminal;
		EXPECT_LT (rc::CoplanarOverlap (pieces), 1e-3) << name;
		EXPECT_EQ (RefusalOf ({{name, "0.0000001"}}).subject, name);
	}
	for (const rc::Piece &p : Derive ({{"ebrasement", "1.00001"}}))
		EXPECT_EQ (rc::Defect (p), "") << p.terminal;
}

// Bornes de chaque reglage, puis tirages : un maillage ferme, sans superposition ni
// toit traverse, ou une contrainte de la grammaire. Un refus d'un terminal
// (primitive) serait une contrainte manquante.
namespace
{

struct DomainCase
{
	Basilica::Settings settings;
	std::string what;
};

std::vector<DomainCase> DomainCases ()
{
	// Les cotes du transept sont balayees dans son fichier.
	static const std::set<std::string> ofTransept = {"bras", "choeur", "arcCroisee", "retraitCroisee", "absidiole", "fenetresPignon"};
	std::vector<Basilica::FloatRange> reals;
	std::vector<Basilica::IntRange> integers;
	std::copy_if (Basilica::FloatRanges ().begin (), Basilica::FloatRanges ().end (), std::back_inserter (reals), [] (const Basilica::FloatRange &r) { return ofTransept.count (r.grammar) == 0; });
	std::copy_if (Basilica::IntRanges ().begin (), Basilica::IntRanges ().end (), std::back_inserter (integers), [] (const Basilica::IntRange &r) { return ofTransept.count (r.grammar) == 0; });
	std::vector<DomainCase> cases;
	for (const Basilica::FloatRange &r : reals)
		for (const float value : {r.min, r.max})
		{
			Basilica::Settings s;
			s.cornices = s.stringCourses = s.openingSurrounds = s.quoins = s.tympanum = s.doorLeaves = s.glazing = 0;
			s.*r.field = value;
			cases.push_back ({s, r.name});
		}
	for (const Basilica::IntRange &r : integers)
		for (const int value : {r.min, r.max})
		{
			Basilica::Settings s;
			s.*r.field = value;
			cases.push_back ({s, r.name});
		}

	// mt19937 est le meme partout ; les distributions de la bibliotheque standard
	// ne le sont pas. Un reglage sur deux garde son defaut.
	std::mt19937 random (20261228u);
	const auto unit = [&] { return static_cast<float> (random () % 100001u) / 100000.f; };
	for (int i = 0; i < 1500; ++i)
	{
		const bool wide = i % 5 == 0;
		Basilica::Settings s;
		for (const Basilica::FloatRange &r : reals)
		{
			const float u = unit (), d = s.*r.field;
			if (random () % 2u == 0)
				s.*r.field = std::clamp (wide ? r.min + u * (r.max - r.min) : d * (0.6f + 0.8f * u), r.min, r.max);
		}
		for (const Basilica::IntRange &r : integers)
			s.*r.field = r.min + static_cast<int> (random () % static_cast<unsigned> (r.max - r.min + 1));
		s.segments = 32 + static_cast<int> (random () % 4u) * 23;
		s.roofFraming = i % 4 == 3 ? 1 : 0;
		s.cornices = i % 5 < 3 ? 0 : 1;
		s.stringCourses = i % 7 < 4 ? 0 : 1;
		s.openingSurrounds = i % 6 < 5 ? 0 : 1;
		s.quoins = i % 11 < 10 ? 0 : 1;
		s.doorLeaves = i % 8 == 7 ? 2 : i % 3 == 2 ? 1 : 0;
		s.glazing = i % 9 < 7 ? 0 : 1;
		s.ridgeTiles = i % 14 == 13 ? 1 : 0;
		s.tympanum = i % 4 < 2 ? 0 : 1;
		s.supports = i % 5 < 2 ? 1 : 0;
		s.capital = i % 10 < 5 ? 0 : 1;
		s.arcadeFrames = i % 3 == 0 ? 0 : 1;
		if (i % 6 == 0)
			s.pilasterProjection = 0.f;
		s.flatCeiling = i % 7 == 0 ? 0 : 1;
		s.aisleWindows = i % 13 < 2 ? 1 : 0;
		if (i % 2 == 0)
			s.aisleRoofSlope = s.roofSlope * (0.6f + 0.8f * unit ());
		else if (!wide)
			s.aisleRoofSlope = 0.f;
		cgarchi::ClampRomanesqueBasilicaSettings (s);
		cases.push_back ({s, "tirage " + std::to_string (i)});
	}
	return cases;
}

} // namespace

// Le balayage est partage en tests independants ; ensemble, ils jugent chaque cas une fois.
constexpr std::size_t kDomainParts = 8;

class RomanesqueBasilicaDomain : public testing::TestWithParam<std::size_t>
{
};

TEST_P (RomanesqueBasilicaDomain, every_setting_gives_a_closed_mesh_or_a_named_constraint)
{
	std::size_t blind = 0, columned = 0, cushions = 0, ceilings = 0, frames = 0, meshes = 0, refusals = 0, framed = 0, decorated = 0, framings = 0, timberRefusals = 0, open = 0, omitted = 0, glazed = 0, tiled = 0, braced = 0, unbraced = 0;
	std::map<std::string, std::size_t> motifs;
	const auto judge = [&] (const Basilica::Settings &s, const std::string &what) {
		const sg::GrammarParameters params = cgarchi::RomanesqueBasilicaGrammarParameters (s);
		Model full;
		const Refusal r = RefusalOf ([&] { full = ModelOf (params); });
		if (!r.message.empty ())
		{
			EXPECT_EQ (r.category, "contrainte") << r.message << "\n" << what << " " << Text (params);
			++refusals;
			++motifs[r.subject];
			// Ni le decor, ni les tuiles faitieres, ni les vantaux, ni les vitrages ne sont la cause d'un refus.
			sg::GrammarParameters bare = params;
			bare["corniche"] = bare["bandeaux"] = bare["encadrements"] = bare["chaines"] = bare["vantaux"] = bare["vitrages"] = bare["faitieres"] = bare["tympan"] = "non";
			EXPECT_EQ (RefusalOf (bare).message, r.message) << Text (params);
			if (r.message.find ("d'une ferme") != std::string::npos || r.message.find ("demi-ferme") != std::string::npos ||
			    r.message.find ("des entraits") != std::string::npos || r.message.find ("muraillere") != std::string::npos)
			{
				++timberRefusals;
				const Model m = ModelOf (Unconstrained (), bare);
				EXPECT_TRUE (rc::NearBays (m, ShellOf (m), kRefusedReach, 0.02, 1) > 0 || TimberNearImpost (m)) << r.message << "\n" << what << " " << Text (params);
			}
			return;
		}
		++meshes;
		if (s.supports == 1)
		{
			const std::string standing = ColumnFaults (full);
			EXPECT_EQ (standing, "") << what << " " << Text (params);
			++columned;
			cushions += s.capital == 1 ? 1 : 0;
		}
		EXPECT_EQ (ArcadesStopped (full), 0u) << what << " " << Text (params);
		blind += s.aisleWindows == 1 ? 1 : 0;
		ceilings += s.flatCeiling == 0 ? 1 : 0;
		frames += s.arcadeFrames == 0 && FramePosts (full) > 0 ? 1 : 0;
		for (const rc::Piece &p : full.pieces)
			EXPECT_EQ (rc::Defect (p, 1e-6), "") << p.terminal << "\n" << what << " " << Text (params);
		EXPECT_LT (rc::CoplanarOverlap (full.pieces), 1e-2) << what << " " << Text (params);
		const rc::FittingFaults fittings = rc::FittingFaultsOf (full);
		EXPECT_EQ (fittings.Bad (), 0u) << fittings.Text () << "\n" << what << " " << Text (params);
		if (s.ridgeTiles == 0)
		{
			const rc::RidgeFaults ridges = rc::RidgeFaultsOf (full);
			EXPECT_EQ (ridges.Bad (), 0u) << ridges.Text () << "\n" << what << " " << Text (params);
			EXPECT_EQ (ridges.lines, 1u) << what << " " << Text (params);
			++tiled;
		}
		else
			EXPECT_EQ (rc::RidgeCount (full), 0u) << what << " " << Text (params);
		const StrutFaults struts = StrutFaultsOf (full);
		EXPECT_EQ (struts.Bad (), 0u) << struts.Text () << "\n" << what << " " << Text (params);
		EXPECT_EQ (struts.ties, s.roofFraming == 0 ? 2u * static_cast<unsigned> (s.bays - 1) : 0u) << what << " " << Text (params);
		braced += struts.struts > 0 ? 1 : 0;
		unbraced += struts.ties > 0 && struts.struts == 0 ? 1 : 0;
		const Model m = rc::StructureOf (full);
		const Rise rise = RiseOf (m);
		EXPECT_LT (rise.walls, 1e-4) << what << " " << Text (params);
		EXPECT_LT (rise.blocks, -0.09) << what << " " << Text (params);
		framed += s.roofFraming == 0 ? 1 : 0;
		const rc::TimberFaults faults = rc::FaultsOf (m, ShellOf (m));
		EXPECT_EQ (faults.tested == 0, s.roofFraming == 1) << what << " " << Text (params);
		EXPECT_EQ (faults.Bad (), 0u) << faults.above << " " << faults.outside << " " << faults.bared << " " << faults.low << "\n" << what << " " << Text (params);
		if (s.roofFraming == 0)
		{
			EXPECT_EQ (rc::NearBays (m, ShellOf (m), kKeptReach, 0.1), 0u) << what << " " << Text (params);
			EXPECT_FALSE (TimberNearImpost (m)) << what << " " << Text (params);
			EXPECT_EQ (rc::Unsupported (m), std::vector<std::size_t> ()) << what << " " << Text (params);
		}
		const rc::ClearBays clear = rc::LookThroughBays (full);
		EXPECT_EQ (clear.stopped, 0u) << what << " " << Text (params);
		EXPECT_EQ (clear.portalStopped, 0u) << what << " " << Text (params);
		EXPECT_EQ (clear.wayStopped + clear.leafLeaks + clear.glassLeaks, 0u) << clear.wayStopped << " " << clear.leafLeaks << " " << clear.glassLeaks << "\n" << what << " " << Text (params);
		EXPECT_EQ (clear.glazed, s.glazing == 1 ? 0u : clear.bays - (rc::ApseGlass (full) > 0 ? 0u : static_cast<unsigned> (s.apseWindows))) << what << " " << Text (params);
		const bool doors = rc::FittingCount (full, rc::Fitting::Door) > 0;
		EXPECT_TRUE (s.doorLeaves == 0 || doors == (s.doorLeaves == 1)) << what << " " << Text (params);
		if (s.glazing == 0)
			rc::ExpectApseGlazing (full, rc::OpeningsOf (full));
		if (s.doorLeaves == 0)
		{
			sg::GrammarParameters shut = params;
			shut["vantaux"] = "fermes";
			rc::ExpectRoomForLeaves (full, ModelOf (shut));
		}
		open += s.doorLeaves == 0 && doors ? 1 : 0;
		omitted += s.doorLeaves == 0 && !doors ? 1 : 0;
		glazed += clear.glazed > 0 ? 1 : 0;
		framings += s.openingSurrounds == 0 && clear.unframed < clear.bays ? 1 : 0;
		if (s.cornices == 0 || s.stringCourses == 0 || s.openingSurrounds == 0 || s.quoins == 0)
		{
			const rc::DecorFaults decor = rc::DecorFaultsOf (m, false);
			decorated += decor.pieces > 0 ? 1 : 0;
			EXPECT_EQ (decor.Bad (), 0u) << decor.Text () << "\n" << what << " " << Text (params);
		}
	};

	const std::vector<DomainCase> cases = DomainCases ();
	for (std::size_t i = 0; i < cases.size (); ++i)
		if (i / 4 % kDomainParts == GetParam ())
			judge (cases[i].settings, cases[i].what);
	RecordProperty ("meshes", static_cast<int> (meshes));
	RecordProperty ("refusals", static_cast<int> (refusals));
	std::printf ("balayage : %zu maillages, dont %zu avec charpente, %zu avec decor et %zu avec des encadrements, %zu refus, dont %zu de la charpente\n", meshes, framed, decorated, framings, refusals, timberRefusals);
	for (const auto &[subject, count] : motifs)
		std::printf ("  %s : %zu\n", subject.c_str (), count);
	std::printf ("  vantaux ouverts %zu, omis %zu ; modeles vitres %zu ; avec faitieres %zu ; avec contrefiches %zu, sans place pour elles %zu\n", open, omitted, glazed, tiled, braced, unbraced);
	std::printf ("  a colonnes %zu, dont %zu a chapiteau cubique ; plafonnes %zu ; avec cadres %zu ; sans fenetre aux bas-cotes %zu\n", columned, cushions, ceilings, frames, blind);
	EXPECT_GT (ceilings, 0u);
	EXPECT_GT (blind, 0u);
	EXPECT_GT (columned, 5u);
	EXPECT_GT (cushions, 0u);
	EXPECT_GT (frames, 0u);
	EXPECT_GT (tiled, 9u);
	EXPECT_GT (braced, 9u);
	EXPECT_GT (open, 5u);
	EXPECT_GT (glazed, 9u);
	EXPECT_GT (meshes, 14u);
	EXPECT_GT (framed, 9u);
	EXPECT_GT (decorated, 9u);
	EXPECT_GT (framings, 9u);
	EXPECT_GT (refusals, 18u);
}

INSTANTIATE_TEST_SUITE_P (TEST_cgarchi_romanesque_basilica, RomanesqueBasilicaDomain, testing::Range (std::size_t {0}, kDomainParts));

// --- forme et catalogue ---

TEST (TEST_cgarchi_romanesque_basilica, the_catalogue_entry_mirrors_the_grammar)
{
	const std::vector<ParametricShapeEntry> &shapes = cgarchi::RomanesqueParametricShapes ();
	const auto entry = std::find_if (shapes.begin (), shapes.end (), [] (const ParametricShapeEntry &e) { return std::string (e.id) == "shape.romanesque.basilica"; });
	ASSERT_NE (entry, shapes.end ());
	EXPECT_STREQ (entry->name, "Romanesque Basilica");
	EXPECT_STREQ (entry->category, "romanesque");
	std::unique_ptr<IParameterized> made = entry->make ();
	auto *basilica = dynamic_cast<Basilica *> (made.get ());
	ASSERT_NE (basilica, nullptr);
	EXPECT_EQ (basilica->GetName (), "Romanesque Basilica");
	EXPECT_EQ (basilica->LastError (), "");
	EXPECT_EQ (basilica->PieceCount (), 387u);

	// Defauts de la forme : ceux de la grammaire, tous ecrits ; meme maillage.
	const sg::Instance byDefault = sg::Instantiate (sg::RomanesqueBasilicaGrammar (), {});
	// Un nombre s'ecrit de plusieurs facons, 10 et 1e+01.
	const auto written = [] (sg::GrammarParameters all) {
		for (auto &[name, value] : all)
		{
			char *end = nullptr;
			const float number = std::strtof (value.c_str (), &end);
			if (*end == 0)
				value = std::to_string (number);
		}
		return all;
	};
	EXPECT_EQ (written (cgarchi::RomanesqueBasilicaGrammarParameters (Basilica::Settings ())), written (byDefault.parameters));
	EXPECT_EQ (basilica->GetParameters ().size (), byDefault.parameters.size ());
	sg::MeshSink sink;
	sg::Derive (byDefault, sink);
	EXPECT_EQ (basilica->GetMesh ()->GetVertices (), sink.Vertices ());

	// Bornes de la forme : admises par la grammaire, refusees juste au-dela.
	const auto domain = [] (const char *name, const std::string &value) {
		return RefusalOf ([&] { sg::Instantiate (sg::RomanesqueBasilicaGrammar (), {{name, value}}); }).category != "parametre-domaine";
	};
	for (const Basilica::FloatRange &r : Basilica::FloatRanges ())
	{
		EXPECT_TRUE (domain (r.grammar, std::to_string (r.min))) << r.name;
		EXPECT_TRUE (domain (r.grammar, std::to_string (r.max))) << r.name;
		EXPECT_FALSE (domain (r.grammar, std::to_string (r.min - 0.01f))) << r.name;
		EXPECT_FALSE (domain (r.grammar, std::to_string (r.max + 0.01f))) << r.name;
	}
	for (const Basilica::IntRange &r : Basilica::IntRanges ())
	{
		EXPECT_TRUE (domain (r.grammar, std::to_string (r.min)) && domain (r.grammar, std::to_string (r.max))) << r.name;
		EXPECT_FALSE (domain (r.grammar, std::to_string (r.min - 1)) || domain (r.grammar, std::to_string (r.max + 1))) << r.name;
	}
}

// Chaque parametre expose atteint la derivation ; un refus vide le maillage et se
// nomme ; un reglage repare rend le maillage.
TEST (TEST_cgarchi_romanesque_basilica, the_shape_applies_its_parameters_and_reports_refusals)
{
	Basilica basilica;
	// Reglages sans effet, ou refuses, aux defauts : juges sur une basilique a colonnes sous une nef plus haute, ou sans dosserets.
	Basilica::Settings columns;
	columns.supports = 1;
	columns.naveWallHeight = 17.f;
	columns.aisleRoofSlope = 0.3f;
	Basilica withColumns;
	withColumns.SetSettings (columns);
	withColumns.Regenerate ();
	ASSERT_EQ (withColumns.LastError (), "");
	const std::set<std::string> ofColumns = {"Column diameter", "Capital", "Capital height", "Aisle roof slope", "Arcade frames", "Flat ceiling"};
	// Reglages du transept, sans effet sans lui.
	const std::set<std::string> ofTransept = {"Transept projection", "Choir length", "Crossing springing", "Crossing set-back", "Transept apses", "Transept windows", "Gable windows", "Lombard panels"};
	Basilica::Settings crossed;
	crossed.transept = 0;
	crossed.transeptApses = 3.f;
	crossed.gableWindows = 2;
	Basilica withTransept;
	withTransept.SetSettings (crossed);
	withTransept.Regenerate ();
	ASSERT_EQ (withTransept.LastError (), "");
	const std::size_t count = basilica.GetParameters ().size ();
	for (std::size_t i = 0; i < count; ++i)
	{
		Basilica changed;
		const bool onColumns = ofColumns.count (changed.GetParameters ()[i].GetName ()) != 0;
		const bool onTransept = ofTransept.count (changed.GetParameters ()[i].GetName ()) != 0;
		if (onColumns)
			changed.SetSettings (columns);
		if (onTransept)
			changed.SetSettings (crossed);
		const std::vector<float> &reference = onTransept ? withTransept.GetMesh ()->GetVertices () : onColumns ? withColumns.GetMesh ()->GetVertices () : basilica.GetMesh ()->GetVertices ();
		std::vector<Parameter> parameters = changed.GetParameters ();
		Parameter &p = parameters[i];
		if (p.GetName () == "Arcade stilting")
			p.SetFloat (0.1f);
		else if (p.GetType () == Parameter::FLOAT)
			p.SetFloat (p.GetFloat () * 0.99f);
		else
			p.SetInt (p.GetInt () == 0 ? 1 : p.GetInt () == 96 ? 64 : p.GetInt () - 1);
		changed.Regenerate ();
		EXPECT_EQ (changed.LastError (), "") << p.GetName ();
		EXPECT_NE (changed.GetMesh ()->GetVertices (), reference) << p.GetName ();
	}

	Basilica::Settings s;
	s.apseDiameter = 9.f;
	basilica.SetSettings (s);
	basilica.Regenerate ();
	EXPECT_EQ (basilica.GetMesh ()->GetNFaces (), 0u);
	EXPECT_EQ (basilica.PieceCount (), 0u);
	EXPECT_EQ (basilica.LastError ().find ("contrainte (abside) : "), 0u) << basilica.LastError ();

	// De meme, une pente d'appentis trop faible.
	s = Basilica::Settings ();
	s.aisleRoofSlope = 0.1f;
	basilica.SetSettings (s);
	basilica.Regenerate ();
	EXPECT_EQ (basilica.LastError (), "");
	EXPECT_EQ (basilica.GetSettings ().aisleRoofSlope, 0.2f);

	// De meme, des absidioles trop petites.
	s = Basilica::Settings ();
	s.transept = 0;
	s.transeptApses = 0.4f;
	basilica.SetSettings (s);
	basilica.Regenerate ();
	EXPECT_EQ (basilica.LastError (), "");
	EXPECT_EQ (basilica.GetSettings ().transeptApses, 1.5f);

	// Une saillie non nulle est portee au minimum de la grammaire, jamais refusee.
	s = Basilica::Settings ();
	s.pilasterProjection = s.impostProjection = s.buttressProjection = 0.001f;
	basilica.SetSettings (s);
	basilica.Regenerate ();
	EXPECT_EQ (basilica.LastError (), "");
	EXPECT_EQ (basilica.PieceCount (), 387u);

	s.apseDiameter = std::numeric_limits<float>::quiet_NaN ();
	s.segments = 1 << 20;
	s.materials = 9;
	basilica.SetSettings (s);
	basilica.Regenerate ();
	EXPECT_EQ (basilica.LastError (), "");
	EXPECT_EQ (basilica.GetSettings ().apseDiameter, 7.f);
	EXPECT_EQ (basilica.GetSettings ().segments, 512);
	EXPECT_EQ (basilica.GetSettings ().materials, 2);
}

// Les materiaux de la forme sont ceux des pieces ; Materials = No n'en pose aucun.
TEST (TEST_cgarchi_romanesque_basilica, the_shape_carries_the_matters_of_the_pieces)
{
	Basilica basilica;
	const Mesh &mesh = *basilica.GetMesh ();
	const Model m = ModelOf ({});
	ASSERT_EQ (mesh.GetNFaces (), m.facets.size ());
	EXPECT_EQ (mesh.GetNMaterials (), 6u);   // ni verre, ni fer sans vantaux ni vitrages, et jamais de bronze
	std::size_t wrong = 0;
	for (unsigned f = 0; f < mesh.GetNFaces (); ++f)
	{
		const Material *material = mesh.GetMaterial (static_cast<unsigned> (mesh.GetFaceMaterialId (f)));
		wrong += material && material->GetName () == cgarchi::romanesque::MatterName (m.facets[f].matter) ? 0 : 1;
	}
	EXPECT_EQ (wrong, 0u);

	Basilica::Settings s;
	s.materials = 1;
	basilica.SetSettings (s);
	basilica.Regenerate ();
	EXPECT_EQ (basilica.LastError (), "");
	EXPECT_GT (basilica.GetMesh ()->GetNFaces (), 0u);
	EXPECT_EQ (basilica.GetMesh ()->GetNMaterials (), 0u);
}
