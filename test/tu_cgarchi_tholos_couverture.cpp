// Tholos, jalon H4 : couverture et autel du monoptere, fin du MVP
// (src/cgarchi/docs/tholos_grammar_feasibility.md, paragraphe 5 ;
// tholos_grammar_implementation.md, par. 9).
//
//   (1) sommet de la coupole a z = 15 + 199/168 d (fiche 9.4 : 16,185 d) a
//       1e-4 d pres ; base posee sur le dessus de l'entablement (meme float) ;
//       epaisseur d (QH-5) ;
//   (2) socle de d/3 au-dessus du sommet de la coupole, fleuron de la hauteur
//       lue sur l'ancre hauteurChapiteau (7/6 d au corinthien, ce qui
//       distingue l'ancre de d/3) ; pied du socle sous la coupole facettee ;
//   (3) invariance C_n du monoptere entier : la rotation de 360/n deg envoie
//       l'ensemble des sommets sur lui-meme a 1e-5 d pres ;
//   (4) nombre de pieces : marches + n + 9, dans l'ordre TH-19 ;
//   S-4 : la base de la coupole repose sur le dessus de la corniche ; une
//   coupole qui en sort est refusee ;
//   ValidateMesh sur chaque piece fermee, colonnes exceptees (R-T6) ;
//   autel : cotes TH-18.
//
// Les valeurs mesurees sont imprimees (std::cout) et enregistrees
// (RecordProperty), a 17 chiffres significatifs.

#include <gtest/gtest.h>

#include <algorithm>
#include <any>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

#include <cgarchi/classical_mesh.h>
#include <cgarchi/classical_orders.h>
#include <cgarchi/parameterized_classical.h>
#include <cgarchi/shape_grammar_core.h>
#include <cgarchi/shape_grammar_core_language.h>
#include <cgarchi/shape_grammar_core_library.h>
#include <cgarchi/shape_grammar_tholos.h>
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/mesh_validation.h"

namespace cl = cgarchi::classical;
namespace sg = cgarchi::shape_grammar;

namespace
{

constexpr double kPi = 3.14159265358979323846;
constexpr double kEntablatureHeight = 199.0 / 168.0;   // en d
constexpr double kDomeRadius = 5.0;                    // en d
using Point = std::array<double, 3>;

std::string Real (double x)
{
	char buffer[64];
	std::snprintf (buffer, sizeof buffer, "%.*g", std::numeric_limits<double>::max_digits10, x);
	return buffer;
}

void Report (const std::string &name, double value)
{
	std::cout << "[ H4 ] " << name << " = " << Real (value) << "\n";
	::testing::Test::RecordProperty (name, Real (value));
}

void Report (const std::string &name, const std::string &value)
{
	std::cout << "[ H4 ] " << name << " = " << value << "\n";
	::testing::Test::RecordProperty (name, value);
}

struct Derivation
{
	sg::MeshSink sink;
	std::string  fault;      // "" sans faute ; "<categorie>|<what>" sinon
	std::string  subject;
};

Derivation DeriveWith (const std::shared_ptr<const sg::GrammarTree> &grammar, const sg::GrammarParameters &parameters,
                       std::any *context = nullptr)
{
	Derivation r;
	try
	{
		const sg::Instance instance = sg::Instantiate (grammar, parameters);
		if (context)
			sg::Derive (instance, r.sink, *context);
		else
			sg::Derive (instance, r.sink);
	}
	catch (const sg::GrammarError &e)
	{
		r.fault = std::string (sg::CategoryId (e.Category ())) + "|" + e.what ();
		r.subject = e.Subject ();
	}
	return r;
}

Derivation DeriveTholos (const sg::GrammarParameters &parameters)
{
	return DeriveWith (sg::TholosGrammar (), parameters);
}

std::vector<Point> PartPositions (const sg::MeshSink &sink, std::size_t part)
{
	const sg::MeshPart &p = sink.Parts ().at (part);
	std::vector<Point> out (p.vertexCount);
	for (unsigned v = 0; v < p.vertexCount; ++v)
		for (int k = 0; k < 3; ++k)
			out[v][k] = sink.Vertices ()[3 * (p.firstVertex + v) + k];
	return out;
}

std::unique_ptr<Mesh> PartMesh (const sg::MeshSink &sink, std::size_t part)
{
	const sg::MeshPart &p = sink.Parts ().at (part);
	std::vector<std::array<unsigned, 3>> faces (p.faceCount);
	for (unsigned f = 0; f < p.faceCount; ++f)
		for (unsigned k = 0; k < 3; ++k)
			faces[f][k] = sink.Faces ()[3 * (p.firstFace + f) + k] - p.firstVertex;
	return cl::MakeTriangleMesh (PartPositions (sink, part), faces);
}

std::string Defects (const MeshValidationReport &report)
{
	std::string out;
	for (std::size_t k = 0; k < kMeshDefectCount; ++k)
		if (report.counts[k] != 0)
			out += std::string (out.empty () ? "" : ", ") + MeshDefectName (static_cast<MeshDefect> (k)) + " x" +
			       std::to_string (report.counts[k]);
	if (report.selfIntersectionTruncated)
		out += std::string (out.empty () ? "" : ", ") + "auto-intersection tronquee";
	return out;
}

struct Range
{
	double lo = std::numeric_limits<double>::infinity ();
	double hi = -std::numeric_limits<double>::infinity ();

