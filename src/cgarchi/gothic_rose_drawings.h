#pragma once

#include <string>
#include <string_view>
#include <vector>

#include <cgarchi/gothic_rose_roughness.h>
#include <cgarchi/shape_grammar_rose.h>   // RoseDerivationContext

namespace cgarchi::shape_grammar
{

// ---------------------------------------------------------------------------
// Les trois dessins d'une rose (SH, M16) : pierre, verre, lignes
// ---------------------------------------------------------------------------
//
// Lus dans le RoseDerivationContext d'une derivation, dans le repere canonique
// (diametre 200, centre a l'origine), sans mise a l'echelle (RC-3, RC-10) :
//   - pierre : context.stone, accrochee a la grille de 1/128 ;
//   - verre  : context.glass, cadre - pierre sur la meme grille ;
//   - lignes : les contours de la pierre (enveloppe et trous), au trait.
// Chaque fonction leve std::invalid_argument si la pierre n'a pas ete calculee
// (context.stoneDone faux).

// Fenetre du disque canonique, [-100, 100] x [-100, 100] : 1024 x 1024 pixels
// pour l'instrument de rugosite.
roughness::Window RoseDiskWindow ();

// Aires signees sommees des anneaux (Clipper2), unites canoniques au carre ;
// `frame` est le cadre tel que tessele, accroche sur la grille de la pierre
// (Union, kGothicClipperPrecision) ; gap = |stone + glass - frame|.
struct RoseLayerAreas
{
	double stone = 0.0;
	double glass = 0.0;
	double frame = 0.0;
	double gap   = 0.0;
};
RoseLayerAreas MeasureRoseAreas (const RoseDerivationContext &context);

// Document SVG 1.1 des trois calques : en-tete XML, viewBox
// "-100.1 -100.1 200.2 200.2" (disque canonique, Y du plan ecrit -Y, marge d'une
// demi-epaisseur du trait des lignes, 0,1), width et height a la meme echelle en
// millimetres si context.scale est connu. Un groupe par calque, dans l'ordre
// verre, pierre, lignes (id "verre", "pierre", "lignes"), chacun d'un seul
// <path> dont chaque anneau est un sous-chemin "M ... Z" ; pierre et verre
// remplis en fill-rule="evenodd", lignes au trait de 0,2 sans remplissage.
// Nombres ecrits par std::to_chars (forme la plus courte qui se relit a
// l'identique, independante de la locale) : les sommets accroches se relisent
// au bit pres.
std::string RoseLayersToSvg (const RoseDerivationContext &context);

// Meme document, de <title> `title` (texte UTF-8, echappe pour XML : & < > ").
std::string RoseLayersToSvg (const RoseDerivationContext &context, std::string_view title);

// <title> de RoseLayersToSvg (context).
std::string_view RoseSvgDefaultTitle ();

// Rugosite des trois dessins sur l'image de 1024 x 1024 du disque canonique :
// pierre et verre pleins, lignes au trait (gothic_rose_roughness.h).
struct RoseRoughness
{
	roughness::Roughness stone;
	roughness::Roughness glass;
	roughness::Roughness lines;
};
RoseRoughness MeasureRoseRoughness (const RoseDerivationContext &context);

// ---------------------------------------------------------------------------
// Cadrage de SH (convention C11 du registre, critere R4-i)
// ---------------------------------------------------------------------------
//
// SH dessinent le pourtour maconne : sur leur dessin de Paris (fig. 6), le vide
// est a kShVoidToDrawnRadius du rayon dessine. Leurs dessins sont mesures sur
// la boite serree de leurs pixels sombres (chaine de
// gothic_rose_roughness_image.h). L'emulation applique la meme regle aux
// calques de la rose, dans le repere canonique :
//   - pierre : disque de rayon R_m = 100 / kShVoidToDrawnRadius moins le
//     verre (pierre, plus un anneau maconne de 100 a R_m) ; fenetre carree
//     [-R_m, R_m]^2, la boite serree du disque ;
//   - verre : context.glass, sur la boite serree de ses sommets (le pourtour
//     maconne est blanc dans le dessin des parties vitrees).
// Puis kImageWidth pixels de large, pixel noir si son centre est dans le dessin
// (RC-11). Les lignes ne sont pas emulees : le dessin au trait de SH est trop
// pale pour l'instrument (plan R4, par. 1.4).
constexpr double kShVoidToDrawnRadius = 0.884;

struct RoseShFramedRoughness
{
	roughness::Roughness stone;
	roughness::Roughness glass;
	roughness::Window    stoneWindow;
	roughness::Window    glassWindow;
};
RoseShFramedRoughness MeasureRoseRoughnessShFraming (const RoseDerivationContext &context);

} // namespace cgarchi::shape_grammar
