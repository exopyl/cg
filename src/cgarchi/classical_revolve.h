#pragma once

#include <array>
#include <memory>
#include <optional>
#include <vector>

class Mesh;

namespace cgarchi
{
namespace classical
{

// ============================================================================
//  Revolution d'une section fermee (r, z) autour de l'axe Z
// ============================================================================
//
// La section est un polygone simple ferme du demi-plan r >= 0, donne par ses
// sommets (r, z) dans un sens quelconque (le dernier se relie au premier).
// Le sommet (r, z) a l'angle theta devient le point (r cos theta, r sin theta,
// z) ; tout le calcul est en double, les positions sont stockees en float.
//
// Axe : un sommet a r = 0 est un sommet unique du maillage, pas un anneau. Une
// arete de la section dont une extremite est sur l'axe devient un eventail de
// triangles autour de ce sommet ; une arete dont les deux extremites sont sur
// l'axe n'engendre aucune face. Un sommet a 0 < r <= 1e-12 x la taille de la
// boite de la section est refuse : il s'ecrit r = 0. Au tour complet, les
// sommets sur l'axe forment exactement une chaine de deux sommets consecutifs
// (une arete portee par l'axe) ; sont refuses : un sommet seul sur l'axe (deux
// eventails autour d'un meme sommet pinceraient la surface), un sommet sur
// l'axe entre deux sommets sur l'axe (porte par aucune face), et plusieurs
// chaines disjointes (chaque arc entre deux chaines engendrerait sa propre
// coque, dont une cavite fermee). Dans un secteur, ces trois cas sont admis :
// les faces radiales portent les sommets de l'axe et relient les eventails.
//
// Predicats : trois points a, b, c sont tenus pour alignes quand
// |(b - a) x (c - a)| <= 8 eps (|b - a| |c - a| + m (|b - a| + |c - a|)), eps
// l'epsilon machine du double et m la plus grande de leurs coordonnees en
// valeur absolue : zone ou l'arrondi du calcul ou des coordonnees peut decider
// du signe. La simplicite refuse un cas douteux (repli presque colineaire,
// contact presque etabli). La triangulation des faces radiales tient un sommet
// douteux pour contenu dans le triangle teste, et coupe a chaque pas l'oreille
// dont le plus petit angle est le plus grand.
//
// Echantillonnage du tour complet (convention TH-3) : N = le plus petit
// multiple de lcm (8, columns) superieur ou egal a `segments`, angles
// theta_k = 2 pi k / N, k = 0 .. N - 1. Avec columns = n colonnes posees aux
// angles 2 pi j / n, chaque axe de colonne porte un sommet de chaque anneau.
//
// Secteur [theta0, theta1] (radians, 0 < theta1 - theta0 < 2 pi) : M =
// ceil (N (theta1 - theta0) / 2 pi) segments egaux (a 1e-9 segment pres, et
// M >= 1), N etant celui du tour complet ci-dessus : le pas angulaire du
// secteur ne depasse jamais celui du tour complet. Angles theta0 + (theta1 -
// theta0) k / M, k = 0 .. M, le dernier egal a theta1. Le secteur est ferme
// par deux faces radiales planes, la section triangulee (sans sommet ajoute)
// dans les demi-plans theta0 et theta1.
//
// Faces : la bande engendree par une arete entre deux anneaux est faite de
// trapezes isoceles plans coupes en deux triangles. Orientation : normales
// sortantes (volume signe positif) quel que soit le sens de parcours de la
// section, ramenee au sens direct du plan (r, z) avant la construction.
//
// Volume : chaque secteur d'angle alpha est l'image de la section par
// (r, z, t) -> (r ((1 - t) u_k + t u_k+1), z), de jacobien r sin alpha ; le
// volume du maillage vaut donc exactement K sin (alpha) / 2 pi x V_Pappus,
// K segments d'angle alpha (au tour complet : N sin (2 pi / N) / 2 pi), aux
// arrondis float des positions pres.

using SectionPoint = std::array<double, 2>;   // (r, z)

constexpr int kMinRevolveSegments = 8;
constexpr int kMaxRevolveSegments = 65536;

struct RevolveSector
{
	double theta0 = 0.0;   // radians
	double theta1 = 0.0;   // radians, 0 < theta1 - theta0 < 2 pi
};

struct RevolveOptions
{
	int segments = 48;                    // N demande pour le tour complet, >= 8
	int columns = 1;                      // n de la convention TH-3, >= 1
	std::optional<RevolveSector> sector;  // absent : tour complet
};

// N du tour complet (convention TH-3). Leve std::invalid_argument, prefixe
// « RevolveSection : », si `segments` < 8, si `columns` < 1, ou si N
// depasserait kMaxRevolveSegments.
int RevolveSegments (int segments, int columns);

// M d'un secteur de N segments au tour complet (regle ci-dessus). Leve
// std::invalid_argument, prefixe « RevolveSection : », si N < 8, si un angle
// n'est pas fini, si le secteur est vide ou negatif, ou s'il couvre un tour ou plus (le
// tour complet se demande sans secteur).
int RevolveSectorSegments (int fullTurnSegments, const RevolveSector &sector);

// Leve std::invalid_argument, prefixe « RevolveSection : », si la section a
// moins de 3 sommets, un sommet non fini, un sommet a r < 0 (motif distinct si
// la section croise l'axe, c'est-a-dire a aussi un sommet a r > 0), un sommet
// presque sur l'axe, une arete de longueur nulle, une aire nulle (a 1e-12 du
// carre de sa boite pres), si elle n'est pas simple, meme a la precision du
// calcul pres (deux aretes non voisines qui se touchent, ou deux aretes
// voisines qui se replient l'une sur l'autre), si ses contacts avec l'axe sont
// refuses au tour complet (voir Axe), ou si les options sont hors domaine
// (RevolveSegments, RevolveSectorSegments). Leve std::logic_error si la triangulation d'une face
// radiale echoue.
// `edges`, s'il est donne, recoit pour chaque face, dans l'ordre du maillage, le
// rang i de l'arete qui l'engendre, de section[i] a section[i + 1] (la derniere
// revient a section[0]), ou section.size () pour une face radiale de secteur.
std::unique_ptr<Mesh> RevolveSection (const std::vector<SectionPoint> &section, const RevolveOptions &options,
                                      std::vector<unsigned> *edges = nullptr);

} // namespace classical
} // namespace cgarchi
