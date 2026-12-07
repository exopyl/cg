#pragma once

#include <cfloat>
#include <cstddef>
#include <memory>
#include <optional>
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
//  Colonnade interieure du naos de la cella generalisee : deux etages de
//  colonnes doriques en PI ouvert vers l'avant, architraves et thranos en PI
// ============================================================================
//
// Pose sur une disposition de LayoutGreekCellaPlan, dans le naos qu'elle
// expose (CellaPlanLayout::naos). Repere et unites de
// classical_greek_cella_plan.h. Les reglages sont des longueurs de segments,
// sans signe ; les positions signees en sont deduites
// (LayoutGreekNaosColonnade). Les champs des refus sont ceux du bloc
// 'naosColonnade' du format (decision P8-1, registre CG-18).
//
// Plan (registre CG-18, PA-35, PA-36) :
//   - flancs Left (X < 0) et Right (X > 0) aux axes X = -+a, a = axisSpan / 2 ;
//     flank.columnCount colonnes par flanc, d'avant en arriere : la premiere a
//     flank.firstAxis du nu arriere du mur avant du naos (naos.front), puis
//     flank.meanSpacing d'axe a axe, sauf le dernier intervalle,
//     flank.backSpacing ; la derniere est la colonne d'angle du fond ;
//   - fond (Back) : la rangee Y = axe des colonnes d'angle ; back.columnCount
//     colonnes entre les colonnes d'angle, intervalles du milieu
//     back.meanSpacing, les deux bouts egaux, deduits : l'ecart des flancs
//     moins les intervalles du milieu, en deux ; rangee symetrique par
//     construction (moitie gauche par sommes depuis -a, moitie droite opposee,
//     colonne du milieu a X = 0 si le compte est impair).
// Elevation (PA-41) : deux etages superposes aux memes axes, sans stylobate de
// colonnade ni nef abaissee. Colonnes inferieures du sol du naos au dessous de
// l'architrave intermediaire ; colonnes superieures du dessus de l'architrave
// intermediaire au dessous de l'architrave superieure ; thranos (facultatif)
// sur l'architrave superieure. Pied de chaque architrave : double (float
// (height)) plus le pied de ses colonnes, la cote float du sommet de leurs
// abaques.
//
// Pieces, toutes des prismes droits fermes, lisses (PA-39) : architrave
// intermediaire, architrave superieure, thranos, chacune trois prismes en PI
// (Left, Right, Back) de section `soffit` centree sur la ligne des axes,
// d'onglet a 45 degres aux deux angles du fond ; les flancs partent du nu
// arriere du mur avant (naos.front) ; le thranos a la section de
// l'architrave superieure. Les colonnes ne sont pas construites ici.

// Borne d'interface, pas une valeur du domaine. Une cote Y de la colonnade
// ajoute au plus kNaosColonnadeMaxColumns + 1 termes bornes par
// kKrepisMaxLength a une cote du plan ; une cote X, au plus
// kNaosColonnadeMaxColumns + 1 ; une cote Z, cinq (deux hauteurs de colonne,
// bornees par kGreekDoricMaxLength, et trois hauteurs de piece) : elle reste
// finie en float.
constexpr std::size_t kNaosColonnadeMaxColumns = 64;
static_assert (kGreekDoricMaxLength <= kKrepisMaxLength, "une hauteur de colonne est une longueur du plan");
static_assert ((2 * kCellaPlanMaxSteps + 2 * kCellaPlanMaxCrossWalls + 2 + kKrepisMaxLowerSteps + 1 +
                kNaosColonnadeMaxColumns + 1 + 5) * kKrepisMaxLength <
                  FLT_MAX,
              "une cote de la colonnade du naos doit rester finie en float");

// Flancs (PA-35, PA-36).
struct NaosColonnadeFlankSettings
{
	std::size_t columnCount = 0;   // par flanc, colonne d'angle du fond comprise ; de 2 a kNaosColonnadeMaxColumns
	double firstAxis = 0.0;        // nu arriere du mur avant du naos -> axe de la premiere colonne
	double meanSpacing = 0.0;      // axe a axe, intervalles sauf le dernier ; lu et controle si columnCount >= 3
	double backSpacing = 0.0;      // axe a axe, dernier intervalle (vers la colonne d'angle)
};

