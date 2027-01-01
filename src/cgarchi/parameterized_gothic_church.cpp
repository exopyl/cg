#include <cgarchi/parameterized_gothic_church.h>

#include <algorithm>
#include <cmath>
#include <exception>
#include <memory>
#include <utility>

#include <cgarchi/gothic_church_print.h>
#include <cgarchi/parameterized_tholos.h>          // ShortestFloatText
#include <cgarchi/shape_grammar_core_language.h>   // GrammarError, CategoryId
#include <cgarchi/shape_grammar_gothic.h>

#include "mesh.h"

namespace cgarchi
{

namespace
{

using Church = ParameterizedGothicChurch;
using S = Church::Settings;

template <class Range>
int LastChoice (const Range &r)
{
	return static_cast<int> (r.values.size ()) - 1;
}

} // namespace

const std::vector<Church::FloatRange> &Church::FloatRanges ()
{
	static const std::vector<FloatRange> ranges = {
		{"Nave width", "largeur", &S::naveWidth, 8.4f, 14.7f},
		{"Nave height ratio", "elancement", &S::naveHeight, 1.5f, 2.9f},
		{"Bay length ratio", "travee", &S::bayLength, 0.39f, 0.59f},
		{"Aisle width ratio", "basCote", &S::aisleWidth, 0.37f, 0.59f},
		{"Arch pointedness", "brisure", &S::pointedness, 0.667f, 1.f},
		{"Arcade pointedness", "brisureArcades", &S::arcadePointedness, 0.667f, 1.f},
		{"Arcade springing level", "chapiteau", &S::arcadeSpringing, 0.24f, 0.33f},
		{"Triforium floor level", "triforium", &S::triforiumFloor, 0.42f, 0.57f},
		{"Clerestory sill level", "appui", &S::clerestorySill, 0.59f, 0.68f},
		{"Clerestory sill slope height", "glacis", &S::sillSlope, 1.2f, 1.7f},
		{"Nave wall top level", "arase", &S::wallTop, 1.03f, 1.12f},
		{"Aisle wall thickness", "murBasCote", &S::aisleWallThickness, 1.f, 1.3f},
		{"Buttress projection", "contrefort", &S::buttressProjection, 1.4f, 3.f},
		{"Flyer soffit level", "teteArc", &S::flyerSoffit, 0.25f, 0.8f},
		{"Flyer top level", "teteRampant", &S::flyerTop, 0.5f, 1.05f},
		{"Lower flyer soffit level", "teteArcBas", &S::lowerFlyerSoffit, -0.2f, 0.4f},
		{"Lower flyer top level", "teteRampantBas", &S::lowerFlyerTop, 0.1f, 0.7f},
		{"Flyer slope", "rampant", &S::flyerSlope, 0.5f, 0.71f},
		{"Flyer pier ratio", "culee", &S::flyerPier, 0.45f, 0.95f},
		{"Roof slope", "comble", &S::roofSlope, 1.19f, 2.15f},
		{"Web rise", "bombement", &S::webRise, 0.f, 0.5f},
		{"Web thickness", "voutain", &S::webThickness, 0.1f, 0.2f},
	};
	return ranges;
}

const std::vector<Church::IntRange> &Church::IntRanges ()
{
	static const std::vector<IntRange> ranges = {
		{"Bays", "travees", &S::bays, 3, 9},
		{"Segments", "segments", &S::segments, 16, 64},
	};
	return ranges;
}

const std::vector<Church::EnumRange> &Church::EnumRanges ()
{
	static const std::vector<EnumRange> ranges = {
		{"Flyer tiers", "batteries", &S::flyerTiers, {"One", "Two"}, {"1", "2"}},
		{"Nave piers", "piles", &S::piers, {"Four columns", "One shaft", "Round"}, {"cantonnee", "colonnette", "ronde"}},
		{"West front", "facade", &S::westFront, {"Plain", "Gabled porch"}, {"nue", "pignon"}},
		{"Lancets", "lancettes", &S::lancets, {"By width", "Two", "Four", "Single"}, {"0", "2", "4", "1"}},
		{"Glazing", "vitrages", &S::glazing, {"Yes", "No"}, {"oui", "non"}},
		{"Roof framing", "charpente", &S::roofFraming, {"Yes", "No"}, {"oui", "non"}},
		{"Materials", "materiaux", &S::materials, {"Yes", "No", "Textured"}, {"oui", "non", "textures"}},
	};
	return ranges;
}

void ClampGothicChurchSettings (S &s)
{
	const S defaults;
	for (const Church::FloatRange &r : Church::FloatRanges ())
	{
		if (!std::isfinite (s.*r.field))
			s.*r.field = defaults.*r.field;
		s.*r.field = std::clamp (s.*r.field, r.min, r.max);
	}
	for (const Church::IntRange &r : Church::IntRanges ())
		s.*r.field = std::clamp (s.*r.field, r.min, r.max);
	for (const Church::EnumRange &r : Church::EnumRanges ())
		s.*r.field = std::clamp (s.*r.field, 0, LastChoice (r));
}

shape_grammar::GrammarParameters GothicChurchGrammarParameters (const S &s)
{
	shape_grammar::GrammarParameters params;
	for (const Church::FloatRange &r : Church::FloatRanges ())
		params[r.grammar] = ShortestFloatText (s.*r.field);
	for (const Church::IntRange &r : Church::IntRanges ())
		params[r.grammar] = std::to_string (s.*r.field);
	for (const Church::EnumRange &r : Church::EnumRanges ())
		params[r.grammar] = r.values[static_cast<std::size_t> (std::clamp (s.*r.field, 0, LastChoice (r)))];
	return params;
}

Church::ParameterizedGothicChurch ()
{
	Regenerate ();
}

// Plan, elevation, arcs-boutants, toits, fenetres, puis finesse et matieres.
std::vector<Parameter> Church::GetParameters ()
{
	std::vector<Parameter> parameters;
	const auto add = [&] (const std::string &name) {
		for (const FloatRange &r : FloatRanges ())
			if (name == r.name)
				parameters.push_back (Parameter::MakeFloat (r.name, &(m_settings.*r.field), r.min, r.max));
		for (const IntRange &r : IntRanges ())
			if (name == r.name)
				parameters.push_back (Parameter::MakeInt (r.name, &(m_settings.*r.field), r.min, r.max));
		for (const EnumRange &r : EnumRanges ())
			if (name == r.name)
				parameters.push_back (Parameter::MakeEnum (r.name, &(m_settings.*r.field), r.choices));
	};
	for (const char *name : {"Nave width", "Nave height ratio", "Bays", "Bay length ratio", "Aisle width ratio", "Arch pointedness",
	                         "Arcade pointedness", "Arcade springing level", "Triforium floor level", "Clerestory sill level", "Nave wall top level",
	                         "Clerestory sill slope height", "Nave piers", "West front", "Lancets", "Glazing",
	                         "Aisle wall thickness", "Buttress projection", "Flyer soffit level", "Flyer top level", "Flyer tiers", "Lower flyer soffit level",
	                         "Lower flyer top level", "Flyer slope", "Flyer pier ratio",
	                         "Roof slope", "Roof framing", "Web rise", "Web thickness", "Segments", "Materials"})
		add (name);
	return parameters;
}

void Church::Regenerate ()
{
	namespace sg = shape_grammar;
	ClampGothicChurchSettings (m_settings);

	delete m_pMesh;
	m_pMesh = nullptr;
	m_lastError.clear ();
	m_pieces = 0;

	auto mesh = std::make_unique<Mesh> ();
	try
	{
		RomanesqueDerivation d = DeriveRomanesque (sg::GothicChurchGrammar (), GothicChurchGrammarParameters (m_settings));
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
		m_lastError = "gothic-church/v2 : aucun maillage";
	if (!m_lastError.empty ())
	{
		mesh = std::make_unique<Mesh> ();
		m_pieces = 0;
	}
	m_pMesh = mesh.release ();
	m_pMesh->ComputeNormals ();
}

RomanesqueDerivation Church::DeriveForPrint (const PrintOptions &options) const
{
	Settings settings = m_settings;
	ClampGothicChurchSettings (settings);
	return DeriveGothicChurchForPrint (GothicChurchGrammarParameters (settings), options);
}

} // namespace cgarchi
