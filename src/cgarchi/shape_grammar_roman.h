#pragma once

// ============================================================================
//  Bibliotheque de grammaire `roman` : eglises romanes
// ============================================================================
//
// Declaree hors du noyau des grammaires (shape_grammar_core_library.h), qui
// n'en connait que la declaration. Grammaires et registres des conventions
// (src/cgarchi/docs) :
//   data/grammar_romanesque_church.grammar (romanesque-church/v2),
//       romanesque_church_implementation.md, RM-n ;
//   data/grammar_romanesque_basilica.grammar (romanesque-basilica/v2),
//       romanesque_basilica_implementation.md, RB-n ;
//   data/grammar_romanesque_vaulted.grammar (romanesque-vaulted/v2),
//       romanesque_vaulted_implementation.md, RV-n ;
//   data/grammar_romanesque_provence.grammar (romanesque-provence/v2),
//       romanesque_provence_implementation.md, RP-n.
//
// Repere de l'eglise : +X a l'est (chevet), +Y au nord, Z vertical, sol a
// z = 0, longueurs en metres. La grammaire calcule les cotes ; les terminaux
// construisent les pieces dans ce repere, en double, et les rendent en float.
// Tout repere autre que l'identite est refuse (pieces deja placees). Chaque
// terminal emet une piece, fermee, normales sortantes ; aucun ne rend d'ancre.
//
// Etiquette d'une piece (MeshPart::tag) : RomanPiece, la matiere de chacune de ses
// faces (romanesque_materials.h) et la surface ou elle se developpe
// (romanesque_uv.h). ApplyRomanMaterials en fait les materiaux et les UV du
// maillage. `matiere` et `interieur` ci-dessous sont des noms de matiere.
//
// Terminaux :
//
//   roman.mur (face, interieur) { contour polygone m[, contourInterieur polygone m],
//                      position m, epaisseur m, segments 1
//                      [, fenetres polygone m, largeurFenetre m,
//                         hauteurFenetre m, ebrasement ratio, tableau ratio
//                         [, nombreFenetres 1][, ecartFenetres m]
//                         [, fenetresHautes 1, hauteurFenetreHaute m]]
//                      [, cloches polygone m, largeurCloche m, hauteurCloche m]
//                      [, arcades polygone m, largeurArcade m, hauteurArcade m
//                         [, ecartArcades m][, arcadesOuvertes 1]
//                         [, anneauArcades m]]
//                      [, champs polygone m, largeurChamp m, hauteurChamp m,
//                         arceaux 1, retraitChamp m[, nombreChamps 1]]
//                      [, oculus polygone m, rayonOculus m[, nombreOculus 1]]
//                      [, largeurPortail m, hauteurPortail m, ressauts 1,
//                         ressaut m[, ecartPortail m]]
//                      [, abside m] [, sousToit m] [, exterieur 1]
//                      [, sousLigne polygone m[, nombreSousLigne 1]]
//                      [, horsToit polygone m, nombreHorsToit 1] }
//                         mur droit perce (StraightWallMesh, romanesque_wall.h).
//                         `face` : cote du parement exterieur, "nord", "sud",
//                         "est" ou "ouest" ; `position` : sa coordonnee (y au
//                         nord et au sud, x a l'est et a l'ouest). Contours en
//                         (u, z), u = x ou y, l'arete 0 -> 1 au pied ;
//                         `contourInterieur` absent : celui de l'exterieur.
//                         `fenetres`, `cloches`, `arcades` : un point (axe,
//                         appui) par baie, droite pour les deux dernieres ; `nombreFenetres`, de 0 au nombre de points :
//                         seuls les premiers sont perces (tous par defaut ; une
//                         liste vide n'est pas du langage) ; `fenetresHautes`, de 0 au nombre de points : les premieres
//                         fenetres, de hauteur `hauteurFenetreHaute`, les autres de `hauteurFenetre`. `arcadesOuvertes` : 0 (defaut), ou 1, arcades sans
//                         seuil, ouvertes au pied du mur, ou est leur appui ; refuse avec un portail. `oculus` : un point, (axe, centre),
//                         d'un jour rond et droit de rayon `rayonOculus` ; `nombreOculus` : 1 (defaut), ou 0, mur plein. Portail d'axe u = 0, au
//                         pied du mur ; les cotes sont celles du passage.
//                         Matieres : parement exterieur, tranches et pied en
//                         moellon ; parement interieur en `interieur` ; joues,
//                         ressauts et passage des baies en pierre taillee.
//                         `exterieur` : 0 (defaut), ou 1, la pierre taillee y remplace partout le moellon.
//                         `abside` > 0 : le parement exterieur est en enduit a
//                         moins de `abside` du portail, le long d'un cintre aux
//                         segments du couronnement (OffsetArch) ; 0 : nulle
//                         part. `sousToit` > 0 : le parement exterieur est en
//                         enduit sous cette hauteur, d'un about du pied a
//                         l'autre, et en moellon au-dessus ; 0 : nulle part ;
//                         hauteur du dessus, horizontal : partout ;
//                         refuse avec `abside` > 0. `sousLigne` : ligne de pied a pied
//                         sous laquelle le parement exterieur est en enduit ; refusee avec
//                         `abside` ou `sousToit`. `nombreSousLigne` : comme `nombreHorsToit`.
//                         `anneauArcades` > 0 : le parement exterieur est en enduit a moins de cette
//                         distance de chaque arcade, close ; 0 : nulle part.
//                         `champs` : un point (axe, pied) par panneau en retrait de
//                         `retraitChamp`, borde en haut de `arceaux` petits arcs
//                         (LombardField) ; une baie dont la naissance y tombe part de son fond ;
//                         `nombreChamps`, de 0 au nombre de points. `horsToit` : ligne au-dessus de laquelle le
//                         parement interieur est en moellon ; `nombreHorsToit` :
//                         0, pas de ligne, ou le nombre de ses points (defaut) ;
//                         toute autre valeur est refusee.
//                         Hauteurs de baie comprises du seuil a la clef, arc brise ou non.
//                         Un groupe se donne en entier ou pas du tout ; un `ecart...` sans son
//                         groupe est refuse.
//   roman.abside { rayon m, epaisseur m, hauteur m, centre m, fenetres 1,
//                  pas deg, appui m, largeurFenetre m, hauteurFenetre m,
//                  ebrasement ratio, tableau ratio, segments 1[, ecartFenetres m][, centreY m][, exterieur 1] }
//                         mur en demi-cylindre, `fenetres` baies espacees de
//                         `pas`, symetriques autour de l'axe (ApseWallMesh).
//                         Moellon, ou pierre taillee si `exterieur` = 1 ; enduit dedans, baies en pierre taillee.
//   roman.couronnement { rayon m, epaisseur m, naissance m, sommet m,
//                        pente ratio, debord m, tuile m, centre m, segments 1[, centreY m][, exterieur 1] }
//                         massif du chevet, de la naissance du cul-de-four au
//                         demi-cone du toit : section tournee sur un demi-tour
//                         (RevolveSection). Lit de pose, parement et abouts en
//                         moellon, ou en pierre taillee si `exterieur` = 1 ; toit (dessous du debord, egout, pan) en
//                         tuile, cul-de-four en enduit.
//   roman.prisme (matiere) { section polygone m, debut m, fin m [, deroule 1] }
//                         prisme d'axe X d'une section (y, z). `deroule` : 1, voute ou arc, l'image des
//                         faces laterales se deroule le long du contour, sans rupture, sauf sur l'une des deux aretes de
//                         la face qui ferme la section, du dernier point au premier : cette face doit etre cachee ;
//                         0 (defaut), chaque face est developpee dans son plan. Abouts : dans leur plan.
//   roman.aretes (matiere) { debut m, fin m, axe m, demiLargeur m, naissance m, lunettes polygone m,
//                      epaisseur m, prise m, segments 1 }
//                         file de voutes d'aretes en un volume (GroinVaultMesh, romanesque_groin_vault.h) : berceau
//                         d'axe X a l'ordonnee `axe`, de `debut` a `fin`, de rayon `demiLargeur`, penetre de lunettes de
//                         meme rayon et de meme naissance. `lunettes` : un point (x, 0) par axe de lunette, x croissants, a un pas
//                         d'au moins deux demi-largeurs et a une demi-largeur au moins des bouts. Elle entre de `prise`, moins que
//                         `epaisseur`, dans les deux murs. L'image se deroule le long de chaque cylindre ;
//                         elle se rompt aux aretes.
//   roman.bois { section polygone m, debut m, fin m[, fil polygone ratio][, versNord 1] }
//                         piece de charpente, en bois : prisme d'axe X d'une
//                         section (y, z), comme roman.prisme. `fil` : un point,
//                         la direction (y, z) du fil, que suit l'image (TimberUv) :
//                         celle de l'axe d'un arbaletrier, d'un poincon, d'un
//                         chevron ; absent, le fil suit X (faitage, pannes).
//                         `versNord` : 0 (defaut), ou 1, prisme d'axe Y, section et `fil` en (x, z).
//   roman.moulure (face, matiere) { position m, section polygone m, debut m, fin m
//                      [, ongletDebut 1, ongletFin 1] }
//                         moulure droite sur un parement : `face` et `position` comme
//                         roman.mur ; section (d, z), d compte depuis le parement vers
//                         le dehors, negatif dans le mur ; de `debut` a `fin` le long du
//                         mur (x au nord et au sud, y a l'est et a l'ouest). Onglet a
//                         45 degres d'un bout : 1, angle saillant, le bout avance de d ;
//                         -1, angle rentrant, il recule de d ; 0 (defaut), bout droit.
//   roman.corbeau (matiere) { section polygone m, centre m, azimut deg, largeur m[, centreY m] }
//                         prisme de section (r, z), r compte de l'axe vertical
//                         (centre, centreY), large de `largeur` de part et d'autre du plan
//                         d'azimut donne ; 0 : l'est ; 90 : le nord.
//   roman.anneau (matiere) { section polygone m, centre m, segments 1[, centreY m] }
//                         moulure du chevet : section (r, z) tournee sur le demi-tour
//                         est autour de l'axe (centre, centreY) (RevolveSection), aux memes
//                         facettes que roman.couronnement.
//   roman.claveau (face, matiere) { position m, axe m, naissance m, rayon m, hauteur m,
//                      rang 1, nombre 1, joint m, saillie m, segments 1
//                      [, centre m, azimut deg, prise m[, centreY m]][, ecart m] }
//                         pierre `rang`, de 0 a nombre - 1, d'un arc en plein cintre de `nombre`
//                         pierres egales : intrados sur les facettes de la baie de demi-largeur
//                         `rayon`, sans rien prendre au jour ; extrados droit, hors du jour (refus
//                         sinon) ; dos contre le parement. Arc brise : `nombre` pair, pierres de chaque
//                         branche egales a l'intrados, flancs diriges vers son centre, et joint vertical a la clef.
//                         `face` et `position` comme roman.mur, ou "abside" : `position` est
//                         le rayon du parement, `azimut` l'axe de la baie autour de (centre, centreY),
//                         `prise` l'entree du dos dans le mur ; les trois ensemble, et la seulement.
//   roman.piedroit (face, matiere) { position m, bord m, longueur m, pied m, tete m,
//                      saillie m [, centre m, azimut deg, prise m[, centreY m]] }
//                         pierre de jambage : du jour de la baie, `bord`, compte le long du mur, ou de
//                         l'axe de la baie dans l'abside, sur `longueur`, de signe quelconque.
//   roman.harpe (matiere) { x m, y m, sensX 1, sensY 1, longueurX m, longueurY m,
//                      pied m, tete m, saillie m }
//                         pierre d'angle, en equerre sur l'arete verticale (x, y) d'un mur qui est du cote
//                         oppose a (sensX, sensY), chacun 1 ou -1 : longueurX sur la face nord ou sud,
//                         longueurY sur la face est ou ouest.
//   roman.archivolte (face, matiere) { position m, axe m, naissance m, section polygone m,
//                      segments 1[, ecart m] }
//                         rouleau d'un arc : section (r, p), 256 sommets au plus, balayee sur le
//                         cintre, aux facettes de celui d'une baie ; r > 0 compte de l'axe
//                         (axe, naissance), p la profondeur dans le mur depuis le parement. Abouts
//                         horizontaux, a la naissance. Arc brise : r est la demi-largeur a la naissance, et les deux
//                         branches se rejoignent a l'onglet, dans le plan vertical de l'axe.
//   roman.linteau (face, matiere) { position m, axe m, naissance m, rayon m, milieu m, about m,
//                      encastrement m, profondeur m, epaisseur m }
//                         linteau d'une baie en plein cintre de demi-largeur `rayon` : dessous a la
//                         naissance, haut de `milieu` dans l'axe et, en deux pentes, de `about` au bord
//                         du jour ; il entre de `encastrement` dans chaque jambage ; de `profondeur`
//                         a `profondeur` + `epaisseur` dans le mur.
//   roman.tympan (face, matiere) { comme roman.linteau, et segments 1 }
//                         dalle entre le dessus de ce linteau et le cintre, dont le bord entre de
//                         `encastrement` dans le mur.
//                         Pour les trois, `face` et `position` comme roman.mur ; l'abside est refusee.
//   roman.panneau (face, matiere) { position m, u0 m, u1 m, pied m, tete m, profondeur m, epaisseur m
//                      [, axe m, naissance m, rayon m, segments 1[, ecart m]] [, centre m, azimut deg[, centreY m]]
//                      [, debout 1] }
//                         panneau plan, parallele a un parement : rectangle de `u0` a `u1` le long du mur et de
//                         `pied` a `tete`, de `profondeur` a `profondeur` + `epaisseur` vers l'interieur. `axe`,
//                         `naissance`, `rayon`, `segments` : il s'arrete au contour de cette baie, aux
//                         memes facettes ; deux sommets a moins de 2 mm l'un de l'autre se confondent. 256 sommets au plus,
//                         1 mm2 au moins.
//                         `face` et `position` comme roman.mur, ou "abside" : `position` est le rayon du
//                         parement, le panneau est perpendiculaire a l'axe de la baie, d'azimut `azimut` autour
//                         de (centre, centreY) ; les deux ensemble, et la seulement. Bois : fil vertical si
//                         `debout` vaut 1, sinon le long du mur.
//   roman.arcature (face, matiere) { position m, contour polygone m, saillie m }
//                         dalle plaquee sur un parement, de `saillie` vers le dehors : `contour` (u, z) simple, 256
//                         sommets au plus, de sens quelconque, dont le bas peut etre echancre de petits arcs.
//                         `face` et `position` comme roman.mur ; l'abside est refusee.
//   roman.assise (matiere) { dessous polygone m, dessus polygone m, pied m, tete m[, arete m] }
//                         pierre horizontale entre deux contours (x, y) de memes sommets, 256 au plus, aux
//                         aretes paralleles deux a deux : `dessous` a `pied`, `dessus` a `arete` (defaut :
//                         `tete`), puis droite jusqu'a `tete`.
//   roman.tournee (matiere) { section polygone m, x m, y m, segments 1 }
//                         base, fut, cloche : section (r, z) tournee autour de l'axe vertical (x, y).
//   roman.chapiteau (matiere) { x m, y m, astragale polygone m, demiCote m, de m, tete m,
//                      segments 1 }
//                         chapiteau epannele d'axe (x, y) : cercles `astragale`, points (r, z) de bas en
//                         haut ; corbeille developpable, donc sans pli, du dernier cercle a un carre, a la
//                         cote `de` ; de carre jusqu'a `tete`.
//   roman.cubique (matiere) { x m, y m, astragale polygone m, demiCote m, tete m, segments 1 }
//                         chapiteau cubique d'axe (x, y) : cercles `astragale`, puis sphere du dernier cercle aux
//                         quatre angles d'un de, qu'elle entame d'un ecusson demi-circulaire par face ; de carre
//                         jusqu'a `tete`.
//   roman.boite (matiere) { x0 m, x1 m, y0 m, y1 m, z0 m, z1 m }
//   roman.pyramide { centre m, demiCote m, pied m, bandeau m, pente ratio }
//                         toit carre plein : bandeau vertical, puis quatre pans ;
//                         tuile.
//   roman.faitiere { x0 m, y0 m, z0 m, x1 m, y1 m, z1 m, pans ratio, profil polygone m[, onglet 1] }
//                         tuile faitiere ou d'aretier, pleine, sur l'arete vive de deux pans, de
//                         (x0, y0, z0) a (x1, y1, z1), non verticale. `pans` : descente des pans par metre,
//                         dans le plan perpendiculaire a l'arete. `profil` : points (distance au premier
//                         point le long de l'arete, demi-largeur), au moins deux ; six facettes en travers, sections homothetiques, dont
//                         le pied et le dessous entrent dans les pans du huitieme de la demi-largeur. `onglet` = 1 :
//                         le second bout est coupe d'aplomb, a l'aplomb des deux egouts perpendiculaires qui se rejoignent au
//                         dernier point du profil, chacun a 45 degres de l'arete en plan ; 0 (defaut) :
//                         bout droit. Tuile ; image : RidgeUv, l'axe d'un couvrant sur la crete, V du premier point au second.
//   roman.sol { ouest m, est m, demiLargeur m, rayon m, centre m,
//               tourOuest m, demiTour m, epaisseur m, segments 1
//               [, axeLateral m, rayonLateral m | , profondeur m] }
//                         dalle d'un seul tenant, dessus a z = 0 : rectangle,
//                         demi-disque du chevet de centre (centre, 0), et
//                         rectangle de la tour si tourOuest < ouest ; demiTour a
//                         1 mm de demiLargeur : meme largeur, sans ressaut. `axeLateral`, `rayonLateral`, ensemble :
//                         deux demi-disques de plus, de centres (centre, -axeLateral) et (centre, axeLateral), d'un seul
//                         contour avec celui du chevet, qu'ils le coupent ou non. `profondeur` : au lieu du demi-disque, un rectangle
//                         de demi-largeur `rayon`, jusqu'a x = centre + profondeur.
//                         Dallage.
//
// `centreY`, en metres : ordonnee de l'axe vertical d'un chevet, d'abscisse `centre` ; 0 (defaut) : l'axe de la nef. La piece est
// celle de l'axe de la nef, translatee.
//
// `ecart`, `ecartFenetres`, `ecartArcades`, `ecartPortail`, en metres, >= 0 : du centre de chaque branche d'un arc brise a l'axe
// de la baie (ArchedBay::centerOffset) ; 0 (defaut) : plein cintre. Deux arcs paralleles ont le meme ecart.
//
// `segments` : segments d'un tour complet, porte au multiple de 8 superieur ;
// le cintre d'une baie en a le quart, plein cintre ou arc brise.
//
// Refus (std::invalid_argument, categorie primitive), motif prefixe du
// terminal : repere autre que l'identite, valeur non finie ou hors de son
// domaine, face ou matiere inconnue, groupe de baies incomplet, refus de
// romanesque_wall.h, de romanesque_groin_vault.h, de RevolveSection ou de PrismMesh.
//
// ============================================================================

