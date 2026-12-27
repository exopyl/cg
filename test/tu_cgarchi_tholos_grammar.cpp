// Tholos, jalon H2 : bibliotheque `tholos` et grammaire tholos/v2, soubassement
// et colonnes du monoptere (src/cgarchi/docs/tholos_grammar_feasibility.md,
// paragraphe 5 ; tholos_grammar_implementation.md, par. 7).
//
//   (1) nombre de pieces : marches + n + 9 (23 au defaut : entablement, autel
//       et couverture compris, TH-19) ;
//   (2) colonne k : chaque sommet vaut R (theta_k - 90) (v0 + r y) a 1e-5 d
//       pres, v0 la colonne seule de BuildClassicalColumnMesh ;
//   (3) pieds a z = 0 a 1e-6 pres, plinthes tangentes au bord du stylobate a
//       1e-6 pres ;
//   (4) n = 40 a d = 1 : refus primitive qui nomme les plinthes ; seuil
//       n = 16 libre, n = 17 refuse ;
//   (5) BuildClassicalColumnMesh appele une seule fois par derivation
//       (constructeur de colonne injecte, qui compte).
// Exclusion nommee (R-T6) : ValidateMesh ne s'applique pas aux colonnes, ce
// que le test mesure ; il s'applique aux marches et au stylobate.
//
// Les valeurs mesurees sont imprimees (std::cout) et enregistrees
// (RecordProperty), a 17 chiffres significatifs.

#include <gtest/gtest.h>

#include <algorithm>
#include <any>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include <cgarchi/classical_column_detail.h>
#include <cgarchi/classical_diminution.h>
#include <cgarchi/classical_mesh.h>
#include <cgarchi/classical_orders.h>
#include <cgarchi/parameterized_classical.h>
#include <cgarchi/shape_grammar_core.h>
#include <cgarchi/shape_grammar_core_language.h>
#include <cgarchi/shape_grammar_core_library.h>
#include <cgarchi/shape_grammar_tholos.h>
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/mesh_validation.h"

using cgarchi::ClassicalColumnSettings;
namespace cl = cgarchi::classical;
namespace sg = cgarchi::shape_grammar;

