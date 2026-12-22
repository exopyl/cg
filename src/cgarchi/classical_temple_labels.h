#pragma once

#include <string>
#include <vector>

#include <cgarchi/classical_material_palettes.h>
#include <cgarchi/classical_temple.h>

namespace cgarchi
{
namespace classical
{

// ============================================================================
//  Vues du temple : adresse de piece -> cle de classe
// ============================================================================
//
// Une vue ignore les couleurs, la palette (classical_material_palettes.h) ignore
// les adresses. Ne pas colorer un temple, c'est ne rien appeler d'ici.

class TemplePieceView
{
public:
	virtual ~TemplePieceView () = default;

	// Cle de classe de la piece d'adresse `address`.
	virtual std::string ClassOf (const TempleAddress &address) const = 0;

	// Cles que ClassOf peut rendre, chacune une fois, dans l'ordre de la legende.
	virtual std::vector<std::string> Classes () const = 0;
};

// Plages de faces de `parts` (BuildTempleMesh, MonumentBuild::parts), une par
// piece et dans le meme ordre, chacune classee par `view`.
std::vector<ClassifiedRange> ClassifyTempleParts (const TemplePieceView &view, const std::vector<TempleMeshPart> &parts);

} // namespace classical
} // namespace cgarchi
