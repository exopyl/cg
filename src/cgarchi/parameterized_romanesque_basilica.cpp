#include <cgarchi/parameterized_romanesque_basilica.h>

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

using Basilica = ParameterizedRomanesqueBasilica;
using S = Basilica::Settings;

constexpr float kMinProjection = 0.01f;   // m, `saillieMin` de la grammaire
constexpr float S::*kProjections[] = {&S::pilasterProjection, &S::impostProjection, &S::buttressProjection};

constexpr float kMinSlope = 0.2f;         // de la grammaire
constexpr float kMinTranseptApse = 1.5f;  // m, de la grammaire

struct Choice
{
	const char *label;     // choix de la forme
	const char *grammar;   // valeur de la grammaire
};
const std::vector<Choice> kYesNo = {{"Yes", "oui"}, {"No", "non"}};
const std::vector<Choice> kSupports = {{"Piers", "piles"}, {"Columns", "colonnes"}};
const std::vector<Choice> kCapitals = {{"Bell", "corbeille"}, {"Cushion", "cubique"}};
const std::vector<Choice> kLeaves = {{"Open", "ouverts"}, {"Closed", "fermes"}, {"None", "non"}};
const std::vector<Choice> kMaterials = {{"Yes", "oui"}, {"No", "non"}, {"Textured", "textures"}};

// Reglage a choix : nom du parametre de la forme, nom dans la grammaire, membre et choix.
struct EnumSetting
{
	const char                *name;
	const char                *grammar;
	int S::*field;
	const std::vector<Choice> &choices;
};
const std::vector<EnumSetting> kEnums = {
	{"Supports", "supports", &S::supports, kSupports},
	{"Capital", "chapiteau", &S::capital, kCapitals},
	{"Arcade frames", "cadres", &S::arcadeFrames, kYesNo},
	{"Transept", "transept", &S::transept, kYesNo},
	{"Transept windows", "fenetresBras", &S::transeptWindows, kYesNo},
	{"Lombard panels", "panneaux", &S::lombardPanels, kYesNo},
	{"Aisle windows", "fenetresBasCote", &S::aisleWindows, kYesNo},
	{"Roof framing", "charpente", &S::roofFraming, kYesNo},
	{"Flat ceiling", "plafond", &S::flatCeiling, kYesNo},
	{"Ridge tiles", "faitieres", &S::ridgeTiles, kYesNo},
	{"Cornices", "corniche", &S::cornices, kYesNo},
	{"String courses", "bandeaux", &S::stringCourses, kYesNo},
	{"Opening surrounds", "encadrements", &S::openingSurrounds, kYesNo},
	{"Quoins", "chaines", &S::quoins, kYesNo},
	{"Tympanum", "tympan", &S::tympanum, kYesNo},
	{"Door leaves", "vantaux", &S::doorLeaves, kLeaves},
	{"Glazing", "vitrages", &S::glazing, kYesNo},
	{"Materials", "materiaux", &S::materials, kMaterials},
};

int ClampedChoice (const EnumSetting &e, int index)
{
	return std::clamp (index, 0, static_cast<int> (e.choices.size ()) - 1);
}

std::vector<std::string> Labels (const std::vector<Choice> &choices)
{
	std::vector<std::string> labels;
	for (const Choice &c : choices)
		labels.push_back (c.label);
	return labels;
}

} // namespace

