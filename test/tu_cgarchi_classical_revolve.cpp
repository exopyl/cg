// Primitive de revolution (classical_revolve.h), jalon H1 de la tholos
// (src/cgarchi/docs/tholos_grammar_feasibility.md, paragraphe 5) :
//   (1) ValidateMesh sans defaut : anneau, disque, quart de couronne, section
//       d'entablement de la tholos ;
//   (2) volume = K sin (alpha) / 2 pi x V_Pappus a 1e-5 relatif pres, et le
//       meme critere ecrit pour K + 1 segments echoue (seuil discriminant) ;
//   (3) la rotation de 2 pi / N envoie l'ensemble des sommets sur lui-meme a
//       1e-6 R pres, et celle de 2 pi / (N + 1) ne le fait pas ;
//   (4) refus motives : r < 0, section qui croise l'axe, section non simple,
//       N < 8, et les autres cas du domaine.
//
// Section d'entablement : Vitruve ionique (BuildEntablatureProfile) x 13/17 en
// hauteur et en saillie, d = 1 ; coupe symetrique autour du rayon d'axe des
// colonnes R_axe = 5 d - 25/36 d (demi-plinthe de Vignole ionique, 25/18 d de
// cote) : rayon exterieur R_axe + s ring.radius (y), interieur
// R_axe - s ring.radius (y), s = (13/17) / parties_par_D.
//
// Les valeurs mesurees sont imprimees (std::cout) et enregistrees
// (RecordProperty), a 17 chiffres significatifs.

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <iostream>
#include <limits>
#include <memory>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>

#include <cgarchi/classical_orders.h>
#include <cgarchi/classical_profile.h>
#include <cgarchi/classical_revolve.h>
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/mesh_validation.h"

namespace cl = cgarchi::classical;
using cl::SectionPoint;

