// Tholos, jalon H5 : periptere (src/cgarchi/docs/tholos_grammar_feasibility.md,
// paragraphe 5 ; tholos_grammar_implementation.md, par. 10).
//
//   (1) deambulatoire, de la plinthe au mur : 10 d - 2 demiPlinthe - 6 d =
//       47/18 d a 1e-5 pres (la fiche donne 2,625 d avec une plinthe de
//       1 3/8 d ; celle de Vignole fait 25/18 d, TO-1) ;
//   (2) hauteur libre (sol a l'intrados de la coupole) / diametre interieur =
//       2,02 a 0,01 pres (controle de la fiche 9.5) ;
//   (3) baie : largeur mesuree au nu exterieur et au nu interieur, egale ;
//       jambages paralleles et verticaux ; hauteur 5/7 du sol au plafond
//       (7 1/2 d) ; aucune face dans l'ouverture ;
//   (4) ValidateMesh sans defaut sur le mur, le tambour, la coupole, le toit
//       et toutes les autres pieces de revolution ;
//   (5) invariance C_n de tout le periptere sauf le mur a baie, qui ne l'est
//       pas (exclusion nommee) ;
//   pieces dans l'ordre TH-24 ; garde de type et nombres de la fiche (TH-20) ;
//   dos plan de l'entablement (TO-5) ; plafond, toit, tambour (TH-22, TO-11) ;
//   refus de TholosWallMesh et des terminaux tholos.mur et tholos.tambour.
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
#include <cgarchi/classical_tholos.h>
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
using Point = std::array<double, 3>;

std::string Real (double x)
{
	char buffer[64];
	std::snprintf (buffer, sizeof buffer, "%.*g", std::numeric_limits<double>::max_digits10, x);
	return buffer;
}

void Report (const std::string &name, double value)
{
	std::cout << "[ H5 ] " << name << " = " << Real (value) << "\n";
	::testing::Test::RecordProperty (name, Real (value));
}

void Report (const std::string &name, const std::string &value)
{
	std::cout << "[ H5 ] " << name << " = " << value << "\n";
	::testing::Test::RecordProperty (name, value);
}

struct Derivation
{
	sg::MeshSink sink;
	std::string  fault;      // "" sans faute ; "<categorie>|<what>" sinon
	std::string  subject;
};

Derivation DeriveWith (const std::shared_ptr<const sg::GrammarTree> &grammar, const sg::GrammarParameters &parameters)
{
	Derivation r;
	try
	{
		const sg::Instance instance = sg::Instantiate (grammar, parameters);
		sg::Derive (instance, r.sink);
	}
	catch (const sg::GrammarError &e)
	{
		r.fault = std::string (sg::CategoryId (e.Category ())) + "|" + e.what ();
		r.subject = e.Subject ();
	}
	return r;
}

