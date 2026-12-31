// Remplages et vitrages : gothic_tracery.h, et les fenetres de l'eglise gothique.

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <cgarchi/gothic_tracery.h>
#include <cgarchi/shape_grammar_core_language.h>
#include <cgarchi/shape_grammar_gothic.h>
#include <cgarchi/shape_grammar_roman.h>

#include "gothic_tracery_checks.h"
#include "mesh.h"

namespace
{

using namespace cgarchi::gothic;
namespace sg = cgarchi::shape_grammar;
namespace gc = gothic_checks;

const Window          kWindow {1.0, 2.0, 6.0, 5.0};
const TracerySections kSections {{0.25, 0.5}, {0.16, 0.36}, 0.06};
const GlazingParts    kGlazing {0.01, 0.03, 0.03, 0.022, 0.04, 0.8, true};

const sg::GrammarParameters kSlender = {{"elancement", "2.5"}, {"travee", "0.583"}, {"basCote", "0.583"}, {"chapiteau", "0.25"},
                                        {"triforium", "0.42"}, {"teteArc", "0.31"}, {"teteRampant", "0.51"}, {"travees", "3"}};
// Fenetres de bout de 1,26 m, sous la largeur de deux lancettes.
const sg::GrammarParameters kNarrow = {{"largeur", "8.8"}, {"elancement", "2.1"}, {"chapiteau", "0.25"}, {"triforium", "0.472"}, {"appui", "0.68"}, {"travee", "0.42"},
                                       {"basCote", "0.37"}, {"voutain", "0.1"}, {"arase", "1.12"}, {"travees", "3"}};

gc::Piece PieceOf (const PiercedPlate &plate)
{
	const std::unique_ptr<Mesh> mesh = PiercedPlateMesh (plate, [] (double u, double z, double w) { return Point3 {u, w, z}; }, nullptr, nullptr);
	std::vector<unsigned> faces;
	for (unsigned f = 0; f < mesh->GetNFaces (); ++f)
		for (unsigned k = 0; k < 3; ++k)
			faces.push_back (static_cast<unsigned> (mesh->GetFaceVertex (f, k)));
	return gc::PieceOf ("dalle", mesh->GetVertices (), 0, mesh->GetNVertices (), faces, 0, mesh->GetNFaces ());
}

std::string RefusalOf (const std::function<void ()> &f)
{
	try
	{
		f ();
	}
	catch (const std::invalid_argument &e)
	{
		return e.what ();
	}
	return "";
}

gc::Model ModelOf (const sg::GrammarParameters &params)
{
	return gc::ModelOf (sg::GothicChurchGrammar (), params);
}

sg::GrammarParameters With (sg::GrammarParameters params, const sg::GrammarParameters &more)
{
	for (const auto &[name, value] : more)
		params[name] = value;
	return params;
}

// Defaut des fenetres d'une eglise de trois travees dont la grammaire a `from` remplace par `to`.
std::string FaultOf (const std::string &from, const std::string &to, const sg::GrammarParameters &params = {})
{
	std::string text (sg::GothicChurchGrammarText ());
	const std::size_t at = text.find (from);
	EXPECT_NE (at, std::string::npos) << from;
	EXPECT_EQ (text.find (from, at + 1), std::string::npos) << from;
	auto registry = std::make_shared<sg::LibraryRegistry> ();
	registry->Add (sg::RomanLibrary ());
	registry->Add (sg::GothicLibrary ());
	return gc::WindowFault (gc::ModelOf (sg::LoadGrammar (text.replace (at, from.size (), to), "essai", registry), With ({{"travees", "3"}}, params)), 0.2);
}

} // namespace

