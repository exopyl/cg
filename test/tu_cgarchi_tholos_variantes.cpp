// Tholos, jalon H6 : variantes de la fiche 9.6
// (src/cgarchi/docs/tholos_grammar_feasibility.md, paragraphe 5 ;
// tholos_grammar_implementation.md, par. 11).
//
//   matrice : type x ordre x frise x reference de la coupole x piedestaux,
//       chaque variante se derive et sa cote de controle predite est verifiee
//       (sommet de la coupole, haut du fleuron) ; ValidateMesh sans defaut
//       hors colonnes (R-T6) ;
//   corinthien de Vignole (QH-7, TO-8) : colonne de 10 d, chapiteau de 7/6 d,
//       entablement pose sur la colonne et rapporte a son haut du fut ;
//   R-T4 : faces du corinthien Light et Heavy x 20 (ornements par un
//       constructeur de colonne injecte) ;
//   nombre de colonnes de la fiche (8, 10, 12 ; 20, 24) : pieces, N, vide
//       entre futs ;
//   reference de la coupole marches comprises (TH-25, TH-26) : 8,33 d au
//       monoptere, 12,22 d au periptere (tambour de 4 d et coupole), coupoles
//       en demi-ellipsoide ;
//   frise sculptee (TH-27) : tout ce qui est au-dessus monte de d/4 ;
//   montee centrale (TH-28) : marches = 0 ;
//   piedestaux separes (TH-30) : cubes de la plinthe, hauts de 2 d, colonnes
//       et tout ce qui est au-dessus montes de 2 d ; refus du terminal ;
//   toit conique (TH-33) : cone plein sur l'entablement a la place de la
//       coupole (et du tambour et du toit de portique), socle et fleuron.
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
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

#include <cgarchi/classical_mesh.h>
#include <cgarchi/classical_orders.h>
#include <cgarchi/classical_tholos.h>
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
constexpr double kHalfPlinth = 25.0 / 36.0;            // en d (TO-1)
using Point = std::array<double, 3>;

std::string Real (double x)
{
	char buffer[64];
	std::snprintf (buffer, sizeof buffer, "%.*g", std::numeric_limits<double>::max_digits10, x);
	return buffer;
}

void Report (const std::string &name, double value)
{
	std::cout << "[ H6 ] " << name << " = " << Real (value) << "\n";
	::testing::Test::RecordProperty (name, Real (value));
}