#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include <cgarchi/romanesque_materials.h>
#include <cgarchi/romanesque_uv.h>
#include <cgarchi/shape_grammar_core.h>
#include <cgarchi/shape_grammar_core_library.h>

class Mesh;

namespace cgarchi::shape_grammar
{

// Matiere de chaque face d'une piece, dans l'ordre de ses faces.
using FaceMatters = std::vector<romanesque::Matter>;

struct RomanPiece
{
	FaceMatters       matters;
	romanesque::UvMap uv;
	std::vector<romanesque::WallFace> roles {};   // une par face d'un mur ; vide pour les autres pieces
	// Un par sommet d'une pierre plaquee a un mur (claveau, piedroit, harpe) ; vide pour les autres. Direction dans laquelle
	// le relief d'impression avance le sommet, par metre ; nulle au dos.
	std::vector<romanesque::Point3>   lift {};
	std::size_t                       soffit = 0;   // voutain : ses premieres faces, vues d'en bas ; autant les suivent, celles du dos
};

// Declaration de la bibliotheque `roman`.
LibraryDeclaration RomanLibrary ();

// Texte de data/grammar_romanesque_church.grammar, embarque a la construction.
std::string_view RomanesqueChurchGrammarText ();

// Texte de data/grammar_romanesque_basilica.grammar, embarque a la construction.
std::string_view RomanesqueBasilicaGrammarText ();

// Texte de data/grammar_romanesque_vaulted.grammar, embarque a la construction.
std::string_view RomanesqueVaultedGrammarText ();

// Texte de data/grammar_romanesque_provence.grammar, embarque a la construction.
std::string_view RomanesqueProvenceGrammarText ();

// Grammaire `text` chargee contre un registre qui ne contient que `roman` ;
// `source` nomme le document dans les erreurs. Leve GrammarError.
std::shared_ptr<const GrammarTree> LoadRomanGrammar (std::string_view text, const std::string &source);

// Grammaire romanesque-church/v2 embarquee, chargee une fois.
std::shared_ptr<const GrammarTree> RomanesqueChurchGrammar ();

// Grammaire romanesque-basilica/v2 embarquee, chargee une fois.
std::shared_ptr<const GrammarTree> RomanesqueBasilicaGrammar ();

// Grammaire romanesque-vaulted/v2 embarquee, chargee une fois.
std::shared_ptr<const GrammarTree> RomanesqueVaultedGrammar ();

// Grammaire romanesque-provence/v2 embarquee, chargee une fois.
std::shared_ptr<const GrammarTree> RomanesqueProvenceGrammar ();

// Plages de faces et matiere des pieces de `roman` parmi `parts` ; vide si l'instance
// a un parametre `materiaux` qui vaut "non". Leve std::invalid_argument
// si une etiquette n'a pas une matiere par face. Un maillage qui melange des pieces
// de `roman` et de `tholos` recoit ses materiaux d'un seul ApplyClassMaterials, sur les
// plages et les palettes reunies : les deux palettes ont des noms communs.
std::vector<classical::ClassifiedRange> RomanMatterRanges (const Instance &instance, const std::vector<MeshPart> &parts);

// Vrai si l'instance a un parametre `materiaux` qui vaut "textures".
bool IsRomanTextured (const Instance &instance);

// Si IsRomanTextured, pose sur `mesh`, en metres et assemble des pieces `parts`, les UV des
// faces de `roman`, un carreau pour MatterTileMeters de sa matiere (UvWriter) ;
// sinon sans effet. Une mise a l'echelle ulterieure ne change pas les UV. Leve
// std::invalid_argument si une etiquette n'a pas une surface par face, ou si les
// pieces sortent du maillage.
void ApplyRomanUv (const Instance &instance, const std::vector<MeshPart> &parts, Mesh &mesh);

// Donne a `mesh`, assemble des pieces `parts` d'un puits (MeshSink::Parts, a lire
// avant MoveInto), un materiau par matiere rencontree et l'id de chaque face des
// pieces de `roman`. Les autres pieces gardent les leurs. Sans effet si l'instance
// a un parametre `materiaux` qui vaut "non" ; UV (ApplyRomanUv) et
// TexturedMatterPalette s'il vaut "textures". Leve std::invalid_argument
// (ApplyClassMaterials) si les pieces ne sont pas celles du maillage.
void ApplyRomanMaterials (const Instance &instance, const std::vector<MeshPart> &parts, Mesh &mesh);

} // namespace cgarchi::shape_grammar
