// Eglise gothique : bibliotheque `gothique` (shape_grammar_gothic.h) et grammaire gothic-church/v2.

#include <gtest/gtest.h>

#include <algorithm>
#include <any>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <random>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <cgarchi/romanesque_print.h>
#include <cgarchi/shape_grammar_core_language.h>
#include <cgarchi/shape_grammar_gothic.h>
#include <cgarchi/shape_grammar_roman.h>

#include "gothic_carpentry_checks.h"
#include "gothic_tracery_checks.h"
#include "gothic_vault_checks.h"
#include "mesh.h"

namespace
{

namespace sg = cgarchi::shape_grammar;
namespace gc = gothic_checks;
using cgarchi::romanesque::Matter;
using gc::Facet;
using gc::Model;
using gc::Piece;
using gc::V3;

// Proportions de la nef type de Viollet-le-Duc (gothic_church_plan.md, par. 14).
const sg::GrammarParameters kSlender = {{"elancement", "2.5"}, {"travee", "0.583"}, {"basCote", "0.583"}, {"chapiteau", "0.25"},
                                        {"triforium", "0.42"}, {"teteArc", "0.31"}, {"teteRampant", "0.51"}};

// Prereglages des sources (gothic_church_plan.md, par. 4) : arc-boutant haut a Soissons, bas a Longpont.
const sg::GrammarParameters kSoissons = {{"largeur", "12.5"}, {"elancement", "2.368"}, {"travee", "0.5"}, {"basCote", "0.455"}, {"brisureArcades", "0.78"},
                                         {"chapiteau", "0.3"}, {"triforium", "0.455"}, {"appui", "0.605"}, {"glacis", "1.7"}, {"arase", "1.065"},
                                         {"teteArc", "0.59"}, {"teteRampant", "0.94"}, {"rampant", "0.7"}};
const sg::GrammarParameters kLongpont = {{"largeur", "13.4"}, {"elancement", "2.0075"}, {"travee", "0.445"}, {"basCote", "0.5"}, {"brisureArcades", "0.93"},
                                         {"chapiteau", "0.32"}, {"triforium", "0.485"}, {"arase", "1.035"}, {"teteArc", "0.29"}, {"teteRampant", "0.55"},
                                         {"rampant", "0.51"}, {"contrefort", "3"}, {"culee", "0.648"}, {"bombement", "0"}};

Model ModelOf (const sg::GrammarParameters &params = {})
{
	return gc::ModelOf (sg::GothicChurchGrammar (), params);
}

sg::GrammarParameters With (sg::GrammarParameters params, const sg::GrammarParameters &more)
{
	for (const auto &[name, value] : more)
		params[name] = value;
	return params;
}

// Rang des pieces, ordre de la grammaire, pour `n` travees.
struct Ranks
{
	std::size_t n;

	std::size_t Nave (std::size_t side) const { return 1 + side; }
	std::size_t Ring (std::size_t bay, std::size_t side) const { return 3 + 2 * bay + side; }
	std::size_t Aisle (std::size_t side) const { return 3 + 2 * n + 2 * side; }
	std::size_t AisleEnd (std::size_t side) const { return Aisle (side) + 1; }
	std::size_t Front () const { return 7 + 2 * n; }
	// Facade : le mur, puis trois tablettes. Corniche : trois assises par mur de nef et par pan, apres les huit pieces des aretes.
	std::size_t Coping (std::size_t i) const { return Front () + 1 + i; }
	std::size_t Apse (std::size_t i) const { return Front () + 4 + i; }
	std::size_t Cornice (std::size_t side, std::size_t course) const { return Front () + 15 + 3 * side + course; }
	std::size_t Pier (std::size_t line, std::size_t side) const { return Front () + 30 + 6 * line + 3 * side; }
	std::size_t Flyer (std::size_t line, std::size_t side) const { return Pier (line, side) + 1; }
	std::size_t LeanTo (std::size_t side) const { return Pier (n + 1, 0) + side; }
	std::size_t Roof () const { return LeanTo (2); }
	// Pile : base, noyau, colonnes, tailloir ; les demi-piles des deux bouts ont une colonne de moins.
	std::size_t PierSize (std::size_t line) const { return line == 0 || line == n ? 6 : 7; }
	std::size_t Compound (std::size_t line, std::size_t side) const { return Roof () + 1 + (line == 0 ? 0 : 14 * line - 2) + side * PierSize (line); }
	std::size_t Abacus (std::size_t line, std::size_t side) const { return Compound (line, side) + PierSize (line) - 1; }
	// Faisceau : dosseret, colonnettes, tailloir, puis deux bagues dans la nef, un socle dans le bas-cote, les deux dans l'abside.
	std::size_t High (std::size_t line, std::size_t side) const { return Compound (n, 1) + 6 + 14 * line + 7 * side; }
	std::size_t Low (std::size_t line, std::size_t side) const { return High (n + 1, 0) + 12 * line + 6 * side; }
	std::size_t Corner (std::size_t i) const { return Low (n, 0) + 6 * i; }
	std::size_t Arcade (std::size_t bay, std::size_t side) const { return Corner (4) + 2 * bay + side; }
	std::size_t Courses () const { return Arcade (n, 0); }
	// Dix bandeaux, neuf larmiers, deux corniches, deux filets, quatre colliers par ligne.
	std::size_t Vaults () const { return Courses () + 23 + 4 * (n + 1); }
	// Seize pieces par travee de nef et de bas-cote, vingt-cinq pour l'abside.
	std::size_t Windows () const { return Vaults () + 16 * 3 * n + 25; }
	// Trois dalles par fenetre a quatre lancettes, nef, abside et facade ; une par fenetre a deux, bas-cotes, leurs bouts et abside. Sans la charpente.
	// Puis les appuis en pente des fenetres hautes, nef (sud, nord) et abside.
	std::size_t Sill (std::size_t i) const { return Count () - 2 * n - 5 + i; }
	std::size_t Count () const { return Windows () + 3 * (2 * n + 6) + 2 * n + 9 + 2 * n + 5; }
};

// Nombre de pieces de la charpente.
std::size_t CarpentrySize (const Model &m)
{
	const double W = m.values.at ("largeur"), t = m.values.at ("travee") * W;
	const std::size_t n = static_cast<std::size_t> (m.values.at ("travees")), collars = W - 1.0 > 12.0 + 1e-9 ? 3 : 2;
	const std::size_t trusses = n * static_cast<std::size_t> (std::ceil (t / 3.6 - 1e-9));
	const std::size_t last = static_cast<std::size_t> (std::lround ((W / 2.0 * (std::sqrt (2.0) - 1.0) - 0.08) / 0.62));   // pas entre la derniere travee et la croupe
	const std::size_t rafters = 2 * static_cast<std::size_t> (std::lround (t / 1.2));   // d'un appentis, par travee
	const std::size_t hidden = t / static_cast<double> (rafters) > 0.6025 ? 1 : 2;     // chevrons pris dans la facade et dans le mur est
	const std::size_t nave = (trusses + 1 + 4 * trusses + last - 1) * (8 + collars) + 10 + 1 + 2 * trusses;   // fermes, sablieres, sous-faite, croix
	const std::size_t hip = 5 * 5 + 10 * 3 + 5;   // demi-fermes, chevrons, enrayure
	const std::size_t aisle = n * (6 + 2 + rafters) + 1 - hidden;   // demi-fermes, cours de rive, chevrons, panne
	return nave + hip + 2 * aisle;
}

using Keep = std::function<bool (const V3 &)>;

double Lowest (const Piece &p, std::size_t axis, const Keep &keep)
{
	double z = 1e9;
	for (const V3 &v : p.v)
		if (keep (v))
			z = std::min (z, v[axis]);
	return z;
}

double Highest (const Piece &p, std::size_t axis, const Keep &keep)
{
	double z = -1e9;
	for (const V3 &v : p.v)
		if (keep (v))
			z = std::max (z, v[axis]);
	return z;
}

bool Near (double a, double b) { return std::fabs (a - b) < 1e-3; }

// Niveaux de la source : `t0`, par. 0.6 du README de l'architecture gothique, recopie.
struct Source
{
	double W = 12.0, HW = 2.0, tW = 0.5, AW = 0.5, k = 2.0 / 3.0, arcades = 2.0 / 3.0, chap = 0.29, trif = 0.48, appui = 0.66, arase = 1.09, ri = 0.5, rr = 0.85;
	int    travees = 7;
	double rampantSlope = std::tan (32.0 * 3.14159265358979323846 / 180.0), roofSlope = std::tan (58.0 * 3.14159265358979323846 / 180.0);

