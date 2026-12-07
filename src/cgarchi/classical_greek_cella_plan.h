#pragma once

#include <cfloat>
#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

#include <cgarchi/classical_greek_cella.h>
#include <cgarchi/classical_krepis.h>
#include <cgarchi/classical_peristyle.h>

class Mesh;

namespace cgarchi
{
namespace classical
{

// ============================================================================
//  Cella grecque generalisee : plan (degres, murs lateraux, murs transversaux
//  ordonnes et leurs portes, salles, antes contre le mur)
// ============================================================================
//
// Module distinct de la cella in antis (classical_greek_cella.h), avec ses
// propres reglages et pieces. Repere du temple (classical_temple.h, D2-5) : X le long de la
// facade, Y en profondeur, facade avant en Y < 0 ; axe longitudinal en X = 0 ;
// cotes z comptees depuis le dessus du stylobate, Z = stylobateTop + z.
// Unites : celles de l'appelant. Les reglages sont des longueurs de segments,
// sans signe ; les positions signees en sont deduites (LayoutGreekCellaPlan).
//
// Plan (registre CG-1 a CG-8) :
//   - degres : n >= 1 dalles empilees, du bas vers le haut ; le degre inferieur
//     pose sur le stylobate, chacun sur le precedent ; la saillie (giron) d'un
//     degre sur le suivant est donnee en facade avant, en facade arriere et sur
//     les flancs ; le degre superieur deborde du nu exterieur des murs lateraux
//     de wallRetreat ; son dessus est le sol de toutes les salles et des porches
//     (registre PA-17 : ni sol sureleve ni seuil) ;
//   - murs lateraux, Left (X < 0) et Right (X > 0) : paralleles (PA-18), du nu
//     avant du premier mur transversal au nu arriere du dernier, du dessus du
//     degre superieur a wallTop ;
//   - murs transversaux, d'avant en arriere, entre les nus interieurs des murs
//     lateraux, du dessus du degre superieur a wallTop ; chacun plein ou perce
//     d'une porte rectangulaire centree sur l'axe (PA-15), du sol au dessous du
//     linteau ;
//   - salles : l'espace entre deux murs transversaux voisins ; leurs longueurs
//     sont donnees, sauf une, deduite de la chaine (PA-19) ;
//   - antes (facultatives) : boites dont le dos est contre le nu exterieur du
//     premier et du dernier mur transversal et contre les bouts des murs
//     lateraux (PA-27), du dessus du degre superieur a wallTop.
// Sans colonne de porche ni architrave : le plan s'arrete au dessus des murs.

// Bornes d'interface, pas des valeurs du domaine. Avec des longueurs dans
// [FLT_MIN, kKrepisMaxLength] et une krepis de LayoutKrepis, une cote de la
// disposition est une somme d'au plus 2 kCellaPlanMaxSteps
// + 2 kCellaPlanMaxCrossWalls + 2 termes bornes par kKrepisMaxLength (la cote du
// stylobate en compte au plus kKrepisMaxLowerSteps + 1) : elle reste finie en float.
constexpr std::size_t kCellaPlanMaxSteps = 64;
constexpr std::size_t kCellaPlanMaxCrossWalls = 64;
static_assert ((2 * kCellaPlanMaxSteps + 2 * kCellaPlanMaxCrossWalls + 2 + kKrepisMaxLowerSteps + 1) * kKrepisMaxLength <
                   FLT_MAX,
               "une cote de la cella generalisee doit rester finie en float");

// Saillie d'un degre sur le degre qui le surmonte.
struct CellaPlanTread
{
	double front = 0.0;   // facade avant
	double back = 0.0;    // facade arriere
	double side = 0.0;    // flancs
};

// Porte rectangulaire centree sur l'axe longitudinal (PA-15).
struct CellaPlanDoor
{
	double width = 0.0;          // baie, le long de X
	double lintelHeight = 0.0;   // dessous du linteau au-dessus du sol (dessus du degre superieur)
};

struct CellaPlanWall
{
	double thickness = 0.0;
	std::optional<CellaPlanDoor> door;   // absente : mur plein
};

// Antes en boite (PA-27), la meme forme aux deux bouts.
struct CellaPlanAntae
{
	double innerProjection = 0.0;   // debord sur le nu interieur des murs lateraux, vers l'axe
	double outerProjection = 0.0;   // saillie sur le nu exterieur des murs lateraux
	double headLength = 0.0;        // le long de Y, devant le nu exterieur du mur transversal
};

struct CellaPlanSettings
{
	std::vector<double> stepHeights;            // du bas vers le haut ; au moins un degre
	std::vector<CellaPlanTread> treads;         // stepHeights.size () - 1 : treads[k], saillie du degre k sur le degre k + 1
	double frontPteron = 0.0;                   // bord avant du stylobate -> face avant du degre inferieur
	double backPteron = 0.0;                    // bord arriere du stylobate -> face arriere du degre inferieur
	double wallRetreat = 0.0;                   // nu exterieur des murs lateraux -> bord du degre superieur
	double sideWallThickness = 0.0;
	double sideWallSpan = 0.0;                  // entre nus interieurs
	double wallTop = 0.0;                       // dessus des murs et des antes, au-dessus du stylobate
	double frontWallPosition = 0.0;             // face avant du degre inferieur -> nu avant du premier mur transversal
	double backWallPosition = 0.0;              // face arriere du degre inferieur -> nu arriere du dernier
	std::vector<CellaPlanWall> crossWalls;      // d'avant en arriere ; au moins deux
	std::vector<std::optional<double>> roomLengths;   // crossWalls.size () - 1 ; exactement une absente : deduite
	std::size_t naosRoom = 0;                   // salle exposee comme naos (CellaPlanLayout::naos)
	std::optional<CellaPlanAntae> antae;        // absentes : murs lateraux arretes au nu des murs extremes
};

// Degre place : dalle [-halfWidth, halfWidth] x [front, back] x [zBottom, zTop].
struct CellaPlanStep
{
	double halfWidth = 0.0;
	double front = 0.0, back = 0.0;
	double zBottom = 0.0, zTop = 0.0;
};

// Mur transversal place : nus avant (front) et arriere (back) ; porte de
// demi-baie doorHalfWidth, de floor a lintel, si door.
struct CellaPlanCrossWall
{
	double front = 0.0, back = 0.0;
	bool door = false;
	double doorHalfWidth = 0.0;
	double lintel = 0.0;   // cote Z absolue du dessous du linteau ; 0 sans porte
};

// Salle placee : du nu arriere d'un mur transversal (front) au nu avant du
// suivant (back).
struct CellaPlanRoom
{
	double front = 0.0, back = 0.0;
	bool deduced = false;   // longueur deduite de la chaine (PA-19)
};

// Antes placees : faces interieure (X = +-inner) et exterieure (X = +-outer) ;
// antes avant de frontFace au nu avant du premier mur, antes arriere du nu
// arriere du dernier mur a backFace.
struct CellaPlanAntaeLayout
{
	double inner = 0.0, outer = 0.0;
	double frontFace = 0.0, backFace = 0.0;
};

// Positions deduites, repere du temple, cotes Z absolues. Chaque valeur est
// celle des pieces de BuildGreekCellaPlanPieces, au bit pres.
struct CellaPlanLayout
{
	std::vector<CellaPlanStep> steps;              // du bas vers le haut
	std::vector<CellaPlanCrossWall> crossWalls;    // d'avant en arriere
	std::vector<CellaPlanRoom> rooms;              // rooms[i] entre crossWalls[i] et crossWalls[i + 1]
	std::optional<CellaPlanAntaeLayout> antae;
	// Naos : salle naosRoom et ses deux murs, dans la forme de la cella in antis
	// (inner, outer : nus des murs lateraux ; floor : dessus du degre superieur).
	CellaNaos naos;
	double stylobateTop = 0.0;
	double floor = 0.0;      // dessus du degre superieur, sol des salles et des porches
	double wallTop = 0.0;    // stylobateTop + wallTop des reglages
	double top = 0.0;        // cote la plus haute de la cella (dessus des murs)
	double halfWidth = 0.0;  // demi-largeur du degre inferieur
	double front = 0.0, back = 0.0;   // Y des faces avant (< 0) et arriere du degre inferieur
};

// Contraintes de LayoutGreekCellaPlan, refus std::invalid_argument prefixe
// "Cella : " et, sauf le premier, champ entre apostrophes
// ('cellaPlan.crossWalls[1].door.width'), dans cet ordre :
//   - krepis sans stylobate (« Cella : krepis sans stylobate », sans champ) ;
//   - forme : au moins un degre et au plus kCellaPlanMaxSteps
//     ('cellaPlan.stepHeights'), un giron de moins que de degres
//     ('cellaPlan.treads'), de deux a kCellaPlanMaxCrossWalls murs transversaux
//     ('cellaPlan.crossWalls'), une longueur de salle par intervalle entre murs
//     et exactement une absente ('cellaPlan.roomLengths'), naos parmi les
//     salles ('cellaPlan.naosRoom') ;
//   - longueur non finie, <= 0 ou hors de [FLT_MIN, kKrepisMaxLength] ;
//   - degres : face arriere du degre inferieur strictement derriere sa face
//     avant ('cellaPlan.backPteron' et 'cellaPlan.frontPteron'), degre
//     inferieur strictement dans le stylobate ('cellaPlan.wallRetreat' et
//     'cellaPlan.treads[k].side'), degre superieur non vide ('cellaPlan.treads') ;
//   - le long de Y : face des antes avant (ou premier mur) strictement derriere
//     la face avant du degre superieur ('cellaPlan.frontWallPosition'), face des
//     antes arriere (ou dernier mur) strictement devant sa face arriere
//     ('cellaPlan.backWallPosition'), salle deduite de longueur > 0
//     ('cellaPlan.roomLengths') ;
//   - cotes : dessus des murs strictement au-dessus du sol ('cellaPlan.wallTop'),
//     porte strictement entre les nus interieurs
//     ('cellaPlan.crossWalls[i].door.width'), linteau strictement sous le dessus
//     des murs ('cellaPlan.crossWalls[i].door.lintelHeight') ;
//   - antes : face interieure strictement du cote de l'axe
//     ('cellaPlan.antae.innerProjection'), face exterieure strictement dans le
//     degre superieur ('cellaPlan.antae.outerProjection'), face interieure
//     strictement au-dela des jambages d'une porte du premier ou du dernier mur
//     ('cellaPlan.antae.innerProjection').
// Les pieces de BuildGreekCellaPlanPieces et le stylobate ne se touchent alors
// que par des faces coplanaires de la liste fermee du registre (CG-8), tant que
// les cotes distinctes en double le restent en float : aucune garde ne le
// verifie (dette D-P6-12).
CellaPlanLayout LayoutGreekCellaPlan (const CellaPlanSettings &settings, const KrepisLayout &krepis);

enum class CellaPlanElement { Step, SideWall, CrossWall, Anta };

struct CellaPlanPiece
{
	CellaPlanElement element = CellaPlanElement::Step;
	PeristyleSide side = PeristyleSide::Front;   // Left ou Right (murs lateraux), Front ou Back (antes) ; Front sinon
	int index = 0;                                // degre (du bas), mur transversal (d'avant), ante (0 en X < 0) ; 0 sinon
	std::unique_ptr<Mesh> mesh;                   // repere du temple, triangles, ferme
};

// Pieces, dans cet ordre : degres du bas vers le haut, murs lateraux Left puis
// Right, murs transversaux d'avant en arriere, antes Front 0, Front 1, Back 0,
// Back 1. `layout` doit etre celui de LayoutGreekCellaPlan (aucune validation
// n'est refaite) ; les sommets sont ses valeurs, arrondies une fois en float.
// Refus std::invalid_argument « Cella : disposition vide … » si `layout` n'a
// aucun degre ou aucun mur transversal (disposition construite par defaut).
std::vector<CellaPlanPiece> BuildGreekCellaPlanPieces (const CellaPlanLayout &layout);

} // namespace classical
} // namespace cgarchi
