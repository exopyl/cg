#pragma once

// ============================================================================
//  File de voutes d'aretes romanes : un berceau penetre de lunettes, en un volume ferme
// ============================================================================
//
// Repere de l'edifice : berceau d'axe X, lunettes d'axe Y, Z vertical ; longueurs en metres, calcul en double,
// un arrondi float par coordonnee.
//
// Berceau et lunettes sont des cylindres de meme rayon `halfSpan` et de meme naissance. Soit u la distance a l'axe de la lunette la
// plus proche, v la distance a l'axe du berceau, R le rayon, e l'epaisseur :
//
//   intrados : springing + sqrt (R^2 - min (u, v, R)^2)
//   extrados : springing + sqrt ((R + e)^2 - min (u, v)^2)
//
// L'intrados est le plus haut des deux cylindres : ils se coupent sur u = v, deux ellipses dans des plans verticaux, en
// diagonale sur le plan et croisees a la clef. Le surplus d'une travee plus longue que 2 R reste en berceau. La voute
// va jusqu'a v = R + embed, dans les murs qui la portent ; au-dela de R, son dessous y est un lit horizontal.
//
// Chaque facette est une bande plane, le long des generatrices de son cylindre : d'un mur a l'arete pour une lunette,
// d'une arete a la suivante pour le berceau. Les deux cylindres ont les memes facettes : l'arete est leur ligne commune.
//
// Hors de portee : lunettes d'un autre rayon que le berceau, surhaussees ou en trompe.
// Registre des conventions : src/cgarchi/docs/romanesque_vaulted_extensions.md (RV-42 a RV-44).

#include <memory>
#include <vector>

class Mesh;

namespace cgarchi
{
namespace romanesque
{

struct UvMap;   // romanesque_uv.h

struct GroinVault
{
	double              start = 0.0, end = 0.0;   // x des bouts
	double              axis = 0.0;               // y de l'axe du berceau
	double              halfSpan = 0.0;           // R
	double              springing = 0.0;          // z de la naissance ; la clef est a springing + halfSpan
	std::vector<double> lunettes;                 // x de leurs axes, croissants ; un par travee
	double              thickness = 0.0;          // e
	double              embed = 0.0;              // entree dans les deux murs, au plus 99 % de l'epaisseur
	int                 segments = 96;            // du tour complet, multiple de 4, au moins 16
};

// Faces de l'intrados d'abord, puis celles de l'extrados, puis les rives. `uv`, s'il est donne, recoit la surface ou chaque face se
// developpe : deroulee le long du cylindre de la bande, depuis sa clef ; une rive, dans son plan.
//
// Refus (std::invalid_argument) : cote non finie, nulle ou negative ; aucune lunette ; lunettes non croissantes, ou a moins de
// `halfSpan` d'un bout ou du milieu de deux axes ; embed > 0,99 thickness ; cote au-dela de
// 1 000 m ; segments si fins que deux stations se confondent ; epaisseur que la fleche des facettes mange.
std::unique_ptr<Mesh> GroinVaultMesh (const GroinVault &vault, UvMap *uv = nullptr);

} // namespace romanesque
} // namespace cgarchi
