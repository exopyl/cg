#include <cgarchi/parameterized_romanesque_vaulted.h>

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

using Vaulted = ParameterizedRomanesqueVaulted;
using S = Vaulted::Settings;

constexpr float kMinProjection = 0.01f;   // m, `saillieMin` de la grammaire
constexpr float S::*kProjections[] = {&S::impostProjection, &S::buttressProjection};

struct Choice
{
	const char *label;     // choix de la forme
	const char *grammar;   // valeur de la grammaire
};
const std::vector<Choice> kYesNo = {{"Yes", "oui"}, {"No", "non"}};
const std::vector<Choice> kCornices = {{"Yes", "oui"}, {"No", "non"}, {"Arches", "arceaux"}};
const std::vector<Choice> kAisleVaults = {{"Half-barrel", "demiBerceaux"}, {"Groin", "aretes"}, {"Groin with ribs", "aretesDoubleaux"}};
const std::vector<Choice> kBelfries = {{"None", "aucun"}, {"Tower", "tour"}};
const std::vector<Choice> kSpires = {{"Cone", "cone"}, {"Pyramid roof", "pavillon"}};
const std::vector<Choice> kFacades = {{"Plain", "nue"}, {"Poitevin", "poitevine"}};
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
	{"Aisle vaults", "voutesBasCotes", &S::aisleVaults, kAisleVaults},
	{"Aisle apses", "absidioles", &S::aisleApses, kYesNo},
	{"Belfry", "clocher", &S::belfry, kBelfries},
	{"Spire", "fleche", &S::spire, kSpires},
	{"Bells", "cloches", &S::bells, kYesNo},
	{"Cornices", "corniche", &S::cornices, kCornices},
	{"Facade", "facade", &S::facade, kFacades},
	{"Opening surrounds", "encadrements", &S::openingSurrounds, kYesNo},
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

const std::vector<Vaulted::FloatRange> &Vaulted::FloatRanges ()
{
	static const std::vector<FloatRange> ranges = {
		{"Nave width", "largeur", &S::naveWidth, 3.f, 10.f},
		{"Aisle width", "basCote", &S::aisleWidth, 1.5f, 6.f},
		{"Bay length", "travee", &S::bayLength, 2.5f, 8.f},
		{"Wall thickness", "epaisseur", &S::wallThickness, 0.6f, 2.f},
		{"Outer wall height", "hauteur", &S::outerWallHeight, 5.f, 20.f},
		{"Roof slope", "pente", &S::roofSlope, 0.3f, 1.2f},
		{"Vault springing", "naissance", &S::vaultSpringing, 4.f, 18.f},
		{"Vault pointedness", "brisure", &S::vaultPointedness, 0.5f, 1.f},
		{"Rib projection", "doubleau", &S::ribProjection, 0.1f, 0.5f},
		{"Pier width", "pile", &S::pierWidth, 0.6f, 2.5f},
		{"Arcade springing", "arcade", &S::arcadeSpringing, 2.f, 15.f},
		{"Arcade pointedness", "brisureArcades", &S::arcadePointedness, 0.5f, 1.f},
		{"Impost projection", "imposte", &S::impostProjection, 0.f, 0.3f},
		{"Column diameter", "colonne", &S::columnDiameter, 0.2f, 0.6f},
		{"Apse diameter", "abside", &S::apseDiameter, 2.f, 9.f},
		{"Apse height", "hauteurAbside", &S::apseHeight, 2.f, 14.f},
		{"Aisle apse diameter", "absidiole", &S::aisleApseDiameter, 1.2f, 4.f},
		{"Aisle apse height", "hauteurAbsidioles", &S::aisleApseHeight, 2.f, 12.f},
		{"Window width", "fenetre", &S::windowWidth, 0.15f, 2.f},
		{"Window ratio", "elancement", &S::windowRatio, 1.f, 5.f},
		{"Window splay", "ebrasement", &S::windowSplay, 1.f, 2.5f},
		{"Window pointedness", "brisureFenetres", &S::windowPointedness, 0.5f, 1.f},
		{"Aisle window sill", "appui", &S::aisleWindowSill, 0.5f, 15.f},
		{"Facade window sill", "appuiFacade", &S::facadeWindowSill, 2.f, 16.f},
		{"Portal width", "portail", &S::portalWidth, 0.8f, 4.f},
		{"Portal pointedness", "brisurePortail", &S::portalPointedness, 0.5f, 1.f},
		{"Buttress projection", "saillie", &S::buttressProjection, 0.f, 1.5f},
		{"Bell opening width", "baie", &S::bellOpeningWidth, 0.3f, 2.f},
		{"Belfry width", "largeurClocher", &S::belfryWidth, 0.f, 12.f},
	};
	return ranges;
}