Derivation DerivePeriptere (sg::GrammarParameters parameters)
{
	parameters["type"] = "periptere";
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

std::vector<std::array<unsigned, 3>> PartFaces (const sg::MeshSink &sink, std::size_t part)
{
	const sg::MeshPart &p = sink.Parts ().at (part);
	std::vector<std::array<unsigned, 3>> faces (p.faceCount);
	for (unsigned f = 0; f < p.faceCount; ++f)
		for (unsigned k = 0; k < 3; ++k)
			faces[f][k] = sink.Faces ()[3 * (p.firstFace + f) + k] - p.firstVertex;
	return faces;
}

std::unique_ptr<Mesh> PartMesh (const sg::MeshSink &sink, std::size_t part)
{
	return cl::MakeTriangleMesh (PartPositions (sink, part), PartFaces (sink, part));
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

Range Radii (const std::vector<Point> &v)
{
	Range r;
	for (const Point &p : v)
		r.Add (std::hypot (p[0], p[1]));
	return r;
}

// Rayons des sommets a la cote z exactement.
Range RadiiAt (const std::vector<Point> &v, double z)
{
	Range r;
	for (const Point &p : v)
		if (p[2] == z)
			r.Add (std::hypot (p[0], p[1]));
	return r;
}

// Indices des pieces du periptere (TH-24), `steps` marches et `n` colonnes.
struct Layout
{
	std::size_t stylobate, firstColumn, entablature, wall, ceiling, roof, drum, dome, socle, fleuron, count;

	Layout (int steps, int n)
	{
		stylobate = static_cast<std::size_t> (steps);
		firstColumn = stylobate + 1;
		entablature = firstColumn + static_cast<std::size_t> (n);
		wall = entablature + 1;
		ceiling = wall + 1;
		roof = ceiling + 1;
		drum = roof + 1;
		dome = drum + 1;
		socle = dome + 1;
		fleuron = socle + 1;
		count = fleuron + 1;
	}
};

// Plus grande distance d'un sommet de `v`, tourne de `angle` radians autour de
// Z, au sommet le plus proche de `v` (grille de pas `cell`, voisinage 3 x 3 x
// 3 : exact pour les distances < cell ; infini au-dela).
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

// Baie d'un mur : repere x' (le long des jambages, tangentiel) et y' (axe de
// la baie), lus sur les sommets du mur. La rangee du pied (z = zFoot) n'a pas
// de sommet dans la baie : de chaque cote de l'axe, le sommet du pied le plus
// proche de l'axe, sur chaque cercle, est un pied de jambage.
struct Bay
{
	double outerPlus = 0.0, outerMinus = 0.0, innerPlus = 0.0, innerMinus = 0.0;   // x' des pieds de jambage
	double lintel = 0.0;                                                            // z de la rangee du linteau
	int    jambVertices = 0;   // sommets aux x' des pieds de jambage, du pied au linteau (8 attendus)
};

Bay MeasureBay (const std::vector<Point> &v, double alpha, double rIn, double rOut, double zFoot, double zTop)
{
	const double ux = std::cos (alpha), uy = std::sin (alpha), tx = -uy, ty = ux;
	Bay b;
	b.outerPlus = b.innerPlus = std::numeric_limits<double>::infinity ();
	b.outerMinus = b.innerMinus = -std::numeric_limits<double>::infinity ();
	b.lintel = std::numeric_limits<double>::infinity ();
	for (const Point &p : v)
		if (p[2] != zFoot && p[2] != zTop)
			b.lintel = std::min (b.lintel, p[2]);
	for (const Point &p : v)
	{
		if (p[2] != zFoot)
			continue;
		const double along = p[0] * ux + p[1] * uy, across = p[0] * tx + p[1] * ty;
		if (along <= 0.0)
			continue;
		const bool outer = std::fabs (std::hypot (p[0], p[1]) - rOut) < std::fabs (std::hypot (p[0], p[1]) - rIn);
		if (across >= 0.0)
			(outer ? b.outerPlus : b.innerPlus) = std::min (outer ? b.outerPlus : b.innerPlus, across);
		else
			(outer ? b.outerMinus : b.innerMinus) = std::max (outer ? b.outerMinus : b.innerMinus, across);
	}
	for (const Point &p : v)
	{
		if (p[2] != zFoot && p[2] != b.lintel)
			continue;
		const double along = p[0] * ux + p[1] * uy, across = p[0] * tx + p[1] * ty;
		if (along <= 0.0)
			continue;
		for (const double x : {b.outerPlus, b.outerMinus, b.innerPlus, b.innerMinus})
			if (across == x)
			{
				++b.jambVertices;
				break;
			}
	}
	return b;
}

// Faces du mur dont le centre de gravite est dans l'ouverture : |x'| <
// largeur / 2, y' > 0, pied < z < linteau, entre les deux cercles.
int FacesInOpening (const std::vector<Point> &v, const std::vector<std::array<unsigned, 3>> &faces, double alpha,
                    double halfWidth, double rIn, double rOut, double zFoot, double zLintel)
{
	const double ux = std::cos (alpha), uy = std::sin (alpha), tx = -uy, ty = ux;
	int count = 0;
	for (const std::array<unsigned, 3> &f : faces)
	{
		Point c {0.0, 0.0, 0.0};
		for (const unsigned i : f)
			for (int k = 0; k < 3; ++k)
				c[k] += v[i][k] / 3.0;
		const double along = c[0] * ux + c[1] * uy, across = c[0] * tx + c[1] * ty, r = std::hypot (c[0], c[1]);
		const double eps = 1e-6;
		if (along > 0.0 && std::fabs (across) < halfWidth - eps && c[2] > zFoot + eps && c[2] < zLintel - eps && r > rIn + eps &&
		    r < rOut - eps)
			++count;
	}
	return count;
}

// Aire en plan de { rIn < r < rOut, |x'| < a, y' > 0 } : bande de la baie.
double BayPlanArea (double rIn, double rOut, double a)
{
	const auto chordIntegral = [a] (double r) { return a * std::sqrt (r * r - a * a) + r * r * std::asin (a / r); };
	return chordIntegral (rOut) - chordIntegral (rIn);
}

std::shared_ptr<const sg::GrammarTree> LoadWith (const std::string &text)
{
	auto registry = std::make_shared<sg::LibraryRegistry> ();
	registry->Add (sg::TholosLibrary ());
	return sg::LoadGrammar (text, "essai:tholos.grammar", registry);
}

// Colonne d'elancement 1 (haut a 9 d), 20 colonnes au rayon 9,3 m (d = 1),
// entablement dos plan a 64 segments, puis `tail`.
std::string PeriptereHead (const std::string &phase, const std::string &tail)
{
	return "grammar essai-periptere/v2\nuses tholos\naxiom A\nA --> {\n"
	       "    tholos.colonne(\"ionique\") {\n        module = 0.5 m\n        elancement = 1 ratio\n    } -> co\n"
	       "    tholos.anneau(co) {\n        rayon = 9.3 m\n        colonnes = 20 1\n        phase = " +
	       phase +
	       " deg\n    } -> an\n"
	       "    tholos.entablement(an, \"dos_plan\") {\n        segments = 64 1\n    } -> en\n" +
	       tail + "}\n";
}

std::string WallCall (const std::string &exterieur, const std::string &hauteurBaie, const std::string &placement = "")
{
	return "    tholos.mur(en) {\n        interieur = 5 m\n        exterieur = " + exterieur +
	       " m\n        pied = 0 m\n        largeurBaie = 3 m\n        hauteurBaie = " + hauteurBaie +
	       " m\n        angleBaie = 270 deg\n        segments = 64 1\n    }" + placement + " -> mu\n";
}

// Colonne d'elancement 1, 12 colonnes au rayon 4,3 m, entablement symetrique a
// `segments` segments (64 : N = 96), sans accolade fermante.
std::string SymmetricHead (const std::string &segments = "64")
{
	return "grammar essai-mur/v2\nuses tholos\naxiom A\nA --> {\n"
	       "    tholos.colonne(\"ionique\") {\n        module = 0.5 m\n        elancement = 1 ratio\n    } -> co\n"
	       "    tholos.anneau(co) {\n        rayon = 4.3 m\n        colonnes = 12 1\n        phase = 285 deg\n    } -> an\n"
	       "    tholos.entablement(an, \"symetrique\") {\n        segments = " +
	       segments + " 1\n    } -> en\n";
}

// Distance de l'axe au polygone convexe `polygon` (sommets tries par angle)
// dans la direction de (x, y) : intersection avec l'arete qui l'encadre.
double PolygonRadius (const std::vector<std::array<double, 2>> &polygon, double x, double y)
{
	const double psi = std::atan2 (y, x);
	for (std::size_t i = 0; i < polygon.size (); ++i)
	{
		const std::array<double, 2> &a = polygon[i], &b = polygon[(i + 1) % polygon.size ()];
		const double ca = a[0] * y - a[1] * x, cb = b[0] * y - b[1] * x;   // cotes de a et b par rapport a la direction
		if ((ca >= 0.0 && cb <= 0.0) && (a[0] * x + a[1] * y > 0.0))
		{
			const double ex = b[0] - a[0], ey = b[1] - a[1];
			return (a[0] * ey - a[1] * ex) / (std::cos (psi) * ey - std::sin (psi) * ex);
		}
	}
	return std::numeric_limits<double>::quiet_NaN ();
}

// Plus petite distance de l'axe aux aretes du polygone `polygon`.
double PolygonApothem (const std::vector<std::array<double, 2>> &polygon)
{
	double apothem = std::numeric_limits<double>::infinity ();
	for (std::size_t i = 0; i < polygon.size (); ++i)
	{
		const std::array<double, 2> &a = polygon[i], &b = polygon[(i + 1) % polygon.size ()];
		apothem = std::min (apothem, std::fabs (a[0] * b[1] - a[1] * b[0]) / std::hypot (b[0] - a[0], b[1] - a[1]));
	}
	return apothem;
}

} // namespace

// ---------------------------------------------------------------------------
// Pieces (TH-24) et faces
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_periptere, default_periptere_has_31_pieces_in_the_th24_order)
{
	const Derivation r = DerivePeriptere ({});
	ASSERT_EQ (r.fault, "");
	const std::vector<sg::MeshPart> &parts = r.sink.Parts ();
	const Layout l (2, 20);
	Report ("pieces.default", static_cast<double> (parts.size ()));
	Report ("faces.default", static_cast<double> (r.sink.FaceCount ()));
	Report ("vertices.default", static_cast<double> (r.sink.VertexCount ()));
	ASSERT_EQ (parts.size (), 31u);
	ASSERT_EQ (l.count, 31u);
	for (std::size_t i = 0; i <= l.stylobate; ++i)
		EXPECT_EQ (parts[i].terminal, "tholos.revolution") << "piece " << i;
	for (std::size_t i = l.firstColumn; i < l.entablature; ++i)
		EXPECT_EQ (parts[i].terminal, "tholos.pose") << "piece " << i;
	EXPECT_EQ (parts[l.entablature].terminal, "tholos.entablement");
	EXPECT_EQ (parts[l.wall].terminal, "tholos.mur");
	EXPECT_EQ (parts[l.ceiling].terminal, "tholos.revolution");
	EXPECT_EQ (parts[l.roof].terminal, "tholos.revolution");
	EXPECT_EQ (parts[l.drum].terminal, "tholos.tambour");
	EXPECT_EQ (parts[l.dome].terminal, "tholos.coupole");
	EXPECT_EQ (parts[l.socle].terminal, "tholos.revolution");
	EXPECT_EQ (parts[l.fleuron].terminal, "tholos.revolution");
	// Predictions (par. 4) : N = 400 ; d = 0,444.
	EXPECT_EQ (r.sink.FaceCount (), 554264u);
	EXPECT_EQ (r.sink.VertexCount (), 277264u);
	EXPECT_EQ (parts[l.entablature].faceCount, 30400u);
	EXPECT_EQ (parts[l.wall].faceCount, 4664u);
	EXPECT_EQ (parts[l.wall].vertexCount, 2332u);
	EXPECT_EQ (parts[l.ceiling].faceCount, 3200u);
	EXPECT_EQ (parts[l.roof].faceCount, 2400u);
	EXPECT_EQ (parts[l.drum].faceCount, 3200u);
	EXPECT_EQ (parts[l.dome].faceCount, 160000u);
}