// Fond (PA-36) : les bouts sont deduits de l'ecart des flancs.
struct NaosColonnadeBackSettings
{
	std::size_t columnCount = 0;   // entre les colonnes d'angle ; de 1 a kNaosColonnadeMaxColumns
	double meanSpacing = 0.0;      // axe a axe, intervalles du milieu ; lu et controle si columnCount >= 2
};

struct NaosColonnadeSettings
{
	NaosColonnadeFlankSettings flank;
	NaosColonnadeBackSettings back;
	double axisSpan = 0.0;                    // axe a axe, entre les deux flancs
	GreekDoricColumnSettings lowerColumn;     // height : sol du naos -> dessous de l'architrave intermediaire
	GreekDoricColumnSettings upperColumn;     // height : dessus de l'architrave intermediaire -> dessous de la superieure
	double lowerArchitraveHeight = 0.0;
	double lowerArchitraveSoffit = 0.0;       // largeur, centree sur la ligne des axes
	double upperArchitraveHeight = 0.0;
	double upperArchitraveSoffit = 0.0;
	std::optional<double> thranosHeight;      // absent : pas de thranos ; section de l'architrave superieure
};

enum class NaosColonnadeStorey { Lower, Upper };

// Colonne placee : etage, cote (Left, Right, Back) et rang dans son cote
// (flancs de l'avant vers l'arriere, fond de X < 0 vers X > 0, colonnes d'angle
// exclues) ; translation du pied de l'axe.
struct NaosColonnadeColumn
{
	NaosColonnadeStorey storey = NaosColonnadeStorey::Lower;
	PeristyleSide side = PeristyleSide::Left;
	int index = 0;
	double x = 0.0, y = 0.0, z = 0.0;
};

// Positions deduites, repere du temple, cotes Z absolues. Chaque valeur est
// celle des pieces de BuildGreekNaosColonnadePieces, au bit pres.
struct NaosColonnadeLayout
{
	CellaNaos naos;                   // celui du plan
	double axisX = 0.0;               // a : axes des flancs a X = -+a
	std::vector<double> flankAxes;    // Y des axes des flancs, d'avant en arriere ; le dernier : rangee du fond
	std::vector<double> backAxes;     // X des colonnes du fond, de gauche a droite, colonnes d'angle exclues
	double backEndSpacing = 0.0;      // bouts du fond, deduits
	double lowerFoot = 0.0;           // sol du naos
	double lowerArchitraveFoot = 0.0; // double (float (lowerColumn.height)) + lowerFoot
	double upperFoot = 0.0;           // lowerArchitraveFoot + lowerArchitraveHeight
	double upperArchitraveFoot = 0.0; // double (float (upperColumn.height)) + upperFoot
	double upperArchitraveTop = 0.0;  // upperArchitraveFoot + upperArchitraveHeight, pied du thranos
	double top = 0.0;                 // dessus du thranos, ou de l'architrave superieure sans thranos
	bool thranos = false;
	double lowerHalfSoffit = 0.0;     // demi-largeur de l'architrave intermediaire
	double upperHalfSoffit = 0.0;     // demi-largeur de l'architrave superieure et du thranos
	std::vector<NaosColonnadeColumn> columns;   // etage inferieur, puis superieur ; Left, Back, Right
	GreekDoricColumnHalfExtents lowerExtents, upperExtents;
};