namespace
{

constexpr double kPi = 3.14159265358979323846;
using Point = std::array<double, 3>;

std::string Real (double x)
{
	char buffer[64];
	std::snprintf (buffer, sizeof buffer, "%.*g", std::numeric_limits<double>::max_digits10, x);
	return buffer;
}

void Report (const std::string &name, double value)
{
	std::cout << "[ H2 ] " << name << " = " << Real (value) << "\n";
	::testing::Test::RecordProperty (name, Real (value));
}

void Report (const std::string &name, const std::string &value)
{
	std::cout << "[ H2 ] " << name << " = " << value << "\n";
	::testing::Test::RecordProperty (name, value);
}

// Colonne de la tholos a d = 1 : Vignole ionique, module d / 2, elancement
// 55/49 en float, comme tholos.colonne la regle.
ClassicalColumnSettings TholosColumn (double d = 1.0)
{
	ClassicalColumnSettings s;
	s.source = static_cast<int> (cl::OrderSource::Vignole);
	s.order = static_cast<int> (cl::Order::Ionic);
	s.module = static_cast<float> (d / 2.0);
	s.slenderness = static_cast<float> (55.0 / 49.0);
	return s;
}

struct Derivation
{
	sg::MeshSink sink;
	std::string  fault;      // "" sans faute ; "<categorie>|<what>" sinon
	std::string  subject;    // sujet de la GrammarError
};

// Derive `grammar` avec `parameters` ; une faute est rendue, jamais levee.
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

std::vector<Point> MeshPositions (const Mesh &mesh)
{
	std::vector<Point> out (mesh.GetNVertices ());
	for (unsigned v = 0; v < mesh.GetNVertices (); ++v)
	{
		float p[3];
		mesh.GetVertex (v, p);
		out[v] = {p[0], p[1], p[2]};
	}
	return out;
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

// Angle de l'axe de la colonne k sur n, en degres (TH-8), calcule comme la
// grammaire l'ecrit.
double AxisDegrees (int k, int n)
{
	return 270.0 + 180.0 / n + 360.0 * k / n;
}

// Demi-cote de la plinthe mesure sur le maillage : plus grande |x| des sommets
// du pied (z = 0).
double MeasuredHalfPlinth (const std::vector<Point> &v0)
{
	double h = 0.0;
	for (const Point &p : v0)
		if (p[2] == 0.0)
			h = std::max (h, std::fabs (p[0]));
	return h;
}

// Bibliotheque de lecture `essai` : essai.lire { hauteur, hauteurChapiteau,
// demiPlinthe, rayonHaut } recopie ses arguments (m) dans le contexte.
struct ProbeValues
{
	double hauteur = 0.0, hauteurChapiteau = 0.0, demiPlinthe = 0.0, rayonHaut = 0.0;
	int    reads = 0;
};

sg::LibraryDeclaration ProbeLibrary ()
{
	sg::TerminalDeclaration read;
	read.name = "lire";
	for (const char *key : {"hauteur", "hauteurChapiteau", "demiPlinthe", "rayonHaut"})
		read.named.push_back ({key, "m", true, {sg::ArgumentForm::Expr}});
	read.pieces = [] (const sg::TerminalCall &call, sg::PieceOutput &) {
		ProbeValues *values = *std::any_cast<ProbeValues *> (call.context);
		values->hauteur = call.named.at ("hauteur").values.at (0);
		values->hauteurChapiteau = call.named.at ("hauteurChapiteau").values.at (0);
		values->demiPlinthe = call.named.at ("demiPlinthe").values.at (0);
		values->rayonHaut = call.named.at ("rayonHaut").values.at (0);
		++values->reads;
	};
	sg::LibraryDeclaration l;
	l.name = "essai";
	l.terminals.push_back (std::move (read));
	return l;
}

std::shared_ptr<const sg::GrammarTree> LoadWith (const char *text, sg::LibraryDeclaration tholos,
                                                 bool withProbe = false)
{
	auto registry = std::make_shared<sg::LibraryRegistry> ();
	registry->Add (std::move (tholos));
	if (withProbe)
		registry->Add (ProbeLibrary ());
	return sg::LoadGrammar (text, "essai:tholos.grammar", registry);
}

const char *const kAnchorGrammar = "grammar essai-ancres/v2\n"
                                   "uses tholos\n"
                                   "uses essai\n"
                                   "axiom A\n"
                                   "A --> {\n"
                                   "    tholos.colonne(\"ionique\") {\n"
                                   "        module = 0.5 m\n"
                                   "        elancement = 55 / 49 ratio\n"
                                   "    } -> co\n"
                                   "    essai.lire {\n"
                                   "        hauteur = co.hauteur m\n"
                                   "        hauteurChapiteau = co.hauteurChapiteau m\n"
                                   "        demiPlinthe = co.demiPlinthe m\n"
                                   "        rayonHaut = co.rayonHaut m\n"
                                   "    }\n"
                                   "}\n";

// Une revolution sur un anneau de n colonnes de phase TH-8, au rayon 50
// (aucune plinthe recouverte pour n <= 64).
const char *const kRevolutionGrammar = "grammar essai-revolution/v2\n"
                                       "uses tholos\n"
                                       "param n int 1..64 = 12\n"
                                       "param segments int 8..4096 = 64\n"
                                       "axiom A\n"
                                       "A --> {\n"
                                       "    tholos.colonne(\"ionique\") {\n"
                                       "        module = 0.5 m\n"
                                       "        elancement = 1 ratio\n"
                                       "    } -> co\n"
                                       "    tholos.anneau(co) {\n"
                                       "        rayon = 50 m\n"
                                       "        colonnes = n 1\n"
                                       "        phase = 270 + 180 / n deg\n"
                                       "    } -> an\n"
                                       "    tholos.revolution(an, \"marbre\") {\n"
                                       "        section = polygone u [0, 5, 5, 0] h [-0.5, -0.5, 0, 0] m\n"
                                       "        segments = segments 1\n"
                                       "    }\n"
                                       "}\n";

// Corps de regle : colonne ionique (d = 1, elancement 1) et anneau de 12
// colonnes au rayon du monoptere, lie a `an`.
const char *const kColumnBody = "    tholos.colonne(\"ionique\") {\n        module = 0.5 m\n        elancement = 1 ratio\n    } -> co\n";
const char *const kRingBody = "    tholos.anneau(co) {\n        rayon = 4.3 m\n        colonnes = 12 1\n        phase = 285 deg\n    } -> an\n";

// Derivation d'une grammaire d'essai dont l'axiome a pour corps `body`.
Derivation DeriveBody (const std::string &body)
{
	const std::string text = "grammar essai-corps/v2\nuses tholos\naxiom A\nA --> {\n" + body + "}\n";
	return DeriveWith (LoadWith (text.c_str (), sg::TholosLibrary ()), {});
}

} // namespace

// ---------------------------------------------------------------------------
// Chargement
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_grammar, embedded_grammar_is_tholos_v2)
{
	const std::shared_ptr<const sg::GrammarTree> grammar = sg::TholosGrammar ();
	ASSERT_NE (grammar, nullptr);
	EXPECT_EQ (grammar->id, "tholos/v2");
	EXPECT_THROW (sg::TholosLibrary (sg::TholosColumnBuilder ()), std::invalid_argument);
}

// ---------------------------------------------------------------------------
// (1) Nombre de pieces
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_grammar, c1_default_monoptere_has_two_steps_a_stylobate_twelve_columns_and_an_entablature)
{
	const Derivation r = DeriveTholos ({});
	ASSERT_EQ (r.fault, "");
	const std::vector<sg::MeshPart> &parts = r.sink.Parts ();
	Report ("c1.default.pieces", static_cast<double> (parts.size ()));
	ASSERT_EQ (parts.size (), 23u);
	for (std::size_t i = 0; i < 3; ++i)
		EXPECT_EQ (parts[i].terminal, "tholos.revolution") << "piece " << i;
	for (std::size_t i = 3; i < 15; ++i)
		EXPECT_EQ (parts[i].terminal, "tholos.pose") << "piece " << i;
	EXPECT_EQ (parts[15].terminal, "tholos.entablement");
	Report ("c1.default.faces", static_cast<double> (r.sink.FaceCount ()));
}