TEST (TEST_cgarchi_tholos_periptere, piece_count_is_steps_plus_columns_plus_nine)
{
	struct Case
	{
		const char *marches, *colonnes;
		std::size_t pieces;
	};
	for (const Case &c : {Case {"0", "20", 29}, Case {"3", "20", 32}, Case {"2", "24", 35}, Case {"1", "16", 26}})
	{
		SCOPED_TRACE (std::string ("marches = ") + c.marches + ", colonnes = " + c.colonnes);
		const Derivation r = DerivePeriptere ({{"marches", c.marches}, {"colonnes", c.colonnes}, {"d", "1"}});
		ASSERT_EQ (r.fault, "");
		Report (std::string ("pieces.m") + c.marches + ".n" + c.colonnes, static_cast<double> (r.sink.Parts ().size ()));
		EXPECT_EQ (r.sink.Parts ().size (), c.pieces);
	}
}

// ---------------------------------------------------------------------------
// TH-20 : garde de type ; 0 designe le nombre de colonnes et le giron de la
// fiche pour le type
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_periptere, th20_zero_columns_and_tread_take_the_numbers_of_the_fiche_for_the_type)
{
	struct Case
	{
		const char *type, *colonnes, *giron;
		std::size_t pieces;
		double groundRadius;   // en d, marche du bas
	};
	const Case cases[] = {
		{"periptere", "0", "0", 31, 10.0 + 2.0 * 10.0 / 9.0},
		{"periptere", "24", "1.6666666666666667", 35, 10.0 + 2.0 * 5.0 / 3.0},
		{"monoptere", "0", "0", 23, 5.0 + 2.0 * 5.0 / 3.0},
		{"monoptere", "16", "1.1111111111111112", 27, 5.0 + 2.0 * 10.0 / 9.0},
	};
	for (const Case &c : cases)
	{
		SCOPED_TRACE (std::string (c.type) + ", colonnes = " + c.colonnes + ", giron = " + c.giron);
		const Derivation r =
		    DeriveWith (sg::TholosGrammar (), {{"type", c.type}, {"colonnes", c.colonnes}, {"giron", c.giron}, {"d", "1"}});
		ASSERT_EQ (r.fault, "");
		EXPECT_EQ (r.sink.Parts ().size (), c.pieces);
		const std::vector<Point> ground = PartPositions (r.sink, 0);
		const Range z = ZRange (ground);
		EXPECT_NEAR (z.lo, -1.5, 1e-6);
		EXPECT_NEAR (Radii (ground).hi, c.groundRadius, 2e-6);
	}
}

TEST (TEST_cgarchi_tholos_periptere, th20_column_and_tread_values_below_their_floor_are_refused)
{
	struct Case
	{
		const char *name, *value, *subject;
	};
	for (const Case &c : {Case {"colonnes", "3", "colonnes"}, Case {"giron", "0.05", "giron"}})
	{
		SCOPED_TRACE (c.name);
		const Derivation r = DerivePeriptere ({{c.name, c.value}});
		Report (std::string ("refus.") + c.name, r.fault);
		EXPECT_EQ (r.fault.rfind ("contrainte|", 0), 0u) << r.fault;
		EXPECT_EQ (r.subject, c.subject);
		EXPECT_EQ (r.sink.Parts ().size (), 0u);
	}
	const Derivation tooMany = DerivePeriptere ({{"colonnes", "65"}});
	EXPECT_EQ (tooMany.fault.rfind ("parametre-domaine|", 0), 0u) << tooMany.fault;
}

// ---------------------------------------------------------------------------
// (1) Deambulatoire
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_periptere, c1_ambulatory_from_the_plinths_to_the_wall_is_47_18_d)
{
	const Derivation r = DerivePeriptere ({{"d", "1"}});
	ASSERT_EQ (r.fault, "");
	const Layout l (2, 20);
	double plinths = std::numeric_limits<double>::infinity ();
	for (int k = 0; k < 20; ++k)
	{
		const double t = (270.0 + 180.0 / 20 + 360.0 * k / 20) * kPi / 180.0;
		const double ux = std::cos (t), uy = std::sin (t);
		for (const Point &p : PartPositions (r.sink, l.firstColumn + static_cast<std::size_t> (k)))
			if (p[2] < 0.05)
				plinths = std::min (plinths, p[0] * ux + p[1] * uy);
	}
	const Range wall = Radii (PartPositions (r.sink, l.wall));
	const double ambulatory = plinths - wall.hi;
	Report ("c1.plinth_inner_side", plinths);
	Report ("c1.wall_outer", wall.hi);
	Report ("c1.wall_inner", wall.lo);
	Report ("c1.ambulatory", ambulatory);
	Report ("c1.ambulatory_minus_fiche_2_625", ambulatory - 2.625);
	EXPECT_NEAR (wall.hi, 6.0, 1e-6);
	EXPECT_NEAR (wall.lo, 5.0, 1e-6);
	EXPECT_NEAR (ambulatory, 47.0 / 18.0, 1e-5);
}

// ---------------------------------------------------------------------------
// (2) Hauteur libre / diametre interieur ; tambour et coupole
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_periptere, c2_free_height_over_inner_diameter_is_2_02)
{
	const Derivation r = DerivePeriptere ({{"d", "1"}});
	ASSERT_EQ (r.fault, "");
	const Layout l (2, 20);
	const double floor = ZRange (PartPositions (r.sink, l.stylobate)).hi;
	const std::vector<Point> dome = PartPositions (r.sink, l.dome);
	Range apex;
	for (const Point &p : dome)
		if (p[0] == 0.0 && p[1] == 0.0)
			apex.Add (p[2]);
	const double diameter = 2.0 * Radii (PartPositions (r.sink, l.wall)).lo;
	const double ratio = (apex.lo - floor) / diameter;
	Report ("c2.floor", floor);
	Report ("c2.intrados_apex", apex.lo);
	Report ("c2.extrados_apex", apex.hi);
	Report ("c2.inner_diameter", diameter);
	Report ("c2.ratio", ratio);
	EXPECT_EQ (floor, 0.0);
	EXPECT_NEAR (ratio, 2.02, 0.01);
	EXPECT_NEAR (apex.lo, 19.0 + kEntablatureHeight, 2e-6);
	EXPECT_NEAR (apex.hi, 20.0 + kEntablatureHeight, 2e-6);
}

// Le tambour prolonge le mur au-dessus de l'entablement, haut de D / 2 - 6 d
// = 4 d ; la coupole repose sur son dessus (meme float).
TEST (TEST_cgarchi_tholos_periptere, drum_extends_the_wall_and_carries_the_dome)
{
	const Derivation r = DerivePeriptere ({{"d", "1"}});
	ASSERT_EQ (r.fault, "");
	const Layout l (2, 20);
	const Range entablature = ZRange (PartPositions (r.sink, l.entablature));
	const std::vector<Point> wall = PartPositions (r.sink, l.wall), drum = PartPositions (r.sink, l.drum),
	                         dome = PartPositions (r.sink, l.dome);
	const Range wallZ = ZRange (wall), drumZ = ZRange (drum), domeZ = ZRange (dome);
	Report ("drum.foot", drumZ.lo);
	Report ("drum.top", drumZ.hi);
	EXPECT_EQ (wallZ.lo, 0.0);
	EXPECT_EQ (wallZ.hi, entablature.hi);
	EXPECT_EQ (drumZ.lo, entablature.hi);
	EXPECT_NEAR (drumZ.hi - drumZ.lo, 4.0, 2e-6);
	EXPECT_EQ (domeZ.lo, drumZ.hi);
	const Range drumR = Radii (drum), baseR = RadiiAt (dome, domeZ.lo);
	EXPECT_NEAR (drumR.lo, 5.0, 1e-6);
	EXPECT_NEAR (drumR.hi, 6.0, 1e-6);
	EXPECT_NEAR (baseR.lo, 5.0, 1e-6);
	EXPECT_NEAR (baseR.hi, 6.0, 1e-6);
	const Range socle = ZRange (PartPositions (r.sink, l.socle));
	EXPECT_NEAR (socle.hi - domeZ.hi, 1.0 / 3.0, 2e-6);
	EXPECT_EQ (ZRange (PartPositions (r.sink, l.fleuron)).lo, socle.hi);
}

