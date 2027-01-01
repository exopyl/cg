#pragma once

// ============================================================================
//  Remplage et vitrage d'une fenetre gothique
// ============================================================================
//
// Fenetre a arc equilateral : rayon des arcs = largeur de la baie. Longueurs en metres. Registre des
// conventions (GE-17, GE-51 et suivantes) : src/cgarchi/docs/gothic_church_plan.md.
//
// Epure sur les axes des membres, l'axe du plus grand arc etant le bord de la baie. Pour une portee L :
// deux lancettes equilaterales de portee L / 2, de meme naissance que l'arc qui les couvre, et un oeil rond de
// rayon L / 4, a L sqrt(5) / 4 au-dessus de la naissance, tangent aux deux lancettes et a cet arc. A quatre
// lancettes, le meme trace se repete dans chaque lancette de portee L / 2. Chaque membre porte sa demi-section de part
// et d'autre de son axe : les arcs gardent leur centre, leur rayon change. Le petit oeil fait exception : son rayon se
// compte depuis la demi-section du premier ordre, plus large, et il tient tout entier, cordes comprises, dans le jour de
// la grande lancette. Ecoincons pleins.
//
// Refus (std::invalid_argument) : cote non finie ou hors de son domaine, nombre de lancettes autre que 2 et 4,
// baie trop etroite pour ses membres, refus de gothic_arc.h et de gothic_plate.h.

#include <vector>

#include <cgarchi/gothic_plate.h>

namespace cgarchi
{
namespace gothic
{

// Baie d'axe `axis`, d'appui `sill`, de naissance `springing`.
struct Window
{
	double axis = 0.0, sill = 0.0, springing = 0.0, width = 0.0;
};

// Section rectangulaire d'un membre : largeur vue de face, profondeur dans le mur.
struct MemberSection
{
	double width = 0.0, depth = 0.0;
};

struct TracerySections
{
	MemberSection main, secondary;   // `secondary` : meneaux, lancettes et oeils du second ordre, a quatre lancettes
	double        grip = 0.0;        // prise dans le mur, hors de la baie
};

// Une dalle par ordre : la premiere, de w = 0 a main.depth ; a quatre lancettes, une par grande lancette, au
// milieu de cette profondeur et prise dans ses bords. Les meneaux n'ont pas de seuil : ils posent sur l'appui.
// `segments` : segments d'un tour complet ; les lancettes et leur oeil en gardent les trois quarts des 1,75 m de portee,
// la moitie en dessous, deux par demi-arc au moins ; le bord pris dans le mur a les segments de la baie.
std::vector<PiercedPlate> Tracery (const Window &window, const TracerySections &sections, int lights, int segments);

struct GlazingParts
{
	double thickness = 0.0, grip = 0.0;            // panneau, de w = 0 a `thickness`
	double barHeight = 0.0, barDepth = 0.0, barGrip = 0.0;
	double barPitch = 0.0;                         // le plus grand ecart de deux barres, de l'appui a la naissance
	bool   barsInside = true;                      // barres du cote de w croissant ; sinon de l'autre
};

// Le panneau, d'un seul tenant sur toute la baie, puis les barres horizontales, de bas en haut : une a la naissance,
// et au meme pas au-dessus, tant qu'il reste `barPitch` / 2 sous le sommet. Elles mordent dans le verre.
std::vector<PiercedPlate> Glazing (const Window &window, const GlazingParts &parts, int segments);

// Polygone regulier de `sides` sommets, un en haut, inscrit dans le cercle de rayon `radius`.
std::vector<Point2> CircleOutline (const Point2 &centre, double radius, int sides);

// Rose a roue de douze divisions, d'apres celle de Braisne (Dehio, pl. 418) : un jour central a douze lobes, douze rayons
// decales de quinze degres sur la verticale, douze grands jours entre eux, un sur chaque axe, et douze petits jours contre le mur, au bout des
// rayons, sous des arcs qui se touchent. `radius` : rayon de la baie ; `grip` : prise dans le mur. Une dalle, de w = 0 a `depth`.
PiercedPlate RoseTracery (const Point2 &centre, double radius, double grip, double depth, int segments);

} // namespace gothic
} // namespace cgarchi