TEST (TEST_cgarchi_tholos_grammar, c1_piece_count_is_steps_plus_columns_plus_nine)
{
	struct Case
	{
		const char *marches, *colonnes;
		std::size_t pieces;
	};
	for (const Case &c : {Case {"0", "12", 21}, Case {"3", "12", 24}, Case {"2", "8", 19}, Case {"1", "16", 26}})
	{
		SCOPED_TRACE (std::string ("marches = ") + c.marches + ", colonnes = " + c.colonnes);
		const Derivation r = DeriveTholos ({{"marches", c.marches}, {"colonnes", c.colonnes}, {"d", "1"}});
		ASSERT_EQ (r.fault, "");
		Report (std::string ("c1.pieces.m") + c.marches + ".n" + c.colonnes, static_cast<double> (r.sink.Parts ().size ()));
		EXPECT_EQ (r.sink.Parts ().size (), c.pieces);
	}
}

// TH-7 : sol a -(marches + 1) d/2, rayon au sol 5 + marches giron ; options
// (a'), (b), (c) de QH-2.
TEST (TEST_cgarchi_tholos_grammar, th7_steps_reach_the_ground_level_and_radius_of_each_option)
{
	struct Case
	{
		const char *name, *marches, *giron;
		double      groundZ, groundRadius;   // en d
	};
	const Case cases[] = {
		{"a'", "2", "1.6666666666666667", -1.5, 5.0 + 10.0 / 3.0},
		{"b", "3", "1.1111111111111112", -2.0, 5.0 + 10.0 / 3.0},
		{"c", "2", "1.1111111111111112", -1.5, 5.0 + 20.0 / 9.0},
	};
	for (const Case &c : cases)
	{
		SCOPED_TRACE (std::string ("option ") + c.name);
		const Derivation r = DeriveTholos ({{"marches", c.marches}, {"giron", c.giron}, {"d", "1"}, {"colonnes", "8"}});
		ASSERT_EQ (r.fault, "");
		// Premiere piece : la marche du sol.
		const std::vector<Point> ground = PartPositions (r.sink, 0);
		double zMin = ground[0][2], rMax = 0.0;
		for (const Point &p : ground)
		{
			zMin = std::min (zMin, p[2]);
			rMax = std::max (rMax, std::hypot (p[0], p[1]));
		}
		Report (std::string ("th7.") + c.name + ".ground_z", zMin);
		Report (std::string ("th7.") + c.name + ".ground_radius", rMax);
		EXPECT_EQ (zMin, c.groundZ);
		EXPECT_NEAR (rMax, c.groundRadius, 1e-6);
		// Stylobate : derniere revolution, de -d/2 a 0, rayon 5 d.
		const std::size_t steps = std::stoul (c.marches);
		const std::vector<Point> stylobate = PartPositions (r.sink, steps);
		double sMin = stylobate[0][2], sMax = stylobate[0][2], sR = 0.0;
		for (const Point &p : stylobate)
		{
			sMin = std::min (sMin, p[2]);
			sMax = std::max (sMax, p[2]);
			sR = std::max (sR, std::hypot (p[0], p[1]));
		}
		EXPECT_EQ (sMin, -0.5);
		EXPECT_EQ (sMax, 0.0);
		EXPECT_NEAR (sR, 5.0, 1e-6);
	}
}

// ---------------------------------------------------------------------------
// Ancres de tholos.colonne
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_grammar, column_anchors_are_the_levels_and_plan_radii_of_the_built_column)
{
	ProbeValues values;
	std::any context (&values);
	const Derivation r = DeriveWith (LoadWith (kAnchorGrammar, sg::TholosLibrary (), true), {}, &context);
	ASSERT_EQ (r.fault, "");
	ASSERT_EQ (values.reads, 1);
	EXPECT_EQ (r.sink.Parts ().size (), 0u);   // le constructeur n'emet aucune piece

	Report ("anchor.hauteur", values.hauteur);
	Report ("anchor.hauteur_minus_10d", values.hauteur - 10.0);
	Report ("anchor.hauteurChapiteau_minus_d_over_3", values.hauteurChapiteau - 1.0 / 3.0);
	Report ("anchor.demiPlinthe", values.demiPlinthe);
	Report ("anchor.demiPlinthe_minus_25_36", values.demiPlinthe - 25.0 / 36.0);
	Report ("anchor.rayonHaut", values.rayonHaut);
	Report ("anchor.rayonHaut_minus_5_12", values.rayonHaut - 5.0 / 12.0);

	const ClassicalColumnSettings s = TholosColumn ();
	const cgarchi::ClassicalColumnLevels levels = cgarchi::ComputeClassicalColumnLevels (s);
	EXPECT_EQ (values.hauteur, levels.top);
	EXPECT_EQ (values.hauteurChapiteau, levels.capitalTop - levels.capitalBottom);
	EXPECT_NEAR (values.hauteur, 10.0, 1e-6);
	EXPECT_NEAR (values.hauteurChapiteau, 1.0 / 3.0, 1e-6);
	EXPECT_NEAR (values.demiPlinthe, 25.0 / 36.0, 1e-6);

	// rayonHaut : diminution (ShaftProfile) au pied du bloc fut_haut, sous
	// l'astragale ; le diametre superieur de la source (5/6 d) n'est atteint
	// qu'au sommet de fut_haut, cache par lui.
	cl::ColumnProfile profile;
	const std::unique_ptr<Mesh> v0 = cgarchi::BuildClassicalColumnMesh (s, &profile);
	const cl::OrderData *order = cl::ClassicalOrders ().Find (cl::Order::Ionic);
	ASSERT_NE (order, nullptr);
	const cl::ShaftProfile shaft (*order, static_cast<double> (s.slenderness), true);
	double y0 = std::numeric_limits<double>::infinity (), y1 = -y0;
	for (const cl::ProfileMember &m : profile.members)
		if (m.block == "fut_haut")
		{
			y0 = std::min (y0, m.y0);
			y1 = std::max (y1, m.y1);
		}
	ASSERT_LT (y0, y1);
	const double scale = cl::detail::LatheScale (*order, s);
	const double expectedTop = shaft.Radius (shaft.Height () - (y1 - y0)) * scale;
	Report ("anchor.rayonHaut_minus_shaft_profile", values.rayonHaut - expectedTop);
	Report ("anchor.upper_radius_of_source", shaft.UpperRadius () * scale);
	EXPECT_NEAR (values.rayonHaut, expectedTop, 1e-12);
	EXPECT_NEAR (shaft.UpperRadius () * scale, 5.0 / 12.0, 1e-6);
	EXPECT_GT (values.rayonHaut, 5.0 / 12.0);
	EXPECT_LT (values.rayonHaut, 5.0 / 12.0 * 1.01);

	// La demi-plinthe de l'ancre est celle du maillage, aux arrondis float pres.
	const double measured = MeasuredHalfPlinth (MeshPositions (*v0));
	Report ("anchor.demiPlinthe_minus_mesh", values.demiPlinthe - measured);
	EXPECT_NEAR (values.demiPlinthe, measured, 1e-6);
}

