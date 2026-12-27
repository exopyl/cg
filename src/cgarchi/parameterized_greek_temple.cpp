#include <cgarchi/parameterized_greek_temple.h>

#include <exception>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include <cgarchi/classical_monument.h>
#include <cgarchi/classical_monument_matters.h>
#include "mesh.h"

namespace cgarchi
{

namespace
{

// Metres du temple -> millimetres du monde (opus.cli/main.cpp).
constexpr float kMillimetresPerMetre = 1000.0f;

const char *PartLabel (classical::MonumentPart part)
{
	using classical::MonumentPart;
	switch (part)
	{
	case MonumentPart::Krepis:         return "krepis";
	case MonumentPart::Peristyle:      return "peristyle";
	case MonumentPart::Columns:        return "colonnes";
	case MonumentPart::Entablature:    return "entablement";
	case MonumentPart::Pediment:       return "fronton";
	case MonumentPart::Cella:          return "cella";
	case MonumentPart::Porches:        return "porches";
	case MonumentPart::Interior:       return "interieur";
	case MonumentPart::Epicranitis:    return "epicranitis";
	case MonumentPart::PorchExtension: return "prolongement est";
	case MonumentPart::EastCeiling:    return "plafond est";
	case MonumentPart::FlankCeilings:  return "plafonds des flancs";
	case MonumentPart::Ceilings:       return "plafonds des pteras";
	case MonumentPart::Roof:           return "couverture";
	}
	return "?";
}

void AppendList (std::string &out, const char *title, const std::vector<std::string> &items)
{
	if (items.empty ())
		return;
	out += out.empty () ? "" : " ; ";
	out += title;
	out += " : ";
	for (std::size_t i = 0; i < items.size (); ++i)
		out += (i ? ", " : "") + items[i];
}

} // namespace

const char *GreekTempleDocumentName (int monument)
{
	switch (monument)
	{
	case static_cast<int> (GreekTempleMonument::Hephaistos): return "temple-hephaistos";
	case static_cast<int> (GreekTempleMonument::Ares):       return "temple-ares";
	case static_cast<int> (GreekTempleMonument::Parthenon):  return "temple-parthenon";
	default:
		throw std::invalid_argument ("Greek Temple : monument " + std::to_string (monument) + " hors de [0, " +
		                             std::to_string (kGreekTempleMonumentCount) + ")");
	}
}

std::string GreekTempleMonumentWarning (const std::string &name)
{
	using classical::MonumentPartState;
	const classical::MonumentData &document = classical::EmbeddedMonument (name);
	const auto report = classical::ReportMonumentParts (document);
	std::vector<std::string> built, absent, incomplete, blocked;
	for (const classical::MonumentPartReport &r : report)
	{
		const std::string label = PartLabel (r.part);
		switch (r.state)
		{
		case MonumentPartState::Built:            built.push_back (label); break;
		case MonumentPartState::CompleteNotBuilt: break;
		case MonumentPartState::Absent:
			// Partie exclue par un bloc present (decision P9-18), ou couverture, qu'aucun README ne cote entiere
			// (decision P10-9) : ni absente, ni partielle.
			if (r.part != classical::MonumentPart::Roof && !classical::MonumentPartExcludedBy (document, r.part))
				absent.push_back (label);
			break;
		case MonumentPartState::Incomplete:
		{
			std::string item = label + " (manquent";
			for (const std::string &key : r.missingKeys)
				item += " " + key;
			incomplete.push_back (item + ")");
			break;
		}
		case MonumentPartState::Blocked:
			blocked.push_back (label + " (depend de " + (r.blockedBy ? PartLabel (*r.blockedBy) : "?") + ")");
			break;
		}
	}
	if (absent.empty () && incomplete.empty () && blocked.empty ())
		return {};
	std::string lists;
	AppendList (lists, "construit (document)", built);
	AppendList (lists, "absentes du document", absent);
	AppendList (lists, "incompletes", incomplete);
	AppendList (lists, "bloquees", blocked);
	return "monument partiel : " + lists;
}

std::vector<Parameter> ParameterizedGreekTemple::GetParameters ()
{
	return {
		Parameter::MakeEnum ("Monument", &m_monument, {"Hephaistos", "Ares", "Parthenon"}),
		Parameter::MakeBool ("Interior", &m_interior),
		Parameter::MakeEnum ("Materials", &m_materials, {"Yes", "No"}),
	};
}

void ParameterizedGreekTemple::Regenerate ()
{
	delete m_pMesh;
	m_pMesh = nullptr;
	m_lastError.clear ();
	m_warnings.clear ();
	try
	{
		const std::string name = GreekTempleDocumentName (m_monument);
		const classical::MonumentData &embedded = classical::EmbeddedMonument (name);
		classical::MonumentBuild build =
			m_interior ? classical::BuildMonumentMesh (embedded) : classical::BuildMonumentMesh (classical::MonumentExterior (embedded));
		std::unique_ptr<Mesh> mesh = std::move (build.mesh);
		if (Materials ())
		{
			const classical::MonumentMatterView view (embedded);
			const std::vector<classical::ClassifiedRange> ranges = classical::ClassifyTempleParts (view, build.parts);
			classical::ApplyClassMaterials (*mesh, ranges.data (), ranges.size (), classical::PlainMatterPalette ());
		}
		mesh->scale (kMillimetresPerMetre);

		std::string warnings = GreekTempleMonumentWarning (name);
		if (mesh->GetNFaces () > kGreekTempleFaceWarning)
		{
			warnings += warnings.empty () ? "" : "\n";
			warnings += "maillage lourd : " + std::to_string (mesh->GetNFaces ()) + " faces (au-dela de " +
			            std::to_string (kGreekTempleFaceWarning) + ")" +
			            (m_interior ? " : decocher Interior pour le temple exterieur seul" : " : temple exterieur seul, sans reglage plus leger");
		}
		m_warnings = std::move (warnings);
		m_pMesh = mesh.release ();
	}
	catch (const std::exception &e)
	{
		m_lastError = e.what ();
		m_warnings.clear ();
		m_pMesh = new Mesh ();
	}
	m_pMesh->ComputeNormals ();
}

} // namespace cgarchi