const std::vector<Basilica::FloatRange> &Basilica::FloatRanges ()
{
	static const std::vector<FloatRange> ranges = {
		{"Nave width", "largeur", &S::naveWidth, 4.f, 14.f},
		{"Aisle width", "basCote", &S::aisleWidth, 1.5f, 8.f},
		{"Bay length", "travee", &S::bayLength, 2.f, 8.f},
		{"Pier width", "pile", &S::pierWidth, 0.5f, 3.f},
		{"Wall thickness", "epaisseur", &S::wallThickness, 0.5f, 2.f},
		{"Nave wall height", "hauteur", &S::naveWallHeight, 6.f, 25.f},
		{"Aisle wall height", "hauteurBasCote", &S::aisleWallHeight, 3.f, 14.f},
		{"Roof slope", "pente", &S::roofSlope, 0.2f, 1.2f},
		{"Aisle roof slope", "penteBasCote", &S::aisleRoofSlope, 0.f, 1.2f},
		{"Column diameter", "colonne", &S::columnDiameter, 0.3f, 1.2f},
		{"Capital height", "hauteurChapiteau", &S::capitalHeight, 0.3f, 2.f},
		{"Arcade stilting", "surhaussement", &S::arcadeStilting, 0.f, 1.f},
		{"Arcade springing", "naissance", &S::arcadeSpringing, 1.f, 10.f},
		{"Pilaster projection", "dosseret", &S::pilasterProjection, 0.f, 0.5f},
		{"Impost projection", "imposte", &S::impostProjection, 0.f, 0.3f},
		{"Apse diameter", "abside", &S::apseDiameter, 2.f, 12.f},
		{"Apse height", "hauteurAbside", &S::apseHeight, 1.5f, 14.f},
		{"Transept projection", "bras", &S::transeptProjection, 0.5f, 10.f},
		{"Choir length", "choeur", &S::choirLength, 2.f, 12.f},
		{"Crossing springing", "arcCroisee", &S::crossingSpringing, 3.f, 18.f},
		{"Crossing set-back", "retraitCroisee", &S::crossingSetBack, 0.1f, 0.6f},
		{"Transept apses", "absidiole", &S::transeptApses, 0.f, 5.f},
		{"Window width", "fenetre", &S::windowWidth, 0.15f, 2.f},
		{"Window ratio", "elancement", &S::windowRatio, 1.f, 4.f},
		{"Lower window ratio", "elancementBas", &S::lowerWindowRatio, 1.f, 4.f},
		{"Clerestory sill", "appuiHaut", &S::clerestorySill, 2.f, 20.f},
		{"Aisle window sill", "appuiBasCote", &S::aisleWindowSill, 0.5f, 12.f},
		{"Window splay", "ebrasement", &S::windowSplay, 1.f, 2.5f},
		{"Portal width", "portail", &S::portalWidth, 0.8f, 4.f},
		{"Buttress projection", "saillie", &S::buttressProjection, 0.f, 1.f},
	};
	return ranges;
}

const std::vector<Basilica::IntRange> &Basilica::IntRanges ()
{
	static const std::vector<IntRange> ranges = {
		{"Bays", "travees", &S::bays, 2, 12},
		{"Apse windows", "fenetresAbside", &S::apseWindows, 0, 3},
		{"Gable windows", "fenetresPignon", &S::gableWindows, 0, 2},
		{"Portal orders", "ressauts", &S::portalOrders, 0, 3},
		{"Sanctuary steps", "marches", &S::sanctuarySteps, 0, 3},
		{"Segments", "segments", &S::segments, 32, 512},
	};
	return ranges;
}

void ClampRomanesqueBasilicaSettings (Basilica::Settings &s)
{
	const S defaults;
	for (const Basilica::FloatRange &r : Basilica::FloatRanges ())
	{
		if (!std::isfinite (s.*r.field))
			s.*r.field = defaults.*r.field;
		s.*r.field = std::clamp (s.*r.field, r.min, r.max);
	}
	// Domaine de la grammaire : 0, ou au moins `saillieMin`.
	for (float S::*projection : kProjections)
		if (s.*projection > 0.f)
			s.*projection = std::max (s.*projection, kMinProjection);
	if (s.aisleRoofSlope > 0.f)
		s.aisleRoofSlope = std::max (s.aisleRoofSlope, kMinSlope);
	if (s.transeptApses > 0.f)
		s.transeptApses = std::max (s.transeptApses, kMinTranseptApse);
	for (const Basilica::IntRange &r : Basilica::IntRanges ())
		s.*r.field = std::clamp (s.*r.field, r.min, r.max);
	for (const EnumSetting &e : kEnums)
		s.*e.field = ClampedChoice (e, s.*e.field);
}