	std::map<std::string, double> Levels () const
	{
		const double H = HW * W, t = tW * W, A = AW * W, sd = 0.89 * W, sf = 0.89 * t, R = k * sd, c = R - sd / 2.0;
		const double hExt = std::sqrt (R * R - c * c), hInt = std::sqrt ((R - 0.4) * (R - 0.4) - c * c), S = H - hInt, p = t - (0.10 * W + 0.10);
		const double x0 = 0.9, xc = A - 0.4, L = xc - x0, Ra = 1.2 * L, cx = x0 - 0.2 * L, zi = S + ri * hInt, zr = S + rr * hInt;
		return {{"naissance de la voute", S},
		        {"naissance du formeret", S + hExt - std::sqrt (3.0) / 2.0 * sf},
		        {"chapiteau", chap * H},
		        {"sommet des arcades", chap * H + p * std::sqrt (arcades - 0.25)},
		        {"sol du triforium", trif * H},
		        {"appui", appui * H},
		        {"rayon de l'arc-boutant", Ra},
		        {"intrados au mur", zi},
		        {"rampant au mur", zr},
		        {"naissance de l'arc-boutant", zi - std::sqrt (Ra * Ra - (x0 - cx) * (x0 - cx))},
		        {"rampant a la culee", zr - rampantSlope * L},
		        {"dehors de la culee", A + 1.0 + 1.8},
		        {"arase", arase * H},
		        {"faite", arase * H + (W / 2.0 + 0.5) * roofSlope},
		        {"longueur", travees * t + 0.707 * W}};
	}
};

// Les memes, releves sur le maillage. Le solin de 0,30 m sous l'appui et la baie a 0,20 m au-dessus sont ceux de GE-2 et de GE-72.
std::map<std::string, double> Measured (const Model &m, const Source &s)
{
	const Ranks at {static_cast<std::size_t> (s.travees)};
	const double t = s.tW * s.W, half = s.W / 2.0, xTete = half + 0.9, xCulee = half + s.AW * s.W - 0.4;
	const auto any = [] (const V3 &) { return true; };
	std::map<std::string, double> z;
	const Piece &front = m.pieces.at (at.Front ()), &ring = m.pieces.at (at.Ring (1, 1)), &nave = m.pieces.at (at.Nave (1));
	const double jamb = 2.6 / 12.0 * s.W;
	z["naissance de la voute"] = Highest (front, 2, [&] (const V3 &v) { return Near (v[1], jamb); });
	const double window = std::min (0.89 * t - 0.4, t - 1.02) / 2.0;
	const auto atWindow = [&] (const V3 &v) { return Near (v[0], 1.5 * t + window) && v[2] > s.appui * s.HW * s.W; };
	z["naissance du formeret"] = Highest (nave, 2, atWindow);
	z["appui"] = Lowest (nave, 2, atWindow) - 0.2;
	z["chapiteau"] = Highest (m.pieces.at (at.Abacus (1, 1)), 2, any);
	z["sommet des arcades"] = Lowest (ring, 2, [&] (const V3 &v) { return Near (v[0], 1.5 * t); });
	z["arase"] = Highest (nave, 2, any);
	const Piece &roof = m.pieces.at (at.Roof ());
	z["faite"] = Lowest (roof, 2, [] (const V3 &v) { return Near (v[1], 0.0); });
	// Dessous de l'appentis : la droite par ses deux bouts.
	const Piece &lean = m.pieces.at (at.LeanTo (1));
	const double y0 = Lowest (lean, 1, any), y1 = Highest (lean, 1, any);
	const double z0 = Lowest (lean, 2, [&] (const V3 &v) { return Near (v[1], y0); }), z1 = Lowest (lean, 2, [&] (const V3 &v) { return Near (v[1], y1); });
	z["sol du triforium"] = z0 + (z1 - z0) * (half + s.AW * s.W + 1.0 - y0) / (y1 - y0);
	EXPECT_NEAR (z0 + (z1 - z0) * (half + 0.5 - y0) / (y1 - y0), s.appui * s.HW * s.W - 0.30, 1e-3);
	const Piece &flyer = m.pieces.at (at.Flyer (2, 1));
	z["intrados au mur"] = Lowest (flyer, 2, [&] (const V3 &v) { return Near (v[1], xTete); });
	z["rampant au mur"] = Highest (flyer, 2, [&] (const V3 &v) { return Near (v[1], xTete); });
	z["naissance de l'arc-boutant"] = Lowest (flyer, 2, any);
	const double end = Highest (flyer, 1, any), top = Highest (flyer, 2, [&] (const V3 &v) { return Near (v[1], end); });
	z["rampant a la culee"] = top + (z["rampant au mur"] - top) * (end - xCulee) / (end - xTete);
	// Cercle tangent a la verticale a la culee, par la naissance et par l'intrados au mur : 2 R a = a^2 + b^2.
	const double a = xCulee - xTete, b = z["intrados au mur"] - z["naissance de l'arc-boutant"];
	z["rayon de l'arc-boutant"] = (a * a + b * b) / (2.0 * a);
	z["dehors de la culee"] = Highest (m.pieces.at (at.Pier (2, 1)), 1, any) - half;
	const Piece &east = m.pieces.at (at.Apse (1));
	z["longueur"] = Highest (east, 0, any) - 0.5;
	return z;
}

void ExpectLevels (const Model &m, const Source &s)
{
	const std::map<std::string, double> expected = s.Levels (), measured = Measured (m, s);
	EXPECT_EQ (expected.size (), measured.size ());
	for (const auto &[name, value] : expected)
		EXPECT_NEAR (measured.at (name), value, 0.01) << name;
}

Source Slender ()
{
	Source s;
	s.HW = 2.5;
	s.tW = s.AW = 0.583;
	s.chap = 0.25;
	s.trif = 0.42;
	s.ri = 0.31;
	s.rr = 0.51;
	return s;
}

struct Refusal
{
	sg::ErrorCategory category;
	std::string       subject, motif;
};

// Rien si la grammaire est admise.
std::optional<Refusal> RefusalOf (const std::shared_ptr<const sg::GrammarTree> &tree, const sg::GrammarParameters &params)
{
	try
	{
		const sg::Instance instance = sg::Instantiate (tree, params);
		sg::MeshSink sink;
		sg::Derive (instance, sink);
	}
	catch (const sg::GrammarError &e)
	{
		return Refusal {e.Category (), e.Subject (), e.what ()};
	}
	return std::nullopt;
}

std::shared_ptr<const sg::GrammarTree> LoadGothic (const std::string &text)
{
	auto registry = std::make_shared<sg::LibraryRegistry> ();
	registry->Add (sg::RomanLibrary ());
	registry->Add (sg::GothicLibrary ());
	return sg::LoadGrammar (text, "essai", registry);
}

// Appui des fenetres hautes a la hauteur des chapiteaux de la nef.
const sg::GrammarParameters kHighSill = {{"largeur", "11.949276"}, {"elancement", "1.979364"}, {"travee", "0.429293"}, {"basCote", "0.548337"},
                                         {"brisure", "0.807118"}, {"chapiteau", "0.255205"}, {"triforium", "0.480667"}, {"appui", "0.678707"},
                                         {"arase", "1.092459"}, {"murBasCote", "1.26095"}, {"contrefort", "1.728155"}, {"teteArc", "0.449232"},
                                         {"teteRampant", "0.866528"}, {"rampant", "0.549914"}, {"culee", "0.565024"}, {"comble", "1.987087"},
                                         {"voutain", "0.109223"}, {"travees", "3"}};

// Grammaire de l'eglise ou `from` devient `to` : une faute dans le produit, vue par le controle.
std::shared_ptr<const sg::GrammarTree> Altered (const std::string &from, const std::string &to)
{
	std::string text (sg::GothicChurchGrammarText ());
	const std::size_t at = text.find (from);
	EXPECT_NE (at, std::string::npos) << from;
	EXPECT_EQ (text.find (from, at + 1), std::string::npos) << from;
	return LoadGothic (text.replace (at, from.size (), to));
}

// Plus grande sortie des piles, faisceaux, arcatures et bandeaux hors des murs, en metres ; negative s'ils restent dedans.
double Protrusion (const Model &m)
{
	const double W = m.values.at ("largeur"), t = m.values.at ("travee") * W, A = m.values.at ("basCote") * W;
	const std::size_t n = static_cast<std::size_t> (m.values.at ("travees"));
	const double x1 = static_cast<double> (n) * t, yNave = W / 2.0 + 0.5;
	const gc::Envelope walls {-1.0, x1, 0.48, yNave, W / 2.0 + A + m.values.at ("murBasCote"), x1 + W / 2.0 * (std::sqrt (2.0) - 1.0)};
	double excess = -1e9;
	// Compte depuis la fin : un chapiteau a la hauteur de l'appui retire des bagues.
	const auto fitting = [] (const Piece &p) { return p.terminal == "gothique.remplage" || p.terminal == "gothique.vitrage" || gc::IsTimber (p); };
	const std::size_t fittings = static_cast<std::size_t> (std::count_if (m.pieces.begin (), m.pieces.end (), fitting));
	const std::size_t end = m.pieces.size () - fittings - (2 * n + 5) - (Ranks {n}.Windows () - Ranks {n}.Courses () - 10);
	for (std::size_t i = Ranks {n}.Compound (0, 0); i < end; ++i)
		for (const V3 &v : m.pieces.at (i).v)
			excess = std::max (excess, walls.Excess (v));
	return excess;
}

} // namespace

TEST (TEST_cgarchi_gothic_church, the_levels_are_those_of_the_source)
{
	ExpectLevels (ModelOf (), Source {});
	ExpectLevels (ModelOf (kSlender), Slender ());
	EXPECT_NEAR (Slender ().Levels ().at ("naissance de la voute"), 23.2, 0.4);
	// L'instrument voit un reglage qui change.
	Source sharp;
	sharp.k = 0.8;
	const std::map<std::string, double> plain = Measured (ModelOf (), Source {}), changed = Measured (ModelOf ({{"brisure", "0.8"}}), Source {});
	std::size_t moved = 0;
	for (const auto &[name, value] : plain)
		moved += std::fabs (changed.at (name) - value) > 0.01 ? 1 : 0;
	EXPECT_EQ (moved, 6u);   // voute, formeret, et quatre cotes de l'arc-boutant ; pas les arcades
	ExpectLevels (ModelOf ({{"brisure", "0.8"}}), sharp);
	Source pointed;
	pointed.arcades = 0.78;
	EXPECT_GT (pointed.Levels ().at ("sommet des arcades"), Source {}.Levels ().at ("sommet des arcades") + 0.3);
	ExpectLevels (ModelOf ({{"brisureArcades", "0.78"}}), pointed);
}

TEST (TEST_cgarchi_gothic_church, every_piece_is_a_closed_and_oriented_volume)
{
	for (const sg::GrammarParameters &params : {sg::GrammarParameters {}, kSlender, sg::GrammarParameters {{"travees", "3"}, {"segments", "16"}},
	                                            sg::GrammarParameters {{"travees", "9"}, {"segments", "64"}, {"largeur", "14.7"}}})
	{
		const Model m = ModelOf (params);
		const std::size_t n = params.count ("travees") ? std::stoul (params.at ("travees")) : 7;
		ASSERT_EQ (m.pieces.size (), Ranks {n}.Count () + CarpentrySize (m));
		for (const Piece &p : m.pieces)
			EXPECT_EQ (gc::Defect (p), "") << p.terminal;
	}
}

TEST (TEST_cgarchi_gothic_church, the_whole_is_one_body_without_closed_voids)
{
	const std::array<sg::GrammarParameters, 5> cases = {sg::GrammarParameters {}, kSlender, sg::GrammarParameters {{"travees", "3"}, {"comble", "2.15"}, {"largeur", "10"}},
	                                                    sg::GrammarParameters {{"travees", "3"}, {"lancettes", "4"}}, sg::GrammarParameters {{"travees", "3"}, {"lancettes", "2"}}};
	for (const sg::GrammarParameters &params : cases)
	{
		const gc::Union u = gc::UnionOf (ModelOf (params).facets, 0.05);
		EXPECT_EQ (u.solids, 1u);
		EXPECT_EQ (u.negative, 0u);
		EXPECT_TRUE (u.voids.empty () || u.voids.front () <= 1e-3) << u.voids.front ();
	}
	// L'instrument voit un toit souleve, une piece retournee, et un vide clos.
	const Ranks at {3};
	Model lifted = ModelOf ({{"travees", "3"}});
	gc::Move (lifted, at.Roof (), {0.0, 0.0, 1.0});
	EXPECT_EQ (gc::UnionOf (lifted.facets, 0.05).solids, 2u);
	Model turned = ModelOf ({{"travees", "3"}});
	for (std::size_t f = 0; f < turned.pieces[0].f.size (); ++f)
		std::swap (turned.facets[f].p[0], turned.facets[f].p[1]);
	EXPECT_GT (gc::UnionOf (turned.facets, 0.1).negative, 1000u);
	std::vector<Facet> hollow;
	for (const auto &[size, inward] : {std::pair (4.0, false), std::pair (1.0, true)})
	{
		const auto corner = [s = size / 2.0] (int i) { return V3 {i & 1 ? s : -s, i & 2 ? s : -s, i & 4 ? s : -s}; };
		for (const std::array<int, 4> &q : {std::array<int, 4> {0, 2, 3, 1}, {4, 5, 7, 6}, {0, 1, 5, 4}, {2, 6, 7, 3}, {0, 4, 6, 2}, {1, 3, 7, 5}})
			for (const std::array<int, 3> &t : {std::array<int, 3> {q[0], q[1], q[2]}, std::array<int, 3> {q[0], q[2], q[3]}})
				hollow.push_back ({{corner (t[0]), corner (inward ? t[2] : t[1]), corner (inward ? t[1] : t[2])}, {}, 0.0, Matter::Rubble, ""});
	}
	const gc::Union u = gc::UnionOf (hollow, 0.05);
	EXPECT_EQ (u.solids, 1u);
	ASSERT_EQ (u.voids.size (), 1u);
	EXPECT_NEAR (u.voids[0], 1.0, 0.06);
}

TEST (TEST_cgarchi_gothic_church, no_visible_faces_share_a_plane)
{
	for (const sg::GrammarParameters &params : {sg::GrammarParameters {{"travees", "3"}}, With (kSlender, {{"travees", "3"}}),
	                                            sg::GrammarParameters {{"travees", "3"}, {"largeur", "14.7"}}, kHighSill,
	                                            sg::GrammarParameters {{"travees", "3"}, {"lancettes", "4"}, {"vitrages", "oui"}},
	                                            sg::GrammarParameters {{"travees", "3"}, {"lancettes", "2"}, {"vitrages", "oui"}}})
	{
		Model m = ModelOf (params);
		const gc::Overlaps clean = gc::OverlapsOf (m);
		EXPECT_LT (clean.visible, 1e-4) << clean.terminals << " en " << clean.where[0] << " " << clean.where[1] << " " << clean.where[2];
		EXPECT_GT (clean.buried, 1.0);   // les enfouies existent, et ne comptent pas
		// Deux murs de nef dans le meme plan, l'un glisse vers l'est.
		m.pieces.push_back (m.pieces[1]);
		const std::vector<Facet> wall (m.facets.begin () + static_cast<std::ptrdiff_t> (m.pieces[0].f.size ()),
		                               m.facets.begin () + static_cast<std::ptrdiff_t> (m.pieces[0].f.size () + m.pieces[1].f.size ()));
		m.facets.insert (m.facets.end (), wall.begin (), wall.end ());
		gc::Move (m, m.pieces.size () - 1, {0.4, 0.0, 0.0});
		EXPECT_GT (gc::OverlapsOf (m).visible, 10.0);
	}
	// Fautes de la grammaire : arcature au nu du mur ; demi-pile de l'est coupee au nu du mur est, chapiteau compris.
	const auto fault = [] (const std::string &from, const std::string &to) { return gc::OverlapsOf (gc::ModelOf (Altered (from, to), {{"travees", "3"}})); };
	EXPECT_GT (fault ("let profondeurMeneau = 0.5", "let profondeurMeneau = 1").visible, 1.0);
	EXPECT_GT (fault ("let saillieArcature = 0.03", "let saillieArcature = 0").visible, 1.0);
	EXPECT_GT (fault ("Piles(ligne(travees), horsPile, 0.46)", "Piles(ligne(travees), horsPile, 0.5)").visible, 0.1);
}

