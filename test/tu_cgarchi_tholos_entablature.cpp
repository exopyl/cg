// Tholos, jalon H3 : entablement en anneau du monoptere
// (src/cgarchi/docs/tholos_grammar_feasibility.md, paragraphe 5 ;
// tholos_grammar_implementation.md, par. 8).
//
//   (1) pied a z = 10 d et sommet a z = 10 + 199/168 d, a 1e-5 d pres, lus sur
//       le maillage ; pied pose sur le haut de la colonne construite (TH-14) ;
//   (2) rayon interieur minimal > 0 ; dans le plan de l'axe de chaque colonne,
//       la sous-face de l'architrave couvre le haut du fut (de R_axe -
//       rayonHaut a R_axe + rayonHaut) ; entre deux sommets de la grille, le
//       haut du fut depasse la corde exterieure d'au plus rayonHaut h^2 / 8 ;
//       aucune penetration en hauteur dans les colonnes ; emprise du
//       chapiteau sous l'architrave mesuree ;
//   (3) volume = N sin (2 pi / N) / 2 pi x V_Pappus a 1e-5 relatif pres ;
//   (4) la coupe a l'angle theta_k de chaque colonne est la section x 13/17 a
//       1e-6 d pres sur tous ses sommets ;
//   (5) ValidateMesh sans defaut, une composante.
// TH-14 : sur une colonne et un anneau autres que ceux de la grammaire livree
// (haut a 9 d environ, d = 1,2 m, 8 colonnes au rayon 4,5 m), le pied, la
// hauteur, la sous-face et les rayons extremes suivent les objets. A d = 1,
// le pied 10 d et le pied sur l'ancre hauteur (10 - 4,02e-7) tombent sur le
// meme float : seul ce cas les distingue.
//
// Section de reference, calculee ici sans la bibliotheque tholos : profil de
// BuildEntablatureProfile (Vitruve ionique), r = R_axe +- (rayonHaut + s (rho -
// 1386/13)), z = hauteur + s y, s = (13/17) / 252 ; R_axe, rayonHaut et
// hauteur lus sur les ancres de tholos.colonne et tholos.anneau (verifiees
// contre la colonne construite par TEST_cgarchi_tholos_grammar).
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
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include <cgarchi/classical_mesh.h>
#include <cgarchi/classical_orders.h>
#include <cgarchi/classical_profile.h>
#include <cgarchi/classical_tholos.h>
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
constexpr int    kColumns = 12;
constexpr std::size_t kEntablaturePart = 15;   // 2 marches, stylobate, 12 colonnes
// Distance a l'axe de l'architrave de Vitruve ionique (nu superieur du fut),
// en parties de D / 252 (vitruve_cinq_ordres.json).
constexpr double kShaftTopParts = 1386.0 / 13.0;
constexpr double kScale = 13.0 / 17.0 / 252.0;   // m par partie, d = 1
constexpr double kHeight = 199.0 / 168.0;         // hauteur x 13/17, en d

using Point = std::array<double, 3>;
using SectionPoint = cl::SectionPoint;

std::string Real (double x)
{
	char buffer[64];
	std::snprintf (buffer, sizeof buffer, "%.*g", std::numeric_limits<double>::max_digits10, x);
	return buffer;
}

void Report (const std::string &name, double value)
{
	std::cout << "[ H3 ] " << name << " = " << Real (value) << "\n";
	::testing::Test::RecordProperty (name, Real (value));
}

void Report (const std::string &name, const std::string &value)
{
	std::cout << "[ H3 ] " << name << " = " << value << "\n";
	::testing::Test::RecordProperty (name, value);
}

