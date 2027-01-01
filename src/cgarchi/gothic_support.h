#pragma once

// ============================================================================
//  Supports gothiques : pile cantonnee ou ronde, colonnette, table
// ============================================================================
//
// Longueurs en metres, Z vertical, calcul en double. Chaque piece est un volume ferme,
// oriente vers l'exterieur, a facettes planes : sections horizontales empilees de bas en
// haut. Les pieces d'un support entrent l'une dans l'autre ; aucune n'est unie aux autres.
// Registre des conventions (GE-n) : src/cgarchi/docs/gothic_church_plan.md.
//
// Refus (std::invalid_argument) : cote non finie ou nulle, niveaux qui ne montent pas,
// colonnes dans le noyau, coupe trop pres de l'axe, corbeille qui ne s'evase pas.

#include <array>
#include <vector>

#include <cgarchi/romanesque_wall.h>   // Point2, Point3

namespace cgarchi
{
namespace gothic
{

using romanesque::Point2;
using romanesque::Point3;

struct Solid
{
	std::vector<Point3>                  points;
	std::vector<std::array<unsigned, 3>> triangles;
};

// Cotes du noyau, des colonnes et des colonnettes, quel que soit `segments`.
constexpr int kPierSides = 24, kColumnSides = 12, kShaftSides = 8;

// Pile cantonnee d'axe (x, y) : noyau et quatre colonnes engagees, dans les axes X et Y, sur une base
// octogonale ; corbeille reglee du cercle du fut au carre, tailloir carre a biseau. Aucune partie de la
// pile ne sort de [x - west, x + east] ; une colonne dont l'axe en sort n'est pas construite. Une coupe est plus
// en retrait de 5 mm au noyau et de 10 mm aux colonnes : deux pieces n'y ont pas de plan commun.
struct PierSettings
{
	double x = 0.0, y = 0.0;
	double core = 0.0, column = 0.0;   // rayons
	double half = 0.0;                 // demi-pile hors tout
	double west = 0.0, east = 0.0;     // coupes, distances a l'axe
	double ground = 0.0, socle = 0.0, slope = 0.0, plinth = 0.0;   // dessous ; dessus du socle, du glacis, de la plinthe
	double socleOffset = 0.0, plinthOffset = 0.0;                  // debords sur la demi-pile
	double base = 0.0, spread = 0.0;                    // dessus du pied des futs ; leur debord
	double bell = 0.0, abacus = 0.0, springing = 0.0;   // bas de la corbeille, bas et dessus du tailloir
	double abacusHalf = 0.0, chamfer = 0.0;             // demi-cote du tailloir ; biseau, a 45 degres
	int    columns = 4;                                 // 4 ; 1 ou -1 : une seule, vers +Y ou vers -Y ; 0 : aucune, et `column` ne sert pas
};

// Base, noyau, colonnes, tailloir, dans cet ordre.
std::vector<Solid> CompoundPier (const PierSettings &pier);

// Fut a kShaftSides cotes, un cote face a l'axe X : cercles circonscrits (rayon, z), de bas en haut.
Solid Shaft (double x, double y, const std::vector<Point2> &rings);

// Table : rectangle de x = `back` a `front`, large de `half` de part et d'autre de y = 0 ; niveaux
// (front, z), de bas en haut.
Solid Table (double back, double half, const std::vector<Point2> &levels);

} // namespace gothic
} // namespace cgarchi