namespace
{

constexpr double kPi = 3.14159265358979323846;
constexpr double kVolumeTolerance = 1e-5;     // relatif
constexpr double kSymmetryTolerance = 1e-6;   // relatif au rayon maximal

std::string Real (double x)
{
	char buffer[64];
	std::snprintf (buffer, sizeof buffer, "%.*g", std::numeric_limits<double>::max_digits10, x);
	return buffer;
}

void Report (const std::string &name, double value)
{
	std::cout << "[ H1 ] " << name << " = " << Real (value) << "\n";
	::testing::Test::RecordProperty (name, Real (value));
}

// Integrale de r sur la section, par la formule de Green (valeur absolue :
// independante du sens de parcours). V_Pappus = 2 pi x cette integrale.
double FirstMomentAboutAxis (const std::vector<SectionPoint> &s)
{
	double sum = 0.0;
	for (std::size_t i = 0; i < s.size (); ++i)
	{
		const SectionPoint &p = s[i], &q = s[(i + 1) % s.size ()];
		sum += (q[1] - p[1]) * (p[0] * p[0] + p[0] * q[0] + q[0] * q[0]) / 6.0;
	}
	return std::fabs (sum);
}

// Volume exact d'une revolution polygonale de K segments egaux couvrant `span`.
double PolygonalVolume (const std::vector<SectionPoint> &s, int segments, double span)
{
	return segments * std::sin (span / segments) * FirstMomentAboutAxis (s);
}

// Defauts de ValidateMesh, par nom ; vide si aucun.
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

MeshValidationReport Validate (const Mesh &mesh)
{
	MeshValidationOptions options;
	options.expectedComponents = 1;
	return ValidateMesh (mesh, options);
}

std::vector<std::array<double, 3>> Positions (const Mesh &mesh)
{
	std::vector<std::array<double, 3>> out (mesh.GetNVertices ());
	for (unsigned v = 0; v < mesh.GetNVertices (); ++v)
	{
		float p[3];
		mesh.GetVertex (v, p);
		out[v] = {p[0], p[1], p[2]};
	}
	return out;
}

// Plus grand ecart, sur les sommets, entre l'image par la rotation d'angle
// `angle` autour de Z et le sommet le plus proche ; `bijective` dit si les
// plus proches sont deux a deux distincts.
struct SymmetryMeasure
{
	double maxDistance = 0.0;
	bool   bijective = false;
};

SymmetryMeasure RotationGap (const Mesh &mesh, double angle)
{
	const std::vector<std::array<double, 3>> p = Positions (mesh);
	const double c = std::cos (angle), s = std::sin (angle);
	SymmetryMeasure m;
	std::vector<bool> hit (p.size (), false);
	std::size_t distinct = 0;
	for (const auto &v : p)
	{
		const double x = c * v[0] - s * v[1], y = s * v[0] + c * v[1], z = v[2];
		double best = std::numeric_limits<double>::infinity ();
		std::size_t bestIndex = 0;
		for (std::size_t w = 0; w < p.size (); ++w)
		{
			const double d = std::hypot (std::hypot (p[w][0] - x, p[w][1] - y), p[w][2] - z);
			if (d < best)
			{
				best = d;
				bestIndex = w;
			}
		}
		m.maxDistance = std::max (m.maxDistance, best);
		if (!hit[bestIndex])
		{
			hit[bestIndex] = true;
			++distinct;
		}
	}
	m.bijective = distinct == p.size ();
	return m;
}

double MaxRadius (const std::vector<SectionPoint> &s)
{
	double r = 0.0;
	for (const SectionPoint &p : s)
		r = std::max (r, p[0]);
	return r;
}

std::string Refusal (const std::vector<SectionPoint> &section, const cl::RevolveOptions &options)
{
	try
	{
		cl::RevolveSection (section, options);
	}
	catch (const std::invalid_argument &e)
	{
		return e.what ();
	}
	return "";
}

// Anneau r dans [2, 3], z dans [0, 1], sens indirect du plan (r, z).
std::vector<SectionPoint> Annulus ()
{
	return {{2.0, 0.0}, {2.0, 1.0}, {3.0, 1.0}, {3.0, 0.0}};
}

// Disque de rayon 2 et d'epaisseur 1/2 : le bord gauche est sur l'axe.
std::vector<SectionPoint> Disc ()
{
	return {{0.0, 0.0}, {2.0, 0.0}, {2.0, 0.5}, {0.0, 0.5}};
}

// Rayon d'axe des colonnes de la tholos (d = 1).
constexpr double kAxisRadius = 5.0 - 25.0 / 36.0;

// Section de l'entablement en anneau de la tholos (voir l'en-tete du fichier),
// sens direct : face exterieure de bas en haut, face interieure de haut en
// bas. Deux sommets consecutifs confondus sont fusionnes.
std::vector<SectionPoint> TholosEntablatureSection ()
{
	const cl::OrderData *order = cl::ClassicalOrders (cl::OrderSource::Vitruve).Find (cl::Order::Ionic);
	if (order == nullptr)
		throw std::runtime_error ("Vitruve ionique absent");
	cl::ColumnOptions options;
	options.order = cl::Order::Ionic;
	const cl::ColumnProfile profile = cl::BuildEntablatureProfile (*order, options);
	const double s = 13.0 / 17.0 / (2.0 * order->partsPerModule);

	std::vector<SectionPoint> section;
	const auto push = [&] (SectionPoint p) {
		if (section.empty () || section.back () != p)
			section.push_back (p);
	};
	for (const cl::ProfileVertex &v : profile.vertices)
		push ({kAxisRadius + s * v.ring.radius, s * v.y});
	for (auto it = profile.vertices.rbegin (); it != profile.vertices.rend (); ++it)
		push ({kAxisRadius - s * it->ring.radius, s * it->y});
	if (section.size () > 1 && section.front () == section.back ())
		section.pop_back ();
	return section;
}

// Le rouge sur K + 1 segments n'est asserte que s'il discrimine : l'ecart
// relatif predit entre K et K + 1 segments couvrant `span`, environ
// span^2 / (3 K^3) (developpement de K sin (span / K)), doit depasser 10 fois
// la tolerance du volume. Au tour complet : N <= 109 environ.
bool VolumeRedDiscriminates (int segments, double span)
{
	const double k = static_cast<double> (segments);
	return span * span / (3.0 * k * k * k) > 10.0 * kVolumeTolerance;
}

// Criteres (1) a (3) sur un tour complet de N segments.
void CheckFullTurn (const std::string &label, const std::vector<SectionPoint> &section, int segments, int columns)
{
	cl::RevolveOptions options;
	options.segments = segments;
	options.columns = columns;
	const int n = cl::RevolveSegments (segments, columns);
	const std::unique_ptr<Mesh> mesh = cl::RevolveSection (section, options);
	ASSERT_NE (mesh, nullptr);

	const MeshValidationReport report = Validate (*mesh);
	EXPECT_TRUE (report.IsValid ()) << label << " : " << Defects (report);

	const double predicted = PolygonalVolume (section, n, 2.0 * kPi);
	const double predictedNext = PolygonalVolume (section, n + 1, 2.0 * kPi);
	const double relative = report.signedVolume / predicted - 1.0;
	const double relativeNext = report.signedVolume / predictedNext - 1.0;
	Report (label + ".N", n);
	Report (label + ".volume", report.signedVolume);
	Report (label + ".volume_predicted", predicted);
	Report (label + ".volume_relative_error", relative);
	Report (label + ".volume_relative_error_N_plus_1", relativeNext);
	EXPECT_LE (std::fabs (relative), kVolumeTolerance) << label;
	if (VolumeRedDiscriminates (n, 2.0 * kPi))
		EXPECT_GT (std::fabs (relativeNext), kVolumeTolerance) << label << " : le critere ne distingue pas N de N + 1";

	const double R = MaxRadius (section);
	const SymmetryMeasure same = RotationGap (*mesh, 2.0 * kPi / n);
	const SymmetryMeasure other = RotationGap (*mesh, 2.0 * kPi / (n + 1));
	Report (label + ".rotation_gap_over_R", same.maxDistance / R);
	Report (label + ".rotation_gap_over_R_N_plus_1", other.maxDistance / R);
	EXPECT_LE (same.maxDistance, kSymmetryTolerance * R) << label;
	EXPECT_TRUE (same.bijective) << label;
	EXPECT_GT (other.maxDistance, kSymmetryTolerance * R) << label << " : le critere ne distingue pas 2 pi / (N + 1)";
}

// Criteres (1) et (2) sur un secteur.
void CheckSector (const std::string &label, const std::vector<SectionPoint> &section, int segments,
                  cl::RevolveSector sector)
{
	cl::RevolveOptions options;
	options.segments = segments;
	options.sector = sector;
	const int m = cl::RevolveSectorSegments (cl::RevolveSegments (segments, 1), sector);
	const double span = sector.theta1 - sector.theta0;
	const std::unique_ptr<Mesh> mesh = cl::RevolveSection (section, options);
	ASSERT_NE (mesh, nullptr);

	const MeshValidationReport report = Validate (*mesh);
	EXPECT_TRUE (report.IsValid ()) << label << " : " << Defects (report);
	Report (label + ".defects", static_cast<double> (std::accumulate (report.counts.begin (), report.counts.end (),
	                                                                  std::size_t {0})));

	const double predicted = PolygonalVolume (section, m, span);
	const double relative = report.signedVolume / predicted - 1.0;
	const double relativeNext = report.signedVolume / PolygonalVolume (section, m + 1, span) - 1.0;
	Report (label + ".M", m);
	Report (label + ".volume", report.signedVolume);
	Report (label + ".volume_predicted", predicted);
	Report (label + ".volume_relative_error", relative);
	Report (label + ".volume_relative_error_M_plus_1", relativeNext);
	EXPECT_LE (std::fabs (relative), kVolumeTolerance) << label;
	if (VolumeRedDiscriminates (m, span))
		EXPECT_GT (std::fabs (relativeNext), kVolumeTolerance) << label << " : le critere ne distingue pas M de M + 1";
}

} // namespace

