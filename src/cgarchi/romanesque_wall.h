#pragma once

// ============================================================================
//  Mur perce de baies en plein cintre ou en arc brise, droit ou courbe, en un volume ferme
// ============================================================================
//
// Repere du mur : u le long du mur, z vers le haut, w la profondeur, comptee de
// la face exterieure (w = 0) vers la face interieure (w = epaisseur). Longueurs
// en metres, calcul en double, un arrondi float par coordonnee.
//
// Une baie est une suite de contours de memes centres (meme axe, meme naissance),
// un par etage (profondeur, demi-largeur, appui), du parement exterieur au
// parement interieur. Arc brise : deux branches, chacune de centre a `centerOffset`
// de l'axe, du cote de l'autre ; les contours d'une baie sont paralleles, et non
// homothetiques, et la fleche croit plus vite que la demi-largeur. Tous les contours d'une baie ont le meme
// nombre de sommets, la clef au meme rang : deux contours successifs sont relies
// par une bande. Deux
// etages de meme profondeur et de demi-largeurs differentes donnent la face
// plane d'un ressaut.
//
// Un champ est un panneau du parement exterieur en retrait, de contour quelconque ; une baie placee dedans part de son fond.
//
// Un oculus est un cylindre droit d'un parement a l'autre, de matiere de baie.
//
// Le maillage est ferme et oriente vers l'exterieur, sans operation booleenne
// 3D : parements triangules autour des baies, bandes des baies et des bords.
// Registre des conventions : src/cgarchi/docs/
// romanesque_church_implementation.md.
//
// Refus (std::invalid_argument) : cote non finie, contour non simple, baie hors
// de son mur, baies qui se touchent (moins de kMinGap entre deux bords, sur
// l'un ou l'autre parement), ou a cheval sur un champ ou un anneau, ligne de partage mal posee. std::runtime_error si un parement ne se triangule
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

struct UvMap;   // romanesque_uv.h

using Point2 = std::array<double, 2>;   // (u, z)
using Point3 = std::array<double, 3>;

constexpr double kMinGap = 1e-4;   // m

// Role d'une face, donne par la bande ou le parement qui l'a construite.
enum class WallFace : unsigned char
{
	Outer,         // parement exterieur
	OuterInset,    // parement exterieur, entre le portail et `outerInset`, ou dans un des `outerRings`
	Inner,         // parement interieur
	InnerBeyond,   // parement interieur, au-dela de `innerBeyond`
	Bay,           // tableau, ebrasement, passage, ressaut et sa face annulaire
	Edge           // tranche : bords du contour, pied, lits, abouts
};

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
	int    archSegments = 24; // segments du cintre, >= 2 ; pair si l'arc est brise
	std::vector<BayStage> stages;   // au moins 2 ; premier a w = 0, dernier a w = epaisseur
	double centerOffset = 0.0;      // m, >= 0 : du centre d'une branche a l'axe ; 0 : plein cintre
};

// Fleche d'un cintre de demi-largeur `halfWidth` ; `halfWidth` exactement si `centerOffset` = 0.
double ArchRise (double halfWidth, double centerOffset);

// Sommet `j` d'un cintre a `segments` facettes, compte de l'axe et de la naissance, de
// (halfWidth, 0) a (-halfWidth, 0) ; les sommets j et segments - j sont l'image exacte l'un de
// l'autre. Arc brise, `segments` pair : pas angulaires egaux sur chaque branche, clef au rang
// segments / 2, d'abscisse nulle.
Point2 ArchPoint (double halfWidth, double centerOffset, int j, int segments);

// Fenetre : tableau droit sur `reveal` x epaisseur, puis ebrasement d'un cintre
// de demi-largeur `halfWidth` a `halfWidth` x `splay` ; l'appui s'abaisse de
// l'elargissement. `height`, ici et ci-dessous : du seuil a la clef, arc brise ou non.
ArchedBay SplayedWindow (double axis, double sill, double halfWidth, double height, double splay, double reveal,
                         double thickness, int archSegments, double centerOffset = 0.0);

// Baie droite de l'exterieur a l'interieur.
ArchedBay StraightBay (double axis, double sill, double halfWidth, double height, double thickness, int archSegments,
                       double centerOffset = 0.0);