TEST (TEST_cgarchi_gothic_tracery, the_members_are_half_a_section_from_the_axes)
{
	for (const int lights : {2, 4})
	{
		const std::vector<PiercedPlate> plates = Tracery (kWindow, kSections, lights, 48);
		ASSERT_EQ (plates.size (), lights == 2 ? 1u : 3u);
		for (std::size_t i = 0; i < plates.size (); ++i)
		{
			EXPECT_EQ (gc::Defect (PieceOf (plates[i])), "") << lights << " " << i;
			// Portee sur les axes et demi-section de l'ordre.
			const double span = i == 0 ? 5.0 : 2.5, half = i == 0 ? 0.125 : 0.08, axis = i == 0 ? 1.0 : i == 1 ? 1.0 - 1.25 : 1.0 + 1.25;
			EXPECT_NEAR (plates[i].depth0, i == 0 ? 0.0 : 0.07, 1e-12);
			EXPECT_NEAR (plates[i].depth1 - plates[i].depth0, i == 0 ? 0.5 : 0.36, 1e-12);
			ASSERT_EQ (plates[i].holes.size (), 1u);
			if (i == 0)
				for (const Point2 &p : plates[i].holes[0])
					EXPECT_NEAR (std::hypot (p[0] - axis, p[1] - 6.0 - span * 0.5590169943749475), span / 4.0 - half, 1e-9);
			// Sommet de chaque lancette, sur l'arc de centre la naissance opposee.
			for (const double side : {-1.0, 1.0})
			{
				const double u = axis + side * span / 4.0, apex = 6.0 + std::sqrt ((span / 2.0 - half) * (span / 2.0 - half) - span * span / 16.0);
				EXPECT_TRUE (std::any_of (plates[i].outer.begin (), plates[i].outer.end (), [&] (const Point2 &p) { return std::hypot (p[0] - u, p[1] - apex) < 1e-9; }));
			}
		}
	}
}

// Le petit oeil touche au plus le jour de la grande lancette, dont le premier ordre a perce le contour, et garde la pierre
// d'un second ordre au moins jusqu'a ses lancettes.
TEST (TEST_cgarchi_gothic_tracery, the_small_eyes_are_whole)
{
	const TracerySections strong {{0.3, 0.6}, {0.24, 0.4}, 0.06};
	for (const TracerySections &sections : {kSections, strong})
		for (const double width : {2.82, 3.6, 4.94, 6.5})
			for (const int segments : {16, 20, 24, 32, 48, 64})
			{
				const std::vector<PiercedPlate> plates = Tracery ({0.0, 0.0, 4.0, width}, sections, 4, segments);
				ASSERT_EQ (plates.size (), 3u);
				const double tangent = width / 8.0 - sections.main.width / 2.0;
				for (std::size_t i = 1; i < 3; ++i)
				{
					const double axis = i == 1 ? -width / 4.0 : width / 4.0, up = 4.0 + width * 0.5590169943749475 / 2.0;
					const std::vector<Point2> &eye = plates[i].holes.at (0);
					const double r = std::hypot (eye[0][0] - axis, eye[0][1] - up);
					EXPECT_LE (r, tangent + 1e-9);
					EXPECT_GE (r, 0.75 * tangent) << width << " " << segments;
					// Contour du premier ordre au-dessus des naissances, du cote de cette lancette : l'intrados, a rebours.
					double gap = 1e9, stone = 1e9;
					const std::vector<Point2> &main = plates[0].outer, &second = plates[i].outer;
					const auto segment = [] (const Point2 &p, const Point2 &a, const Point2 &b) {
						const double du = b[0] - a[0], dz = b[1] - a[1], t = std::clamp (((p[0] - a[0]) * du + (p[1] - a[1]) * dz) / (du * du + dz * dz), 0.0, 1.0);
						return std::hypot (p[0] - a[0] - t * du, p[1] - a[1] - t * dz);
					};
					const auto inLancet = [&] (const Point2 &p) {
						return p[1] > 4.0 - 1e-9 && std::fabs (std::hypot (std::fabs (p[0] - axis) + width / 4.0, p[1] - 4.0) - width / 2.0 + sections.main.width / 2.0) < 1e-9;
					};
					const double apex = 4.0 + std::sqrt (std::pow (width / 4.0 - sections.secondary.width / 2.0, 2) - width * width / 64.0);
					for (std::size_t k = 0; k < eye.size (); ++k)
					{
						EXPECT_NEAR (std::hypot (eye[k][0] - axis, eye[k][1] - up), r, 1e-9);
						for (std::size_t j = 0; j + 1 < main.size (); ++j)
							if (inLancet (main[j]) && inLancet (main[j + 1]))
							{
								// L'intrados va de gauche a droite : l'oeil est a sa droite.
								const double side = (main[j + 1][0] - main[j][0]) * (eye[k][1] - main[j][1]) - (main[j + 1][1] - main[j][1]) * (eye[k][0] - main[j][0]);
								gap = std::min (gap, -side / std::hypot (main[j + 1][0] - main[j][0], main[j + 1][1] - main[j][1]));
							}
						for (std::size_t j = 0; j + 1 < second.size (); ++j)
							if (second[j][1] > 4.0 - 1e-9 && second[j + 1][1] > 4.0 - 1e-9 && std::max (second[j][1], second[j + 1][1]) < apex + 1e-9 &&
							    std::max (std::fabs (second[j][0] - axis), std::fabs (second[j + 1][0] - axis)) < width / 4.0 - sections.secondary.width / 2.0 + 1e-9)
								stone = std::min (stone, segment (eye[k], second[j], second[j + 1]));
					}
					EXPECT_GE (gap, -1e-9) << width << " " << segments;
					EXPECT_TRUE (gap < 1e-9 || r > tangent - 1e-9) << width << " " << segments << " : oeil plus petit que son jour";
					EXPECT_GE (stone, sections.secondary.width) << width << " " << segments;
					EXPECT_LT (stone, sections.main.width + 0.1);
				}
			}
}