	void Add (double x)
	{
		lo = std::min (lo, x);
		hi = std::max (hi, x);
	}
};

Range ZRange (const std::vector<Point> &v)
{
	Range r;
	for (const Point &p : v)
		r.Add (p[2]);
	return r;
}

// Rayons (distance a l'axe Z) des sommets a la cote z exactement.
Range RadiiAt (const std::vector<Point> &v, double z)
{
	Range r;
	for (const Point &p : v)
		if (p[2] == z)
			r.Add (std::hypot (p[0], p[1]));
	return r;
}

// Indices des pieces du monoptere (TH-19), `steps` marches et `n` colonnes.
struct Layout
{
	std::size_t entablature, altarSteps, altar, dome, socle, fleuron, count;

	Layout (int steps, int n)
	{
		entablature = static_cast<std::size_t> (steps + 1 + n);
		altarSteps = entablature + 1;
		altar = altarSteps + 3;
		dome = altar + 1;
		socle = dome + 1;
		fleuron = socle + 1;
		count = fleuron + 1;
	}
};

// Hauteur du chapiteau de la colonne de Vignole que tholos.colonne construit
// pour `ordre` a d = 1, calculee sans la bibliotheque tholos.
double CapitalHeight (cl::Order order, float slenderness)
{
	cgarchi::ClassicalColumnSettings s;
	s.source = static_cast<int> (cl::OrderSource::Vignole);
	s.order = static_cast<int> (order);
	s.module = 0.5f;
	s.slenderness = slenderness;
	const cgarchi::ClassicalColumnLevels levels = cgarchi::ComputeClassicalColumnLevels (s);
	return levels.capitalTop - levels.capitalBottom;
}

// Ancres de l'entablement et de la coupole, lues par la grammaire d'essai :
// essai.lire { ... } recopie ses arguments (m) dans le contexte.
struct Anchors
{
	double sommet = 0.0, dessusInterieur = 0.0, dessusExterieur = 0.0, coupole = 0.0;
	int    reads = 0;
};

sg::LibraryDeclaration ProbeLibrary ()
{
	sg::TerminalDeclaration read;
	read.name = "lire";
	for (const char *key : {"sommet", "dessusInterieur", "dessusExterieur", "coupole"})
		read.named.push_back ({key, "m", true, {sg::ArgumentForm::Expr}});
	read.pieces = [] (const sg::TerminalCall &call, sg::PieceOutput &) {
		Anchors *a = *std::any_cast<Anchors *> (call.context);
		a->sommet = call.named.at ("sommet").values.at (0);
		a->dessusInterieur = call.named.at ("dessusInterieur").values.at (0);
		a->dessusExterieur = call.named.at ("dessusExterieur").values.at (0);
		a->coupole = call.named.at ("coupole").values.at (0);
		++a->reads;
	};
	sg::LibraryDeclaration l;
	l.name = "essai";
	l.terminals.push_back (std::move (read));
	return l;
}

std::shared_ptr<const sg::GrammarTree> LoadWith (const std::string &text, bool withProbe = false)
{
	auto registry = std::make_shared<sg::LibraryRegistry> ();
	registry->Add (sg::TholosLibrary ());
	if (withProbe)
		registry->Add (ProbeLibrary ());
	return sg::LoadGrammar (text, "essai:tholos.grammar", registry);
}

// Colonne, anneau et entablement de la grammaire livree a d = 1, puis une
// coupole de rayon `rayon` et d'epaisseur `epaisseur` (m) et `tail` ;
// placement de la coupole par `placement` (vide : aucun).
std::string DomeGrammar (const std::string &rayon, const std::string &epaisseur, const std::string &placement = "",
                         const std::string &tail = "", bool withProbe = false)
{
	return std::string ("grammar essai-coupole/v2\nuses tholos\n") + (withProbe ? "uses essai\n" : "") +
	       "axiom A\n"
	       "A --> {\n"
	       "    tholos.colonne(\"ionique\") {\n"
	       "        module = 0.5 m\n"
	       "        elancement = 55 / 49 ratio\n"
	       "    } -> co\n"
	       "    tholos.anneau(co) {\n"
	       "        rayon = 5 - co.demiPlinthe m\n"
	       "        colonnes = 12 1\n"
	       "        phase = 270 + 180 / 12 deg\n"
	       "    } -> an\n"
	       "    tholos.entablement(an, \"symetrique\") {\n"
	       "        segments = 64 1\n"
	       "    } -> en\n"
	       "    tholos.coupole(en) {\n"
	       "        rayon = " +
	       rayon + " m\n        epaisseur = " + epaisseur + " m\n        segments = 64 1\n    }" + placement +
	       " -> cp\n" + tail + "}\n";
}

// Plus grande distance d'un sommet de `v`, tourne de `angle` radians autour de
// Z, au sommet le plus proche de `v` (grille de pas `cell`, voisinage 3 x 3 x
// 3 : exact pour les distances < cell).
double WorstRotationGap (const std::vector<Point> &v, double angle, double cell)
{
	const auto key = [cell] (double x, double y, double z) {
		const auto q = [cell] (double t) { return static_cast<std::int64_t> (std::floor (t / cell)); };
		return std::array<std::int64_t, 3> {q (x), q (y), q (z)};
	};
	const auto hash = [] (const std::array<std::int64_t, 3> &k) {
		return static_cast<std::uint64_t> (k[0]) * 73856093ull ^ static_cast<std::uint64_t> (k[1]) * 19349663ull ^
		       static_cast<std::uint64_t> (k[2]) * 83492791ull;
	};
	std::unordered_map<std::uint64_t, std::vector<std::size_t>> grid;
	grid.reserve (v.size ());
	for (std::size_t i = 0; i < v.size (); ++i)
		grid[hash (key (v[i][0], v[i][1], v[i][2]))].push_back (i);
	const double c = std::cos (angle), s = std::sin (angle);
	double worst = 0.0;
	for (const Point &p : v)
	{
		const Point q {c * p[0] - s * p[1], s * p[0] + c * p[1], p[2]};
		const std::array<std::int64_t, 3> k = key (q[0], q[1], q[2]);
		double best = std::numeric_limits<double>::infinity ();
		for (std::int64_t dx = -1; dx <= 1; ++dx)
			for (std::int64_t dy = -1; dy <= 1; ++dy)
				for (std::int64_t dz = -1; dz <= 1; ++dz)
				{
					const auto it = grid.find (hash ({k[0] + dx, k[1] + dy, k[2] + dz}));
					if (it == grid.end ())
						continue;
					for (const std::size_t j : it->second)
						best = std::min (best, std::hypot (q[0] - v[j][0], q[1] - v[j][1], q[2] - v[j][2]));
				}
		worst = std::max (worst, best);
	}
	return worst;
}

} // namespace

