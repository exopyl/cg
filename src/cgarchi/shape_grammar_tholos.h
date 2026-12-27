#pragma once

// ============================================================================
//  Bibliotheque de grammaire `tholos` : temple rond de Vitruve
// ============================================================================
//
// Declaree hors du noyau des grammaires (shape_grammar_core_library.h), qui
// n'en connait que la declaration. Grammaire : data/grammar_tholos.grammar
// (tholos/v2). Registre des conventions : src/cgarchi/docs/
// tholos_grammar_implementation.md, TH-1 a TH-36 ; conventions geometriques :
// classical_orders_implementation.md, par. 10.25.
//
// La grammaire calcule les coordonnees polaires (rayon en m, angle en deg) ;
// les terminaux construisent chaque piece dans le repere du temple, axe Z,
// en double, et la rendent en float : un seul arrondi (TH-1). Tout repere
// autre que l'identite est refuse (pieces deja placees).
//
// Etiquette d'une piece (MeshPart::tag) : TholosFaceMatters, la matiere de
// chacune de ses faces (TH-34, TH-35), posee par le terminal qui la construit.
// ApplyTholosMaterials en fait les materiaux du maillage.
//
// Terminaux :
//
//   tholos.revolution (anneau, matieres) { section polygone m, segments 1 }
//                         RevolveSection (classical_revolve.h) de la section
//                         (u = r, h = z), tour complet ; N = plus petit
//                         multiple de lcm (8, 4 n) >= segments, n les colonnes
//                         de l'anneau. Refus si les axes de l'anneau ne
//                         tombent pas sur la grille 360 j / N : phase x N /
//                         360 entier a 1e-9 pres (TH-3) ; la phase 270 + 180
//                         / n (TH-8) passe toujours. Seuls les axes de cet
//                         anneau sont controles (TH-13). Une piece.
//                         `matieres` : un nom de matiere (PlainMatterName,
//                         classical_plain_matters.h) pour toute la piece, ou
//                         un par arete de la section, separes par une espace,
//                         dans l'ordre de ses sommets, la derniere arete
//                         revenant au premier ; une arete portee par l'axe a
//                         un nom, sans face. Refus : nom inconnu, autre
//                         nombre de noms.
//   tholos.colonne (ordre) { module m, elancement ratio } -> objet colonne
//                         BuildClassicalColumnMesh, Vignole, ordre "ionique"
//                         ou "corinthien", une seule fois ; la colonne est
//                         construite sur l'axe Z, pied a z = 0, faces des
//                         volutes vers +Y et -Y. Champs (m) :
//                           hauteur          ComputeClassicalColumnLevels top
//                           hauteurChapiteau capitalTop - capitalBottom
//                           demiPlinthe      demi-cote du carre de la plinthe
//                                            (premier anneau du profil) x
//                                            echelle du tour
//                           rayonHaut        diminution au sommet du fut
//                                            (ShaftZone::top) : anneau du
//                                            fut a cette cote moins la
//                                            saillie du conge superieur
//                                            (ShaftZone::topFillet), x
//                                            echelle du tour
//                         Aucune piece.
//   tholos.anneau (colonne) { rayon m, colonnes 1, phase deg[, pied m] }
//                         -> objet anneau
//                         anneau regulier de n = colonnes colonnes, axe de la
//                         colonne k a `rayon` de l'axe du temple, a l'angle
//                         phase + 360 k / n deg, phase reduite a [0, 360) par
//                         fmod (exact) ; pied des colonnes a z = pied
//                         (facultatif, 0 par defaut ; piedestaux, TH-30).
//                         Refus si deux plinthes de l'anneau se
//                         recouvriraient : la plinthe 0 contre celles des
//                         colonnes j, 1 <= j < n, separation exacte des carres
//                         (K-H4, TH-9) ; refus si rayon + emprise en plan de
//                         la colonne, ou |pied| + hauteur de la colonne, sort
//                         des float finis. Les plinthes de deux anneaux ne
//                         sont pas confrontees (TH-13).
//                         Champs : colonnes (n), rayon (m), phase reduite
//                         (deg), pied (m). Aucune piece.
//   tholos.pose (anneau) { k 1 }
//                         la colonne k de l'anneau, 0 <= k < n : la colonne
//                         decalee de `rayon` sur +Y puis tournee autour de Z
//                         de psi = fmod (angle - 90, 360) degres, angle =
//                         phase + 360 k / n calcule en double (TH-1, TH-2),
//                         et montee du pied de l'anneau ; ses faces de
//                         volutes regardent le centre et le dehors. Une
//                         piece, en marbre. Une pose par k n'est pas
//                         verifiee : une grammaire peut omettre ou repeter un
//                         k (TH-13).
//   tholos.piedestal (anneau) { k 1, cote m, pied m, rayonAppui m }
//                         piedestal separe de la colonne k (B6, TH-30) :
//                         cube de cote `cote`, de z = pied au pied de
//                         l'anneau, centre sur l'axe k a `rayon` et tourne
//                         comme la pose k, une face normale au rayon de
//                         l'axe ; la plinthe de la colonne repose sur son
//                         dessus. Refus si pied >= pied de l'anneau, si
//                         cote < cote de la plinthe, si la face exterieure
//                         (rayon + cote / 2) depasse rayonAppui (a 1e-12
//                         relatif pres), si les cubes de l'anneau se
//                         recouvriraient (separation exacte, comme TH-9), ou
//                         si le cube sort des float finis. Une piece de 8
//                         sommets et 12 faces, en pierre taillee. Un piedestal
//                         par k n'est pas verifie (TH-13).
//   tholos.entablement (anneau, face) { segments 1[, frise ratio] }
//                         -> objet appui
//                         entablement ionique de Vitruve x 13/17 en anneau
//                         sur les colonnes de l'anneau (TH-14), bloc frise
//                         haut de `frise` fois le sien (facultatif, 1 par
//                         defaut ; frise sculptee, TH-27) :
//                         TholosEntablatureSection (classical_tholos.h), pied
//                         au pied de l'anneau plus la hauteur de sa colonne
//                         (haut de la colonne posee), saillies
//                         reportees depuis son rayon du haut du fut, plan de
//                         symetrie au rayon de l'anneau, d = 2 x module de la
//                         colonne ; revolution comme tholos.revolution (N et
//                         grille de l'anneau, TH-3). face : "symetrique"
//                         (monoptere) ou "dos_plan" (periptere : face
//                         interieure verticale au nu interieur de la
//                         sous-face). Une piece, en marbre. Champs (m, TH-15) :
//                           sommet           cote du dessus de la section
//                           dessusInterieur  plus petit rayon du dessus
//                           dessusExterieur  plus grand rayon du dessus
//                         L'objet appui porte l'anneau et le dessus.
//   tholos.mur (appui) { interieur m, exterieur m, pied m, largeurBaie m,
//                        hauteurBaie m, angleBaie deg, segments 1 }
//                         -> objet appui
//                         mur cylindrique de rayons `interieur` et
//                         `exterieur`, de z = pied au dessus de l'appui, ouvert
//                         d'une baie a jambages paralleles et verticaux,
//                         d'axe angleBaie, seuil au pied (TH-21) :
//                         TholosWallMesh (classical_tholos.h) sur la grille
//                         de l'anneau de l'appui (N et controle TH-3). Refus
//                         si le mur atteint le cote interieur des plinthes de
//                         l'anneau (rayon - demi-plinthe) ou le polygone
//                         interieur de l'appui (exterieur >= sa distance a
//                         l'axe : rayon minimal de la section x cos(pi / N)
//                         pour un entablement, TholosWallInnerApothem pour un
//                         mur ; pour un tambour, le minimum de
//                         dessusInterieur cos(pi / N) et de la distance de
//                         son propre appui, que le mur traverse aussi).
//                         Une piece, en pierre taillee, face interieure en
//                         enduit. Champs
//                         comme l'entablement : sommet (dessus du mur),
//                         dessusInterieur, dessusExterieur (ses rayons).
//   tholos.tambour (appui) { hauteur m, segments 1 } -> objet appui
//                         anneau de section [dessusInterieur,
//                         dessusExterieur] x [sommet, sommet + hauteur] de
//                         l'appui, tourne sur la grille de son anneau
//                         (TH-22). Une piece, matieres du mur. Champs : sommet
//                         (dessus du tambour), dessusInterieur, dessusExterieur.
//   tholos.coupole (appui) { rayon m, epaisseur m, segments 1[, hauteur m] }
//                         demi-ellipsoide creuse posee sur le dessus de
//                         l'appui (TH-16, TH-25) : quart de couronne
//                         elliptique de centre (0, sommet), demi-axes
//                         (rayon, hauteur) a l'extrados et (rayon - epaisseur,
//                         hauteur - epaisseur) a l'intrados ; `hauteur`
//                         facultative, egale a `rayon` par defaut
//                         (demi-sphere). Meridien de N / 4 segments d'angle
//                         parametrique egal, tourne comme tholos.revolution
//                         sur l'anneau de l'appui. Refus si la base
//                         [rayon - epaisseur, rayon] sort du dessus de
//                         l'appui [dessusInterieur, dessusExterieur], si
//                         hauteur - epaisseur <= 8 FLT_EPSILON x la plus
//                         grande |z| de la coupole (sommet de l'intrados
//                         confondu en float avec le dessus de l'appui),
//                         ou si ses N^2
//                         faces depassent la limite de faces par defaut
//                         d'une derivation (DerivationLimits), avant toute
//                         construction. Une piece, en tuile, intrados en
//                         enduit.
//                         Champ : sommet = sommet de l'appui + hauteur (m).
//
// Refus (std::invalid_argument, categorie primitive), motif prefixe du
// terminal : repere autre que l'identite ; valeur non finie ou hors de son
// domaine (segments < 8, colonnes hors de [1, 4096], k hors de [0, n - 1],
// module ou elancement <= 0 ou sans float positif fini, rayon <= 0 ou
// rayon + emprise hors des float finis, epaisseur <= 0 ou >= rayon ou >=
// hauteur de la coupole, frise, interieur, exterieur, largeurBaie,
// hauteurBaie, hauteur, cote ou rayonAppui <= 0) ; coupole hors de l'appui,
// a intrados aplati ou de plus de faces que la limite par defaut ; mur qui
// atteint les plinthes ou le dessus de son appui ; piedestal sans hauteur,
// plus etroit que la plinthe, hors de son appui ou qui recouvrirait ses
// voisins ; ordre ou face inconnus ; refus de RevolveSection,
// de TholosEntablatureSection, de TholosWallMesh, de
// BuildClassicalColumnMesh (fautes de la derivation imbriquee comprises) ou
// de ComputeClassicalColumnLevels ; colonne dont le premier anneau du profil
// n'est pas un carre ; plinthes d'un anneau qui se recouvriraient ; axes d'un
// anneau hors de la grille d'une revolution, d'un entablement, d'un mur, d'un
// tambour ou d'une coupole.
//
// ============================================================================