TEST (TEST_cgarchi_gothic_tracery, each_refusal_says_why)
{
	const auto tracery = [] (const Window &w, const TracerySections &s, int lights) { return RefusalOf ([&] { Tracery (w, s, lights, 32); }); };
	EXPECT_EQ (tracery (kWindow, kSections, 4), "");
	EXPECT_NE (tracery (kWindow, kSections, 3).find ("3 lancettes"), std::string::npos);
	EXPECT_NE (tracery ({0.0, 0.0, 2.0, 0.45}, kSections, 2).find ("trop etroite"), std::string::npos);
	EXPECT_NE (tracery ({0.0, 0.0, 2.0, 0.6}, kSections, 4).find ("trop etroite"), std::string::npos);
	EXPECT_NE (tracery ({0.0, 2.0, 2.0, 3.0}, kSections, 2).find ("sans hauteur"), std::string::npos);
	EXPECT_NE (tracery ({0.0, 0.0, 2.0, std::numeric_limits<double>::quiet_NaN ()}, kSections, 2).find ("non finie"), std::string::npos);
	EXPECT_NE (tracery (kWindow, {{0.25, 0.5}, {0.16, 0.36}, 0.0}, 2).find ("nulle"), std::string::npos);
	EXPECT_NE (tracery (kWindow, {{0.25, 0.5}, {0.16, 0.5}, 0.06}, 4).find ("second ordre"), std::string::npos);
	EXPECT_NE (tracery (kWindow, {{0.25, 0.5}, {0.3, 0.36}, 0.06}, 4).find ("second ordre"), std::string::npos);
	EXPECT_NE (tracery (kWindow, {{0.25, 0.5}, {0.05, 0.36}, 0.06}, 4).find ("second ordre"), std::string::npos);
	const auto glazing = [] (const Window &w, const GlazingParts &p) { return RefusalOf ([&] { Glazing (w, p, 32); }); };
	EXPECT_EQ (glazing (kWindow, kGlazing), "");
	GlazingParts dense = kGlazing, thick = kGlazing;
	dense.barPitch = 1e-3;
	thick.barHeight = 0.5;
	EXPECT_NE (glazing (kWindow, dense).find ("trop de barres"), std::string::npos);
	EXPECT_NE (glazing (kWindow, thick).find ("trop de barres"), std::string::npos);
	EXPECT_NE (glazing ({0.0, 3.0, 2.0, 1.0}, kGlazing).find ("sans hauteur"), std::string::npos);
}

