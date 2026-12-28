#pragma once

// ============================================================================
//  Matieres de l'architecture romane
// ============================================================================
//
// Une matiere par face, donnee par le constructeur de la piece ; chacune devient
// un materiau du maillage, une couleur unie ou une image. Teintes, attribution et
// images : registre RM-16 a RM-26 et RM-34 de
// src/cgarchi/docs/romanesque_church_implementation.md.

#include <array>
#include <map>
#include <optional>
#include <string>
#include <string_view>

#include <cgarchi/classical_material_palettes.h>   // MaterialPalette

class Mesh;

namespace cgarchi
{
namespace romanesque
{

enum class Matter : unsigned char { CutStone, Rubble, Plaster, Tile, Paving, Timber };

constexpr std::array<Matter, 6> kMatters = {Matter::CutStone, Matter::Rubble, Matter::Plaster,
                                            Matter::Tile, Matter::Paving, Matter::Timber};

// Nom du materiau, en ASCII sans espace (les noms d'un .mtl n'en admettent pas) :
// "pierre_taillee", "moellon", "enduit", "tuile", "dallage", "bois".
const char *MatterName (Matter matter);

// Matiere de ce nom ; rien si aucune ne le porte.
std::optional<Matter> MatterNamed (const std::string &name);

// Une couleur unie (MaterialColor) par matiere, sous son nom.
classical::MaterialPalette MatterPalette ();

// Cote d'un carreau de l'image de cette matiere, en metres
// (tools/make_romanesque_textures.py, `meters`).
double MatterTileMeters (Matter matter);

// Images des six matieres, de leur nom aux octets d'un PNG ou JPEG.
using MatterImages = std::map<std::string, std::string_view>;

// Images que TexturedMatterPalette donnera, copiees. cgarchi n'en contient aucune :
// un programme les enregistre a son demarrage, avant toute generation (UseRomanesqueTextures,
// textures/romanesque_textures.h). Vide : retire celles qui le sont. Leve
// std::invalid_argument, prefixe "Matieres : ", images enregistrees inchangees, si une matiere
// n'a pas d'image, ou des octets ni PNG ni JPEG.
void RegisterMatterImages (const MatterImages &images);

bool HasMatterImages ();

// Un materiau (MaterialPbr) par matiere, sous son nom : image enregistree,
// embarquee telle quelle par l'export GLB (cgpbr::TextureRef::encoded), facteur
// blanc, metal 0. Il ne porte pas d'image decodee. Sans image enregistree,
// MatterPalette ().
classical::MaterialPalette TexturedMatterPalette ();

// Vrai si FlattenTexturedMatters aurait un materiau a remplacer.
bool HasTexturedMatters (const Mesh &mesh);

// Remplace par sa couleur unie chaque materiau a image encodee qui porte le nom d'une
// matiere, et rend leur nombre : pour un format qui n'embarque pas d'image.
unsigned FlattenTexturedMatters (Mesh &mesh);

} // namespace romanesque
} // namespace cgarchi