void Report (const std::string &name, const std::string &value)
{
	std::cout << "[ H6 ] " << name << " = " << value << "\n";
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

// Indice de la premiere piece emise par `terminal`.
std::size_t FirstPart (const sg::MeshSink &sink, const std::string &terminal)
{
	for (std::size_t i = 0; i < sink.Parts ().size (); ++i)
		if (sink.Parts ()[i].terminal == terminal)
			return i;
	ADD_FAILURE () << "aucune piece " << terminal;
	return 0;
}

// Cotes de la colonne de Vignole que tholos.colonne construit pour `order` a
// d = 1, calculees sans la bibliotheque tholos.
cgarchi::ClassicalColumnLevels Levels (cl::Order order)
{
	cgarchi::ClassicalColumnSettings s;
	s.source = static_cast<int> (cl::OrderSource::Vignole);
	s.order = static_cast<int> (order);
	s.module = 0.5f;
	s.slenderness = order == cl::Order::Ionic ? static_cast<float> (55.0 / 49.0) : 1.0f;
	return cgarchi::ComputeClassicalColumnLevels (s);
}

// Sommets du puits entier, sauf les pieces emises par `excluded`.
std::vector<Point> AllVertices (const sg::MeshSink &sink, const std::string &excluded = "")
{
	std::vector<Point> all;
	for (std::size_t i = 0; i < sink.Parts ().size (); ++i)
		if (sink.Parts ()[i].terminal != excluded)
		{
			const std::vector<Point> v = PartPositions (sink, i);
			all.insert (all.end (), v.begin (), v.end ());
		}
	return all;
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

// Chaque piece hors colonnes est un solide ferme valide ; rend leur nombre.
int ValidateAllButColumns (const sg::MeshSink &sink)
{
	int checked = 0;
	for (std::size_t i = 0; i < sink.Parts ().size (); ++i)
	{
		if (sink.Parts ()[i].terminal == "tholos.pose")
			continue;
		SCOPED_TRACE ("piece " + std::to_string (i) + " (" + sink.Parts ()[i].terminal + ")");
		MeshValidationOptions options;
		options.expectedComponents = 1;
		const MeshValidationReport report = ValidateMesh (*PartMesh (sink, i), options);
		EXPECT_EQ (Defects (report), "");
		EXPECT_TRUE (report.IsValid ());
		EXPECT_GT (report.signedVolume, 0.0);
		++checked;
	}
	return checked;
}

bool SameVertices (const sg::MeshSink &a, const sg::MeshSink &b)
{
	return a.Vertices () == b.Vertices () && a.Faces () == b.Faces () && a.Parts ().size () == b.Parts ().size ();
}

// Ancres de la colonne, lues par la grammaire d'essai : essai.lire { ... }
// recopie ses arguments (m) dans le contexte.
struct ColumnAnchors
{
	double hauteur = 0.0, rayonHaut = 0.0, demiPlinthe = 0.0, hauteurChapiteau = 0.0;
	int    reads = 0;
};

sg::LibraryDeclaration ProbeLibrary ()
{
	sg::TerminalDeclaration read;
	read.name = "lire";
	for (const char *key : {"hauteur", "rayonHaut", "demiPlinthe", "hauteurChapiteau"})
		read.named.push_back ({key, "m", true, {sg::ArgumentForm::Expr}});
	read.pieces = [] (const sg::TerminalCall &call, sg::PieceOutput &) {
		ColumnAnchors *a = *std::any_cast<ColumnAnchors *> (call.context);
		a->hauteur = call.named.at ("hauteur").values.at (0);
		a->rayonHaut = call.named.at ("rayonHaut").values.at (0);
		a->demiPlinthe = call.named.at ("demiPlinthe").values.at (0);
		a->hauteurChapiteau = call.named.at ("hauteurChapiteau").values.at (0);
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

// Colonne `ordre`, anneau de 12 colonnes et entablement a d = 1, segments 64,
// puis une coupole ; `entablementKeys` et `coupoleKeys` sont ajoutees aux
// cles des deux terminaux.
std::string VariantGrammar (const std::string &ordre, const std::string &entablementKeys, const std::string &coupoleKeys)
{
	return std::string ("grammar essai-variantes/v2\nuses tholos\nuses essai\naxiom A\nA --> {\n"
	                    "    tholos.colonne(\"") +
	       ordre + "\") {\n        module = 0.5 m\n        elancement = " + (ordre == "ionique" ? "55 / 49" : "1") +
	       " ratio\n    } -> co\n"
	       "    tholos.anneau(co) {\n        rayon = 5 - co.demiPlinthe m\n        colonnes = 12 1\n"
	       "        phase = 270 + 180 / 12 deg\n    } -> an\n"
	       "    tholos.entablement(an, \"symetrique\") {\n        segments = 64 1\n" +
	       entablementKeys +
	       "    } -> en\n"
	       "    tholos.coupole(en) {\n        rayon = 5 m\n        epaisseur = 1 m\n        segments = 64 1\n" +
	       coupoleKeys +
	       "    } -> cp\n"
	       "    essai.lire {\n        hauteur = co.hauteur m\n        rayonHaut = co.rayonHaut m\n"
	       "        demiPlinthe = co.demiPlinthe m\n        hauteurChapiteau = co.hauteurChapiteau m\n    }\n}\n";
}

// Constructeur de colonne qui orne le chapiteau au niveau `level`
// (classical::OrnamentDetail : 1 Light, 2 Heavy).
sg::TholosColumnBuilder Ornamented (int level)
{
	return [level] (const cgarchi::ClassicalColumnSettings &settings, cl::ColumnProfile *profile) {
		cgarchi::ClassicalColumnSettings s = settings;
		s.capitalOrnaments = level;
		return cgarchi::BuildClassicalColumnMesh (s, profile);
	};
}

} // namespace

// ---------------------------------------------------------------------------
// Defauts : frise, reference de la coupole et piedestaux a leur defaut
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_variantes, frise_reference_and_pedestals_at_their_defaults_change_nothing)
{
	for (const char *type : {"monoptere", "periptere"})
	{
		SCOPED_TRACE (type);
		const Derivation implicit = DeriveTholos ({{"type", type}});
		const Derivation explicit_ =
		    DeriveTholos ({{"type", type}, {"frise", "lisse"}, {"referenceCoupole", "stylobate"}, {"piedestaux", "aucun"}});
		ASSERT_EQ (implicit.fault, "");
		ASSERT_EQ (explicit_.fault, "");
		EXPECT_TRUE (SameVertices (implicit.sink, explicit_.sink));
		Report (std::string ("defaut.faces.") + type, static_cast<double> (implicit.sink.FaceCount ()));
		Report (std::string ("defaut.vertices.") + type, static_cast<double> (implicit.sink.VertexCount ()));
		const bool mono = std::string (type) == "monoptere";
		EXPECT_EQ (implicit.sink.FaceCount (), mono ? 422304u : 554264u);
		EXPECT_EQ (implicit.sink.VertexCount (), mono ? 211244u : 277264u);
		// Geometrie de reference : frise lisse, demi-sphere, tambour de
		// D/2 - 6 d, colonnes posees sur le stylobate.
		const double d = 0.444;
		for (std::size_t i = 0; i < implicit.sink.Parts ().size (); ++i)
			EXPECT_NE (implicit.sink.Parts ()[i].terminal, "tholos.piedestal");
		EXPECT_EQ (ZRange (PartPositions (implicit.sink, FirstPart (implicit.sink, "tholos.pose"))).lo, 0.0);
		const Range zEnt = ZRange (PartPositions (implicit.sink, FirstPart (implicit.sink, "tholos.entablement")));
		const Range zDome = ZRange (PartPositions (implicit.sink, FirstPart (implicit.sink, "tholos.coupole")));
		EXPECT_NEAR (zEnt.hi - zEnt.lo, kEntablatureHeight * d, 2e-6);
		EXPECT_NEAR (zDome.hi - zDome.lo, (mono ? 5.0 : 6.0) * d, 2e-6);
		if (!mono)
		{
			const Range zDrum = ZRange (PartPositions (implicit.sink, FirstPart (implicit.sink, "tholos.tambour")));
			EXPECT_NEAR (zDrum.hi - zDrum.lo, 4.0 * d, 2e-6);
		}
	}
	const Derivation corinthian = DeriveTholos ({{"type", "periptere"}, {"ordre", "corinthien"}});
	ASSERT_EQ (corinthian.fault, "");
	Report ("defaut.vertices.periptere.corinthien", static_cast<double> (corinthian.sink.VertexCount ()));
	EXPECT_EQ (corinthian.sink.FaceCount (), 540824u);
	EXPECT_EQ (corinthian.sink.VertexCount (), 270464u);
}

// ---------------------------------------------------------------------------
// Matrice des derivations : type x ordre x frise x reference de la coupole x
// piedestaux
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_variantes, matrix_every_variant_derives_with_its_predicted_apex_and_top)
{
	const cgarchi::ClassicalColumnLevels ionic = Levels (cl::Order::Ionic), corinthian = Levels (cl::Order::Corinthian);
	int derivations = 0;
	for (const char *type : {"monoptere", "periptere"})
		for (const char *ordre : {"ionique", "corinthien"})
			for (const char *frise : {"lisse", "sculptee"})
				for (const char *reference : {"stylobate", "marches"})
					for (const char *piedestaux : {"aucun", "separes"})
					{
						const std::string at = std::string (type) + "." + ordre + "." + frise + "." + reference + "." + piedestaux;
						SCOPED_TRACE (at);
						const bool mono = std::string (type) == "monoptere";
						const bool pedestals = std::string (piedestaux) == "separes";
						const unsigned n = mono ? 12u : 20u;
						const cgarchi::ClassicalColumnLevels &levels = std::string (ordre) == "ionique" ? ionic : corinthian;
						const double capital = levels.capitalTop - levels.capitalBottom;
						const double raise = std::string (frise) == "sculptee" ? 0.25 : 0.0;
						// Moitie du diametre de reference (fiche 9.4, 9.5, 9.6) : 5 ou
						// 16 2/3 / 2 au monoptere, 10 ou 24 4/9 / 2 au periptere.
						const double half = std::string (reference) == "stylobate" ? (mono ? 5.0 : 10.0)
						                                                            : (mono ? 5.0 + 2.0 * 5.0 / 3.0 : 10.0 + 2.0 * 10.0 / 9.0);
						const double entablatureTop = (pedestals ? 2.0 : 0.0) + levels.top + kEntablatureHeight + raise;
						const double apex = entablatureTop + half;

						const Derivation r = DeriveTholos ({{"type", type}, {"ordre", ordre}, {"frise", frise}, {"referenceCoupole", reference},
						                                    {"piedestaux", piedestaux}, {"d", "1"}, {"segments", "64"}});
						ASSERT_EQ (r.fault, "");
						++derivations;
						const std::vector<sg::MeshPart> &parts = r.sink.Parts ();
						EXPECT_EQ (parts.size (), (mono ? 23u : 31u) + (pedestals ? n : 0u));
						const std::size_t entablature = FirstPart (r.sink, "tholos.entablement");
						const std::size_t dome = FirstPart (r.sink, "tholos.coupole");
						ASSERT_EQ (dome + 3, parts.size ());
						const Range zEnt = ZRange (PartPositions (r.sink, entablature));
						const Range zDome = ZRange (PartPositions (r.sink, dome));
						const Range zSocle = ZRange (PartPositions (r.sink, dome + 1));
						const Range zFleuron = ZRange (PartPositions (r.sink, dome + 2));
						Report ("matrice.apex." + at, zDome.hi);
						Report ("matrice.apex_minus_prediction." + at, zDome.hi - apex);
						Report ("matrice.top." + at, zFleuron.hi);
						EXPECT_NEAR (zEnt.hi, entablatureTop, 1e-6);
						EXPECT_NEAR (zDome.hi - zEnt.hi, half, 3e-6);
						EXPECT_NEAR (zDome.hi, apex, 3e-6);
						if (mono)
							EXPECT_EQ (zDome.lo, zEnt.hi);
						// Socle de d/3 quel que soit l'ordre (Dt-225), fleuron de la
						// hauteur du chapiteau construit (QH-7).
						EXPECT_NEAR (zSocle.hi - zDome.hi, 1.0 / 3.0, 3e-6);
						EXPECT_EQ (zFleuron.lo, zSocle.hi);
						EXPECT_NEAR (zFleuron.hi - zFleuron.lo, capital, 3e-6);
						EXPECT_EQ (ValidateAllButColumns (r.sink), 11 + (pedestals ? static_cast<int> (n) : 0));
					}
	EXPECT_EQ (derivations, 32);
}

// d dont les soustractions de la grammaire sont inexactes (revue H5, H1) : les
// variantes se derivent aussi.
TEST (TEST_cgarchi_tholos_variantes, variants_derive_for_every_sampled_d)
{
	for (const char *d : {"0.167", "0.168", "0.17", "0.334", "0.68", "2.998"})
		for (const char *type : {"monoptere", "periptere"})
		{
			SCOPED_TRACE (std::string (type) + ", d = " + d);
			for (const char *piedestaux : {"aucun", "separes"})
			{
				const Derivation r = DeriveTholos ({{"type", type}, {"d", d}, {"segments", "64"}, {"frise", "sculptee"},
				                                    {"referenceCoupole", "marches"}, {"piedestaux", piedestaux}});
				EXPECT_EQ (r.fault, "") << "piedestaux = " << piedestaux;
			}
		}
}

// ---------------------------------------------------------------------------
// Corinthien de Vignole (QH-7, TO-8)
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_variantes, corinthian_column_is_ten_d_under_the_ionic_entablature)
{
	const cgarchi::ClassicalColumnLevels levels = Levels (cl::Order::Corinthian);
	Report ("corinthien.top", levels.top);
	Report ("corinthien.top_minus_10", levels.top - 10.0);
	Report ("corinthien.capital", levels.capitalTop - levels.capitalBottom);
	Report ("corinthien.capital_bottom", levels.capitalBottom);
	Report ("corinthien.shaft_without_the_base_of_d_2", levels.capitalBottom - 0.5);
	EXPECT_NEAR (levels.top, 10.0, 1e-6);
	EXPECT_NEAR (levels.capitalTop - levels.capitalBottom, 7.0 / 6.0, 1e-7);
	EXPECT_NEAR (levels.capitalBottom, 53.0 / 6.0, 1e-6);
	EXPECT_EQ (levels.capitalTop, levels.top);

	ColumnAnchors a;
	std::any context (&a);
	const Derivation r = DeriveWith (LoadWith (VariantGrammar ("corinthien", "", ""), true), {}, &context);
	ASSERT_EQ (r.fault, "");
	ASSERT_EQ (a.reads, 1);
	Report ("corinthien.rayonHaut", a.rayonHaut);
	Report ("corinthien.demiPlinthe", a.demiPlinthe);
	EXPECT_EQ (a.hauteur, levels.top);
	EXPECT_EQ (a.hauteurChapiteau, levels.capitalTop - levels.capitalBottom);
	EXPECT_GT (a.rayonHaut, 0.416);
	EXPECT_LT (a.rayonHaut, 0.425);

	// Monoptere corinthien : colonne posee de 0 a 10 d ; entablement pose sur
	// la colonne, sous-face de nu a nu du haut du fut corinthien.
	const Derivation m = DeriveTholos ({{"ordre", "corinthien"}, {"d", "1"}});
	ASSERT_EQ (m.fault, "");
	const Range column = ZRange (PartPositions (m.sink, 3));
	const std::vector<Point> entablature = PartPositions (m.sink, FirstPart (m.sink, "tholos.entablement"));
	const Range zEnt = ZRange (entablature);
	Report ("corinthien.column_top_minus_10", column.hi - 10.0);
	Report ("corinthien.entablature_foot_minus_column_top", zEnt.lo - column.hi);
	EXPECT_EQ (column.lo, 0.0);
	EXPECT_NEAR (column.hi, 10.0, 1e-6);
	EXPECT_NEAR (zEnt.lo, column.hi, 1e-6);
	const Range soffit = RadiiAt (entablature, zEnt.lo);
	const double axis = 5.0 - a.demiPlinthe;
	Report ("corinthien.soffit_inner_minus_prediction", soffit.lo - (axis - a.rayonHaut));
	Report ("corinthien.soffit_outer_minus_prediction", soffit.hi - (axis + a.rayonHaut));
	EXPECT_NEAR (soffit.lo, axis - a.rayonHaut, 5e-7);
	EXPECT_NEAR (soffit.hi, axis + a.rayonHaut, 5e-7);
	EXPECT_NEAR (zEnt.hi - zEnt.lo, kEntablatureHeight, 2e-6);
}

