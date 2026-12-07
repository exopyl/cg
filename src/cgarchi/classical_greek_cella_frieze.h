#pragma once

#include <cfloat>
#include <cstddef>
#include <memory>
#include <vector>

#include <cgarchi/classical_greek_cella_plan.h>
#include <cgarchi/classical_greek_prostyle_porches.h>
#include <cgarchi/classical_krepis.h>
#include <cgarchi/classical_peristyle.h>

class Mesh;

namespace cgarchi
{
namespace classical
{

// ============================================================================
//  Frise continue de la cella generalisee : assise d'architrave des murs
//  longs, frise et thranos sur le pourtour (porches et flancs)
// ============================================================================
//
// Pose sur une disposition de LayoutGreekCellaPlan a antes et sur celle de
// LayoutGreekProstylePorches du meme plan. Repere et unites de
// classical_greek_cella_plan.h. Les reglages sont des hauteurs, sans signe ;
// les cotes en sont deduites (LayoutGreekCellaFrieze). Les champs des refus
// sont ceux de l'objet 'prostylePorches.frieze' du format (decision P7-1,
// registre CG-16).
//
// Trois assises, du bas vers le haut (registre CG-16) :
//   - assise d'architrave des murs longs : sur chaque mur lateral, aux nus du
//     mur, du bout des retours de l'architrave avant (front.returnEnd) a celui
//     des retours arriere, du dessus des murs au dessus de l'architrave des
//     porches (PA-31) ;
//   - frise : sur la poutre de facade et les retours de chaque porche, a leur
//     empreinte, et sur chaque assise des murs, a la sienne (PA-30, PA-32 : le
//     nu de la frise est celui de son support, ressaut en Y = returnEnd) ;
//   - thranos : sur chaque piece de frise, a son empreinte (PA-33).
// Murs transversaux eleves (PA-42) : chaque mur transversal du plan est
// prolonge par une boite pleine, entre les nus interieurs des murs lateraux
// et a ses nus avant et arriere, du dessus des murs au dessus du thranos. Le
// plan refuse un linteau a hauteur du dessus des murs ou plus haut : au-dessus
// de ce dessus, aucun mur n'a de baie.

// Une cote de la frise ajoute au plus deux hauteurs (frise, thranos) a une cote
// des porches : elle reste finie en float.
static_assert ((2 * kCellaPlanMaxSteps + 2 * kCellaPlanMaxCrossWalls + 2 + kKrepisMaxLowerSteps + 1 +
                kProstylePorchMaxColumns + 2 + 2) * kKrepisMaxLength <
                  FLT_MAX,
              "une cote de la frise de la cella doit rester finie en float");

// wallArchitraveHeight est controle, pas lu pour les cotes (PA-31) : l'assise
// va du dessus des murs au dessus de l'architrave des porches, et la hauteur
// reglee doit y conduire en float (refus sinon).
struct CellaFriezeSettings
{
	double wallArchitraveHeight = 0.0;   // assise des murs longs
	double friezeHeight = 0.0;
	double thranosHeight = 0.0;
};

// Empreinte d'un porche, celle de son architrave en PI : faces de la poutre de
// facade (outer cote exterieur, inner cote cella), bout des retours.
struct CellaFriezePorch
{
	double outer = 0.0, inner = 0.0;
	double returnEnd = 0.0;
};

// Mur transversal eleve : nus avant (front) et arriere (back) du mur du plan.
struct CellaFriezeCrossWall
{
	double front = 0.0, back = 0.0;
};

// Positions deduites, repere du temple, cotes Z absolues. Chaque valeur est
// celle des pieces de BuildGreekCellaFriezePieces, au bit pres.
struct CellaFriezeLayout
{
	CellaFriezePorch front, back;
	double returnInner = 0.0, returnOuter = 0.0;   // X des retours : +-faces des antes
	double wallInner = 0.0, wallOuter = 0.0;       // X des pieces des flancs : +-nus des murs lateraux
	double wallTop = 0.0;         // dessous de l'assise des murs : dessus des murs du plan
	double architraveTop = 0.0;   // dessus de l'assise et de l'architrave des porches (top des porches), dessous de la frise
	double friezeTop = 0.0;       // dessus de la frise, dessous du thranos
	double top = 0.0;             // dessus du thranos, dessus des murs transversaux eleves
	std::vector<CellaFriezeCrossWall> crossWalls;   // ceux du plan, d'avant en arriere
};

// Contraintes de LayoutGreekCellaFrieze, refus std::invalid_argument prefixe
// "Cella : " et, sauf les trois premiers, champ entre apostrophes
// ('prostylePorches.frieze.friezeHeight'), dans cet ordre :
//   - disposition du plan vide (« Cella : disposition vide … ») ; porches
//     vides (« Cella : porches vides … ») ; porches d'une autre disposition du
//     plan (« Cella : porches prostyles d'une autre disposition … ») : plan
//     sans antes ; bouts des retours differents des nus des murs extremes ;
//     faces des retours differentes de celles des antes ; pied de l'architrave
//     different en float du dessus des murs ; dos d'une poutre de facade au
//     contact des antes ou au-dela (avant : front.inner < antae.frontFace ;
//     arriere : back.inner > antae.backFace) ; pied d'une colonne ailleurs
//     que sur le sol du plan ;
//   - hauteur non finie, <= 0 ou hors de [FLT_MIN, kKrepisMaxLength] ;
//   - dessus de l'assise des murs (dessus des murs + wallArchitraveHeight, en
//     double puis arrondi en float) different en float du dessus de
//     l'architrave des porches ('prostylePorches.frieze.wallArchitraveHeight').
// Les pieces de BuildGreekCellaFriezePieces, celles des porches et celles du
// plan ne se touchent alors que par des faces coplanaires de la liste fermee du
// registre (CG-16), tant que chaque hauteur reste visible en float a sa cote
// (aucune garde ne le verifie : dette D-P6-12, etendue a la frise).
CellaFriezeLayout LayoutGreekCellaFrieze (const CellaFriezeSettings &settings, const CellaPlanLayout &plan,
                                          const ProstylePorchesLayout &porches);

enum class CellaFriezeCourse { WallArchitrave, Frieze, Thranos, RaisedWall };
enum class CellaFriezeSegment { Facade, Return, Wall, CrossWall };

struct CellaFriezePiece
{
	CellaFriezeCourse course = CellaFriezeCourse::Frieze;
	CellaFriezeSegment segment = CellaFriezeSegment::Facade;
	PeristyleSide side = PeristyleSide::Front;   // porche (Facade, Return), Left ou Right (Wall), Front (CrossWall)
	int index = 0;                                // retours : 0 en X < 0, 1 en X > 0 ; murs eleves : rang ; 0 sinon
	std::unique_ptr<Mesh> mesh;                   // repere du temple, triangles, ferme
};

// Pieces, dans cet ordre (18 + un par mur transversal) : assises des murs
// Left, Right ; frise : facade Front, retours Front 0 et 1, facade Back,
// retours Back 0 et 1, murs Left, Right ; thranos dans le meme ordre que la
// frise ; murs transversaux eleves (RaisedWall, CrossWall, Front, rang du mur
// d'avant en arriere), boites [-wallInner, wallInner] x [front, back] x
// [wallTop, top]. `layout` doit etre celui de
// LayoutGreekCellaFrieze (aucune validation n'est refaite) ; les sommets sont
// ses valeurs, arrondies une fois en float. Refus std::invalid_argument
// « Cella : frise vide … » si les bouts des flancs ne sont pas dans l'ordre
// (disposition construite par defaut).
std::vector<CellaFriezePiece> BuildGreekCellaFriezePieces (const CellaFriezeLayout &layout);

} // namespace classical
} // namespace cgarchi