// Les demi-piles et les faisceaux des deux bouts restent dans la facade et dans le mur est.
TEST (TEST_cgarchi_gothic_church, no_support_sticks_out_of_the_walls)
{
	for (const sg::GrammarParameters &params : {sg::GrammarParameters {}, kSlender, sg::GrammarParameters {{"travees", "3"}, {"largeur", "14.7"}, {"segments", "16"}}})
		EXPECT_LT (Protrusion (ModelOf (params)), -0.02);
	// Les larmiers de l'abside commencent dans le mur est des bas-cotes, hors de la derniere grande arcade.
	const Model m = ModelOf ();
	for (std::size_t i = Ranks {7}.Courses () + 14; i < Ranks {7}.Courses () + 19; ++i)
		EXPECT_GT (Lowest (m.pieces.at (i), 0, [] (const V3 &) { return true; }), 7 * 0.5 * 12.0) << i;
	EXPECT_GT (Protrusion (gc::ModelOf (Altered ("Piles(ligne(0), 0.1, horsPile)", "Piles(ligne(0), 1.1, horsPile)"), {{"travees", "3"}})), 0.05);
	EXPECT_GT (Protrusion (gc::ModelOf (Altered ("Piles(ligne(travees), horsPile, 0.46)", "Piles(ligne(travees), horsPile, horsPile)"), {{"travees", "3"}})), 0.5);
}

// Ni fente close derriere les colonnettes, ni sous les tailloirs : union au centimetre autour d'un support de chaque sorte.
TEST (TEST_cgarchi_gothic_church, no_slit_is_closed_behind_the_shafts)
{
	const auto voids = [] (const Model &m) {
		const double W = m.values.at ("largeur"), t = m.values.at ("travee") * W, A = m.values.at ("basCote") * W, x1 = 3.0 * t;
		const double tangent = std::sqrt (2.0) - 1.0, centre = x1 + W / 2.0 * tangent, inner = W / 2.0 - 0.5;
		std::vector<double> found;
		// Faisceau et pile d'une ligne courante, des deux bouts, faisceau du bas-cote, arete de l'abside.
		for (const std::array<double, 4> &w : {std::array<double, 4> {t - 0.8, t + 0.8, W / 2.0 - 1.4, W / 2.0 + 1.1}, {-0.3, 1.2, W / 2.0 - 1.4, W / 2.0 + 1.1},
		                                       {x1 - 1.2, x1 + 0.7, W / 2.0 - 1.4, W / 2.0 + 1.1}, {t - 0.8, t + 0.8, W / 2.0 + A - 1.2, W / 2.0 + A + 0.1},
		                                       {centre + inner * tangent - 0.6, centre + inner * tangent + 0.3, inner - 0.7, inner + 0.2}})
		{
			const gc::Union u = gc::UnionOf (m.facets, 0.01, w);
			EXPECT_EQ (u.negative, 0u);
			found.push_back (u.voids.empty () ? 0.0 : u.voids.front ());
		}
		return found;
	};
	for (const sg::GrammarParameters &params : {sg::GrammarParameters {}, kSlender, sg::GrammarParameters {{"largeur", "9.4"}}})
		for (const double v : voids (ModelOf (With (params, {{"travees", "3"}}))))
			EXPECT_LE (v, 1e-3);
	// Un dosseret d'abside arrete a 3 cm devant l'arete laisse derriere lui une fente close sur toute sa hauteur.
	const std::string back = "h [-rAngleInt - 0.05, -rAngleInt - 0.05,";
	EXPECT_GT (voids (gc::ModelOf (Altered (back, "h [-rAngleInt + 0.03, -rAngleInt + 0.03,"), {{"travees", "3"}})).back (), 0.01);
}

// Chapiteaux a la naissance des voutes qu'ils attendent ; les tailloirs debordent le pied du doubleau.
TEST (TEST_cgarchi_gothic_church, the_capitals_are_at_the_springings_of_the_vaults)
{
	const auto any = [] (const V3 &) { return true; };
	for (const Source &s : {Source {}, Slender ()})
	{
		const Model m = ModelOf (s.HW == 2.0 ? sg::GrammarParameters {} : kSlender);
		const Ranks at {7};
		const double S = s.Levels ().at ("naissance de la voute"), capital = s.chap * s.HW * s.W, half = s.W / 2.0, A = s.AW * s.W;
		const double nave = half - (1.0 - 0.89) / 2.0 * s.W - 0.4, aisle = half + A - (1.0 - 0.89) / 2.0 * A - 0.4;   // intrados des doubleaux a leur pied
		for (std::size_t line = 0; line <= 7; ++line)
		{
			const Piece &pier = m.pieces.at (at.Abacus (line, 1)), &high = m.pieces.at (at.High (line, 1) + 4);
			EXPECT_NEAR (Highest (pier, 2, any), capital, 1e-3) << line;
			EXPECT_NEAR (Highest (high, 2, any), S, 0.01) << line;
			EXPECT_LT (Lowest (high, 1, any), nave - 0.03) << line;
			// Le faisceau pose tout entier sur le tailloir de la pile.
			for (std::size_t shaft = 1; shaft <= 3; ++shaft)
				EXPECT_GT (Lowest (m.pieces.at (at.High (line, 1) + shaft), 1, any), Lowest (pier, 1, any)) << line;
			if (line == 7)
				continue;
			const Piece &low = m.pieces.at (at.Low (line, 1) + 4);
			EXPECT_NEAR (Highest (low, 2, any), capital, 1e-3) << line;
			EXPECT_LT (Lowest (low, 1, any), aisle - 0.03) << line;
		}
		for (std::size_t i = 0; i < 4; ++i)
			EXPECT_NEAR (Highest (m.pieces.at (at.Corner (i) + 2), 2, any), S, 0.01) << i;
	}
}

// Arcature du triforium : renfoncements de 0,45 m du nu du mur, devant un mur de 0,55 m, a chaque baie.
TEST (TEST_cgarchi_gothic_church, the_triforium_is_a_blind_arcade)
{
	for (const Source &s : {Source {}, Slender ()})
	{
		const Model m = ModelOf (s.HW == 2.0 ? sg::GrammarParameters {} : kSlender);
		const double t = s.tW * s.W, inner = s.W / 2.0 - 0.5, floor = s.trif * s.HW * s.W;
		const int bays = static_cast<int> ((t - 1.2) / 1.15);
		EXPECT_EQ (bays, s.HW == 2.0 ? 4 : 5);
		for (const double c : {-1.0, 1.0})
			for (int k = 0; k < 7; ++k)
				for (int j = 0; j < bays; ++j)
				{
					const double x = (k + 0.5) * t + (j - (bays - 1) / 2.0) * 1.15;
					const auto reaches = [&] (double u, double z, double depth) { return gc::Free (m.facets, {u, c * (inner - 0.6), z}, {u, c * (inner + depth), z}); };
					EXPECT_TRUE (reaches (x + 0.39, floor + 0.6, 0.44)) << k << " " << j;
					EXPECT_TRUE (reaches (x - 0.39, floor + 2.5, 0.44)) << k << " " << j;
					EXPECT_TRUE (reaches (x + 0.007, floor + 3.2, 0.44)) << k << " " << j;
					EXPECT_FALSE (reaches (x + 0.007, floor + 2.0, 0.46)) << k << " " << j;
					EXPECT_FALSE (reaches (x + 0.45, floor + 2.0, 0.0)) << k << " " << j;
				}
	}
}

// Chaque baie se traverse, au milieu et pres de ses bords, dans ses lancettes de rive quand elle a un remplage, et sa vue du dehors n'est pas masquee par une pile.
TEST (TEST_cgarchi_gothic_church, every_opening_is_free)
{
	for (const Source &s : {Source {}, Slender ()})
	{
		const Model m = ModelOf (s.HW == 2.0 ? sg::GrammarParameters {} : kSlender);
		const double W = s.W, H = s.HW * W, t = s.tW * W, A = s.AW * W, yExt = W / 2 + 0.5, yOut = W / 2 + A + 1.0, X = 7 * t;
		const double tangent = std::sqrt (2.0) - 1.0, centre = X + W / 2 * tangent;
		std::size_t openings = 0;
		// Baie : milieu du seuil a la hauteur z, demi-largeur, direction u le long du mur, n vers le dehors, epaisseur.
		const auto expectFree = [&] (const std::string &name, const V3 &at, double half, const V3 &u, const V3 &n, double thickness, double outside = 0.6, bool tracery = false) {
			++openings;
			const auto ray = [&] (double shift) {
				V3 a, b;
				for (std::size_t k = 0; k < 3; ++k)
				{
					a[k] = at[k] + u[k] * shift + n[k] * outside;
					b[k] = at[k] + u[k] * shift - n[k] * (thickness + 0.05);
				}
				return gc::Free (m.facets, a, b);
			};
			const double edge = tracery ? half - 0.125 : half;   // la demi-section du premier ordre borde la baie
			EXPECT_EQ (ray (0.0137), !tracery) << name;   // meneau du milieu
			EXPECT_TRUE (ray (edge - 0.03)) << name;
			EXPECT_TRUE (ray (0.03 - edge)) << name;
			EXPECT_FALSE (tracery && (ray (edge + 0.03) || ray (-edge - 0.03))) << name;
			EXPECT_FALSE (ray (half + 0.03)) << name;   // le plein commence au bord
			EXPECT_FALSE (ray (-half - 0.03)) << name;
		};
		const double high = std::min (0.89 * t - 0.4, t - 1.02) / 2, low = std::min (3.0, 0.5 * t) / 2, end = std::min (2.8, 0.5 * A) / 2;
		const double zCapital = s.Levels ().at ("naissance de la voute");
		const double zHigh = s.appui * H + 1.2 + 0.4, zLow = 0.15 * H + 0.5, opening = (t - 0.1 * W - 0.1) / 2;
		for (const double c : {-1.0, 1.0})
		{
			for (int k = 0; k < 7; ++k)
			{
				// Les faisceaux ne masquent pas les fenetres : la vue porte 1,2 m derriere le mur, a la hauteur de leur chapiteau.
				expectFree ("fenetre haute", {(k + 0.5) * t, c * yExt, zHigh}, high, {1, 0, 0}, {0, c, 0}, 2.2, 0.6, true);
				expectFree ("fenetre haute, chapiteau", {(k + 0.5) * t, c * yExt, zCapital - 0.05}, high, {1, 0, 0}, {0, c, 0}, 2.2, 0.6, true);
				// Dans l'epaisseur du mur ; devant lui, un bas-cote etroit laisse les ogives en masquer les bords
				// (the_springers_clear_the_arcade).
				expectFree ("grande arcade", {(k + 0.5) * t, c * yExt, s.chap * H + 0.02}, opening, {1, 0, 0}, {0, c, 0}, 1.0, 0.0);
				expectFree ("entre les piles", {(k + 0.5) * t, c * W / 2, 2.0}, t / 2 - 0.0775 * W, {1, 0, 0}, {0, c, 0}, 0.0);
				expectFree ("fenetre basse", {(k + 0.5) * t, c * yOut, zLow}, low, {1, 0, 0}, {0, c, 0}, 1.0, 0.6, true);
			}
			expectFree ("bas-cote, est", {X + 0.48, c * (W / 2 + A / 2), zLow}, end, {0, 1, 0}, {1, 0, 0}, 0.98, 0.6, true);
			expectFree ("bas-cote, ouest", {-1.0, c * (W / 2 + A / 2), zLow}, end, {0, 1, 0}, {-1, 0, 0}, 1.05, 0.6, true);
		}
		const double pan = 0.89 * W * tangent;
		for (int i = 0; i < 5; ++i)
		{
			const double angle = (-90.0 + 45.0 * i) * 3.14159265358979323846 / 180.0;
			const V3 n = {std::cos (angle), std::sin (angle), 0.0}, u = {-n[1], n[0], 0.0};
			// Les colonnettes d'arete ne masquent pas les fenetres ; leur tailloir, plus saillant, reste hors du nu de la baie.
			for (const auto &[z, depth] : {std::pair (zHigh, 1.6), std::pair (zCapital - 0.05, 1.05)})
				expectFree ("abside, haut", {centre + n[0] * yExt, n[1] * yExt, z}, std::min (pan - 0.4, 2 * (W / 2 * tangent - 0.44)) / 2, u, n, depth, 0.6, true);
			expectFree ("abside, bas", {centre + n[0] * yExt, n[1] * yExt, zLow}, std::min ({2 * low, 1.5 * (W / 2 - 0.5) * tangent, 2 * (W / 2 * tangent - 0.9)}) / 2, u, n, 1.0, 0.6, true);
		}
		expectFree ("portail", {-1.0, 0.0, 1.0}, 1.6, {0, 1, 0}, {-1, 0, 0}, 1.05);
		expectFree ("fenetre de facade", {-1.0, 0.0, 0.4 * H + 1.0}, 2.6 / 12 * W, {0, 1, 0}, {-1, 0, 0}, 1.05, 0.6, true);
		expectFree ("jour du comble", {-1.0, 0.0, s.arase * H + 3.0}, 0.5, {0, 1, 0}, {-1, 0, 0}, 1.05);
		EXPECT_EQ (openings, 2u * (35 + 2) + 15 + 3);
	}
}