// R-T4 : faces du corinthien orne, chapiteau Light et Heavy, la colonne etant
// construite une fois puis posee (TH-2).
TEST (TEST_cgarchi_tholos_variantes, r_t4_faces_of_the_light_and_heavy_corinthian_tholos)
{
	struct Case
	{
		const char *name;
		int         level;
		const char *type;
		std::size_t faces, vertices;
	};
	for (const Case &c : {Case {"light", 1, "periptere", 2191384u, 1098944u}, Case {"heavy", 2, "periptere", 7269784u, 3638144u},
	                      Case {"light", 1, "monoptere", 1404576u, 704252u}, Case {"heavy", 2, "monoptere", 4451616u, 2227772u}})
	{
		const std::string at = std::string (c.type) + "." + c.name;
		SCOPED_TRACE (at);
		auto registry = std::make_shared<sg::LibraryRegistry> ();
		registry->Add (sg::TholosLibrary (Ornamented (c.level)));
		const auto grammar = sg::LoadGrammar (sg::TholosGrammarText (), "essai:grammar_tholos.grammar", registry);
		const auto start = std::chrono::steady_clock::now ();
		const Derivation r = DeriveWith (grammar, {{"type", c.type}, {"ordre", "corinthien"}});
		const double seconds = std::chrono::duration<double> (std::chrono::steady_clock::now () - start).count ();
		ASSERT_EQ (r.fault, "");
		Report ("rt4.faces." + at, static_cast<double> (r.sink.FaceCount ()));
		Report ("rt4.vertices." + at, static_cast<double> (r.sink.VertexCount ()));
		Report ("rt4.column_faces." + at, r.sink.Parts ().at (3).faceCount);
		Report ("rt4.seconds." + at, seconds);
		EXPECT_EQ (r.sink.FaceCount (), c.faces);
		EXPECT_EQ (r.sink.VertexCount (), c.vertices);
		EXPECT_LT (r.sink.FaceCount (), sg::DerivationLimits ().faces);
	}
}

// ---------------------------------------------------------------------------
// Nombre de colonnes de la fiche 9.6
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_variantes, column_counts_of_the_fiche_with_their_intercolumniation)
{
	struct Case
	{
		const char *type, *colonnes;
		double      stylobate;   // rayon, en d
		std::size_t pieces, faces;
		unsigned    n;           // N des revolutions
	};
	const double d = 0.444;
	for (const Case &c : {Case {"monoptere", "8", 5.0, 19u, 353984u, 384u}, Case {"monoptere", "10", 5.0, 21u, 403600u, 400u},
	                      Case {"monoptere", "12", 5.0, 23u, 422304u, 384u}, Case {"periptere", "20", 10.0, 31u, 554264u, 400u},
	                      Case {"periptere", "24", 10.0, 35u, 607932u, 384u}})
	{
		const std::string at = std::string (c.type) + ".n" + c.colonnes;
		SCOPED_TRACE (at);
		const Derivation r = DeriveTholos ({{"type", c.type}, {"colonnes", c.colonnes}});
		ASSERT_EQ (r.fault, "");
		const int n = std::stoi (c.colonnes);
		EXPECT_EQ (r.sink.Parts ().size (), c.pieces);
		EXPECT_EQ (r.sink.FaceCount (), c.faces);
		// Stylobate : disque de 4 N faces.
		EXPECT_EQ (r.sink.Parts ().at (2).faceCount, 4u * c.n);
		// Axes des colonnes : centre des sommets du pied (z = 0) de chaque
		// colonne posee.
		std::vector<std::array<double, 2>> axes;
		for (std::size_t i = 0; i < r.sink.Parts ().size (); ++i)
		{
			if (r.sink.Parts ()[i].terminal != "tholos.pose")
				continue;
			double x = 0.0, y = 0.0;
			int count = 0;
			for (const Point &p : PartPositions (r.sink, i))
				if (p[2] == 0.0)
				{
					x += p[0];
					y += p[1];
					++count;
				}
			axes.push_back ({x / count, y / count});
		}
		ASSERT_EQ (axes.size (), static_cast<std::size_t> (n));
		const double predicted = 2.0 * (c.stylobate - kHalfPlinth) * std::sin (kPi / n) - 1.0;
		double worst = 0.0, gap = 0.0;
		for (int k = 0; k < n; ++k)
		{
			const std::array<double, 2> &p = axes[static_cast<std::size_t> (k)], &q = axes[static_cast<std::size_t> ((k + 1) % n)];
			gap = std::hypot (q[0] - p[0], q[1] - p[1]) / d - 1.0;
			worst = std::max (worst, std::fabs (gap - predicted));
		}
		Report ("colonnes.vide_entre_futs." + at, gap);
		Report ("colonnes.vide_ecart_max." + at, worst);
		EXPECT_LE (worst, 2e-6);
	}
}

// ---------------------------------------------------------------------------
// Diametre de reference de la coupole marches comprises (TH-25, TH-26)
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_variantes, dome_reference_with_the_steps_gives_8_33_d_on_the_monoptere)
{
	struct Case
	{
		const char *name;
		sg::GrammarParameters parameters;
	};
	for (const Case &c : {Case {"a_prime", {{"d", "1"}, {"referenceCoupole", "marches"}}},
	                      Case {"b", {{"d", "1"}, {"referenceCoupole", "marches"}, {"marches", "3"}, {"giron", "1.1111111111111112"}}}})
	{
		SCOPED_TRACE (c.name);
		const Derivation r = DeriveTholos (c.parameters);
		ASSERT_EQ (r.fault, "");
		const std::vector<Point> entablature = PartPositions (r.sink, FirstPart (r.sink, "tholos.entablement"));
		const std::vector<Point> dome = PartPositions (r.sink, FirstPart (r.sink, "tholos.coupole"));
		const Range zEnt = ZRange (entablature), zDome = ZRange (dome);
		const double height = 25.0 / 3.0;
		const std::string at = std::string (".") + c.name;
		Report ("ref.mono.height" + at, zDome.hi - zDome.lo);
		Report ("ref.mono.apex" + at, zDome.hi);
		EXPECT_EQ (zDome.lo, zEnt.hi);
		EXPECT_NEAR (zDome.hi - zDome.lo, height, 3e-6);

		// Base au rayon de la demi-sphere, sur le dessus de la corniche (S-4).
		const Range base = RadiiAt (dome, zDome.lo), top = RadiiAt (entablature, zEnt.hi);
		EXPECT_NEAR (base.lo, 4.0, 1e-6);
		EXPECT_NEAR (base.hi, 5.0, 1e-6);
		EXPECT_GE (base.lo, top.lo);
		EXPECT_LE (base.hi, top.hi);

		// Extrados et intrados sur leurs ellipses (5, 25/3) et (4, 22/3).
		double outerResidual = 0.0, innerResidual = 0.0, intrados = -std::numeric_limits<double>::infinity ();
		int outer = 0, inner = 0, axisVertices = 0;
		for (const Point &p : dome)
		{
			const double rr = std::hypot (p[0], p[1]), z = p[2] - zDome.lo;
			const double eo = std::hypot (rr / 5.0, z / height) - 1.0, ei = std::hypot (rr / 4.0, z / (height - 1.0)) - 1.0;
			if (std::fabs (eo) < 1e-5)
			{
				outerResidual = std::max (outerResidual, std::fabs (eo));
				++outer;
			}
			else if (std::fabs (ei) < 1e-5)
			{
				innerResidual = std::max (innerResidual, std::fabs (ei));
				++inner;
			}
			else
				ADD_FAILURE () << "sommet hors des deux ellipses : r = " << rr << ", z = " << z;
			if (p[0] == 0.0 && p[1] == 0.0)
			{
				++axisVertices;
				if (p[2] < zDome.hi)
					intrados = std::max (intrados, p[2]);
			}
		}
		Report ("ref.mono.outer_residual" + at, outerResidual);
		Report ("ref.mono.inner_residual" + at, innerResidual);
		Report ("ref.mono.intrados_minus_apex" + at, intrados - zDome.hi);
		EXPECT_EQ (outer + inner, static_cast<int> (dome.size ()));
		EXPECT_EQ (outer, inner);
		EXPECT_EQ (axisVertices, 2);
		EXPECT_NEAR (intrados, zDome.hi - 1.0, 3e-6);
	}

	// Sans marche, la reference marches comprises est le stylobate :
	// demi-sphere, sommets identiques au bit.
	const Derivation withSteps = DeriveTholos ({{"marches", "0"}, {"referenceCoupole", "marches"}});
	const Derivation without = DeriveTholos ({{"marches", "0"}});
	ASSERT_EQ (withSteps.fault, "");
	ASSERT_EQ (without.fault, "");
	EXPECT_TRUE (SameVertices (withSteps.sink, without.sink));
}