ClassicalColumnSettings TholosColumn ()
{
	ClassicalColumnSettings s;
	s.source = static_cast<int> (cl::OrderSource::Vignole);
	s.order = static_cast<int> (cl::Order::Ionic);
	s.module = 0.5f;
	s.slenderness = static_cast<float> (55.0 / 49.0);
	return s;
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

// Ancres lues par la grammaire : bibliotheque `essai`, essai.lire { ... }
// recopie ses arguments (m) dans le contexte.
struct Anchors
{
	double hauteur = 0.0, hauteurChapiteau = 0.0, rayonHaut = 0.0, rayon = 0.0;
	int    reads = 0;
};

sg::LibraryDeclaration ProbeLibrary ()
{
	sg::TerminalDeclaration read;
	read.name = "lire";
	for (const char *key : {"hauteur", "hauteurChapiteau", "rayonHaut", "rayon"})
		read.named.push_back ({key, "m", true, {sg::ArgumentForm::Expr}});
	read.pieces = [] (const sg::TerminalCall &call, sg::PieceOutput &) {
		Anchors *a = *std::any_cast<Anchors *> (call.context);
		a->hauteur = call.named.at ("hauteur").values.at (0);
		a->hauteurChapiteau = call.named.at ("hauteurChapiteau").values.at (0);
		a->rayonHaut = call.named.at ("rayonHaut").values.at (0);
		a->rayon = call.named.at ("rayon").values.at (0);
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

// Colonne et anneau de la grammaire livree, a d = 1.
const char *const kAnchorGrammar = "grammar essai-ancres/v2\n"
                                   "uses tholos\n"
                                   "uses essai\n"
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
                                   "    essai.lire {\n"
                                   "        hauteur = co.hauteur m\n"
                                   "        hauteurChapiteau = co.hauteurChapiteau m\n"
                                   "        rayonHaut = co.rayonHaut m\n"
                                   "        rayon = an.rayon m\n"
                                   "    }\n"
                                   "}\n";

Anchors ReadAnchors ()
{
	Anchors a;
	std::any context (&a);
	const Derivation r = DeriveWith (LoadWith (kAnchorGrammar, true), {}, &context);
	if (!r.fault.empty () || a.reads != 1)
		throw std::runtime_error ("lecture des ancres : " + r.fault);
	return a;
}

// Section de reference (voir l'en-tete) pour le diametre d (m), sens direct,
// sommets consecutifs egaux fusionnes.
std::vector<SectionPoint> ReferenceSection (const Anchors &a, double d = 1.0)
{
	const double scale = kScale * d;
	const cl::OrderData *order = cl::ClassicalOrders (cl::OrderSource::Vitruve).Find (cl::Order::Ionic);
	if (!order)
		throw std::runtime_error ("Vitruve ionique absent");
	cl::ColumnOptions options;
	options.order = cl::Order::Ionic;
	const cl::ColumnProfile profile = cl::BuildEntablatureProfile (*order, options);
	std::vector<SectionPoint> section;
	const auto push = [&] (SectionPoint p) {
		if (section.empty () || section.back () != p)
			section.push_back (p);
	};
	const auto half = [&] (const cl::ProfileVertex &v) { return a.rayonHaut + scale * (v.ring.radius - kShaftTopParts); };
	for (const cl::ProfileVertex &v : profile.vertices)
		push ({a.rayon + half (v), a.hauteur + scale * v.y});
	for (auto it = profile.vertices.rbegin (); it != profile.vertices.rend (); ++it)
		push ({a.rayon - half (*it), a.hauteur + scale * it->y});
	if (section.size () > 1 && section.front () == section.back ())
		section.pop_back ();
	return section;
}

// Moment d'ordre 1 de la section par rapport a l'axe : integrale de r dA.
double FirstMomentAboutAxis (const std::vector<SectionPoint> &s)
{
	double m = 0.0;
	for (std::size_t i = 0; i < s.size (); ++i)
	{
		const SectionPoint &p = s[i], &q = s[(i + 1) % s.size ()];
		const double cross = p[0] * q[1] - q[0] * p[1];
		m += cross * (p[0] + q[0]);
	}
	return m / 6.0;
}

// Volume exact du tour polygonal de N segments (classical_revolve.h).
double PolygonalVolume (const std::vector<SectionPoint> &s, int n)
{
	return n * std::sin (2.0 * kPi / n) / (2.0 * kPi) * 2.0 * kPi * FirstMomentAboutAxis (s);
}

double AxisDegrees (int k, int n)
{
	return 270.0 + 180.0 / n + 360.0 * k / n;
}

Derivation DeriveDefault (const char *segments = "384")
{
	return DeriveWith (sg::TholosGrammar (), {{"d", "1"}, {"segments", segments}});
}

} // namespace

// ---------------------------------------------------------------------------
// Section (classical_tholos.h)
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_entablature, section_is_symmetric_about_the_axis_circle_and_199_168_d_high)
{
	cl::TholosEntablatureSettings settings;
	settings.diameter = 2.0;
	settings.axisRadius = 9.0;
	settings.shaftTopRadius = 0.8;
	settings.foot = 20.0;
	const std::vector<SectionPoint> section = cl::TholosEntablatureSection (settings);
	Report ("section.vertices", static_cast<double> (section.size ()));
	ASSERT_EQ (section.size () % 2, 0u);
	const std::size_t half = section.size () / 2;
	double zMin = section[0][1], zMax = zMin;
	for (std::size_t i = 0; i < half; ++i)
	{
		// Sommet i de la face exterieure, son miroir en fin de liste.
		const SectionPoint &out = section[i], &in = section[section.size () - 1 - i];
		EXPECT_NEAR (out[0] - 9.0, 9.0 - in[0], 1e-12) << i;
		EXPECT_EQ (out[1], in[1]) << i;
		zMin = std::min (zMin, out[1]);
		zMax = std::max (zMax, out[1]);
	}
	EXPECT_EQ (zMin, 20.0);
	EXPECT_NEAR (zMax - 20.0, 2.0 * kHeight, 1e-12);
	// Sous-face : de nu a nu du haut du fut (fasce inferieure a saillie nulle).
	EXPECT_NEAR (section.front ()[0], 9.8, 1e-12);
	EXPECT_NEAR (section.back ()[0], 8.2, 1e-12);
}

TEST (TEST_cgarchi_tholos_entablature, section_refusals)
{
	const auto refusal = [] (cl::TholosEntablatureSettings s) -> std::string {
		try
		{
			cl::TholosEntablatureSection (s);
		}
		catch (const std::invalid_argument &e)
		{
			return e.what ();
		}
		return "";
	};
	cl::TholosEntablatureSettings ok;
	ok.axisRadius = 4.3;
	ok.shaftTopRadius = 0.42;
	EXPECT_EQ (refusal (ok), "");
	cl::TholosEntablatureSettings s = ok;
	s.face = cl::TholosEntablatureFace::FlatBack;
	EXPECT_EQ (refusal (s), "");
	s = ok;
	s.diameter = 0.0;
	EXPECT_EQ (refusal (s), "TholosEntablatureSection : diametre = 0 <= 0");
	s = ok;
	s.shaftTopRadius = std::numeric_limits<double>::infinity ();
	EXPECT_EQ (refusal (s), "TholosEntablatureSection : rayon du haut du fut non fini");
	s = ok;
	s.foot = std::nan ("");
	EXPECT_EQ (refusal (s), "TholosEntablatureSection : pied non fini");
	s = ok;
	s.axisRadius = 0.0;
	EXPECT_EQ (refusal (s), "TholosEntablatureSection : rayon des axes = 0 <= 0");
	s.axisRadius = std::numeric_limits<double>::infinity ();
	EXPECT_EQ (refusal (s), "TholosEntablatureSection : rayon des axes non fini");
	s = ok;
	s.axisRadius = 0.5;
	EXPECT_EQ (refusal (s).rfind ("TholosEntablatureSection : face interieure sur l'axe", 0), 0u) << refusal (s);
	// Aucun membre du profil n'est en retrait du nu du fut de Vitruve : un rayon
	// du haut du fut infime donne des demi-largeurs positives ; nul, il est
	// refuse.
	s = ok;
	s.shaftTopRadius = 1e-300;
	EXPECT_EQ (refusal (s), "");
	s.shaftTopRadius = 0.0;
	EXPECT_EQ (refusal (s), "TholosEntablatureSection : rayon du haut du fut = 0 <= 0");
}

// ---------------------------------------------------------------------------
// Grammaire livree, d = 1
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_entablature, the_entablature_follows_the_columns_of_the_monoptere)
{
	const Derivation r = DeriveDefault ();
	ASSERT_EQ (r.fault, "");
	ASSERT_EQ (r.sink.Parts ().size (), 23u);
	const sg::MeshPart &p = r.sink.Parts ()[kEntablaturePart];
	EXPECT_EQ (p.terminal, "tholos.entablement");
	Report ("pieces", static_cast<double> (r.sink.Parts ().size ()));
	Report ("entablement.vertices", static_cast<double> (p.vertexCount));
	Report ("entablement.faces", static_cast<double> (p.faceCount));
	const std::vector<SectionPoint> reference = ReferenceSection (ReadAnchors ());
	Report ("entablement.section_vertices", static_cast<double> (reference.size ()));
	Report ("entablement.N", static_cast<double> (p.vertexCount) / static_cast<double> (reference.size ()));
	EXPECT_EQ (p.vertexCount, reference.size () * 384u);
	EXPECT_EQ (p.faceCount, 2u * reference.size () * 384u);
	const Derivation byDefault = DeriveWith (sg::TholosGrammar (), {});
	ASSERT_EQ (byDefault.fault, "");
	Report ("default.faces", static_cast<double> (byDefault.sink.FaceCount ()));
}