// Petite eglise : le portail, de cote fixe, reste sous la fenetre de la facade, et les piles hautes hors des fenetres de bout.
TEST (TEST_cgarchi_gothic_church, a_small_church_keeps_its_west_openings_apart)
{
	const sg::GrammarParameters low = {{"largeur", "8.4"}, {"elancement", "2"}, {"chapiteau", "0.25"}, {"triforium", "0.472"}, {"appui", "0.68"},
	                                   {"travee", "0.42"}, {"basCote", "0.42"}, {"voutain", "0.1"}, {"arase", "1.12"}};
	const Model m = ModelOf (low);
	const double apex = 4.2 + 1.6 * std::sqrt (3.0);
	const auto across = [] (const Model &model, double y, double z, double end) { return gc::Free (model.facets, {-1.6, y, z}, {end, y, z}); };
	EXPECT_TRUE (across (m, 0.0137, apex - 0.05, 0.2));
	EXPECT_FALSE (across (m, 0.0137, apex + 0.05, 0.2));
	EXPECT_FALSE (across (m, 0.0137, apex + 0.55, 0.2));
	EXPECT_TRUE (across (m, 0.4, apex + 0.65, 0.2));   // a cote du meneau du milieu

	sg::GrammarParameters narrow = low;
	narrow["largeur"] = "8.8";
	narrow["elancement"] = "2.1";
	narrow["basCote"] = "0.37";
	const Model n = ModelOf (narrow);
	const double W = 8.8, zCapital = 0.25 * 2.1 * W;
	std::size_t open = 0;
	for (double s = 0.755; s < 0.37 * W - 0.4; s += 0.01)
		if (across (n, W / 2 + s, zCapital - 0.6, 0.6))   // sous le pied de la pile haute : le mur seul
		{
			++open;
			EXPECT_TRUE (across (n, W / 2 + s, zCapital, 0.6)) << s;
		}
	EXPECT_GT (open, 100u);
}

TEST (TEST_cgarchi_gothic_church, each_refusal_names_its_setting_and_has_an_admitted_neighbour)
{
	struct Case
	{
		sg::GrammarParameters refused;
		std::string           subject, motif;
		sg::GrammarParameters admitted;   // ce qui change
	};
	const std::vector<Case> cases = {
		{{{"triforium", "0.47"}}, "triforium", "voute du bas-cote plus haute que le sol du triforium", {{"triforium", "0.472"}}},
		{{{"largeur", "10.179"}, {"brisureArcades", "0.98"}}, "chapiteau", "grandes arcades plus hautes que le sol du triforium", {{"brisureArcades", "0.8"}}},
		// Une arcade un peu moins aigue passe, mais la voute surhaussee qui la couvre touche encore le triforium.
		{{{"largeur", "10.179"}, {"brisureArcades", "0.97"}}, "triforium", "voute du bas-cote plus haute que le sol du triforium", {{"brisureArcades", "0.8"}}},
		{{{"appui", "0.62"}}, "appui", "triforium trop bas pour son arcature", {{"appui", "0.622"}}},
		{{{"largeur", "14.26"}, {"appui", "0.603"}}, "appui", "toit du bas-cote trop plat", {{"appui", "0.605"}}},
		{{{"elancement", "2.889"}, {"triforium", "0.456"}}, "appui", "toit du bas-cote trop raide", {{"triforium", "0.458"}}},
		{{{"teteRampant", "0.65"}}, "teteRampant", "dessus de l'arc-boutant trop bas pour son arc", {{"teteRampant", "0.68"}}},
		{{{"basCote", "0.576"}, {"brisure", "0.822"}, {"triforium", "0.495"}, {"teteArc", "0.395"}}, "teteArc", "arc-boutant qui entre dans le toit du bas-cote",
		 {{"teteArc", "0.405"}}},
		{{{"culee", "0.682"}}, "contrefort", "contreforts trop courts pour les culees", {{"culee", "0.68"}}},
		{{{"largeur", "9.25"}, {"chapiteau", "0.268"}, {"triforium", "0.464"}, {"arase", "1.061"}}, "arase", "voute de la nef qui touche la charpente",
		 {{"arase", "1.07"}}},
		{{{"largeur", "8.6"}, {"elancement", "2.5"}, {"travee", "0.4"}, {"appui", "0.65"}}, "travee", "travee trop etroite pour son arcature",
		 {{"travee", "0.41"}}},
		{With (kLongpont, {{"arase", "1.03"}}), "arase", "corniche plus basse que le sommet des fenetres hautes", {{"arase", "1.035"}}},
		{{{"elancement", "1.9"}, {"travee", "0.59"}, {"basCote", "0.45"}, {"brisure", "1"}, {"chapiteau", "0.24"}, {"triforium", "0.51"}, {"appui", "0.68"},
		  {"arase", "1.12"}, {"glacis", "1.7"}}, "appui", "fenetres hautes sans hauteur sous la voute", {{"glacis", "1.2"}}},
		{With (kLongpont, {{"teteArc", "0.7"}, {"teteRampant", "1.05"}}), "teteRampant", "arc-boutant plus haut que la corniche", {{"teteRampant", "1"}}},
		{{{"batteries", "2"}, {"teteArcBas", "0"}, {"teteRampantBas", "0.1"}}, "teteRampantBas", "dessus de l'arc-boutant du bas trop bas pour son arc", {{"teteRampantBas", "0.3"}}},
		{{{"batteries", "2"}, {"brisure", "0.8"}, {"teteArcBas", "-0.2"}}, "teteArcBas", "arc-boutant du bas qui entre dans le toit du bas-cote", {{"teteArcBas", "0"}}},
		{{{"batteries", "2"}, {"teteRampantBas", "0.6"}}, "teteRampantBas", "arc-boutant du bas qui touche celui du haut", {{"teteRampantBas", "0.3"}}},
		{{{"facade", "pignon"}, {"bombement", "0"}, {"largeur", "14.1"}, {"brisure", "0.9"}, {"triforium", "0.47"}, {"appui", "0.63"}, {"arase", "1.07"}, {"basCote", "0.41"}, {"travee", "0.39"},
		  {"chapiteau", "0.25"}, {"teteArc", "0.6"}, {"teteRampant", "0.95"}, {"elancement", "1.53"}}, "elancement", "rose trop basse pour le porche", {{"elancement", "1.8"}}},
		{{{"lancettes", "3"}}, "lancettes", "nombre de lancettes autre que 1, 2 et 4", {{"lancettes", "2"}}},
	};
	const auto tree = sg::GothicChurchGrammar ();
	std::set<std::string> motifs;
	for (const Case &c : cases)
	{
		const std::optional<Refusal> refusal = RefusalOf (tree, c.refused);
		ASSERT_TRUE (refusal) << c.motif;
		EXPECT_EQ (refusal->category, sg::ErrorCategory::Contrainte) << refusal->motif;
		EXPECT_EQ (refusal->subject, c.subject);
		EXPECT_NE (refusal->motif.find (c.motif), std::string::npos) << refusal->motif;
		const std::optional<Refusal> neighbour = RefusalOf (tree, With (c.refused, c.admitted));
		EXPECT_FALSE (neighbour) << c.motif << " -> " << neighbour->motif;
		motifs.insert (c.motif);
	}
	// Aucune contrainte de la grammaire n'est sans jeu d'essai.
	const std::string text (sg::GothicChurchGrammarText ());
	std::size_t requires_ = 0;
	for (std::size_t at = text.find ("\nrequire "); at != std::string::npos; at = text.find ("\nrequire ", at + 1))
		++requires_;
	EXPECT_EQ (requires_, motifs.size ());
}

// Appui des fenetres hautes : 1,2 a 1,7 m entre le triforium et le vitrage, en pente des deux cotes, avec un larmier devant le mur.
TEST (TEST_cgarchi_gothic_church, the_clerestory_sills_slope_to_a_drip)
{
	const auto any = [] (const V3 &) { return true; };
	for (const sg::GrammarParameters &params : {sg::GrammarParameters {}, sg::GrammarParameters {{"glacis", "1.7"}}, kSoissons, kLongpont})
	{
		const Model m = ModelOf (params);
		const double W = m.values.at ("largeur"), H = W * m.values.at ("elancement"), t = W * m.values.at ("travee"), axis = W / 2.0, glacis = m.values.at ("glacis");
		const double sill = m.values.at ("appui") * H, tangent = std::sqrt (2.0) - 1.0, centre = 7.0 * t + axis * tangent;
		const Model bare = [&] { Model b = m; b.facets = gc::WithoutGlazing (m); return b; } ();
		for (std::size_t i = 0; i < 19; ++i)
		{
			const double angle = i < 7 ? -90.0 : i < 14 ? 90.0 : -90.0 + 45.0 * static_cast<double> (i - 14), a = angle * 3.14159265358979323846 / 180.0;
			const V3 n = {std::cos (a), std::sin (a), 0.0}, origin = {i < 14 ? (static_cast<double> (i % 7) + 0.5) * t : centre, 0.0, 0.0};
			const auto out = [&] (const V3 &v) { return (v[0] - origin[0]) * n[0] + v[1] * n[1]; };
			const Piece &p = m.pieces.at (Ranks {7}.Sill (i));
			EXPECT_NEAR (Highest (p, 2, any), sill + glacis, 1e-3) << i;   // le vitrage s'y pose
			const double height = Highest (p, 2, any) - sill;
			EXPECT_GE (height, 1.2 - 1e-3) << i;
			EXPECT_LE (height, 1.7 + 1e-3) << i;
			double ridge = 0.0, drip = 0.0, inner = 1e9, dripTop = 0.0, innerTop = 0.0;
			for (const V3 &v : p.v)
			{
				drip = std::max (drip, out (v));
				inner = std::min (inner, out (v));
				if (v[2] > sill + glacis - 1e-3)
					ridge = std::max (ridge, std::fabs (out (v) - axis));
			}
			for (const V3 &v : p.v)
				if (out (v) > drip - 1e-3)
					dripTop = std::max (dripTop, v[2]);
			for (const V3 &v : p.v)
				if (out (v) < inner + 1e-3)
					innerTop = std::max (innerTop, v[2]);
			EXPECT_NEAR (ridge, 0.05, 1e-3) << i;                       // arete sous le verre, au milieu du mur
			EXPECT_NEAR (drip, axis + 0.5 + 0.12, 1e-3) << i;           // larmier devant le nu du mur
			EXPECT_GT (inner, axis - 0.5) << i;                         // rien ne sort du mur vers la nef
			EXPECT_LT (dripTop, sill + 0.3) << i;
			// Pentes des deux cotes, de l'arete a leur pied : plus de 50 degres.
			EXPECT_GT ((sill + height - dripTop) / (drip - axis - ridge), 1.2) << i;
			EXPECT_GT ((sill + height - innerTop) / (axis - ridge - inner), 1.2) << i;
			// L'appui ferme la baie sous le vitrage.
			const auto ray = [&] (double z) {
				const double shift = 0.3;
				const V3 u = {-n[1], n[0], 0.0};
				const auto at = [&] (double d) { return V3 {origin[0] + n[0] * d + u[0] * shift, n[1] * d + u[1] * shift, z}; };
				return gc::Free (bare.facets, at (axis + 0.7), at (axis - 0.55));
			};
			EXPECT_TRUE (ray (sill + glacis + 0.05)) << i;
			EXPECT_FALSE (ray (sill + glacis - 0.05)) << i;
			EXPECT_FALSE (ray (sill + 0.25)) << i;
		}
	}
}

