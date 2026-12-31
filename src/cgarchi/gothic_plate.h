#pragma once

// ============================================================================
//  Dalle percee
// ============================================================================
//
// Un contour et des trous quelconques dans le plan (u, z), extrudes selon la
// profondeur w : mur, rouleau d'arcade, arc-boutant, culee, facade. Longueurs en
// metres, calcul en double, un arrondi float par coordonnee.
//
// Les deux faces peuvent avoir des contours differents, de memes nombres de sommets :
// le sommet i de l'un est relie au sommet i de l'autre (coupe d'onglet, lit en pente).
//
// Un renfoncement borgne s'ouvre dans la face w = depth1 et s'arrete a un fond parallele. Ses contacts ne sont juges
// que sur cette face : devant un trou dont les deux contours different, l'ecart est a la charge de l'appelant.
//
// Le maillage est ferme et oriente vers l'exterieur, sans operation booleenne 3D :
// deux faces triangulees sur leurs seuls sommets, et une bande par contour.
//
// Refus (std::invalid_argument) : cote non finie, contour non simple, trou hors du
// contour, trous ou renfoncements qui se touchent, sur l'une ou l'autre face (moins de
// romanesque::kMinGap), renfoncement qui traverse la dalle. std::runtime_error si une face ne se triangule pas.

#include <functional>
#include <memory>
#include <vector>

#include <cgarchi/gothic_arc.h>
#include <cgarchi/romanesque_uv.h>
#include <cgarchi/romanesque_wall.h>

class Mesh;

namespace cgarchi
{
namespace gothic
{

struct PiercedPlate
{
	std::vector<Point2>              outer;        // face w = depth0, sens quelconque
	std::vector<Point2>              inner;        // face w = depth1, meme sens, sommets en regard ; vide : `outer`
	std::vector<std::vector<Point2>> holes;
	std::vector<std::vector<Point2>> innerHoles;   // vide : `holes`
	double                           depth0 = 0.0, depth1 = 0.0;
	std::vector<std::vector<Point2>> recesses;     // dans la face w = depth1
	double                           recessDepth = 0.0;   // compte de cette face
};

// (u, z, w) -> point du repere de l'edifice ; isometrie, directe ou non.
using PlatePlace = std::function<Point3 (double, double, double)>;

// Roles, un par face : Outer (w = depth0), Inner (w = depth1, et fond d'un renfoncement), Bay (bord d'un trou ou d'un renfoncement),
// Edge (bord du contour). UV : plan de chaque face ; le long d'un bord courbe, l'image se deroule de son
// point le plus bas vers le plus haut, sans rupture entre deux facettes.
std::unique_ptr<Mesh> PiercedPlateMesh (const PiercedPlate &plate, const PlatePlace &place, std::vector<romanesque::WallFace> *roles,
                                        romanesque::UvMap *uv);

// Vrai si `triangles`, directs, couvrent une fois la face d'aire `area` : un triangle retourne garde la somme
// des aires signees, donc chacun est juge.
bool CoversOnce (const std::vector<Point2> &points, const std::vector<std::array<unsigned, 3>> &triangles, double area);

// Remplace le premier cote du contour, horizontal, par le meme cote entaille d'autant d'arcs brises
// que d'`axes`, croissants dans le sens du cote : demi-ouverture `half`, rayon `radius`, naissances `springings`.
std::vector<Point2> NotchedOutline (const std::vector<Point2> &outline, const std::vector<Point2> &axesAndSpringings, double half, double radius, int n);

} // namespace gothic
} // namespace cgarchi
