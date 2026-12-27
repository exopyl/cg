#include <cgarchi/parameterized_tholos.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <utility>

#include <cgarchi/shape_grammar_core_language.h>   // GrammarError, CategoryId
#include <cgarchi/shape_grammar_tholos.h>

#include "mesh.h"

namespace cgarchi
{

std::string ShortestFloatText (float value)
{
	char buffer[32];
	for (int precision = 1; precision <= 9; ++precision)
	{
		std::snprintf (buffer, sizeof buffer, "%.*g", precision, static_cast<double> (value));
		if (std::strtof (buffer, nullptr) == value)
			break;
	}
	return buffer;
}

void ClampTholosSettings (ParameterizedTholos::Settings &s)
{
	using T = ParameterizedTholos;
	const T::Settings defaults;
	if (!std::isfinite (s.diameter))
		s.diameter = defaults.diameter;
	if (!std::isfinite (s.tread))
		s.tread = defaults.tread;
	s.type          = std::clamp (s.type, 0, 1);
	s.order         = std::clamp (s.order, 0, 1);
	s.diameter      = std::clamp (s.diameter, T::kDiameterMin, T::kDiameterMax);
	s.columns       = std::clamp (s.columns, T::kColumnsMin, T::kColumnsMax);
	s.steps         = std::clamp (s.steps, T::kStepsMin, T::kStepsMax);
	s.tread         = std::clamp (s.tread, T::kTreadMin, T::kTreadMax);
	s.segments      = std::clamp (s.segments, T::kSegmentsMin, T::kSegmentsMax);
	s.frieze        = std::clamp (s.frieze, 0, 1);
	s.roof          = std::clamp (s.roof, 0, 1);
	s.domeReference = std::clamp (s.domeReference, 0, 1);
	s.pedestals     = std::clamp (s.pedestals, 0, 1);
	s.materials     = std::clamp (s.materials, 0, 1);
}

shape_grammar::GrammarParameters TholosGrammarParameters (const ParameterizedTholos::Settings &s)
{
	static const char *const kTypes[] = {"monoptere", "periptere"};
	static const char *const kOrders[] = {"ionique", "corinthien"};
	static const char *const kFriezes[] = {"lisse", "sculptee"};
	static const char *const kRoofs[] = {"coupole", "conique"};
	static const char *const kDomeReferences[] = {"stylobate", "marches"};
	static const char *const kPedestals[] = {"aucun", "separes"};
	static const char *const kMaterials[] = {"oui", "non"};
	return {
		{"type", kTypes[std::clamp (s.type, 0, 1)]},
		{"ordre", kOrders[std::clamp (s.order, 0, 1)]},
		{"d", ShortestFloatText (s.diameter)},
		{"colonnes", std::to_string (s.columns)},
		{"marches", std::to_string (s.steps)},
		{"giron", ShortestFloatText (s.tread)},
		{"segments", std::to_string (s.segments)},
		{"frise", kFriezes[std::clamp (s.frieze, 0, 1)]},
		{"toiture", kRoofs[std::clamp (s.roof, 0, 1)]},
		{"referenceCoupole", kDomeReferences[std::clamp (s.domeReference, 0, 1)]},
		{"piedestaux", kPedestals[std::clamp (s.pedestals, 0, 1)]},
		{"materiaux", kMaterials[std::clamp (s.materials, 0, 1)]},
	};
}

ParameterizedTholos::ParameterizedTholos ()
{
	Regenerate ();
}

std::vector<Parameter> ParameterizedTholos::GetParameters ()
{
	Settings &s = m_settings;
	return {
		Parameter::MakeEnum ("Type", &s.type, {"Monopteros", "Peripteros"}),
		Parameter::MakeEnum ("Order", &s.order, {"Ionic", "Corinthian"}),
		Parameter::MakeFloat ("Diameter", &s.diameter, kDiameterMin, kDiameterMax),
		Parameter::MakeInt ("Columns", &s.columns, kColumnsMin, kColumnsMax),
		Parameter::MakeInt ("Steps", &s.steps, kStepsMin, kStepsMax),
		Parameter::MakeFloat ("Tread", &s.tread, kTreadMin, kTreadMax),
		Parameter::MakeInt ("Segments", &s.segments, kSegmentsMin, kSegmentsMax),
		Parameter::MakeEnum ("Frieze", &s.frieze, {"Plain", "Sculpted"}),
		Parameter::MakeEnum ("Roof", &s.roof, {"Dome", "Conical"}),
		Parameter::MakeEnum ("Dome reference", &s.domeReference, {"Stylobate", "Steps included"}),
		Parameter::MakeEnum ("Pedestals", &s.pedestals, {"None", "Separate"}),
		Parameter::MakeEnum ("Materials", &s.materials, {"Yes", "No"}),
	};
}

ParameterizedTholos::Derivation ParameterizedTholos::Derive (const shape_grammar::GrammarParameters &params) const
{
	namespace sg = shape_grammar;
	const sg::Instance instance = sg::Instantiate (sg::TholosGrammar (), params);
	sg::MeshSink sink;
	sg::Derive (instance, sink);
	Derivation d;
	const std::vector<sg::MeshPart> parts = sink.Parts ();
	d.pieces = parts.size ();
	d.mesh = std::make_unique<Mesh> ();
	sink.MoveInto (*d.mesh);
	sg::ApplyTholosMaterials (instance, parts, *d.mesh);
	return d;
}

void ParameterizedTholos::Regenerate ()
{
	ClampTholosSettings (m_settings);

	delete m_pMesh;
	m_pMesh = nullptr;
	m_lastError.clear ();
	m_pieces = 0;

	Derivation d;
	try
	{
		d = Derive (TholosGrammarParameters (m_settings));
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
		m_lastError = "tholos/v2 : aucun maillage";

	if (m_lastError.empty ())
	{
		m_pieces = d.pieces;
		m_pMesh = d.mesh.release ();
	}
	else
		m_pMesh = new Mesh ();
	m_pMesh->ComputeNormals ();
}

} // namespace cgarchi