// ---------------------------------------------------------------------------
// (4) Nombre et ordre des pieces ; faces (prediction de la faisabilite, R-T7)
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_couverture, c4_default_monoptere_has_23_pieces_in_the_th19_order)
{
	const Derivation r = DeriveTholos ({});
	ASSERT_EQ (r.fault, "");
	const std::vector<sg::MeshPart> &parts = r.sink.Parts ();
	const Layout l (2, 12);
	Report ("c4.default.pieces", static_cast<double> (parts.size ()));
	ASSERT_EQ (parts.size (), 23u);
	ASSERT_EQ (l.count, 23u);
	for (std::size_t i = 0; i < 3; ++i)
		EXPECT_EQ (parts[i].terminal, "tholos.revolution") << "piece " << i;
	for (std::size_t i = 3; i < l.entablature; ++i)
		EXPECT_EQ (parts[i].terminal, "tholos.pose") << "piece " << i;
	EXPECT_EQ (parts[l.entablature].terminal, "tholos.entablement");
	for (std::size_t i = l.altarSteps; i <= l.altar; ++i)
		EXPECT_EQ (parts[i].terminal, "tholos.revolution") << "piece " << i;
	EXPECT_EQ (parts[l.dome].terminal, "tholos.coupole");
	EXPECT_EQ (parts[l.socle].terminal, "tholos.revolution");
	EXPECT_EQ (parts[l.fleuron].terminal, "tholos.revolution");

	// N = 384 au defaut ; meridien de N / 4 = 96 segments : section de 194
	// sommets dont 2 sur l'axe.
	const unsigned n = 384, m = n / 4;
	Report ("c4.dome.vertices", parts[l.dome].vertexCount);
	Report ("c4.dome.faces", parts[l.dome].faceCount);
	EXPECT_EQ (parts[l.dome].vertexCount, 2u * m * n + 2u);
	EXPECT_EQ (parts[l.dome].faceCount, (2u * m - 1u) * 2u * n + 2u * n);
	EXPECT_EQ (parts[l.socle].faceCount, 4u * n);
	EXPECT_EQ (parts[l.fleuron].faceCount, 6u * n);
	for (std::size_t i = l.altarSteps; i <= l.altar; ++i)
		EXPECT_EQ (parts[i].faceCount, 4u * n) << "piece " << i;

	// Faces et sommets du defaut (au-dela des 0,4 M faces estimes par la
	// faisabilite : Dt-221).
	Report ("c4.default.faces", static_cast<double> (r.sink.FaceCount ()));
	Report ("c4.default.vertices", static_cast<double> (r.sink.VertexCount ()));
	EXPECT_EQ (r.sink.FaceCount (), 422304u);
	EXPECT_EQ (r.sink.VertexCount (), 211244u);
	// R-T7 : faces d'une colonne ionique posee.
	Report ("rt7.ionic_column.faces", parts[3].faceCount);
	EXPECT_EQ (parts[3].faceCount, 17080u);
}

