#pragma once

#include <memory>
#include <vector>

#include <cgarchi/classical_greek_entablature.h>
#include <cgarchi/classical_greek_pediment.h>
#include <cgarchi/classical_peristyle.h>

class Mesh;

namespace cgarchi
{
namespace classical
{

// ============================================================================
//  Couverture du temple grec : sima rampante
// ============================================================================
//
// Sur chaque facade, Front (Y < 0) puis Back, une sima en Lambda posee sur le
// haut de la corniche rampante du fronton (classical_greek_pediment.h).
// Conventions (registre PE7, PA-61 a PA-63, CG-23,
// classical_orders_implementation.md section 10.15) : section vraie polygonale
// donnee au-dessus du haut de la corniche rampante (h = T), balayee
// parallelement a la pente, onglet au faite sans couvercle (comme PE1) ; lit
// (premiere arete, h = 0) sur le dessus plat de la corniche rampante ; dos
// (u = 0) dans le plan du tympan ; bout en coupe verticale au plan x = +-xTop,
// xTop le pied du haut de la corniche rampante : la face de bout est l'image
// affine de la section (y = |y| du sommet, z = zBase + h s) ; ni bloc d'angle,
// ni tete de lion, ni retour le long du flanc.
struct GreekSimaSettings
{
	std::vector<RingSectionPoint> section;   // section vraie, sens direct : u depuis le nu du tympan vers
	                                         // l'exterieur, z = h normale a la pente depuis le lit ;
	                                         // premier sommet (0, 0), second (u_1, 0), dernier (0, h > 0)
	double projection = 0.0;                 // plus grand u de la section
};

// Valide d'abord l'entablement et le fronton (ValidateGreekPedimentSettings,
// exceptions "Entablement : " et "Fronton : " remontees telles quelles), puis
// leve std::invalid_argument, message prefixe "Sima : " et champ entre
// apostrophes, dans cet ordre :
//   - 'roof.sima.section' : moins de 3 sommets ; un sommet non fini
//     ('roof.sima.section[k]') ; premier sommet different de (0, 0) ; second
//     sommet de h non nul ou d'u <= 0 ; dernier sommet d'u non nul ou de
//     h <= 0 ; un autre sommet d'u <= 0 ou de h <= 0 ; deux sommets consecutifs
//     egaux (le dernier et le premier compris) ; polygone non simple (un
//     polygone simple qui tient ces regles est de sens direct) ;
//   - 'roof.sima.section' si le lit depasse le dessus plat de la corniche
//     rampante : u du second sommet au-dela de l'avant-dernier sommet de
//     pediment.rakingSection, ou toute avance si celui-ci n'est pas a h = T ;
//   - 'roof.sima.projection' non fini, ou different du plus grand u de la
//     section.
void ValidateGreekSimaSettings (const GreekSimaSettings &sima, const GreekPedimentSettings &pediment,
                                const GreekEntablatureSettings &entablature);

// Les deux simas, Front puis Back, apres une seule validation (entablement,
// fronton, sima) et les gardes du maillage du fronton. Lambda : 3n sommets,
// 6n - 4 triangles, n les sommets de la section : faite, puis bout droit
// (x = +xTop), puis bout gauche. Sommets du lit partages au bit pres avec le
// haut de la corniche rampante (memes expressions du repere) ; bas de la face
// de bout sur z = zBase. Refus en plus, std::invalid_argument prefixe
// "Sima : " : un sommet de h > 0 confondu en float avec le plan du lit, au
// faite ou au bout ('roof.sima.section[k]') ; puis deux sommets voisins de la
// section confondus en float au faite ou au bout.
std::vector<std::unique_ptr<Mesh>> BuildGreekSimaPieceMeshes (const GreekSimaSettings &sima,
                                                              const GreekPedimentSettings &pediment,
                                                              const GreekEntablatureSettings &entablature,
                                                              const PeristyleLayout &peristyle, double zFoot);

// ============================================================================
//  Couverture du temple grec : couche des pans et couvre-joints
// ============================================================================
//
// Conventions (registre PE9, PA-64 a PA-67, PA-70 a PA-72, CG-24,
// classical_orders_implementation.md section 10.15) : sur chaque pan du comble
// (classical_greek_pediment.h), une couche d'epaisseur tileThickness normale au
// pan, de x = 0 (onglet au faite) a x = +-xTop (coupe verticale), et de
// y = -yT a y = yT, yT = halfDepth + tympanumFace, le plan du tympan et du
// dos de la sima ; tuiles une a une omises. Rangs de tuiles au pas
// p = antefixIntervals a / tileRows, a = flankSpacing / 4 l'intervalle des
// antefixes, un par mutule (mutules au droit de chaque triglyphe et de chaque
// metope, deux triglyphes par travee courante) ; rowCount rangs centres sur le
// flanc, joints en Y_k = (k - rowCount / 2) p. Un couvre-joint par joint
// interieur, k = 1 .. rowCount - 1, aucun aux deux joints de bout ; large si
// k - rowCount / 2 est multiple de wideCoverEvery (le joint du milieu l'est),
// etroit sinon. Section en triangle : dessous plat, de largeur coverWidth (ou
// wideCoverWidth), centre sur le joint, pose sur le dessus de la couche ;
// sommet a coverHeight (ou wideCoverHeight) au-dessus, normale au pan. Chaque
// couvre-joint est une piece pliee au faite, d'un egout a l'autre : trois
// anneaux, x = -xTop, 0, +xTop, bouts en coupe verticale.
struct GreekRoofTileSettings
{
	double tileThickness = 0.0;                          // epaisseur de la couche, normale au pan
	int    rowCount = 0;                                 // rangs de tuiles par flanc, pair
	int    tileRows = 0;                                 // tileRows rangs de tuiles pour ...
	int    antefixIntervals = 0;                         // ... antefixIntervals intervalles d'antefixes
	double coverWidth = 0.0, coverHeight = 0.0;          // couvre-joint etroit : base, hauteur normale au pan
	double wideCoverWidth = 0.0, wideCoverHeight = 0.0;  // couvre-joint large
	int    wideCoverEvery = 0;                           // un joint large sur wideCoverEvery
};

// Borne d'interface, pas une valeur du domaine : rowCount, tileRows,
// antefixIntervals et wideCoverEvery au plus.
constexpr int kRoofTileMaxCount = 4096;

// Valide d'abord l'entablement et le fronton (exceptions "Entablement : " et
// "Fronton : " remontees telles quelles), puis leve std::invalid_argument,
// message prefixe "Couverture : " et champ entre apostrophes, dans cet ordre :
//   - 'roof.tiles.tileThickness' non fini ou <= 0 ;
//   - 'roof.tiles.rowCount' hors de [2, kRoofTileMaxCount] ou impair ;
//   - 'roof.tiles.tileRows', 'roof.tiles.antefixIntervals' hors de
//     [1, kRoofTileMaxCount] ;
//   - 'roof.tiles.coverWidth', 'roof.tiles.coverHeight',
//     'roof.tiles.wideCoverWidth', 'roof.tiles.wideCoverHeight' non finis ou
//     <= 0 ;
//   - 'roof.tiles.wideCoverEvery' hors de [1, kRoofTileMaxCount] ;
//   - 'roof.tiles.coverWidth' ou 'roof.tiles.wideCoverWidth' (le plus large ;
//     coverWidth a egalite) au moins egal au pas p : deux couvre-joints voisins
//     se touchent ;
//   - 'roof.tiles.rowCount' si rowCount p > 2 yT : les rangs passent le plan
//     du tympan.
// Le couvre-joint le plus proche d'un bout reste alors en dedans de yT.
void ValidateGreekRoofTileSettings (const GreekRoofTileSettings &tiles, const GreekPedimentSettings &pediment,
                                    const GreekEntablatureSettings &entablature, const PeristyleLayout &peristyle);

// Les pieces de la couverture, apres une seule validation : couche du pan
// droit (x > 0), couche du pan gauche, boites de 8 sommets et 12 triangles ;
// puis les rowCount - 1 couvre-joints par Y croissants, 9 sommets et 14
// triangles chacun. Dessous de la couche sur le pan du comble, aux sommets
// (0, +-yT, faite) et (+-xTop, +-yT, zBase) memes doubles que le comble ;
// dessus a t s plus haut, s = hypot (r, 1) / r ; dessous des couvre-joints sur
// les memes doubles que le dessus de la couche. Refus en plus,
// std::invalid_argument prefixe "Couverture : ", sur les valeurs arrondies en
// float : dessus de la couche confondu avec son dessous, au faite ou au pied
// ('roof.tiles.tileThickness') ; sommet d'un couvre-joint confondu avec son
// dessous ('roof.tiles.coverHeight' ou 'roof.tiles.wideCoverHeight') ; les deux
// bords du dessous d'un couvre-joint confondus, ou un bord confondu avec son
// axe ('roof.tiles.coverWidth' ou 'roof.tiles.wideCoverWidth', celle du
// couvre-joint) ; deux couvre-joints voisins dont les bords en regard se
// confondent ou se croisent ('roof.tiles.coverWidth' ou
// 'roof.tiles.wideCoverWidth', le plus large des deux, coverWidth a egalite).
std::vector<std::unique_ptr<Mesh>> BuildGreekRoofTilePieceMeshes (const GreekRoofTileSettings &tiles,
                                                                  const GreekPedimentSettings &pediment,
                                                                  const GreekEntablatureSettings &entablature,
                                                                  const PeristyleLayout &peristyle, double zFoot);

// ============================================================================
//  Egout du temple grec : bande d'egout et antefixes
// ============================================================================
//
// Conventions (registre PA-73 a PA-75, PE10, CG-25) : sur chaque flanc, une
// bande d'egout, prisme le long de Y de y = -yT a y = yT, de section a 5
// sommets dans (x, z) : face verticale de hauteur `face` dans le plan X_e
// (avant du dessus de l'anneau, halfWidth + saillie du couronnement), dessous
// sur le dessus de l'anneau (z = zBase) de X_e a xTop puis sur le pan du comble
// jusqu'au dos, a la profondeur d = (back - face) r depuis X_e, dessus parallele
// au pan. `back` ne sert qu'a d ; `rebate` est un controle. Pente du pan et du
// dessus : (ridge - zBase) / xTop, celle du comble. Avec la bande, la couche et
// les couvre-joints s'arretent au dos, x = +-(X_e - d) (BuildGreekRoofTilePieceMeshes
// avec `eaves`). Antefixes : n = rowCount antefixIntervals / tileRows
// intervalles d'antefixes de flankSpacing / 4, centres ; les n - 1 antefixes
// interieurs, Y_j = j flankSpacing / 4, |j| < n / 2, ceux des bouts omis. Chaque
// antefixe est une boite de antefixPlinthWidth en Y sur antefixDepth en X, face
// dans le plan X_e, dessous sur le dessus de la bande, dessus horizontal a
// antefixHeight au-dessus du bord avant ; antefixPlinthHeight est un controle.
struct GreekRoofEavesSettings
{
	double face = 0.0;                 // hauteur de la face de la tuile d'egout
	double back = 0.0;                 // epaisseur au dos du trapeze de [Or] : donne la profondeur
	double rebate = 0.0;               // profondeur de la feuillure : controle
	double antefixHeight = 0.0;        // hauteur de l'antefixe, au bord avant
	double antefixPlinthWidth = 0.0;   // largeur (Y)
	double antefixPlinthHeight = 0.0;  // hauteur de la plinthe : controle
	double antefixDepth = 0.0;         // epaisseur a la base (X)
};

// Valide d'abord l'entablement, le fronton et la couverture des pans
// (exceptions "Entablement : ", "Fronton : " et "Couverture : " remontees telles
// quelles), puis leve std::invalid_argument, message prefixe "Egout : " et champ
// entre apostrophes, dans cet ordre :
//   - 'roof.eaves.face', 'roof.eaves.back', 'roof.eaves.rebate',
//     'roof.eaves.antefixHeight', 'roof.eaves.antefixPlinthWidth',
//     'roof.eaves.antefixPlinthHeight', 'roof.eaves.antefixDepth' non finis ou
//     <= 0 ;
//   - 'roof.eaves.back' si back <= face ;
//   - 'roof.eaves.rebate' si rebate >= back ;
//   - 'roof.eaves.antefixPlinthHeight' si >= antefixHeight ;
//   - 'roof.eaves.back' si le dos de la bande n'est pas en dedans de xTop
//     (d <= X_e - xTop), ou pas en dehors du faite (d >= X_e) ;
//   - 'roof.eaves.antefixDepth' si antefixDepth >= d ;
//   - 'roof.eaves.antefixHeight' si antefixHeight <= la montee du dessus de la
//     bande sous l'antefixe (antefixDepth / rakingRun) ;
//   - 'roof.tiles.rowCount' (prefixe "Couverture : ") si rowCount
//     antefixIntervals n'est pas un multiple de 2 tileRows (pas d'antefixe dans
//     l'axe du flanc) ;
//   - 'roof.tiles.antefixIntervals' (prefixe "Couverture : ") si
//     n = rowCount antefixIntervals / tileRows > kRoofTileMaxCount : la borne
//     limite le nombre d'antefixes (n - 1 par flanc) ; rowCount x pas <= 2 yT
//     borne n flankSpacing / 4, pas n ;
//   - 'roof.eaves.antefixPlinthWidth' si >= flankSpacing / 4 (deux antefixes
//     voisins se touchent). L'antefixe le plus proche d'un bout reste alors en
//     dedans du plan du tympan : n flankSpacing / 4 = rowCount x pas <= 2 yT.
void ValidateGreekRoofEavesSettings (const GreekRoofEavesSettings &eaves, const GreekRoofTileSettings &tiles,
                                     const GreekPedimentSettings &pediment,
                                     const GreekEntablatureSettings &entablature, const PeristyleLayout &peristyle);

// Les pieces de l'egout, apres une seule validation : bande du flanc droit
// (x > 0), bande du flanc gauche, prismes de 10 sommets et 16 triangles ; puis
// les antefixes du flanc droit par Y croissants, puis ceux du flanc gauche,
// boites de 8 sommets et 12 triangles. Sommets de la bande en xTop aux doubles
// du pied du comble ; dos de la bande, en bas, aux doubles du pied de la couche
// coupee : un seul calcul du dos les donne aux deux. Refus en plus,
// std::invalid_argument prefixe "Egout : ", sur les valeurs arrondies en
// float, dans cet ordre : dos de la bande confondu avec xTop, puis bas du dos
// confondu avec le dessus de l'anneau (zBase), puis dessus du dos avec son
// dessous ('roof.eaves.back', un message par cas) ; dessus de la face avec son dessous
// ('roof.eaves.face') ; dessus de l'antefixe avec son dessous, a l'avant ou au
// dos ('roof.eaves.antefixHeight') ; dos de l'antefixe confondu avec sa face
// ('roof.eaves.antefixDepth') ; bords d'un antefixe confondus, ou deux
// antefixes voisins au contact ('roof.eaves.antefixPlinthWidth') ; xTop
// confondu avec X_e (sans champ : la bande n'a pas d'assise sur l'anneau). Pour
// n = 2, un antefixe par flanc, dans l'axe (Y = 0).
std::vector<std::unique_ptr<Mesh>> BuildGreekRoofEavesPieceMeshes (const GreekRoofEavesSettings &eaves,
                                                                   const GreekRoofTileSettings &tiles,
                                                                   const GreekPedimentSettings &pediment,
                                                                   const GreekEntablatureSettings &entablature,
                                                                   const PeristyleLayout &peristyle, double zFoot);

// Couverture des pans coupee au dos de la bande d'egout `eaves` (PA-74) :
// memes pieces, refus et ordre que BuildGreekRoofTilePieceMeshes, pied de la
// couche et des couvre-joints en x = +-(X_e - d), sur le pan ; valide aussi
// l'egout, et refuse ('roof.eaves.back', prefixe "Egout : ") un dos confondu
// avec xTop, ou dont le bas est confondu avec le dessus de l'anneau (zBase),
// une fois arrondi en float, avec les messages de BuildGreekRoofEavesPieceMeshes.
std::vector<std::unique_ptr<Mesh>> BuildGreekRoofTilePieceMeshes (const GreekRoofTileSettings &tiles,
                                                                  const GreekRoofEavesSettings &eaves,
                                                                  const GreekPedimentSettings &pediment,
                                                                  const GreekEntablatureSettings &entablature,
                                                                  const PeristyleLayout &peristyle, double zFoot);

} // namespace classical
} // namespace cgarchi