// ---------------------------------------------------------------------------
// Nombre de segments (TH-3)
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_classical_revolve, segments_round_up_to_a_multiple_of_lcm_8_n)
{
	EXPECT_EQ (cl::RevolveSegments (8, 1), 8);
	EXPECT_EQ (cl::RevolveSegments (9, 1), 16);
	EXPECT_EQ (cl::RevolveSegments (48, 1), 48);
	EXPECT_EQ (cl::RevolveSegments (40, 12), 48);   // lcm (8, 12) = 24
	EXPECT_EQ (cl::RevolveSegments (48, 12), 48);
	EXPECT_EQ (cl::RevolveSegments (8, 10), 40);    // lcm (8, 10) = 40
	EXPECT_EQ (cl::RevolveSegments (100, 20), 120);
	EXPECT_EQ (cl::RevolveSegments (8, 3), 24);
}

TEST (TEST_cgarchi_classical_revolve, sector_step_never_exceeds_the_full_turn_step)
{
	EXPECT_EQ (cl::RevolveSectorSegments (48, {0.0, kPi / 2.0}), 12);
	EXPECT_EQ (cl::RevolveSectorSegments (48, {1.0, 1.0 + kPi / 2.0}), 12);
	EXPECT_EQ (cl::RevolveSectorSegments (48, {0.0, kPi / 2.0 + 1e-3}), 13);
	EXPECT_EQ (cl::RevolveSectorSegments (48, {0.0, 1e-6}), 1);
	EXPECT_EQ (cl::RevolveSectorSegments (8, {-kPi, kPi - 1e-6}), 8);
}