TEST (TEST_cgarchi_tholos_couverture, c4_piece_count_is_steps_plus_columns_plus_nine)
{
	struct Case
	{
		const char *marches, *colonnes;
		std::size_t pieces;
	};
	for (const Case &c : {Case {"0", "12", 21}, Case {"3", "12", 24}, Case {"2", "8", 19}, Case {"1", "16", 26}})
	{
		SCOPED_TRACE (std::string ("marches = ") + c.marches + ", colonnes = " + c.colonnes);
		const Derivation r = DeriveTholos ({{"marches", c.marches}, {"colonnes", c.colonnes}, {"d", "1"}, {"segments", "64"}});
		ASSERT_EQ (r.fault, "");
		Report (std::string ("c4.pieces.m") + c.marches + ".n" + c.colonnes, static_cast<double> (r.sink.Parts ().size ()));
		EXPECT_EQ (r.sink.Parts ().size (), c.pieces);
		const Layout l (std::stoi (c.marches), std::stoi (c.colonnes));
		EXPECT_EQ (l.count, c.pieces);
		ASSERT_EQ (r.sink.Parts ().size (), l.count);
		EXPECT_EQ (r.sink.Parts ()[l.entablature].terminal, "tholos.entablement");
		EXPECT_EQ (r.sink.Parts ()[l.dome].terminal, "tholos.coupole");
	}
}

// ---------------------------------------------------------------------------
// (1) Coupole : sommet, appui, epaisseur
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_couverture, c1_dome_apex_at_15_plus_199_168_d_resting_on_the_entablature)
{
	for (const char *d : {"1", "0.444"})
	{
		SCOPED_TRACE (std::string ("d = ") + d);
		const double dd = std::stod (d);
		const Derivation r = DeriveTholos ({{"d", d}});
		ASSERT_EQ (r.fault, "");
		const Layout l (2, 12);
		ASSERT_EQ (r.sink.Parts ().size (), l.count);
		const std::vector<Point> dome = PartPositions (r.sink, l.dome);
		const Range zDome = ZRange (dome), zEntablature = ZRange (PartPositions (r.sink, l.entablature));
		const std::string at = std::string (".d") + d;
		Report ("c1.apex" + at, zDome.hi);
		Report ("c1.apex_over_d_minus_15_plus_199_168" + at, zDome.hi / dd - (15.0 + kEntablatureHeight));
		Report ("c1.base_minus_entablature_top" + at, zDome.lo - zEntablature.hi);
		EXPECT_NEAR (zDome.hi / dd, 15.0 + kEntablatureHeight, 1e-4);
		// Base posee sur le dessus de l'entablement : meme double, meme float.
		EXPECT_EQ (zDome.lo, zEntablature.hi);
		EXPECT_NEAR (zDome.hi - zDome.lo, kDomeRadius * dd, 2e-6 * dd);

		// Epaisseur d (QH-5) : base de r = 4 d a 5 d ; intrados, sommet d'axe a
		// apex - d.
		const Range base = RadiiAt (dome, zDome.lo);
		Report ("c1.base_inner_over_d" + at, base.lo / dd);
		Report ("c1.base_outer_over_d" + at, base.hi / dd);
		EXPECT_NEAR (base.lo, (kDomeRadius - 1.0) * dd, 1e-6);
		EXPECT_NEAR (base.hi, kDomeRadius * dd, 1e-6);
		double intrados = -std::numeric_limits<double>::infinity ();
		int axisVertices = 0;
		for (const Point &p : dome)
			if (p[0] == 0.0 && p[1] == 0.0)
			{
				++axisVertices;
				if (p[2] < zDome.hi)
					intrados = std::max (intrados, p[2]);
			}
		EXPECT_EQ (axisVertices, 2);
		Report ("c1.intrados_apex_minus_apex_over_d" + at, (intrados - zDome.hi) / dd);
		EXPECT_NEAR (intrados, zDome.hi - dd, 2e-6);
	}
}