// ---------------------------------------------------------------------------
// (2) et (3) Pose des colonnes
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_grammar, c2_c3_each_column_is_the_lone_column_turned_and_moved_onto_its_axis)
{
	const int n = 12;
	const Derivation r = DeriveTholos ({{"d", "1"}});
	ASSERT_EQ (r.fault, "");
	ASSERT_EQ (r.sink.Parts ().size (), 23u);

	const std::unique_ptr<Mesh> column = cgarchi::BuildClassicalColumnMesh (TholosColumn ());
	const std::vector<Point> v0 = MeshPositions (*column);
	const double halfPlinth = MeasuredHalfPlinth (v0);
	const double radius = 5.0 - halfPlinth;
	Report ("c2.half_plinth_measured", halfPlinth);

	// Rayon de pose du terminal : 5 d moins l'ancre demiPlinthe (double).
	ProbeValues anchors;
	std::any context (&anchors);
	ASSERT_EQ (DeriveWith (LoadWith (kAnchorGrammar, sg::TholosLibrary (), true), {}, &context).fault, "");
	const double poseRadius = 5.0 - anchors.demiPlinthe;

	double worst2 = 0.0, worstTH1 = 0.0, worstFoot = 0.0, worstTangent = 0.0, worstCorner = 0.0;
	for (int k = 0; k < n; ++k)
	{
		SCOPED_TRACE ("colonne " + std::to_string (k));
		const std::size_t part = 3 + static_cast<std::size_t> (k);
		const sg::MeshPart &p = r.sink.Parts ()[part];
		ASSERT_EQ (p.vertexCount, column->GetNVertices ());
		ASSERT_EQ (p.faceCount, column->GetNFaces ());
		for (unsigned f = 0; f < p.faceCount; ++f)
			for (unsigned i = 0; i < 3; ++i)
				ASSERT_EQ (r.sink.Faces ()[3 * (p.firstFace + f) + i] - p.firstVertex,
				           static_cast<unsigned> (column->GetFaceVertex (f, i)));

		const double theta = AxisDegrees (k, n);
		const double psi = std::fmod (theta - 90.0, 360.0) * kPi / 180.0;
		const double c = std::cos (psi), s = std::sin (psi);
		const double u[2] = {std::cos (theta * kPi / 180.0), std::sin (theta * kPi / 180.0)};
		const std::vector<Point> posed = PartPositions (r.sink, part);
		double footZ = std::numeric_limits<double>::infinity (), outer = -footZ;
		for (std::size_t v = 0; v < v0.size (); ++v)
		{
			const double x = v0[v][0], y = v0[v][1] + radius;
			const Point expected {c * x - s * y, s * x + c * y, v0[v][2]};
			const double yPose = v0[v][1] + poseRadius;
			const Point exact {c * x - s * yPose, s * x + c * yPose, v0[v][2]};
			for (int i = 0; i < 3; ++i)
			{
				worst2 = std::max (worst2, std::fabs (posed[v][i] - expected[i]));
				worstTH1 = std::max (worstTH1, std::fabs (posed[v][i] - exact[i]));
			}
			footZ = std::min (footZ, posed[v][2]);
			if (v0[v][2] == 0.0)
			{
				outer = std::max (outer, posed[v][0] * u[0] + posed[v][1] * u[1]);
				worstCorner = std::max (worstCorner, std::hypot (posed[v][0], posed[v][1]));
			}
		}
		worstFoot = std::max (worstFoot, std::fabs (footZ));
		worstTangent = std::max (worstTangent, std::fabs (outer - 5.0));
	}
	Report ("c2.worst_vertex_gap_d", worst2);
	Report ("c3.worst_foot_z", worstFoot);
	Report ("c3.worst_plinth_to_stylobate_edge", worstTangent);
	Report ("th1.worst_vertex_gap_d", worstTH1);
	Report ("c3.plinth_corner_radius", worstCorner);
	EXPECT_LE (worst2, 1e-5);
	// TH-1 : un seul arrondi float, au plus 1/2 ulp des coordonnees en plan
	// (|x|, |y| < 8 : 2,4e-7) ; une rotation calculee en float le depasse.
	EXPECT_LE (worstTH1, 3e-7);
	EXPECT_LE (worstFoot, 1e-6);
	EXPECT_LE (worstTangent, 1e-6);
	// Tangence par le milieu du cote : les coins de la plinthe debordent le
	// stylobate jusqu'a sqrt (h^2 + 5^2) (TO-4).
	EXPECT_NEAR (worstCorner, std::hypot (5.0, anchors.demiPlinthe), 1e-6);
}

