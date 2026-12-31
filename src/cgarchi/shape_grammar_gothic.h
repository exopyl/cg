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
//                         [centre m] [azimut deg] }
//                         dalle percee (gothic_plate.h), de la face `position` vers l'interieur sur
//                         `epaisseur`. Contour (u, z) ; contourInterieur : celui de l'autre face.
//                         baies : (axe, appui) de chaque baie ; arcs : (demi-largeur, naissance) ;
//                         brisure : rayon sur largeur, 1 pour l'arc equilateral. arcades : (axe,
//                         naissance) des entailles du premier cote du contour, horizontal, de
//                         l'ouest vers l'est. Bords des baies de pierre taillee.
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
//                         `ouverture`, du pied au sommet ; faces sud et nord.
//
//   arcboutant(matiere) { axe m, epaisseur m, origine m, sens 1, tete m, culee m, centre m,
//                         naissance m, rayon m, rampant m, pente ratio, prise m, segments 1 }
//                         arc-boutant dans le plan x = axe ; recul r compte de y = origine vers
//                         `sens` (-1 ou 1). Intrados : cercle de centre (centre, naissance) et de
//                         rayon `rayon`, qui atteint la culee a la naissance. Dessus : `rampant` a
//                         r = tete, en descente de `pente`. Il entre de `prise` a ses deux bouts.
//
//   croupe(matiere)     { ouest m, centre m, demiLargeur m, egout m, pente ratio, epaisseur m }
//                         toit de la nef : deux versants de x = ouest a `centre`, puis trois pans et deux
//                         demi-pans sur cinq cotes d'un octogone d'apotheme demiLargeur ; `egout` :
//                         dessous du toit a l'egout ; meme pente partout, epaisseur verticale.
//
// `segments` : segments d'un tour complet ; un arc en a sa part, deux au moins par demi-arc.
//
// Refus (std::invalid_argument, categorie primitive), motif prefixe du terminal : repere autre que
// l'identite, valeur non finie ou hors de son domaine, face ou matiere inconnue, groupe
// incomplet, refus de gothic_arc.h ou de gothic_plate.h.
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

} // namespace cgarchi::shape_grammar
