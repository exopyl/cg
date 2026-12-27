#pragma once

#include <optional>
#include <string>
#include <vector>

#include <cgarchi/classical_matter_view.h>
#include <cgarchi/classical_monument.h>
#include <cgarchi/classical_plain_matters.h>
#include <cgarchi/classical_temple_labels.h>

namespace cgarchi
{
namespace classical
{

// ============================================================================
//  Vue du temple par matiere, en couleurs unies, pour les trois monuments
// ============================================================================
//
// Registre MT-25 a MT-29, classical_orders_implementation.md, par. 10.26. Une
// matiere par piece ; classes : noms de PlainMatterName, palette PlainMatterPalette.
//   - Parthenon : l'attribution de MatterView ;
//   - Hephaisteion : euthynteria et degre inferieur en poros, frises des porches et
//     de leur prolongement en marbre de Paros, toute autre piece en pentelique.
//     Simplification : les corniches a mutules des flancs melaient Paros et
//     pentelique (Dinsmoor 1941, p. 112) ;
//   - temple d'Ares : les degres et l'euthynteria en pentelique.
class MonumentMatterView final : public TemplePieceView
{
public:
	// `data` : document complet ou exterieur. Leve std::invalid_argument, prefixe
	// "Matiere : ", pour un autre monument ; std::invalid_argument de
	// MonumentKrepisSettings si ses degres sont incomplets.
	explicit MonumentMatterView (const MonumentData &data);

	// Le cote de l'adresse est ignore, son rang aussi hors d'un degre de la krepis.
	// Leve std::invalid_argument, prefixe "Matiere : ", pour un element que le
	// monument n'a pas.
	std::string ClassOf (const TempleAddress &address) const override;

	// Matieres que le monument peut porter, dans l'ordre de PlainMatter.
	std::vector<std::string> Classes () const override;

private:
	enum class Monument { Hephaisteion, Ares, Parthenon };

	PlainMatter MatterOf (const TempleAddress &address) const;

	Monument                  m_monument = Monument::Ares;
	std::optional<MatterView> m_parthenon;        // renseigne pour le Parthenon seul
	int                       m_euthynteria = 0;   // rang de l'adresse KrepisStep, le degre inferieur juste avant
};

} // namespace classical
} // namespace cgarchi