// Volutes vers l'exterieur (QH-3) : la colonne posee a -Y + 180/n n'est plus
// sur -Y ; -Y est au milieu d'un entrecolonnement (TH-8).
TEST (TEST_cgarchi_tholos_grammar, th8_minus_y_is_the_middle_of_an_intercolumniation)
{
	for (const char *n : {"8", "12", "16"})
	{
		SCOPED_TRACE (std::string ("colonnes = ") + n);
		const int count = std::stoi (n);
		const Derivation r = DeriveTholos ({{"d", "1"}, {"colonnes", n}, {"marches", "0"}});
		ASSERT_EQ (r.fault, "");
		ASSERT_EQ (r.sink.Parts ().size (), 9u + count);
		// Centres des pieds des colonnes 0 et n - 1 : symetriques par rapport a
		// l'axe -Y.
		const auto footCentre = [&] (std::size_t part) {
			double x = 0.0, y = 0.0;
			int m = 0;
			for (const Point &p : PartPositions (r.sink, part))
				if (p[2] == 0.0)
				{
					x += p[0];
					y += p[1];
					++m;
				}
			return std::array<double, 2> {x / m, y / m};
		};
		const std::array<double, 2> first = footCentre (1), last = footCentre (static_cast<std::size_t> (count));
		EXPECT_NEAR (first[0], -last[0], 1e-6);
		EXPECT_NEAR (first[1], last[1], 1e-6);
		EXPECT_GT (first[0], 0.0);
		EXPECT_LT (first[1], 0.0);
	}
}

// ---------------------------------------------------------------------------
// (4) Recouvrement des plinthes (K-H4)
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_grammar, c4_forty_columns_on_the_monoptere_stylobate_are_refused_naming_the_plinths)
{
	const Derivation r = DeriveTholos ({{"d", "1"}, {"colonnes", "40"}});
	Report ("c4.n40.fault", r.fault);
	EXPECT_EQ (r.fault.rfind ("primitive|", 0), 0u) << r.fault;
	EXPECT_EQ (r.subject, "tholos.anneau");
	EXPECT_NE (r.fault.find ("plinthes qui se recouvriraient"), std::string::npos) << r.fault;
	EXPECT_NE (r.fault.find ("celles des colonnes a"), std::string::npos) << r.fault;
	// Refus a la construction de l'anneau, avant toute piece.
	EXPECT_EQ (r.sink.Parts ().size (), 0u);
}

TEST (TEST_cgarchi_tholos_grammar, c4_sixteen_columns_fit_and_seventeen_do_not)
{
	const Derivation free = DeriveTholos ({{"d", "1"}, {"colonnes", "16"}, {"marches", "0"}});
	Report ("c4.n16.fault", free.fault.empty () ? "aucune" : free.fault);
	EXPECT_EQ (free.fault, "");
	EXPECT_EQ (free.sink.Parts ().size (), 25u);
	const Derivation refused = DeriveTholos ({{"d", "1"}, {"colonnes", "17"}, {"marches", "0"}});
	Report ("c4.n17.fault", refused.fault.empty () ? "aucune" : refused.fault);
	EXPECT_EQ (refused.fault.rfind ("primitive|", 0), 0u) << refused.fault;
	EXPECT_NE (refused.fault.find ("plinthes qui se recouvriraient"), std::string::npos) << refused.fault;
}

// ---------------------------------------------------------------------------
// (5) Une seule construction de colonne par derivation
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_grammar, c5_the_column_is_built_once_per_derivation)
{
	for (const char *n : {"8", "12", "16"})
	{
		SCOPED_TRACE (std::string ("colonnes = ") + n);
		int builds = 0;
		const sg::TholosColumnBuilder counting = [&builds] (const ClassicalColumnSettings &s, cl::ColumnProfile *profile) {
			++builds;
			return cgarchi::BuildClassicalColumnMesh (s, profile);
		};
		const auto grammar = LoadWith (std::string (sg::TholosGrammarText ()).c_str (), sg::TholosLibrary (counting));
		const Derivation r = DeriveWith (grammar, {{"colonnes", n}});
		ASSERT_EQ (r.fault, "");
		Report (std::string ("c5.n") + n + ".builds", builds);
		EXPECT_EQ (builds, 1);
		EXPECT_EQ (r.sink.Parts ().size (), 11u + static_cast<std::size_t> (std::stoi (n)));
	}
}