// TH-16 : la coupole est tournee sur la grille de l'anneau ; chaque axe de
// colonne theta_k porte un sommet de sa base exterieure (r = 5 d).
TEST (TEST_cgarchi_tholos_couverture, th16_each_column_axis_carries_a_vertex_of_the_dome_base)
{
	for (const char *n : {"12", "5"})
	{
		SCOPED_TRACE (std::string ("colonnes = ") + n);
		const int count = std::stoi (n);
		const Derivation r = DeriveTholos ({{"d", "1"}, {"colonnes", n}, {"segments", "64"}});
		ASSERT_EQ (r.fault, "");
		const Layout l (2, count);
		const std::vector<Point> dome = PartPositions (r.sink, l.dome);
		const double base = ZRange (dome).lo;
		double worst = 0.0;
		for (int k = 0; k < count; ++k)
		{
			const double theta = (270.0 + 180.0 / count + 360.0 * k / count) * kPi / 180.0;
			double best = std::numeric_limits<double>::infinity ();
			for (const Point &p : dome)
				if (p[2] == base)
					best = std::min (best, std::hypot (p[0] - kDomeRadius * std::cos (theta), p[1] - kDomeRadius * std::sin (theta)));
			worst = std::max (worst, best);
		}
		Report (std::string ("th16.worst_axis_gap.n") + n, worst);
		EXPECT_LE (worst, 1e-5);
	}
}

// S-4 : la base de la coupole [4 d, 5 d] est dans le dessus de la corniche ;
// les ancres de l'entablement (TH-15) sont celles du maillage.
TEST (TEST_cgarchi_tholos_couverture, s4_the_dome_rests_on_the_cornice_top)
{
	const Derivation r = DeriveTholos ({{"d", "1"}});
	ASSERT_EQ (r.fault, "");
	const Layout l (2, 12);
	const std::vector<Point> entablature = PartPositions (r.sink, l.entablature);
	const std::vector<Point> dome = PartPositions (r.sink, l.dome);
	const Range top = RadiiAt (entablature, ZRange (entablature).hi);
	const Range base = RadiiAt (dome, ZRange (dome).lo);
	Report ("s4.cornice_top_inner", top.lo);
	Report ("s4.cornice_top_outer", top.hi);
	Report ("s4.dome_base_inner", base.lo);
	Report ("s4.dome_base_outer", base.hi);
	Report ("s4.outer_margin", top.hi - base.hi);
	Report ("s4.inner_margin", base.lo - top.lo);
	EXPECT_LE (base.hi, top.hi);
	EXPECT_GE (base.lo, top.lo);
	// Le dessus de la corniche est son membre le plus saillant (H3 : r_min
	// 3,5181874, r_max 5,0929238).
	EXPECT_NEAR (top.lo, 3.5181874, 1e-6);
	EXPECT_NEAR (top.hi, 5.0929238, 1e-6);

	Anchors a;
	std::any context (&a);
	const Derivation probe =
	    DeriveWith (LoadWith (DomeGrammar ("5", "1", "",
	                                       "    essai.lire {\n        sommet = en.sommet m\n        dessusInterieur = "
	                                       "en.dessusInterieur m\n        dessusExterieur = en.dessusExterieur m\n        "
	                                       "coupole = cp.sommet m\n    }\n",
	                                       true),
	                          true),
	                {}, &context);
	ASSERT_EQ (probe.fault, "");
	ASSERT_EQ (a.reads, 1);
	const Range probeTop = RadiiAt (PartPositions (probe.sink, 0), ZRange (PartPositions (probe.sink, 0)).hi);
	Report ("th15.sommet", a.sommet);
	Report ("th15.coupole_minus_sommet", a.coupole - a.sommet);
	EXPECT_EQ (static_cast<double> (static_cast<float> (a.sommet)), ZRange (PartPositions (probe.sink, 0)).hi);
	EXPECT_NEAR (a.dessusInterieur, probeTop.lo, 5e-7);
	EXPECT_NEAR (a.dessusExterieur, probeTop.hi, 5e-7);
	EXPECT_EQ (a.coupole, a.sommet + 5.0);
	EXPECT_EQ (static_cast<double> (static_cast<float> (a.coupole)), ZRange (PartPositions (probe.sink, 1)).hi);
}

TEST (TEST_cgarchi_tholos_couverture, s4_a_dome_off_the_cornice_top_is_refused)
{
	struct Case
	{
		const char *name, *rayon, *epaisseur;
	};
	// Bord exterieur au-dela de 5,0929 ; bord interieur en deca de 3,5182.
	for (const Case &c : {Case {"exterieur", "5.2", "1"}, Case {"interieur", "5", "1.6"}})
	{
		SCOPED_TRACE (c.name);
		const Derivation r = DeriveWith (LoadWith (DomeGrammar (c.rayon, c.epaisseur)), {});
		Report (std::string ("s4.refused.") + c.name, r.fault);
		EXPECT_EQ (r.fault.rfind ("primitive|", 0), 0u) << r.fault;
		EXPECT_EQ (r.subject, "tholos.coupole");
		EXPECT_NE (r.fault.find ("coupole hors de l'appui de la corniche"), std::string::npos) << r.fault;
		// L'entablement seul est emis.
		EXPECT_EQ (r.sink.Parts ().size (), 1u);
	}
	// Au bord : base de 4,0929 a 5,0929, posee.
	const Derivation edge = DeriveWith (LoadWith (DomeGrammar ("5.0929", "1")), {});
	EXPECT_EQ (edge.fault, "");
}