// ---------------------------------------------------------------------------
// Criteres (1) a (3)
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_classical_revolve, annulus_is_valid_with_exact_volume_and_symmetry)
{
	CheckFullTurn ("anneau", Annulus (), 40, 12);
}

TEST (TEST_cgarchi_classical_revolve, annulus_orientation_does_not_depend_on_the_section_direction)
{
	std::vector<SectionPoint> direct = Annulus ();
	std::reverse (direct.begin (), direct.end ());
	CheckFullTurn ("anneau_direct", direct, 40, 12);
}

TEST (TEST_cgarchi_classical_revolve, disc_touching_the_axis_is_valid_with_exact_volume_and_symmetry)
{
	CheckFullTurn ("disque", Disc (), 48, 1);
	cl::RevolveOptions options;
	options.segments = 48;
	const std::unique_ptr<Mesh> mesh = cl::RevolveSection (Disc (), options);
	// Deux sommets sur l'axe, deux anneaux de 48.
	EXPECT_EQ (mesh->GetNVertices (), 2u + 2u * 48u);
}

TEST (TEST_cgarchi_classical_revolve, quarter_crown_sector_is_valid_with_exact_volume)
{
	const std::vector<SectionPoint> section = Annulus ();
	cl::RevolveOptions options;
	options.segments = 48;
	options.sector = cl::RevolveSector {0.0, kPi / 2.0};
	const int m = cl::RevolveSectorSegments (48, *options.sector);
	ASSERT_EQ (m, 12);
	const std::unique_ptr<Mesh> mesh = cl::RevolveSection (section, options);

	const MeshValidationReport report = Validate (*mesh);
	EXPECT_TRUE (report.IsValid ()) << Defects (report);

	const double predicted = PolygonalVolume (section, m, kPi / 2.0);
	const double predictedNext = PolygonalVolume (section, m + 1, kPi / 2.0);
	const double relative = report.signedVolume / predicted - 1.0;
	const double relativeNext = report.signedVolume / predictedNext - 1.0;
	Report ("quart.M", m);
	Report ("quart.volume", report.signedVolume);
	Report ("quart.volume_predicted", predicted);
	Report ("quart.volume_relative_error", relative);
	Report ("quart.volume_relative_error_M_plus_1", relativeNext);
	EXPECT_LE (std::fabs (relative), kVolumeTolerance);
	ASSERT_TRUE (VolumeRedDiscriminates (m, kPi / 2.0));
	EXPECT_GT (std::fabs (relativeNext), kVolumeTolerance);

	// Bornes : le secteur est dans le quadrant x >= 0, y >= 0.
	EXPECT_GE (report.bbMin[0], -1e-6);
	EXPECT_GE (report.bbMin[1], -1e-6);
	EXPECT_NEAR (report.bbMax[0], 3.0, 1e-6);
	EXPECT_NEAR (report.bbMax[1], 3.0, 1e-6);
}