// ---------------------------------------------------------------------------
// (3) Baie
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_periptere, c3_bay_is_as_wide_at_both_faces_and_five_sevenths_of_the_ceiling_height)
{
	const Derivation r = DerivePeriptere ({{"d", "1"}});
	ASSERT_EQ (r.fault, "");
	const Layout l (2, 20);
	const std::vector<Point> wall = PartPositions (r.sink, l.wall);
	const Range z = ZRange (wall);
	const double alpha = 1.5 * kPi;
	const Bay b = MeasureBay (wall, alpha, 5.0, 6.0, z.lo, z.hi);
	const double outerWidth = b.outerPlus - b.outerMinus, innerWidth = b.innerPlus - b.innerMinus;
	const double ceiling = ZRange (PartPositions (r.sink, l.ceiling)).lo;
	Report ("c3.outer_width", outerWidth);
	Report ("c3.inner_width", innerWidth);
	Report ("c3.height", b.lintel - z.lo);
	Report ("c3.ceiling", ceiling);
	Report ("c3.jamb_vertices", b.jambVertices);
	EXPECT_NEAR (outerWidth, 3.0, 2e-6);
	EXPECT_NEAR (innerWidth, 3.0, 2e-6);
	EXPECT_NEAR (outerWidth, innerWidth, 1e-6);
	// Jambages paralleles : meme x' sur les deux cercles, de chaque cote.
	EXPECT_NEAR (b.outerPlus, b.innerPlus, 1e-6);
	EXPECT_NEAR (b.outerMinus, b.innerMinus, 1e-6);
	EXPECT_NEAR (b.outerPlus, -b.outerMinus, 1e-6);
	// Jambages verticaux : les quatre pieds se retrouvent a la rangee du
	// linteau, au meme x'.
	EXPECT_EQ (b.jambVertices, 8);
	EXPECT_NEAR (b.lintel - z.lo, 7.5, 2e-6);
	EXPECT_NEAR (b.lintel - z.lo, 5.0 / 7.0 * ceiling, 2e-6);
	EXPECT_NEAR (ceiling, 10.5, 1e-6);
	EXPECT_EQ (FacesInOpening (wall, PartFaces (r.sink, l.wall), alpha, outerWidth / 2.0, 5.0, 6.0, z.lo, b.lintel), 0);
}

// ---------------------------------------------------------------------------
// (4) ValidateMesh
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_periptere, c4_every_piece_but_the_columns_is_a_valid_closed_solid)
{
	const Derivation r = DerivePeriptere ({{"d", "1"}});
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
	Report ("c4.pieces", checked);
	EXPECT_EQ (checked, 11);
}

// Mur seul, sur des grilles et des baies hors de la grammaire livree : baie
// sur un angle de la grille ou non, etroite, presque aussi large que le
// diametre interieur, basse ou presque aussi haute que le mur ; bords de la
// baie sur des angles de la grille du nu interieur (N = 8, largeur
// 10 sin 45 deg ; N = 400, largeur 10 sin 18 deg), ou un sommet de la grille
// garde a cote d'un bord serait confondu avec lui. Volume : anneau polygonal
// moins la bande de la baie, a 1e-3 pres (facettes).
TEST (TEST_cgarchi_tholos_periptere, c4_the_wall_is_a_valid_closed_solid_of_genus_one_on_any_grid)
{
	struct Case
	{
		int    n;
		double angleDeg, width, height;
	};
	const Case cases[] = {{400, 270.0, 3.0, 7.5},
	                      {80, 270.0, 3.0, 7.5},
	                      {8, 270.0, 3.0, 7.5},
	                      {400, 37.3, 3.0, 7.5},
	                      {400, 0.0, 0.01, 7.5},
	                      {64, 359.95, 9.9, 0.001},
	                      {4160, 270.0, 3.0, 11.18},
	                      {96, 123.0, 6.0, 5.0},
	                      {8, 0.0, 10.0 * std::sin (kPi / 4.0), 7.5},
	                      {400, 90.0, 10.0 * std::sin (kPi / 10.0), 7.5}};
	for (const Case &c : cases)
	{
		SCOPED_TRACE ("N = " + std::to_string (c.n) + ", angle = " + Real (c.angleDeg) + ", largeur = " + Real (c.width) +
		              ", hauteur = " + Real (c.height));
		cl::TholosWallSettings s;
		s.innerRadius = 5.0;
		s.outerRadius = 6.0;
		s.foot = 0.0;
		s.top = 11.184523;
		s.bayWidth = c.width;
		s.bayHeight = c.height;
		s.bayAngle = c.angleDeg * kPi / 180.0;
		s.fullTurnSegments = c.n;
		const std::unique_ptr<Mesh> mesh = cl::TholosWallMesh (s);
		MeshValidationOptions options;
		options.expectedComponents = 1;
		const MeshValidationReport report = ValidateMesh (*mesh, options);
		EXPECT_EQ (Defects (report), "");
		EXPECT_TRUE (report.IsValid ());
		const long euler = static_cast<long> (mesh->GetNVertices ()) - 3 * static_cast<long> (mesh->GetNFaces ()) / 2 +
		                   static_cast<long> (mesh->GetNFaces ());
		EXPECT_EQ (euler, 0);
		const double h = 2.0 * kPi / c.n;
		const double polygon = c.n * std::sin (h) / 2.0 * (36.0 - 25.0) * s.top;
		const double expected = polygon - BayPlanArea (5.0, 6.0, c.width / 2.0) * c.height;
		Report ("c4.wall.N" + std::to_string (c.n) + ".a" + Real (c.angleDeg) + ".volume_relative_error",
		        report.signedVolume / expected - 1.0);
		if (c.n >= 80)
			EXPECT_NEAR (report.signedVolume / expected, 1.0, 1e-3) << report.signedVolume << " / " << expected;
		else
			EXPECT_GT (report.signedVolume, 0.0);
		const std::vector<Point> v = MeshPositions (*mesh);
		const Bay b = MeasureBay (v, s.bayAngle, 5.0, 6.0, 0.0, s.top);
		EXPECT_NEAR (b.outerPlus - b.outerMinus, c.width, 2e-6);
		EXPECT_NEAR (b.innerPlus - b.innerMinus, c.width, 2e-6);
		EXPECT_EQ (b.jambVertices, 8);
		EXPECT_NEAR (b.lintel, c.height, 2e-6);
		std::vector<std::array<unsigned, 3>> faces (mesh->GetNFaces ());
		for (unsigned f = 0; f < mesh->GetNFaces (); ++f)
			for (unsigned k = 0; k < 3; ++k)
				faces[f][k] = static_cast<unsigned> (mesh->GetFaceVertex (f, k));
		EXPECT_EQ (FacesInOpening (v, faces, s.bayAngle, c.width / 2.0, 5.0, 6.0, 0.0, b.lintel), 0);
	}
}

// ---------------------------------------------------------------------------
// (5) Invariance C_n, sauf le mur a baie
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_periptere, c5_everything_but_the_bay_wall_is_invariant_under_a_turn_of_360_over_n)
{
	struct Case
	{
		const char *colonnes, *segments;
	};
	for (const Case &c : {Case {"20", "384"}, Case {"5", "64"}})
	{
		SCOPED_TRACE (std::string ("colonnes = ") + c.colonnes + ", segments = " + c.segments);
		const Derivation r = DerivePeriptere ({{"d", "1"}, {"colonnes", c.colonnes}, {"segments", c.segments}});
		ASSERT_EQ (r.fault, "");
		const int n = std::stoi (c.colonnes);
		const Layout l (2, n);
		std::vector<Point> all;
		for (std::size_t i = 0; i < r.sink.Parts ().size (); ++i)
			if (i != l.wall)
				for (const Point &p : PartPositions (r.sink, i))
					all.push_back (p);
		const double gap = WorstRotationGap (all, 2.0 * kPi / n, 1e-3);
		const double wallGap = WorstRotationGap (PartPositions (r.sink, l.wall), 2.0 * kPi / n, 1e-3);
		Report (std::string ("c5.worst_gap.n") + c.colonnes, gap);
		Report (std::string ("c5.wall_gap.n") + c.colonnes, wallGap);
		EXPECT_LE (gap, 1e-5);
		EXPECT_GT (wallGap, 1e-3);
	}
}

