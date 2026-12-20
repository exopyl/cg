#pragma once

// ============================================================================
//  Rose gothique : geometrie pure de la roue rayonnante (sans grammaire)
// ============================================================================
//
// Contrat : src/cgarchi/docs/rose_grammar_contract.md (par. 2.2) et, pour la
// tete C1-P et le secteur a plusieurs anneaux, rose_zones_contract.md (par. 3.3,
// 4.2) ; registre des conventions :
// src/cgarchi/docs/gothic_rose_windows_implementation.md (C1, C1-P, C2, C5,
// C13, RC-2, RC-4, RC-5).
//
// Repere canonique : cadre de diametre 200, centre a l'origine. Les fonctions
// prennent des longueurs dans ce repere ; la mise a l'echelle reelle
// (scaleOf) se fait apres, par le consommateur.
//
// Anneaux : sens direct, sans sommet repete (le dernier sommet se relie au
// premier), en double. Chaque anneau decrit aussi ses arcs : cercle de
// construction et plage de sommets, pour mesurer la fleche et l'ecart au
// cercle sans relire la construction.
//
// Tessellation a fleche bornee (C5) : un arc de rayon r est coupe en
// angularSegmentCount(span, maxSegmentAngle (r, f)) segments (cgmath), si bien
// que la fleche de chaque segment, r (1 - cos(span / 2k)), est au plus f, a
// 2e-9 pres en relatif : angularSegmentCount arrondit le nombre de segments a
// 1e-9 relatif pres, et la fleche varie comme le carre de l'angle. Un arc de
// tete qui passe par la cle (plein cintre, lobe de tete du trilobe) prend le
// nombre pair superieur : la cle est un sommet (Dt-148).
//
// Validation : toute entree est verifiee avant le premier appel a une
// primitive (buildArch, archOutlineCcw, Arc). Un refus leve
// std::invalid_argument, dont le motif commence par "rose : " et nomme
// l'entree fautive.
//
// ============================================================================

#include <cstddef>
#include <vector>

#include <cgmath/TVector2.h>