TEST (TEST_cgarchi_tholos_entablature, c1_foot_at_10_d_and_top_at_10_plus_199_168_d)
{
	const Derivation r = DeriveDefault ();
	ASSERT_EQ (r.fault, "");
	double zMin = std::numeric_limits<double>::infinity (), zMax = -zMin;
	for (const Point &p : PartPositions (r.sink, kEntablaturePart))
	{
		zMin = std::min (zMin, p[2]);
		zMax = std::max (zMax, p[2]);
	}
	const Anchors a = ReadAnchors ();
	Report ("c1.foot", zMin);
	Report ("c1.top", zMax);
	Report ("c1.foot_minus_10", zMin - 10.0);
	Report ("c1.top_minus_10_plus_199_168", zMax - (10.0 + kHeight));
	Report ("c1.foot_minus_anchor_hauteur", zMin - a.hauteur);
	Report ("c1.top_minus_anchor_hauteur_plus_199_168", zMax - (a.hauteur + kHeight));
	EXPECT_NEAR (zMin, 10.0, 1e-5);
	EXPECT_NEAR (zMax, 10.0 + kHeight, 1e-5);
	// TH-14 : pied sur la hauteur de la colonne construite, a l'arrondi float pres.
	EXPECT_EQ (zMin, static_cast<double> (static_cast<float> (a.hauteur)));
}