#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include <cgarchi/classical_plain_matters.h>
#include <cgarchi/classical_profile.h>
#include <cgarchi/parameterized_classical.h>
#include <cgarchi/shape_grammar_core.h>
#include <cgarchi/shape_grammar_core_library.h>

class Mesh;

namespace cgarchi::shape_grammar
{

// Matiere de chaque face d'une piece, dans l'ordre de ses faces.
using TholosFaceMatters = std::vector<classical::PlainMatter>;

// Construction de la colonne par tholos.colonne : meme contrat que
// BuildClassicalColumnMesh (settings, profile).
using TholosColumnBuilder =
    std::function<std::unique_ptr<Mesh> (const ClassicalColumnSettings &, classical::ColumnProfile *)>;

// Declaration de la bibliotheque `tholos`, colonnes construites par
// BuildClassicalColumnMesh.
LibraryDeclaration TholosLibrary ();

// Meme declaration, colonnes construites par `build` (non vide, sinon
// std::invalid_argument).
LibraryDeclaration TholosLibrary (TholosColumnBuilder build);

// Texte de data/grammar_tholos.grammar, embarque a la construction.
std::string_view TholosGrammarText ();

// Grammaire `text` chargee contre un registre qui ne contient que `tholos` ;
// `source` nomme le document dans les erreurs. Leve GrammarError.
std::shared_ptr<const GrammarTree> LoadTholosGrammar (std::string_view text, const std::string &source);

// Grammaire tholos/v2 embarquee, chargee une fois comme LoadTholosGrammar.
std::shared_ptr<const GrammarTree> TholosGrammar ();

// Plages de faces et matiere des pieces de `tholos` parmi `parts` ; vide sauf si le
// parametre `materiaux` de l'instance vaut "oui". Leve std::invalid_argument
// si une etiquette n'a pas une matiere par face. Un maillage qui melange des pieces
// de `roman` et de `tholos` recoit ses materiaux d'un seul ApplyClassMaterials, sur les
// plages et les palettes reunies : les deux palettes ont des noms communs.
std::vector<classical::ClassifiedRange> TholosMatterRanges (const Instance &instance, const std::vector<MeshPart> &parts);

// Si l'instance a un parametre `materiaux` qui vaut "oui", donne a `mesh`, assemble
// des pieces `parts` d'un puits (MeshSink::Parts, a lire avant MoveInto), un
// materiau par matiere rencontree et l'id de chaque face des pieces de `tholos` ;
// les autres pieces gardent les leurs. Sans effet sinon. Leve std::invalid_argument
// (ApplyClassMaterials) si les pieces ne sont pas celles du maillage.
void ApplyTholosMaterials (const Instance &instance, const std::vector<MeshPart> &parts, Mesh &mesh);

} // namespace cgarchi::shape_grammar
