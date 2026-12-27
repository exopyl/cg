#pragma once

// ============================================================================
//  Bibliotheque de grammaire `roman` : petite eglise romane
// ============================================================================
//
// Declaree hors du noyau des grammaires (shape_grammar_core_library.h), qui
// n'en connait que la declaration. Grammaire :
// data/grammar_romanesque_church.grammar (romanesque-church/v2). Registre des
// conventions : src/cgarchi/docs/romanesque_church_implementation.md, RM-n.
//
// Repere de l'eglise : +X a l'est (chevet), +Y au nord, Z vertical, sol a
// z = 0, longueurs en metres. La grammaire calcule les cotes ; les terminaux
// construisent les pieces dans ce repere, en double, et les rendent en float.
// Tout repere autre que l'identite est refuse (pieces deja placees). Chaque
// terminal emet une piece, fermee, normales sortantes ; aucun ne rend d'ancre.
//
// Terminaux :
//
//   roman.mur (face) { contour polygone m[, contourInterieur polygone m],
//                      position m, epaisseur m, segments 1
//                      [, fenetres polygone m, largeurFenetre m,
//                         hauteurFenetre m, ebrasement ratio, tableau ratio
//                         [, nombreFenetres 1]]
//                      [, cloches polygone m, largeurCloche m, hauteurCloche m]
//                      [, largeurPortail m, hauteurPortail m, ressauts 1,
//                         ressaut m] }
//                         mur droit perce (StraightWallMesh, romanesque_wall.h).
//                         `face` : cote du parement exterieur, "nord", "sud",
//                         "est" ou "ouest" ; `position` : sa coordonnee (y au
//                         nord et au sud, x a l'est et a l'ouest). Contours en
//                         (u, z), u = x ou y, l'arete 0 -> 1 au pied ;
//                         `contourInterieur` absent : celui de l'exterieur.
//                         `fenetres`, `cloches` : un point (axe, appui) par
//                         baie ; `nombreFenetres`, de 0 au nombre de points :
//                         seuls les premiers sont perces (tous par defaut ; une
//                         liste vide n'est pas du langage). Portail d'axe u = 0, au
//                         pied du mur ; les cotes sont celles du passage.
//                         Hauteurs de baie comprises du seuil au sommet du
//                         cintre. Un groupe se donne en entier ou pas du tout.
//   roman.abside { rayon m, epaisseur m, hauteur m, centre m, fenetres 1,
//                  pas deg, appui m, largeurFenetre m, hauteurFenetre m,
//                  ebrasement ratio, tableau ratio, segments 1 }
//                         mur en demi-cylindre, `fenetres` baies espacees de
//                         `pas`, symetriques autour de l'axe (ApseWallMesh).
//   roman.couronnement { rayon m, epaisseur m, naissance m, sommet m,
//                        pente ratio, debord m, tuile m, centre m, segments 1 }
//                         massif du chevet, de la naissance du cul-de-four au
//                         demi-cone du toit : section tournee sur un demi-tour
//                         (RevolveSection).
//   roman.prisme { section polygone m, debut m, fin m }
//                         prisme d'axe X d'une section (y, z).
//   roman.boite { x0 m, x1 m, y0 m, y1 m, z0 m, z1 m }
//   roman.pyramide { centre m, demiCote m, pied m, bandeau m, pente ratio }
//                         toit carre plein : bandeau vertical, puis quatre pans.
//   roman.sol { ouest m, est m, demiLargeur m, rayon m, centre m,
//               tourOuest m, demiTour m, epaisseur m, segments 1 }
//                         dalle d'un seul tenant, dessus a z = 0 : rectangle,
//                         demi-disque du chevet de centre (centre, 0), et
//                         rectangle de la tour si tourOuest < ouest ; demiTour a
//                         1 mm de demiLargeur : meme largeur, sans ressaut.
//
// `segments` : segments d'un tour complet, porte au multiple de 8 superieur ;
// le demi-cercle d'une baie en a le quart.
//
// Refus (std::invalid_argument, categorie primitive), motif prefixe du
// terminal : repere autre que l'identite, valeur non finie ou hors de son
// domaine, face inconnue, groupe de baies incomplet, refus de
// romanesque_wall.h, de RevolveSection ou de PrismMesh.
//
// ============================================================================

#include <memory>
#include <string>
#include <string_view>

#include <cgarchi/shape_grammar_core.h>
#include <cgarchi/shape_grammar_core_library.h>

namespace cgarchi::shape_grammar
{

// Declaration de la bibliotheque `roman`.
LibraryDeclaration RomanLibrary ();

// Texte de data/grammar_romanesque_church.grammar, embarque a la construction.
std::string_view RomanesqueChurchGrammarText ();

// Grammaire `text` chargee contre un registre qui ne contient que `roman` ;
// `source` nomme le document dans les erreurs. Leve GrammarError.
std::shared_ptr<const GrammarTree> LoadRomanGrammar (std::string_view text, const std::string &source);

// Grammaire romanesque-church/v2 embarquee, chargee une fois.
std::shared_ptr<const GrammarTree> RomanesqueChurchGrammar ();

} // namespace cgarchi::shape_grammar
