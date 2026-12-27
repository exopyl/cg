#pragma once

// ============================================================================
//  Matieres de l'architecture romane
// ============================================================================
//
// Une matiere par face, donnee par le constructeur de la piece ; chacune devient
// un materiau du maillage, une couleur unie. Teintes et attribution : registre
// RM-16 a RM-21 de src/cgarchi/docs/romanesque_church_implementation.md.

#include <array>
#include <optional>
#include <string>

#include <cgarchi/classical_material_palettes.h>   // MaterialPalette

namespace cgarchi
{
namespace romanesque
{

enum class Matter : unsigned char { CutStone, Rubble, Plaster, Tile, Paving };

constexpr std::array<Matter, 5> kMatters = {Matter::CutStone, Matter::Rubble, Matter::Plaster, Matter::Tile, Matter::Paving};

// Nom du materiau, en ASCII sans espace (les noms d'un .mtl n'en admettent pas) :
// "pierre_taillee", "moellon", "enduit", "tuile", "dallage".
const char *MatterName (Matter matter);

// Matiere de ce nom ; rien si aucune ne le porte.
std::optional<Matter> MatterNamed (const std::string &name);

// Une couleur unie (MaterialColor) par matiere, sous son nom.
classical::MaterialPalette MatterPalette ();

} // namespace romanesque
} // namespace cgarchi
