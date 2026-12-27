#pragma once

#include <memory>
#include <vector>

#include <cgarchi/classical_revolve.h>

class Mesh;

namespace cgarchi
{
namespace classical
{

// ============================================================================
//  Tholos : section de l'entablement en anneau
// ============================================================================
//
// Conventions : classical_orders_implementation.md, par. 10.25 (TO-2, TO-5) ;
// registre TH-14 de src/cgarchi/docs/tholos_grammar_implementation.md.
//
// Entablement ionique de Vitruve (BuildEntablatureProfile : architrave, frise,
// corniche), multiplie par 13/17 en hauteur et en saillie (TO-2). Un membre de
// rayon rho (parties, depuis l'axe de la colonne) est a la saillie
// rho - rho_ref du nu superieur du fut de Vitruve, rho_ref = distance a l'axe
// de l'architrave (1386/13 parties) ; cette saillie, x s, est reportee depuis
// le rayon du haut du fut de la colonne construite :
//
//   s = d x 13/17 / parties_par_D   (m par partie)
//   e(y) = shaftTopRadius + s (rho(y) - rho_ref)   (demi-largeur, m)
//   z(y) = foot + s y
//
// Coupe symetrique (TO-5, monoptere) : face exterieure a axisRadius + e(y),
// face interieure a axisRadius - e(y), le plan des axes des colonnes etant le
// plan de symetrie. Dans le plan de l'axe de chaque colonne, la sous-face de
// l'architrave (y = 0) couvre le haut du fut, de nu a nu quand rho(0) =
// rho_ref. Une fois tournee en N segments, sa face exterieure est polygonale :
// entre deux sommets, le haut du fut la depasse d'au plus
// shaftTopRadius h^2 / 8, h = 2 pi / N.
//
// Dos plan (TO-5, periptere) : face exterieure comme la coupe symetrique ;
// face interieure verticale, du pied au dessus, au rayon axisRadius - e(y0)
// du nu interieur de la sous-face (y0 : premier sommet du profil).
//
// Frise sculptee (TH-27) : la hauteur du bloc frise [f0, f1] du profil est
// multipliee par friezeFactor, saillies inchangees ; un sommet de cote y du
// profil passe a f0 + friezeFactor (y - f0) dans la frise et a
// y + (friezeFactor - 1)(f1 - f0) au-dessus. friezeFactor = 1 : cotes du
// profil inchangees, au bit pres.

constexpr double kTholosEntablatureScale = 13.0 / 17.0;

enum class TholosEntablatureFace
{
	Symmetric,   // coupe symetrique (monoptere, TO-5)
	FlatBack     // dos plan sous le plafond (periptere, TO-5)
};

struct TholosEntablatureSettings
{
	double diameter = 1.0;         // d, diametre du bas du fut (m)
	double axisRadius = 0.0;       // rayon des axes des colonnes (m)
	double shaftTopRadius = 0.0;   // rayon du haut du fut construit (m)
	double foot = 0.0;             // z de la sous-face de l'architrave (m)
	TholosEntablatureFace face = TholosEntablatureFace::Symmetric;
	double friezeFactor = 1.0;     // facteur de hauteur du bloc frise (TH-27)
};

// Section (r, z) de l'entablement, sens direct : face exterieure de bas en
// haut, face interieure de haut en bas ; deux sommets consecutifs egaux sont
// fusionnes. A tourner par RevolveSection.
//
// Leve std::invalid_argument, prefixe « TholosEntablatureSection : », si une
// valeur n'est pas finie ou si diameter, axisRadius, shaftTopRadius ou
// friezeFactor <= 0 ;
// si un anneau du profil n'est ni un cercle ni un carre ; si une
// demi-largeur e(y) est <= 0 ; si la face interieure atteint l'axe
// (axisRadius - e <= 0, pour tout y en coupe symetrique, pour y0 en dos
// plan). Propage les refus de BuildEntablatureProfile. Leve std::logic_error
// si friezeFactor != 1 et que le profil n'a pas de bloc frise.
std::vector<SectionPoint> TholosEntablatureSection (const TholosEntablatureSettings &settings);

// ============================================================================
//  Tholos : mur cylindrique a baie (B4)
// ============================================================================
//
// Conventions : TO-7, TO-11 de classical_orders_implementation.md, par.
// 10.25 ; registre TH-21 de tholos_grammar_implementation.md.
//
// Mur de revolution de rayons innerRadius et outerRadius, de z = foot a
// z = top, ouvert d'une baie rectangulaire a jambages paralleles et
// verticaux : axe de la baie dans la direction bayAngle (radians depuis +X,
// sens direct), jambages dans les plans a +- bayWidth / 2 de cet axe, seuil a
// foot, linteau a foot + bayHeight. Pas de chambranle.
//
// Echantillonnage : grille du tour complet, angles 2 pi k / N
// (N = fullTurnSegments, deja arrondi par l'appelant, convention TH-3), sur
// chacun des deux cercles ; un angle de la grille a moins d'un demi-pas d'un
// bord de la baie sur ce cercle est retire, et les deux bords y sont ajoutes,
// sommets calcules dans le repere de la baie (x' = +- bayWidth / 2 exactement
// en double). Faces : bandes de chaque cylindre coupees a la cote du
// linteau ; dessus, dessous hors de la baie et sous-face du linteau
// triangules en fermeture eclair entre les deux cercles, par angle
// croissant ; deux rectangles de jambage. Solide ferme de genre 1, normales
// sortantes, positions en double stockees en float.
struct TholosWallSettings
{
	double innerRadius = 0.0;   // m
	double outerRadius = 0.0;   // m
	double foot = 0.0;          // z du pied et du seuil de la baie (m)
	double top = 0.0;           // z du dessus (m)
	double bayWidth = 0.0;      // m
	double bayHeight = 0.0;     // du seuil au linteau (m)
	double bayAngle = 0.0;      // direction de l'axe de la baie (radians)
	int    fullTurnSegments = 0;   // N de la grille, kMinRevolveSegments .. kMaxRevolveSegments
};

// Role d'une face du mur. Edge : dessus, dessous, sous-face du linteau, jambages.
enum class TholosWallFace : unsigned char { Inner, Outer, Edge };

// `faces`, s'il est donne, recoit le role de chaque face, dans l'ordre du maillage.
// Leve std::invalid_argument, prefixe « TholosWallMesh : », si une valeur
// n'est pas finie ; si innerRadius <= 0 ou outerRadius <= innerRadius ; si
// top <= foot ; si bayWidth <= 0 ou bayWidth >= 2 innerRadius (jambages hors
// du cercle interieur) ; si bayHeight <= 0 ou bayHeight >= top - foot ; si
// fullTurnSegments est hors de [kMinRevolveSegments, kMaxRevolveSegments].
std::unique_ptr<Mesh> TholosWallMesh (const TholosWallSettings &settings, std::vector<TholosWallFace> *faces = nullptr);

// Plus petite distance de l'axe au polygone des stations du cercle interieur
// de TholosWallMesh (memes reglages) : r cos(e / 2), e le plus grand ecart
// angulaire entre deux stations voisines, jusqu'a 1,5 pas pres des bords de la
// baie. Memes refus que TholosWallMesh.
double TholosWallInnerApothem (const TholosWallSettings &settings);

} // namespace classical
} // namespace cgarchi