TEST (TEST_cgarchi_classical_revolve, sector_of_a_section_on_the_axis_is_valid)
{
	// Triangle a sommet unique sur l'axe (admis dans un secteur) et disque.
	for (const std::vector<SectionPoint> &section :
	     {std::vector<SectionPoint> {{1.0, 0.0}, {2.0, 0.0}, {0.0, 1.0}}, Disc ()})
	{
		cl::RevolveOptions options;
		options.segments = 16;
		options.sector = cl::RevolveSector {0.25, 0.25 + 3.0 * kPi / 2.0};
		const std::unique_ptr<Mesh> mesh = cl::RevolveSection (section, options);
		const MeshValidationReport report = Validate (*mesh);
		EXPECT_TRUE (report.IsValid ()) << Defects (report);
		const int m = cl::RevolveSectorSegments (16, *options.sector);
		EXPECT_NEAR (report.signedVolume / PolygonalVolume (section, m, 3.0 * kPi / 2.0) - 1.0, 0.0, kVolumeTolerance);
	}
}

TEST (TEST_cgarchi_classical_revolve, tholos_entablature_ring_is_valid_with_exact_volume_and_symmetry)
{
	const std::vector<SectionPoint> section = TholosEntablatureSection ();
	Report ("entablement.section_vertices", static_cast<double> (section.size ()));
	double rMin = std::numeric_limits<double>::infinity (), zMax = 0.0;
	for (const SectionPoint &p : section)
	{
		rMin = std::min (rMin, p[0]);
		zMax = std::max (zMax, p[1]);
	}
	Report ("entablement.r_min", rMin);
	Report ("entablement.r_max", MaxRadius (section));
	Report ("entablement.height", zMax);
	EXPECT_NEAR (zMax, 199.0 / 168.0, 1e-9);
	CheckFullTurn ("entablement", section, 48, 12);
}

// ---------------------------------------------------------------------------
// Critere (4) : refus
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_classical_revolve, negative_radius_is_refused)
{
	const std::string refusal = Refusal ({{-2.0, 0.0}, {-1.0, 0.0}, {-1.0, 1.0}}, {});
	EXPECT_EQ (refusal, "RevolveSection : sommet 0 a r = -2.000000 < 0");
}

TEST (TEST_cgarchi_classical_revolve, section_crossing_the_axis_is_refused)
{
	const std::string refusal = Refusal ({{-1.0, 0.0}, {1.0, 0.0}, {1.0, 1.0}, {-1.0, 1.0}}, {});
	EXPECT_EQ (refusal, "RevolveSection : la section croise l'axe : sommet 0 a r = -1.000000 < 0");
}

TEST (TEST_cgarchi_classical_revolve, non_simple_sections_are_refused)
{
	// Noeud papillon : les aretes 0 et 2 se croisent en (5/3, 2/3).
	EXPECT_EQ (Refusal ({{1.0, 0.0}, {3.0, 2.0}, {3.0, 0.0}, {1.0, 1.0}}, {}),
	           "RevolveSection : section non simple : l'arete 0 touche l'arete 2");
	// Sommet repete non consecutif : les aretes 0 et 3 se touchent en (2, 1).
	EXPECT_EQ (Refusal ({{1.0, 0.0}, {2.0, 1.0}, {3.0, 0.0}, {3.0, 2.0}, {2.0, 1.0}, {1.0, 2.0}}, {}),
	           "RevolveSection : section non simple : l'arete 0 touche l'arete 3");
	// Arete qui revient sur la precedente.
	EXPECT_EQ (Refusal ({{1.0, 0.0}, {3.0, 0.0}, {2.0, 0.0}, {2.0, 1.0}}, {}),
	           "RevolveSection : section non simple : les aretes voisines du sommet 1 se replient");
}