// ---------------------------------------------------------------------------
// ValidateMesh : marches et stylobate oui, colonnes non (R-T6)
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_grammar, steps_and_stylobate_are_valid_closed_solids)
{
	const Derivation r = DeriveTholos ({{"d", "1"}, {"colonnes", "8"}});
	ASSERT_EQ (r.fault, "");
	ASSERT_EQ (r.sink.Parts ().size (), 19u);
	for (std::size_t i = 0; i < 3; ++i)
	{
		SCOPED_TRACE ("piece " + std::to_string (i));
		MeshValidationOptions options;
		options.expectedComponents = 1;
		const MeshValidationReport report = ValidateMesh (*PartMesh (r.sink, i), options);
		EXPECT_EQ (Defects (report), "");
		EXPECT_TRUE (report.IsValid ());
		EXPECT_GT (report.signedVolume, 0.0);
	}
}

TEST (TEST_cgarchi_tholos_grammar, rt6_validate_mesh_does_not_apply_to_the_ionic_column)
{
	const std::unique_ptr<Mesh> column = cgarchi::BuildClassicalColumnMesh (TholosColumn ());
	const MeshValidationReport report = ValidateMesh (*column);
	const std::string defects = Defects (report);
	Report ("rt6.defects", defects.empty () ? "aucun" : defects);
	Report ("rt6.components", static_cast<double> (report.components));
	EXPECT_FALSE (report.IsValid ());
	EXPECT_GT (report.Count (MeshDefect::SelfIntersection), 0u);
}

// ---------------------------------------------------------------------------
// TH-3 : chaque axe de colonne porte un sommet des revolutions
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_grammar, th3_every_column_axis_carries_a_revolution_vertex)
{
	const auto grammar = LoadWith (kRevolutionGrammar, sg::TholosLibrary ());
	int checked = 0;
	for (int n = 1; n <= 64; ++n)
	{
		SCOPED_TRACE ("n = " + std::to_string (n));
		const Derivation r = DeriveWith (grammar, {{"n", std::to_string (n)}, {"segments", "64"}});
		ASSERT_EQ (r.fault, "");
		const std::vector<Point> v = PartPositions (r.sink, 0);
		for (int k = 0; k < n; ++k)
		{
			const double t = AxisDegrees (k, n) * kPi / 180.0;
			const double x = 5.0 * std::cos (t), y = 5.0 * std::sin (t);
			double best = std::numeric_limits<double>::infinity ();
			for (const Point &p : v)
				if (p[2] == 0.0)
					best = std::min (best, std::hypot (p[0] - x, p[1] - y));
			EXPECT_LE (best, 1e-6 * 5.0) << "colonne " << k;
			++checked;
		}
	}
	Report ("th3.axes_checked", static_cast<double> (checked));
}

// ---------------------------------------------------------------------------
// Refus
// ---------------------------------------------------------------------------

// TH-20 : le periptere est choisi par les gardes des regles ; ses mesures
// sont dans TEST_cgarchi_tholos_periptere.
TEST (TEST_cgarchi_tholos_grammar, periptere_is_derived_by_the_type_guards)
{
	const Derivation r = DeriveTholos ({{"type", "periptere"}});
	Report ("periptere.fault", r.fault);
	EXPECT_EQ (r.fault, "");
	EXPECT_EQ (r.sink.Parts ().size (), 31u);
}

TEST (TEST_cgarchi_tholos_grammar, terminals_refuse_a_placement_an_unknown_order_and_out_of_domain_values)
{
	struct Case
	{
		const char *name;
		std::string body;
		const char *motif;
	};
	const std::string column = kColumnBody, ring = column + kRingBody;
	const std::string revolution = "    tholos.revolution(an, \"marbre\") {\n        section = polygone u [0, 1, 1, 0] h [0, 0, 1, 1] m\n"
	                               "        segments = 8 1\n    }";
	const Case cases[] = {
		{"pose placee", ring + "    tholos.pose(an) {\n        k = 0 1\n    } @ (0, 0, 1)\n", "tholos.pose : placement non admis"},
		{"anneau place",
		 column + "    tholos.anneau(co) {\n        rayon = 4.3 m\n        colonnes = 12 1\n        phase = 285 deg\n    } @ (0, 0, 1) -> an\n",
		 "tholos.anneau : placement non admis"},
		{"revolution placee", ring + revolution + " @ (1, 0, 0)\n", "tholos.revolution : placement non admis"},
		{"ordre inconnu", "    tholos.colonne(\"dorique\") {\n        module = 0.5 m\n        elancement = 1 ratio\n    } -> co\n",
		 "tholos.colonne : ordre \"dorique\" inconnu"},
		{"module nul", "    tholos.colonne(\"ionique\") {\n        module = 0 m\n        elancement = 1 ratio\n    } -> co\n",
		 "tholos.colonne : module = 0 <= 0"},
		{"module hors des float", "    tholos.colonne(\"ionique\") {\n        module = 1e40 m\n        elancement = 1 ratio\n    } -> co\n",
		 "tholos.colonne : module = 1e+40 hors des float positifs finis"},
		{"rayon nul", column + "    tholos.anneau(co) {\n        rayon = 0 m\n        colonnes = 12 1\n        phase = 285 deg\n    } -> an\n",
		 "tholos.anneau : rayon = 0 <= 0"},
		{"anneau sans colonne", column + "    tholos.anneau(co) {\n        rayon = 4.3 m\n        colonnes = 0 1\n        phase = 285 deg\n    } -> an\n",
		 "tholos.anneau : colonnes = 0 hors de [1, 4096]"},
		{"anneau de 4097 colonnes", column + "    tholos.anneau(co) {\n        rayon = 4.3 m\n        colonnes = 4097 1\n        phase = 285 deg\n    } -> an\n",
		 "tholos.anneau : colonnes = 4097 hors de [1, 4096]"},
		{"rayon hors des float", column + "    tholos.anneau(co) {\n        rayon = 1e39 m\n        colonnes = 12 1\n        phase = 285 deg\n    } -> an\n",
		 "tholos.anneau : rayon = 1e+39 : rayon + emprise de la colonne"},
		// n = 12, segments 8 : N = lcm (8, 48) = 48 ; phase 1 deg : 48 / 360 non entier.
		{"revolution hors de la grille",
		 column + "    tholos.anneau(co) {\n        rayon = 4.3 m\n        colonnes = 12 1\n        phase = 1 deg\n    } -> an\n" + revolution + "\n",
		 "tholos.revolution : axes de l'anneau hors de la grille de la revolution : phase x N / 360 = 0.133333333 non entier (phase 1 deg, N = 48)"},
		{"k au-dela de n - 1", ring + "    tholos.pose(an) {\n        k = 12 1\n    }\n", "tholos.pose : k = 12 hors de [0, 11]"},
		{"k negatif", ring + "    tholos.pose(an) {\n        k = -1 1\n    }\n", "tholos.pose : k = -1 hors de [0, 11]"},
		{"section qui croise l'axe",
		 ring + "    tholos.revolution(an, \"marbre\") {\n        section = polygone u [-1, 1, 1, -1] h [0, 0, 1, 1] m\n        segments = 8 1\n    }\n",
		 "tholos.revolution : RevolveSection : la section croise l'axe"},
	};
	for (const Case &c : cases)
	{
		SCOPED_TRACE (c.name);
		const Derivation r = DeriveBody (c.body);
		EXPECT_EQ (r.fault.rfind ("primitive|", 0), 0u) << r.fault;
		EXPECT_NE (r.fault.find (c.motif), std::string::npos) << r.fault;
	}
}

