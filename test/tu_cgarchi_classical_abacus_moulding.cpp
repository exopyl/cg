#include <gtest/gtest.h>

#include <algorithm>
#include <iostream>
#include <iterator>
#include <cmath>
#include <cstddef>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include <cgarchi/classical_acanthus.h>
#include <cgarchi/classical_column_detail.h>
#include <cgarchi/classical_greek_doric_column.h>
#include <cgarchi/classical_lathe.h>
#include <cgarchi/classical_orders.h>
#include <cgarchi/classical_profile.h>
#include <cgarchi/parameterized_classical.h>
#include <cgarchi/shape_grammar_column.h>
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/mesh_validation.h"
#include "greek_doric_test_support.h"

// Mouluration haute de l'abaque corinthien (lot 8, acanthus_improvements.md § 22) : le tour raffine les anneaux du
// haut de B au haut de A (AbacusMouldingRefinement) et ferme le dessus en anneaux decales ; les autres ordres, les
// autres sources et la colonne dorique grecque des temples gardent le tour sans raffinement.

using cgarchi::ClassicalColumnSettings;
namespace cl = cgarchi::classical;

namespace
{

constexpr double kPi = 3.14159265358979323846;

double AngleAt (const float *a, const float *b, const float *c)
{
	double u[3], v[3];
	for (int i = 0; i < 3; ++i)
	{
		u[i] = static_cast<double> (b[i]) - a[i];
		v[i] = static_cast<double> (c[i]) - a[i];
	}
	const double w[3] = {u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]};
	return std::atan2 (std::sqrt (w[0] * w[0] + w[1] * w[1] + w[2] * w[2]), u[0] * v[0] + u[1] * v[1] + u[2] * v[2]) * 180.0 / kPi;
}

double SmallestAngle (const Mesh &m, unsigned f)
{
	float p[3][3];
	for (unsigned k = 0; k < 3; ++k)
		m.GetVertex (static_cast<unsigned> (m.GetFaceVertex (f, k)), p[k]);
	return std::min ({AngleAt (p[0], p[1], p[2]), AngleAt (p[1], p[2], p[0]), AngleAt (p[2], p[0], p[1])});
}

ClassicalColumnSettings Corinthian (cl::OrnamentDetail level, bool tendrils, bool joint)
{
	ClassicalColumnSettings s;
	s.order = static_cast<int> (cl::Order::Corinthian);
	s.capitalOrnaments = static_cast<int> (level);
	s.cornerTendrils = tendrils;
	s.jointHelices = joint;
	return s;
}

// Les 13 colonnes du critere : none, puis light, heavy et sculpted avec et sans vrilles et helices jointives.
std::vector<ClassicalColumnSettings> CriterionColumns ()
{
	std::vector<ClassicalColumnSettings> columns {Corinthian (cl::OrnamentDetail::None, false, false)};
	for (cl::OrnamentDetail level : {cl::OrnamentDetail::Light, cl::OrnamentDetail::Heavy, cl::OrnamentDetail::Sculpted})
		for (bool tendrils : {false, true})
			for (bool joint : {false, true})
				columns.push_back (Corinthian (level, tendrils, joint));
	return columns;
}

std::string Describe (const ClassicalColumnSettings &s)
{
	return "ornements " + std::to_string (s.capitalOrnaments) + ", vrilles " + std::to_string (s.cornerTendrils) + ", jointives " +
	       std::to_string (s.jointHelices);
}

bool SameVertices (const Mesh &a, const Mesh &b, unsigned count)
{
	if (a.GetNVertices () < count || b.GetNVertices () < count)
		return false;
	for (unsigned i = 0; i < count; ++i)
	{
		float p[3], q[3];
		a.GetVertex (i, p);
		b.GetVertex (i, q);
		if (p[0] != q[0] || p[1] != q[1] || p[2] != q[2])
			return false;
	}
	return true;
}

// Le tour seul, sans raffinement, au reglage de la colonne.
std::unique_ptr<Mesh> UnrefinedLathe (const cl::OrderData &order, const ClassicalColumnSettings &s, const cl::ColumnProfile &profile)
{
	cl::LatheOptions lathe;
	lathe.radialSegments = s.radialSegments;
	lathe.scale = cl::detail::LatheScale (order, s);
	return cl::LatheColumnProfile (profile, lathe);
}