// Chapiteau d'une pile, tailloir compris : 0,95 a 1,25 diametre du fut ; tailloir : 0,2 a 0,3 de cette hauteur.
TEST (TEST_cgarchi_gothic_church, the_pier_capitals_follow_their_shafts)
{
	const auto any = [] (const V3 &) { return true; };
	const auto expect = [&] (const Model &m, bool good) {
		const Ranks at {3};
		for (std::size_t line = 1; line <= 2; ++line)
		{
			const Piece &core = m.pieces.at (at.Compound (line, 1) + 1), &abacus = m.pieces.at (at.Abacus (line, 1));
			const double top = Highest (abacus, 2, any), foot = Lowest (core, 2, any), middle = (top + foot) / 2.0;
			// Le fut finit au premier rang de sommets de la moitie haute : sa section y est encore celle du fut.
			const double bell = Lowest (core, 2, [&] (const V3 &v) { return v[2] > middle; });
			const double x = static_cast<double> (line) * m.values.at ("travee") * m.values.at ("largeur"), y = m.values.at ("largeur") / 2.0;
			double shaft = 0.0;
			for (const V3 &v : core.v)
				if (std::fabs (v[2] - bell) < 1e-3)
					shaft = std::max (shaft, std::hypot (v[0] - x, v[1] - y));
			const double capital = (top - bell) / (2.0 * shaft), slab = (top - Lowest (abacus, 2, any)) / (top - bell);
			EXPECT_EQ (capital >= 0.95 && capital <= 1.25, good) << capital;
			if (good)
			{
				EXPECT_GE (slab, 0.2);
				EXPECT_LE (slab, 0.3);
			}
		}
	};
	for (const char *width : {"8.4", "12", "14.7"})
		expect (ModelOf ({{"travees", "3"}, {"largeur", width}, {"chapiteau", "0.25"}, {"triforium", "0.472"}, {"appui", "0.68"}}), true);
	expect (gc::ModelOf (Altered ("let hChapiteauPile = 1.1 * 2 * noyau", "let hChapiteauPile = 1.5 * 2 * noyau"), {{"travees", "3"}}), false);
}

// Corniche de la nef et de l'abside : une frise en gorge, puis un larmier plus saillant ; la frise cede la place aux fenetres hautes.
TEST (TEST_cgarchi_gothic_church, the_cornice_has_two_courses)
{
	for (const auto &[params, full] : {std::pair (sg::GrammarParameters {}, true), {kSoissons, true}, {kLongpont, false}})
	{
		const Model m = ModelOf (params);
		const double W = m.values.at ("largeur"), face = W / 2.0 + 0.5, t = W * m.values.at ("travee"), centre = 7.0 * t + W / 2.0 * (std::sqrt (2.0) - 1.0);
		for (std::size_t side = 0; side < 5; ++side)   // sud, nord, trois pans
		{
			const double angle = (side == 0 ? -90.0 : side == 1 ? 90.0 : -45.0 + 45.0 * static_cast<double> (side - 2)) * 3.14159265358979323846 / 180.0;
			const double cx = side < 2 ? 0.0 : centre;
			std::array<double, 3> out {}, low {}, high {};
			double back = 1e9, backLow = 0.0;   // dos de la deuxieme assise
			for (std::size_t course = 0; course < 3; ++course)
			{
				const Piece &p = m.pieces.at (Ranks {7}.Cornice (side, course));
				for (const V3 &v : p.v)
					out[course] = std::max (out[course], (v[0] - cx) * std::cos (angle) + v[1] * std::sin (angle) - face);
				const auto front = [&] (const V3 &v) { return (v[0] - cx) * std::cos (angle) + v[1] * std::sin (angle) - face > out[course] - 1e-3; };
				if (course == 1)
				{
					const auto depth = [&] (const V3 &v) { return (v[0] - cx) * std::cos (angle) + v[1] * std::sin (angle) - face; };
					for (const V3 &v : p.v)
						back = std::min (back, depth (v));
					backLow = Lowest (p, 2, [&] (const V3 &v) { return depth (v) < back + 1e-3; });
				}
				low[course] = Lowest (p, 2, front);
				high[course] = Highest (p, 2, front);
			}
			EXPECT_NEAR (out[0], 0.07, 1e-3) << side;
			EXPECT_NEAR (out[1], 0.20, 1e-3) << side;
			EXPECT_NEAR (out[2], 0.33, 1e-3) << side;
			EXPECT_GT (high[1], low[2]) << side;                      // les assises se touchent
			// Dessous de la deuxieme assise, a l'aplomb du parement de la premiere : celle-ci y commence et monte dans elle.
			const double joint = low[1] - (low[1] - backLow) * (out[1] - out[0]) / (out[1] - back);
			EXPECT_NEAR (low[0], joint, 0.01) << side;
			EXPECT_GT (high[0], joint + 0.05) << side;
			EXPECT_NEAR (high[2] - low[2], 0.22, 1e-3) << side;       // listel vertical du larmier
			const double frieze = (low[2] - low[0]) / (1.0 - 0.205 / 0.44);   // du bas de la gorge au larmier
			if (full)
				EXPECT_NEAR (frieze, 0.44, 0.02) << side;
			else
			{
				EXPECT_LT (frieze, 0.3) << side;
				EXPECT_GT (frieze, 0.2) << side;
			}
		}
	}
}

// Rien de la corniche ne descend dans les fenetres hautes : sous leur clef, la baie est libre depuis le dehors jusqu'a 11,5 cm du nu.
TEST (TEST_cgarchi_gothic_church, the_cornice_stays_above_the_clerestory)
{
	for (const sg::GrammarParameters &params : {sg::GrammarParameters {}, kSoissons, kLongpont, sg::GrammarParameters {{"arase", "1.05"}}, sg::GrammarParameters {{"arase", "1.048"}},
	                                            With (kLongpont, {{"arase", "1.0341"}})})
	{
		const Model m = ModelOf (With (params, {{"travees", "3"}}));
		const Ranks at {3};
		const double W = m.values.at ("largeur"), t = W * m.values.at ("travee"), face = W / 2.0 + 0.5, tangent = std::sqrt (2.0) - 1.0, centre = 3.0 * t + W / 2.0 * tangent;
		for (std::size_t i = 0; i < 9; ++i)   // trois travees de chaque cote, trois pans
		{
			const bool nave = i < 6;
			const double angle = (nave ? (i < 3 ? -90.0 : 90.0) : -45.0 + 45.0 * static_cast<double> (i - 6)) * 3.14159265358979323846 / 180.0;
			const V3 n = {std::cos (angle), std::sin (angle), 0.0}, u = {-n[1], n[0], 0.0};
			const double x = nave ? (static_cast<double> (i % 3) + 0.5) * t : centre;
			// Clef de la baie, sur le mur : plus haut sommet au droit de l'axe, sous la corniche.
			const Piece &wall = m.pieces.at (nave ? at.Nave (i / 3) : at.Apse (i - 6));
			double key = 0.0;
			for (const V3 &v : wall.v)
				if (std::fabs ((v[0] - x) * u[0] + v[1] * u[1]) < 1e-3 && (v[0] - x) * n[0] + v[1] * n[1] > face - 1e-3)
					key = std::max (key, v[2]);
			// Chaque assise entre dans le mur : aucun joint ouvert a son dos.
			for (std::size_t course = 0; nave ? i % 3 == 0 && course < 3 : course < 3; ++course)
			{
				double back = 1e9;
				for (const V3 &v : m.pieces.at (at.Cornice (nave ? i / 3 : i - 4, course)).v)
					back = std::min (back, (v[0] - (nave ? 0.0 : centre)) * n[0] + v[1] * n[1] - face);
				EXPECT_LT (back, -0.002) << i << " " << course;
			}
			ASSERT_GT (key, m.values.at ("appui") * m.values.at ("elancement") * W + 3.0) << i;
			for (const double depth : {0.01, 0.05, 0.09, 0.115})
			{
				const auto point = [&] (double d) { return V3 {x + n[0] * d + u[0] * 0.0007, n[1] * d + u[1] * 0.0007, key - 0.004}; };
				EXPECT_TRUE (gc::Free (m.facets, point (face + 0.6), point (face - depth))) << W << " " << m.values.at ("arase") << " " << i << " " << depth;
			}
		}
		EXPECT_LT (gc::OverlapsOf (m).visible, 1e-4) << W;
		const gc::Union u = gc::UnionOf (m.facets, 0.05);
		EXPECT_EQ (u.solids, 1u) << W;
		EXPECT_EQ (u.negative, 0u) << W;
	}
}

// L'arc-boutant le plus haut du domaine bute encore dans la pile haute, sans la depasser.
TEST (TEST_cgarchi_gothic_church, the_high_piers_rise_above_the_flyers)
{
	const sg::GrammarParameters steep = {{"largeur", "8.497"}, {"elancement", "2.761"}, {"travee", "0.559"}, {"basCote", "0.442"}, {"brisure", "0.885"}, {"brisureArcades", "0.872"},
	                                     {"chapiteau", "0.311"}, {"triforium", "0.481"}, {"appui", "0.663"}, {"glacis", "1.571"}, {"arase", "1.032"}, {"murBasCote", "1.207"},
	                                     {"contrefort", "2.696"}, {"teteArc", "0.479"}, {"teteRampant", "1.0"}, {"rampant", "0.692"}, {"culee", "0.707"}, {"comble", "1.19"}, {"bombement", "0.045"}};
	for (const sg::GrammarParameters &params : {sg::GrammarParameters {}, kSoissons, kLongpont, steep, With (kLongpont, {{"teteArc", "0.7"}, {"teteRampant", "1"}})})
	{
		const Model m = ModelOf (With (params, {{"travees", "3"}}));
		const double front = m.values.at ("largeur") / 2.0 + 0.9;
		const auto outside = [&] (const V3 &v) { return std::fabs (std::fabs (v[1]) - front) < 1e-3; };
		for (std::size_t line = 0; line <= 3; ++line)
			for (std::size_t side = 0; side < 2; ++side)
			{
				const Piece &flyer = m.pieces.at (Ranks {3}.Flyer (line, side)), &pier = m.pieces.at (Ranks {3}.Flyer (line, side) + 1);
				// Nu du dehors de la pile ; l'arc-boutant y entre de 0,10 m en montant encore.
				double head = 0.0;
				for (const V3 &v : flyer.v)
					head = std::max (head, v[2]);
				const double top = Highest (pier, 2, outside), crest = Highest (pier, 2, [] (const V3 &) { return true; });
				EXPECT_GT (top, head - 0.1 * m.values.at ("rampant") + 0.03) << line << " " << side;
				EXPECT_GT (top + (crest - top) * 0.1 / 0.48, head) << line << " " << side;
			}
		EXPECT_LT (gc::OverlapsOf (m).visible, 1e-4);
	}
}

