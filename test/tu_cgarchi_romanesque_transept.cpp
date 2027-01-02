// Transept de la basilique romane : croisee, bras, choeur, absidioles (grammaire romanesque-basilica/v2, `transept = oui`), et les
// cles `champs`, `anneauArcades` et `sousLigne` de roman.mur, `versNord` de roman.bois.
// src/cgarchi/docs/romanesque_basilica_implementation.md, RB-49 a RB-58.
//
//   cles : volume analytique, parement partage, refus ;
//   place de chaque piece, recalculee des reglages ; symetrie nord-sud ; une piece deplacee de 0,5 m est vue ;
//   ni face coplanaire superposee, ni mur au-dessus d'un toit ; une couverture, et une seule, sur tout l'edifice ;
//   baies ouvertes ; matieres vues dedans et dehors ;
//   Paulinzella : cotes ; refus, conseils essayes ; balayage de chaque cote.

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

#include <cgarchi/parameterized_romanesque_basilica.h>
#include <cgarchi/shape_grammar_core.h>
#include <cgarchi/shape_grammar_core_language.h>
#include <cgarchi/shape_grammar_roman.h>

#include "romanesque_decor_checks.h"
#include "romanesque_fitting_checks.h"
#include "romanesque_matter_checks.h"
#include "romanesque_ridge_checks.h"

namespace sg = cgarchi::shape_grammar;
namespace rc = romanesque_checks;
using cgarchi::romanesque::Matter;
using Basilica = cgarchi::ParameterizedRomanesqueBasilica;
using rc::Facet;
using rc::Model;
using rc::V3;
using Parameters = sg::GrammarParameters;