TEST (TEST_cgarchi_tholos_variantes, dome_reference_with_the_steps_gives_12_22_d_on_the_periptere)
{
	const Derivation r = DeriveTholos ({{"type", "periptere"}, {"d", "1"}, {"referenceCoupole", "marches"}});
	ASSERT_EQ (r.fault, "");
	const Range zEnt = ZRange (PartPositions (r.sink, FirstPart (r.sink, "tholos.entablement")));
	const Range zDrum = ZRange (PartPositions (r.sink, FirstPart (r.sink, "tholos.tambour")));
	const std::vector<Point> dome = PartPositions (r.sink, FirstPart (r.sink, "tholos.coupole"));
	const Range zDome = ZRange (dome);
	const double half = 10.0 + 2.0 * 10.0 / 9.0;
	Report ("ref.peri.drum", zDrum.hi - zDrum.lo);
	Report ("ref.peri.drum_and_dome", zDome.hi - zEnt.hi);
	Report ("ref.peri.apex", zDome.hi);
	Report ("ref.peri.free_height_over_inner_diameter", (zDome.hi - 1.0) / 10.0);
	// Tambour de D/2 - 6 d, demi-ellipsoide haute du reste (TH-26).
	const double height = half - 4.0;
	Report ("ref.peri.dome_height", zDome.hi - zDome.lo);
	EXPECT_EQ (zDrum.lo, zEnt.hi);
	EXPECT_NEAR (zDrum.hi - zDrum.lo, 4.0, 3e-6);
	EXPECT_EQ (zDome.lo, zDrum.hi);
	EXPECT_NEAR (zDome.hi - zDome.lo, height, 3e-6);
	EXPECT_NEAR (zDome.hi - zEnt.hi, half, 3e-6);

	// Base [5 d, 6 d] sur le dessus du tambour ; extrados et intrados sur
	// leurs ellipses (6, 74/9) et (5, 65/9).
	const Range base = RadiiAt (dome, zDome.lo);
	EXPECT_NEAR (base.lo, 5.0, 1e-6);
	EXPECT_NEAR (base.hi, 6.0, 1e-6);
	double outerResidual = 0.0, innerResidual = 0.0, intrados = -std::numeric_limits<double>::infinity ();
	int outer = 0, inner = 0;
	for (const Point &p : dome)
	{
		const double rr = std::hypot (p[0], p[1]), z = p[2] - zDome.lo;
		const double eo = std::hypot (rr / 6.0, z / height) - 1.0, ei = std::hypot (rr / 5.0, z / (height - 1.0)) - 1.0;
		if (std::fabs (eo) < 1e-5)
		{
			outerResidual = std::max (outerResidual, std::fabs (eo));
			++outer;
		}
		else if (std::fabs (ei) < 1e-5)
		{
			innerResidual = std::max (innerResidual, std::fabs (ei));
			++inner;
		}
		else
			ADD_FAILURE () << "sommet hors des deux ellipses : r = " << rr << ", z = " << z;
		if (p[0] == 0.0 && p[1] == 0.0 && p[2] < zDome.hi)
			intrados = std::max (intrados, p[2]);
	}
	Report ("ref.peri.outer_residual", outerResidual);
	Report ("ref.peri.inner_residual", innerResidual);
	EXPECT_EQ (outer + inner, static_cast<int> (dome.size ()));
	EXPECT_EQ (outer, inner);
	EXPECT_NEAR (intrados, zDome.hi - 1.0, 3e-6);
}

// C_n et grille (TH-3, TH-16) : la demi-ellipsoide, la frise sculptee et les
// piedestaux gardent l'invariance du monoptere entier, et celle du periptere
// hors du mur a baie.
TEST (TEST_cgarchi_tholos_variantes, variants_keep_the_c_n_invariance)
{
	struct Case
	{
		const char *type, *colonnes, *segments;
	};
	for (const Case &c : {Case {"monoptere", "12", "384"}, Case {"monoptere", "5", "64"}, Case {"periptere", "20", "64"}})
	{
		const std::string at = std::string (c.type) + ".n" + c.colonnes;
		SCOPED_TRACE (at);
		const Derivation r = DeriveTholos ({{"type", c.type}, {"d", "1"}, {"colonnes", c.colonnes}, {"segments", c.segments},
		                                    {"frise", "sculptee"}, {"referenceCoupole", "marches"}, {"piedestaux", "separes"}});
		ASSERT_EQ (r.fault, "");
		EXPECT_EQ (r.sink.Parts ().at (FirstPart (r.sink, "tholos.piedestal")).terminal, "tholos.piedestal");
		const double gap = WorstRotationGap (AllVertices (r.sink, "tholos.mur"), 2.0 * kPi / std::stoi (c.colonnes), 1e-3);
		Report ("cn.worst_gap." + at, gap);
		EXPECT_LE (gap, 1e-5);
	}
}

// Pied du socle sous la demi-ellipsoide facettee (TH-17, TH-25) : dans le
// demi-plan de chaque sommet du bord du pied, le bord est sous la corde du
// meridien exterieur qui l'encadre ; enfoncement de la demi-sphere dilate de
// hauteur / rayon. Cas : monoptere (c/a = 5/3), periptere (c/a = 37/27), et
// c/a maximal du domaine de la grammaire (marches 6, giron 3 : 23/5).
TEST (TEST_cgarchi_tholos_variantes, socle_foot_rim_is_below_the_faceted_half_ellipsoid)
{
	struct Case
	{
		const char *type, *colonnes, *segments, *marches, *giron;
		double      a, c;
		unsigned    n;
	};
	const double cMono = 25.0 / 3.0, cPeri = 10.0 + 2.0 * 10.0 / 9.0 - 4.0;
	for (const Case &k : {Case {"monoptere", "12", "384", "2", "0", 5.0, cMono, 384}, Case {"monoptere", "4", "64", "2", "0", 5.0, cMono, 64},
	                      Case {"periptere", "20", "384", "2", "0", 6.0, cPeri, 400}, Case {"periptere", "20", "64", "2", "0", 6.0, cPeri, 80},
	                      Case {"monoptere", "12", "64", "6", "3", 5.0, 23.0, 96}})
	{
		const double a = k.a, c = k.c;
		SCOPED_TRACE (std::string (k.type) + ", colonnes = " + k.colonnes + ", segments = " + k.segments + ", marches = " + k.marches);
		const Derivation r = DeriveTholos ({{"type", k.type}, {"d", "1"}, {"colonnes", k.colonnes}, {"segments", k.segments},
		                                    {"marches", k.marches}, {"giron", k.giron}, {"referenceCoupole", "marches"}});
		ASSERT_EQ (r.fault, "");
		const std::size_t domePart = FirstPart (r.sink, "tholos.coupole");
		const std::vector<Point> dome = PartPositions (r.sink, domePart);
		const double centre = ZRange (dome).lo;
		std::vector<Point> outer;
		for (const Point &p : dome)
			if (std::fabs (std::hypot (std::hypot (p[0], p[1]) / a, (p[2] - centre) / c) - 1.0) < 1e-5)
				outer.push_back (p);
		const std::vector<Point> socle = PartPositions (r.sink, domePart + 1);
		const double foot = ZRange (socle).lo;
		double worstMargin = std::numeric_limits<double>::infinity (), bestMargin = 0.0;
		unsigned count = 0;
		for (const Point &q : socle)
		{
			const double rq = std::hypot (q[0], q[1]);
			if (q[2] != foot || rq == 0.0)
				continue;
			++count;
			const double ux = q[0] / rq, uy = q[1] / rq;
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
		const double extra = c / a * a * (kPi / std::stoi (k.segments)) * (kPi / std::stoi (k.segments));
		const std::string at = std::string (".") + k.type + ".marches" + k.marches + ".N" + std::to_string (k.n);
		Report ("socle.foot_below_facet.min" + at, worstMargin);
		Report ("socle.foot_below_facet.max" + at, bestMargin);
		EXPECT_EQ (count, k.n);
		EXPECT_GT (worstMargin, 0.0);
		EXPECT_LE (bestMargin, extra + 3e-6);
	}
}

// ---------------------------------------------------------------------------
// Frise sculptee (TH-27)
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_variantes, sculpted_frieze_section_is_one_quarter_of_d_higher)
{
	cl::TholosEntablatureSettings plain;
	plain.diameter = 1.0;
	plain.axisRadius = 4.3;
	plain.shaftTopRadius = 0.419;
	plain.foot = 10.0;
	cl::TholosEntablatureSettings unit = plain;
	unit.friezeFactor = 1.0;
	cl::TholosEntablatureSettings sculpted = plain;
	sculpted.friezeFactor = 5.0 / 3.0;
	const std::vector<cl::SectionPoint> a = cl::TholosEntablatureSection (plain);
	const std::vector<cl::SectionPoint> b = cl::TholosEntablatureSection (unit);
	const std::vector<cl::SectionPoint> s = cl::TholosEntablatureSection (sculpted);
	EXPECT_EQ (a, b);
	ASSERT_EQ (s.size (), a.size ());
	double topPlain = -std::numeric_limits<double>::infinity (), topSculpted = topPlain;
	for (std::size_t i = 0; i < a.size (); ++i)
	{
		// Saillies inchangees ; architrave (jusqu'a d/2) inchangee.
		EXPECT_EQ (s[i][0], a[i][0]) << "sommet " << i;
		if (a[i][1] <= plain.foot + 0.5)
			EXPECT_EQ (s[i][1], a[i][1]) << "sommet " << i;
		else
			EXPECT_GT (s[i][1], a[i][1]) << "sommet " << i;
		topPlain = std::max (topPlain, a[i][1]);
		topSculpted = std::max (topSculpted, s[i][1]);
	}
	Report ("frise.section.top_raise", topSculpted - topPlain);
	EXPECT_NEAR (topPlain - plain.foot, kEntablatureHeight, 1e-12);
	EXPECT_NEAR (topSculpted - topPlain, 0.25, 1e-12);
}