// Facade : le pignon et les rampants des bas-cotes depassent les couvertures, sous une tablette qui recouvre mur et toit.
TEST (TEST_cgarchi_gothic_church, the_west_gable_rises_above_the_roofs)
{
	// Niveau du dessus de l'edifice, a la verticale du point (x, y).
	const auto top = [] (const Model &m, double x, double y) {
		double low = 0.0, high = 80.0;
		for (int i = 0; i < 40; ++i)
		{
			const double z = (low + high) / 2.0;
			(gc::Free (m.facets, {x, y, 80.0}, {x, y, z}) ? high : low) = z;
		}
		return high;
	};
	for (const sg::GrammarParameters &params : {sg::GrammarParameters {}, kSlender, kSoissons, sg::GrammarParameters {{"comble", "2.15"}}, sg::GrammarParameters {{"comble", "1.19"}}})
	{
		const Model m = ModelOf (With (params, {{"travees", "3"}}));
		const double W = m.values.at ("largeur"), yExt = W / 2.0 + 0.5, out = W / 2.0 + W * m.values.at ("basCote") + 1.0;
		for (const double c : {-1.0, 1.0})
			for (const double y : {0.013, 0.31 * W, yExt + 0.2, yExt + 0.9, W / 2.0 + 0.3 * W, out - 0.2})
			{
				// Devant et derriere la premiere culee, qui couvre la facade entre x = -0,6 et 0,6.
				const double roof = top (m, 1.3, c * y), stone = top (m, -0.93, c * y);
				EXPECT_GT (stone, roof + 0.1) << y;
				EXPECT_LT (stone, roof + 0.5) << y;
				if (y < yExt)
					EXPECT_NEAR (top (m, 0.05, c * y), stone, 1e-3) << y;   // la tablette couvre le joint du mur et du toit
			}
		// Tablettes : en saillie sur le nu de la facade, et pierre d'arret a lit horizontal.
		for (std::size_t i = 0; i < 3; ++i)
		{
			const Piece &p = m.pieces.at (Ranks {3}.Coping (i));
			const auto any = [] (const V3 &) { return true; };
			EXPECT_LT (Lowest (p, 0, any), Lowest (m.pieces.at (Ranks {3}.Front ()), 0, any) - 0.05) << i;
			const double foot = Lowest (p, 2, any);
			std::size_t level = 0;
			for (const V3 &v : p.v)
				level += v[2] < foot + 1e-6 ? 1 : 0;
			EXPECT_EQ (level, i == 0 ? 8u : 4u) << i;
			// Elle descend de 0,15 m au moins sous le bas de la tablette : sa face du dehors est plus haute que la coupe d'aplomb de celle-ci.
			double outer = 0.0, top = 0.0;
			for (const V3 &v : p.v)
				outer = std::max (outer, std::fabs (v[1]));
			for (const V3 &v : p.v)
				if (std::fabs (v[1]) > outer - 1e-3)
					top = std::max (top, v[2]);
			const double H = W * m.values.at ("elancement"), rise = (m.values.at ("appui") - m.values.at ("triforium")) * H - 0.3;
			const double slope = i == 0 ? m.values.at ("comble") : rise / (out - yExt);
			EXPECT_GT (top - foot, 0.22 * std::hypot (1.0, slope) + 0.15) << i;
		}
	}
}

// Les deux edifices des sources, l'un a arc-boutant haut, l'autre a arc-boutant bas.
TEST (TEST_cgarchi_gothic_church, the_source_churches_are_sound)
{
	for (const sg::GrammarParameters &params : {kSoissons, kLongpont})
	{
		const Model m = ModelOf (With (params, {{"travees", "3"}, {"vitrages", "oui"}}));
		for (const Piece &p : m.pieces)
			EXPECT_EQ (gc::Defect (p), "") << p.terminal;
		EXPECT_LT (Protrusion (m), -0.005);
		EXPECT_EQ (gc::WindowFault (m, 0.1), "");
		EXPECT_EQ (gc::RibGaps (m, 0.1).open, 0u);
		EXPECT_EQ (gc::LooseEnds (m).open, 0u);
		EXPECT_EQ (gc::RiveGaps (m, 0.1).open, 0u);
		EXPECT_EQ (gc::Folded (m, 0.03), "");
		const gc::Overlaps planes = gc::OverlapsOf (m);
		EXPECT_LT (planes.visible, 1e-4) << planes.terminals << " en " << planes.where[0] << " " << planes.where[1] << " " << planes.where[2];
		const gc::CarpentryFaults carpentry = gc::CarpentryOf (m, 0.1);
		EXPECT_TRUE (carpentry.None ()) << carpentry.Text ();
		const gc::Union u = gc::UnionOf (ModelOf (With (params, {{"travees", "3"}})).facets, 0.05);
		EXPECT_EQ (u.solids, 1u);
		EXPECT_EQ (u.negative, 0u);
		EXPECT_TRUE (u.voids.empty () || u.voids.front () <= 1e-3) << u.voids.front ();
	}
}

// Tirage dans tout le domaine des reglages : un edifice clos, ou un refus de contrainte motive.
TEST (TEST_cgarchi_gothic_church, a_random_setting_builds_or_says_why_not)
{
	struct Range
	{
		const char *name;
		double      low, high, admittedLow, admittedHigh;   // la seconde plage laisse passer la plupart des tirages
	};
	const std::vector<Range> ranges = {
		{"largeur", 8.4, 14.7, 9.4, 14.7},      {"elancement", 1.5, 2.9, 1.95, 2.5}, {"travee", 0.39, 0.59, 0.42, 0.55},     {"basCote", 0.37, 0.59, 0.42, 0.55},
		{"brisure", 0.667, 1.0, 0.667, 0.9},    {"chapiteau", 0.24, 0.33, 0.25, 0.28}, {"triforium", 0.42, 0.57, 0.47, 0.5},  {"appui", 0.59, 0.68, 0.65, 0.68},
		{"arase", 1.03, 1.12, 1.08, 1.12},      {"murBasCote", 1.0, 1.3, 1.0, 1.3},   {"contrefort", 1.4, 3.0, 1.6, 3.0},     {"teteArc", 0.25, 0.8, 0.4, 0.55},
		{"brisureArcades", 0.667, 1.0, 0.667, 0.8}, {"glacis", 1.2, 1.7, 1.2, 1.7}, {"bombement", 0.0, 0.5, 0.0, 0.5},
		{"teteRampant", 0.5, 1.05, 0.8, 0.9},   {"rampant", 0.5, 0.71, 0.5, 0.71},    {"culee", 0.45, 0.95, 0.45, 0.6},       {"comble", 1.19, 2.15, 1.19, 2.15},
		{"voutain", 0.1, 0.2, 0.1, 0.2}};
	std::mt19937 engine (20261230u);
	const auto draw = [&engine] (double low, double high) { return low + (high - low) * (static_cast<double> (engine ()) / 4294967296.0); };
	const auto tree = sg::GothicChurchGrammar ();
	std::map<std::string, std::size_t> refused;
	std::size_t built = 0;
	for (int i = 0; i < 400; ++i)
	{
		sg::GrammarParameters params = {{"segments", "16"}};
		params["travees"] = std::to_string (3 + i % 7);
		std::string text;
		for (const Range &r : ranges)
		{
			const double value = i % 2 == 0 ? draw (r.low, r.high) : draw (r.admittedLow, r.admittedHigh);
			params[r.name] = std::to_string (value);
			text += std::string (" ") + r.name + "=" + params[r.name];
		}
		params["lancettes"] = std::to_string (i / 2 % 3 * 2);
		params["vitrages"] = i / 6 % 2 == 0 ? "non" : "oui";
		params["charpente"] = i % 5 == 0 ? "non" : "oui";
		text += " lancettes=" + params["lancettes"] + " vitrages=" + params["vitrages"] + " charpente=" + params["charpente"];
		try
		{
			const Model m = gc::ModelOf (tree, params);
			++built;
			for (const Piece &p : m.pieces)
				ASSERT_EQ (gc::Defect (p), "") << p.terminal << text;
			ASSERT_LT (Protrusion (m), -0.005) << text;
			if (built % 8 == 0)
			{
				ASSERT_EQ (gc::WindowFault (m, 0.25), "") << text;
				ASSERT_EQ (gc::RibGaps (m, 0.1).open, 0u) << text;
				ASSERT_EQ (gc::LooseEnds (m).open, 0u) << text;
				ASSERT_EQ (gc::RiveGaps (m, 0.1).open, 0u) << text;
				ASSERT_EQ (gc::Folded (m, 0.03), "") << text;
			}
			if (built % 16 == 0 && params["charpente"] == "oui")
			{
				const gc::CarpentryFaults carpentry = gc::CarpentryOf (m, 0.1);
				ASSERT_TRUE (carpentry.None () && carpentry.clearance > 0.1) << carpentry.Text () << text;
			}
		}
		catch (const sg::GrammarError &e)
		{
			ASSERT_EQ (e.Category (), sg::ErrorCategory::Contrainte) << e.what () << text;
			++refused[e.Subject ()];
		}
	}
	EXPECT_GT (built, 200u);
	EXPECT_GE (refused.size (), 4u);
}

TEST (TEST_cgarchi_gothic_church, each_piece_has_its_matter)
{
	const Model m = ModelOf ();
	std::map<std::string, std::set<Matter>> found;
	for (const Facet &f : m.facets)
		found[f.terminal].insert (f.matter);
	EXPECT_EQ (found["gothique.dalle"], (std::set<Matter> {Matter::Paving, Matter::Rubble, Matter::CutStone}));
	EXPECT_EQ (found["gothique.rouleau"], std::set<Matter> {Matter::CutStone});
	EXPECT_EQ (found["gothique.arcboutant"], std::set<Matter> {Matter::CutStone});
	EXPECT_EQ (found["roman.prisme"], (std::set<Matter> {Matter::Slate, Matter::CutStone}));   // appentis et filets
	EXPECT_EQ (found["gothique.pile"], std::set<Matter> {Matter::CutStone});
	EXPECT_EQ (found["gothique.faisceau"], std::set<Matter> {Matter::CutStone});
	EXPECT_EQ (found["gothique.croupe"], std::set<Matter> {Matter::Slate});
	EXPECT_EQ (found["gothique.voute"], (std::set<Matter> {Matter::CutStone, Matter::Plaster, Matter::Rubble}));   // nervures, intrados, dos
	EXPECT_EQ (found["gothique.voute_abside"], (std::set<Matter> {Matter::CutStone, Matter::Plaster, Matter::Rubble}));
	EXPECT_EQ (found["gothique.remplage"], std::set<Matter> {Matter::CutStone});
	EXPECT_EQ (found.count ("gothique.vitrage"), 0u);
	EXPECT_EQ (found["roman.bois"], std::set<Matter> {Matter::Timber});
	EXPECT_EQ (found["gothique.bois"], std::set<Matter> {Matter::Timber});
	std::set<Matter> glazing;
	for (const Facet &f : ModelOf ({{"travees", "3"}, {"vitrages", "oui"}}).facets)
		if (f.terminal == "gothique.vitrage")
			glazing.insert (f.matter);
	EXPECT_EQ (glazing, (std::set<Matter> {Matter::Glass, Matter::Iron}));
	for (const Facet &f : m.facets)
		if (f.matter == Matter::Plaster)
			ASSERT_LT (f.n[2], 0.2);   // l'enduit est du cote du vaisseau
	// Bords des baies de pierre taillee, parements de moellon.
	const Ranks at {7};
	std::size_t first = 0;
	for (std::size_t i = 0; i < at.Nave (1); ++i)
		first += m.pieces[i].f.size ();
	for (std::size_t f = first; f < first + m.pieces[at.Nave (1)].f.size (); ++f)
	{
		const Facet &facet = m.facets[f];
		const double x = (facet.p[0][0] + facet.p[1][0] + facet.p[2][0]) / 3.0, z = (facet.p[0][2] + facet.p[1][2] + facet.p[2][2]) / 3.0;
		if (std::fabs (facet.n[1]) > 0.99)
			EXPECT_EQ (facet.matter, Matter::Rubble);
		else if (x < 42.0 && z > 15.0 && z < 26.0 && x > 0.1)
			EXPECT_EQ (facet.matter, Matter::CutStone) << x << " " << z;
	}
	const cgarchi::RomanesqueDerivation plain = cgarchi::DeriveRomanesque (sg::GothicChurchGrammar (), {{"materiaux", "non"}});
	EXPECT_EQ (plain.mesh->GetNMaterials (), 0u);
	EXPECT_EQ (cgarchi::DeriveRomanesque (sg::GothicChurchGrammar (), {}).mesh->GetNMaterials (), 6u);
	EXPECT_EQ (cgarchi::DeriveRomanesque (sg::GothicChurchGrammar (), {{"vitrages", "oui"}}).mesh->GetNMaterials (), 8u);
}