TEST (TEST_cgarchi_tholos_entablature, c1_heights_scale_with_d)
{
	const Derivation r = DeriveWith (sg::TholosGrammar (), {});
	ASSERT_EQ (r.fault, "");
	ASSERT_EQ (r.sink.Parts ().size (), 23u);
	double zMin = std::numeric_limits<double>::infinity (), zMax = -zMin;
	for (const Point &p : PartPositions (r.sink, kEntablaturePart))
	{
		zMin = std::min (zMin, p[2]);
		zMax = std::max (zMax, p[2]);
	}
	const double d = 0.444;
	Report ("c1.d0444.foot_over_d", zMin / d);
	Report ("c1.d0444.top_over_d", zMax / d);
	EXPECT_NEAR (zMin, 10.0 * d, 1e-5 * d);
	EXPECT_NEAR (zMax, (10.0 + kHeight) * d, 1e-5 * d);
}

TEST (TEST_cgarchi_tholos_entablature, c2_the_architrave_covers_the_shaft_tops_and_sits_on_the_columns)
{
	const Derivation r = DeriveDefault ();
	ASSERT_EQ (r.fault, "");
	const Anchors a = ReadAnchors ();
	const std::vector<Point> e = PartPositions (r.sink, kEntablaturePart);

	double rMin = std::numeric_limits<double>::infinity (), rMax = 0.0, zMin = rMin;
	for (const Point &p : e)
	{
		const double rho = std::hypot (p[0], p[1]);
		rMin = std::min (rMin, rho);
		rMax = std::max (rMax, rho);
		zMin = std::min (zMin, p[2]);
	}
	// Sous-face : sommets du pied.
	double soffitIn = std::numeric_limits<double>::infinity (), soffitOut = 0.0;
	for (const Point &p : e)
		if (p[2] == zMin)
		{
			soffitIn = std::min (soffitIn, std::hypot (p[0], p[1]));
			soffitOut = std::max (soffitOut, std::hypot (p[0], p[1]));
		}
	Report ("c2.r_min", rMin);
	Report ("c2.r_max", rMax);
	Report ("c2.soffit_inner", soffitIn);
	Report ("c2.soffit_outer", soffitOut);
	Report ("c2.soffit_inner_minus_shaft_inner_face", soffitIn - (a.rayon - a.rayonHaut));
	Report ("c2.soffit_outer_minus_shaft_outer_face", soffitOut - (a.rayon + a.rayonHaut));
	EXPECT_GT (rMin, 0.0);
	EXPECT_LE (soffitIn, a.rayon - a.rayonHaut + 1e-6);
	EXPECT_GE (soffitOut, a.rayon + a.rayonHaut - 1e-6);

	// Aucune penetration en hauteur : le haut des colonnes posees est au pied
	// de l'entablement, a 1 ulp float pres (contact).
	double columnTop = -std::numeric_limits<double>::infinity ();
	for (std::size_t part = 3; part < 3 + kColumns; ++part)
		for (const Point &p : PartPositions (r.sink, part))
			columnTop = std::max (columnTop, p[2]);
	Report ("c2.column_top", columnTop);
	Report ("c2.entablature_foot_minus_column_top", zMin - columnTop);
	EXPECT_GE (zMin, columnTop - 1e-6);
	EXPECT_LE (zMin, columnTop + 1e-6);

	// Emprise du chapiteau, colonne seule (volutes vers +Y et -Y : y radial,
	// x tangentiel apres la pose) : bande du chapiteau, et listel de l'abaque
	// (z >= hauteur - d/36), comparees a la demi-largeur de la sous-face.
	const std::unique_ptr<Mesh> column = cgarchi::BuildClassicalColumnMesh (TholosColumn ());
	double capRadial = 0.0, capTangential = 0.0, abacusRadial = 0.0, abacusTangential = 0.0;
	for (unsigned v = 0; v < column->GetNVertices (); ++v)
	{
		float p[3];
		column->GetVertex (v, p);
		if (p[2] >= a.hauteur - a.hauteurChapiteau)
		{
			capRadial = std::max (capRadial, std::fabs (static_cast<double> (p[1])));
			capTangential = std::max (capTangential, std::fabs (static_cast<double> (p[0])));
		}
		if (p[2] >= a.hauteur - 1.0 / 36.0)
		{
			abacusRadial = std::max (abacusRadial, std::fabs (static_cast<double> (p[1])));
			abacusTangential = std::max (abacusTangential, std::fabs (static_cast<double> (p[0])));
		}
	}
	const double soffitHalf = 0.5 * (soffitOut - soffitIn);
	Report ("c2.soffit_half_width", soffitHalf);
	Report ("c2.capital_radial_reach", capRadial);
	Report ("c2.capital_tangential_reach", capTangential);
	Report ("c2.abacus_radial_reach", abacusRadial);
	Report ("c2.abacus_tangential_reach", abacusTangential);
	Report ("c2.abacus_overhang_beyond_soffit", abacusRadial - soffitHalf);
	// L'architrave couvre le fut, non l'abaque : l'abaque deborde la sous-face
	// de part et d'autre.
	EXPECT_GT (abacusRadial, soffitHalf);
}