// Un k non entier et une phase non finie n'atteignent pas la bibliotheque :
// le noyau refuse un argument d'unite 1 non entier et une valeur non finie
// (evaluation).
TEST (TEST_cgarchi_tholos_grammar, a_fractional_k_and_an_infinite_phase_are_refused_by_the_core)
{
	const std::string column = kColumnBody, ring = column + kRingBody;
	const Derivation fractional = DeriveBody (ring + "    tholos.pose(an) {\n        k = 0.5 1\n    }\n");
	Report ("refus.k_fractionnaire", fractional.fault);
	EXPECT_EQ (fractional.fault.rfind ("evaluation|", 0), 0u) << fractional.fault;
	EXPECT_EQ (fractional.sink.Parts ().size (), 0u);
	const Derivation infinite =
	    DeriveBody (column + "    tholos.anneau(co) {\n        rayon = 4.3 m\n        colonnes = 12 1\n        phase = 1e308 * 10 deg\n    } -> an\n");
	Report ("refus.phase_infinie", infinite.fault);
	EXPECT_EQ (infinite.fault.rfind ("evaluation|", 0), 0u) << infinite.fault;
}

// Une boucle qui pose plus de colonnes que l'anneau n'en compte est refusee a
// la pose k = n ; annoncer les colonnes posees fait refuser l'anneau.
TEST (TEST_cgarchi_tholos_grammar, a_loop_cannot_pose_more_columns_than_the_ring_counts)
{
	const std::string column = kColumnBody;
	const Derivation r = DeriveBody (column + "    tholos.anneau(co) {\n        rayon = 4.3 m\n        colonnes = 6 1\n        phase = 300 deg\n    } -> an\n"
	                                          "    for k in 0 .. 39 : tholos.pose(an) {\n        k = k 1\n    }\n");
	Report ("anneau.six_comptees_quarante_posees", r.fault);
	EXPECT_EQ (r.fault.rfind ("primitive|", 0), 0u) << r.fault;
	EXPECT_EQ (r.subject, "tholos.pose");
	EXPECT_NE (r.fault.find ("tholos.pose : k = 6 hors de [0, 5]"), std::string::npos) << r.fault;
	EXPECT_EQ (r.sink.Parts ().size (), 6u);
	// Annoncer les 40 colonnes posees : refus de l'anneau, plinthes nommees.
	const Derivation honest = DeriveBody (column + "    tholos.anneau(co) {\n        rayon = 4.3 m\n        colonnes = 40 1\n        phase = 274.5 deg\n    } -> an\n"
	                                               "    for k in 0 .. 39 : tholos.pose(an) {\n        k = k 1\n    }\n");
	EXPECT_EQ (honest.fault.rfind ("primitive|", 0), 0u) << honest.fault;
	EXPECT_EQ (honest.subject, "tholos.anneau");
	EXPECT_NE (honest.fault.find ("plinthes qui se recouvriraient"), std::string::npos) << honest.fault;
	EXPECT_EQ (honest.sink.Parts ().size (), 0u);
}