// Aucune face n'a son image en miroir, ni etiree.
TEST (TEST_cgarchi_gothic_church, the_images_are_neither_stretched_nor_mirrored)
{
	const sg::Instance instance = sg::Instantiate (sg::GothicChurchGrammar (), {{"travees", "3"}, {"vitrages", "oui"}});
	sg::MeshSink sink;
	sg::Derive (instance, sink);
	std::size_t faces = 0;
	for (const sg::MeshPart &part : sink.Parts ())
	{
		const auto &piece = std::any_cast<const sg::RomanPiece &> (part.tag);
		ASSERT_EQ (piece.uv.ofFace.size (), part.faceCount) << part.terminal;
		for (unsigned f = 0; f < part.faceCount; ++f, ++faces)
		{
			std::array<cgarchi::romanesque::Point3, 3> p;
			for (std::size_t k = 0; k < 3; ++k)
				for (std::size_t c = 0; c < 3; ++c)
					p[k][c] = sink.Vertices ()[3 * static_cast<std::size_t> (sink.Faces ()[3 * static_cast<std::size_t> (part.firstFace + f) + k]) + c];
			const std::array<cgarchi::romanesque::Point2, 3> q = cgarchi::romanesque::DevelopUv (piece.uv.surfaces.at (piece.uv.ofFace[f]), p);
			for (std::size_t k = 0; k < 3; ++k)
				ASSERT_NEAR (std::hypot (q[(k + 1) % 3][0] - q[k][0], q[(k + 1) % 3][1] - q[k][1]), gc::Length (gc::Sub (p[(k + 1) % 3], p[k])), 1e-3) << part.terminal;
			ASSERT_LT ((q[1][0] - q[0][0]) * (q[2][1] - q[0][1]) - (q[1][1] - q[0][1]) * (q[2][0] - q[0][0]), 0.0) << part.terminal;
		}
	}
	EXPECT_GT (faces, 3000u);
}

TEST (TEST_cgarchi_gothic_church, the_print_reliefs_are_refused_and_the_3mf_has_one_object_by_matter)
{
	const auto refusal = [] (bool tiles, bool stones) -> std::string {
		cgarchi::PrintOptions print;
		print.relief = tiles;
		print.stones = stones;
		try
		{
			cgarchi::DeriveRomanesque (sg::GothicChurchGrammar (), {{"travees", "3"}}, &print);
		}
		catch (const std::invalid_argument &e)
		{
			return e.what ();
		}
		return "";
	};
	EXPECT_NE (refusal (true, false).find ("aucun toit de tuiles"), std::string::npos);
	EXPECT_NE (refusal (false, true).find ("non pose sur les murs gothiques"), std::string::npos);
	EXPECT_NE (refusal (true, true).find ("non pose sur les murs gothiques"), std::string::npos);
	EXPECT_EQ (refusal (false, false), "");
	const cgarchi::RomanesqueDerivation d = cgarchi::DeriveRomanesque (sg::GothicChurchGrammar (), {});
	const cgarchi::ThreeMfFile file = cgarchi::BuildThreeMf (*d.mesh, d.parts, "eglise");
	std::vector<std::string> names;
	std::size_t pieces = 0;
	for (const cgarchi::PrintMatter &m : file.matters)
	{
		names.push_back (m.name);
		pieces += m.pieces;
	}
	EXPECT_EQ (names, (std::vector<std::string> {"dallage", "moellon", "enduit", "bois", "pierre_taillee", "ardoise"}));
	EXPECT_EQ (pieces, d.pieces);
	EXPECT_EQ (file.matters.back ().label, "Ardoise");
}