// Rayon, a l'angle phi, du polygone regulier de N cotes inscrit dans le cercle
// de rayon r, sommets aux angles 2 pi j / N (grille TH-3).
double InscribedPolygonRadius (double r, int n, double phi)
{
	const double h = 2.0 * kPi / n;
	const double t = phi - h * std::floor (phi / h);
	return r * std::cos (h / 2.0) / std::cos (t - h / 2.0);
}

// Critere (2) entre les sommets de la grille : le cercle du haut du fut de
// chaque colonne (centre sur son axe, rayon rayonHaut), echantillonne, contre
// les polygones interieur et exterieur de la sous-face. Marges en d, positives
// si le cercle est couvert. Le polygone interieur, inscrit, s'ecarte vers
// l'axe : il couvre. Le polygone exterieur coupe le cercle de part et d'autre
// de l'axe theta_k, ou sa corde recule lineairement quand le cercle recule au
// second ordre : depassement d'au plus rayonHaut h^2 / 8, h = 2 pi / N.
TEST (TEST_cgarchi_tholos_entablature, c2_between_the_grid_vertices_the_shaft_top_passes_the_soffit_by_at_most_r_h2_over_8)
{
	const Anchors a = ReadAnchors ();
	struct Case
	{
		const char *segments;
		int         n;
	};
	for (const Case &c : {Case {"384", 384}, Case {"64", 96}})
	{
		SCOPED_TRACE (std::string ("segments = ") + c.segments);
		const Derivation r = DeriveDefault (c.segments);
		ASSERT_EQ (r.fault, "");
		const std::vector<Point> e = PartPositions (r.sink, kEntablaturePart);
		double zMin = std::numeric_limits<double>::infinity ();
		for (const Point &p : e)
			zMin = std::min (zMin, p[2]);
		double soffitIn = std::numeric_limits<double>::infinity (), soffitOut = 0.0;
		for (const Point &p : e)
			if (p[2] == zMin)
			{
				soffitIn = std::min (soffitIn, std::hypot (p[0], p[1]));
				soffitOut = std::max (soffitOut, std::hypot (p[0], p[1]));
			}
		constexpr int kSamples = 20000;
		double outerMargin = std::numeric_limits<double>::infinity (), innerMargin = outerMargin;
		for (int k = 0; k < kColumns; ++k)
		{
			const double theta = AxisDegrees (k, kColumns) * kPi / 180.0;
			for (int i = 0; i < kSamples; ++i)
			{
				const double t = 2.0 * kPi * i / kSamples;
				const double x = a.rayon * std::cos (theta) + a.rayonHaut * std::cos (t);
				const double y = a.rayon * std::sin (theta) + a.rayonHaut * std::sin (t);
				double phi = std::atan2 (y, x);
				if (phi < 0.0)
					phi += 2.0 * kPi;
				const double rho = std::hypot (x, y);
				outerMargin = std::min (outerMargin, InscribedPolygonRadius (soffitOut, c.n, phi) - rho);
				innerMargin = std::min (innerMargin, rho - InscribedPolygonRadius (soffitIn, c.n, phi));
			}
		}
		const std::string prefix = std::string ("c2.N") + std::to_string (c.n);
		// Fleche de la corde exterieure, au milieu d'un pas, rapportee au
		// cercle des nus exterieurs (annulus, et non le cercle d'un fut).
		const double h = 2.0 * kPi / c.n;
		Report (prefix + ".outer_chord_sag", soffitOut * (1.0 - std::cos (h / 2.0)));
		Report (prefix + ".shaft_top_outer_margin", outerMargin);
		Report (prefix + ".shaft_top_inner_margin", innerMargin);
		const double bound = a.rayonHaut * h * h / 8.0;
		Report (prefix + ".r_h2_over_8", bound);
		EXPECT_LT (outerMargin, 0.0);
		EXPECT_GE (outerMargin, -(bound + 1e-6));
		EXPECT_GE (innerMargin, -1e-6);
	}
}

