#include <cgarchi/parameterized_gothic_small_church.h>

#include <algorithm>
#include <cmath>
#include <exception>
#include <memory>
#include <stdexcept>
#include <utility>

#include <cgarchi/parameterized_tholos.h>          // ShortestFloatText
#include <cgarchi/shape_grammar_core_language.h>   // GrammarError, CategoryId
#include <cgarchi/shape_grammar_gothic.h>

#include "mesh.h"

namespace cgarchi
{

namespace
{

using SmallChurch = ParameterizedGothicSmallChurch;
using S = SmallChurch::Settings;

struct Choice
{
	const char *label;     // choix de la forme
	const char *grammar;   // valeur de la grammaire
};
const std::vector<Choice> kYesNo = {{"Yes", "oui"}, {"No", "non"}};
const std::vector<Choice> kTriforiums = {{"Twin arches", "jumele"}, {"None", "non"}};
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
	{"Triforium", "triforium", &S::triforium, kTriforiums},
	{"Door leaves", "vantaux", &S::doorLeaves, kLeaves},
	{"Glazing", "vitrages", &S::glazing, kYesNo},
	{"Roof framing", "charpente", &S::timbers, kYesNo},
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

const std::vector<SmallChurch::FloatRange> &SmallChurch::FloatRanges ()
{
	static const std::vector<FloatRange> ranges = {
		{"Nave width", "largeur", &S::naveWidth, 5.f, 9.f},
		{"Aisle width", "basCote", &S::aisleWidth, 2.5f, 5.f},
		{"Bay length", "travee", &S::bayLength, 3.5f, 9.f},
		{"Choir length", "choeur", &S::choirLength, 3.5f, 9.f},
		{"Vault crown", "hauteur", &S::vaultCrown, 9.f, 16.f},
		{"Vault springing", "naissance", &S::vaultSpringing, 5.f, 12.f},
		{"Arcade springing", "tailloir", &S::arcadeSpringing, 2.f, 5.f},
		{"Triforium floor", "solTriforium", &S::triforiumFloor, 4.5f, 9.f},
		{"Pier diameter", "fut", &S::pierDiameter, 0.5f, 1.1f},
		{"Wall thickness", "epaisseur", &S::wallThickness, 0.7f, 1.2f},
		{"Buttress projection", "contrefort", &S::buttressProjection, 0.4f, 1.5f},
		{"Roof slope", "comble", &S::roofSlope, 0.4f, 1.2f},
	};
	return ranges;
}

const std::vector<SmallChurch::IntRange> &SmallChurch::IntRanges ()
{
	static const std::vector<IntRange> ranges = {
		{"Bays", "travees", &S::bays, 2, 6},
		{"Segments", "segments", &S::segments, 16, 64},
	};
	return ranges;
}

void ClampGothicSmallChurchSettings (SmallChurch::Settings &s)
{
	const S defaults;
	for (const SmallChurch::FloatRange &r : SmallChurch::FloatRanges ())
	{
		if (!std::isfinite (s.*r.field))
			s.*r.field = defaults.*r.field;
		s.*r.field = std::clamp (s.*r.field, r.min, r.max);
	}
	for (const SmallChurch::IntRange &r : SmallChurch::IntRanges ())
		s.*r.field = std::clamp (s.*r.field, r.min, r.max);
	for (const EnumSetting &e : kEnums)
		s.*e.field = ClampedChoice (e, s.*e.field);
}

shape_grammar::GrammarParameters GothicSmallChurchGrammarParameters (const SmallChurch::Settings &s)
{
	shape_grammar::GrammarParameters params;
	for (const SmallChurch::FloatRange &r : SmallChurch::FloatRanges ())
		params[r.grammar] = ShortestFloatText (s.*r.field);
	for (const SmallChurch::IntRange &r : SmallChurch::IntRanges ())
		params[r.grammar] = std::to_string (s.*r.field);
	for (const EnumSetting &e : kEnums)
		params[e.grammar] = e.choices[static_cast<std::size_t> (ClampedChoice (e, s.*e.field))].grammar;
	return params;
}

SmallChurch::ParameterizedGothicSmallChurch ()
{
	Regenerate ();
}

std::vector<Parameter> SmallChurch::GetParameters ()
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
		real ("Nave width"), real ("Aisle width"), integer ("Bays"), real ("Bay length"), real ("Choir length"),
		real ("Vault crown"), real ("Vault springing"), real ("Arcade springing"), real ("Triforium floor"), choice ("Triforium"),
		real ("Pier diameter"), real ("Wall thickness"), real ("Buttress projection"), real ("Roof slope"),
		choice ("Door leaves"), choice ("Glazing"), choice ("Roof framing"),
		integer ("Segments"),
		choice ("Materials"),
	};
}

void SmallChurch::Regenerate ()
{
	namespace sg = shape_grammar;
	ClampGothicSmallChurchSettings (m_settings);

	delete m_pMesh;
	m_pMesh = nullptr;
	m_lastError.clear ();
	m_pieces = 0;

	auto mesh = std::make_unique<Mesh> ();
	try
	{
		RomanesqueDerivation d = DeriveRomanesque (sg::GothicSmallChurchGrammar (), GothicSmallChurchGrammarParameters (m_settings));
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
		m_lastError = "gothic-small-church/v2 : aucun maillage";
	if (!m_lastError.empty ())
	{
		mesh = std::make_unique<Mesh> ();
		m_pieces = 0;
	}
	m_pMesh = mesh.release ();
	m_pMesh->ComputeNormals ();
}

RomanesqueDerivation SmallChurch::DeriveForPrint (const PrintOptions &options) const
{
	Settings settings = m_settings;
	ClampGothicSmallChurchSettings (settings);
	return DeriveGothicSmallChurchForPrint (GothicSmallChurchGrammarParameters (settings), options);
}

RomanesqueDerivation DeriveGothicSmallChurchForPrint (shape_grammar::GrammarParameters params, const PrintOptions &options)
{
	const auto drop = [&params] (const char *key, bool byDefault) {
		const auto given = params.find (key);
		const bool present = given == params.end () ? byDefault : given->second == "oui";
		params[key] = "non";
		return present;
	};
	std::vector<std::string> notes;
	if (drop ("vitrages", false))
		notes.push_back ("vitrages omis");
	if (drop ("charpente", true))
		notes.push_back ("charpente omise");
	RomanesqueDerivation d = DeriveRomanesque (shape_grammar::GothicSmallChurchGrammar (), params, &options);
	d.notes.insert (d.notes.begin (), notes.begin (), notes.end ());
	return d;
}

} // namespace cgarchi