TEST (TEST_cgarchi_classical_revolve, too_few_segments_are_refused)
{
	cl::RevolveOptions options;
	options.segments = 7;
	EXPECT_EQ (Refusal (Annulus (), options), "RevolveSection : segments = 7 < 8");
	EXPECT_EQ (Refusal (Annulus (), {48, 0, std::nullopt}), "RevolveSection : colonnes = 0 < 1");
	EXPECT_EQ (Refusal (Annulus (), {65536, 3, std::nullopt}), "RevolveSection : segments arrondis a 65544 > 65536");
}

TEST (TEST_cgarchi_classical_revolve, degenerate_sections_are_refused)
{
	EXPECT_EQ (Refusal ({{1.0, 0.0}, {2.0, 0.0}}, {}), "RevolveSection : section de 2 sommets, au moins 3 attendus");
	EXPECT_EQ (Refusal ({{1.0, 0.0}, {2.0, 0.0}, {3.0, 0.0}}, {}), "RevolveSection : section d'aire nulle");
	EXPECT_EQ (Refusal ({{1.0, 0.0}, {2.0, 0.0}, {2.0, 0.0}, {2.0, 1.0}}, {}),
	           "RevolveSection : arete nulle du sommet 1 au sommet 2");
	EXPECT_EQ (Refusal ({{1.0, 0.0}, {std::nan (""), 0.0}, {2.0, 1.0}}, {}), "RevolveSection : sommet 1 non fini");
	EXPECT_EQ (Refusal ({{1.0, 0.0}, {std::numeric_limits<double>::infinity (), 0.0}, {2.0, 1.0}}, {}),
	           "RevolveSection : sommet 1 non fini");
	// Sommet seul sur l'axe au tour complet : pincement.
	EXPECT_EQ (Refusal ({{1.0, 0.0}, {2.0, 0.0}, {0.0, 1.0}}, {}),
	           "RevolveSection : sommet 2 seul sur l'axe : la surface du tour complet y serait pincee");
}

TEST (TEST_cgarchi_classical_revolve, empty_or_full_sectors_are_refused)
{
	const auto sector = [] (double t0, double t1) {
		cl::RevolveOptions options;
		options.sector = cl::RevolveSector {t0, t1};
		return Refusal (Annulus (), options);
	};
	EXPECT_EQ (sector (1.0, 1.0), "RevolveSection : secteur vide ou negatif (theta1 - theta0 = 0.000000)");
	EXPECT_EQ (sector (1.0, 0.5), "RevolveSection : secteur vide ou negatif (theta1 - theta0 = -0.500000)");
	EXPECT_EQ (sector (0.0, 2.0 * kPi),
	           "RevolveSection : secteur d'un tour ou plus (theta1 - theta0 = 6.283185) : demander le tour complet sans secteur");
	EXPECT_EQ (sector (0.0, 7.0),
	           "RevolveSection : secteur d'un tour ou plus (theta1 - theta0 = 7.000000) : demander le tour complet sans secteur");
	EXPECT_EQ (sector (0.0, std::numeric_limits<double>::infinity ()), "RevolveSection : angle de secteur non fini");
}

// ---------------------------------------------------------------------------
// Secteurs : sections concaves, alignements, chaines sur l'axe
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_classical_revolve, sector_of_the_tholos_entablature_is_valid_with_exact_volume)
{
	CheckSector ("entablement_quart", TholosEntablatureSection (), 48, {0.0, kPi / 2.0});
}

TEST (TEST_cgarchi_classical_revolve, sector_of_a_section_with_a_vertex_on_a_diagonal_is_valid)
{
	// (3, 2) est sur la diagonale (1, 0) - (5, 4) : l'oreille du sommet (5, 0)
	// ne doit pas la prendre.
	CheckSector ("diagonale", {{1.0, 0.0}, {5.0, 0.0}, {5.0, 4.0}, {4.0, 4.0}, {3.0, 2.0}, {2.0, 4.0}, {1.0, 4.0}}, 16,
	             {0.0, kPi / 3.0});
}