bool SameMeshPrefix (const Mesh &column, const Mesh &lathe)
{
	if (column.GetNFaces () < lathe.GetNFaces () || !SameVertices (column, lathe, lathe.GetNVertices ()))
		return false;
	for (unsigned f = 0; f < lathe.GetNFaces (); ++f)
		for (unsigned k = 0; k < 3; ++k)
			if (column.GetFaceVertex (f, k) != lathe.GetFaceVertex (f, k))
				return false;
	return true;
}

// Rayon, dans la direction t, de la corde de l'anneau entre les angles a0 et a1.
double ChordRadius (const cl::Ring &ring, double a0, double a1, double t)
{
	const double r0 = ring.RadiusAt (a0), r1 = ring.RadiusAt (a1);
	const double p0x = r0 * std::cos (a0), p0y = r0 * std::sin (a0);
	const double dx = r1 * std::cos (a1) - p0x, dy = r1 * std::sin (a1) - p0y;
	const double ux = std::cos (t), uy = std::sin (t);
	return (p0x * dy - p0y * dx) / (ux * dy - uy * dx);
}

std::size_t Count (const std::string &text, const std::string &part)
{
	std::size_t n = 0;
	for (std::size_t at = text.find (part); at != std::string::npos; at = text.find (part, at + part.size ()))
		++n;
	return n;
}

} // namespace

// Critere du lot 8 : aucun triangle d'angle < 5 degres sur la mouluration haute de l'abaque (membres B et A : dessous,
// flancs, ressaut du listel, talon, dessus), sur les 13 colonnes. Zone : triangles du tour (sommets d'indice inferieur
// au nombre de sommets de la colonne none, prefixe verifie egal au bit) entierement a la hauteur du pied de B ou
// au-dessus. Le tour est le meme a tous les niveaux d'ornement.
TEST (TEST_cgarchi_classical_abacus_moulding, the_abacus_moulding_has_no_triangle_under_five_degrees)
{
	const cl::OrderData &order = cl::ClassicalOrders ().Get (cl::Order::Corinthian);
	cl::ColumnProfile profile;
	const std::unique_ptr<Mesh> bare = cgarchi::BuildClassicalColumnMesh (Corinthian (cl::OrnamentDetail::None, false, false), &profile);
	const std::optional<cl::LatheRefinement> refinement = cl::AbacusMouldingRefinement (order, profile);
	ASSERT_TRUE (refinement.has_value ());
	const double scale = cl::detail::LatheScale (order, Corinthian (cl::OrnamentDetail::None, false, false));
	const float foot = static_cast<float> (profile.vertices[refinement->first - 1].y * scale);
	const float top = static_cast<float> (profile.vertices.back ().y * scale);
	const unsigned latheVertices = bare->GetNVertices ();
	for (const ClassicalColumnSettings &s : CriterionColumns ())
	{
		SCOPED_TRACE (Describe (s));
		const std::unique_ptr<Mesh> column = cgarchi::BuildClassicalColumnMesh (s);
		ASSERT_TRUE (SameVertices (*column, *bare, latheVertices));
		unsigned zone = 0, onTop = 0;
		double smallest = 180.0;
		for (unsigned f = 0; f < column->GetNFaces (); ++f)
		{
			bool inside = true, flatTop = true;
			for (unsigned k = 0; k < 3 && inside; ++k)
			{
				const unsigned v = static_cast<unsigned> (column->GetFaceVertex (f, k));
				float p[3];
				column->GetVertex (v, p);
				inside = v < latheVertices && p[2] >= foot;
				flatTop = flatTop && p[2] == top;
			}
			if (!inside)
				continue;
			++zone;
			onTop += flatTop ? 1 : 0;
			smallest = std::min (smallest, SmallestAngle (*column, f));
		}
		EXPECT_GT (zone, 0u);
		EXPECT_GT (onTop, 0u);
		EXPECT_GE (smallest, 5.0);
	}
}