shape_grammar::GrammarParameters RomanesqueBasilicaGrammarParameters (const Basilica::Settings &s)
{
	shape_grammar::GrammarParameters params;
	for (const Basilica::FloatRange &r : Basilica::FloatRanges ())
		params[r.grammar] = ShortestFloatText (s.*r.field);
	for (const Basilica::IntRange &r : Basilica::IntRanges ())
		params[r.grammar] = std::to_string (s.*r.field);
	for (const EnumSetting &e : kEnums)
		params[e.grammar] = e.choices[static_cast<std::size_t> (ClampedChoice (e, s.*e.field))].grammar;
	return params;
}

Basilica::ParameterizedRomanesqueBasilica ()
{
	Regenerate ();
}

std::vector<Parameter> Basilica::GetParameters ()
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
	const auto choice = [&] (const char *name) {
		for (const EnumSetting &e : kEnums)
			if (std::string (e.name) == name)
				return Parameter::MakeEnum (e.name, &(s.*e.field), Labels (e.choices));
		throw std::logic_error ("reglage a choix inconnu");
	};
	return {
		real ("Nave width"), real ("Aisle width"), real ("Bay length"), integer ("Bays"),
		real ("Wall thickness"), real ("Nave wall height"), real ("Aisle wall height"), real ("Roof slope"), real ("Aisle roof slope"),
		choice ("Roof framing"), choice ("Flat ceiling"), choice ("Ridge tiles"),
		choice ("Cornices"), choice ("String courses"), choice ("Opening surrounds"), choice ("Quoins"),
		choice ("Supports"), real ("Pier width"), real ("Column diameter"), choice ("Capital"), real ("Capital height"),
		real ("Arcade springing"), real ("Arcade stilting"), choice ("Arcade frames"), real ("Pilaster projection"), real ("Impost projection"),
		real ("Apse diameter"), real ("Apse height"), integer ("Apse windows"), integer ("Sanctuary steps"),
		choice ("Transept"), real ("Transept projection"), real ("Choir length"), real ("Crossing springing"), real ("Crossing set-back"),
		real ("Transept apses"), choice ("Transept windows"), integer ("Gable windows"), choice ("Lombard panels"),
		choice ("Aisle windows"), real ("Window width"), real ("Window ratio"), real ("Lower window ratio"), real ("Clerestory sill"), real ("Aisle window sill"), real ("Window splay"),
		real ("Portal width"), integer ("Portal orders"),
		choice ("Tympanum"), choice ("Door leaves"), choice ("Glazing"),
		real ("Buttress projection"),
		integer ("Segments"),
		choice ("Materials"),
	};
}

void Basilica::Regenerate ()
{
	namespace sg = shape_grammar;
	ClampRomanesqueBasilicaSettings (m_settings);

	delete m_pMesh;
	m_pMesh = nullptr;
	m_lastError.clear ();
	m_pieces = 0;

	auto mesh = std::make_unique<Mesh> ();
	try
	{
		RomanesqueDerivation d = DeriveRomanesque (sg::RomanesqueBasilicaGrammar (), RomanesqueBasilicaGrammarParameters (m_settings));
		m_pieces = d.pieces;
		mesh = std::move (d.mesh);
	}
	catch (const sg::GrammarError &e)
	{
		m_lastError = std::string (sg::CategoryId (e.Category ())) + " (" + e.Subject () + ") : " + e.what ();
	}
	catch (const std::exception &e)
	{
		m_lastError = std::string ("exception : ") + e.what ();
	}
	if (m_lastError.empty () && mesh->GetNFaces () == 0)
		m_lastError = "romanesque-basilica/v2 : aucun maillage";
	if (!m_lastError.empty ())
	{
		mesh = std::make_unique<Mesh> ();
		m_pieces = 0;
	}
	m_pMesh = mesh.release ();
	m_pMesh->ComputeNormals ();
}

RomanesqueDerivation Basilica::DeriveForPrint (const PrintOptions &options) const
{
	Settings settings = m_settings;
	ClampRomanesqueBasilicaSettings (settings);
	return DeriveRomanesque (shape_grammar::RomanesqueBasilicaGrammar (), RomanesqueBasilicaGrammarParameters (settings), &options);
}

} // namespace cgarchi