TEST (TEST_cgarchi_tholos_variantes, sculpted_frieze_raises_everything_above_by_d_4)
{
	for (const char *type : {"monoptere", "periptere"})
	{
		SCOPED_TRACE (type);
		const Derivation plain = DeriveTholos ({{"type", type}, {"d", "1"}});
		const Derivation sculpted = DeriveTholos ({{"type", type}, {"d", "1"}, {"frise", "sculptee"}});
		ASSERT_EQ (plain.fault, "");
		ASSERT_EQ (sculpted.fault, "");
		ASSERT_EQ (plain.sink.Parts ().size (), sculpted.sink.Parts ().size ());
		EXPECT_EQ (plain.sink.FaceCount (), sculpted.sink.FaceCount ());
		const std::size_t entablature = FirstPart (plain.sink, "tholos.entablement");
		const std::vector<Point> ep = PartPositions (plain.sink, entablature), es = PartPositions (sculpted.sink, entablature);
		const Range zp = ZRange (ep), zs = ZRange (es);
		const std::string at = std::string (".") + type;
		Report ("frise.entablature_height" + at, zs.hi - zs.lo);
		EXPECT_EQ (zs.lo, zp.lo);
		EXPECT_NEAR (zs.hi - zs.lo, kEntablatureHeight + 0.25, 2e-6);
		// Dessus de la corniche aux memes rayons : l'appui de la coupole (S-4)
		// ne change pas.
		const Range tp = RadiiAt (ep, zp.hi), ts = RadiiAt (es, zs.hi);
		EXPECT_NEAR (ts.lo, tp.lo, 1e-6);
		EXPECT_NEAR (ts.hi, tp.hi, 1e-6);
		// Pieces au-dessus de l'entablement : montees de d/4 ; en dessous :
		// identiques.
		const bool mono = std::string (type) == "monoptere";
		for (std::size_t i = 0; i < plain.sink.Parts ().size (); ++i)
		{
			const std::string &terminal = plain.sink.Parts ()[i].terminal;
			const Range a = ZRange (PartPositions (plain.sink, i)), b = ZRange (PartPositions (sculpted.sink, i));
			SCOPED_TRACE ("piece " + std::to_string (i) + " (" + terminal + ")");
			if (i < entablature || (mono && terminal == "tholos.revolution" && i < FirstPart (plain.sink, "tholos.coupole")))
			{
				EXPECT_EQ (a.lo, b.lo);
				EXPECT_EQ (a.hi, b.hi);
			}
			else if (i > entablature && terminal != "tholos.mur" && i != entablature + 2)
			{
				EXPECT_NEAR (b.lo - a.lo, 0.25, 3e-6);
				EXPECT_NEAR (b.hi - a.hi, 0.25, 3e-6);
			}
		}
		if (!mono)
		{
			// Mur : pied inchange, dessus monte ; plafond : pied sur l'architrave
			// inchange, dessus monte.
			for (const char *terminal : {"tholos.mur"})
			{
				const std::size_t i = FirstPart (plain.sink, terminal);
				const Range a = ZRange (PartPositions (plain.sink, i)), b = ZRange (PartPositions (sculpted.sink, i));
				EXPECT_EQ (a.lo, b.lo);
				EXPECT_NEAR (b.hi - a.hi, 0.25, 3e-6);
			}
			const Range a = ZRange (PartPositions (plain.sink, entablature + 2)),
			            b = ZRange (PartPositions (sculpted.sink, entablature + 2));
			Report ("frise.ceiling_thickness" + at, b.hi - b.lo);
			EXPECT_EQ (a.lo, b.lo);
			EXPECT_NEAR (b.hi - b.lo, 199.0 / 168.0 - 0.5 + 0.25, 3e-6);
		}
	}
}

// ---------------------------------------------------------------------------
// Montee centrale du monoptere (TH-28)
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_variantes, central_ascent_has_no_outer_step_and_the_tribunal_in_the_central_third)
{
	const Derivation r = DeriveTholos ({{"d", "1"}, {"marches", "0"}});
	ASSERT_EQ (r.fault, "");
	EXPECT_EQ (r.sink.Parts ().size (), 21u);
	// Soubassement : le stylobate seul, de -d/2 a 0, rayon 5 d.
	const std::vector<Point> stylobate = PartPositions (r.sink, 0);
	double radius = 0.0;
	for (const Point &p : stylobate)
		radius = std::max (radius, std::hypot (p[0], p[1]));
	const Range z = ZRange (stylobate);
	Report ("montee.ground", z.lo);
	Report ("montee.ground_diameter", 2.0 * radius);
	EXPECT_NEAR (z.lo, -0.5, 1e-6);
	EXPECT_NEAR (radius, 5.0, 1e-6);
	double lowest = std::numeric_limits<double>::infinity ();
	for (std::size_t i = 0; i < r.sink.Parts ().size (); ++i)
		lowest = std::min (lowest, ZRange (PartPositions (r.sink, i)).lo);
	EXPECT_EQ (lowest, z.lo);
	// Tribunal : marches de l'autel, la plus grande au tiers du diametre.
	const std::size_t altar = FirstPart (r.sink, "tholos.entablement") + 1;
	double tribunal = 0.0;
	for (const Point &p : PartPositions (r.sink, altar))
		tribunal = std::max (tribunal, std::hypot (p[0], p[1]));
	Report ("montee.tribunal_diameter", 2.0 * tribunal);
	EXPECT_NEAR (2.0 * tribunal, 10.0 / 3.0, 1e-6);
}

