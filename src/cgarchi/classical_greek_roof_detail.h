#pragma once
// En-tete interne de la couverture grecque, hors de l'API publique : validation
// des champs propres de la sima et de la couverture des pans, et construction
// sur les preuves de validation du fronton et de l'entablement.
#include <functional>
#include <memory>
#include <vector>

#include <cgarchi/classical_greek_pediment_detail.h>
#include <cgarchi/classical_greek_roof.h>

class Mesh;

namespace cgarchi
{
namespace classical
{
namespace detail
{

// Refus "Sima : " de ValidateGreekSimaSettings, le fronton etant valide.
void CheckSima (const GreekSimaSettings &sima, const CheckedPediment &pediment);

// Corps de BuildGreekSimaPieceMeshes sans la validation du fronton ni de
// l'entablement ; valide la sima (CheckSima). `afterEach` : appele sur chaque
// piece construite, dans l'ordre.
std::vector<std::unique_ptr<Mesh>> BuildSimaPieces (const GreekSimaSettings &sima, const CheckedPediment &pediment,
                                                    const CheckedEntablature &entablature,
                                                    const PeristyleLayout &peristyle, double zFoot,
                                                    const std::function<void (const Mesh &)> &afterEach = {});

// Refus "Couverture : " de ValidateGreekRoofTileSettings, le fronton etant
// valide et le peristyle place.
void CheckRoofTiles (const GreekRoofTileSettings &tiles, const CheckedPediment &pediment,
                     const PeristyleLayout &peristyle);

// Corps de BuildGreekRoofTilePieceMeshes sans la validation du fronton ni de
// l'entablement ; valide la couverture (CheckRoofTiles). `afterEach` : appele
// sur chaque piece construite, dans l'ordre.
std::vector<std::unique_ptr<Mesh>> BuildRoofTilePieces (const GreekRoofTileSettings &tiles,
                                                        const CheckedPediment &pediment,
                                                        const CheckedEntablature &entablature,
                                                        const PeristyleLayout &peristyle, double zFoot,
                                                        const std::function<void (const Mesh &)> &afterEach = {},
                                                        const GreekRoofEavesSettings *eaves = nullptr);

// Refus propres a l'egout de ValidateGreekRoofEavesSettings ("Egout : ", et
// "Couverture : " pour le compte des intervalles d'antefixes), le fronton et la
// couverture des pans etant valides et le peristyle place.
void CheckRoofEaves (const GreekRoofEavesSettings &eaves, const GreekRoofTileSettings &tiles,
                     const CheckedPediment &pediment, const PeristyleLayout &peristyle);

// Corps de BuildGreekRoofEavesPieceMeshes sans la validation du fronton ni de
// l'entablement ; valide la couverture et l'egout. `afterEach` : appele sur
// chaque piece construite, dans l'ordre.
std::vector<std::unique_ptr<Mesh>> BuildRoofEavesPieces (const GreekRoofEavesSettings &eaves,
                                                         const GreekRoofTileSettings &tiles,
                                                         const CheckedPediment &pediment,
                                                         const CheckedEntablature &entablature,
                                                         const PeristyleLayout &peristyle, double zFoot,
                                                         const std::function<void (const Mesh &)> &afterEach = {});

} // namespace detail
} // namespace classical
} // namespace cgarchi
