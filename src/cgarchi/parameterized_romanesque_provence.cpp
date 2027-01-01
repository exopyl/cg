#include <cgarchi/parameterized_romanesque_provence.h>

#include <algorithm>
#include <cmath>
#include <exception>
#include <memory>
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

using Provence = ParameterizedRomanesqueProvence;
using S = Provence::Settings;

// Reglage nul, ou au moins `least` : domaine de la grammaire.
struct ZeroOrMore
{
	float S::*field;
	float least;
};
constexpr ZeroOrMore kZeroOrMore[] = {{&S::nicheDepth, 0.3f}, {&S::buttressProjection, 0.1f}};

struct Choice
{
	const char *label;     // choix de la forme
	const char *grammar;   // valeur de la grammaire
};
const std::vector<Choice> kYesNo = {{"Yes", "oui"}, {"No", "non"}};
const std::vector<Choice> kFacades = {{"Saint-Gabriel", "saintGabriel"}, {"Plain", "nue"}};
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
	{"Facade", "facade", &S::facade, kFacades},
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

const std::vector<Provence::FloatRange> &Provence::FloatRanges ()
{
	static const std::vector<FloatRange> ranges = {
		{"Nave width", "largeur", &S::naveWidth, 4.f, 12.f},
		{"Bay length", "travee", &S::bayLength, 3.5f, 7.f},
		{"Vault springing", "imposte", &S::vaultSpringing, 4.f, 14.f},
		{"Vault crown", "clef", &S::vaultCrown, 6.f, 18.f},
		{"Ridge height", "faite", &S::ridgeHeight, 7.f, 20.f},
		{"Roof slope", "pente", &S::roofSlope, 0.4f, 0.6f},
		{"Niche depth", "niche", &S::nicheDepth, 0.f, 1.6f},
		{"Back wall thickness", "murFond", &S::backWallThickness, 0.5f, 2.f},
		{"Niche width", "largeurNiche", &S::nicheWidth, 1.5f, 6.f},
		{"Niche springing", "imposteNiche", &S::nicheSpringing, 2.f, 10.f},
		{"Pilaster projection", "pilastre", &S::pilasterProjection, 0.1f, 0.9f},
		{"Rib half-width", "demiDoubleau", &S::ribHalfWidth, 0.2f, 0.7f},
		{"Buttress projection", "contrefort", &S::buttressProjection, 0.f, 2.5f},
		{"Buttress width", "largeurContrefort", &S::buttressWidth, 0.5f, 2.f},
		{"Apse diameter", "abside", &S::apseDiameter, 2.f, 10.f},
		{"Apse height", "hauteurAbside", &S::apseHeight, 2.f, 10.f},
		{"Window width", "fenetre", &S::windowWidth, 0.2f, 1.2f},
		{"Window ratio", "elancement", &S::windowRatio, 1.5f, 5.f},
	};
	return ranges;
}

const std::vector<Provence::IntRange> &Provence::IntRanges ()
{
	static const std::vector<IntRange> ranges = {
		{"Bays", "travees", &S::bays, 2, 6},
		{"Sanctuary steps", "marches", &S::sanctuarySteps, 0, 6},
		{"Segments", "segments", &S::segments, 32, 512},
	};
	return ranges;
}

void ClampRomanesqueProvenceSettings (Provence::Settings &s)
{
	const S defaults;
	for (const Provence::FloatRange &r : Provence::FloatRanges ())
	{
		if (!std::isfinite (s.*r.field))
			s.*r.field = defaults.*r.field;
		s.*r.field = std::clamp (s.*r.field, r.min, r.max);
	}
	for (const ZeroOrMore &z : kZeroOrMore)
		if (s.*z.field > 0.f)
			s.*z.field = std::max (s.*z.field, z.least);
	for (const Provence::IntRange &r : Provence::IntRanges ())
		s.*r.field = std::clamp (s.*r.field, r.min, r.max);
	for (const EnumSetting &e : kEnums)
		s.*e.field = ClampedChoice (e, s.*e.field);
}

shape_grammar::GrammarParameters RomanesqueProvenceGrammarParameters (const Provence::Settings &s)
{
	shape_grammar::GrammarParameters params;
	for (const Provence::FloatRange &r : Provence::FloatRanges ())
		params[r.grammar] = ShortestFloatText (s.*r.field);
	for (const Provence::IntRange &r : Provence::IntRanges ())
		params[r.grammar] = std::to_string (s.*r.field);
	for (const EnumSetting &e : kEnums)
		params[e.grammar] = e.choices[static_cast<std::size_t> (ClampedChoice (e, s.*e.field))].grammar;
	return params;
}

Provence::ParameterizedRomanesqueProvence ()
{
	Regenerate ();
}

std::vector<Parameter> Provence::GetParameters ()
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
		real ("Nave width"), integer ("Bays"), real ("Bay length"), real ("Vault springing"), real ("Vault crown"), real ("Ridge height"), real ("Roof slope"),
		real ("Niche depth"), real ("Back wall thickness"), real ("Niche width"), real ("Niche springing"),
		real ("Pilaster projection"), real ("Rib half-width"), real ("Buttress projection"), real ("Buttress width"),
		real ("Apse diameter"), real ("Apse height"), integer ("Sanctuary steps"),
		real ("Window width"), real ("Window ratio"),
		choice ("Facade"), choice ("Door leaves"), choice ("Glazing"),
		integer ("Segments"),
		choice ("Materials"),
	};
}

void Provence::Regenerate ()
{
	namespace sg = shape_grammar;
	ClampRomanesqueProvenceSettings (m_settings);

	delete m_pMesh;
	m_pMesh = nullptr;
	m_lastError.clear ();
	m_pieces = 0;

	auto mesh = std::make_unique<Mesh> ();
	try
	{
		RomanesqueDerivation d = DeriveRomanesque (sg::RomanesqueProvenceGrammar (), RomanesqueProvenceGrammarParameters (m_settings));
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
		m_lastError = "romanesque-provence/v2 : aucun maillage";
	if (!m_lastError.empty ())
	{
		mesh = std::make_unique<Mesh> ();
		m_pieces = 0;
	}
	m_pMesh = mesh.release ();
	m_pMesh->ComputeNormals ();
}

RomanesqueDerivation Provence::DeriveForPrint (const PrintOptions &options) const
{
	Settings settings = m_settings;
	ClampRomanesqueProvenceSettings (settings);
	return DeriveRomanesque (shape_grammar::RomanesqueProvenceGrammar (), RomanesqueProvenceGrammarParameters (settings), &options);
}

} // namespace cgarchi
