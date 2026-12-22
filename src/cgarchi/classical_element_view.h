#pragma once

#include <string>
#include <vector>

#include <cgarchi/classical_material_palettes.h>
#include <cgarchi/classical_temple.h>
#include <cgarchi/classical_temple_labels.h>

namespace cgarchi
{
namespace classical
{

// ============================================================================
//  Vue du temple par element de l'ouvrage, et sa palette
// ============================================================================
//
// Douze groupes (registre MT-4, classical_orders_implementation.md section 10.26),
// cles dans l'ordre de la legende, du sol au toit :
//   element:krepis                  degres, toichobate, sol du naos, degres de la cella
//   element:colonne                 colonnes du peristyle, des porches et de l'interieur
//   element:murs-antes              murs, murs de refend et leur surelevation, antes, seuil
//   element:entablement             anneau du peristyle : architrave, tenia, frise, corniche
//   element:triglyphe               triglyphes
//   element:regula-mutule           regulae et mutules, gouttes comprises
//   element:architraves-interieures architraves des porches, des murs, des colonnades et du prolongement
//   element:frise-cella             frises des porches, de la cella et du prolongement
//   element:thranos-couronnements   assise XVII (naos, porches, refends), thranos, couronnements,
//                                   moulures, corniches interieures
//   element:plafonds                poutres, blocs et dalles
//   element:fronton                 corniches rampantes et comble, dont les abouts sont les tympans
//   element:couverture              pans, couvre-joints, egouts, antefixes et sima
// Le groupe ne depend que de l'element de l'adresse, jamais du document : la vue
// vaut pour tout monument.

class ElementView final : public TemplePieceView
{
public:
	// Le cote et le rang de l'adresse sont ignores. Leve std::invalid_argument,
	// prefixe "Element : ", pour un element hors de l'enumeration.
	std::string ClassOf (const TempleAddress &address) const override;

	// Les douze cles, qu'un document en construise les pieces ou non.
	std::vector<std::string> Classes () const override;
};

// Une couleur unie par groupe, la meme pour tout document.
MaterialPalette ElementPalette ();

} // namespace classical
} // namespace cgarchi