// Critere du lot 8 : les 13 colonnes n'ont aucune arete non manifold, par indices et a sommets soudes avant Mesh::Repair,
// ni apres ; et la reparation ne retire aucune face ni n'ouvre de bord.
TEST (TEST_cgarchi_classical_abacus_moulding, the_columns_have_no_non_manifold_edge_before_and_after_repair)
{
	for (const ClassicalColumnSettings &s : CriterionColumns ())
	{
		SCOPED_TRACE (Describe (s));
		Mesh column (*cgarchi::BuildClassicalColumnMesh (s));
		unsigned edges = 0, vertices = 0;
		column.CountNonManifold (edges, vertices);
		EXPECT_EQ (edges, 0u);
		const unsigned faces = column.GetNFaces ();
		const Mesh::RepairStats st = column.Repair ();
		EXPECT_EQ (st.nonManifoldEdgesBefore, 0u);
		EXPECT_EQ (st.nonManifoldEdgesAfter, 0u);
		EXPECT_EQ (st.facesAfter, faces);
		std::vector<unsigned> nonManifold, borders;
		column.GetTopologicIssues (nonManifold, borders);
		EXPECT_TRUE (borders.empty ());
	}
}

// Le raffinement n'est pose que pour le corinthien de Vignole : pour chaque autre ordre et chaque autre source,
// AbacusMouldingRefinement ne rend rien et le maillage de la colonne commence par le tour sans raffinement, sommets et
// faces egaux ; la colonne dorique grecque des temples est le tour sans raffinement de son profil. Le corinthien de
// Vignole, lui, en differe. Configurations constructibles figees : Vignole et Scamozzi (cinq ordres), Serlio
// (toscan, dorique), Palladio (toscan) ; les autres sont refusees, Vitruve n'a pas de composite.
TEST (TEST_cgarchi_classical_abacus_moulding, only_the_vignole_corinthian_refines_its_lathe)
{
	// Bit o : ordre o constructible, par source (Vignole, Vitruve, Serlio, Palladio, Scamozzi).
	constexpr unsigned kConstructible[] = {0x1Fu, 0x00u, 0x03u, 0x01u, 0x1Fu};
	ASSERT_EQ (std::size (kConstructible), static_cast<std::size_t> (cl::kOrderSourceCount));
	int compared = 0;
	for (int source = 0; source < cl::kOrderSourceCount; ++source)
		for (int o = 0; o < cl::kOrderCount; ++o)
		{
			SCOPED_TRACE (std::to_string (source) + " / " + std::to_string (o));
			const cl::OrdersData &data = cl::ClassicalOrders (static_cast<cl::OrderSource> (source));
			const cl::OrderData *order = data.Find (static_cast<cl::Order> (o));
			EXPECT_EQ (order == nullptr, source == 1 && o == static_cast<int> (cl::Order::Composite));
			if (!order)
				continue;
			ClassicalColumnSettings s;
			s.source = source;
			s.order = o;
			cl::ColumnProfile profile;
			const bool expected = (kConstructible[source] >> o) & 1u;
			if (!expected)
			{
				EXPECT_THROW (cgarchi::BuildClassicalColumnMesh (s, &profile), std::invalid_argument);
				continue;
			}
			const std::unique_ptr<Mesh> column = cgarchi::BuildClassicalColumnMesh (s, &profile);
			const bool vignoleCorinthian = source == 0 && o == static_cast<int> (cl::Order::Corinthian);
			EXPECT_EQ (cl::AbacusMouldingRefinement (*order, profile).has_value (), vignoleCorinthian);
			EXPECT_EQ (SameMeshPrefix (*column, *UnrefinedLathe (*order, s, profile)), !vignoleCorinthian);
			++compared;
		}
	EXPECT_EQ (compared, 13);

	const cl::GreekDoricColumnSettings greek = cgarchi_test::SyntheticGreekDoricColumnSettings ();
	cl::ColumnProfile profile;
	const std::unique_ptr<Mesh> doric = cl::BuildGreekDoricColumnMesh (greek, &profile);
	cl::LatheOptions lathe;
	lathe.radialSegments = greek.radialSegments;
	EXPECT_TRUE (SameMeshPrefix (*doric, *cl::LatheColumnProfile (profile, lathe)));
	EXPECT_EQ (doric->GetNFaces (), cl::LatheColumnProfile (profile, lathe)->GetNFaces ());
}