// ---------------------------------------------------------------------------
// Dos plan (TO-5), plafond et toit (TO-11)
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_periptere, flat_back_section_keeps_the_outer_face_and_a_vertical_back_at_the_soffit)
{
	cl::TholosEntablatureSettings s;
	s.axisRadius = 9.3;
	s.shaftTopRadius = 0.42;
	s.foot = 10.0;
	const std::vector<cl::SectionPoint> symmetric = cl::TholosEntablatureSection (s);
	s.face = cl::TholosEntablatureFace::FlatBack;
	const std::vector<cl::SectionPoint> flat = cl::TholosEntablatureSection (s);
	Report ("dos_plan.vertices", static_cast<double> (flat.size ()));
	ASSERT_EQ (symmetric.size (), 72u);
	ASSERT_EQ (flat.size (), 38u);
	for (std::size_t i = 0; i < 36; ++i)
	{
		EXPECT_EQ (flat[i][0], symmetric[i][0]) << i;
		EXPECT_EQ (flat[i][1], symmetric[i][1]) << i;
	}
	const double back = symmetric.back ()[0];
	EXPECT_EQ (flat[36][0], back);
	EXPECT_EQ (flat[37][0], back);
	EXPECT_EQ (flat[36][1], symmetric[35][1]);
	EXPECT_EQ (flat[37][1], symmetric[0][1]);
	EXPECT_NEAR (back, 9.3 - 0.42, 1e-9);
	for (const cl::SectionPoint &p : flat)
		EXPECT_GE (p[0], back);
}

TEST (TEST_cgarchi_tholos_periptere, flat_back_refuses_only_a_back_on_the_axis)
{
	cl::TholosEntablatureSettings s;
	s.axisRadius = 0.5;
	s.shaftTopRadius = 0.42;
	s.face = cl::TholosEntablatureFace::FlatBack;
	// Le profil deborde l'axe en coupe symetrique (e_max > 0,5), pas en dos
	// plan.
	EXPECT_NO_THROW (cl::TholosEntablatureSection (s));
	s.face = cl::TholosEntablatureFace::Symmetric;
	EXPECT_THROW (cl::TholosEntablatureSection (s), std::invalid_argument);
	s.face = cl::TholosEntablatureFace::FlatBack;
	s.axisRadius = 0.42;
	try
	{
		cl::TholosEntablatureSection (s);
		ADD_FAILURE () << "dos plan sur l'axe accepte";
	}
	catch (const std::invalid_argument &e)
	{
		EXPECT_NE (std::string (e.what ()).find ("TholosEntablatureSection : face interieure sur l'axe"), std::string::npos)
		    << e.what ();
	}
}

TEST (TEST_cgarchi_tholos_periptere, ceiling_and_roof_close_the_portico)
{
	const Derivation r = DerivePeriptere ({{"d", "1"}});
	ASSERT_EQ (r.fault, "");
	const Layout l (2, 20);
	const std::vector<Point> entablature = PartPositions (r.sink, l.entablature);
	const Range eZ = ZRange (entablature), eR = Radii (entablature);
	const Range top = RadiiAt (entablature, eZ.hi);
	Report ("entablement.dessus_interieur", top.lo);
	Report ("entablement.dessus_exterieur", top.hi);
	// Dos plan : la face interieure est le cylindre du nu interieur de la
	// sous-face, du pied au dessus.
	EXPECT_EQ (RadiiAt (entablature, eZ.lo).lo, eR.lo);
	EXPECT_EQ (top.lo, eR.lo);
	EXPECT_NEAR (top.lo, 10.0 - 25.0 / 36.0 - 0.41902066, 1e-6);

	const std::vector<Point> ceiling = PartPositions (r.sink, l.ceiling);
	const Range cZ = ZRange (ceiling), cR = Radii (ceiling);
	EXPECT_NEAR (cZ.lo, 10.5, 1e-6);
	EXPECT_EQ (cZ.hi, eZ.hi);
	EXPECT_NEAR (cR.lo, 6.0, 1e-6);
	EXPECT_NEAR (cR.hi, eR.lo, 1e-6);

	const std::vector<Point> roof = PartPositions (r.sink, l.roof);
	const Range rZ = ZRange (roof), rR = Radii (roof);
	const double rise = rZ.hi - rZ.lo, run = rR.hi - rR.lo;
	Report ("toit.montee", rise);
	Report ("toit.pente", rise / run);
	EXPECT_EQ (rZ.lo, eZ.hi);
	EXPECT_NEAR (rR.hi, top.hi, 1e-6);
	EXPECT_NEAR (rR.lo, 6.0, 1e-6);
	EXPECT_NEAR (rise / run, 2.0 / 9.0, 1e-6);
	EXPECT_EQ (RadiiAt (roof, rZ.hi).lo, rR.lo);
}

// ---------------------------------------------------------------------------
// Refus
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_periptere, wall_mesh_refusals)
{
	cl::TholosWallSettings ok;
	ok.innerRadius = 5.0;
	ok.outerRadius = 6.0;
	ok.top = 11.0;
	ok.bayWidth = 3.0;
	ok.bayHeight = 7.5;
	ok.bayAngle = 1.5 * kPi;
	ok.fullTurnSegments = 64;
	const auto refusal = [] (const cl::TholosWallSettings &s) -> std::string {
		try
		{
			cl::TholosWallMesh (s);
		}
		catch (const std::invalid_argument &e)
		{
			return e.what ();
		}
		return "";
	};
	EXPECT_EQ (refusal (ok), "");
	struct Case
	{
		const char *name;
		cl::TholosWallSettings s;
		const char *motif;
	};
	std::vector<Case> cases;
	cl::TholosWallSettings s = ok;
	s.bayAngle = std::nan ("");
	cases.push_back ({"angle non fini", s, "TholosWallMesh : valeur non finie"});
	s = ok;
	s.innerRadius = 0.0;
	cases.push_back ({"rayon interieur nul", s, "TholosWallMesh : rayon interieur = 0 <= 0"});
	s = ok;
	s.outerRadius = 5.0;
	cases.push_back ({"rayons egaux", s, "TholosWallMesh : rayon exterieur = 5 <= rayon interieur = 5"});
	s = ok;
	s.top = 0.0;
	cases.push_back ({"dessus au pied", s, "TholosWallMesh : dessus = 0 <= pied = 0"});
	s = ok;
	s.bayWidth = 0.0;
	cases.push_back ({"baie de largeur nulle", s, "TholosWallMesh : largeur de la baie = 0 <= 0"});
	s = ok;
	s.bayWidth = 10.0;
	cases.push_back ({"baie du diametre interieur", s, "TholosWallMesh : largeur de la baie = 10 >= diametre interieur = 10"});
	s = ok;
	s.bayHeight = 0.0;
	cases.push_back ({"baie de hauteur nulle", s, "TholosWallMesh : hauteur de la baie = 0 <= 0"});
	s = ok;
	s.bayHeight = 11.0;
	cases.push_back ({"baie de la hauteur du mur", s, "TholosWallMesh : hauteur de la baie = 11 >= hauteur du mur = 11"});
	s = ok;
	s.fullTurnSegments = 7;
	cases.push_back ({"grille trop grossiere", s, "TholosWallMesh : N = 7 hors de [8, 65536]"});
	s.fullTurnSegments = 65537;
	cases.push_back ({"grille trop fine", s, "TholosWallMesh : N = 65537 hors de [8, 65536]"});
	for (const Case &c : cases)
	{
		SCOPED_TRACE (c.name);
		EXPECT_EQ (refusal (c.s), c.motif);
	}
}