TEST (TEST_cgarchi_tholos_couverture, coupole_refusals)
{
	const auto refusal = [] (const std::string &text) {
		const Derivation r = DeriveWith (LoadWith (text), {});
		return r.subject + " | " + r.fault;
	};
	EXPECT_NE (refusal (DomeGrammar ("5", "5")).find ("epaisseur = 5 >= rayon = 5"), std::string::npos);
	EXPECT_NE (refusal (DomeGrammar ("5", "6")).find ("epaisseur = 6 >= rayon = 5"), std::string::npos);
	EXPECT_NE (refusal (DomeGrammar ("5", "0")).find ("epaisseur = 0 <= 0"), std::string::npos);
	EXPECT_NE (refusal (DomeGrammar ("0", "1")).find ("rayon = 0 <= 0"), std::string::npos);
	EXPECT_NE (refusal (DomeGrammar ("5", "1", " @ (0, 0, 1)")).find ("placement non admis"), std::string::npos);
	for (const std::string &s : {refusal (DomeGrammar ("5", "5")), refusal (DomeGrammar ("0", "1"))})
		EXPECT_EQ (s.rfind ("tholos.coupole | primitive|", 0), 0u) << s;
	// Grille (TH-3) : phase 360/384 deg, entablement a N = 384 (phase N / 360 =
	// 1), coupole a N = 96 (0,25) : la coupole est refusee.
	std::string grid = DomeGrammar ("5", "1");
	const std::string phase = "phase = 270 + 180 / 12 deg", segments = "segments = 64 1";
	grid.replace (grid.find (phase), phase.size (), "phase = 0.9375 deg");
	grid.replace (grid.find (segments), segments.size (), "segments = 384 1");
	grid.replace (grid.rfind (segments), segments.size (), "segments = 96 1");
	const Derivation offGrid = DeriveWith (LoadWith (grid), {});
	Report ("refus.coupole_hors_grille", offGrid.fault);
	EXPECT_EQ (offGrid.fault.rfind ("primitive|", 0), 0u) << offGrid.fault;
	EXPECT_EQ (offGrid.subject, "tholos.coupole");
	EXPECT_NE (offGrid.fault.find ("axes de l'anneau hors de la grille"), std::string::npos) << offGrid.fault;
	EXPECT_EQ (offGrid.sink.Parts ().size (), 1u);
	// Un anneau n'est pas un entablement : refus au chargement.
	std::string wrong = DomeGrammar ("5", "1");
	wrong.replace (wrong.find ("tholos.coupole(en)"), 18, "tholos.coupole(an)");
	try
	{
		LoadWith (wrong);
		ADD_FAILURE () << "anneau accepte en argument de tholos.coupole";
	}
	catch (const sg::GrammarError &e)
	{
		Report ("refus.coupole_sur_anneau", std::string (sg::CategoryId (e.Category ())) + "|" + e.what ());
		EXPECT_EQ (std::string (sg::CategoryId (e.Category ())), "type");
	}
}

// La coupole a N^2 faces ; au-dela de la limite par defaut d'une derivation
// (2^24), refus avant construction. segments = 4096 a n = 12 : N = 4128.
TEST (TEST_cgarchi_tholos_couverture, a_dome_of_more_faces_than_the_derivation_limit_is_refused_before_construction)
{
	const auto start = std::chrono::steady_clock::now ();
	const Derivation r = DeriveTholos ({{"segments", "4096"}});
	const double seconds = std::chrono::duration<double> (std::chrono::steady_clock::now () - start).count ();
	Report ("m1.segments4096.fault", r.fault);
	Report ("m1.segments4096.seconds", seconds);
	Report ("m1.segments4096.pieces", static_cast<double> (r.sink.Parts ().size ()));
	EXPECT_EQ (r.fault.rfind ("primitive|", 0), 0u) << r.fault;
	EXPECT_EQ (r.subject, "tholos.coupole");
	EXPECT_NE (r.fault.find ("coupole de N^2 = 17040384 faces, au-dela de la limite de 16777216 faces"), std::string::npos)
	    << r.fault;
	// Soubassement, colonnes, entablement et autel ; aucune piece de coupole.
	EXPECT_EQ (r.sink.Parts ().size (), 20u);
	for (const sg::MeshPart &p : r.sink.Parts ())
		EXPECT_NE (p.terminal, "tholos.coupole");
	EXPECT_LT (seconds, 5.0);
}