// Domaine du raffinement : anneaux hors du profil, premier anneau raffine, premier apres le dernier, corde ou pas
// du dessus non fini ou <= 0, corde ou pas assez petits pour depasser kMaxRefinedAngles ou kMaxRefinedTopVertices
// refuses, message prefixe par LatheColumnProfile ; dessus raffine qui n'est pas un carre concave creuse refuse.
TEST (TEST_cgarchi_classical_abacus_moulding, an_invalid_refinement_is_refused)
{
	const cl::OrderData &order = cl::ClassicalOrders ().Get (cl::Order::Corinthian);
	cl::ColumnProfile profile;
	cgarchi::BuildClassicalColumnMesh (Corinthian (cl::OrnamentDetail::None, false, false), &profile);
	const cl::LatheRefinement valid = *cl::AbacusMouldingRefinement (order, profile);
	const std::size_t n = profile.vertices.size ();
	// Message du refus, vide s'il n'y a pas de refus.
	auto refusal = [&] (cl::LatheRefinement r) -> std::string {
		cl::LatheOptions lathe;
		lathe.refinement = r;
		try
		{
			cl::LatheColumnProfile (profile, lathe);
		}
		catch (const std::invalid_argument &e)
		{
			return e.what ();
		}
		return "";
	};
	auto startsWith = [] (const std::string &text, const std::string &head) { return text.rfind (head, 0) == 0; };
	EXPECT_EQ (refusal (valid), "");
	cl::LatheRefinement r = valid;
	r.first = 0;
	EXPECT_TRUE (startsWith (refusal (r), "LatheColumnProfile : premier anneau raffine 0 :")) << refusal (r);
	r = valid;
	r.last = n;
	EXPECT_TRUE (startsWith (refusal (r), "LatheColumnProfile : dernier anneau raffine " + std::to_string (n) + " hors du profil"))
	    << refusal (r);
	r = valid;
	r.first = valid.last + 1;
	EXPECT_TRUE (startsWith (refusal (r), "LatheColumnProfile : premier anneau raffine " + std::to_string (valid.last + 1) +
	                                          " apres le dernier " + std::to_string (valid.last)))
	    << refusal (r);
	for (double chord : {0.0, -1.0, std::numeric_limits<double>::quiet_NaN (), std::numeric_limits<double>::infinity ()})
	{
		r = valid;
		r.maxChord = chord;
		EXPECT_TRUE (startsWith (refusal (r), "LatheColumnProfile : corde maximale non finie ou <= 0")) << chord;
		r = valid;
		r.topStep = chord;
		EXPECT_TRUE (startsWith (refusal (r), "LatheColumnProfile : pas du dessus non fini ou <= 0")) << chord;
	}
	// Bornes : 1e-3 p depasse le total de la grille fine, 1e-12 p le compte d'un secteur ; 0,01 p le total du dessus,
	// 1e-12 p le compte d'une face.
	for (double chord : {1e-3, 1e-12})
	{
		r = valid;
		r.maxChord = chord;
		EXPECT_EQ (refusal (r), "LatheColumnProfile : grille fine de plus de 65536 angles : corde maximale trop petite") << chord;
	}
	r = valid;
	r.topStep = 0.01;
	EXPECT_EQ (refusal (r), "LatheColumnProfile : dessus raffine : plus de 4194304 sommets : pas du dessus trop petit");
	r.topStep = 1e-12;
	EXPECT_EQ (refusal (r), "LatheColumnProfile : dessus raffine : plus de 65536 segments par face : pas du dessus trop petit");
	// Dessus raffine sur le tailloir du toscan : carre, refuse.
	ClassicalColumnSettings s;
	s.order = static_cast<int> (cl::Order::Tuscan);
	cl::ColumnProfile square;
	cgarchi::BuildClassicalColumnMesh (s, &square);
	cl::LatheOptions lathe;
	lathe.refinement = cl::LatheRefinement {square.vertices.size () - 2, square.vertices.size () - 1, 1.5, 2.0};
	EXPECT_THROW (cl::LatheColumnProfile (square, lathe), std::invalid_argument);
}