// ---------------------------------------------------------------------------
// Piedestaux separes (TH-30)
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_variantes, separate_pedestals_carry_the_columns_two_d_higher)
{
	struct Case
	{
		const char *type;
		unsigned    n;
		double      stylobate;   // rayon, en d
		std::size_t faces, vertices;   // a d = 0,444, segments 384
	};
	const cgarchi::ClassicalColumnLevels levels = Levels (cl::Order::Ionic);
	for (const Case &c : {Case {"monoptere", 12u, 5.0, 422448u, 211340u}, Case {"periptere", 20u, 10.0, 554476u, 277410u}})
	{
		SCOPED_TRACE (c.type);
		const std::string at = std::string (".") + c.type;
		const bool mono = std::string (c.type) == "monoptere";
		const Derivation plain = DeriveTholos ({{"type", c.type}, {"d", "1"}, {"segments", "64"}});
		const Derivation r = DeriveTholos ({{"type", c.type}, {"d", "1"}, {"segments", "64"}, {"piedestaux", "separes"}});
		ASSERT_EQ (plain.fault, "");
		ASSERT_EQ (r.fault, "");
		const std::vector<sg::MeshPart> &parts = r.sink.Parts ();
		ASSERT_EQ (parts.size (), plain.sink.Parts ().size () + c.n);
		// Soubassement (2 marches, stylobate), piedestaux, colonnes.
		const std::size_t first = FirstPart (r.sink, "tholos.piedestal");
		const std::size_t firstColumn = FirstPart (r.sink, "tholos.pose");
		EXPECT_EQ (first, 3u);
		EXPECT_EQ (firstColumn, first + c.n);

		// Cube de la plinthe, une face normale au rayon de l'axe k, face
		// exterieure au bord du stylobate ; plinthe de la colonne k sur son
		// dessus.
		const double h = kHalfPlinth, axis = c.stylobate - kHalfPlinth;
		double worstFace = 0.0, worstContact = 0.0, worstInside = 0.0;
		for (unsigned k = 0; k < c.n; ++k)
		{
			SCOPED_TRACE ("k = " + std::to_string (k));
			EXPECT_EQ (parts[first + k].terminal, "tholos.piedestal");
			EXPECT_EQ (parts[first + k].vertexCount, 8u);
			EXPECT_EQ (parts[first + k].faceCount, 12u);
			const double theta = (270.0 + 180.0 / c.n + 360.0 * k / c.n) * kPi / 180.0;
			const double ux = std::cos (theta), uy = std::sin (theta);
			const auto radial = [&] (const Point &p) { return p[0] * ux + p[1] * uy; };
			const auto tangential = [&] (const Point &p) { return p[1] * ux - p[0] * uy; };
			const std::vector<Point> cube = PartPositions (r.sink, first + k);
			const Range z = ZRange (cube);
			EXPECT_EQ (z.lo, 0.0);
			EXPECT_EQ (z.hi, 2.0);
			for (const Point &p : cube)
			{
				worstFace = std::max (worstFace, std::min (std::fabs (radial (p) - (axis - h)), std::fabs (radial (p) - (axis + h))));
				worstFace = std::max (worstFace, std::fabs (std::fabs (tangential (p)) - h));
			}
			const std::vector<Point> column = PartPositions (r.sink, firstColumn + k);
			const Range zColumn = ZRange (column);
			EXPECT_EQ (zColumn.lo, z.hi);
			std::vector<Point> plinth;
			for (const Point &p : column)
				if (p[2] == zColumn.lo)
				{
					plinth.push_back (p);
					worstInside = std::max ({worstInside, radial (p) - (axis + h), (axis - h) - radial (p), std::fabs (tangential (p)) - h});
				}
			ASSERT_GE (plinth.size (), 4u);
			for (const Point &q : cube)
			{
				if (q[2] != z.hi)
					continue;
				double best = std::numeric_limits<double>::infinity ();
				for (const Point &p : plinth)
					best = std::min (best, std::hypot (p[0] - q[0], p[1] - q[1]));
				worstContact = std::max (worstContact, best);
			}
		}
		Report ("piedestaux.face_residual" + at, worstFace);
		Report ("piedestaux.plinth_corner_to_cube_corner" + at, worstContact);
		Report ("piedestaux.plinth_beyond_cube" + at, worstInside);
		EXPECT_LE (worstFace, 1e-6);
		EXPECT_LE (worstContact, 1e-6);
		EXPECT_LE (worstInside, 1e-6);
		MeshValidationOptions options;
		options.expectedComponents = 1;
		const MeshValidationReport cube = ValidateMesh (*PartMesh (r.sink, first), options);
		Report ("piedestaux.volume" + at, cube.signedVolume);
		EXPECT_NEAR (cube.signedVolume, 4.0 * h * h * 2.0, 1e-5);
		EXPECT_EQ (ValidateAllButColumns (r.sink), 11 + static_cast<int> (c.n));

		// Colonnes de 10 d sur les piedestaux ; entablement et couverture
		// montes de 2 d.
		const Range zColumn = ZRange (PartPositions (r.sink, firstColumn));
		const Range zEnt = ZRange (PartPositions (r.sink, FirstPart (r.sink, "tholos.entablement")));
		const Range plainEnt = ZRange (PartPositions (plain.sink, FirstPart (plain.sink, "tholos.entablement")));
		const Range zDome = ZRange (PartPositions (r.sink, FirstPart (r.sink, "tholos.coupole")));
		const Range plainDome = ZRange (PartPositions (plain.sink, FirstPart (plain.sink, "tholos.coupole")));
		Report ("piedestaux.column_top" + at, zColumn.hi);
		Report ("piedestaux.apex" + at, zDome.hi);
		EXPECT_NEAR (zColumn.hi, 2.0 + levels.top, 1e-6);
		EXPECT_NEAR (zEnt.lo, zColumn.hi, 1e-6);
		EXPECT_NEAR (zEnt.hi - plainEnt.hi, 2.0, 3e-6);
		EXPECT_NEAR (zDome.hi - plainDome.hi, 2.0, 3e-6);
		EXPECT_NEAR (zDome.hi, 2.0 + levels.top + kEntablatureHeight + (mono ? 5.0 : 10.0), 3e-6);
		if (!mono)
		{
			// Mur du sol au dessus de l'entablement, linteau a 5/7 de la
			// hauteur du sol au plafond (TH-21) ; plafond sur l'architrave ;
			// deambulatoire du nu interieur des cubes au mur inchange.
			const std::vector<Point> wall = PartPositions (r.sink, FirstPart (r.sink, "tholos.mur"));
			std::vector<double> levelsZ;
			double wallOuter = 0.0;
			for (const Point &p : wall)
			{
				levelsZ.push_back (p[2]);
				wallOuter = std::max (wallOuter, std::hypot (p[0], p[1]));
			}
			std::sort (levelsZ.begin (), levelsZ.end ());
			levelsZ.erase (std::unique (levelsZ.begin (), levelsZ.end ()), levelsZ.end ());
			ASSERT_EQ (levelsZ.size (), 3u);
			const double ceiling = 2.0 + levels.top + 0.5;
			const Range zCeiling = ZRange (PartPositions (r.sink, FirstPart (r.sink, "tholos.entablement") + 2));
			Report ("piedestaux.lintel", levelsZ[1]);
			Report ("piedestaux.ceiling", zCeiling.lo);
			Report ("piedestaux.ambulatory", (axis - h) - wallOuter);
			EXPECT_EQ (levelsZ[0], 0.0);
			EXPECT_EQ (levelsZ[2], zEnt.hi);
			EXPECT_NEAR (levelsZ[1], 5.0 / 7.0 * ceiling, 1e-6);
			EXPECT_NEAR (zCeiling.lo, ceiling, 1e-6);
			EXPECT_NEAR ((axis - h) - wallOuter, 47.0 / 18.0, 1e-6);
		}

		// Faces au defaut (d = 0,444, segments 384) : n cubes de 12 faces ;
		// au periptere, baie elargie.
		const Derivation byDefault = DeriveTholos ({{"type", c.type}, {"piedestaux", "separes"}});
		ASSERT_EQ (byDefault.fault, "");
		Report ("piedestaux.faces" + at, static_cast<double> (byDefault.sink.FaceCount ()));
		Report ("piedestaux.vertices" + at, static_cast<double> (byDefault.sink.VertexCount ()));
		EXPECT_EQ (byDefault.sink.FaceCount (), c.faces);
		EXPECT_EQ (byDefault.sink.VertexCount (), c.vertices);
	}
}

namespace
{

// Colonne ionique, anneau de 12 colonnes a d = 1 (pied `ringFoot`), et un
// piedestal de cles `keys`.
std::string PedestalGrammar (const std::string &ringFoot, const std::string &keys)
{
	return "grammar essai-piedestaux/v2\nuses tholos\naxiom A\nA --> {\n"
	       "    tholos.colonne(\"ionique\") {\n        module = 0.5 m\n        elancement = 55 / 49 ratio\n    } -> co\n"
	       "    tholos.anneau(co) {\n        rayon = 5 - co.demiPlinthe m\n        colonnes = 12 1\n"
	       "        phase = 270 + 180 / 12 deg\n" +
	       ringFoot + "    } -> an\n    tholos.piedestal(an) {\n" + keys + "    }\n}\n";
}

std::string PedestalKeys (const char *k, const char *cote, const char *pied, const char *rayonAppui)
{
	return std::string ("        k = ") + k + " 1\n        cote = " + cote + " m\n        pied = " + pied +
	       " m\n        rayonAppui = " + rayonAppui + " m\n";
}

} // namespace