TEST (TEST_cgarchi_tholos_periptere, wall_drum_and_dome_terminal_refusals)
{
	const std::string drum = "    tholos.tambour(mu) {\n        hauteur = 4 m\n        segments = 64 1\n    } -> tb\n";
	struct Case
	{
		const char *name;
		std::string text;
		const char *subject, *motif;
		std::size_t pieces;
	};
	const Case cases[] = {
		// Plinthes de demi-cote 25/36 au rayon 9,3 : cote interieur a 8,6056.
		{"mur sur les plinthes", PeriptereHead ("279", WallCall ("8.7", "7.5")), "tholos.mur",
		 "tholos.mur : mur qui toucherait les plinthes : rayon exterieur 8.7 m, cote interieur des plinthes a 8.60555", 1},
		{"mur place", PeriptereHead ("279", WallCall ("6", "7.5", " @ (0, 0, 1)")), "tholos.mur",
		 "tholos.mur : placement non admis", 1},
		{"baie de la hauteur du mur", PeriptereHead ("279", WallCall ("6", "20")), "tholos.mur",
		 "tholos.mur : TholosWallMesh : hauteur de la baie = 20 >= hauteur du mur", 1},
		{"tambour de hauteur nulle",
		 PeriptereHead ("279", WallCall ("6", "7.5") + "    tholos.tambour(mu) {\n        hauteur = 0 m\n        segments = 64 1\n    }\n"),
		 "tholos.tambour", "tholos.tambour : hauteur = 0 <= 0", 2},
		{"tambour place",
		 PeriptereHead ("279",
		                WallCall ("6", "7.5") + "    tholos.tambour(mu) {\n        hauteur = 4 m\n        segments = 64 1\n    } @ (0, 0, 1)\n"),
		 "tholos.tambour", "tholos.tambour : placement non admis", 2},
		{"coupole hors du tambour",
		 PeriptereHead ("279", WallCall ("6", "7.5") + drum +
		                           "    tholos.coupole(tb) {\n        rayon = 6.5 m\n        epaisseur = 1 m\n        segments = 64 1\n    }\n"),
		 "tholos.coupole", "tholos.coupole : coupole hors de l'appui du tambour : base de r = 5.5 a 6.5 m, dessus du tambour de r = 5 a 6 m",
		 3},
	};
	for (const Case &c : cases)
	{
		SCOPED_TRACE (c.name);
		const Derivation r = DeriveWith (LoadWith (c.text), {});
		Report (std::string ("refus.") + c.name, r.fault);
		EXPECT_EQ (r.fault.rfind ("primitive|", 0), 0u) << r.fault;
		EXPECT_EQ (r.subject, c.subject) << r.fault;
		EXPECT_NE (r.fault.find (c.motif), std::string::npos) << r.fault;
		EXPECT_EQ (r.sink.Parts ().size (), c.pieces);
	}
	// Grille (TH-3) : phase 1 deg ; l'entablement a 720 segments (N = 720,
	// phase x N / 360 = 2) est sur la grille, le mur ou le tambour a 64
	// segments (N = 80, 0,222) ne l'est pas.
	const auto offGrid = [] (const std::string &tail) {
		std::string text = PeriptereHead ("1", tail);
		const std::string from = "    } -> an\n    tholos.entablement(an, \"dos_plan\") {\n        segments = 64 1\n";
		const std::string to = "    } -> an\n    tholos.entablement(an, \"dos_plan\") {\n        segments = 720 1\n";
		text.replace (text.find (from), from.size (), to);
		return DeriveWith (LoadWith (text), {});
	};
	const std::string wall720 = "    tholos.mur(en) {\n        interieur = 5 m\n        exterieur = 6 m\n        pied = 0 m\n"
	                            "        largeurBaie = 3 m\n        hauteurBaie = 7.5 m\n        angleBaie = 270 deg\n"
	                            "        segments = 720 1\n    } -> mu\n";
	const Derivation wallOff = offGrid (WallCall ("6", "7.5"));
	const Derivation drumOff = offGrid (wall720 + drum);
	for (const Derivation *r : {&wallOff, &drumOff})
	{
		Report ("refus.grille", r->fault);
		EXPECT_EQ (r->fault.rfind ("primitive|", 0), 0u) << r->fault;
		EXPECT_NE (r->fault.find ("axes de l'anneau hors de la grille de la revolution : phase x N / 360 = 0.222222222 non entier "
		                          "(phase 1 deg, N = 80)"),
		           std::string::npos)
		    << r->fault;
	}
	EXPECT_EQ (wallOff.subject, "tholos.mur");
	EXPECT_EQ (wallOff.sink.Parts ().size (), 1u);
	EXPECT_EQ (drumOff.subject, "tholos.tambour");
	EXPECT_EQ (drumOff.sink.Parts ().size (), 2u);
}

// ---------------------------------------------------------------------------
// Contacts au bit pres et appui du mur
// ---------------------------------------------------------------------------

// Coupole du periptere sur le tambour : la base interieure rCoupole -
// epaisseur doit egaler au bit le rayon interieur du tambour (rMurInt), que
// tholos.coupole compare sans tolerance. Valeurs de d ou rMurExt - d tombe
// un ulp sous rMurInt.
TEST (TEST_cgarchi_tholos_periptere, the_dome_rests_on_the_drum_for_every_d_where_r_minus_d_is_inexact)
{
	for (const char *d : {"0.167", "0.168", "0.17", "0.334", "0.68"})
	{
		SCOPED_TRACE (std::string ("d = ") + d);
		const Derivation r = DerivePeriptere ({{"d", d}, {"segments", "64"}});
		EXPECT_EQ (r.fault, "");
		EXPECT_EQ (r.sink.Parts ().size (), 31u);
	}
}

// Balayage du domaine de d (0,1 a 2,998 m, pas de 0,014, 208 valeurs) pour les deux
// types, a segments = 64 : aucune faute.
TEST (TEST_cgarchi_tholos_periptere, every_d_of_the_domain_derives_both_types)
{
	const auto start = std::chrono::steady_clock::now ();
	for (const char *type : {"monoptere", "periptere"})
	{
		int faults = 0, values = 0;
		for (int k = 0; k <= 207; ++k, ++values)
		{
			char d[16];
			std::snprintf (d, sizeof d, "%.3f", 0.1 + 0.014 * k);
			const Derivation r = DeriveWith (sg::TholosGrammar (), {{"type", type}, {"d", d}, {"segments", "64"}});
			if (!r.fault.empty ())
			{
				++faults;
				ADD_FAILURE () << type << ", d = " << d << " : " << r.fault;
			}
		}
		Report (std::string ("sweep.") + type + ".values", static_cast<double> (values));
		Report (std::string ("sweep.") + type + ".faults", static_cast<double> (faults));
	}
	Report ("sweep.seconds", std::chrono::duration<double> (std::chrono::steady_clock::now () - start).count ());
}