// Profils partiels du corinthien de Vignole par la grammaire (chapiteau absent, filtre, empile deux fois) : pas de
// raffinement, et le terminal tour rend le tour sans raffinement de ce profil, sommets et faces egaux.
TEST (TEST_cgarchi_classical_abacus_moulding, a_partial_vignole_corinthian_profile_keeps_the_plain_lathe)
{
	const std::string capital = "colonne.bloc(p5, \"chapiteau\", \"tous\") -> p6";
	const std::string full (cgarchi::shape_grammar::ColumnOrdersGrammarText ());
	ASSERT_EQ (Count (full, capital), 1u);
	struct Variant
	{
		const char *name, *replacement;
	};
	const Variant variants[] = {
	    {"sans chapiteau", "colonne.passe(p5) -> p6"},
	    {"chapiteau filtre", "colonne.bloc(p5, \"chapiteau\", \"hors_module\") -> p6"},
	    {"chapiteau empile", "colonne.bloc(p5, \"chapiteau\", \"tous\") -> q5\n    colonne.bloc(q5, \"chapiteau\", \"tous\") -> p6"},
	};
	const cl::OrderData &order = cl::ClassicalOrders ().Get (cl::Order::Corinthian);
	const ClassicalColumnSettings s = Corinthian (cl::OrnamentDetail::None, false, false);
	for (const Variant &v : variants)
	{
		SCOPED_TRACE (v.name);
		std::string text = full;
		text.replace (text.find (capital), capital.size (), v.replacement);
		const auto grammar = cgarchi::shape_grammar::LoadColumnGrammar (text, std::string (v.name) + ".grammar");
		cl::ColumnProfile profile;
		std::unique_ptr<Mesh> mesh;
		try
		{
			mesh = cgarchi::shape_grammar::BuildColumnGrammarMesh (grammar, s, &profile);
		}
		catch (const std::exception &e)
		{
			ADD_FAILURE () << e.what ();
			continue;
		}
		EXPECT_FALSE (cl::AbacusMouldingRefinement (order, profile).has_value ());
		const std::unique_ptr<Mesh> plain = UnrefinedLathe (order, s, profile);
		EXPECT_TRUE (SameMeshPrefix (*mesh, *plain));
		EXPECT_EQ (mesh->GetNFaces (), plain->GetNFaces ());
		EXPECT_EQ (mesh->GetNVertices (), plain->GetNVertices ());
	}
}

// Chemins de grilles mixtes : corinthien de Vignole a 8, 16, 48 et 256 segments radiaux, avec et sans piedestal et
// entablement (l'entablement fait passer la grille fine a la grille grossiere sous l'architrave) : maillage valide
// (ValidateMesh, auto-intersections comprises) et aucune arete non manifold apres Mesh::Repair.
TEST (TEST_cgarchi_classical_abacus_moulding, the_refined_lathe_is_valid_in_every_segmentation)
{
	for (int radial : {8, 16, 48, 256})
		for (bool pedestal : {false, true})
			for (bool entablature : {false, true})
			{
				ClassicalColumnSettings s = Corinthian (cl::OrnamentDetail::None, false, false);
				s.radialSegments = radial;
				s.pedestal = pedestal;
				s.entablature = entablature;
				SCOPED_TRACE ("segments radiaux " + std::to_string (radial) + ", piedestal " + std::to_string (pedestal) + ", entablement " +
				              std::to_string (entablature));
				Mesh column (*cgarchi::BuildClassicalColumnMesh (s));
				const MeshValidationReport report = ValidateMesh (column);
				std::string defects;
				for (std::size_t k = 0; k < kMeshDefectCount; ++k)
					if (report.counts[k] > 0)
						defects += std::string (MeshDefectName (static_cast<MeshDefect> (k))) + " " + std::to_string (report.counts[k]) + " ; ";
				EXPECT_TRUE (report.IsValid ()) << defects;
				const Mesh::RepairStats st = column.Repair ();
				EXPECT_EQ (st.nonManifoldEdgesAfter, 0u);
			}
}