// Contraintes de LayoutGreekNaosColonnade, refus std::invalid_argument
// prefixe "Interieur : " et, sauf le premier, champ entre apostrophes
// ('naosColonnade.flank.firstAxis'), dans cet ordre :
//   - disposition du plan vide (« Interieur : disposition vide … ») ;
//   - forme : de 2 a kNaosColonnadeMaxColumns colonnes par flanc
//     ('naosColonnade.flank.columnCount'), de 1 a kNaosColonnadeMaxColumns
//     au fond ('naosColonnade.back.columnCount') ;
//   - longueur non finie, <= 0 ou hors de [FLT_MIN, kKrepisMaxLength]
//     (flank.meanSpacing seulement avec au moins trois colonnes par flanc,
//     back.meanSpacing seulement avec au moins deux colonnes au fond,
//     thranosHeight seulement present) ;
//   - reglages des colonnes ('naosColonnade.lowerColumn' puis
//     'naosColonnade.upperColumn' est refusee : suivi du message de
//     ComputeGreekDoricColumnHalfExtents) ;
//   - fond qui ne ferme pas : bouts deduits <= 0
//     ('naosColonnade.back.meanSpacing') ;
//   - colonnes, sur les boites de demi-cote `overall` le plus grand des deux
//     etages : flancs strictement en deca des murs longs
//     ('naosColonnade.axisSpan'), premiere colonne strictement derriere le
//     mur avant ('naosColonnade.flank.firstAxis'), rangee du fond strictement
//     devant le mur arriere ('naosColonnade.flank.backSpacing') ; colonnes
//     voisines strictement disjointes ('naosColonnade.flank.meanSpacing',
//     'naosColonnade.flank.backSpacing', 'naosColonnade.back.meanSpacing',
//     puis les bouts du fond : 'naosColonnade.axisSpan') ;
//   - architrave intermediaire, puis superieure (et thranos) : strictement en
//     deca des murs longs, strictement en deca de l'axe longitudinal,
//     strictement devant le mur arriere, et la face avant du fond strictement
//     derriere le nu arriere du mur avant ('naosColonnade.lowerArchitraveSoffit',
//     'naosColonnade.upperArchitraveSoffit') ;
//   - pied des colonnes superieures strictement dans le dessus de
//     l'architrave intermediaire ('naosColonnade.upperColumn').
// Les gardes de colonnes dependent aussi des demi-etendues des colonnes
// (lowerDiameter, upperDiameter, abacusProjection, entasis) : le message ne
// nomme que l'entraxe ou l'axe.
// Les pieces de BuildGreekNaosColonnadePieces, les colonnes placees et les
// pieces du plan ne se touchent alors que par des faces coplanaires de la
// liste fermee du registre (CG-18 : C26 a C31), tant que les cotes distinctes
// en double le restent en float (aucune garde ne le verifie : dette D-P6-12).
// Le dessus de la colonnade n'est pas borne ici : c'est l'affaire du temple
// (CE-4).
NaosColonnadeLayout LayoutGreekNaosColonnade (const NaosColonnadeSettings &settings, const CellaPlanLayout &plan);

enum class NaosColonnadeElement { LowerArchitrave, UpperArchitrave, Thranos };

struct NaosColonnadePiece
{
	NaosColonnadeElement element = NaosColonnadeElement::LowerArchitrave;
	PeristyleSide side = PeristyleSide::Left;   // Left, Right, Back
	std::unique_ptr<Mesh> mesh;                  // repere du temple, triangles, ferme
};

// Pieces, dans cet ordre : architrave intermediaire Left, Right, Back ;
// architrave superieure Left, Right, Back ; thranos Left, Right, Back s'il est
// present (9 prismes, 6 sans thranos). Les colonnes ne sont pas construites
// ici : une par etage, BuildGreekDoricColumnMesh de ses reglages, posee a
// chaque placement de `layout.columns` de son etage : chaque sommet de la
// colonne, en float, plus la translation (x, y, z) en double, arrondi une fois
// en float (comme le temple, classical_temple.cpp). `layout` doit etre celui
// de LayoutGreekNaosColonnade (aucune validation n'est refaite) ; les sommets
// sont ses valeurs, arrondies une fois en float. Refus std::invalid_argument
// « Interieur : colonnade vide … » si `layout` n'a aucun axe de flanc
// (disposition construite par defaut).
std::vector<NaosColonnadePiece> BuildGreekNaosColonnadePieces (const NaosColonnadeLayout &layout);

} // namespace classical
} // namespace cgarchi