TEST (TEST_cgarchi_gothic_tracery, a_glazing_is_a_pane_and_its_bars)
{
	const std::vector<PiercedPlate> plates = Glazing (kWindow, kGlazing, 32);
	// 4 m sous la naissance : cinq barres au pas de 0,8 m ; quatre au-dessus, sous les 4,33 m de l'arc.
	ASSERT_EQ (plates.size (), 10u);
	for (std::size_t i = 0; i < plates.size (); ++i)
		EXPECT_EQ (gc::Defect (PieceOf (plates[i])), "") << i;
	for (std::size_t i = 1; i < plates.size (); ++i)
	{
		EXPECT_NEAR ((plates[i].outer[0][1] + plates[i].outer[2][1]) / 2.0, 2.0 + 0.8 * static_cast<double> (i), 1e-9);
		EXPECT_NEAR (plates[i].depth0, 0.006, 1e-12);
		EXPECT_NEAR (plates[i].depth1, 0.028, 1e-12);
	}
	GlazingParts front = kGlazing;
	front.barsInside = false;
	EXPECT_NEAR (Glazing (kWindow, front, 32)[1].depth0, -0.018, 1e-12);
	EXPECT_NEAR (Glazing (kWindow, front, 32)[1].depth1, 0.004, 1e-12);
}

// Chaque jour de l'epure se traverse, chaque membre arrete le rayon, aucun meneau ne passe sous 0,16 m.
TEST (TEST_cgarchi_gothic_tracery, every_light_of_the_church_is_open_and_every_member_is_solid)
{
	const sg::GrammarParameters three = {{"travees", "3"}};
	for (const sg::GrammarParameters &params : {three, With (three, {{"lancettes", "4"}}), With (three, {{"lancettes", "2"}}), kSlender, kNarrow,
	                                            With (three, {{"lancettes", "4"}, {"segments", "16"}}), With (three, {{"lancettes", "4"}, {"segments", "24"}}), With (three, {{"largeur", "14.7"}, {"segments", "64"}})})
	{
		const gc::Model m = ModelOf (params);
		EXPECT_EQ (gc::WindowFault (m, params == three ? 0.08 : 0.2), "");
		std::size_t single = 0;
		for (const gc::Bay &b : gc::WindowsOf (m))
			single += b.lights == 1 ? 1 : 0;
		EXPECT_EQ (single, params == kNarrow ? 4u : 0u);
	}
}

// Dalles de remplage de part et d'autre des trois seuils de largeur : quatre lancettes par defaut des 3,5 m, quatre demandees des 2,82 m, un remplage
// des 1,50 m.
TEST (TEST_cgarchi_gothic_tracery, the_lancets_follow_the_width_of_the_window)
{
	const sg::GrammarParameters ten = {{"travees", "3"}, {"largeur", "10"}}, small = {{"travees", "3"}, {"largeur", "9.4"}, {"lancettes", "4"}};
	struct Case
	{
		sg::GrammarParameters params;
		const char           *window;
		double                width;
		std::size_t           plates;
	};
	for (const Case &c : {Case {With (ten, {{"travee", "0.451"}}), "nef", 3.49, 1}, Case {With (ten, {{"travee", "0.453"}}), "nef", 3.51, 3},
	                      Case {With (small, {{"travee", "0.4075"}}), "nef", 2.8105, 1}, Case {With (small, {{"travee", "0.4095"}}), "nef", 2.8293, 3},
	                      Case {With (kNarrow, {{"basCote", "0.3965"}}), "bas-cote, ouest", 1.4892, 0}, Case {With (kNarrow, {{"basCote", "0.399"}}), "bas-cote, ouest", 1.5112, 1}})
	{
		const gc::Model m = ModelOf (c.params);
		const std::vector<gc::Bay> windows = gc::WindowsOf (m);
		EXPECT_NEAR (std::find_if (windows.begin (), windows.end (), [&c] (const gc::Bay &b) { return b.name == c.window; })->width, c.width, 1e-3);
		EXPECT_EQ (gc::TraceryPlates (m, c.window), c.plates) << c.window << " " << c.width;
	}
}

