#pragma once

// ============================================================================
//  Bibliotheque de grammaire `temple` : terminaux du temple dorique
// ============================================================================
//
// Declaree hors du noyau des grammaires (shape_grammar_core_library.h), qui
// n'en connait que la declaration. Registre des conventions :
// src/cgarchi/docs/temple_grammar_implementation.md, C-54 a C-66, C-70, C-72,
// C-107.
//
// Constructeurs (sans piece) : chacun recoit un bloc de cles du schema
// monument/v25 (DT-3), le convertit par les fonctions Monument*Settings et rend
// un objet immuable [A-8], lie par `-> a` :
//
//   temple.krepis { 11 cles } -> kr                  objet krepis, champ dessus
//   temple.peristyle { 6 cles } -> pe                objet peristyle, champs axeXmin,
//                                                    axeXmax, axeYmin, axeYmax
//   temple.columns (kr, pe) { 22 cles } -> co        objet columns, champ sommet
//   temple.entablature (pe) { 50 cles } -> en        objet entablature
//   temple.pediment (en) { 7 cles } -> pd            objet pediment
//   temple.cella (co) { 32 cles } -> ce              objet cella
//
// dessus = stylobateTop de LayoutKrepis ; axeXmin, axeXmax = premier et
// dernier axe de facade, axeYmin, axeYmax = premier et dernier axe de flanc,
// de LayoutPeristyle (axes d'angle, C-70) ; sommet = double (float (height)) +
// T.z, T la translation du repere du constructeur (EN10 : place au-dessus du
// stylobate, c'est le pied de l'entablement). Les cles sont celles du monument/v25,
// toutes requises ; formes admises [A-9] : expression, sauf triglyphDivisions
// et rakingHeights (serie), rakingSection (polygone), sima (expression ou
// manquant).
//
// Pieces, chacune etiquetee de son TempleAddress (std::any) :
//
//   temple.krepisCourse (demiLargeur, demiProfondeur, zBas, zHaut, rang)
//   temple.column (co, sorte, cote, rang)            sorte "courante" ou "angle"
//   temple.ring (en, pied)
//   temple.triglyph (p, pied)                        p : element de frieze
//   temple.regula (p, pied), temple.mutule (p, pied) p : element de regulae, mutules
//   temple.rakingCornice (pd, cote, pied)            cote "Front" ou "Back"
//   temple.roofPocket (pd, pied)
//   temple.cellaPieces (ce, en, pied) -> cl          pieces de la cella, objet cellaLayout
//   temple.porchColumn (ce, p)                       p : element de porchAxes
//
// Suites : temple.frieze (en), temple.regulae (en), temple.mutules (en), de
// translation nulle (pieces construites dans le repere du temple), et
// temple.porchAxes (cl), de translation (x, y, z) du pied de chaque colonne de
// porche. Cote : "Front", "Right", "Back" ou "Left".
//
// Validations croisees de LayoutTemple (C-61), refus std::invalid_argument
// (categorie primitive) : columns, TE4, TE3 et hauteurs egales en float ;
// entablature, sa validation, ses cotes, la frise et les ornements places ;
// pediment, sa validation contre l'entablement et son sommet sous le
// couronnement ; cella, sa mise en place sur la krepis (LayoutGreekCella) et
// son emprise hors des colonnes ; cellaPieces, la cella dans l'anneau et sous
// son dessus, qui lisent l'entablement et le pied (C-107).
//
// ============================================================================

#include <cgarchi/classical_monument.h>
#include <cgarchi/shape_grammar_core_library.h>

#include <string_view>

namespace cgarchi::shape_grammar
{

// Declaration de la bibliotheque `temple`.
LibraryDeclaration TempleLibrary ();

// Texte de data/grammar_doric_temple.grammar (doric-temple/v2, C-72),
// embarque a la construction.
std::string_view DoricTempleGrammarV2Text ();

// Adaptateur DT-3 (C-62) : remplit dans `data` le bloc du constructeur
// `call.terminal` ("temple.krepis", "temple.peristyle", "temple.columns",
// "temple.entablature", "temple.pediment" ou "temple.cella") et son drapeau
// `present` (le peristyle pose aussi `present.controls`, sans les axes). Leve
// std::invalid_argument pour un autre terminal ou une cle de forme ou de mot
// inattendu.
void TempleMonumentBlock (const TerminalCall &call, classical::MonumentData &data);

} // namespace cgarchi::shape_grammar
