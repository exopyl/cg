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

// Choix de `Materials` et valeurs de `materiaux`, dans le meme ordre.
const std::vector<std::string> kMaterialChoices = {"Yes", "No", "Textured"};
constexpr const char *kMaterialValues[] = {"oui", "non", "textures"};
constexpr int kLastMaterial = 2;

// De meme pour `Roof framing` et `charpente`.
const std::vector<std::string> kFramingChoices = {"Yes", "No"};
constexpr const char *kFramingValues[] = {"oui", "non"};
constexpr int kLastFraming = 1;

// De meme pour `Door leaves` et `vantaux`.
const std::vector<std::string> kLeafChoices = {"Open", "Closed", "None"};
constexpr const char *kLeafValues[] = {"ouverts", "fermes", "non"};
constexpr int kLastLeaf = 2;

// De meme pour `Ridge tiles` et `faitieres`, `Cornices` et `corniche`, `String courses` et `bandeaux`, `Opening surrounds` et
// `encadrements`, `Quoins` et `chaines`, `Tympanum` et `tympan`, `Glazing` et `vitrages`.
const std::vector<std::string> kDecorChoices = {"Yes", "No"};
constexpr const char *kDecorValues[] = {"oui", "non"};
constexpr int kLastDecor = 1;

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
		{"Arcade springing", "naissance", &S::arcadeSpringing, 1.f, 10.f},
		{"Pilaster projection", "dosseret", &S::pilasterProjection, 0.f, 0.5f},
		{"Impost projection", "imposte", &S::impostProjection, 0.f, 0.3f},
		{"Apse diameter", "abside", &S::apseDiameter, 2.f, 12.f},
		{"Apse height", "hauteurAbside", &S::apseHeight, 1.5f, 14.f},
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
	for (const Basilica::IntRange &r : Basilica::IntRanges ())
		s.*r.field = std::clamp (s.*r.field, r.min, r.max);
	s.materials = std::clamp (s.materials, 0, kLastMaterial);
	s.roofFraming = std::clamp (s.roofFraming, 0, kLastFraming);
	s.ridgeTiles = std::clamp (s.ridgeTiles, 0, kLastDecor);
	s.cornices = std::clamp (s.cornices, 0, kLastDecor);
	s.stringCourses = std::clamp (s.stringCourses, 0, kLastDecor);
	s.openingSurrounds = std::clamp (s.openingSurrounds, 0, kLastDecor);
	s.quoins = std::clamp (s.quoins, 0, kLastDecor);
	s.tympanum = std::clamp (s.tympanum, 0, kLastDecor);
	s.doorLeaves = std::clamp (s.doorLeaves, 0, kLastLeaf);
	s.glazing = std::clamp (s.glazing, 0, kLastDecor);
}

shape_grammar::GrammarParameters RomanesqueBasilicaGrammarParameters (const Basilica::Settings &s)
{
	shape_grammar::GrammarParameters params;
	for (const Basilica::FloatRange &r : Basilica::FloatRanges ())
		params[r.grammar] = ShortestFloatText (s.*r.field);
	for (const Basilica::IntRange &r : Basilica::IntRanges ())
		params[r.grammar] = std::to_string (s.*r.field);
	params["materiaux"] = kMaterialValues[std::clamp (s.materials, 0, kLastMaterial)];
	params["charpente"] = kFramingValues[std::clamp (s.roofFraming, 0, kLastFraming)];
	params["faitieres"] = kDecorValues[std::clamp (s.ridgeTiles, 0, kLastDecor)];
	params["corniche"] = kDecorValues[std::clamp (s.cornices, 0, kLastDecor)];
	params["bandeaux"] = kDecorValues[std::clamp (s.stringCourses, 0, kLastDecor)];
	params["encadrements"] = kDecorValues[std::clamp (s.openingSurrounds, 0, kLastDecor)];
	params["chaines"] = kDecorValues[std::clamp (s.quoins, 0, kLastDecor)];
	params["tympan"] = kDecorValues[std::clamp (s.tympanum, 0, kLastDecor)];
	params["vantaux"] = kLeafValues[std::clamp (s.doorLeaves, 0, kLastLeaf)];
	params["vitrages"] = kDecorValues[std::clamp (s.glazing, 0, kLastDecor)];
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
	return {
		real ("Nave width"), real ("Aisle width"), real ("Bay length"), integer ("Bays"),
		real ("Wall thickness"), real ("Nave wall height"), real ("Aisle wall height"), real ("Roof slope"),
		Parameter::MakeEnum ("Roof framing", &s.roofFraming, kFramingChoices),
		Parameter::MakeEnum ("Ridge tiles", &s.ridgeTiles, kDecorChoices),
		Parameter::MakeEnum ("Cornices", &s.cornices, kDecorChoices),
		Parameter::MakeEnum ("String courses", &s.stringCourses, kDecorChoices),
		Parameter::MakeEnum ("Opening surrounds", &s.openingSurrounds, kDecorChoices),
		Parameter::MakeEnum ("Quoins", &s.quoins, kDecorChoices),
		real ("Pier width"), real ("Arcade springing"), real ("Pilaster projection"), real ("Impost projection"),
		real ("Apse diameter"), real ("Apse height"), integer ("Apse windows"), integer ("Sanctuary steps"),
		real ("Window width"), real ("Window ratio"), real ("Lower window ratio"), real ("Clerestory sill"), real ("Aisle window sill"), real ("Window splay"),
		real ("Portal width"), integer ("Portal orders"),
		Parameter::MakeEnum ("Tympanum", &s.tympanum, kDecorChoices),
		Parameter::MakeEnum ("Door leaves", &s.doorLeaves, kLeafChoices),
		Parameter::MakeEnum ("Glazing", &s.glazing, kDecorChoices),
		real ("Buttress projection"),
		integer ("Segments"),
		Parameter::MakeEnum ("Materials", &s.materials, kMaterialChoices),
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