// Aucune voute ne passe devant une fenetre haute, ni a 5 cm du nu interieur, ni dans le tableau ; plus avant dans le vaisseau, l'instrument voit ses arcs (GE-71).
TEST (TEST_cgarchi_gothic_tracery, the_vaults_leave_the_clerestory_free)
{
	// Largeur de moins de 10 m : le pied des ogives approche le mur.
	const sg::GrammarParameters tight = {{"travees", "3"}, {"largeur", "9.541358"}, {"elancement", "2.400017"}, {"travee", "0.455603"}, {"basCote", "0.501105"}, {"brisure", "0.970336"},
	                                     {"chapiteau", "0.246193"}, {"triforium", "0.423172"}, {"appui", "0.629986"}, {"arase", "1.079527"}, {"murBasCote", "1.057106"},
	                                     {"contrefort", "1.516563"}, {"teteArc", "0.403004"}, {"teteRampant", "0.543223"}, {"rampant", "0.592292"}, {"culee", "0.649785"},
	                                     {"comble", "1.370476"}};
	for (const sg::GrammarParameters &params : {sg::GrammarParameters {{"travees", "3"}}, kSlender, sg::GrammarParameters {{"travees", "3"}, {"brisure", "0.84"}}, tight})
	{
		const gc::Model m = ModelOf (params);
		for (const char *window : {"nef", "abside, haut"})
		{
			EXPECT_EQ (gc::MaskedLight (m, window, 0.55, 0.02), 0.0) << window;
			EXPECT_EQ (gc::MaskedLight (m, window, 0.43, 0.02), 0.0) << window;
			EXPECT_GT (gc::MaskedLight (m, window, 1.5, 0.02), 0.03) << window;
		}
	}
}

TEST (TEST_cgarchi_gothic_tracery, every_glazing_fills_its_window)
{
	for (const sg::GrammarParameters &params : {sg::GrammarParameters {{"travees", "3"}}, kSlender, kNarrow})
		EXPECT_EQ (gc::WindowFault (ModelOf (With (params, {{"vitrages", "oui"}})), 0.12), "");
}

// Une faute par controle.
TEST (TEST_cgarchi_gothic_tracery, the_checks_see_a_spoiled_window)
{
	const sg::GrammarParameters glazed = {{"vitrages", "oui"}};
	EXPECT_EQ (FaultOf ("let meneau = 0.25", "let meneau = 0.250"), "");
	EXPECT_NE (FaultOf ("let meneau = 0.25", "let meneau = 0.32"), "");
	EXPECT_NE (FaultOf ("let meneauSecond = 0.16", "let meneauSecond = 0.12"), "");
	EXPECT_NE (FaultOf ("let largeurQuatre = 3.5", "let largeurQuatre = 9.5"), "");
	EXPECT_NE (FaultOf ("let priseRemplage = 0.06", "let priseRemplage = 0.01").find ("sans prise"), std::string::npos);
	EXPECT_NE (FaultOf ("position = planMilieu - s * profondeurMeneau / 2 m", "position = planMilieu - s * 0.8 m").find ("dalles de remplage"), std::string::npos);
	EXPECT_NE (FaultOf ("let pasBarres = 0.8", "let pasBarres = 1", glazed), "");
	EXPECT_NE (FaultOf ("let priseBarre = 0.04", "let priseBarre = 0.001", glazed), "");
	EXPECT_NE (FaultOf ("let priseVerre = 0.03", "let priseVerre = 0.01", glazed).find ("sans prise"), std::string::npos);
	EXPECT_NE (FaultOf ("sens = barres 1\n    segments = segments 1\n}", "sens = -barres 1\n    segments = segments 1\n}", glazed).find ("mauvais cote"), std::string::npos);
}