// La base de la coupole d'epaisseur d, a d = 0,17, est un ulp sous le dessus
// du tambour : le refus ecrit les deux bornes au double pres. L'epaisseur
// rayon - interieur (soustraction exacte) pose la coupole.
TEST (TEST_cgarchi_tholos_periptere, a_dome_one_ulp_off_its_support_is_refused_with_distinct_bounds)
{
	const auto tail = [] (const std::string &epaisseur) {
		return std::string ("    tholos.mur(en) {\n        interieur = 10 * 0.17 / 2 m\n        exterieur = 10 * 0.17 / 2 + 0.17 m\n"
		                    "        pied = 0 m\n        largeurBaie = 1 m\n        hauteurBaie = 3 m\n        angleBaie = 270 deg\n"
		                    "        segments = 64 1\n    } -> mu\n"
		                    "    tholos.tambour(mu) {\n        hauteur = 1 m\n        segments = 64 1\n    } -> tb\n"
		                    "    tholos.coupole(tb) {\n        rayon = 10 * 0.17 / 2 + 0.17 m\n        epaisseur = ") +
		       epaisseur + " m\n        segments = 64 1\n    }\n";
	};
	const Derivation off = DeriveWith (LoadWith (PeriptereHead ("279", tail ("0.17"))), {});
	Report ("refus.coupole a un ulp", off.fault);
	EXPECT_EQ (off.subject, "tholos.coupole");
	EXPECT_NE (off.fault.find ("tholos.coupole : coupole hors de l'appui du tambour : base de r = 0.85 a 1.02 m, dessus du tambour "
	                           "de r = 0.8500000000000001 a 1.02 m"),
	           std::string::npos)
	    << off.fault;
	EXPECT_EQ (off.sink.Parts ().size (), 3u);

	const Derivation exact = DeriveWith (LoadWith (PeriptereHead ("279", tail ("(10 * 0.17 / 2 + 0.17) - 10 * 0.17 / 2"))), {});
	EXPECT_EQ (exact.fault, "");
	EXPECT_EQ (exact.sink.Parts ().size (), 4u);
}

// Le mur monte du pied au dessus de son appui sans y entrer : rayon
// exterieur strictement sous la distance de l'axe au polygone interieur de
// l'appui (corniche, tambour ou mur), en plus des plinthes. Appui mur 5-6 m,
// baie 3 m a 270 deg, N = 80 : polygone a 4,995160 (ecart de 5,04 deg pres
// d'un bord de baie). Un mur pose sur un tambour traverse aussi l'appui du
// tambour : l'apotheme du tambour est bornee par celle de son appui. Tambour
// sur le mur 5-6 m : 5 cos(pi / 80) = 4,996145 ou 5 cos(pi / 960) = 4,999973,
// bornee a 4,995160 ; tambour N = 960 sur la corniche N = 96 : 3,512320,
// bornee a 3,510458 ; tambour N = 96 sur la corniche N = 960 : 3,510458, sa
// propre apotheme, sous celle de la corniche (3,512320).
TEST (TEST_cgarchi_tholos_periptere, a_wall_entering_its_support_is_refused)
{
	const std::string symmetricHead = SymmetricHead ();
	const auto wall = [] (const std::string &appui, const std::string &interieur, const std::string &exterieur,
	                      const std::string &segments = "64") {
		return "    tholos.mur(" + appui + ") {\n        interieur = " + interieur + " m\n        exterieur = " + exterieur +
		       " m\n        pied = 0 m\n        largeurBaie = 1 m\n        hauteurBaie = 3 m\n        angleBaie = 270 deg\n"
		       "        segments = " +
		       segments + " 1\n    } -> m" + appui + "\n";
	};
	const std::string drum = "    tholos.tambour(mu) {\n        hauteur = 4 m\n        segments = 64 1\n    } -> tb\n";
	const auto fineDrum = [] (const std::string &appui) {
		return "    tholos.tambour(" + appui + ") {\n        hauteur = 1 m\n        segments = 960 1\n    } -> tb\n";
	};
	const auto onFineDrumOverWall = [&] (const std::string &exterieur) {
		return PeriptereHead ("279", WallCall ("6", "7.5") + fineDrum ("mu") + wall ("tb", "3", exterieur, "960"));
	};
	const auto onFineDrumOverCornice = [&] (const std::string &exterieur) {
		return symmetricHead + fineDrum ("en") + wall ("tb", "3", exterieur, "960") + "}\n";
	};
	struct Case
	{
		const char *name;
		std::string text;
		const char *motif;
		std::size_t pieces;
	};
	// Corniche symetrique de l'anneau 4,3 : plinthes a 3,6056, dessus de la
	// corniche a partir de 3,5123, polygone de N = 96 a 3,5105 ; un mur de
	// 3,55 passe les plinthes.
	const Case cases[] = {
	    {"mur dans la corniche", symmetricHead + wall ("en", "3", "3.55") + "}\n",
	     "tholos.mur : mur qui entrerait dans l'appui de la corniche : rayon exterieur 3.55 m, dessus de la corniche de r = 3.51", 1},
	    {"mur entre corde et cercle de la corniche", symmetricHead + wall ("en", "3", "3.511") + "}\n",
	     "tholos.mur : mur qui entrerait dans l'appui de la corniche : rayon exterieur 3.511 m, dessus de la corniche de r = "
	     "3.5123383452782964 a 5.087661654721703 m, polygone interieur a 3.51045779",
	     1},
	    {"mur dans le tambour", PeriptereHead ("279", WallCall ("6", "7.5") + drum + wall ("tb", "5", "6")),
	     "tholos.mur : mur qui entrerait dans l'appui du tambour : rayon exterieur 6 m, dessus du tambour de r = 5 a 6 m", 3},
	    {"mur dans le mur", PeriptereHead ("279", WallCall ("6", "7.5") + wall ("mu", "3", "5")),
	     "tholos.mur : mur qui entrerait dans l'appui du mur : rayon exterieur 5 m, dessus du mur de r = 5 a 6 m", 2},
	    {"mur entre corde et cercle du mur", PeriptereHead ("279", WallCall ("6", "7.5") + wall ("mu", "3", "4.998")),
	     "tholos.mur : mur qui entrerait dans l'appui du mur : rayon exterieur 4.998 m, dessus du mur de r = 5 a 6 m, "
	     "polygone interieur a 4.99516",
	     2},
	    {"mur entre l'apotheme du mur et sa corde reguliere", PeriptereHead ("279", WallCall ("6", "7.5") + wall ("mu", "3", "4.9955")),
	     "tholos.mur : mur qui entrerait dans l'appui du mur : rayon exterieur 4.9955 m", 2},
	    {"mur entre corde et cercle du tambour", PeriptereHead ("279", WallCall ("6", "7.5") + drum + wall ("tb", "3", "4.998")),
	     "tholos.mur : mur qui entrerait dans l'appui du tambour : rayon exterieur 4.998 m, dessus du tambour de r = 5 a 6 m, "
	     "polygone interieur a 4.99516",
	     3},
	    {"mur entre corde et cercle du tambour sur une corniche fine",
	     SymmetricHead ("960") + "    tholos.tambour(en) {\n        hauteur = 1 m\n        segments = 64 1\n    } -> tb\n" +
	         wall ("tb", "3", "3.511") + "}\n",
	     "tholos.mur : mur qui entrerait dans l'appui du tambour : rayon exterieur 3.511 m, dessus du tambour de r = "
	     "3.5123383452782964 a 5.087661654721703 m, polygone interieur a 3.51045779",
	     2},
	    {"mur dans le mur sous le tambour", onFineDrumOverWall ("4.999"),
	     "tholos.mur : mur qui entrerait dans l'appui du tambour : rayon exterieur 4.999 m, dessus du tambour de r = 5 a 6 m, "
	     "polygone interieur a 4.99516",
	     3},
	    {"mur juste au-dela de l'apotheme du mur sous le tambour", onFineDrumOverWall ("4.9951601"),
	     "tholos.mur : mur qui entrerait dans l'appui du tambour : rayon exterieur 4.9951601 m, dessus du tambour de r = 5 a 6 m, "
	     "polygone interieur a 4.99516",
	     3},
	    {"mur dans la corniche sous le tambour", onFineDrumOverCornice ("3.512"),
	     "tholos.mur : mur qui entrerait dans l'appui du tambour : rayon exterieur 3.512 m, dessus du tambour de r = "
	     "3.5123383452782964 a 5.087661654721703 m, polygone interieur a 3.51045779",
	     2},
	    {"mur juste au-dela de l'apotheme de la corniche sous le tambour", onFineDrumOverCornice ("3.51046"),
	     "tholos.mur : mur qui entrerait dans l'appui du tambour : rayon exterieur 3.51046 m, dessus du tambour de r = "
	     "3.5123383452782964 a 5.087661654721703 m, polygone interieur a 3.51045779",
	     2},
	};
	for (const Case &c : cases)
	{
		SCOPED_TRACE (c.name);
		const Derivation r = DeriveWith (LoadWith (c.text), {});
		Report (std::string ("refus.") + c.name, r.fault);
		EXPECT_EQ (r.fault.rfind ("primitive|", 0), 0u) << r.fault;
		EXPECT_EQ (r.subject, "tholos.mur");
		EXPECT_NE (r.fault.find (c.motif), std::string::npos) << r.fault;
		EXPECT_EQ (r.sink.Parts ().size (), c.pieces);
	}
	// En dedans du polygone : admis.
	for (const char *exterieur : {"4.9", "4.995"})
	{
		SCOPED_TRACE (exterieur);
		const Derivation inside =
		    DeriveWith (LoadWith (PeriptereHead ("279", WallCall ("6", "7.5") + wall ("mu", "3", exterieur))), {});
		EXPECT_EQ (inside.fault, "");
		EXPECT_EQ (inside.sink.Parts ().size (), 3u);
	}
	// Juste en dedans de l'apotheme de l'appui du tambour : admis.
	{
		const Derivation inside = DeriveWith (LoadWith (onFineDrumOverWall ("4.99516")), {});
		EXPECT_EQ (inside.fault, "");
		EXPECT_EQ (inside.sink.Parts ().size (), 4u);
	}
	{
		const Derivation inside = DeriveWith (LoadWith (onFineDrumOverCornice ("3.51045")), {});
		EXPECT_EQ (inside.fault, "");
		EXPECT_EQ (inside.sink.Parts ().size (), 3u);
	}
}