const std::vector<Vaulted::IntRange> &Vaulted::IntRanges ()
{
	static const std::vector<IntRange> ranges = {
		{"Bays", "travees", &S::bays, 2, 12},
		{"Apse windows", "fenetresAbside", &S::apseWindows, 0, 3},
		{"Portal orders", "ressauts", &S::portalOrders, 0, 3},
		{"Bell openings", "baies", &S::bellOpenings, 1, 3},
		{"Segments", "segments", &S::segments, 32, 512},
	};
	return ranges;
}

void ClampRomanesqueVaultedSettings (Vaulted::Settings &s)
{
	const S defaults;
	for (const Vaulted::FloatRange &r : Vaulted::FloatRanges ())
	{
		if (!std::isfinite (s.*r.field))
			s.*r.field = defaults.*r.field;
		s.*r.field = std::clamp (s.*r.field, r.min, r.max);
	}
	// Domaine de la grammaire : 0, ou au moins `saillieMin`.
	for (float S::*projection : kProjections)
		if (s.*projection > 0.f)
			s.*projection = std::max (s.*projection, kMinProjection);
	for (const Vaulted::IntRange &r : Vaulted::IntRanges ())
		s.*r.field = std::clamp (s.*r.field, r.min, r.max);
	for (const EnumSetting &e : kEnums)
		s.*e.field = ClampedChoice (e, s.*e.field);
}

shape_grammar::GrammarParameters RomanesqueVaultedGrammarParameters (const Vaulted::Settings &s)
{
	shape_grammar::GrammarParameters params;
	for (const Vaulted::FloatRange &r : Vaulted::FloatRanges ())
		params[r.grammar] = ShortestFloatText (s.*r.field);
	for (const Vaulted::IntRange &r : Vaulted::IntRanges ())
		params[r.grammar] = std::to_string (s.*r.field);
	for (const EnumSetting &e : kEnums)
		params[e.grammar] = e.choices[static_cast<std::size_t> (ClampedChoice (e, s.*e.field))].grammar;
	return params;
}

Vaulted::ParameterizedRomanesqueVaulted ()
{
	Regenerate ();
}

std::vector<Parameter> Vaulted::GetParameters ()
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
		real ("Wall thickness"), real ("Outer wall height"), real ("Roof slope"),
		real ("Vault springing"), real ("Vault pointedness"), choice ("Aisle vaults"), real ("Rib projection"),
		real ("Pier width"), real ("Arcade springing"), real ("Arcade pointedness"), real ("Impost projection"), real ("Column diameter"),
		real ("Apse diameter"), real ("Apse height"), integer ("Apse windows"),
		choice ("Aisle apses"), real ("Aisle apse diameter"), real ("Aisle apse height"),
		real ("Window width"), real ("Window ratio"), real ("Window splay"), real ("Window pointedness"),
		real ("Aisle window sill"), real ("Facade window sill"),
		real ("Portal width"), integer ("Portal orders"), real ("Portal pointedness"),
		real ("Buttress projection"),
		choice ("Belfry"), choice ("Spire"), integer ("Bell openings"), real ("Bell opening width"), real ("Belfry width"), choice ("Bells"),
		choice ("Cornices"), choice ("Facade"), choice ("Opening surrounds"), choice ("Door leaves"), choice ("Glazing"),
		integer ("Segments"),
		choice ("Materials"),
	};
}

void Vaulted::Regenerate ()
{
	namespace sg = shape_grammar;
	ClampRomanesqueVaultedSettings (m_settings);

	delete m_pMesh;
	m_pMesh = nullptr;
	m_lastError.clear ();
	m_pieces = 0;

	auto mesh = std::make_unique<Mesh> ();
	try
	{
		RomanesqueDerivation d = DeriveRomanesque (sg::RomanesqueVaultedGrammar (), RomanesqueVaultedGrammarParameters (m_settings));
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
		m_lastError = "romanesque-vaulted/v2 : aucun maillage";
	if (!m_lastError.empty ())
	{
		mesh = std::make_unique<Mesh> ();
		m_pieces = 0;
	}
	m_pMesh = mesh.release ();
	m_pMesh->ComputeNormals ();
}

RomanesqueDerivation Vaulted::DeriveForPrint (const PrintOptions &options) const
{
	Settings settings = m_settings;
	ClampRomanesqueVaultedSettings (settings);
	return DeriveRomanesque (shape_grammar::RomanesqueVaultedGrammar (), RomanesqueVaultedGrammarParameters (settings), &options);
}

} // namespace cgarchi