namespace
{

Model ModelOf (const Parameters &params) { return rc::ModelOf (sg::RomanesqueBasilicaGrammar (), params); }

Parameters With (Parameters base, const Parameters &changes)
{
	for (const auto &[name, value] : changes)
		base[name] = value;
	return base;
}

std::string Text (const Parameters &params)
{
	std::string text;
	for (const auto &[name, value] : params)
		text += " " + name + "=" + value;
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

Refusal RefusalOf (const Parameters &params)
{
	return RefusalOf ([&] { ModelOf (params); });
}

// Modele de la page maker (maker/web/js/church_models.js).
const Parameters kPaulinzella = {{"largeur", "7.7"}, {"basCote", "4"}, {"travee", "4.5"}, {"travees", "8"}, {"epaisseur", "1.1"}, {"hauteur", "17.9"}, {"hauteurBasCote", "9.5"}, {"pente", "0.7"}, {"penteBasCote", "0.7"},
	                         {"plafond", "oui"}, {"supports", "colonnes"}, {"chapiteau", "cubique"}, {"colonne", "0.9"}, {"hauteurChapiteau", "1.1"}, {"naissance", "6.3"}, {"surhaussement", "0.15"},
	                         {"cadres", "oui"}, {"pile", "1"}, {"imposte", "0.1"}, {"abside", "6.3"}, {"hauteurAbside", "13.2"}, {"fenetre", "1.1"}, {"elancement", "2.64"}, {"elancementBas", "1.1"},
	                         {"ebrasement", "1.35"}, {"appuiHaut", "13.5"}, {"appuiBasCote", "6.95"}, {"portail", "2.8"}, {"ressauts", "3"}, {"saillie", "0"},
	                         {"transept", "oui"}, {"bras", "5.1"}, {"choeur", "8"}, {"arcCroisee", "13.2"}, {"retraitCroisee", "0.2"}, {"absidiole", "3.2"}, {"fenetresPignon", "2"}, {"panneaux", "oui"}};
const Parameters kDecor = {{"corniche", "oui"}, {"bandeaux", "oui"}, {"encadrements", "oui"}, {"chaines", "oui"}, {"vantaux", "ouverts"}, {"vitrages", "oui"}, {"tympan", "oui"}};
// Le defaut, tout bati : petit nombre de facettes, pour les balayages.
const Parameters kFull = With (kDecor, {{"transept", "oui"}, {"absidiole", "2.5"}, {"fenetresPignon", "2"}, {"panneaux", "oui"}, {"segments", "32"}});

// Les memes sans les options dont les refus cachent une partie du domaine des cotes, tout le decor pose.
const Parameters kOpenings = {{"absidiole", "0"}, {"fenetresBras", "non"}, {"fenetresPignon", "0"}, {"panneaux", "non"}, {"fenetresBasCote", "non"}, {"fenetresAbside", "0"}, {"marches", "0"}, {"saillie", "0"}};
const Parameters kOpen = With (kFull, kOpenings);

const std::vector<Parameters> kSettings = {
	{{"transept", "oui"}},
	kPaulinzella,
	With (kPaulinzella, kDecor),
	kFull,
	With (kFull, {{"saillie", "0"}, {"travees", "2"}, {"imposte", "0"}, {"fenetresPignon", "1"}, {"absidiole", "0"}}),
	With (kFull, {{"bras", "1.5"}, {"choeur", "2"}, {"absidiole", "0"}, {"fenetresBras", "non"}, {"charpente", "non"}}),
	With (kFull, {{"bras", "10"}, {"choeur", "12"}, {"absidiole", "5"}, {"retraitCroisee", "0.6"}, {"fenetresBras", "non"}}),
	With (kFull, {{"epaisseur", "0.575"}}),   // mur d'absidiole trop mince pour un vitrage derriere son encadrement
	With (kPaulinzella, {{"imposte", "0.045"}}),     // nu des tailloirs dans celui des montants des cadres
	With (kPaulinzella, {{"arcCroisee", "6.3"}}),    // dessus des impostes de la croisee dans celui des bouts de file
	With (kPaulinzella, {{"arcCroisee", "6.425"}}),  // leur dessous
	With (kPaulinzella, {{"arcCroisee", "9.3"}}),    // dessus dans celui du bandeau des cadres
	With (kPaulinzella, {{"arcCroisee", "9.4"}}),    // leur dessous
	// Chaines d'angle d'un bras court, sous l'appentis ; avec la corniche du bas-cote.
	{{"transept", "oui"}, {"segments", "32"}, {"bras", "0.5"}, {"fenetresBras", "non"}, {"chaines", "oui"}},
	{{"transept", "oui"}, {"segments", "32"}, {"bras", "0.75"}, {"fenetresBras", "non"}, {"chaines", "oui"}},
	{{"transept", "oui"}, {"segments", "32"}, {"bras", "0.9"}, {"fenetresBras", "non"}, {"chaines", "oui"}, {"corniche", "oui"}, {"saillie", "0"}},
	With (With (kPaulinzella, kDecor), {{"segments", "32"}, {"absidiole", "0"}, {"fenetresBras", "non"}, {"bras", "0.95"}}),
	{{"transept", "oui"}, {"segments", "32"}, {"imposte", "0.3"}, {"arcCroisee", "3.5"}},   // flanc des impostes de la croisee pres du jambage des arcs des bas-cotes
	With (kPaulinzella, {{"pile", "0.6"}, {"arcCroisee", "8"}}),                       // leur bout, au bord du dernier montant des cadres
	With (kPaulinzella, {{"pile", "0.6"}, {"imposte", "0.3"}, {"hauteurChapiteau", "1.4"}, {"arcCroisee", "6"}}),   // et au nu du bout de file
	With (kFull, {{"epaisseur", "2"}, {"hauteur", "19"}, {"bras", "6"}, {"fenetresBasCote", "non"}}),
	With (kFull, {{"pente", "0.9"}, {"hauteur", "20"}, {"appuiHaut", "13"}, {"naissance", "3"}, {"saillie", "1"}}),
	{{"transept", "oui"}, {"materiaux", "non"}, {"absidiole", "3"}, {"faitieres", "non"}},
};

struct Box
{
	V3 lo {1e30, 1e30, 1e30}, hi {-1e30, -1e30, -1e30};
};

Box BoxOf (const rc::Piece &p)
{
	Box b;
	for (const V3 &v : p.v)
		for (int k = 0; k < 3; ++k)
		{
			b.lo[k] = std::min (b.lo[k], v[k]);
			b.hi[k] = std::max (b.hi[k], v[k]);
		}
	return b;
}

bool Same (const Box &a, const Box &b, double slack)
{
	for (int k = 0; k < 3; ++k)
		if (!(std::fabs (a.lo[k] - b.lo[k]) < slack && std::fabs (a.hi[k] - b.hi[k]) < slack))
			return false;
	return true;
}

// Cotes de l'edifice, recalculees des reglages, hors de la grammaire.
struct Plan
{
	double e, p, pb, h, yInt, yExt, yAisle, yOuter, arm, x0, xC, xT, xE, ridge, lean, ceiling, apse, dome, chapel, chapelWall, u, springing;

	explicit Plan (const Model &m)
	{
		const auto v = [&] (const char *name) { return m.values.at (name); };
		e = v ("epaisseur");
		p = v ("pente");
		pb = v ("penteBasCote") > 0.0 ? v ("penteBasCote") : p;
		h = v ("hauteur");
		yInt = v ("largeur") / 2.0;
		yExt = yInt + e;
		yAisle = yExt + v ("basCote");
		yOuter = yAisle + e;
		arm = yOuter + v ("bras");
		x0 = v ("travee") * v ("travees") / 2.0;
		xC = x0 + yExt;
		xT = xC + yExt;
		xE = xT + v ("choeur") + e;
		ridge = h + yExt * p;
		lean = v ("hauteurBasCote") + (yOuter - yExt) * pb;
		ceiling = ridge - p * yInt - 0.52 * std::sqrt (1.0 + p * p) - 0.25 + 0.01 - 0.05;
		apse = v ("abside") / 2.0;
		dome = v ("hauteurAbside");
		chapel = v ("absidiole") / 2.0;
		chapelWall = 0.55 * e;
		u = (yOuter + arm - e) / 2.0;
		springing = v ("naissance");
	}

	// Dessous des hauts toits : le plus haut des deux vaisseaux ; tres bas hors d'eux. `eaves` : debord de l'egout ; `verge` : celui des pignons.
	double RoofAt (double x, double y, double eaves = 0.0, double verge = 0.0) const
	{
		double z = -1e9;
		if (std::fabs (y) <= yExt + eaves && x >= -x0 - e - verge && x <= xE + verge)
			z = ridge - p * std::fabs (y);
		if (std::fabs (x - xC) <= yExt + eaves && std::fabs (y) <= arm + verge)
			z = std::max (z, ridge - p * std::fabs (x - xC));
		return z;
	}

	// Dans un vide clos : vaisseaux sous le plafond, bas-cotes sous l'appentis, absides sous leur cul-de-four.
	bool Inside (const V3 &q) const
	{
		const double y = std::fabs (q[1]);
		if (q[2] < 0.0)
			return false;
		const auto bowl = [&] (double cx, double cy, double r, double foot) {
			const double dx = q[0] - cx, dy = q[1] - cy, up = std::max (0.0, q[2] - foot);
			return dx > 0.0 && dx * dx + dy * dy + up * up < r * r;
		};
		if (q[2] < ceiling && ((y < yInt && ((q[0] > -x0 && q[0] < x0) || (q[0] > xT && q[0] < xE - e))) ||
		                       (std::fabs (q[0] - xC) < yInt && (y < yInt || (y > yExt && y < arm - e)))))
			return true;
		if (std::fabs (q[0]) < x0 && y > yExt && y < yAisle && q[2] < lean - (y - yExt) * pb)
			return true;
		return bowl (xE, 0.0, apse, dome) || (chapel > 0.0 && (bowl (xT, u, chapel, springing) || bowl (xT, -u, chapel, springing)));
	}

	// Combles, entre le plafond et le toit : rien n'y est vu.
	bool Attic (const V3 &q) const { return q[2] >= ceiling && q[2] < RoofAt (q[0], q[1]); }
};

struct Expected
{
	std::string name, terminal;
	Box         box;
};

// Pieces du transept et du choeur, ou elles doivent etre.
std::vector<Expected> ExpectedPieces (const Model &m)
{
	const Plan d (m);
	const double top = d.h + d.e * d.p, eave = d.yExt + 0.4;
	std::vector<Expected> all;
	const auto add = [&] (const char *name, const char *terminal, V3 lo, V3 hi) { all.push_back ({name, terminal, {lo, hi}}); };
	const auto pair = [&] (const char *name, const char *terminal, V3 lo, V3 hi) {
		add (name, terminal, lo, hi);
		add (name, terminal, {lo[0], -hi[1], lo[2]}, {hi[0], -lo[1], hi[2]});
	};
	add ("mur ouest", "roman.mur", {d.x0, -d.arm, -0.09}, {d.x0 + d.e, d.arm, d.ridge});
	add ("mur est", "roman.mur", {d.xT - d.e, -d.arm, -0.09}, {d.xT, d.arm, d.ridge});
	pair ("mur de croisee", "roman.mur", {d.xC - d.yInt, d.yInt, -0.09}, {d.xC + d.yInt, d.yExt, d.ridge});
	pair ("pignon", "roman.mur", {d.xC - d.yInt, d.arm - d.e, 0.0}, {d.xC + d.yInt, d.arm, d.ridge});
	pair ("mur du choeur", "roman.mur", {d.xT, d.yInt, 0.0}, {d.xE - d.e, d.yExt, top});
	add ("chevet", "roman.mur", {d.xE - d.e, -d.yExt, 0.0}, {d.xE, d.yExt, d.ridge});
	const double slab = m.values.at ("saillie") > 0.3 ? m.values.at ("saillie") + 0.2 : 0.5, bed = d.apse + d.e + slab;
	add ("dalle", "roman.assise", {-d.x0 - d.e - slab, -d.arm - slab, -0.2}, {std::max (d.xE, d.xT + (d.chapel > 0.0 ? d.chapel + d.chapelWall : 0.0) + slab + 0.01) + bed, d.arm + slab, 0.0});
	// L'egout d'un toit raide descend plus bas que la naissance du cul-de-four.
	const double crown = d.dome + std::max (d.apse * std::sqrt (1.0 + d.p * d.p) + 0.3, (d.apse + d.e) * d.p + 0.3);
	add ("toit de l'abside", "roman.couronnement", {d.xE, -d.apse - d.e - 0.3, std::min (d.dome, crown - 0.2 - (d.apse + d.e + 0.3) * d.p)}, {d.xE + d.apse + d.e + 0.3, d.apse + d.e + 0.3, crown});
	add ("abside", "roman.abside", {d.xE, -d.apse - d.e, 0.0}, {d.xE + d.apse + d.e, d.apse + d.e, d.dome});
	if (d.chapel > 0.0)
		pair ("absidiole", "roman.abside", {d.xT, d.u - d.chapel - d.chapelWall, 0.0}, {d.xT + d.chapel + d.chapelWall, d.u + d.chapel + d.chapelWall, d.springing});
	const double low = d.h - 0.4 * d.p, high = d.ridge + 0.2;
	pair ("versant de la nef", "roman.moulure", {-d.x0 - d.e - 0.25, 0.0, low}, {d.xC, eave, high});
	pair ("versant du choeur", "roman.moulure", {d.xC, 0.0, low}, {d.xE + 0.25, eave, high});
	pair ("versant ouest d'un bras", "roman.moulure", {d.xC - eave, 0.0, low}, {d.xC, d.arm + 0.25, high});
	pair ("versant est d'un bras", "roman.moulure", {d.xC, 0.0, low}, {d.xC + eave, d.arm + 0.25, high});
	const double over = d.ceiling + 0.05;
	add ("plafond de la croisee", "roman.prisme", {d.xC - d.yInt - 0.05, -d.yInt - 0.05, d.ceiling}, {d.xC + d.yInt + 0.05, d.yInt + 0.05, over});
	pair ("plafond d'un bras", "roman.prisme", {d.xC - d.yInt - 0.05, d.yExt - 0.05, d.ceiling}, {d.xC + d.yInt + 0.05, d.arm - d.e + 0.05, over});
	add ("plafond du choeur", "roman.prisme", {d.xT - 0.05, -d.yInt - 0.05, d.ceiling}, {d.xE - d.e + 0.05, d.yInt + 0.05, over});
	pair ("appentis", "roman.prisme", {-d.x0 - d.e - 0.25, d.yExt, d.lean - (d.yOuter + 0.4 - d.yExt) * d.pb}, {d.x0, d.yOuter + 0.4, d.lean + 0.2});
	const double far = d.yOuter + 0.35 - d.yExt;
	pair ("solin contre un bras", "roman.prisme", {d.x0 - 0.12, d.yExt + 0.12, d.lean + 0.15 - far * d.pb}, {d.x0 + 0.05, d.yExt + far, d.lean + 0.32 - 0.12 * d.pb});
	const double lip = m.values.at ("imposte"), setBack = m.choices.at ("supports") == "colonnes" ? std::max (m.values.at ("retraitCroisee"), lip + 0.05) : m.values.at ("retraitCroisee");
	if (lip > 0.0)
	{
		// Un dessus ou un dessous dans le plan de celui d'une piece de la nef, que l'imposte traverse, descend de 1 cm.
		const bool columns = m.choices.at ("supports") == "colonnes", frames = m.choices.at ("cadres") == "oui" && (columns || m.values.at ("dosseret") == 0.0);
		const double slab = (m.choices.at ("chapiteau") == "cubique" ? 0.25 : 0.13) * m.values.at ("hauteurChapiteau");
		const double frame = d.springing + m.values.at ("surhaussement") + (m.values.at ("travee") - m.values.at ("pile")) / 2.0 + 0.8;
		const auto clear = [&] (double z, const std::vector<double> &onColumns, const std::vector<double> &onFrames) {
			const auto meets = [z] (double other) { return std::fabs (z - other) < 1e-3; };
			const bool met = (columns && std::any_of (onColumns.begin (), onColumns.end (), meets)) || (frames && std::any_of (onFrames.begin (), onFrames.end (), meets));
			return met ? z - 0.01 : z;
		};
		const double z = m.values.at ("arcCroisee"), in = d.yInt - setBack - lip, 
		             // 5 mm de plus si leur bout serait au bord du dernier montant des cadres, ou au nu du bout de file.
		             out = d.yExt + lip + ((frames && std::fabs (m.values.at ("pile") / 6.0 - lip) < 1e-3) || (columns && std::fabs (m.values.at ("pile") / 2.0 - lip) < 1e-3) ? 0.005 : 0.0);
		const double top = clear (z, {d.springing, d.springing - slab / 2.0}, {frame + 0.01, frame + 0.3});
		const double foot = clear (z - 0.4, {d.springing - slab, d.springing - 0.4 * slab}, {frame, d.springing - 0.01});
		pair ("imposte de croisee", "roman.assise", {d.xC - out, in, foot}, {d.xC - in, out, top});
		pair ("imposte de croisee", "roman.assise", {d.xC + in, in, foot}, {d.xC + out, out, top});
	}
	return all;
}

// Pieces dans l'axe de l'edifice, leurs bornes : celles du decor et du vitrage de l'abside, decalees au bout du choeur d'un edifice sans
// transept, et les tuiles du faite, qui se suivent a 0,015 m d'un pignon a l'autre.
std::vector<std::string> OffAxis (const Model &m, const Model &nave)
{
	const Plan d (m);
	std::vector<std::string> bad;
	std::vector<Box> ridge;
	const double shift = d.xE - d.x0 - d.e;
	const auto centred = [] (const Box &b) { return std::fabs (b.lo[1] + b.hi[1]) < 2e-3; };
	for (const rc::Piece &p : m.pieces)
		if (p.terminal == rc::kRidge && centred (BoxOf (p)))
			ridge.push_back (BoxOf (p));
	for (const rc::Piece &q : nave.pieces)
	{
		Box c = BoxOf (q);
		if (!centred (c) || c.lo[0] < d.x0 - 1.0 || q.terminal == "roman.mur" || q.terminal == rc::kRidge)
			continue;
		c.lo[0] += shift;
		c.hi[0] += shift;
		if (std::none_of (m.pieces.begin (), m.pieces.end (), [&] (const rc::Piece &p) { return q.terminal == p.terminal && Same (BoxOf (p), c, 2e-3); }))
			bad.push_back (q.terminal + " hors de l'axe de l'abside");
	}
	std::sort (ridge.begin (), ridge.end (), [] (const Box &a, const Box &b) { return a.lo[0] < b.lo[0]; });
	double at = -d.x0 - d.e - 0.25;
	for (const Box &b : ridge)
	{
		if (std::fabs (b.lo[0] - at - 0.015) > 2e-3 || std::fabs (b.lo[2] - ridge.front ().lo[2]) > 2e-3 || std::fabs (b.hi[2] - d.ridge - 0.2 - 0.17) > 0.17)
			bad.push_back ("tuile du faite");
		at = b.hi[0];
	}
	if (!ridge.empty () && std::fabs (at + 0.015 - d.xE - 0.25) > 2e-3)
		bad.push_back ("bout du faite");
	return bad;
}

// Ce qui n'est pas a sa place : piece attendue absente, ou sans sa symetrique.
std::vector<std::string> Misplaced (const Model &m, const std::vector<Expected> &expected)
{
	std::vector<std::string> bad;
	std::vector<Box> boxes;
	for (const rc::Piece &p : m.pieces)
		boxes.push_back (BoxOf (p));
	for (const Expected &e : expected)
	{
		std::size_t found = 0;
		for (std::size_t i = 0; i < boxes.size (); ++i)
			found += m.pieces[i].terminal == e.terminal && Same (boxes[i], e.box, 2e-3) ? 1 : 0;
		if (found != 1)
			bad.push_back (e.name + " : " + std::to_string (found));
	}
	for (std::size_t i = 0; i < boxes.size (); ++i)
	{
		const Box mirror = {{boxes[i].lo[0], -boxes[i].hi[1], boxes[i].lo[2]}, {boxes[i].hi[0], -boxes[i].lo[1], boxes[i].hi[2]}};
		bool found = false;
		for (std::size_t j = 0; j < boxes.size () && !found; ++j)
			found = m.pieces[j].terminal == m.pieces[i].terminal && m.pieces[j].f.size () == m.pieces[i].f.size () && Same (mirror, boxes[j], 2e-3);
		if (!found)
			bad.push_back (m.pieces[i].terminal + " sans symetrique");
	}
	return bad;
}

// Plus grande hauteur d'un sommet des murs au-dessus du dessous des hauts toits ; un mur de bas-cote, et la facade hors de la nef, sont juges ailleurs.
double WallsAboveRoof (const Model &m)
{
	const Plan d (m);
	double most = -1e9;
	for (const rc::Piece &p : m.pieces)
		if (p.terminal == "roman.mur")
			for (const V3 &v : p.v)
				if (d.RoofAt (v[0], v[1], 1e-4, 1e-4) > 0.0)
					most = std::max (most, v[2] - d.RoofAt (v[0], v[1], 1e-4, 1e-4));
	return most;
}

// Points du plan, a 0,23 m l'un de l'autre, sans une couverture et une seule au-dessus d'eux, ou dont la couverture n'est pas a sa hauteur.
rc::Tally Uncovered (const Model &m)
{
	const Plan d (m);
	std::vector<Facet> tiles;
	for (const Facet &f : m.facets)
		if (f.matter == Matter::Tile && f.terminal != rc::kRidge)
			tiles.push_back (f);
	const rc::UpRay ray (tiles);
	rc::Tally tally;
	for (double x = -d.x0 - d.e + 0.011; x < d.xE; x += 0.23)
		for (double y = -d.arm + 0.013; y < d.arm; y += 0.23)
		{
			const double z = d.RoofAt (x, y);
			if (z < 0.0)
				continue;
			++tally.tested;
			// Sous la tuile, dedans, puis au-dessus.
			const auto at = [&] (double up) { return ray.From ({x, y, z + up}); };
			tally.bad += !at (-0.01).sky && at (-0.01).winding == 0 && at (0.1).winding == 1 && at (0.21).sky ? 0 : 1;
		}
	return tally;
}

// Facettes que le segment a b traverse.
std::size_t Crossed (const Model &m, const V3 &a, const V3 &b)
{
	std::size_t count = 0;
	const V3 way = rc::Sub (b, a);
	for (const Facet &f : m.facets)
	{
		const double da = rc::Dot (f.n, rc::Sub (a, f.p[0])), db = rc::Dot (f.n, rc::Sub (b, f.p[0]));
		if (da * db >= 0.0)
			continue;
		const double t = da / (da - db);
		const V3 q = {a[0] + t * way[0], a[1] + t * way[1], a[2] + t * way[2]};
		bool in = true;
		for (int k = 0; k < 3 && in; ++k)
			in = rc::Dot (f.n, rc::Cross (rc::Sub (f.p[(k + 1) % 3], f.p[k]), rc::Sub (q, f.p[k]))) > 0.0;
		count += in ? 1 : 0;
	}
	return count;
}

// Rayons droits a travers une baie d'axe (at, foot), de `width` et `height` cintre compris, d'un point a l'autre du repere (u, travers, z).
rc::Tally Through (const Model &m, const std::function<V3 (double, double, double)> &place, double at, double foot, double width, double height, double from, double to)
{
	rc::Tally tally;
	const double r = width / 2.0 * 0.96;
	for (int i = -4; i <= 4; ++i)
		for (int j = 1; j <= 9; ++j)
		{
			const double u = r * i / 4.0 * 0.999 + 1.7e-4, z = foot + height * j / 9.5, up = z - (foot + height - width / 2.0);
			if (up > 0.0 && u * u + up * up > r * r)
				continue;
			++tally.tested;
			tally.bad += Crossed (m, place (at + u, from, z), place (at + u, to, z)) > 0 ? 1 : 0;
		}
	return tally;
}

// Toutes les baies du transept et du choeur ; fenetres sans vitrages.
rc::Tally ClosedBays (const Model &m)
{
	const Plan d (m);
	const auto v = [&] (const char *name) { return m.values.at (name); };
	const auto alongX = [] (double u, double x, double z) { return V3 {x, u, z}; };
	const auto alongY = [] (double u, double y, double z) { return V3 {u, y, z}; };
	rc::Tally all;
	const auto add = [&] (const rc::Tally &t) { all.tested += t.tested; all.bad += t.bad; };
	const double lip = m.choices.at ("supports") == "colonnes" ? v ("imposte") : 0.0, r = d.yInt - std::max (v ("retraitCroisee"), lip + (lip > 0.0 ? 0.05 : 0.0));
	const double key = v ("arcCroisee") + v ("surhaussement") + r;
	// Entre les impostes.
	const double clear = 2.0 * (r - v ("imposte"));
	add (Through (m, alongX, 0.0, 0.0, clear, key - 2.0 * v ("imposte"), d.x0 - 0.3, d.xT + 0.3));
	for (const double c : {-1.0, 1.0})
	{
		add (Through (m, alongY, d.xC, 0.0, clear, key - 2.0 * v ("imposte"), c * (d.yInt - 0.3), c * (d.yExt + 0.3)));
		const double arch = v ("naissance") + v ("surhaussement") + (v ("travee") - v ("pile")) / 2.0, half = std::min (v ("basCote") / 2.0 - std::max ({0.3, lip + 0.1, v ("imposte") + 0.05}), arch / 2.0);
		add (Through (m, alongX, c * (d.yExt + v ("basCote") / 2.0), 0.0, 2.0 * half, arch, d.x0 - 0.2, d.x0 + d.e + 0.3));
		if (m.choices.at ("fenetresBras") == "oui")
			add (Through (m, alongX, c * d.u, v ("appuiHaut"), v ("fenetre"), v ("elancement") * v ("fenetre"), d.x0 - 0.5, d.x0 + d.e + 0.3));
		const int gables = static_cast<int> (v ("fenetresPignon"));
		for (int k = 0; k < gables; ++k)
			add (Through (m, alongY, d.xC + (gables == 1 ? 0.0 : (k - 0.5) * d.yInt), v ("appuiBasCote"), v ("fenetre"), v ("elancementBas") * v ("fenetre"), c * (d.arm - d.e - 0.3), c * (d.arm + 0.5)));
		if (d.chapel > 0.0)
			add (Through (m, alongX, c * d.u, 0.0, 2.0 * (d.chapel - 0.15), d.springing + d.chapel - 0.15, d.xT - d.e - 0.3, d.xT + 0.02));
	}
	return all;
}

struct Seen
{
	std::size_t rubbleInside = 0, plasterOutside = 0, tested = 0;
};

// Points visibles de moellon dans un vide clos, et d'enduit hors d'eux.
Seen Look (const Model &m)
{
	const rc::UpRay ray (m.facets);
	const Plan d (m);
	Seen seen;
	for (const Facet &f : m.facets)
	{
		if (f.matter != Matter::Plaster && f.matter != Matter::Rubble)
			continue;
		for (const V3 &q : rc::PointsBefore (f))
		{
			if (q[2] < 0.0 || d.Attic (q) || ray.From (q).winding > 0)
				continue;
			++seen.tested;
			const bool inside = d.Inside (q);
			seen.rubbleInside += f.matter == Matter::Rubble && inside ? 1 : 0;
			seen.plasterOutside += f.matter == Matter::Plaster && !inside ? 1 : 0;
		}
	}
	return seen;
}

// Les paires de pieces aux faces superposees dans un meme plan, pour un message.
std::string OverlappingPairs (const Model &m)
{
	std::string text;
	for (std::size_t i = 0; i < m.pieces.size (); ++i)
		for (std::size_t j = i + 1; j < m.pieces.size (); ++j)
		{
			const Box a = BoxOf (m.pieces[i]), b = BoxOf (m.pieces[j]);
			bool apart = false;
			for (int k = 0; k < 3; ++k)
				apart = apart || a.hi[k] < b.lo[k] - 1e-3 || b.hi[k] < a.lo[k] - 1e-3;
			const double area = apart ? 0.0 : rc::CoplanarOverlap ({m.pieces[i], m.pieces[j]});
			if (area > 1e-4)
				text += m.pieces[i].terminal + " " + std::to_string (i) + " / " + m.pieces[j].terminal + " " + std::to_string (j) + " : " + std::to_string (area) + "\n";
		}
	return text;
}

// `text` : reglages, pour un message.
void ExpectSound (const Model &m, const std::string &text)
{
	for (const rc::Piece &p : m.pieces)
		EXPECT_EQ (rc::Defect (p, 1e-6), "") << p.terminal << "\n" << text;
	const double overlap = rc::CoplanarOverlap (m.pieces);
	EXPECT_LT (overlap, 1e-2) << (overlap < 1e-2 ? "" : OverlappingPairs (m)) << text;
	const std::vector<std::string> bad = Misplaced (m, ExpectedPieces (m));
	EXPECT_TRUE (bad.empty ()) << bad.size () << ", dont " << bad.front () << "\n" << text;
	EXPECT_LT (WallsAboveRoof (m), 1e-4) << text;
}

Model Wall (const std::string &keys)
{
	return rc::ModelOf (sg::LoadRomanGrammar ("grammar essai/v2\nuses roman\naxiom M\nM --> roman.mur(\"ouest\", \"enduit\") {\n    contour = polygone u [-5, 5, 5, -5] h [0, 0, 8, 8] m\n    position = 0 m\n    epaisseur = 1 m\n    segments = 64 1\n" + keys + "}\n", "mur"), {});
}

double Area (const Model &m, Matter matter, double x)
{
	double area = 0.0;
	for (const Facet &f : m.facets)
		area += f.matter == matter && std::fabs (f.n[0]) > 0.999 && std::fabs (f.p[0][0] - x) < 1e-5 ? f.area : 0.0;
	return area;
}

} // namespace

// --- cles des terminaux ---

TEST (TEST_cgarchi_romanesque_transept, a_recessed_field_is_cut_in_the_outer_face)
{
	const std::string field = "    champs = polygone u [0] h [2] m\n    largeurChamp = 4 m\n    hauteurChamp = 3 m\n    arceaux = 5 1\n    retraitChamp = 0.1 m\n";
	const Model plain = Wall (""), cut = Wall (field);
	ASSERT_EQ (cut.pieces.size (), 1u);
	EXPECT_EQ (rc::Defect (cut.pieces[0]), "");
	// Cinq demi-cercles de rayon r, en lignes brisees, sur un rectangle ; retombees de 0,4 r.
	const double r = 4.0 / (5 + 4 * 0.2) / 2.0;
	double half = 0.0;
	const int n = 8;
	for (int k = 0; k < n; ++k)
		half += 0.5 * r * r * std::sin (3.14159265358979 / n);
	const double area = 4.0 * (3.0 - r) + 5.0 * half;
	EXPECT_NEAR (rc::Volume (plain.pieces[0]) - rc::Volume (cut.pieces[0]), 0.1 * area, 1e-4);
	EXPECT_NEAR (Area (cut, Matter::Rubble, 0.1), area, 1e-4);
	EXPECT_NEAR (Area (cut, Matter::Rubble, 0.0), 80.0 - area, 1e-4);

	// Une fenetre du champ part de son fond ; hors de lui, du parement.
	const std::string window = "    largeurFenetre = 1 m\n    hauteurFenetre = 1.5 m\n    ebrasement = 1 ratio\n    tableau = 0.3 ratio\n";
	const auto depth = [] (const Model &m) {
		double least = 1e9;
		for (const Facet &f : m.facets)
			if (f.bay)
				for (const V3 &p : f.p)
					least = std::min (least, p[0]);
		return least;
	};
	EXPECT_NEAR (depth (Wall (field + "    fenetres = polygone u [0] h [2.5] m\n" + window)), 0.1, 1e-6);
	EXPECT_NEAR (depth (Wall (field + "    fenetres = polygone u [3.5] h [2.5] m\n" + window)), 0.0, 1e-6);
}

TEST (TEST_cgarchi_romanesque_transept, a_line_and_rings_part_the_outer_face)
{
	const std::string arcade = "    arcades = polygone u [0] h [0.5] m\n    largeurArcade = 2 m\n    hauteurArcade = 3 m\n";
	const Model ring = Wall (arcade + "    anneauArcades = 0.25 m\n"), none = Wall (arcade + "    anneauArcades = 0 m\n");
	EXPECT_EQ (rc::Defect (ring.pieces[0]), "");
	EXPECT_EQ (Area (none, Matter::Plaster, 0.0), 0.0);
	// Anneau autour de l'arcade, du quart de la hauteur du seuil, 0,25, a la clef.
	const double edge = 48.0 * 0.5 * std::sin (3.14159265358979 / 48.0) * 1.25 * 1.25, hole = 32.0 * 0.5 * std::sin (3.14159265358979 / 32.0);
	EXPECT_NEAR (Area (ring, Matter::Plaster, 0.0), 2.5 * 2.25 + edge / 1.0 - 2.0 * 2.0 - hole, 2e-2);
	EXPECT_NEAR (Area (ring, Matter::Plaster, 0.0) + Area (ring, Matter::Rubble, 0.0), Area (none, Matter::Rubble, 0.0), 1e-4);

	const std::string line = "    sousLigne = polygone u [-3, -3, 3, 3] h [0, 4, 5, 0] m\n    largeurPortail = 2 m\n    hauteurPortail = 3 m\n    ressauts = 0 1\n    ressaut = 0.1 m\n";
	const double doorway = 2.0 * 2.0 + 16.0 * 0.5 * std::sin (3.14159265358979 / 16.0);
	EXPECT_NEAR (Area (Wall (line), Matter::Plaster, 0.0), 27.0 - doorway, 1e-4);
	EXPECT_EQ (Area (Wall (line + "    nombreSousLigne = 0 1\n"), Matter::Plaster, 0.0), 0.0);

	struct Case
	{
		std::string keys, motif;
	};
	const std::string field = "    champs = polygone u [0] h [2] m\n    largeurChamp = 4 m\n    hauteurChamp = 3 m\n    arceaux = 5 1\n";
	for (const Case &c : std::vector<Case> {
	         {"    anneauArcades = 0.2 m\n", "anneauArcades"},
	         {line + "    nombreSousLigne = 3 1\n", "nombreSousLigne"},
	         {"    nombreSousLigne = 0 1\n", "sans sousLigne"},
	         {line + "    sousToit = 2 m\n", "sousLigne donne avec"},
	         {"    nombreChamps = 0 1\n", "sans champs"},
	         {field, "incomplet"},
	         {field + "    retraitChamp = 1 m\n", "retrait hors"},
	         {field + "    retraitChamp = 0.1 m\n    fenetres = polygone u [2] h [2.5] m\n    largeurFenetre = 1 m\n    hauteurFenetre = 1.5 m\n    ebrasement = 1 ratio\n    tableau = 0.3 ratio\n", "parement"},
	     })
	{
		const Refusal r = RefusalOf ([&] { Wall (c.keys); });
		EXPECT_NE (r.message.find (c.motif), std::string::npos) << c.motif << " / " << r.message;
	}
}

// --- edifice ---

TEST (TEST_cgarchi_romanesque_transept, every_piece_is_closed_in_its_place_and_mirrored)
{
	for (const Parameters &p : kSettings)
		ExpectSound (ModelOf (p), Text (p));
}

// Chaque piece du transept, deplacee de 0,5 m dans chaque direction, est vue.
TEST (TEST_cgarchi_romanesque_transept, a_piece_moved_by_half_a_metre_is_seen)
{
	const Model m = ModelOf (kFull);
	const std::vector<Expected> expected = ExpectedPieces (m);
	ASSERT_TRUE (Misplaced (m, expected).empty ());
	// Les pieces de l'edifice sans transept sont celles des autres tests.
	std::set<std::string> known;
	const auto key = [] (const rc::Piece &p) {
		const Box b = BoxOf (p);
		std::string text = p.terminal;
		for (int k = 0; k < 3; ++k)
			text += " " + std::to_string (std::lround (b.lo[k] * 1e3)) + " " + std::to_string (std::lround (b.hi[k] * 1e3));
		return text;
	};
	for (const rc::Piece &p : ModelOf (With (kFull, {{"transept", "non"}, {"plafond", "oui"}})).pieces)
		known.insert (key (p));
	const Model nave = ModelOf (With (kFull, {{"transept", "non"}, {"plafond", "oui"}}));
	EXPECT_TRUE (OffAxis (m, nave).empty ()) << OffAxis (m, nave).front ();
	std::size_t moved = 0, seen = 0;
	std::map<std::string, std::size_t> kinds;
	for (std::size_t i = 0; i < m.pieces.size (); ++i)
	{
		if (known.count (key (m.pieces[i])) != 0)
			continue;
		++kinds[m.pieces[i].terminal];
		for (int axis = 0; axis < 3; ++axis)
			for (const double step : {-0.5, 0.5})
			{
				Model shifted;
				shifted.values = m.values;
				shifted.choices = m.choices;
				shifted.pieces = m.pieces;
				for (V3 &v : shifted.pieces[i].v)
					v[axis] += step;
				++moved;
				const bool caught = !Misplaced (shifted, expected).empty () || !OffAxis (shifted, nave).empty ();
				seen += caught ? 1 : 0;
				EXPECT_TRUE (caught) << m.pieces[i].terminal << " " << i << ", axe " << axis << ", " << step << " : " << key (m.pieces[i]);
			}
	}
	EXPECT_EQ (seen, moved);
	EXPECT_GT (moved, 6u * 200u);
	for (const char *terminal : {"roman.mur", "roman.abside", "roman.couronnement", "roman.moulure", "roman.prisme", "roman.bois", "roman.assise", "roman.faitiere", "roman.piedroit", "roman.claveau", "roman.harpe", "roman.panneau"})
		EXPECT_GT (kinds[terminal], 0u) << terminal;
}

TEST (TEST_cgarchi_romanesque_transept, one_roof_covers_every_vessel)
{
	for (const Parameters &p : kSettings)
	{
		Model m = ModelOf (p);
		const rc::Tally t = Uncovered (m);
		EXPECT_GT (t.tested, 1000u);
		EXPECT_EQ (t.bad, 0u) << Text (p);
		if (&p != &kSettings[0])
			continue;
		// Sans un versant, le trou est vu.
		for (Facet &f : m.facets)
			if (f.matter == Matter::Tile && f.terminal == rc::kMoulding && f.n[2] > 0.5)
			{
				f.matter = Matter::Timber;
				break;
			}
		EXPECT_GT (Uncovered (m).bad, 0u);
	}
}

TEST (TEST_cgarchi_romanesque_transept, every_bay_is_open)
{
	for (const Parameters &p : kSettings)
	{
		const Parameters bare = With (p, {{"vitrages", "non"}, {"vantaux", "non"}});
		const rc::Tally t = ClosedBays (ModelOf (bare));
		EXPECT_GT (t.tested, 100u);
		EXPECT_EQ (t.bad, 0u) << Text (p);
	}
	EXPECT_GT (ClosedBays (ModelOf (kFull)).bad, 0u) << "des vitrages arretent ces rayons";
}

TEST (TEST_cgarchi_romanesque_transept, no_plaster_is_seen_outside_and_no_rubble_inside)
{
	for (const Parameters &p : kSettings)
	{
		if (p.count ("materiaux") != 0)
			continue;
		const Model m = ModelOf (p);
		const Seen s = Look (m);
		EXPECT_GT (s.tested, 1000u);
		EXPECT_EQ (s.rubbleInside, 0u) << Text (p);
		EXPECT_EQ (s.plasterOutside, 0u) << Text (p);
		EXPECT_EQ (rc::VisibleSeams (m).bad, 0u) << Text (p);
	}
	const Seen plain = Look (ModelOf (With (kPaulinzella, {{"materiaux", "non"}})));
	EXPECT_GT (plain.rubbleInside, 0u) << "sans partage des parements, le moellon est vu dedans";
}

TEST (TEST_cgarchi_romanesque_transept, the_decor_stands_on_the_walls)
{
	for (const Parameters &p : kSettings)
	{
		const Model m = ModelOf (p), structure = rc::StructureOf (m);
		const rc::DecorFaults decor = rc::DecorFaultsOf (structure, false);
		EXPECT_EQ (decor.Bad (), 0u) << decor.Text () << "\n" << Text (p);
		const rc::FittingFaults fittings = rc::FittingFaultsOf (m);
		EXPECT_EQ (fittings.Bad (), 0u) << fittings.Text () << "\n" << Text (p);
		if (p.count ("faitieres") != 0)
			continue;
		const rc::RidgeFaults ridges = rc::RidgeFaultsOf (m);
		EXPECT_EQ (ridges.Bad (), 0u) << ridges.Text () << "\n" << Text (p);
	}
}

// Cotes de Paulinzella, en metres, contre les sources (registre RR-27 a RR-29) : relevees au README roman, ou mesurees sur les planches de
// Dehio, a 0,1 m pres, 0,2 m pour le plan.
TEST (TEST_cgarchi_romanesque_transept, paulinzella_keeps_the_measures_of_its_sources)
{
	const Model m = ModelOf (kPaulinzella);
	std::vector<Box> walls;
	for (const rc::Piece &p : m.pieces)
		if (p.terminal == "roman.mur")
			walls.push_back (BoxOf (p));
	ASSERT_EQ (walls.size (), 14u);
	const Box &west = walls[5], &east = walls[6], &gable = walls[10], &choir = walls[12], &end = walls[13];
	const auto key = [&] (std::size_t wall, double lo, double hi, double foot, double below = 17.3) {   // plus haut sommet d'une baie du mur ouest, entre deux distances a l'axe
		std::vector<const rc::Piece *> all;
		for (const rc::Piece &p : m.pieces)
			if (p.terminal == "roman.mur")
				all.push_back (&p);
		double top = -1e9;
		for (const V3 &v : all[wall]->v)
			if (std::fabs (v[1]) > lo && std::fabs (v[1]) < hi && v[2] > foot && v[2] < below)
				top = std::max (top, v[2]);
		return top;
	};
	struct Measure
	{
		const char *name;
		double model, source, slack;
	};
	for (const Measure &q : std::vector<Measure> {
	         {"nef, de la facade au transept", west.lo[0] - walls[4].hi[0], 36.07, 0.1},
	         {"longueur hors oeuvre des bras", gable.hi[1] - walls[9].lo[1], 30.3, 0.1},
	         {"vide du transept", east.lo[0] - west.hi[0], 7.9, 0.25},
	         {"vide du choeur", end.lo[0] - east.hi[0], 8.0, 0.2},
	         {"vide du choeur, en travers", 2.0 * choir.lo[1], 7.7, 0.01},
	         {"clef de l'arc de croisee", key (5, -1.0, 0.5, 1.0), 17.0, 0.05},
	         {"clef des arcs des bas-cotes", key (5, 6.0, 8.0, 1.0), 8.2, 0.05},
	         {"sommet des fenetres des bras", key (5, 11.9, 12.2, 15.0, 17.0), 16.45, 0.15},
	     })
		EXPECT_NEAR (q.model, q.source, q.slack) << q.name;
	// Panneau : fond a 0,1 m, de 10,05 a 14,75 m de l'axe, de 13,3 a 17,25 m de haut ; dix arcs.
	Box field;
	for (const Facet &f : m.facets)
		if (f.terminal == "roman.mur" && f.n[0] < -0.999 && std::fabs (f.p[0][0] - west.lo[0] - 0.1) < 1e-4 && f.p[0][1] > 0.0)
			for (const V3 &v : f.p)
				for (int k = 0; k < 3; ++k)
				{
					field.lo[k] = std::min (field.lo[k], v[k]);
					field.hi[k] = std::max (field.hi[k], v[k]);
				}
	EXPECT_NEAR (field.lo[1], 10.06, 0.1);
	EXPECT_NEAR (field.hi[1], 14.68, 0.1);
	EXPECT_NEAR (field.lo[2], 13.3, 0.1);
	EXPECT_NEAR (field.hi[2], 17.25, 0.1);
}

// --- refus ---

TEST (TEST_cgarchi_romanesque_transept, impossible_settings_are_refused_by_name_and_their_advice_works)
{
	struct Case
	{
		Parameters params;
		const char *subject, *motif;
		std::vector<Parameters> cures;   // un par conseil du message
	};
	const Parameters low = {{"hauteur", "14.4"}, {"arcCroisee", "8"}};
	const Parameters squat = {{"charpente", "non"}, {"pente", "1.2"}, {"penteBasCote", "0.2"}, {"bras", "10"}, {"absidiole", "5"}, {"fenetre", "0.3"}, {"elancement", "1"}, {"hauteurBasCote", "5.5"}, {"appuiHaut", "6.95"},
	                          {"hauteur", "7.65"}, {"arcCroisee", "3"}, {"abside", "5"}, {"hauteurAbside", "3"}, {"saillie", "0"}};
	const Parameters narrow = {{"largeur", "4"}, {"abside", "3"}, {"fenetresAbside", "0"}, {"fenetre", "1.2"}, {"appuiBasCote", "3.3"}, {"fenetresPignon", "2"}};
	// Dans l'ordre des contraintes de la grammaire.
	const std::vector<Case> cases = {
		{low, "hauteur", "qu'un transept impose", {{{"hauteur", "15"}}, {{"appuiHaut", "10.6"}}, {{"transept", "non"}}}},
		{With (low, {{"hauteurAbside", "11"}, {"appuiHaut", "10"}, {"pente", "0.5"}}), "hauteur", "qu'un transept impose", {{{"hauteurAbside", "9"}}}},
		{{{"arcCroisee", "12"}}, "arcCroisee", "arcs de la croisee plus hauts", {{{"arcCroisee", "11"}}, {{"hauteur", "18"}}}},
		{{{"fenetresBasCote", "non"}, {"hauteurBasCote", "4.8"}}, "hauteurBasCote", "pris dans l'appentis", {{{"hauteurBasCote", "5.4"}}, {{"naissance", "3.3"}}}},
		{{{"absidiole", "1.4"}}, "absidiole", "absidioles trop petites", {{{"absidiole", "1.5"}}, {{"absidiole", "0"}}}},
		{{{"absidiole", "4"}}, "absidiole", "trop larges pour les bras", {{{"absidiole", "3"}}, {{"bras", "6"}}}},
		{{{"epaisseur", "0.5"}, {"ressauts", "0"}, {"fenetre", "0.5"}, {"absidiole", "3.6"}}, "absidiole", "trop larges pour les bras", {{{"absidiole", "3.1"}}, {{"bras", "5"}}}},   // par le debord de leur toit
		{squat, "absidiole", "plus hautes que l'egout", {{{"absidiole", "3"}}, {{"naissance", "3"}}, {{"hauteur", "9"}}}},
		{{{"bras", "2"}}, "bras", "trop courts pour leur fenetre", {{{"bras", "4"}}, {{"fenetre", "0.4"}}, {{"ebrasement", "1"}, {"fenetre", "0.6"}}, {{"fenetresBras", "non"}}}},
		{narrow, "fenetresPignon", "trop larges pour le pignon", {{{"fenetresPignon", "1"}}, {{"fenetre", "0.9"}}, {{"ebrasement", "1.2"}}}},
		{{{"fenetresBasCote", "non"}, {"fenetresPignon", "2"}, {"appuiBasCote", "0.5"}}, "fenetresPignon", "trop pres du sol ou du plafond", {{{"appuiBasCote", "1"}}, {{"fenetresPignon", "0"}}}},
		{{{"fenetresBasCote", "non"}, {"fenetresPignon", "2"}, {"appuiBasCote", "12"}, {"elancementBas", "4"}}, "fenetresPignon", "trop pres du sol ou du plafond", {{{"elancementBas", "3"}}}},
	};
	const std::string text (sg::RomanesqueBasilicaGrammarText ());
	std::set<std::string> motifs, seen;
	for (std::size_t at = text.find ("\nrequire ", text.find ("\n# Transept et choeur")); at != std::string::npos; at = text.find ("\nrequire ", at + 1))
	{
		const std::size_t from = text.find ('"', at);
		motifs.insert (text.substr (from + 1, text.find ('"', from + 1) - from - 1));
	}
	EXPECT_EQ (motifs.size (), 9u);
	for (const Case &c : cases)
	{
		const Parameters params = With ({{"transept", "oui"}}, c.params);
		const Refusal r = RefusalOf (params);
		EXPECT_EQ (r.category, "contrainte") << c.motif;
		EXPECT_EQ (r.subject, c.subject) << c.motif << " : " << r.message;
		EXPECT_NE (r.message.find (c.motif), std::string::npos) << c.motif << " / " << r.message;
		for (const std::string &motif : motifs)
			if (r.message.find (motif) != std::string::npos)
				seen.insert (motif);
		for (const Parameters &cure : c.cures)
		{
			const Parameters cured = With (params, cure);
			EXPECT_EQ (RefusalOf (cured).message, "") << c.motif << " :" << Text (cure);
			if (cured.at ("transept") == "oui" && RefusalOf (cured).message.empty ())
				ExpectSound (ModelOf (cured), Text (cured));
		}
		// Sans transept, tous ces reglages sont admis ; seul le domaine de `absidiole` vaut partout.
		if (std::string (c.motif) != "absidioles trop petites")
			EXPECT_EQ (RefusalOf (With (params, {{"transept", "non"}})).message, "") << c.motif;
	}
	EXPECT_EQ (seen, motifs) << "un cas par contrainte";
}

// --- balayage ---

namespace
{

// Juge `steps` + 1 valeurs d'un reglage numerique, seul, sur tout son domaine : fermeture, place et faces confondues a chaque pas ;
// decor, parements et baies, par rayons, tous les `every` pas.
void Sweep (const Parameters &base, const std::string &name, double lo, double hi, int steps, bool integer, int every = 1)
{
	std::size_t meshes = 0, refusals = 0;
	for (int i = 0; i <= steps; ++i)
	{
		const double value = lo + (hi - lo) * i / steps;
		char written[32];
		std::snprintf (written, sizeof written, integer ? "%.0f" : "%.4f", value);
		const Parameters params = With (base, {{name, written}});
		const std::string what = name + " = " + written + "\n" + Text (base);
		Model m;
		const Refusal r = RefusalOf ([&] { m = ModelOf (params); });
		if (!r.message.empty ())
		{
			EXPECT_TRUE (r.category == "contrainte" || (r.category == "parametre-domaine" && !integer)) << r.category << " " << r.message << "\n" << what;
			++refusals;
			continue;
		}
		++meshes;
		ExpectSound (m, what);
		if (i % every != 0)
			continue;
		const rc::DecorFaults decor = rc::DecorFaultsOf (rc::StructureOf (m), false);
		EXPECT_EQ (decor.Bad (), 0u) << decor.Text () << "\n" << what;
		const rc::FittingFaults fittings = rc::FittingFaultsOf (m);
		EXPECT_EQ (fittings.Bad (), 0u) << fittings.Text () << "\n" << what;
		const rc::RidgeFaults ridges = rc::RidgeFaultsOf (m);
		EXPECT_EQ (ridges.Bad (), 0u) << ridges.Text () << "\n" << what;
		const Seen look = Look (m);
		EXPECT_EQ (look.rubbleInside + look.plasterOutside, 0u) << what;
		const rc::Tally bays = ClosedBays (ModelOf (With (params, {{"vitrages", "non"}, {"vantaux", "non"}})));
		EXPECT_EQ (bays.bad, 0u) << what;
	}
	std::printf ("  %s : %zu maillages, %zu refus\n", name.c_str (), meshes, refusals);
	EXPECT_GT (meshes, 0u) << name;
}

bool OfTheTransept (const std::string &name)
{
	return std::set<std::string> {"bras", "choeur", "arcCroisee", "retraitCroisee", "absidiole"}.count (name) != 0;
}

} // namespace

TEST (TEST_cgarchi_romanesque_transept, every_measure_of_the_transept_gives_a_sound_mesh_or_a_named_constraint)
{
	for (const Basilica::FloatRange &r : Basilica::FloatRanges ())
		if (OfTheTransept (r.grammar))
			for (const Parameters &base : {kFull, kOpen})
				Sweep (base, r.grammar, r.min, r.max, 12, false);
}

// Le meme balayage, a pas fin et sur toutes les cotes ; long, il se lance a la main : --gtest_also_run_disabled_tests.
class RomanesqueTranseptSweep : public testing::TestWithParam<std::size_t>
{
};

TEST_P (RomanesqueTranseptSweep, DISABLED_every_measure_by_small_steps)
{
	const std::size_t reals = Basilica::FloatRanges ().size (), which = GetParam () / 4;
	const Parameters paulinzella = With (With (kPaulinzella, kDecor), {{"segments", "32"}});
	const std::vector<Parameters> bases = {kFull, paulinzella, kOpen, With (With (paulinzella, kOpenings), {{"charpente", "non"}})};
	const Parameters &base = bases[GetParam () % 4];
	if (which < reals)
	{
		const Basilica::FloatRange &r = Basilica::FloatRanges ()[which];
		Sweep (base, r.grammar, r.min, r.max, 200, false, OfTheTransept (r.grammar) ? 1 : 5);
	}
	else
	{
		const Basilica::IntRange &r = Basilica::IntRanges ()[which - reals];
		if (std::string (r.grammar) != "segments")
			Sweep (base, r.grammar, r.min, r.max, r.max - r.min, true);
	}
}

INSTANTIATE_TEST_SUITE_P (TEST_cgarchi_romanesque_transept, RomanesqueTranseptSweep, testing::Range (std::size_t {0}, 4 * (Basilica::FloatRanges ().size () + Basilica::IntRanges ().size ())));