// Penetration mesuree sur les maillages : stations du dessus du cercle
// exterieur d'un mur interieur (baie 1 m a 270 deg) contre le polygone des
// stations du dessus du cercle interieur d'un mur 5-6 m (baie 3 m a 270 deg),
// N = 80. Distance de l'axe a ce polygone = TholosWallInnerApothem.
TEST (TEST_cgarchi_tholos_periptere, a_wall_beyond_the_inner_polygon_of_its_support_penetrates_it)
{
	cl::TholosWallSettings support;
	support.innerRadius = 5.0;
	support.outerRadius = 6.0;
	support.top = 10.0;
	support.bayWidth = 3.0;
	support.bayHeight = 7.5;
	support.bayAngle = 1.5 * kPi;
	support.fullTurnSegments = 80;
	const auto topCircle = [] (const cl::TholosWallSettings &s, double lo, double hi) {
		std::vector<std::array<double, 2>> out;
		for (const Point &p : MeshPositions (*cl::TholosWallMesh (s)))
		{
			const double r = std::hypot (p[0], p[1]);
			if (p[2] == static_cast<float> (s.top) && r > lo && r < hi)
				out.push_back ({p[0], p[1]});
		}
		std::sort (out.begin (), out.end (), [] (const std::array<double, 2> &a, const std::array<double, 2> &b) {
			return std::atan2 (a[1], a[0]) < std::atan2 (b[1], b[0]);
		});
		return out;
	};
	const std::vector<std::array<double, 2>> polygon = topCircle (support, 4.5, 5.5);
	ASSERT_GE (polygon.size (), 80u);
	const double apothem = PolygonApothem (polygon);
	Report ("apotheme.maillage", apothem);
	Report ("apotheme.calculee", cl::TholosWallInnerApothem (support));
	EXPECT_NEAR (apothem, cl::TholosWallInnerApothem (support), 1e-6);
	EXPECT_LT (cl::TholosWallInnerApothem (support), 5.0 * std::cos (kPi / 80.0) - 9e-4);

	struct Case
	{
		double outer, expected;
	};
	for (const Case &c : {Case {4.999, 2.078962e-3}, Case {4.998, 1.080732e-3}, Case {4.9, -9.675247e-2}})
	{
		cl::TholosWallSettings wall = support;
		wall.innerRadius = 3.0;
		wall.outerRadius = c.outer;
		wall.bayWidth = 1.0;
		wall.bayHeight = 3.0;
		double worst = -std::numeric_limits<double>::infinity ();
		for (const std::array<double, 2> &p : topCircle (wall, 4.0, 5.5))
			worst = std::max (worst, std::hypot (p[0], p[1]) - PolygonRadius (polygon, p[0], p[1]));
		Report ("penetration." + Real (c.outer), worst);
		EXPECT_NEAR (worst, c.expected, 2e-6);
	}
}

// Penetration mesuree sur les maillages, appui de revolution : sommets du
// cercle exterieur d'un mur N = 960 (baie 1 m a 270 deg) contre le polygone
// interieur de la corniche symetrique (anneau 4,3, N = 96), sommets de son
// rayon minimal. Distance de l'axe a ce polygone = rayon minimal x cos(pi / 96),
// apotheme que publie un tambour pose sur cette corniche.
TEST (TEST_cgarchi_tholos_periptere, a_wall_beyond_the_inner_polygon_of_a_revolved_support_penetrates_it)
{
	const Derivation cornice = DeriveWith (LoadWith (SymmetricHead () + "}\n"), {});
	ASSERT_EQ (cornice.fault, "");
	ASSERT_EQ (cornice.sink.Parts ().size (), 1u);
	const std::vector<Point> positions = PartPositions (cornice.sink, 0);
	double innermost = std::numeric_limits<double>::infinity ();
	for (const Point &p : positions)
		innermost = std::min (innermost, std::hypot (p[0], p[1]));
	std::vector<std::array<double, 2>> polygon;
	for (const Point &p : positions)
		if (std::hypot (p[0], p[1]) < innermost + 1e-6)
			polygon.push_back ({p[0], p[1]});
	std::sort (polygon.begin (), polygon.end (), [] (const std::array<double, 2> &a, const std::array<double, 2> &b) {
		return std::atan2 (a[1], a[0]) < std::atan2 (b[1], b[0]);
	});
	polygon.erase (std::unique (polygon.begin (), polygon.end ()), polygon.end ());
	ASSERT_EQ (polygon.size (), 96u);
	const double apothem = PolygonApothem (polygon);
	Report ("revolution.apotheme.maillage", apothem);
	Report ("revolution.rayon_minimal.maillage", innermost);
	EXPECT_NEAR (apothem, 3.5123383452782964 * std::cos (kPi / 96.0), 1e-6);

	struct Case
	{
		double outer, expected;
	};
	for (const Case &c : {Case {3.512, 1.542205e-3}, Case {3.51, -4.577953e-4}})
	{
		cl::TholosWallSettings wall;
		wall.innerRadius = 3.0;
		wall.outerRadius = c.outer;
		wall.foot = 0.0;
		wall.top = 6.0;
		wall.bayWidth = 1.0;
		wall.bayHeight = 3.0;
		wall.bayAngle = 1.5 * kPi;
		wall.fullTurnSegments = 960;
		double worst = -std::numeric_limits<double>::infinity ();
		std::size_t stations = 0;
		for (const Point &p : MeshPositions (*cl::TholosWallMesh (wall)))
		{
			const double r = std::hypot (p[0], p[1]);
			if (r > 0.5 * (wall.innerRadius + c.outer))
			{
				worst = std::max (worst, r - PolygonRadius (polygon, p[0], p[1]));
				++stations;
			}
		}
		Report ("revolution.penetration." + Real (c.outer), worst);
		EXPECT_GT (stations, 960u);
		EXPECT_NEAR (worst, c.expected, 2e-6);
	}
}