// Constat B2 de la revue H3 : scenario d'une demi-largeur sous la resolution
// float du rayon des axes. Desactive : il fixe une limite de la bibliotheque
// (Dt-220), il ne la teste pas ; a lancer par --gtest_also_run_disabled_tests.
TEST (TEST_cgarchi_tholos_entablature, DISABLED_b2_a_half_width_below_the_float_resolution_is_not_refused)
{
	const std::string text = "grammar essai-b2/v2\nuses tholos\naxiom A\nA --> {\n"
	                         "    tholos.colonne(\"ionique\") {\n        module = 1e-9 m\n        elancement = 1 ratio\n    } -> co\n"
	                         "    tholos.anneau(co) {\n        rayon = 1 m\n        colonnes = 1 1\n        phase = 90 deg\n    } -> an\n"
	                         "    tholos.entablement(an, \"symetrique\") {\n        segments = 8 1\n    }\n}\n";
	const Derivation r = DeriveWith (LoadWith (text), {});
	Report ("b2.fault", r.fault.empty () ? "aucune" : r.fault);
	ASSERT_EQ (r.fault, "");
	ASSERT_EQ (r.sink.Parts ().size (), 1u);
	std::set<float> radii;
	for (const Point &p : PartPositions (r.sink, 0))
		radii.insert (static_cast<float> (std::hypot (p[0], p[1])));
	Report ("b2.distinct_float_radii", static_cast<double> (radii.size ()));
	const MeshValidationReport report = ValidateMesh (*PartMesh (r.sink, 0));
	const std::string defects = Defects (report);
	Report ("b2.defects", defects.empty () ? "aucun" : defects);
	Report ("b2.signed_volume", report.signedVolume);
}

TEST (TEST_cgarchi_tholos_entablature, c3_volume_is_the_polygonal_pappus_volume)
{
	const std::vector<SectionPoint> reference = ReferenceSection (ReadAnchors ());
	struct Case
	{
		const char *segments;
		int         n;
	};
	for (const Case &c : {Case {"384", 384}, Case {"64", 96}})
	{
		SCOPED_TRACE (std::string ("segments = ") + c.segments);
		const Derivation r = DeriveDefault (c.segments);
		ASSERT_EQ (r.fault, "");
		EXPECT_EQ (r.sink.Parts ()[kEntablaturePart].vertexCount, reference.size () * static_cast<unsigned> (c.n));
		const MeshValidationReport report = ValidateMesh (*PartMesh (r.sink, kEntablaturePart));
		const double predicted = PolygonalVolume (reference, c.n);
		const double relative = report.signedVolume / predicted - 1.0;
		Report (std::string ("c3.N") + std::to_string (c.n) + ".volume", report.signedVolume);
		Report (std::string ("c3.N") + std::to_string (c.n) + ".relative_error", relative);
		EXPECT_LE (std::fabs (relative), 1e-5);
	}
}