TEST (TEST_cgarchi_tholos_variantes, pedestal_refusals)
{
	const std::string foot = "        pied = 2 m\n";
	struct Case
	{
		const char *name;
		std::string ringFoot, keys;
		const char *motif;
	};
	for (const Case &c : {Case {"anneau_sans_pied", "", PedestalKeys ("0", "2 * co.demiPlinthe", "0", "5"), "piedestal sans hauteur : pied = 0 m"},
	                      Case {"pied_au_pied_de_l_anneau", foot, PedestalKeys ("0", "2 * co.demiPlinthe", "2", "5"),
	                            "piedestal sans hauteur : pied = 2 m"},
	                      Case {"cote_de_la_fiche", foot, PedestalKeys ("0", "1.375", "0", "5"),
	                            "plinthe plus large que le piedestal : cote 1.375 m"},
	                      Case {"hors_appui", foot, PedestalKeys ("0", "2 * co.demiPlinthe", "0", "4.99"), "piedestal hors de son appui"},
	                      Case {"recouvrement", foot, PedestalKeys ("0", "2.4", "0", "6"), "piedestaux qui se recouvriraient"},
	                      Case {"k_hors", foot, PedestalKeys ("12", "2 * co.demiPlinthe", "0", "5"), "k = 12 hors de [0, 11]"},
	                      Case {"cote_nulle", foot, PedestalKeys ("0", "0", "0", "5"), "cote = 0 <= 0"},
	                      Case {"pied_infini", foot, PedestalKeys ("0", "2 * co.demiPlinthe", "-1e39", "5"), "piedestal hors des float finis"}})
	{
		SCOPED_TRACE (c.name);
		const Derivation r = DeriveWith (LoadWith (PedestalGrammar (c.ringFoot, c.keys)), {});
		Report (std::string ("refus.piedestal.") + c.name, r.fault);
		EXPECT_EQ (r.fault.rfind ("primitive|", 0), 0u) << r.fault;
		EXPECT_EQ (r.subject, "tholos.piedestal");
		EXPECT_NE (r.fault.find (c.motif), std::string::npos) << r.fault;
		EXPECT_EQ (r.sink.Parts ().size (), 0u);
	}
	// Face exterieure a 5 m exactement : appui a 1e-9 m en dedans, refuse.
	{
		const Derivation r = DeriveWith (LoadWith (PedestalGrammar (foot, PedestalKeys ("0", "2 * co.demiPlinthe", "0", "5 - 1e-9"))), {});
		EXPECT_NE (r.fault.find ("piedestal hors de son appui"), std::string::npos) << r.fault;
	}
	// Admis : cube de la plinthe au bord exact de l'appui, et a un ulp double
	// au-dela (5 - 1e-15 est le double precedant 5 : ecart d'arrondi de la
	// grammaire) ; cube plus large que la plinthe sans recouvrement.
	for (const std::string &keys : {PedestalKeys ("0", "2 * co.demiPlinthe", "0", "5"), PedestalKeys ("0", "2 * co.demiPlinthe", "0", "5 - 1e-15"),
	                                PedestalKeys ("11", "1.5", "0", "5.2")})
	{
		const Derivation r = DeriveWith (LoadWith (PedestalGrammar (foot, keys)), {});
		EXPECT_EQ (r.fault, "");
		EXPECT_EQ (r.sink.Parts ().size (), 1u);
	}
	// Pied de l'anneau hors des float finis : refus de l'anneau.
	const Derivation far =
	    DeriveWith (LoadWith (PedestalGrammar ("        pied = 1e39 m\n", PedestalKeys ("0", "2 * co.demiPlinthe", "0", "5"))), {});
	Report ("refus.anneau.pied", far.fault);
	EXPECT_EQ (far.subject, "tholos.anneau");
	EXPECT_NE (far.fault.find ("pied = 1e+39 : pied + hauteur de la colonne hors des float finis"), std::string::npos) << far.fault;
}

// ---------------------------------------------------------------------------
// Refus des cles nouvelles
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_variantes, refusals_of_the_dome_height_and_the_frieze_factor)
{
	struct Case
	{
		const char *name, *entablement, *coupole, *subject, *motif;
	};
	for (const Case &c :
	     {Case {"hauteur_epaisseur", "", "        hauteur = 1 m\n", "tholos.coupole", "epaisseur = 1 >= hauteur = 1"},
	      Case {"hauteur_sous_epaisseur", "", "        hauteur = 0.5 m\n", "tholos.coupole", "epaisseur = 1 >= hauteur = 0.5"},
	      Case {"hauteur_nulle", "", "        hauteur = 0 m\n", "tholos.coupole", "hauteur = 0 <= 0"},
	      Case {"intrados_confondu", "", "        hauteur = 1.0000001 m\n", "tholos.coupole", "intrados aplati : hauteur - epaisseur = 1"},
	      Case {"intrados_sous_8_ulp", "", "        hauteur = 1.00001 m\n", "tholos.coupole", "intrados aplati : hauteur - epaisseur = 1"},
	      Case {"frise_nulle", "        frise = 0 ratio\n", "", "tholos.entablement", "frise = 0 <= 0"},
	      Case {"frise_negative", "        frise = -1 ratio\n", "", "tholos.entablement", "frise = -1 <= 0"}})
	{
		SCOPED_TRACE (c.name);
		ColumnAnchors a;
		std::any context (&a);
		const Derivation r = DeriveWith (LoadWith (VariantGrammar ("ionique", c.entablement, c.coupole), true), {}, &context);
		Report (std::string ("refus.") + c.name, r.fault);
		EXPECT_EQ (r.fault.rfind ("primitive|", 0), 0u) << r.fault;
		EXPECT_EQ (r.subject, c.subject);
		EXPECT_NE (r.fault.find (c.motif), std::string::npos) << r.fault;
	}
	// Admis : demi-ellipsoide aplatie (hauteur < rayon), intrados a 1e-4 m du
	// dessus de la corniche (au-dela de 8 FLT_EPSILON x 12,18 m), frise reduite.
	for (const auto &keys : {std::array<const char *, 2> {"", "        hauteur = 2 m\n"},
	                         std::array<const char *, 2> {"", "        hauteur = 1.0001 m\n"},
	                         std::array<const char *, 2> {"        frise = 0.5 ratio\n", ""}})
	{
		ColumnAnchors a;
		std::any context (&a);
		const Derivation r = DeriveWith (LoadWith (VariantGrammar ("ionique", keys[0], keys[1]), true), {}, &context);
		EXPECT_EQ (r.fault, "");
	}
	// Facteur non fini : refus de la section.
	cl::TholosEntablatureSettings s;
	s.diameter = 1.0;
	s.axisRadius = 4.3;
	s.shaftTopRadius = 0.419;
	s.friezeFactor = std::numeric_limits<double>::quiet_NaN ();
	try
	{
		cl::TholosEntablatureSection (s);
		ADD_FAILURE () << "facteur de frise NaN accepte";
	}
	catch (const std::invalid_argument &e)
	{
		EXPECT_NE (std::string (e.what ()).find ("facteur de frise non fini"), std::string::npos) << e.what ();
	}
}

// ---------------------------------------------------------------------------
// Toit conique (TH-33)
// ---------------------------------------------------------------------------

namespace
{

constexpr double kRoofSlope = 2.0 / 9.0;

// Terminaux attendus, dans l'ordre des pieces, d'une tholos a toit conique.
std::vector<std::string> ConicalTerminals (bool mono, unsigned steps, unsigned n, bool pedestals)
{
	std::vector<std::string> out (steps + 1, "tholos.revolution");
	if (pedestals)
		out.insert (out.end (), n, "tholos.piedestal");
	out.insert (out.end (), n, "tholos.pose");
	out.push_back ("tholos.entablement");
	if (mono)
		out.insert (out.end (), 4, "tholos.revolution");   // autel sur trois marches
	else
	{
		out.push_back ("tholos.mur");
		out.push_back ("tholos.revolution");   // plafond du portique
	}
	out.insert (out.end (), 3, "tholos.revolution");   // cone, socle, fleuron
	return out;
}

// Cote du cone facette au-dessus de (x, y), lue sur les triangles du maillage
// qui touchent son sommet ; NaN hors de leur projection.
double ConeHeightAt (const std::vector<std::array<Point, 3>> &apexTriangles, double x, double y)
{
	double height = std::numeric_limits<double>::quiet_NaN ();
	for (const std::array<Point, 3> &t : apexTriangles)
	{
		const double ux = t[1][0] - t[0][0], uy = t[1][1] - t[0][1], vx = t[2][0] - t[0][0], vy = t[2][1] - t[0][1];
		const double det = ux * vy - uy * vx, px = x - t[0][0], py = y - t[0][1];
		const double a = (px * vy - py * vx) / det, b = (ux * py - uy * px) / det;
		if (a < -1e-9 || b < -1e-9 || a + b > 1.0 + 1e-9)
			continue;
		const double z = t[0][2] + a * (t[1][2] - t[0][2]) + b * (t[2][2] - t[0][2]);
		if (!(height <= z))
			height = z;
	}
	return height;
}

std::vector<std::array<Point, 3>> ApexTriangles (const sg::MeshSink &sink, std::size_t part)
{
	const sg::MeshPart &p = sink.Parts ().at (part);
	const std::vector<Point> v = PartPositions (sink, part);
	const double apex = ZRange (v).hi;
	std::vector<std::array<Point, 3>> out;
	for (unsigned f = 0; f < p.faceCount; ++f)
	{
		std::array<Point, 3> t;
		bool touches = false;
		for (unsigned k = 0; k < 3; ++k)
		{
			t[k] = v[sink.Faces ()[3 * (p.firstFace + f) + k] - p.firstVertex];
			touches = touches || t[k][2] == apex;
		}
		if (touches)
			out.push_back (t);
	}
	return out;
}

} // namespace