// Une phase est reduite a [0, 360) par fmod, exact : 1e20 = 280 (mod 360)
// donne les axes de la phase 280, au bit pres.
TEST (TEST_cgarchi_tholos_grammar, a_huge_phase_gives_the_axes_of_its_reduced_phase)
{
	const auto derive = [] (const char *phase) {
		return DeriveBody (std::string (kColumnBody) + "    tholos.anneau(co) {\n        rayon = 4.3 m\n        colonnes = 12 1\n        phase = " + phase +
		                   " deg\n    } -> an\n    for k in 0 .. an.colonnes - 1 : tholos.pose(an) {\n        k = k 1\n    }\n");
	};
	const Derivation huge = derive ("1e20"), reduced = derive ("280");
	ASSERT_EQ (huge.fault, "");
	ASSERT_EQ (reduced.fault, "");
	ASSERT_EQ (huge.sink.Parts ().size (), 12u);
	ASSERT_EQ (reduced.sink.Parts ().size (), 12u);
	for (std::size_t part = 0; part < 12; ++part)
	{
		SCOPED_TRACE (part);
		EXPECT_EQ (PartPositions (huge.sink, part), PartPositions (reduced.sink, part));
	}
	// Deux colonnes distinctes : la phase reduite separe les axes.
	EXPECT_NE (PartPositions (huge.sink, 0), PartPositions (huge.sink, 1));
}

// Limites documentees (TH-13) : chaque cas se derive sans faute.
TEST (TEST_cgarchi_tholos_grammar, th13_what_the_ring_does_not_detect)
{
	const std::string column = kColumnBody, ring = column + kRingBody;
	const auto anneau = [] (const char *name, const char *columns, const char *phase) {
		return std::string ("    tholos.anneau(co) {\n        rayon = 4.3 m\n        colonnes = ") + columns + " 1\n        phase = " + phase + " deg\n    } -> " +
		       name + "\n";
	};
	const auto poses = [] (const char *name) {
		return std::string ("    for k in 0 .. ") + name + ".colonnes - 1 : tholos.pose(" + name + ") {\n        k = k 1\n    }\n";
	};

	// k repete : deux colonnes confondues.
	const Derivation repeated = DeriveBody (ring + "    tholos.pose(an) {\n        k = 0 1\n    }\n    tholos.pose(an) {\n        k = 0 1\n    }\n");
	EXPECT_EQ (repeated.fault, "");
	EXPECT_EQ (repeated.sink.Parts ().size (), 2u);

	// k omis : 11 colonnes sur 12.
	const Derivation missing = DeriveBody (ring + "    for k in 0 .. 10 : tholos.pose(an) {\n        k = k 1\n    }\n");
	EXPECT_EQ (missing.fault, "");
	EXPECT_EQ (missing.sink.Parts ().size (), 11u);

	// Deux anneaux de 16 au meme rayon, decales d'un demi-pas : 32 plinthes,
	// voisines recouvertes (n = 17 deja refuse a ce rayon), chaque anneau seul
	// est libre.
	const Derivation superposed = DeriveBody (column + anneau ("a1", "16", "0") + anneau ("a2", "16", "11.25") + poses ("a1") + poses ("a2"));
	EXPECT_EQ (superposed.fault, "");
	EXPECT_EQ (superposed.sink.Parts ().size (), 32u);

	// Revolution sur un autre anneau que celui des poses : la grille n'est
	// controlee que pour l'anneau de la revolution. b (5 colonnes, phase
	// 270 + 180 / 5 = 306, segments 64 : N = 80, 306 x 80 / 360 = 68) passe ;
	// les axes de a (11.25 + 22.5 k) tombent a 2.5 + 5 k pas de la grille.
	const Derivation other = DeriveBody (column + anneau ("a", "16", "11.25") + anneau ("b", "5", "306") +
	                                     "    tholos.revolution(b, \"marbre\") {\n        section = polygone u [0, 5, 5, 0] h [-0.5, -0.5, 0, 0] m\n"
	                                     "        segments = 64 1\n    }\n" +
	                                     poses ("a"));
	EXPECT_EQ (other.fault, "");
	EXPECT_EQ (other.sink.Parts ().size (), 17u);
}

// Faute de la derivation imbriquee de la colonne : refus du constructeur, pas
// faute de la grammaire de colonne.
TEST (TEST_cgarchi_tholos_grammar, a_column_build_failure_is_a_refusal_of_the_constructor)
{
	const sg::TholosColumnBuilder failing = [] (const ClassicalColumnSettings &, cl::ColumnProfile *) -> std::unique_ptr<Mesh> {
		throw sg::GrammarError (sg::ErrorCategory::Evaluation, "", "essai:colonne.grammar", {3, 4}, "panne");
	};
	const auto grammar = LoadWith (std::string (sg::TholosGrammarText ()).c_str (), sg::TholosLibrary (failing));
	const Derivation r = DeriveWith (grammar, {});
	Report ("refus.construction", r.fault);
	EXPECT_EQ (r.fault.rfind ("primitive|", 0), 0u) << r.fault;
	EXPECT_EQ (r.subject, "tholos.colonne");
	EXPECT_NE (r.fault.find ("panne"), std::string::npos) << r.fault;
}

TEST (TEST_cgarchi_tholos_grammar, corinthian_monoptere_derives)
{
	const Derivation r = DeriveTholos ({{"ordre", "corinthien"}, {"d", "1"}});
	Report ("corinthien.fault", r.fault.empty () ? "aucune" : r.fault);
	ASSERT_EQ (r.fault, "");
	EXPECT_EQ (r.sink.Parts ().size (), 23u);
}
