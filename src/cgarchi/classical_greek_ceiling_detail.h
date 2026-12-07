#pragma once

// En-tete interne de l'architecture classique grecque, hors de l'API publique :
// grille des caissons et dalle a caissons (CE-37, CE-38), partagees par les
// plafonds de l'Hephaisteion (classical_greek_ceiling) et ceux des pteras est
// et ouest du Parthenon (classical_greek_peristyle_ceiling).

#include <memory>
#include <vector>

#include <cgarchi/classical_greek_ceiling.h>

class Mesh;

namespace cgarchi
{
namespace classical
{
namespace detail
{

// Produit arrondi en double avant toute somme : jamais contracte en FMA.
double Product (double a, double b);

// Lignes d'une grille de caissons sur un axe : bords [lo, hi], puis, pour chaque
// caisson, bords de l'ouverture et du fond ; `count` caissons centres dans
// [a, b]. kind, par intervalle : 0 plein, 1 ouverture hors du fond, 2 fond.
struct CofferAxis
{
	std::vector<double> lines;
	std::vector<int> kind;
};

CofferAxis CofferAxisOf (double lo, double hi, double a, double b, int count, const CofferSettings &c);

// Champ fautif si deux lignes voisines de la grille se confondent une fois
// arrondies en float : un fond ou un cadre ecrase ('cofferFrame'), ou un plein
// entre deux ouvertures ou au bord ('cofferOpening') ; nullptr sinon.
const char *CollapsedCofferField (const CofferAxis &axis);

// Cotes des couches d'une dalle, strictement croissantes une fois arrondies en
// float : pied, mi-profondeur, fond des caissons (les deux ressauts), dessus.
bool SlabLayersDistinctInFloat (double foot, double top, double depth);

// Dalle a caissons (CE-37, CE-38) : couche basse evidee sous les ouvertures,
// couche moyenne sous les fonds, couche haute pleine.
std::unique_ptr<Mesh> SlabMesh (const CofferAxis &x, const CofferAxis &y, double foot, double top, double depth);

} // namespace detail
} // namespace classical
} // namespace cgarchi