TEST (TEST_cgarchi_tholos_entablature, c4_the_cut_at_each_column_axis_is_the_scaled_section)
{
	const Derivation r = DeriveDefault ();
	ASSERT_EQ (r.fault, "");
	const std::vector<SectionPoint> reference = ReferenceSection (ReadAnchors ());
	const std::vector<Point> e = PartPositions (r.sink, kEntablaturePart);
	const int n = 384;
	double worst = 0.0;
	for (int k = 0; k < kColumns; ++k)
	{
		SCOPED_TRACE ("colonne " + std::to_string (k));
		const double theta = AxisDegrees (k, kColumns) * kPi / 180.0;
		const double c = std::cos (theta), s = std::sin (theta);
		// Sommets du maillage dans le demi-plan theta_k (a moins d'un demi-pas).
		std::size_t inPlane = 0;
		for (const Point &p : e)
		{
			const double delta = std::remainder (std::atan2 (p[1], p[0]) - theta, 2.0 * kPi);
			if (std::fabs (delta) < kPi / n)
				++inPlane;
		}
		EXPECT_EQ (inPlane, reference.size ());
		std::set<std::size_t> matched;
		for (const SectionPoint &q : reference)
		{
			const Point expected {q[0] * c, q[0] * s, q[1]};
			double best = std::numeric_limits<double>::infinity ();
			std::size_t bestIndex = 0;
			for (std::size_t v = 0; v < e.size (); ++v)
			{
				const double gap = std::hypot (std::hypot (e[v][0] - expected[0], e[v][1] - expected[1]), e[v][2] - expected[2]);
				if (gap < best)
				{
					best = gap;
					bestIndex = v;
				}
			}
			worst = std::max (worst, best);
			matched.insert (bestIndex);
		}
		EXPECT_EQ (matched.size (), reference.size ());
	}
	Report ("c4.worst_vertex_gap_d", worst);
	EXPECT_LE (worst, 1e-6);
}

TEST (TEST_cgarchi_tholos_entablature, c5_the_entablature_is_a_valid_closed_solid)
{
	const Derivation r = DeriveDefault ();
	ASSERT_EQ (r.fault, "");
	MeshValidationOptions options;
	options.expectedComponents = 1;
	const MeshValidationReport report = ValidateMesh (*PartMesh (r.sink, kEntablaturePart), options);
	const std::string defects = Defects (report);
	Report ("c5.defects", defects.empty () ? "aucun" : defects);
	Report ("c5.components", static_cast<double> (report.components));
	EXPECT_EQ (defects, "");
	EXPECT_TRUE (report.IsValid ());
	EXPECT_GT (report.signedVolume, 0.0);
}

// ---------------------------------------------------------------------------
// TH-14 : l'entablement lit la colonne et l'anneau qu'on lui donne
// ---------------------------------------------------------------------------

// Colonne d'elancement 1 (haut a 9 d environ, et non 10 d), d = 1,2 m, anneau
// de 8 colonnes au rayon 4,5 m : pied, diametre, rayon des axes et rayon du
// haut du fut ne peuvent venir que des objets.
const char *const kOtherRingGrammar = "grammar essai-autre-anneau/v2\n"
                                      "uses tholos\n"
                                      "uses essai\n"
                                      "axiom A\n"
                                      "A --> {\n"
                                      "    tholos.colonne(\"ionique\") {\n"
                                      "        module = 0.6 m\n"
                                      "        elancement = 1 ratio\n"
                                      "    } -> co\n"
                                      "    tholos.anneau(co) {\n"
                                      "        rayon = 4.5 m\n"
                                      "        colonnes = 8 1\n"
                                      "        phase = 270 + 180 / 8 deg\n"
                                      "    } -> an\n"
                                      "    essai.lire {\n"
                                      "        hauteur = co.hauteur m\n"
                                      "        hauteurChapiteau = co.hauteurChapiteau m\n"
                                      "        rayonHaut = co.rayonHaut m\n"
                                      "        rayon = an.rayon m\n"
                                      "    }\n"
                                      "    tholos.entablement(an, \"symetrique\") {\n"
                                      "        segments = 64 1\n"
                                      "    }\n"
                                      "}\n";

