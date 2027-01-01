#include <cgarchi/parameterized_romanesque_church.h>

#include <algorithm>
#include <cmath>
#include <exception>
#include <stdexcept>
#include <utility>

#include <cgarchi/parameterized_tholos.h>          // ShortestFloatText
#include <cgarchi/shape_grammar_core_language.h>   // GrammarError, CategoryId
#include <cgarchi/shape_grammar_roman.h>

#include "mesh.h"

namespace cgarchi
{

namespace
{

using Church = ParameterizedRomanesqueChurch;
using S = Church::Settings;

constexpr float kMinButtressProjection = 0.01f;   // m

struct Choice
{
	const char *label;     // choix de la forme
	const char *grammar;   // valeur de la grammaire
};
const std::vector<Choice> kFacadeWindows = {{"Yes", "oui"}, {"No", "non"}};
const std::vector<Choice> kRoofFramings = {{"Yes", "oui"}, {"No", "non"}};
const std::vector<Choice> kRidgeTiles = {{"Yes", "oui"}, {"No", "non"}};
const std::vector<Choice> kCornices = {{"Arcaded", "beauvaisine"}, {"No", "non"}, {"Corbels", "modillons"}};
const std::vector<Choice> kStringCourses = {{"Yes", "oui"}, {"No", "non"}};
const std::vector<Choice> kOpeningSurrounds = {{"Yes", "oui"}, {"No", "non"}};
const std::vector<Choice> kQuoins = {{"Yes", "oui"}, {"No", "non"}};
const std::vector<Choice> kPortalColumns = {{"Yes", "oui"}, {"No", "non"}};
const std::vector<Choice> kTympanums = {{"Yes", "oui"}, {"No", "non"}, {"Plain", "nu"}};
const std::vector<Choice> kSanctuaries = {{"Square", "carre"}, {"Apse", "rond"}};
const std::vector<Choice> kSpires = {{"Stone", "pierre"}, {"Pavilion", "pavillon"}, {"Saddleback", "batiere"}};
const std::vector<Choice> kCornerButtresses = {{"Yes", "oui"}, {"No", "non"}};
const std::vector<Choice> kGabledPortals = {{"Yes", "oui"}, {"No", "non"}};
const std::vector<Choice> kDoorLeaves = {{"Open", "ouverts"}, {"Closed", "fermes"}, {"None", "non"}};
const std::vector<Choice> kGlazings = {{"Yes", "oui"}, {"No", "non"}};
const std::vector<Choice> kBells = {{"Yes", "oui"}, {"No", "non"}};
const std::vector<Choice> kMaterials = {{"Yes", "oui"}, {"No", "non"}, {"Textured", "textures"}};
const std::vector<Choice> kBelfries = {{"Bell gable", "mur"}, {"Tower", "tour"}, {"None", "aucun"}};

int LastOf (const std::vector<Choice> &choices)
{
	return static_cast<int> (choices.size ()) - 1;
}

const char *GrammarChoice (const std::vector<Choice> &choices, int index)
{
	return choices[static_cast<std::size_t> (std::clamp (index, 0, LastOf (choices)))].grammar;
}

std::vector<std::string> Labels (const std::vector<Choice> &choices)
{
	std::vector<std::string> labels;
	for (const Choice &c : choices)
		labels.push_back (c.label);
	return labels;
}

} // namespace

const std::vector<Church::FloatRange> &Church::FloatRanges ()
{
	static const std::vector<FloatRange> ranges = {
		{"Width", "largeur", &S::width, 3.f, 12.f},
		{"Length", "longueur", &S::length, 5.f, 40.f},
		{"Wall height", "hauteur", &S::wallHeight, 3.f, 14.f},
		{"Wall thickness", "epaisseur", &S::wallThickness, 0.5f, 2.f},
		{"Roof slope", "pente", &S::roofSlope, 0.2f, 1.2f},
		{"Apse diameter", "abside", &S::apseDiameter, 2.f, 10.f},
		{"Apse height", "hauteurAbside", &S::apseHeight, 1.5f, 10.f},
		{"Window width", "fenetre", &S::windowWidth, 0.15f, 2.f},
		{"Window ratio", "elancement", &S::windowRatio, 1.f, 4.f},
		{"Window sill", "appui", &S::windowSill, 0.5f, 12.f},
		{"Window splay", "ebrasement", &S::windowSplay, 1.f, 2.5f},
		{"Portal width", "portail", &S::portalWidth, 0.8f, 4.f},
		{"Buttress projection", "saillie", &S::buttressProjection, 0.f, 1.f},
		{"Bell opening width", "baie", &S::bellOpeningWidth, 0.3f, 2.f},
		{"Belfry width", "largeurClocher", &S::belfryWidth, 0.f, 12.f},
	};
	return ranges;
}

const std::vector<Church::IntRange> &Church::IntRanges ()
{
	static const std::vector<IntRange> ranges = {
		{"Bays", "travees", &S::bays, 1, 10},
		{"Apse windows", "fenetresAbside", &S::apseWindows, 0, 3},
		{"Sanctuary steps", "marches", &S::sanctuarySteps, 0, 3},
		{"Portal orders", "ressauts", &S::portalOrders, 0, 3},
		{"Bell openings", "baies", &S::bellOpenings, 1, 3},
		{"Segments", "segments", &S::segments, 32, 512},
	};
	return ranges;
}

void ClampRomanesqueChurchSettings (Church::Settings &s)
{
	const S defaults;
	for (const Church::FloatRange &r : Church::FloatRanges ())
	{
		if (!std::isfinite (s.*r.field))
			s.*r.field = defaults.*r.field;
		s.*r.field = std::clamp (s.*r.field, r.min, r.max);
	}
	// Domaine de la grammaire : 0, ou au moins `saillieMin`.
	if (s.buttressProjection > 0.f)
		s.buttressProjection = std::max (s.buttressProjection, kMinButtressProjection);
	for (const Church::IntRange &r : Church::IntRanges ())
		s.*r.field = std::clamp (s.*r.field, r.min, r.max);
	s.facadeWindow = std::clamp (s.facadeWindow, 0, LastOf (kFacadeWindows));
	s.belfry       = std::clamp (s.belfry, 0, LastOf (kBelfries));
	s.materials    = std::clamp (s.materials, 0, LastOf (kMaterials));
	s.roofFraming  = std::clamp (s.roofFraming, 0, LastOf (kRoofFramings));
	s.ridgeTiles   = std::clamp (s.ridgeTiles, 0, LastOf (kRidgeTiles));
	s.cornices     = std::clamp (s.cornices, 0, LastOf (kCornices));
	s.stringCourses = std::clamp (s.stringCourses, 0, LastOf (kStringCourses));
	s.openingSurrounds = std::clamp (s.openingSurrounds, 0, LastOf (kOpeningSurrounds));
	s.quoins       = std::clamp (s.quoins, 0, LastOf (kQuoins));
	s.portalColumns = std::clamp (s.portalColumns, 0, LastOf (kPortalColumns));
	s.tympanum     = std::clamp (s.tympanum, 0, LastOf (kTympanums));
	s.doorLeaves   = std::clamp (s.doorLeaves, 0, LastOf (kDoorLeaves));
	s.glazing      = std::clamp (s.glazing, 0, LastOf (kGlazings));
	s.bells        = std::clamp (s.bells, 0, LastOf (kBells));
	s.sanctuary    = std::clamp (s.sanctuary, 0, LastOf (kSanctuaries));
	s.spire        = std::clamp (s.spire, 0, LastOf (kSpires));
	s.cornerButtresses = std::clamp (s.cornerButtresses, 0, LastOf (kCornerButtresses));
	s.gabledPortal = std::clamp (s.gabledPortal, 0, LastOf (kGabledPortals));
}

shape_grammar::GrammarParameters RomanesqueChurchGrammarParameters (const Church::Settings &s)
{
	shape_grammar::GrammarParameters params;
	for (const Church::FloatRange &r : Church::FloatRanges ())
		params[r.grammar] = ShortestFloatText (s.*r.field);
	for (const Church::IntRange &r : Church::IntRanges ())
		params[r.grammar] = std::to_string (s.*r.field);
	params["fenetreFacade"] = GrammarChoice (kFacadeWindows, s.facadeWindow);
	params["clocher"]       = GrammarChoice (kBelfries, s.belfry);
	params["materiaux"]     = GrammarChoice (kMaterials, s.materials);
	params["charpente"]     = GrammarChoice (kRoofFramings, s.roofFraming);
	params["faitieres"]     = GrammarChoice (kRidgeTiles, s.ridgeTiles);
	params["corniche"]      = GrammarChoice (kCornices, s.cornices);
	params["bandeaux"]      = GrammarChoice (kStringCourses, s.stringCourses);
	params["encadrements"]  = GrammarChoice (kOpeningSurrounds, s.openingSurrounds);
	params["chaines"]       = GrammarChoice (kQuoins, s.quoins);
	params["colonnettes"]   = GrammarChoice (kPortalColumns, s.portalColumns);
	params["tympan"]        = GrammarChoice (kTympanums, s.tympanum);
	params["vantaux"]       = GrammarChoice (kDoorLeaves, s.doorLeaves);
	params["vitrages"]      = GrammarChoice (kGlazings, s.glazing);
	params["cloches"]       = GrammarChoice (kBells, s.bells);
	params["chevet"]        = GrammarChoice (kSanctuaries, s.sanctuary);
	params["fleche"]        = GrammarChoice (kSpires, s.spire);
	params["contrefortsAngle"] = GrammarChoice (kCornerButtresses, s.cornerButtresses);
	params["pignonPortail"] = GrammarChoice (kGabledPortals, s.gabledPortal);
	return params;
}

Church::ParameterizedRomanesqueChurch ()
{
	Regenerate ();
}

std::vector<Parameter> Church::GetParameters ()
{
	S &s = m_settings;
	const auto real = [&] (const char *name) {
		for (const FloatRange &r : FloatRanges ())
			if (std::string (r.name) == name)
				return Parameter::MakeFloat (r.name, &(s.*r.field), r.min, r.max);
		throw std::logic_error ("reglage reel inconnu");
	};
	const auto integer = [&] (const char *name) {
		for (const IntRange &r : IntRanges ())
			if (std::string (r.name) == name)
				return Parameter::MakeInt (r.name, &(s.*r.field), r.min, r.max);
		throw std::logic_error ("reglage entier inconnu");
	};
	return {
		real ("Width"), real ("Length"), real ("Wall height"), integer ("Bays"), real ("Wall thickness"),
		real ("Roof slope"), Parameter::MakeEnum ("Roof framing", &s.roofFraming, Labels (kRoofFramings)),
		Parameter::MakeEnum ("Ridge tiles", &s.ridgeTiles, Labels (kRidgeTiles)),
		Parameter::MakeEnum ("Cornices", &s.cornices, Labels (kCornices)),
		Parameter::MakeEnum ("String courses", &s.stringCourses, Labels (kStringCourses)),
		Parameter::MakeEnum ("Opening surrounds", &s.openingSurrounds, Labels (kOpeningSurrounds)),
		Parameter::MakeEnum ("Quoins", &s.quoins, Labels (kQuoins)),
		Parameter::MakeEnum ("Sanctuary", &s.sanctuary, Labels (kSanctuaries)),
		real ("Apse diameter"), real ("Apse height"), integer ("Apse windows"), integer ("Sanctuary steps"),
		real ("Window width"), real ("Window ratio"), real ("Window sill"), real ("Window splay"),
		Parameter::MakeEnum ("Facade window", &s.facadeWindow, Labels (kFacadeWindows)),
		real ("Portal width"), integer ("Portal orders"),
		Parameter::MakeEnum ("Portal columns", &s.portalColumns, Labels (kPortalColumns)),
		Parameter::MakeEnum ("Tympanum", &s.tympanum, Labels (kTympanums)),
		Parameter::MakeEnum ("Gabled portal", &s.gabledPortal, Labels (kGabledPortals)),
		Parameter::MakeEnum ("Door leaves", &s.doorLeaves, Labels (kDoorLeaves)),
		Parameter::MakeEnum ("Glazing", &s.glazing, Labels (kGlazings)),
		real ("Buttress projection"), Parameter::MakeEnum ("Corner buttresses", &s.cornerButtresses, Labels (kCornerButtresses)),
		Parameter::MakeEnum ("Belfry", &s.belfry, Labels (kBelfries)), Parameter::MakeEnum ("Spire", &s.spire, Labels (kSpires)),
		integer ("Bell openings"), real ("Bell opening width"), real ("Belfry width"),
		Parameter::MakeEnum ("Bells", &s.bells, Labels (kBells)),
		integer ("Segments"),
		Parameter::MakeEnum ("Materials", &s.materials, Labels (kMaterials)),
	};
}

Church::Derivation Church::Derive (const shape_grammar::GrammarParameters &params) const
{
	return DeriveRomanesque (shape_grammar::RomanesqueChurchGrammar (), params);
}

void Church::Regenerate ()
{
	ClampRomanesqueChurchSettings (m_settings);

	delete m_pMesh;
	m_pMesh = nullptr;
	m_lastError.clear ();
	m_pieces = 0;

	Derivation d;
	try
	{
		d = Derive (RomanesqueChurchGrammarParameters (m_settings));
	}
	catch (const shape_grammar::GrammarError &e)
	{
		m_lastError = std::string (shape_grammar::CategoryId (e.Category ())) + " (" + e.Subject () + ") : " + e.what ();
	}
	catch (const std::exception &e)
	{
		m_lastError = std::string ("exception : ") + e.what ();
	}
	if (m_lastError.empty () && (!d.mesh || d.mesh->GetNFaces () == 0))
		m_lastError = "romanesque-church/v2 : aucun maillage";

	if (m_lastError.empty ())
	{
		m_pieces = d.pieces;
		m_pMesh = d.mesh.release ();
	}
	else
		m_pMesh = new Mesh ();
	m_pMesh->ComputeNormals ();
}

RomanesqueDerivation Church::DeriveForPrint (const PrintOptions &options) const
{
	Settings settings = m_settings;
	ClampRomanesqueChurchSettings (settings);
	return DeriveRomanesque (shape_grammar::RomanesqueChurchGrammar (), RomanesqueChurchGrammarParameters (settings), &options);
}

} // namespace cgarchi
