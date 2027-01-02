#pragma once

// ============================================================================
//  Architecture gothique en grammaire de formes : bibliotheque `gothique`
// ============================================================================
//
// Terminaux de l'eglise gothique, employes avec ceux de `roman`. Repere : +X a l'est,
// +Y au nord, Z vertical, metres. Leurs pieces portent un RomanPiece
// (shape_grammar_roman.h) : matieres, UV et exports sont ceux de l'architecture romane.
// Registre des conventions (GE-n) : src/cgarchi/docs/gothic_church_plan.md.
//
//   dalle(face, matiere) { position m, epaisseur m, contour m, segments 1
//                         [contourInterieur m]
//                         [baies m, arcs m, brisure ratio]
//                         [arcades m, ouvertureArcade m, rayonArcade m]
//                         [renfoncements m, largeurRenfoncement m, hauteurRenfoncement m, profondeurRenfoncement m]
//                         [oculus m, rayonOculus m]
//                         [centre m] [azimut deg] }
//                         dalle percee (gothic_plate.h), de la face `position` vers l'interieur sur
//                         `epaisseur`. Contour (u, z) ; contourInterieur : celui de l'autre face.
//                         baies : (axe, appui) de chaque baie ; arcs : (demi-largeur, naissance) ;
//                         brisure : rayon sur largeur, 1 pour l'arc equilateral. arcades : (axe,
//                         naissance) des entailles du premier cote du contour, horizontal, de
//                         l'ouest vers l'est. renfoncements : (axe, bas) de rectangles borgnes de la face
//                         interieure. oculus : centres (u, z) de trous ronds de rayon `rayonOculus`. Bords des baies, des
//                         oculus et des renfoncements de pierre taillee.
//     face  sud, nord     mur le long de x, y = position au nu exterieur ; u = x
//           ouest, est    mur le long de y, x = position au nu exterieur ; u = y
//           plan          dalle horizontale, z = position dessus ; (u, z) = (x, y)
//           pan           mur a `position` de (centre, 0), tourne vers l'azimut `azimut` ; u
//                         le long du mur, 0 au milieu
//           rayon         dalle verticale rayonnante, d'azimut `azimut` ; u, distance a
//                         (centre, 0), et position, ecart de sa face au rayon, vers les azimuts croissants
//
//   rouleau(face, matiere) { position m, epaisseur m, axe m, pied m, naissance m, ouverture m,
//                         rayon m, largeur m, segments 1 }
//                         rouleau d'arcade : bande de `largeur` autour d'une baie de largeur
//                         `ouverture`, du pied au sommet ; faces sud, nord, est et ouest.
//
//   arcboutant(matiere) { axe m, epaisseur m, origine m, sens 1, tete m, culee m, centre m,
//                         naissance m, rayon m, rampant m, pente ratio, prise m, segments 1 [, retombee m] }
//                         arc-boutant dans le plan x = axe ; recul r compte de y = origine vers
//                         `sens` (-1 ou 1). Intrados : cercle de centre (centre, naissance) et de
//                         rayon `rayon`, qui atteint la culee a la naissance. Dessus : `rampant` a
//                         r = tete, en descente de `pente`. Il entre de `prise` a ses deux bouts. retombee : hauteur
//                         de l'intrados a la culee, pour un arc qui l'atteint au-dessus de son centre.
//
//   croupe(matiere)     { ouest m, centre m, demiLargeur m, egout m, pente ratio, epaisseur m }
//                         toit de la nef : deux versants de x = ouest a `centre`, puis trois pans et deux
//                         demi-pans sur cinq cotes d'un octogone d'apotheme demiLargeur ; `egout` :
//                         dessous du toit a l'egout ; meme pente partout, epaisseur verticale.
//
//   pile(matiere)       { x m, y m, noyau m, colonne m, demiPile m, ouest m, est m, sol m, socle m,
//                         glacis m, plinthe m, debordSocle m, debordPlinthe m, base m, empattement m,
//                         corbeille m, tailloir m, naissance m, demiTailloir m, biseau m [, colonnes 1] }
//                         pile cantonnee (gothic_support.h) : noyau et colonnes, rayons `noyau` et
//                         `colonne`, hors tout 2 demiPile. sol, socle, glacis, plinthe, base, corbeille,
//                         tailloir, naissance : niveaux, de bas en haut ; les futs posent sur la plinthe et
//                         debordent de `empattement` a leur pied, jusqu'a `base` ; tailloir : son dessous ;
//                         naissance : son dessus. ouest, est : limites de la pile, distances a son axe ;
//                         au-dela, elle est coupee d'aplomb (demi-pile adossee). Sept pieces, une de moins
//                         par colonne coupee. colonnes : 4 (defaut) ; 1 ou -1, une seule, vers +Y ou -Y ; 0, aucune.
//
//   faisceau(matiere)   { x m, y m, azimut deg, dosseret m, colonnettes m, rayon m, empattement m,
//                         evasement m, demiTable m, fond m, avant m, biseau m, pied m, base m, corbeille m,
//                         tailloir m, naissance m [, sol m] [, bagues m] }
//                         colonnettes de rayon `rayon` sur un dosseret plein, sous un tailloir commun. Repere
//                         (u, s) d'origine (x, y) : s, saillie dans la direction `azimut` ; u, a sa gauche.
//                         dosseret : contour en plan ; colonnettes : axes. Tailloir, socle et bagues : de
//                         s = fond a s = avant, larges de demiTable de part et d'autre, tailloir et socle
//                         biseautes devant. Les colonnettes posent a `pied`, evasees de `empattement` jusqu'a `base`, et de
//                         `evasement` de `corbeille` a `tailloir`, dessous du tailloir ; naissance : son dessus.
//                         sol : dessous d'un socle, dont le dessus est `pied` ; absent, le faisceau pose sur
//                         une autre piece. bagues : (dessus, hauteur) de chacune, en retrait du biseau.
//                         Pieces : dosseret, colonnettes, tailloir, socle, bagues.
//
//   voute(nervures, intrados, dos) { pieds m, clef m, rives m, fleches serie, naissance m, fleche m, largeurDoubleau m,
//                         hauteurDoubleau m, largeurOgive m, hauteurOgive m, bombement m, epaisseur m, rayonClef m,
//                         priseRive m, pas 1, segments 1 [, relevement m] [, demiTable m] [, retraitFormeret m] [, retraitDoubleau m]
//                         [, gardeClef m] }
//                         travee de voute d'ogives (gothic_vault.h) ; trois matieres : nervures, sommiers et clef ;
//                         intrados des voutains ; leur dos. pieds : ceux des ogives, un par coin, dans le sens
//                         direct vu d'en haut ; clef : un point. rives : pour chaque cote, du coin i au coin
//                         i + 1, les deux pieds de son arc. fleches : une par cote, a l'extrados, de genre `formeret`
//                         (contre un mur, trace dans le plan de rive, a priseRive derriere le nu), `doubleau`, ou `voisin` (doubleau
//                         construit par la travee voisine). Les ogives culminent a naissance + relevement +
//                         fleche ; les formerets, et les doubleaux, a retraitFormeret et retraitDoubleau au-dessous (0 par defaut) ;
//                         chaque rive est relevee d'aplomb de ce qui manque a sa fleche. Six coins, dont deux au milieu d'un mur
//                         entre deux formerets : voute sexpartite. bombement : fleche de la plus
//                         longue ligne de clef, 0 admis. epaisseur : des voutains, vers le haut. demiTable : demi-largeur
//                         du tailloir ou les pieds sont resserres. pas : d'un rang, de la rive a l'ogive ; un demi-arc a
//                         segments / 4 + 1 parties, dont deux dans le sommier. gardeClef : du dernier rang d'un voutain a sa ligne
//                         de clef, en travers d'elle ; les rangs d'un voutain etroit ou oblique y restent sans pli. Un formeret a la moitie des cotes d'une ogive.
//                         Pieces : doubleaux et formerets, ogives, voutains, sommiers, clef.
//
//   voute_abside(nervures, intrados, dos) { centre m, rive m, pied m, portee m, flecheFormeret m, ligne m,
//                         porteeDoubleau m, naissance m, fleche m, et les cotes communes de `voute` }
//                         voute de cinq cotes d'un octogone de centre (centre, 0), clef au centre. rive : apotheme du
//                         plan des formerets ; pied : distance des six pieds d'ogive au centre ; portee : du formeret d'un
//                         pan ; ligne, porteeDoubleau : doubleau de l'ouest, de fleche
//                         fleche - retraitDoubleau, releve comme les ogives.
//
//   remplage(face, matiere) { position m, axe m, appui m, naissance m, largeur m, prise m, meneau m, profondeurMeneau m,
//                         meneauSecond m, profondeurSecond m, lancettes 1, segments 1 [, centre m, azimut deg] }
//                         remplage d'une fenetre a arc equilateral (gothic_tracery.h), dont axe, appui, naissance et largeur
//                         sont ceux de la baie. Faces de `dalle`, sauf plan et rayon ; position : face avant du premier ordre.
//                         lancettes : 2 ou 4. meneau, meneauSecond : largeurs ; prise : dans le mur, autour de la baie.
//                         Pieces : le premier ordre ; a quatre lancettes, le second, une par grande lancette.
//
//   vitrage(face, verre, fer) { position m, axe m, appui m, naissance m, largeur m, prise m, epaisseur m, hauteurBarre m,
//                         epaisseurBarre m, priseBarre m, pasBarres m, sens 1, segments 1 [, centre m, azimut deg] }
//                         vitrage de la meme fenetre : un panneau d'epaisseur `epaisseur`, dont `position` est la face avant, et ses
//                         barlotieres, a `pasBarres` au plus l'une de l'autre, dont une a la naissance ; derriere le verre si `sens`
//                         vaut 1, devant s'il vaut -1. Pieces : le panneau, puis les barres de bas en haut.
//
//   rose(face, matiere) { position m, epaisseur m, axe m, hauteur m, rayon m, prise m, segments 1 }
//                         remplage de la rose a douze divisions de Braisne (RoseTracery, gothic_tracery.h), de centre (axe, hauteur) et de
//                         rayon `rayon`, celui de l'oculus du mur, ou il entre de `prise`. Faces sud, nord, est et ouest.
//
//   disque(face, matiere) { position m, epaisseur m, axe m, hauteur m, rayon m, segments 1 [, rayonInterieur m] }
//                         disque, ou anneau autour d'un oculus. Memes faces.
//
//   bois(face)          { position m, epaisseur m, contour m [, contourInterieur m] [, fil ratio] [, centre m, azimut deg] }
//                         piece de charpente, en bois : dalle pleine, aux faces de `dalle`. contourInterieur : coupe d'onglet.
//                         fil : un point, la direction (u, z) du fil, que suit l'image ; absent, le fil suit u. Une piece
//                         en travers de la nef se fait par roman.bois.
//
// pile, faisceau : nombres de cotes fixes (gothic_support.h), 24, 12 et 8 ; `segments` ne les change pas.
// `segments` : segments d'un tour complet ; un arc en a sa part, deux au moins par demi-arc.
//
// Refus (std::invalid_argument, categorie primitive), motif prefixe du terminal : repere autre que
// l'identite, valeur non finie ou hors de son domaine, face ou matiere inconnue, groupe
// incomplet, refus de gothic_arc.h, de gothic_plate.h, de gothic_support.h, de gothic_tracery.h ou de gothic_vault.h.
//
// ============================================================================

#include <memory>
#include <string_view>

#include <cgarchi/shape_grammar_core.h>
#include <cgarchi/shape_grammar_core_library.h>

namespace cgarchi::shape_grammar
{

// Declaration de la bibliotheque `gothique`.
LibraryDeclaration GothicLibrary ();

// Texte de data/grammar_gothic_church.grammar, embarque a la construction.
std::string_view GothicChurchGrammarText ();

// Grammaire gothic-church/v2 embarquee, chargee une fois contre `roman` et `gothique`.
std::shared_ptr<const GrammarTree> GothicChurchGrammar ();

// Texte de data/grammar_gothic_small_church.grammar, embarque de meme.
std::string_view GothicSmallChurchGrammarText ();

// Grammaire gothic-small-church/v2 embarquee, chargee une fois contre `roman` et `gothique`.
std::shared_ptr<const GrammarTree> GothicSmallChurchGrammar ();

} // namespace cgarchi::shape_grammar