TEST (TEST_cgarchi_tholos_entablature, th14_the_entablature_reads_the_column_and_the_ring_it_is_given)
{
	const double d = 1.2;
	Anchors a;
	std::any context (&a);
	const Derivation r = DeriveWith (LoadWith (kOtherRingGrammar, true), {}, &context);
	ASSERT_EQ (r.fault, "");
	ASSERT_EQ (a.reads, 1);
	ASSERT_EQ (r.sink.Parts ().size (), 1u);
	EXPECT_EQ (r.sink.Parts ()[0].terminal, "tholos.entablement");

	const std::vector<SectionPoint> reference = ReferenceSection (a, d);
	double refRMin = std::numeric_limits<double>::infinity (), refRMax = 0.0, refZMax = -refRMin;
	for (const SectionPoint &q : reference)
	{
		refRMin = std::min (refRMin, q[0]);
		refRMax = std::max (refRMax, q[0]);
		refZMax = std::max (refZMax, q[1]);
	}
	const std::vector<Point> e = PartPositions (r.sink, 0);
	EXPECT_EQ (e.size (), reference.size () * 64u);
	double rMin = std::numeric_limits<double>::infinity (), rMax = 0.0, zMin = rMin, zMax = -rMin;
	for (const Point &p : e)
	{
		const double rho = std::hypot (p[0], p[1]);
		rMin = std::min (rMin, rho);
		rMax = std::max (rMax, rho);
		zMin = std::min (zMin, p[2]);
		zMax = std::max (zMax, p[2]);
	}
	double soffitIn = std::numeric_limits<double>::infinity (), soffitOut = 0.0;
	for (const Point &p : e)
		if (p[2] == zMin)
		{
			soffitIn = std::min (soffitIn, std::hypot (p[0], p[1]));
			soffitOut = std::max (soffitOut, std::hypot (p[0], p[1]));
		}
	Report ("th14.anchor_hauteur_over_d", a.hauteur / d);
	Report ("th14.foot_minus_anchor_hauteur", zMin - a.hauteur);
	Report ("th14.height_over_d_minus_199_168", (zMax - zMin) / d - kHeight);
	Report ("th14.soffit_inner_minus_shaft_inner_face", soffitIn - (a.rayon - a.rayonHaut));
	Report ("th14.soffit_outer_minus_shaft_outer_face", soffitOut - (a.rayon + a.rayonHaut));
	Report ("th14.r_min_minus_reference", rMin - refRMin);
	Report ("th14.r_max_minus_reference", rMax - refRMax);
	// Pied sur l'ancre hauteur (9 d environ), a l'arrondi float pres.
	EXPECT_EQ (zMin, static_cast<double> (static_cast<float> (a.hauteur)));
	EXPECT_NEAR (zMax, refZMax, 1e-6);
	EXPECT_NEAR (zMax - zMin, kHeight * d, 2e-6);
	// Sous-face de nu a nu du haut du fut, autour du cercle des axes de l'anneau.
	EXPECT_NEAR (soffitIn, a.rayon - a.rayonHaut, 1e-6);
	EXPECT_NEAR (soffitOut, a.rayon + a.rayonHaut, 1e-6);
	EXPECT_NEAR (rMin, refRMin, 1e-6);
	EXPECT_NEAR (rMax, refRMax, 1e-6);
}

// ---------------------------------------------------------------------------
// Refus du terminal
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_entablature, terminal_refusals)
{
	const std::string column = "    tholos.colonne(\"ionique\") {\n        module = 0.5 m\n        elancement = 1 ratio\n    } -> co\n";
	const auto ring = [] (const char *rayon, const char *colonnes, const char *phase) {
		return std::string ("    tholos.anneau(co) {\n        rayon = ") + rayon + " m\n        colonnes = " + colonnes +
		       " 1\n        phase = " + phase + " deg\n    } -> an\n";
	};
	const auto entablature = [] (const char *face, const char *placement = "") {
		return std::string ("    tholos.entablement(an, \"") + face + "\") {\n        segments = 64 1\n    }" + placement + "\n";
	};
	struct Case
	{
		const char *name;
		std::string body;
		const char *motif;
	};
	const Case cases[] = {
		{"face inconnue", column + ring ("4.3", "12", "285") + entablature ("plate"),
		 "tholos.entablement : face \"plate\" inconnue (symetrique, dos_plan)"},
		{"entablement place", column + ring ("4.3", "12", "285") + entablature ("symetrique", " @ (0, 0, 1)"),
		 "tholos.entablement : placement non admis"},
		// n = 12, segments 64 : N = 96 ; phase 1 deg : 96 / 360 non entier.
		{"hors de la grille", column + ring ("4.3", "12", "1") + entablature ("symetrique"),
		 "tholos.entablement : axes de l'anneau hors de la grille de la revolution : phase x N / 360 = 0.266666667 non entier "
		 "(phase 1 deg, N = 96)"},
		// Une colonne au rayon 0,5 : la face interieure passerait l'axe.
		{"face interieure sur l'axe", column + ring ("0.5", "1", "90") + entablature ("symetrique"),
		 "tholos.entablement : TholosEntablatureSection : face interieure sur l'axe"},
	};
	for (const Case &c : cases)
	{
		SCOPED_TRACE (c.name);
		const std::string text = "grammar essai-entablement/v2\nuses tholos\naxiom A\nA --> {\n" + c.body + "}\n";
		const Derivation r = DeriveWith (LoadWith (text), {});
		EXPECT_EQ (r.fault.rfind ("primitive|", 0), 0u) << r.fault;
		EXPECT_EQ (r.subject, "tholos.entablement") << r.fault;
		EXPECT_NE (r.fault.find (c.motif), std::string::npos) << r.fault;
		EXPECT_EQ (r.sink.Parts ().size (), 0u);
	}
}