TEST (TEST_cgarchi_gothic_library, a_terminal_refuses_what_it_cannot_build)
{
	const std::string dalle = "position = 0 m\nepaisseur = 1 m\ncontour = polygone u [0, 9, 9, 0] h [0, 0, 8, 8] m\nsegments = 32 1\n";
	const std::string rouleau = "position = 0 m\nepaisseur = 1 m\naxe = 0 m\npied = 0 m\nnaissance = 3 m\nouverture = 4 m\nrayon = 4 m\nlargeur = 0.3 m\nsegments = 32 1\n";
	const std::string arc = "axe = 0 m\nepaisseur = 1 m\norigine = 0 m\ntete = 0.9 m\nculee = 5.6 m\ncentre = -0.04 m\nnaissance = 15.2 m\nrayon = 5.64 m\npente = 0.625 ratio\nprise = 0.1 m\nsegments = 32 1\n";
	const std::string rond = "position = 0 m\naxe = 0 m\nhauteur = 9 m\nrayon = 4 m\nsegments = 32 1\n";
	const std::string biais = "axe = 0 m\nepaisseur = 1 m\norigine = 0 m\nsens = 1 1\ntete = 0.9 m\nculee = 5.3 m\ncentre = 0.9 m\nnaissance = 15.2 m\nrayon = 4.9 m\nrampant = 22 m\n"
	                          "pente = 0.625 ratio\nprise = 0.1 m\nsegments = 32 1\n";   // naissance : niveau du centre
	const std::string toit = "centre = 9 m\ndemiLargeur = 6 m\negout = 20 m\npente = 1.6 ratio\nepaisseur = 0.25 m\n";
	const std::string pile = "x = 0 m\ny = 0 m\nnoyau = 0.6 m\ndemiPile = 0.93 m\nouest = 9 m\nsol = -0.1 m\nsocle = 0.65 m\nglacis = 0.8 m\nplinthe = 1 m\n"
	                         "debordSocle = 0.19 m\ndebordPlinthe = 0.14 m\nbase = 1.15 m\nempattement = 0.12 m\ntailloir = 6.6 m\nnaissance = 7 m\nbiseau = 0.08 m\n";
	const std::string faisceau = "x = 0 m\ny = 0 m\nazimut = 90 deg\ndosseret = polygone u [-0.3, 0.3, 0.3, -0.3] h [0, 0, 0.2, 0.2] m\ncolonnettes = polygone u [-0.2, 0.2] h [0.25, 0.25] m\n"
	                             "empattement = 0.04 m\nevasement = 0.03 m\ndemiTable = 0.4 m\nfond = 0 m\navant = 0.5 m\nbiseau = 0.08 m\nbase = 0.6 m\ncorbeille = 6.5 m\n"
	                             "tailloir = 6.8 m\nnaissance = 7 m\n";
	const std::string voute = "naissance = 18 m\nfleche = 6.2 m\nlargeurDoubleau = 0.4 m\nhauteurDoubleau = 0.4 m\nlargeurOgive = 0.23 m\nhauteurOgive = 0.33 m\nbombement = 0.5 m\n"
	                          "rayonClef = 0.3 m\npriseRive = 0.05 m\nsegments = 32 1\n";
	const std::string pieds = "pieds = polygone u [0.33, 5.67, 5.67, 0.33] h [-5.34, -5.34, 5.34, 5.34] m\nclef = polygone u [3] h [0] m\n"
	                          "rives = polygone u [0.33, 5.67, 6, 6, 5.67, 0.33, 0, 0] h [-5.55, -5.55, -5.34, 5.34, 5.55, 5.55, 5.34, -5.34] m\n";
	const std::string cotes = pieds + "fleches = serie [4.6, 6.2, 4.6, 6.2] kinds [\"formeret\", \"voisin\", \"formeret\", \"doubleau\"] m\n";
	const std::string abside = "centre = 2.485 m\npied = 5.78 m\nportee = 4.42 m\nflecheFormeret = 3.83 m\nligne = 0 m\nporteeDoubleau = 10.68 m\n";
	const std::string kVault = "voute(\"pierre_taillee\", \"enduit\", \"moellon\")", kApse = "voute_abside(\"pierre_taillee\", \"enduit\", \"moellon\")";
	const std::string fenetre = "position = 0 m\naxe = 0 m\nappui = 1 m\nnaissance = 4 m\nprise = 0.06 m\nsegments = 32 1\n";
	const std::string remplage = fenetre + "meneau = 0.25 m\nprofondeurMeneau = 0.5 m\nmeneauSecond = 0.16 m\nprofondeurSecond = 0.36 m\n";
	const std::string vitrage = fenetre + "largeur = 3 m\nepaisseur = 0.01 m\nhauteurBarre = 0.03 m\nepaisseurBarre = 0.022 m\npriseBarre = 0.04 m\npasBarres = 0.8 m\n";
	const std::string bois = "position = 0 m\nepaisseur = 0.2 m\ncontour = polygone u [0, 3, 3, 0] h [0, 1, 1.2, 0.2] m\n";
	const std::string niche = "largeurRenfoncement = 2 m\nhauteurRenfoncement = 3 m\n";
	const auto refusal = [] (const std::string &call, const std::string &arguments, const std::string &placement = "") -> std::string {
		const std::optional<Refusal> r = RefusalOf (LoadGothic ("grammar essai/v2\nuses gothique\naxiom A\nA --> gothique." + call + " {\n" + arguments + "}" + placement + "\n"), {});
		if (!r)
			return "";
		EXPECT_EQ (r->category, sg::ErrorCategory::Primitive) << r->motif;
		return r->motif;
	};
	struct Case
	{
		std::string call, arguments, motif, placement;
	};
	const std::vector<Case> cases = {
		{"dalle(\"sud\", \"moellon\")", dalle, "", ""},
		{"dalle(\"sud\", \"moellon\")", dalle, "placement non admis", " @ (1, 0, 0)"},
		{"dalle(\"haut\", \"moellon\")", dalle, "face \"haut\" inconnue", ""},
		{"dalle(\"sud\", \"marbre\")", dalle, "matiere \"marbre\" inconnue", ""},
		{"dalle(\"pan\", \"moellon\")", dalle, "centre et azimut", ""},
		{"dalle(\"sud\", \"moellon\")", dalle + "centre = 1 m\nazimut = 45 deg\n", "centre et azimut", ""},
		{"dalle(\"pan\", \"moellon\")", dalle + "centre = 1 m\n", "groupe incomplet", ""},
		{"dalle(\"pan\", \"moellon\")", dalle + "centre = 1 m\nazimut = 45 deg\n", "", ""},
		{"dalle(\"sud\", \"moellon\")", dalle + "baies = polygone u [3] h [1] m\n", "groupe incomplet", ""},
		{"dalle(\"sud\", \"moellon\")", dalle + "baies = polygone u [3, 6] h [1, 1] m\narcs = polygone u [1] h [3] m\nbrisure = 1 ratio\n", "nombres differents", ""},
		{"dalle(\"sud\", \"moellon\")", dalle + "baies = polygone u [3] h [1] m\narcs = polygone u [1] h [3] m\nbrisure = 0.4 ratio\n", "surbaisse", ""},
		{"dalle(\"sud\", \"moellon\")", dalle + "baies = polygone u [0.5] h [1] m\narcs = polygone u [1] h [3] m\nbrisure = 1 ratio\n", "hors du mur", ""},
		{"dalle(\"sud\", \"moellon\")", dalle + "arcades = polygone u [2, 5] h [3, 3] m\nouvertureArcade = 4 m\nrayonArcade = 4 m\n", "arcades qui se touchent", ""},
		{"dalle(\"sud\", \"moellon\")", dalle + niche + "renfoncements = polygone u [3] h [1] m\nprofondeurRenfoncement = 0.4 m\n", "", ""},
		{"dalle(\"sud\", \"moellon\")", dalle + "renfoncements = polygone u [3] h [1] m\n", "groupe incomplet", ""},
		{"dalle(\"sud\", \"moellon\")", dalle + niche + "renfoncements = polygone u [3] h [1] m\nprofondeurRenfoncement = 1 m\n", "traverse la dalle", ""},
		{"dalle(\"sud\", \"moellon\")", dalle + niche + "renfoncements = polygone u [3, 4] h [1, 1] m\nprofondeurRenfoncement = 0.4 m\n", "se touchent", ""},
		{"remplage(\"sud\", \"moellon\")", remplage + "largeur = 5 m\nlancettes = 4 1\n", "", ""},
		{"remplage(\"pan\", \"moellon\")", remplage + "largeur = 3 m\nlancettes = 2 1\ncentre = 1 m\nazimut = 45 deg\n", "", ""},
		{"remplage(\"pan\", \"moellon\")", remplage + "largeur = 3 m\nlancettes = 2 1\n", "centre et azimut", ""},
		{"remplage(\"plan\", \"moellon\")", remplage + "largeur = 3 m\nlancettes = 2 1\n", "dans un mur", ""},
		{"remplage(\"sud\", \"moellon\")", remplage + "largeur = 3 m\nlancettes = 3 1\n", "(2 ou 4)", ""},
		{"remplage(\"sud\", \"moellon\")", remplage + "largeur = 0.4 m\nlancettes = 2 1\n", "trop etroite", ""},
		{"remplage(\"sud\", \"marbre\")", remplage + "largeur = 3 m\nlancettes = 2 1\n", "matiere \"marbre\" inconnue", ""},
		{"remplage(\"sud\", \"moellon\")", remplage + "largeur = 3 m\nlancettes = 2 1\n", "placement non admis", " @ (1, 0, 0)"},
		{"vitrage(\"sud\", \"verre\", \"fer\")", vitrage + "sens = 1 1\n", "", ""},
		{"vitrage(\"sud\", \"verre\", \"fer\")", vitrage + "sens = 0 1\n", "sens ni -1 ni 1", ""},
		{"vitrage(\"rayon\", \"verre\", \"fer\")", vitrage + "sens = 1 1\n", "dans un mur", ""},
		{"bois(\"sud\")", bois + "fil = polygone u [3] h [1] ratio\n", "", ""},
		{"bois(\"pan\")", bois + "contourInterieur = polygone u [0.1, 2.9, 2.9, 0.1] h [0, 1, 1.2, 0.2] m\ncentre = 1 m\nazimut = 45 deg\n", "", ""},
		{"bois(\"pan\")", bois, "centre et azimut", ""},
		{"bois(\"haut\")", bois, "face \"haut\" inconnue", ""},
		{"bois(\"sud\")", bois + "fil = polygone u [0] h [0] ratio\n", "direction non nulle", ""},
		{"bois(\"sud\")", bois + "fil = polygone u [1, 0] h [0, 1] ratio\n", "une seule direction", ""},
		{"bois(\"sud\")", bois + "contourInterieur = polygone u [0, 3, 3] h [0, 1, 1.2] m\n", "nombres de sommets differents", ""},
		{"bois(\"sud\")", "position = 0 m\nepaisseur = 0 m\ncontour = polygone u [0, 3, 3, 0] h [0, 1, 1.2, 0.2] m\n", "epaisseur", ""},
		{"bois(\"sud\")", bois, "placement non admis", " @ (1, 0, 0)"},
		{"pile(\"moellon\")", pile + "colonne = 0.2 m\nest = 9 m\ncorbeille = 5.8 m\ndemiTailloir = 1.06 m\n", "", ""},
		{"pile(\"marbre\")", pile + "colonne = 0.2 m\nest = 9 m\ncorbeille = 5.8 m\ndemiTailloir = 1.06 m\n", "matiere \"marbre\" inconnue", ""},
		{"pile(\"moellon\")", pile + "colonne = 0.2 m\nest = 0 m\ncorbeille = 5.8 m\ndemiTailloir = 1.06 m\n", "nulle", ""},
		{"pile(\"moellon\")", pile + "colonne = 0.2 m\nest = 9 m\ncorbeille = 6.7 m\ndemiTailloir = 1.06 m\n", "niveaux qui ne montent pas", ""},
		{"pile(\"moellon\")", pile + "colonne = 0.2 m\nest = 9 m\ncorbeille = 5.8 m\ndemiTailloir = 0.95 m\n", "ne s'evase pas", ""},
		{"pile(\"moellon\")", pile + "colonne = 0.95 m\nest = 9 m\ncorbeille = 5.8 m\ndemiTailloir = 1.06 m\n", "colonnes dans le noyau", ""},
		{"faisceau(\"moellon\")", faisceau + "rayon = 0.11 m\npied = 0.45 m\nsol = 0 m\nbagues = polygone u [3] h [0.14] m\n", "", ""},
		{"faisceau(\"moellon\")", faisceau + "rayon = 0.11 m\npied = 0.7 m\n", "attendu", ""},
		{"faisceau(\"moellon\")", faisceau + "rayon = 0 m\npied = 0.45 m\n", "rayon", ""},
		{"faisceau(\"moellon\")", faisceau + "rayon = 0.11 m\npied = 0.45 m\nsol = 0.4 m\n", "niveaux qui ne montent pas", ""},
		{"faisceau(\"moellon\")", faisceau + "rayon = 0.11 m\npied = 0.45 m\n", "placement non admis", " @ (1, 0, 0)"},
		{"rouleau(\"nord\", \"moellon\")", rouleau, "", ""},
		{"rouleau(\"est\", \"moellon\")", rouleau, "", ""},
		{"rouleau(\"plan\", \"moellon\")", rouleau, "face \"plan\" inconnue", ""},
		{"dalle(\"sud\", \"moellon\")", dalle + "oculus = polygone u [4] h [4] m\nrayonOculus = 2 m\n", "", ""},
		{"dalle(\"sud\", \"moellon\")", dalle + "oculus = polygone u [4] h [4] m\n", "groupe incomplet", ""},
		{"dalle(\"sud\", \"moellon\")", dalle + "oculus = polygone u [1] h [4] m\nrayonOculus = 2 m\n", "hors du mur", ""},
		{"rose(\"ouest\", \"moellon\")", rond + "epaisseur = 0.4 m\nprise = 0.06 m\n", "", ""},
		{"rose(\"pan\", \"moellon\")", rond + "epaisseur = 0.4 m\nprise = 0.06 m\n", "face \"pan\" inconnue", ""},
		{"rose(\"ouest\", \"moellon\")", rond + "epaisseur = 0.4 m\nprise = 0 m\n", "prise", ""},
		{"disque(\"ouest\", \"verre\")", rond + "epaisseur = 0.01 m\n", "", ""},
		{"disque(\"ouest\", \"moellon\")", rond + "epaisseur = 0.1 m\nrayonInterieur = 3.5 m\n", "", ""},
		{"disque(\"ouest\", \"moellon\")", rond + "epaisseur = 0.1 m\nrayonInterieur = 4 m\n", "hors du mur", ""},
		{"arcboutant(\"moellon\")", biais + "retombee = 17.356386 m\n", "", ""},
		{"arcboutant(\"moellon\")", biais + "retombee = 17 m\n", "retombee hors de l'arc", ""},
		{"arcboutant(\"moellon\")", biais, "ne va pas de la tete a la culee", ""},
		{"pile(\"moellon\")", pile + "colonne = 0.2 m\nest = 9 m\ncorbeille = 5.8 m\ndemiTailloir = 1.06 m\ncolonnes = 0 1\n", "", ""},
		{"pile(\"moellon\")", pile + "colonne = 0.2 m\nest = 9 m\ncorbeille = 5.8 m\ndemiTailloir = 1.06 m\ncolonnes = 2 1\n", "colonnes autres que", ""},
		{"arcboutant(\"moellon\")", arc + "sens = 1 1\nrampant = 23 m\n", "", ""},
		{"arcboutant(\"moellon\")", arc + "sens = 2 1\nrampant = 23 m\n", "sens ni -1 ni 1", ""},
		{"arcboutant(\"moellon\")", arc + "sens = 1 1\nrampant = 20.8 m\n", "dessus sous l'intrados", ""},
		{"croupe(\"ardoise\")", toit + "ouest = 0 m\n", "", ""},
		{"croupe(\"ardoise\")", toit + "ouest = 9 m\n", "ouest >= centre", ""},
		{kVault, voute + "pas = 4 1\nepaisseur = 0.12 m\n" + cotes, "", ""},
		{kVault, voute + "pas = 4 1\nepaisseur = 0.12 m\n" + cotes, "placement non admis", " @ (1, 0, 0)"},
		{"voute(\"moellon\", \"marbre\", \"moellon\")", voute + "pas = 4 1\nepaisseur = 0.12 m\n" + cotes, "matiere \"marbre\" inconnue", ""},
		{kVault, voute + "pas = 4 1\nepaisseur = 0 m\n" + cotes, "epaisseur", ""},
		{kVault, voute + "pas = 3000000000 1\nepaisseur = 0.12 m\n" + cotes, "trop de pas", ""},
		{kVault, voute + "pas = 4 1\nepaisseur = 0.12 m\nrelevement = 10000000000000000 m\n" + cotes, "arc trop haut", ""},
		{kVault, voute + "pas = 4 1\nepaisseur = 0.12 m\ndemiTable = 0.005 m\n" + cotes, "tailloir trop etroit", ""},
		{kVault, voute + "pas = 4 1\nepaisseur = 0.05 m\n" + cotes, "voutain plus mince", ""},
		{kVault, voute + "pas = 4 1\nepaisseur = 0.12 m\n" + pieds + "fleches = serie [4.6, 6.2, 4.6, 6.2] kinds [\"formeret\", \"voisin\", \"formeret\", \"mur\"] m\n", "genre de cote \"mur\" inconnu", ""},
		{kVault, voute + "pas = 4 1\nepaisseur = 0.12 m\n" + pieds + "fleches = serie [4.6, 6.2, 4.6] kinds [\"formeret\", \"voisin\", \"formeret\"] m\n", "pour chaque cote", ""},
		{kApse, voute + abside + "pas = 4 1\nepaisseur = 0.12 m\nrive = 5.55 m\n", "", ""},
		{kApse, voute + abside + "pas = 4 1\nepaisseur = 0.12 m\nrive = 0 m\n", "rive", ""},
		{kApse, voute + abside + "pas = 4 1\nepaisseur = 0.05 m\nrive = 5.55 m\n", "voutain plus mince", ""}};
	for (const Case &c : cases)
	{
		const std::string motif = refusal (c.call, c.arguments, c.placement);
		if (c.motif.empty ())
			EXPECT_EQ (motif, "") << c.call;
		else
			EXPECT_NE (motif.find (c.motif), std::string::npos) << c.call << " : " << motif;
	}
}