// ---------------------------------------------------------------------------
// (2) Socle et fleuron
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_couverture, c2_socle_of_d_3_and_fleuron_of_the_capital_height)
{
	struct Case
	{
		const char *ordre;
		double      capital;   // ancre hauteurChapiteau attendue, en d
	};
	const double ionic = CapitalHeight (cl::Order::Ionic, static_cast<float> (55.0 / 49.0));
	const double corinthian = CapitalHeight (cl::Order::Corinthian, 1.0f);
	Report ("c2.capital.ionique", ionic);
	Report ("c2.capital.corinthien", corinthian);
	EXPECT_NEAR (ionic, 1.0 / 3.0, 1e-8);
	EXPECT_NEAR (corinthian, 7.0 / 6.0, 1e-7);
	for (const Case &c : {Case {"ionique", ionic}, Case {"corinthien", corinthian}})
	{
		SCOPED_TRACE (c.ordre);
		const Derivation r = DeriveTholos ({{"d", "1"}, {"ordre", c.ordre}});
		ASSERT_EQ (r.fault, "");
		const Layout l (2, 12);
		ASSERT_EQ (r.sink.Parts ().size (), l.count);
		const Range dome = ZRange (PartPositions (r.sink, l.dome));
		const Range socle = ZRange (PartPositions (r.sink, l.socle));
		const Range fleuron = ZRange (PartPositions (r.sink, l.fleuron));
		const std::string at = std::string (".") + c.ordre;
		Report ("c2.socle_top_minus_apex" + at, socle.hi - dome.hi);
		Report ("c2.fleuron_height" + at, fleuron.hi - fleuron.lo);
		Report ("c2.fleuron_height_minus_anchor" + at, fleuron.hi - fleuron.lo - c.capital);
		Report ("c2.top_of_the_monoptere" + at, fleuron.hi);
		EXPECT_NEAR (socle.hi - dome.hi, 1.0 / 3.0, 2e-6);
		EXPECT_EQ (fleuron.lo, socle.hi);
		EXPECT_NEAR (fleuron.hi - fleuron.lo, c.capital, 2e-6);
		// Pointe du fleuron et pied du socle sur l'axe.
		int tip = 0;
		for (const Point &p : PartPositions (r.sink, l.fleuron))
			if (p[0] == 0.0 && p[1] == 0.0 && p[2] == fleuron.hi)
				++tip;
		EXPECT_EQ (tip, 1);
	}
}

// Pied du socle sous la coupole facettee (TH-17) : dans le demi-plan de chaque
// sommet du bord du pied (meme grille que la coupole), le bord est sous la
// corde du meridien exterieur qui l'encadre en rayon. Le meridien etant tourne
// sur les memes angles, la comparaison dans ces demi-plans vaut pour tout le
// pourtour (entre deux demi-plans, bord et facette sont la meme interpolation
// radiale). Enfoncement sous la sphere : fleche + R (pi / segments)^2.
TEST (TEST_cgarchi_tholos_couverture, c2_socle_foot_rim_is_below_the_faceted_dome)
{
	struct Case
	{
		const char *colonnes, *segments;
		unsigned    n;   // N de la revolution
	};
	for (const Case &c : {Case {"12", "384", 384}, Case {"4", "64", 64}})
	{
		SCOPED_TRACE (std::string ("colonnes = ") + c.colonnes + ", segments = " + c.segments);
		const Derivation r = DeriveTholos ({{"d", "1"}, {"colonnes", c.colonnes}, {"segments", c.segments}});
		ASSERT_EQ (r.fault, "");
		const Layout l (2, std::stoi (c.colonnes));
		const std::vector<Point> dome = PartPositions (r.sink, l.dome);
		const double centre = ZRange (dome).lo;
		// Meridien exterieur : sommets a plus de R - d/2 du centre.
		std::vector<Point> outer;
		for (const Point &p : dome)
			if (std::hypot (p[0], p[1], p[2] - centre) > kDomeRadius - 0.5)
				outer.push_back (p);
		const std::vector<Point> socle = PartPositions (r.sink, l.socle);
		const double foot = ZRange (socle).lo;
		double worstMargin = std::numeric_limits<double>::infinity (), bestMargin = 0.0, rim = 0.0;
		unsigned count = 0;
		for (const Point &q : socle)
		{
			const double rq = std::hypot (q[0], q[1]);
			if (q[2] != foot || rq == 0.0)
				continue;
			++count;
			rim = std::max (rim, rq);
			const double ux = q[0] / rq, uy = q[1] / rq;
			// (r, z) du meridien exterieur dans le demi-plan de q, axe compris.
			std::vector<std::array<double, 2>> meridian;
			for (const Point &p : outer)
			{
				const double rp = std::hypot (p[0], p[1]);
				if (rp == 0.0 || (std::fabs (p[0] * uy - p[1] * ux) <= 1e-6 * rp && p[0] * ux + p[1] * uy > 0.0))
					meridian.push_back ({rp, p[2]});
			}
			std::sort (meridian.begin (), meridian.end ());
			double chord = std::numeric_limits<double>::quiet_NaN ();
			for (std::size_t i = 0; i + 1 < meridian.size (); ++i)
				if (meridian[i][0] <= rq && rq <= meridian[i + 1][0])
				{
					const double t = (rq - meridian[i][0]) / (meridian[i + 1][0] - meridian[i][0]);
					chord = meridian[i][1] + t * (meridian[i + 1][1] - meridian[i][1]);
					break;
				}
			ASSERT_FALSE (std::isnan (chord)) << "aucune corde encadrant r = " << rq;
			worstMargin = std::min (worstMargin, chord - foot);
			bestMargin = std::max (bestMargin, chord - foot);
		}
		const double extra = kDomeRadius * (kPi / std::stoi (c.segments)) * (kPi / std::stoi (c.segments));
		const std::string at = std::string (".N") + std::to_string (c.n);
		Report ("c2.socle_foot_depth_below_apex" + at, ZRange (dome).hi - foot);
		Report ("c2.socle_foot_rim_radius" + at, rim);
		Report ("c2.socle_foot_below_facet.min" + at, worstMargin);
		Report ("c2.socle_foot_below_facet.max" + at, bestMargin);
		EXPECT_EQ (count, c.n);
		EXPECT_NEAR (rim, 0.25, 1e-6);
		// Sous la facette, et pas plus bas que l'enfoncement ajoute.
		EXPECT_GT (worstMargin, 0.0);
		EXPECT_LE (bestMargin, extra + 2e-6);
	}
}

