#pragma once

// ============================================================================
//  Mur perce de baies en plein cintre, droit ou courbe, en un volume ferme
// ============================================================================
//
// Repere du mur : u le long du mur, z vers le haut, w la profondeur, comptee de
// la face exterieure (w = 0) vers la face interieure (w = epaisseur). Longueurs
// en metres, calcul en double, un arrondi float par coordonnee.
//
// Une baie est une suite de contours en plein cintre concentriques (meme axe,
// meme naissance), un par etage (profondeur, demi-largeur, appui), du parement
// exterieur au parement interieur. Tous les contours d'une baie ont le meme
// nombre de sommets : deux contours successifs sont relies par une bande. Deux
// etages de meme profondeur et de demi-largeurs differentes donnent la face
// plane d'un ressaut.
//
// Le maillage est ferme et oriente vers l'exterieur, sans operation booleenne
// 3D : parements triangules autour des baies, bandes des baies et des bords.
// Registre des conventions : src/cgarchi/docs/
// romanesque_church_implementation.md.
//
// Refus (std::invalid_argument) : cote non finie, contour non simple, baie hors
// de son mur, baies qui se touchent (moins de kMinGap entre deux bords, sur
// l'un ou l'autre parement). std::runtime_error si un parement ne se triangule
// pas exactement sur ses sommets.

#include <array>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

class Mesh;

namespace cgarchi
{
namespace romanesque
{

using Point2 = std::array<double, 2>;   // (u, z)
using Point3 = std::array<double, 3>;

constexpr double kMinGap = 1e-4;   // m

struct BayStage
{
	double depth = 0.0;       // w, croissante au sens large d'un etage au suivant
	double halfWidth = 0.0;
	double sill = 0.0;        // z de l'appui, sous la naissance
};

struct ArchedBay
{
	double axis = 0.0;        // u ; angle en radians dans un mur courbe
	double springing = 0.0;   // z de la naissance du cintre
	int    archSegments = 24; // segments du demi-cercle, >= 2
	std::vector<BayStage> stages;   // au moins 2 ; premier a w = 0, dernier a w = epaisseur
};

// Fenetre : tableau droit sur `reveal` x epaisseur, puis ebrasement d'un cintre
// de demi-largeur `halfWidth` a `halfWidth` x `splay` ; l'appui s'abaisse de
// l'elargissement.
ArchedBay SplayedWindow (double axis, double sill, double halfWidth, double height, double splay, double reveal,
                         double thickness, int archSegments);

// Baie droite de l'exterieur a l'interieur.
ArchedBay StraightBay (double axis, double sill, double halfWidth, double height, double thickness, int archSegments);

// Portail a `orders` ressauts : chacun retrecit la demi-largeur et s'enfonce de
// `step` ; `halfWidth` et `height` sont ceux du passage.
ArchedBay RecessedPortal (double axis, double foot, double halfWidth, double height, int orders, double step,
                          double thickness, int archSegments);

// Mur droit. Les contours sont dans le plan (u, z), sens direct, de meme nombre
// de sommets ; leur arete 0 -> 1 est le pied, horizontal. Deux contours
// differents donnent un mur a dessus incline.
struct StraightWall
{
	std::vector<Point2>      outer;       // parement exterieur, w = 0
	std::vector<Point2>      inner;       // parement interieur, w = thickness
	double                   thickness = 0.0;
	std::vector<ArchedBay>   bays;
	std::optional<ArchedBay> door;        // baie qui touche le pied : entaille du contour
};

// `place` envoie (u, z, w) dans le repere de l'edifice ; isometrie, directe ou
// non : l'orientation du maillage est retablie par le signe du volume.
std::unique_ptr<Mesh> StraightWallMesh (const StraightWall &wall, const std::function<Point3 (double, double, double)> &place);

// Mur en demi-cylindre d'axe vertical (centerX, 0), cote x >= centerX, angles de
// -pi / 2 a pi / 2. `segments` : segments du tour complet, multiple de 8. Les
// jambages d'une baie sont paralleles a son axe : le point (u, z) du contour est
// a l'angle axe + asin (u / rayon) sur chaque parement.
struct ApseWall
{
	double innerRadius = 0.0;
	double outerRadius = 0.0;
	double foot = 0.0;
	double top = 0.0;
	double centerX = 0.0;
	int    segments = 96;
	std::vector<ArchedBay> bays;
};

std::unique_ptr<Mesh> ApseWallMesh (const ApseWall &wall);

} // namespace romanesque
} // namespace cgarchi