// Coupole demandee explicitement : maillage du defaut ; reference de la coupole
// sans effet sous un toit conique.
TEST (TEST_cgarchi_tholos_variantes, the_dome_is_the_default_roof_and_the_conical_roof_ignores_the_dome_reference)
{
	for (const char *type : {"monoptere", "periptere"})
	{
		SCOPED_TRACE (type);
		const Derivation implicit = DeriveTholos ({{"type", type}});
		const Derivation dome = DeriveTholos ({{"type", type}, {"toiture", "coupole"}});
		const Derivation cone = DeriveTholos ({{"type", type}, {"toiture", "conique"}});
		const Derivation steps = DeriveTholos ({{"type", type}, {"toiture", "conique"}, {"referenceCoupole", "marches"}});
		for (const Derivation *r : {&implicit, &dome, &cone, &steps})
			ASSERT_EQ (r->fault, "");
		EXPECT_TRUE (SameVertices (implicit.sink, dome.sink));
		EXPECT_FALSE (SameVertices (implicit.sink, cone.sink));
		EXPECT_TRUE (SameVertices (cone.sink, steps.sink));
		Report (std::string ("conique.faces.") + type, static_cast<double> (cone.sink.FaceCount ()));
		EXPECT_EQ (cone.sink.FaceCount (), std::string (type) == "monoptere" ? 275616u : 389464u);
	}
}

// Type x ordre x frise x piedestaux : pieces et leur ordre ; cone plein pose
// sur tout le dessus de l'entablement, du bord exterieur de la corniche a
// l'axe, dessous plan ; sommet a rt x 2/9 au-dessus ; socle et fleuron.
TEST (TEST_cgarchi_tholos_variantes, conical_roof_covers_the_entablature_from_its_outer_rim_to_the_axis)
{
	const cgarchi::ClassicalColumnLevels ionic = Levels (cl::Order::Ionic), corinthian = Levels (cl::Order::Corinthian);
	int derivations = 0;
	for (const char *type : {"monoptere", "periptere"})
		for (const char *ordre : {"ionique", "corinthien"})
			for (const char *frise : {"lisse", "sculptee"})
				for (const char *piedestaux : {"aucun", "separes"})
				{
					const std::string at = std::string (type) + "." + ordre + "." + frise + "." + piedestaux;
					SCOPED_TRACE (at);
					const bool mono = std::string (type) == "monoptere", pedestals = std::string (piedestaux) == "separes";
					const unsigned n = mono ? 12u : 20u;
					const cgarchi::ClassicalColumnLevels &levels = std::string (ordre) == "ionique" ? ionic : corinthian;
					const double capital = levels.capitalTop - levels.capitalBottom;
					const double entablatureTop = (pedestals ? 2.0 : 0.0) + levels.top + kEntablatureHeight +
					                              (std::string (frise) == "sculptee" ? 0.25 : 0.0);
					const Derivation r = DeriveTholos ({{"type", type}, {"ordre", ordre}, {"frise", frise}, {"piedestaux", piedestaux},
					                                    {"toiture", "conique"}, {"d", "1"}, {"segments", "64"}});
					ASSERT_EQ (r.fault, "");
					++derivations;
					std::vector<std::string> terminals;
					for (const sg::MeshPart &p : r.sink.Parts ())
						terminals.push_back (p.terminal);
					ASSERT_EQ (terminals, ConicalTerminals (mono, 2, n, pedestals));

					const std::size_t cone = terminals.size () - 3;
					const std::vector<Point> entablature = PartPositions (r.sink, FirstPart (r.sink, "tholos.entablement"));
					const std::vector<Point> roof = PartPositions (r.sink, cone);
					const Range zEnt = ZRange (entablature), zRoof = ZRange (roof);
					const double rim = RadiiAt (entablature, zEnt.hi).hi;
					Report ("conique.rt." + at, rim);
					Report ("conique.apex." + at, zRoof.hi);
					EXPECT_NEAR (zEnt.hi, entablatureTop, 1e-6);
					EXPECT_EQ (zRoof.lo, zEnt.hi);
					EXPECT_NEAR (RadiiAt (roof, zRoof.lo).hi, rim, 1e-6);
					EXPECT_EQ (RadiiAt (roof, zRoof.lo).lo, 0.0);
					EXPECT_EQ (RadiiAt (roof, zRoof.hi).hi, 0.0);
					EXPECT_NEAR (zRoof.hi, entablatureTop + rim * kRoofSlope, 3e-6);
					if (!mono)
						EXPECT_EQ (ZRange (PartPositions (r.sink, FirstPart (r.sink, "tholos.mur"))).hi, zRoof.lo);

					const Range zSocle = ZRange (PartPositions (r.sink, cone + 1));
					const Range zFleuron = ZRange (PartPositions (r.sink, cone + 2));
					EXPECT_NEAR (zSocle.hi - zRoof.hi, 1.0 / 3.0, 3e-6);
					EXPECT_EQ (zFleuron.lo, zSocle.hi);
					EXPECT_NEAR (zFleuron.hi - zFleuron.lo, capital, 3e-6);
					EXPECT_EQ (ValidateAllButColumns (r.sink), (mono ? 11 : 9) + (pedestals ? static_cast<int> (n) : 0));
				}
	EXPECT_EQ (derivations, 16);
}

// Bord du pied du socle, sommets et milieux d'aretes, strictement dans le cone
// facette : d/18 sous sa surface et au-dessus de son dessous.
TEST (TEST_cgarchi_tholos_variantes, socle_foot_is_strictly_inside_the_faceted_cone)
{
	for (const char *type : {"monoptere", "periptere"})
		for (const char *text : {"0.1", "0.444", "3"})
			for (const char *segments : {"64", "384", "1000"})
			{
				SCOPED_TRACE (std::string (type) + ", d = " + text + ", segments = " + segments);
				const double d = std::stod (text);
				const Derivation r = DeriveTholos ({{"type", type}, {"d", text}, {"segments", segments}, {"toiture", "conique"}});
				ASSERT_EQ (r.fault, "");
				const std::size_t cone = r.sink.Parts ().size () - 3;
				const std::vector<std::array<Point, 3>> triangles = ApexTriangles (r.sink, cone);
				ASSERT_GE (triangles.size (), static_cast<std::size_t> (std::stoi (segments)));
				const Range zRoof = ZRange (PartPositions (r.sink, cone));
				const std::vector<Point> socle = PartPositions (r.sink, cone + 1);
				const double foot = ZRange (socle).lo;
				EXPECT_GT (foot, zRoof.lo);
				EXPECT_GT (ZRange (socle).hi, zRoof.hi);

				std::vector<Point> rim;
				for (const Point &p : socle)
					if (p[2] == foot && std::hypot (p[0], p[1]) > 0.0)
						rim.push_back (p);
				ASSERT_EQ (rim.size (), triangles.size ());
				std::sort (rim.begin (), rim.end (),
				           [] (const Point &a, const Point &b) { return std::atan2 (a[1], a[0]) < std::atan2 (b[1], b[0]); });
				Range depth;
				for (std::size_t i = 0; i < rim.size (); ++i)
				{
					const Point &p = rim[i], &q = rim[(i + 1) % rim.size ()];
					for (const double t : {0.0, 0.5})
					{
						const double z = ConeHeightAt (triangles, p[0] + t * (q[0] - p[0]), p[1] + t * (q[1] - p[1]));
						ASSERT_FALSE (std::isnan (z));
						depth.Add (z - foot);
					}
				}
				Report (std::string ("conique.socle_depth_over_d.") + type + ".d" + text + ".s" + segments, depth.lo / d);
				EXPECT_GT (depth.lo, 0.0);
				EXPECT_NEAR (depth.lo / d, 1.0 / 18.0, 1e-5);
				EXPECT_NEAR (depth.hi / d, 1.0 / 18.0, 1e-5);
			}
}

// Tholos a toit conique, sans le mur a baie : invariante par un tour de 360/n.
TEST (TEST_cgarchi_tholos_variantes, conical_roof_keeps_the_c_n_invariance)
{
	struct Case
	{
		const char *type, *colonnes;
	};
	for (const Case &c : {Case {"monoptere", "5"}, Case {"periptere", "20"}})
	{
		SCOPED_TRACE (c.type);
		const Derivation r = DeriveTholos ({{"type", c.type}, {"d", "1"}, {"colonnes", c.colonnes}, {"segments", "64"}, {"toiture", "conique"}});
		ASSERT_EQ (r.fault, "");
		EXPECT_LE (WorstRotationGap (AllVertices (r.sink, "tholos.mur"), 2.0 * kPi / std::stoi (c.colonnes), 1e-3), 1e-5);
	}
}
