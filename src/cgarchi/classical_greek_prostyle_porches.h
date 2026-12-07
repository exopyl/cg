#pragma once

#include <cfloat>
#include <cstddef>
#include <memory>
#include <vector>

#include <cgarchi/classical_greek_cella.h>
#include <cgarchi/classical_greek_cella_plan.h>
#include <cgarchi/classical_greek_doric_column.h>
#include <cgarchi/classical_krepis.h>
#include <cgarchi/classical_peristyle.h>

class Mesh;

namespace cgarchi
{
namespace classical
{

// ============================================================================
//  Porches prostyles de la cella generalisee : une rangee de colonnes devant
//  les antes de chaque bout, architrave en PI (poutre de facade et deux
//  retours jusqu'aux antes)
// ============================================================================
//
// Pose sur une disposition de LayoutGreekCellaPlan a antes. Repere et unites
// de classical_greek_cella_plan.h. Les reglages sont des longueurs de segments,
// sans signe ; les positions signees en sont deduites
// (LayoutGreekProstylePorches).
//
// Porche (registre CG-9 a CG-13), Front devant le premier mur transversal, Back
// derriere le dernier, symetrique :
//   - colonnes : columnCount colonnes, une colonne (reglages) par porche, pieds
//     sur le degre superieur, axes sur une ligne parallele a X a axisPosition de
//     la face du degre superieur ; rangee centree sur X = 0, intervalles
//     d'axe a axe de gauche a droite : endSpacing pour le premier et le dernier,
//     meanSpacing pour les autres (registre PA-20) ;
//   - poutre de facade : boite de X = -antae.outer a antae.outer, de
//     profondeur architraveDepth centree sur la ligne des axes (PA-23), du
//     sommet des abaques a architraveHeight au-dessus ;
//   - retours : boites sur les antes, de X = antae.inner a antae.outer (et
//     symetrique), du dos de la poutre de facade au nu du mur transversal
//     extreme (dos des antes), memes cotes que la poutre.
// Le dessous de l'architrave est le dessus des murs et des antes (PA-25) : la
// hauteur des colonnes en est deduite et doit l'atteindre en float. Le porche
// s'arrete au dessus de l'architrave (PA-22) : ni frise ni corniche.

// Borne d'interface, pas une valeur du domaine (celle des comptes de CG-1). Une
// cote des porches ajoute au plus kProstylePorchMaxColumns + 2 termes bornes
// par kKrepisMaxLength (la hauteur des colonnes l'est par kGreekDoricMaxLength)
// a une cote du plan : elle reste finie en float.
constexpr std::size_t kProstylePorchMaxColumns = 64;
static_assert (kGreekDoricMaxLength <= kKrepisMaxLength, "une hauteur de colonne est une longueur du plan");
static_assert ((2 * kCellaPlanMaxSteps + 2 * kCellaPlanMaxCrossWalls + 2 + kKrepisMaxLowerSteps + 1 +
                kProstylePorchMaxColumns + 2) * kKrepisMaxLength <
                  FLT_MAX,
              "une cote des porches prostyles doit rester finie en float");

struct ProstylePorchSettings
{
	GreekDoricColumnSettings column;   // pied sur le degre superieur ; sommet de l'abaque au dessus des murs, en float
	std::size_t columnCount = 0;       // de 2 a kProstylePorchMaxColumns
	double endSpacing = 0.0;           // axe a axe, premier et dernier intervalles
	double meanSpacing = 0.0;          // axe a axe, intervalles du milieu ; lu et controle si columnCount >= 4
	double axisPosition = 0.0;         // face du degre superieur -> ligne des axes
};

struct ProstylePorchesSettings
{
	ProstylePorchSettings front, back;
	double architraveHeight = 0.0;   // poutre de facade et retours, les deux porches
	double architraveDepth = 0.0;    // poutre de facade, centree sur la ligne des axes
};

// Colonne placee : porche Front ou Back, rang de gauche a droite (X croissant) ;
// translation du pied de l'axe.
struct ProstylePorchColumn
{
	PeristyleSide side = PeristyleSide::Front;
	int index = 0;
	double x = 0.0, y = 0.0, z = 0.0;
};

// Porche place : ligne des axes, faces de la poutre de facade (outer cote
// exterieur, inner cote cella), bout des retours (nu du mur extreme),
// demi-etendues de sa colonne.
struct ProstylePorchLayout
{
	double axis = 0.0;
	double outer = 0.0, inner = 0.0;
	double returnEnd = 0.0;
	GreekDoricColumnHalfExtents columnExtents;
};

// Positions deduites, repere du temple, cotes Z absolues. Chaque valeur est
// celle des pieces de BuildGreekProstylePorchPieces, au bit pres.
struct ProstylePorchesLayout
{
	ProstylePorchLayout front, back;
	std::vector<ProstylePorchColumn> columns;   // Front de gauche a droite, puis Back
	double returnInner = 0.0, returnOuter = 0.0; // faces des retours, X = +-returnInner et +-returnOuter (antes)
	double foot = 0.0;   // dessous de l'architrave : double (float (hauteur de la colonne avant)) + sol
	double top = 0.0;    // dessus de l'architrave
	// Type de la cella in antis, pour l'interieur et les plafonds : poutres de
	// facade (front, frontBack ; backFront, back), halfWidth = returnOuter,
	// architraveTop = friezeTop = top (sans frise, PA-22). La compatibilite est
	// de type seulement : les invariants different de ceux de la cella in antis.
	// Entre frontBack et le mur extreme, l'architrave n'occupe que les retours,
	// X dans [returnInner, returnOuter] et son oppose ; le pied de l'architrave
	// est le dessus des murs (naos.wallTop du plan), et non un niveau sous lui.
	CellaPorchEntablature porchEntablature;
};

// Contraintes de LayoutGreekProstylePorches, refus std::invalid_argument
// prefixe "Cella : " et, sauf les deux premiers, champ entre apostrophes
// ('prostylePorches.front.endSpacing'), dans cet ordre :
//   - disposition vide (« Cella : disposition vide … », sans champ) ; plan sans
//     antes (« Cella : porches prostyles sans antes … », sans champ) ;
//   - forme : de 2 a kProstylePorchMaxColumns colonnes par porche
//     ('prostylePorches.front.columnCount') ;
//   - longueur non finie, <= 0 ou hors de [FLT_MIN, kKrepisMaxLength] (meanSpacing
//     seulement avec au moins quatre colonnes) ;
//   - puis pour le porche avant, puis pour l'arriere :
//     - reglages de la colonne ('prostylePorches.front.column' est refusee :
//       suivi du message de ComputeGreekDoricColumnHalfExtents) ;
//     - sommet des abaques au dessus des murs, en float
//       ('prostylePorches.front.column.height') ;
//     - colonnes voisines strictement disjointes, sur les boites de demi-cote
//       `overall` ('prostylePorches.front.endSpacing',
//       'prostylePorches.front.meanSpacing') ;
//     - pied des colonnes d'angle strictement dans le degre superieur, le long de
//       X ('prostylePorches.front.endSpacing' et, avec au moins quatre colonnes,
//       'prostylePorches.front.meanSpacing') et le long de Y
//       ('prostylePorches.front.axisPosition', PA-26) ;
//     - colonnes strictement devant les antes
//       ('prostylePorches.front.axisPosition') ;
//     - dos de la poutre de facade strictement devant les antes
//       ('prostylePorches.architraveDepth' et
//       'prostylePorches.front.axisPosition').
// Les gardes de pied et d'abaque dependent aussi des demi-etendues de la colonne
// (lowerDiameter, upperDiameter, abacusProjection, entasis) : le message ne nomme
// que l'entraxe ou l'axe.
// Les pieces de BuildGreekProstylePorchPieces, les colonnes placees et les
// pieces du plan ne se touchent alors que par des faces coplanaires de la liste
// fermee du registre (CG-13), tant que les cotes distinctes en double le
// restent en float (dette D-P6-12).
ProstylePorchesLayout LayoutGreekProstylePorches (const ProstylePorchesSettings &settings, const CellaPlanLayout &plan);

enum class ProstylePorchElement { FacadeArchitrave, ReturnArchitrave };

struct ProstylePorchPiece
{
	ProstylePorchElement element = ProstylePorchElement::FacadeArchitrave;
	PeristyleSide side = PeristyleSide::Front;   // porche
	int index = 0;                                // retours : 0 en X < 0, 1 en X > 0 ; 0 sinon
	std::unique_ptr<Mesh> mesh;                   // repere du temple, triangles, ferme
};

// Pieces, dans cet ordre : poutre de facade Front, retours Front 0 et 1, puis
// de meme pour Back. Les colonnes ne sont pas construites ici : une par porche,
// BuildGreekDoricColumnMesh de ses reglages, posee a chaque placement de
// `layout.columns` : chaque sommet de la colonne, en float, plus la translation
// (x, y, z) en double, arrondi une fois en float (comme le temple,
// classical_temple.cpp). `layout` doit etre celui de LayoutGreekProstylePorches
// (aucune validation n'est refaite) ; les sommets sont ses valeurs, arrondies
// une fois en float. Refus std::invalid_argument « Cella : porches vides … » si
// `layout` n'a aucune colonne (disposition construite par defaut).
std::vector<ProstylePorchPiece> BuildGreekProstylePorchPieces (const ProstylePorchesLayout &layout);

} // namespace classical
} // namespace cgarchi