TEST (TEST_cgarchi_classical_revolve, sector_admits_the_axis_contacts_refused_at_full_turn)
{
	// Chaine de trois sommets sur l'axe.
	CheckSector ("chaine_axe_3", {{0.0, 0.0}, {2.0, 0.0}, {2.0, 2.0}, {0.0, 2.0}, {0.0, 1.0}}, 16, {0.0, kPi / 2.0});
	// Deux chaines disjointes sur l'axe.
	CheckSector ("chaines_axe_2",
	             {{0.0, 0.0}, {2.0, 0.0}, {2.0, 3.0}, {0.0, 3.0}, {0.0, 2.0}, {1.0, 2.0}, {1.0, 1.0}, {0.0, 1.0}}, 16,
	             {0.0, kPi / 2.0});
}

// ---------------------------------------------------------------------------
// Refus du tour complet sur l'axe, et a la precision du calcul pres
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_classical_revolve, full_turn_refuses_an_axis_vertex_between_two_axis_vertices)
{
	EXPECT_EQ (Refusal ({{0.0, 0.0}, {2.0, 0.0}, {2.0, 2.0}, {0.0, 2.0}, {0.0, 1.0}}, {}),
	           "RevolveSection : sommet 4 sur l'axe entre deux sommets sur l'axe : le tour complet ne le porterait par "
	           "aucune face");
}

TEST (TEST_cgarchi_classical_revolve, full_turn_refuses_disjoint_axis_chains)
{
	EXPECT_EQ (Refusal ({{0.0, 0.0}, {2.0, 0.0}, {2.0, 3.0}, {0.0, 3.0}, {0.0, 2.0}, {1.0, 2.0}, {1.0, 1.0}, {0.0, 1.0}}, {}),
	           "RevolveSection : la section touche l'axe en 2 chaines disjointes : le tour complet engendrerait une "
	           "cavite fermee");
}

TEST (TEST_cgarchi_classical_revolve, nearly_collinear_fold_is_refused)
{
	// Les trois premiers sommets sont sur la droite z = 3 r, a l'arrondi pres
	// (produit vectoriel calcule -2,2e-16) : l'arete 1 revient sur l'arete 0.
	const SectionPoint a {0.1, 0.3}, b {0.7, 2.1}, c {0.4, 1.2};
	const double orient = (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]);
	Report ("repli.orient", orient);
	EXPECT_NE (orient, 0.0);
	EXPECT_EQ (Refusal ({a, b, c, {1.5, 0.5}}, {}),
	           "RevolveSection : section non simple : les aretes voisines du sommet 1 se replient");
}

TEST (TEST_cgarchi_classical_revolve, vertex_nearly_on_the_axis_is_refused)
{
	const double r = 3.0 * std::cos (kPi / 2.0);
	Report ("presque_axe.r", r);
	EXPECT_EQ (Refusal ({{r, 0.0}, {2.0, 0.0}, {2.0, 1.0}, {0.0, 1.0}}, {}),
	           "RevolveSection : sommet 0 presque sur l'axe (r = 1.83697e-16) : ecrire r = 0");
}

TEST (TEST_cgarchi_classical_revolve, sector_segments_refuse_a_full_turn_below_eight)
{
	std::string refusal;
	try
	{
		cl::RevolveSectorSegments (4, {0.0, 1.0});
	}
	catch (const std::invalid_argument &e)
	{
		refusal = e.what ();
	}
	EXPECT_EQ (refusal, "RevolveSection : segments du tour complet = 4 < 8");
}

TEST (TEST_cgarchi_classical_revolve, nearly_touching_edges_are_refused)
{
	// Le sommet 3 est sur l'arete 0 (droite z = 3 r) a l'arrondi pres : le
	// produit vectoriel calcule le met du meme cote que le sommet 2.
	EXPECT_EQ (Refusal ({{0.1, 0.3}, {0.7, 2.1}, {1.5, 2.5}, {0.4, 1.2}, {1.5, 0.0}}, {}),
	           "RevolveSection : section non simple : l'arete 0 touche l'arete 2");
}