// ---------------------------------------------------------------------------
// (3) Invariance C_n du monoptere entier
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_couverture, c3_the_whole_monoptere_is_invariant_under_a_turn_of_360_over_n)
{
	struct Case
	{
		const char *colonnes, *segments;
	};
	for (const Case &c : {Case {"12", "384"}, Case {"5", "64"}})
	{
		SCOPED_TRACE (std::string ("colonnes = ") + c.colonnes + ", segments = " + c.segments);
		const Derivation r = DeriveTholos ({{"d", "1"}, {"colonnes", c.colonnes}, {"segments", c.segments}});
		ASSERT_EQ (r.fault, "");
		std::vector<Point> all (r.sink.VertexCount ());
		for (std::size_t v = 0; v < all.size (); ++v)
			for (int k = 0; k < 3; ++k)
				all[v][k] = r.sink.Vertices ()[3 * v + k];
		const double gap = WorstRotationGap (all, 2.0 * kPi / std::stoi (c.colonnes), 1e-3);
		Report (std::string ("c3.worst_gap.n") + c.colonnes, gap);
		EXPECT_LE (gap, 1e-5);
	}
}

// ---------------------------------------------------------------------------
// Autel (TH-18)
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_couverture, th18_altar_on_three_steps_within_the_central_third)
{
	const Derivation r = DeriveTholos ({{"d", "1"}});
	ASSERT_EQ (r.fault, "");
	const Layout l (2, 12);
	const double step = 5.0 / 12.0;
	for (int j = 0; j <= 3; ++j)
	{
		SCOPED_TRACE ("piece autel " + std::to_string (j));
		const std::vector<Point> v = PartPositions (r.sink, l.altarSteps + static_cast<std::size_t> (j));
		const Range z = ZRange (v);
		double radius = 0.0;
		for (const Point &p : v)
			radius = std::max (radius, std::hypot (p[0], p[1]));
		const double expectedRadius = (4 - j) * step;
		const double expectedFoot = 0.5 * j, expectedTop = j < 3 ? 0.5 * (j + 1) : 3.5;
		Report ("th18.radius." + std::to_string (j), radius);
		Report ("th18.top." + std::to_string (j), z.hi);
		EXPECT_NEAR (radius, expectedRadius, 1e-6);
		EXPECT_NEAR (z.lo, expectedFoot, 1e-6);
		EXPECT_NEAR (z.hi, expectedTop, 1e-6);
	}
}

// ---------------------------------------------------------------------------
// ValidateMesh : chaque piece fermee, colonnes exceptees (R-T6)
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_couverture, every_piece_but_the_columns_is_a_valid_closed_solid)
{
	const Derivation r = DeriveTholos ({{"d", "1"}});
	ASSERT_EQ (r.fault, "");
	const std::vector<sg::MeshPart> &parts = r.sink.Parts ();
	int checked = 0;
	for (std::size_t i = 0; i < parts.size (); ++i)
	{
		if (parts[i].terminal == "tholos.pose")
			continue;
		SCOPED_TRACE ("piece " + std::to_string (i) + " (" + parts[i].terminal + ")");
		MeshValidationOptions options;
		options.expectedComponents = 1;
		const MeshValidationReport report = ValidateMesh (*PartMesh (r.sink, i), options);
		EXPECT_EQ (Defects (report), "");
		EXPECT_TRUE (report.IsValid ());
		EXPECT_GT (report.signedVolume, 0.0);
		++checked;
	}
	Report ("validate.pieces", checked);
	EXPECT_EQ (checked, 11);
}
