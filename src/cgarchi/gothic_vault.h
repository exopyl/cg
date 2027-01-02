#pragma once

// ============================================================================
//  Voute d'ogives : une travee polygonale
// ============================================================================
//
// Longueurs en metres, Z vertical, calcul en double. Une travee est un polygone de n coins, dans
// le sens direct vu d'en haut : une branche d'ogive va de chaque coin a la clef, un arc de rive
// ferme chaque cote. Quatre coins : nef et bas-cotes ; six : abside, ou travee double d'une nef,
// dont deux coins sont plats : l'ogive y part du milieu d'un mur, ses deux voisins sont des cotes
// de mur, et leurs rives sont sur une meme droite. Les longueurs des arcs sont celles de leur extrados.
//
// Pieces, chacune fermee et orientee vers l'exterieur, qui entrent les unes dans les autres :
//   nervures   doubleaux et formerets (deux demi-arcs), branches d'ogive (un seul), section rectangulaire,
//              dont le dos depasse l'extrados et deborde un peu les flancs ;
//   voutains   un par cote, deux demi-panneaux joints sur la ligne de clef. Un voutain est porte par les flancs
//              des nervures, a la hauteur de leur extrados, et entre dans leur epaisseur : le dos d'une nervure
//              est donc dans les voutains, sans jour. Un rang joint les points de meme rang des deux nervures, qui ne
//              sont pas a la meme hauteur ; il est bombe dans un plan vertical ;
//   sommiers   un par coin, a lits horizontaux, jusqu'au lit superieur du tas de charge ; les
//              voutains partent plus bas que ce lit ; contre un mur, leur flanc part du formeret ;
//   clef       cylindre, seule piece qui traverse le voutain.
// Les voutains d'un coin partent au plus bas ou le flanc de l'ogive est degage de ceux de ses voisines ;
// le sommier monte au-dessus de ce depart.
//
// Un arc de mur (formeret) est trace dans le plan de rive, `embedment` derriere le nu interieur.
// Registre des conventions (GE-n) : src/cgarchi/docs/gothic_church_plan.md.
//
// Refus (std::invalid_argument) : cote non finie ou nulle, arc impossible (gothic_arc.h),
// polygone non convexe ou indirect, coin plat ailleurs qu'au milieu d'un mur, clef hors du polygone, comptes de rangs ou de pas trop petits ou trop
// grands, arc de plus de 100 m, arc trop petit pour sa nervure ou pour son sommier, nervure plus haute que
// le rayon de son arc, tailloir trop etroit, clef plus etroite que les ogives, voutain ou nervure trop mince
// pour entrer l'un dans l'autre,
// nervures d'un coin confondues jusqu'a leur sommet, bombement de plus d'un demi-cercle, rang plus long
// que le cercle des rangs.

#include <cstddef>
#include <vector>

#include <cgarchi/gothic_arc.h>
#include <cgarchi/gothic_support.h>   // Solid
#include <cgarchi/romanesque_uv.h>

namespace cgarchi
{
namespace gothic
{

enum class VaultSideKind
{
	Wall,        // formeret, contre un mur
	Transverse,  // doubleau
	Neighbour    // doubleau construit par la travee voisine
};

// Cote de la travee : arc de rive entre ses deux pieds, dans le plan vertical qui les joint.
struct VaultSide
{
	Point2        from {}, to {};
	double        rise = 0.0, raise = 0.0;
	VaultSideKind kind = VaultSideKind::Wall;
};

struct RibSize
{
	double width = 0.0, depth = 0.0;
};

struct VaultBay
{
	std::vector<Point2>        feet;    // des ogives, un par coin
	Point2                     key {};
	std::vector<VaultSide>     sides;   // du coin i au coin i + 1
	double                     springing = 0.0;
	double                     rise = 0.0, raise = 0.0;   // des ogives
	RibSize                    diagonal, transverse, wall;
	double                     doming = 0.0;      // fleche de la plus longue ligne de clef ; 0 : rangs droits
	double                     thickness = 0.0;   // des voutains, vers le haut
	double                     keyRadius = 0.0;
	double                     embedment = 0.0;   // des rives, derriere le nu des murs
	double                     seat = 0.0;        // demi-largeur du tailloir, ou les pieds des nervures sont ramenes ; 0 : libre
	std::vector<double>        seats;             // la meme, un par coin, sous les nervures et sous le sommier ; vide : `seat`, sous les nervures seules
	double                     ridgeAside = 0.0;  // du dernier rang a la ligne de clef, en travers ; 0 : 0,2 m le long de l'ogive seulement
	int                        courses = 0;       // un demi-arc a courses + 1 parties, dont deux dans le sommier
	int                        steps = 0;         // pas d'un rang, de la rive a la diagonale
};

enum class VaultRole { Rib, Web, Springer, Key };

struct VaultPiece
{
	VaultRole        role = VaultRole::Rib;
	Solid            solid;
	std::size_t      intrados = 0;    // voutain : ses premiers triangles, vus d'en bas ; autant les suivent, ceux du dos
	romanesque::UvMap uv;             // voutain : U le long du rang, V en travers
};

constexpr std::size_t kRibSection = 4;   // points d'une section de nervure

// Doubleaux et formerets dans l'ordre des cotes, ogives dans celui des coins, voutains, sommiers, clef.
std::vector<VaultPiece> BuildVault (const VaultBay &bay);

} // namespace gothic
} // namespace cgarchi