// Retrait du maillage raffine sous l'ornement : pour chaque sommet d'ornement (fleuron, volutes, helices, vrilles,
// feuilles) a la hauteur de la mouluration raffinee et a moins de 0,25 p de la surface grossiere que lit l'ornement
// (CapitalTour), l'ecart entre cette surface et la surface fine (anneaux interpoles en hauteur) a son angle et a sa
// hauteur reste sous kOrnamentRetreatBound (registre AC-128, Dt-133). En parties.
TEST (TEST_cgarchi_classical_abacus_moulding, the_refined_lathe_stays_close_under_the_ornament)
{
	constexpr double kOrnamentRetreatBound = 0.011;
	const cl::OrderData &order = cl::ClassicalOrders ().Get (cl::Order::Corinthian);
	for (const ClassicalColumnSettings &s : CriterionColumns ())
	{
		if (s.capitalOrnaments == static_cast<int> (cl::OrnamentDetail::None))
			continue;
		SCOPED_TRACE (Describe (s));
		ClassicalColumnSettings bareSettings = s;
		bareSettings.capitalOrnaments = static_cast<int> (cl::OrnamentDetail::None);
		cl::ColumnProfile profile;
		const std::unique_ptr<Mesh> bare = cgarchi::BuildClassicalColumnMesh (bareSettings, &profile);
		const std::unique_ptr<Mesh> column = cgarchi::BuildClassicalColumnMesh (s);
		const std::optional<cl::LatheRefinement> ref = cl::AbacusMouldingRefinement (order, profile);
		ASSERT_TRUE (ref.has_value ());
		const double scale = cl::detail::LatheScale (order, s);
		cl::LatheOptions lathe;
		lathe.radialSegments = s.radialSegments;
		lathe.scale = scale;
		const std::vector<double> coarse = cl::LatheAngles (profile, lathe);
		const double y0 = profile.vertices[ref->first - 1].y, y1 = profile.vertices[ref->last].y;
		unsigned near = 0;
		double worst = 0.0;
		for (unsigned v = bare->GetNVertices (); v < column->GetNVertices (); ++v)
		{
			float p[3];
			column->GetVertex (v, p);
			const double y = p[2] / scale;
			if (y < y0 || y > y1)
				continue;
			std::size_t i = ref->first - 1;
			while (i + 1 < ref->last && profile.vertices[i + 1].y < y)
				++i;
			const double ya = profile.vertices[i].y, yb = profile.vertices[i + 1].y;
			const double w = yb > ya ? (y - ya) / (yb - ya) : 0.0;
			double t = std::atan2 (static_cast<double> (p[1]), static_cast<double> (p[0]));
			if (t < 0.0)
				t += 2.0 * kPi;
			std::size_t k = 0;
			while (k + 1 < coarse.size () && coarse[k + 1] <= t)
				++k;
			const double a0 = coarse[k], a1 = k + 1 < coarse.size () ? coarse[k + 1] : coarse[0] + 2.0 * kPi;
			const cl::Ring &ra = profile.vertices[i].ring, &rb = profile.vertices[i + 1].ring;
			const double coarseRadius = (1.0 - w) * ChordRadius (ra, a0, a1, t) + w * ChordRadius (rb, a0, a1, t);
			const double fineBottom = i + 1 == ref->first ? ChordRadius (ra, a0, a1, t) : ra.RadiusAt (t);
			const double fineRadius = (1.0 - w) * fineBottom + w * rb.RadiusAt (t);
			const double d = std::hypot (static_cast<double> (p[0]), static_cast<double> (p[1])) / scale - coarseRadius;
			if (d < -0.05 || d > 0.25)
				continue;
			++near;
			worst = std::max (worst, coarseRadius - fineRadius);
		}
		std::cout << "[ mesure ] " << Describe (s) << " : " << near << " sommets d'ornement proches, retrait max " << worst << " p\n";
		EXPECT_GT (near, 0u);
		EXPECT_LE (worst, kOrnamentRetreatBound);
	}
}