namespace cgarchi::rose
{

constexpr double kCanonicalDiameter = 200.0;
constexpr double kCanonicalRadius   = 100.0;
// C5 : fleche maximale, en fraction du diametre, puis en unites canoniques.
constexpr double kSagittaRatio = 2e-4;
constexpr double kSagitta      = kSagittaRatio * kCanonicalDiameter;
// Au-dela, un cercle ou un arc est refuse (fleche trop petite pour son rayon).
constexpr std::size_t kMaxArcSegments = std::size_t (1) << 20;
// Largeur minimale de la corde de naissance d'une tete (celle que buildArch
// exige de ses deux pieds).
constexpr double kMinHeadWidth = 1e-12;
// C1 : rayon des lobes de la tete trilobee, en fraction du rayon R du cercle de
// tete. La construction en depend : redents en c1 + (+-R/2, R/2), lobes
// lateraux en quarts de cercle, lobe de tete en demi-cercle.
constexpr double kTrefoilLobeRatio = 0.5;
static_assert (kTrefoilLobeRatio == 0.5, "C1 : les redents et les plages d'angle des lobes supposent r = R/2");
// C1 : un lobe de rayon < kTrefoilMinLobeToMember x membre abandonne la tete
// trilobee (voir trefoilLobeFits).
constexpr double kTrefoilMinLobeToMember = 0.5;
// C13 : jeu minimal 2 (kappa - 1) r entre un lobe lateral et le lobe de tete
// pour poser le raccord (1e-12 x diametre) ; en deca, le redent est celui de la
// branche secante, sommet commun en M, a moins de 1e-12 x diametre / 2 des deux
// cercles.
constexpr double kJambJoinMinGap = 1e-12 * kCanonicalDiameter;
// C1-P : jeu admis au-dela de rayon_exterieur pour un lobe lateral (1e-12 x
// diametre).
constexpr double kJambContainmentTolerance = 1e-12 * kCanonicalDiameter;
// Decalage F1 : tolerance de position (appartenance d'un point a un arc ou a un
// segment, egalite de deux points, egalite des membres), 1e-12 x diametre.
constexpr double kOffsetTolerance = 1e-12 * kCanonicalDiameter;

// Tete d'un compartiment (C2). Round : plein cintre ; Pointed : arc brise
// equilateral ; Trefoil : trois lobes inscrits dans le plein cintre (C1).
enum class Head { Round, Pointed, Trefoil };

// Arc d'un anneau : cercle de construction (centre, rayon) et sommets
// points[(first + k) % size] pour k = 0 .. segments, tous sur ce cercle.
struct RoseArc
{
	Vector2d    center;
	double      radius   = 0.0;
	std::size_t first    = 0;
	std::size_t segments = 0;
};

struct RoseRing
{
	std::vector<Vector2d> points;
	std::vector<RoseArc>  arcs;
};

struct RoseCircle
{
	Vector2d center;
	double   radius = 0.0;
};

// Echelle diameter / 200. Refus si diameter n'est pas fini ou est <= 0.
double scaleOf (double diameter);

// Angle maximal d'un segment d'arc de rayon `radius` dont la fleche reste
// <= `sagitta` : 4 asin (sqrt (sagitta / (2 radius))), 2 pi si
// sagitta >= 2 radius. Refus si radius ou sagitta n'est pas fini ou est <= 0.
double maxSegmentAngle (double radius, double sagitta);

// Nombre de sommets d'un cercle (RC-2) : le plus petit multiple de `multiple`
// au moins egal a max (3, angularSegmentCount (2 pi, maxSegmentAngle (radius,
// sagitta))). Refus si multiple < 1, si les entrees de maxSegmentAngle sont
// refusees, ou au-dela de kMaxArcSegments.
std::size_t circleVertexCount (double radius, int multiple, double sagitta = kSagitta);

// Cercle centre a l'origine (RC-2) : circleVertexCount sommets, sommet i a
// l'angle phaseDeg + 360 i / N degres. Un seul arc, de N segments a partir du
// sommet 0. Refus si phaseDeg n'est pas fini.
RoseRing circleRing (double radius, int multiple, double phaseDeg, double sagitta = kSagitta);

// Cercle de tete du plein cintre de compartment (Round ou Trefoil) : centre
// (0, ys), rayon h (ys), avec les notations de compartment. Memes refus que
// compartment, dans le meme ordre.
RoseCircle roundHeadCircle (int n, double innerRadius, double outerRadius, double memberWidth,
                            double sagitta = kSagitta);

// Rayon des lobes de la tete trilobee : kTrefoilLobeRatio x le rayon de
// roundHeadCircle. Memes refus.
double trefoilLobeRadius (int n, double innerRadius, double outerRadius, double memberWidth,
                          double sagitta = kSagitta);

// Regle de chute de C1 : vrai si un lobe de rayon lobeRadius est garde pour un
// membre de largeur memberWidth, soit lobeRadius >= kTrefoilMinLobeToMember x
// memberWidth (egalite comprise).
bool trefoilLobeFits (double lobeRadius, double memberWidth);

// Compartiment radial (C2) d'une couronne de n, dans le repere local d'axe +Y
// (RC-4), symetrique par rapport a cet axe. Avec alpha = 180 / n degres :
//   - flancs : droites paralleles aux rayons a +-alpha de l'axe, decalees de
//     memberWidth / 2 vers l'axe ; demi-largeur h (y) = y tan alpha -
//     memberWidth / (2 cos alpha) ;
//   - fond : arc du cercle innerRadius centre a l'origine, entre les flancs ;
//   - tete : sur la corde de naissance y = ys, cle a outerRadius ; Round :
//     demi-cercle de rayon h (ys), ys + h (ys) = outerRadius ; Pointed :
//     buildArch d'exces 1 sur les naissances, ys + sqrt (3) h (ys) =
//     outerRadius ; Trefoil (C1) : le cercle de tete du plein cintre, de rayon
//     R = h (ys), porte trois lobes de rayon r = kTrefoilLobeRatio R, centres
//     (+-(R - r), ys) et (0, ys + R - r), chacun tangent interieurement au
//     cercle de tete (en une naissance ou a la cle) ; lobe droit de 0 a 90
//     degres, lobe de tete de 0 a 180, lobe gauche de 90 a 180, autour de leur
//     centre ; redents aux intersections exterieures des lobes, sommets
//     calcules en (+-R/2, ys + R/2), ou les lobes se coupent a angle droit.
//     La tete est construite quelle que soit la regle de chute
//     (trefoilLobeFits), qui revient a l'appelant.
// Un arc de tete qui passe par la cle (plein cintre, lobe de tete) a un nombre
// pair de segments : la cle est un sommet.
// Sommets : coin bas droit, tete (naissance droite, cle, naissance gauche),
// fond de gauche a droite. Arcs : la tete (un arc en plein cintre, deux en arc
// brise, droit puis gauche ; trois en trilobe, droit, tete, gauche), puis le
// fond.
// Refus, dans cet ordre : n < 3 ; une longueur non finie ; innerRadius <= 0 ;
// outerRadius <= innerRadius ; memberWidth < 0 ; sagitta refusee par
// maxSegmentAngle ; flancs sans largeur au rayon interieur
// (sin alpha <= memberWidth / (2 innerRadius)) ; naissance au plus a la hauteur
// du fond ; corde de naissance 2 h (ys) < kMinHeadWidth.
RoseRing compartment (Head head, int n, double innerRadius, double outerRadius, double memberWidth,
                      double sagitta = kSagitta);

// C1-P (rose_zones_contract.md, par. 4.2) : rapports des lobes de la tete
// trilobee a piedroits. lobe : rho = r / W, rayon des lobes rapporte a la
// demi-largeur W de la tete a la naissance ; overlap : kappa = d / 2r, distance
// des centres d'un lobe lateral et du lobe de tete rapportee a deux rayons.
struct JambTrefoil
{
	double lobe    = 0.0;
	double overlap = 0.0;
};

// Construction de la tete C1-P dans le repere local d'axe +Y, alpha = 180 / n
// degres, m = memberWidth :
//   - naissance a y_n, W = h (y_n) = y_n tan alpha - m / (2 cos alpha) ;
//     r = rho W ;
//   - lobes lateraux de centres (+-x_l, y_n), x_l = W - r / cos alpha, tangents
//     aux flancs ;
//   - lobe de tete de centre (0, y_0), y_0 = outerRadius - r : cle a
//     outerRadius ;
//   - |c_0 - c_+-| = 2 kappa r, d'ou la forme close
//     y_n (1 + K tan alpha) = outerRadius + K m / (2 cos alpha),
//     K = sqrt ((2 kappa rho)^2 - (1 - rho / cos alpha)^2) + rho.
struct JambTrefoilHead
{
	double springing = 0.0;   // y_n
	double halfWidth = 0.0;   // W
	double radius    = 0.0;   // r
	double lateralX  = 0.0;   // x_l
	double headY     = 0.0;   // y_0
};

// Tete C1-P du compartiment (n, innerRadius, outerRadius, memberWidth).
// Refus, dans cet ordre : ceux de compartment jusqu'aux flancs compris ;
// lobe ou overlap non fini ; lobe <= 0 ; overlap <= 0 ;
// lobe (2 overlap + 1 / cos alpha) <= 1 (lobe de tete sous les lobes
// lateraux) ; lobe >= cos alpha / (1 + cos alpha) (lobes lateraux secants) ;
// naissance au plus a la hauteur du fond ; corde de naissance
// 2 W < kMinHeadWidth ; point de tangence au flanc au plus a la hauteur du
// fond ; lobe lateral hors du cercle rayon_exterieur, |c+-| + r >
// outerRadius + kJambContainmentTolerance ; contour de tete (lobes et raccords
// C13 de jambTrefoilCompartment) a une distance de l'origine < innerRadius.
// Les deux conditions de domaine sur lobe sont necessaires, pas suffisantes :
// les deux derniers refus bornent le domaine admis.
JambTrefoilHead jambTrefoilHead (int n, double innerRadius, double outerRadius, double memberWidth,
                                 const JambTrefoil &lobes, double sagitta = kSagitta);

// Compartiment C2 a tete C1-P (trilobee_piedroits). Flanc droit du coin bas
// jusqu'au point de tangence T+ = c+ + r (cos alpha, -sin alpha) ; lobe
// lateral droit de T+ au redent droit ; lobe de tete du redent droit au redent
// gauche par la cle (nombre pair de segments : la cle est un sommet) ; lobe
// lateral gauche, image miroir du droit, jusqu'a T- ; flanc gauche ; fond.
// Redents (C13) :
//   - overlap <= 1 : intersection exterieure des deux lobes, sommet commun des
//     deux arcs ; a overlap = 1, point de contact, redent d'angle nul ; de meme
//     pour overlap > 1 si le jeu 2 (overlap - 1) r est < kJambJoinMinGap :
//     sommet commun en M, a (overlap - 1) r des deux cercles ;
//   - overlap > 1 et 2 (overlap - 1) r >= kJambJoinMinGap : sommet au
//     milieu M de [c+, c0] ; chaque lobe s'arrete a
//     son point de contact avec la tangente menee de M (cote exterieur) et se
//     raccorde a M par ce segment de tangente ; angle du redent
//     180 - 2 asin (1 / overlap) degres.
// Arcs : lobe lateral droit, lobe de tete, lobe lateral gauche, puis le fond.
// La tete est construite quelle que soit la regle de chute (trefoilLobeFits,
// sur radius), qui revient a l'appelant. Memes refus que jambTrefoilHead.
RoseRing jambTrefoilCompartment (int n, double innerRadius, double outerRadius, double memberWidth,
                                 const JambTrefoil &lobes, double sagitta = kSagitta);

// Secteur (objet rose.secteur) : anneaux construits sur l'axe +Y, poses
// ensemble ; un compartiment en a un, une paire exterieure et ses ecoincons
// deux chacun.
struct RoseSector
{
	std::vector<RoseRing> rings;
};

// Tete d'un compartiment : C2 (head : plein cintre, arc brise, trilobe C1) ou,
// si jambs, C1-P (lobes ; head est alors ignore).
struct HeadShape
{
	Head        head  = Head::Round;
	bool        jambs = false;
	JambTrefoil lobes;
};

// Compartiment d'une couronne de `count` : tete, rayons du fond et de la cle,
// largeur du membre (notations de compartment).
struct CompartmentShape
{
	HeadShape head;
	int       count       = 0;
	double    innerRadius = 0.0;
	double    outerRadius = 0.0;
	double    memberWidth = 0.0;
};

// compartment, ou jambTrefoilCompartment si shape.head.jambs ; memes refus.
RoseRing compartment (const CompartmentShape &shape, double sagitta = kSagitta);

// Rayon des lobes de la tete d'un compartiment de n sans fond (cle a
// outerRadius) : kTrefoilLobeRatio R pour Trefoil (R : rayon du plein cintre),
// rho W pour C1-P, 0 pour Round et Pointed. Sert a la regle de chute
// (trefoilLobeFits) d'une tete posee sur un fond qui n'est pas un arc (F1).
// Refus : ceux de la tete, sans ceux qui portent sur le fond (n < 3 ; longueur
// non finie ; rayon_exterieur <= 0 ; membre < 0 ; domaine de C1-P ; corde de
// naissance < kMinHeadWidth ; RF-17).
double headLobeRadius (const HeadShape &head, int n, double outerRadius, double memberWidth);

// Paire exterieure a fond decale (F1 ; rose_zones_contract.md, par. 4.3),
// dans le repere de l'axe du compartiment interieur `inner` (+Y). Deux
// anneaux, droit puis gauche, symetriques l'un de l'autre par rapport a +Y :
//   - le compartiment droit a pour axe -180 / outerCount degres ; ses flancs
//     sont ceux d'un compartiment C2 de outerCount, membre memberWidth : le
//     flanc commun x = memberWidth / 2 (colonnette sur l'axe de `inner`) et le
//     flanc qui prolonge le flanc droit de `inner` ;
//   - tete outerHead, cle a outerRadius, construite comme compartment ;
//   - fond : decalage de largeur `arcature` de la moitie droite du contour de
//     tete de `inner`, analytique : arcs concentriques (rayon + arcature),
//     segments C13 decales le long de leur normale, coupe au redent par
//     l'intersection des deux decalages (un decalage de segment ou d'arc que
//     l'intersection depasse disparait) ; arc brise prolonge jusqu'a l'axe
//     (onglet a la pointe). Le fond va du flanc commun au flanc droit ; chacun
//     le coupe une fois. Sur un arc du fond, la distance a la tete de `inner`
//     est arcature, normale a l'arc, la ou le pied de la normale tombe dans
//     l'arc de tete ; sur le prolongement de l'onglet, elle est la distance a
//     la pointe, plus grande.
// Arcs de chaque anneau : ceux de la tete, puis ceux du fond.
// Refus, dans cet ordre : ceux de compartment pour `inner` ; outerCount
// different de 2 inner.count ; arcature, outerRadius ou memberWidth non fini ;
// arcature <= 0 ; memberWidth different de inner.memberWidth (a 1e-12 x
// diametre) ; ceux de headLobeRadius pour la tete exterieure ; redent sans
// intersection des decalages ; flanc qui ne coupe pas le fond une fois
// exactement, ou coupe dans le mauvais ordre ; fond sans piece plus longue que
// kOffsetTolerance entre les deux flancs ; fond au niveau des tetes exterieures
// (point du fond a une distance de l'origine >= celle du point de tete le plus
// proche).
RoseSector offsetPair (const CompartmentShape &inner, const HeadShape &outerHead, int outerCount, double outerRadius,
                       double memberWidth, double arcature, double sagitta = kSagitta);

// Ecoincons d'une paire exterieure (rose_zones_contract.md, par. 4.4), dans le
// repere de l'axe de la paire : deux vides, sur l'axe puis a
// +360 / outerCount degres, au-dessus de la colonnette qui separe deux
// compartiments exterieurs (tete outerHead, cle outerRadius, membre
// memberWidth). Chacun est symetrique par rapport a l'axe de sa colonnette et
// borne par les deux tetes voisines dilatees de spandrelMember (decalage
// analytique, comme offsetPair), qui se rejoignent sur cet axe, et par l'arc
// du cercle spandrelRadius centre a l'origine.
// Aucun anneau (vide vide) si les tetes dilatees se rejoignent a une distance
// de l'origine >= spandrelRadius, ou si la tete dilatee n'a, de leur point de
// jonction au cercle, aucune piece plus longue que kOffsetTolerance.
// Refus, dans cet ordre : ceux de headLobeRadius ; spandrelRadius ou
// spandrelMember non fini ; spandrelRadius <= 0 ; spandrelMember < 0 ;
// spandrelMember <= memberWidth / 2 (les tetes dilatees ne se rejoignent pas
// au-dessus de la colonnette) ; redent sans intersection des decalages ; tete
// dilatee qui ne coupe pas l'axe de la colonnette ; tete dilatee qui n'atteint
// pas le cercle spandrelRadius ; axe de la colonnette coupe plus d'une fois
// sous le cercle.
RoseSector pairSpandrels (const HeadShape &outerHead, int outerCount, double outerRadius, double memberWidth,
                          double spandrelRadius, double spandrelMember, double sagitta = kSagitta);

// Rotation de `ring` autour de l'origine de angleDeg degres, sens direct :
// psi = fmod (angleDeg, 360), converti par pi / 180 ; sommets et centres
// d'arcs tournes par la meme formule, en double. Refus si angleDeg n'est pas
// fini.
RoseRing rotated (const RoseRing &ring, double angleDeg);

// Pose d'un secteur construit sur l'axe +Y, son axe porte a axisDeg degres
// (RC-1, RC-5) : rotated (sector, axisDeg - 90).
RoseRing posed (const RoseRing &sector, double axisDeg);

// Pose de chaque anneau du secteur, dans l'ordre. Refus, dans cet ordre, si
// axisDeg n'est pas fini, si le secteur n'a aucun anneau, ou si un anneau a
// moins de 3 sommets.
RoseSector posed (const RoseSector &sector, double axisDeg);

} // namespace cgarchi::rose
