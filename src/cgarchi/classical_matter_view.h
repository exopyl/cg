#pragma once

#include <map>
#include <string>
#include <string_view>
#include <vector>

#include <cgarchi/classical_material_palettes.h>
#include <cgarchi/classical_monument.h>
#include <cgarchi/classical_temple.h>
#include <cgarchi/classical_temple_labels.h>

namespace cgarchi
{
namespace classical
{

// ============================================================================
//  Vue du temple par matiere, et sa palette texturee
// ============================================================================
//
// Registre MT-19 a MT-22, classical_orders_implementation.md section 10.26.
// Etat d'origine, sans polychromie ni patine. Le Parthenon seul : le document des
// autres monuments ne donne pas leurs matieres.

constexpr const char *kPentelicMarble = "matiere:marbre-pentelique";
constexpr const char *kParianMarble = "matiere:marbre-paros";
constexpr const char *kPiraeusStone = "matiere:pierre-piree";

// Cote d'un carreau des images, en metres (tools/make_stone_textures.py,
// TILE_METERS) : TempleUvSettings::tileSize d'un maillage en metres, celui de
// BuildMonumentMesh.
constexpr double kStoneTileMeters = 2.0;

// Pans et couvre-joints en marbre de Paros ; euthynteria en pierre du Piree ;
// toute autre piece en marbre pentelique.
class MatterView final : public TemplePieceView
{
public:
	// Leve std::invalid_argument, prefixe "Matiere : ", si `data` n'est pas le
	// Parthenon (MonumentData::monument), complet ou exterieur ; std::invalid_argument
	// de MonumentKrepisSettings si ses degres sont incomplets : l'euthynteria est le
	// degre que cette conversion pose le plus bas.
	explicit MatterView (const MonumentData &data);

	// Le cote de l'adresse est ignore, son rang aussi hors d'un degre de la krepis.
	// Leve std::invalid_argument, prefixe "Matiere : ", pour un element que le
	// Parthenon n'a pas, nomme par son rang dans TempleElement, ou hors de
	// l'enumeration.
	std::string ClassOf (const TempleAddress &address) const override;

	// Les trois cles, dans l'ordre de la legende : pentelique, Paros, Piree.
	std::vector<std::string> Classes () const override;

private:
	int m_euthynteria = 0;   // rang de l'adresse KrepisStep
};

// Un materiau par classe : l'image PNG ou JPEG donnee pour elle, embarquee telle
// quelle par l'export GLB (cgpbr::TextureRef::encoded), facteur blanc, metal 0,
// rugosite de la pierre, deux faces. Il ne porte pas d'image decodee : hors du
// GLB, il est blanc. `images` va d'une cle a ses octets, copies par la fabrique ;
// ils doivent vivre autant que la palette. Le maillage doit porter des UV
// (classical_temple_uv.h) pour que l'export garde l'image.
// Leve std::invalid_argument, prefixe "Matiere : ", si une des trois classes n'a
// pas d'image, ou des octets ni PNG ni JPEG.
MaterialPalette MatterPalette (const std::map<std::string, std::string_view> &images);

} // namespace classical
} // namespace cgarchi