// Portail a `orders` ressauts : chacun retrecit la demi-largeur et s'enfonce de
// `step` ; `halfWidth` et `height` sont ceux du passage.
ArchedBay RecessedPortal (double axis, double foot, double halfWidth, double height, int orders, double step,
                          double thickness, int archSegments, double centerOffset = 0.0);

// Jour rond, de contour polygonal regulier a `segments` sommets, le rang 0 dans le plan de
// l'axe, du cote des u croissants.
struct Oculus
{
	double axis = 0.0;        // u
	double level = 0.0;       // z du centre
	double radius = 0.0;
	int    segments = 96;     // multiple de 4, >= 8
};

// Panneau en retrait du parement exterieur, comme celui d'une bande lombarde.
struct RecessedField
{
	std::vector<Point2> outline;   // (u, z), simple, de sens quelconque
	double              depth = 0.0;   // m, entre 0 et l'epaisseur, exclus
};

// Mur droit. Les contours sont dans le plan (u, z), sens direct, de meme nombre
// de sommets ; leur arete 0 -> 1 est le pied, horizontal. Deux contours
// differents donnent un mur a dessus incline.
struct StraightWall
{
	std::vector<Point2>      outer;       // parement exterieur, w = 0
	std::vector<Point2>      inner;       // parement interieur, w = thickness
	double                   thickness = 0.0;
	std::vector<ArchedBay>   bays;
	std::vector<Oculus>      oculi;
	std::optional<ArchedBay> door;        // baie qui touche le pied : entaille du contour
	std::vector<ArchedBay>   footBays;    // de meme, sans `door` : arcades posees sur des colonnes ; ordre quelconque

	// Lignes qui partagent un parement en deux roles : lignes brisees simples,
	// chacune de deux extremites sur deux aretes differentes du contour (portail
	// compris), hors des sommets, dont le reste est dans le
	// contour sans en toucher un bord ni une baie ; toute autre est refusee. Vides : pas de partage.
	// La partie qui ne contient pas le sommet 0 du contour est OuterInset ou
	// InnerBeyond. Le partage ajoute les sommets de la ligne, dans le plan du
	// parement : le volume ne change pas.
	std::vector<Point2> outerInset;
	std::vector<Point2> innerBeyond;

	// Lignes fermees du parement exterieur, hors des champs : chacune entoure des baies, et ce qu'elle entoure est OuterInset.
	std::vector<std::vector<Point2>> outerRings;

	// Panneaux en retrait : fond Outer, tranches Edge. Une baie de `bays` dont la naissance, dans son axe, est dans un champ y est
	// tout entiere ; son premier etage passe de w = 0 au fond du champ.
	std::vector<RecessedField> fields;
};

// Contour d'un champ de bande lombarde : rectangle d'axe `axis`, de `foot` a la clef, a `foot + height`, de `arches` petits arcs en
// plein cintre de `archSegments` segments, separes par des retombees du cinquieme de leur largeur.
std::vector<Point2> LombardField (double axis, double foot, double width, double height, int arches, int archSegments);

// Ligne de pied a pied autour d'une baie, a la distance `distance` de son contour
// exterieur : jambages, et cintre de memes centres a `archSegments` segments.
std::vector<Point2> OffsetArch (ArchedBay bay, double distance, int archSegments);

// `place` envoie (u, z, w) dans le repere de l'edifice ; isometrie, directe ou
// non : l'orientation du maillage est retablie par le signe du volume. `faces`,
// s'il est donne, recoit le role de chaque face, dans l'ordre du maillage ; `uv`, la
// surface ou elle se developpe, `place` gardant alors la verticale z.
std::unique_ptr<Mesh> StraightWallMesh (const StraightWall &wall, const std::function<Point3 (double, double, double)> &place,
                                        std::vector<WallFace> *faces = nullptr, UvMap *uv = nullptr);

// Mur en demi-cylindre d'axe vertical (centerX, centerY), cote x >= centerX, angles de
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
	double centerY = 0.0;
};

// `faces` et `uv` : comme StraightWallMesh ; Outer, Inner, Bay et Edge seulement.
std::unique_ptr<Mesh> ApseWallMesh (const ApseWall &wall, std::vector<WallFace> *faces = nullptr, UvMap *uv = nullptr);

} // namespace romanesque
} // namespace cgarchi
