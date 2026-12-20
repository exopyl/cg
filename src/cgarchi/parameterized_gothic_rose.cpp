#include <cgarchi/parameterized_gothic_rose.h>

#include <algorithm>
#include <cstdio>
#include <limits>
#include <memory>
#include <utility>

#include "mesh.h"

namespace cgarchi
{

namespace
{

std::string Real (double x)
{
	char buffer[64];
	std::snprintf (buffer, sizeof buffer, "%.*g", std::numeric_limits<double>::max_digits10, x);
	return buffer;
}

std::string Line (const char *code, const GothicDiagnostic *entry)
{
	std::string s = code;
	if (entry && !entry->parameter.empty ())
		s += " (" + entry->parameter + ")";
	if (entry && !entry->message.empty ())
		s += " : " + entry->message;
	return s;
}

const GothicDiagnostic *FirstEntry (const GothicBuildReport &report, bool error, int code)
{
	for (const GothicDiagnostic &e : report.entries)
		if (e.error == error && e.code == code)
			return &e;
	return nullptr;
}

} // namespace

void ClampGothicRoseSettings (ParameterizedGothicRose::Settings &s)
{
	using R = ParameterizedGothicRose;
	s.diameter  = std::clamp (s.diameter, R::kDiameterMin, R::kDiameterMax);
	s.count     = std::clamp (s.count, R::kCountMin, R::kCountMax);
	s.phase     = std::clamp (s.phase, 0, 1);
	s.head      = std::clamp (s.head, 0, 2);
	s.eye       = std::clamp (s.eye, R::kEyeMin, R::kEyeMax);
	s.member    = std::clamp (s.member, R::kMemberMin, R::kMemberMax);
	s.extrusion = std::clamp (s.extrusion, R::kExtrusionMin, R::kExtrusionMax);
}

shape_grammar::GrammarParameters GothicRoseGrammarParameters (const ParameterizedGothicRose::Settings &s)
{
	static const char *const kPhases[] = {"vide_sur_axe", "rayon_sur_axe"};
	static const char *const kHeads[] = {"plein_cintre", "brisee", "trilobee"};
	return {
		{"diametre", Real (s.diameter)},
		{"n", std::to_string (s.count)},
		{"phase", kPhases[std::clamp (s.phase, 0, 1)]},
		{"tete", kHeads[std::clamp (s.head, 0, 2)]},
		{"oeil", Real (s.eye)},
		{"membre", Real (s.member)},
		{"epaisseur", Real (s.extrusion)},
		{"sortie", "maillage"},
	};
}

ParameterizedGothicRose::ParameterizedGothicRose ()
{
	Regenerate ();
}

std::vector<Parameter> ParameterizedGothicRose::GetParameters ()
{
	Settings &s = m_settings;
	return {
		Parameter::MakeFloat ("Diameter", &s.diameter, kDiameterMin, kDiameterMax),
		Parameter::MakeInt ("Count", &s.count, kCountMin, kCountMax),
		Parameter::MakeEnum ("Phase", &s.phase, {"Void on axis", "Member on axis"}),
		Parameter::MakeEnum ("Head", &s.head, {"Round", "Pointed", "Trefoil"}),
		Parameter::MakeFloat ("Eye ratio", &s.eye, kEyeMin, kEyeMax),
		Parameter::MakeFloat ("Member width", &s.member, kMemberMin, kMemberMax),
		Parameter::MakeFloat ("Extrusion", &s.extrusion, kExtrusionMin, kExtrusionMax),
	};
}

shape_grammar::RoseDerivation ParameterizedGothicRose::Derive (const shape_grammar::GrammarParameters &params) const
{
	return shape_grammar::DeriveRose (params);
}

void ParameterizedGothicRose::Regenerate ()
{
	ClampGothicRoseSettings (m_settings);

	delete m_pMesh;
	m_pMesh = nullptr;
	m_layers = {};
	m_lastError.clear ();
	m_warnings.clear ();

	std::unique_ptr<Mesh> mesh;
	try
	{
		shape_grammar::RoseDerivation d = Derive (GothicRoseGrammarParameters (m_settings));
		m_layers = std::move (d.layers);
		mesh = std::move (d.mesh);
	}
	catch (const std::exception &e)
	{
		m_layers = {};
		m_layers.report.Record (GothicBuildError::ConstructionFailed, "", std::string ("exception : ") + e.what ());
	}
	const GothicBuildReport &report = m_layers.report;

	for (std::size_t k = 0; k < kGothicBuildErrorCount && m_lastError.empty (); ++k)
		if (report.errorCounts[k] && static_cast<GothicBuildError> (k) != GothicBuildError::MeshNotStrict)
			m_lastError = Line (GothicBuildErrorName (static_cast<GothicBuildError> (k)),
			                    FirstEntry (report, true, static_cast<int> (k)));
	if (m_lastError.empty () && !mesh)
		m_lastError = "rose-roue/v2 : aucun maillage";

	const auto append = [this] (const std::string &line) { m_warnings += (m_warnings.empty () ? "" : "\n") + line; };
	if (report.Count (GothicBuildError::MeshNotStrict))
		append (Line (GothicBuildErrorName (GothicBuildError::MeshNotStrict),
		              FirstEntry (report, true, static_cast<int> (GothicBuildError::MeshNotStrict))));
	for (std::size_t k = 0; k < kGothicBuildWarningCount; ++k)
		if (report.counts[k])
			append (Line (GothicBuildWarningName (static_cast<GothicBuildWarning> (k)),
			              FirstEntry (report, false, static_cast<int> (k))));

	m_pMesh = m_lastError.empty () && mesh ? mesh.release () : new Mesh ();
	m_pMesh->ComputeNormals ();
}

} // namespace cgarchi
