#include <cgarchi/parameterized_gothic_rose_base.h>

#include <cstddef>
#include <cstdio>
#include <exception>
#include <limits>
#include <memory>
#include <utility>

#include "mesh.h"

namespace cgarchi
{

namespace
{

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

std::string GothicRoseReal (double x)
{
	char buffer[64];
	std::snprintf (buffer, sizeof buffer, "%.*g", std::numeric_limits<double>::max_digits10, x);
	return buffer;
}

void ParameterizedGothicRoseBase::Regenerate ()
{
	ClampSettings ();

	delete m_pMesh;
	m_pMesh = nullptr;
	m_layers = {};
	m_lastError.clear ();
	m_warnings.clear ();

	std::unique_ptr<Mesh> mesh;
	try
	{
		shape_grammar::RoseDerivation d = Derive (DerivationParameters ());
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
		m_lastError = std::string (GrammarId ()) + " : aucun maillage";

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
