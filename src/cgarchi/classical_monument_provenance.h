#pragma once

#include <string>
#include <vector>

#include <cgarchi/classical_monument.h>
#include <cgarchi/classical_peristyle.h>
#include <cgarchi/classical_temple.h>

namespace cgarchi
{
namespace classical
{

// ============================================================================
//  Provenance des pieces d'un monument : element -> cles d'appui du document
// ============================================================================
//
// Pour chaque type de piece du temple, les valeurs du document dont dependent
// ses dimensions, nommees par leur chemin ("columns.height"). Le statut et les
// sources d'une cle se lisent dans MonumentData. Ce module ne construit rien.
//
// Cles retenues (registre MT-3 et MT-12, classical_orders_implementation.md
// section 10.26) : les dimensions propres de la piece, soit
//   - une longueur, une section, une pente ou un rapport de la piece elle-meme ;
//   - un compte ou un vide interne a la piece (cannelures, annelets, gouttes,
//     caissons) ;
//   - une dimension empruntee a une autre piece quand celle-ci lui donne la
//     sienne : largeur de la regula, celle du triglyphe ; empreinte de la frise
//     de la cella, celle de son support ; pente des tuiles, celle du fronton ;
//   - une dimension que la conversion confronte a la geometrie au lieu de la
//     lire (roof.sima.projection, prostylePorches.frieze.wallArchitraveHeight) :
//     la piece l'a, par construction.
// Cles exclues :
//   - entraxes, axes, positions, pterons, appuis et comptes de pieces ;
//   - cotes de pose, y compris les hauteurs des pieces du dessous ;
//   - toute dimension qui n'est que la distance entre deux voisines, donc mele
//     un parametre de placement : longueur des murs longs, des retours, des
//     poutres des porches, des blocs entre poutres ; profondeur du comble, de la
//     couverture et de l'egout d'un tympan a l'autre (pediment.tympanumFace
//     n'entre que dans halfDepth + tympanumFace) ; poches du comble ;
//   - controles sans effet sur la piece (roof.eaves.rebate,
//     roof.eaves.antefixPlinthHeight).
// cellaPlan.wallTop est une cote, mais la seule valeur du document qui donne la
// hauteur des murs et des antes : elle est retenue pour eux.
//
// L'heritage suit la conversion vers les reglages, pas les blocs : les colonnes
// des porches et de la colonnade du naos sont celle du peristyle mise a
// l'echelle, donc reposent aussi sur columns.*.

// Variante du document : la forme de sa cella, que tous les blocs de l'interieur
// suivent (dependances et exclusions de blocs du lecteur, MO-P2) : epicranitis,
// interior, porchExtension, eastCeiling et flankCeilings demandent cella ;
// prostylePorches, naosColonnade et ceilings demandent cellaPlan.
//   NoCella   : ni cella ni cellaPlan (temple exterieur, MonumentExterior) ;
//   CellaPlan : bloc cellaPlan ;
//   Cella     : bloc cella.
// Un meme element n'est pas construit par les memes cles d'une variante a
// l'autre (LongWall, CrossWall, Anta, PorchArchitrave, PorchColumn...).
enum class MonumentVariant { NoCella, CellaPlan, Cella };

MonumentVariant MonumentVariantOf (const MonumentData &data);

// "sans cella", "cellaPlan" ou "cella".
const char *MonumentVariantName (MonumentVariant variant);

// Le jeu d'une piece est l'ensemble des cles retenues ci-dessus, non celui de
// toutes les cles qui agissent sur sa forme.
struct ElementProvenance
{
	TempleElement             element = TempleElement::KrepisStep;
	MonumentPart              part = MonumentPart::Krepis;   // partie qui construit l'element
	std::vector<MonumentPart> inherited;                     // autres parties dont il tire des dimensions
	std::string               carrier;                       // cle porteuse, une de `keys`
	std::vector<std::string>  keys;                          // sans doublon : cles de `part`, puis heritees
	std::vector<std::string>  optionalKeys {};               // cles a repli, du jeu si et seulement si le document les fait lire
	std::vector<PeristyleSide> sides {};                     // cotes des pieces de l'entree ; vide : tous
};

// Entrees de la variante, une par element, sauf CeilingBlock et CeilingSlab, qui en
// ont deux (MT-11) : Front et Back, pteras est et ouest
// (ceilings.pteronEastWest) ; Left et Right, flancs (ceilings.pteronFlanks).
// NoCella : les elements des parties
// Krepis, Columns, Entablature, Pediment et Roof ; CellaPlan : les memes, puis
// ceux de la cella, des porches, de la colonnade du naos et des plafonds. Les
// cles indicees (cellaPlan.stepHeights[1], cellaPlan.crossWalls[2].door.width)
// sont celles du plan du Parthenon : deux degres, trois murs transversaux, une
// porte au premier et au dernier ; ElementProvenanceOf refuse un autre plan.
// Leve std::invalid_argument, prefixe "Provenance : ", si la variante n'est pas
// remplie : Cella. Le message la nomme.
const std::vector<ElementProvenance> &ElementProvenances (MonumentVariant variant);

// Cles de `provenance` que la conversion de `data` ne consomme ni pour sa partie
// ni pour ses parties heritees (ConsumedMonumentKeys), dans l'ordre : la porteuse
// si elle manque au jeu, puis `keys`. Vide pour une entree valable.
std::vector<std::string> UnconsumedKeys (const MonumentData &data, const ElementProvenance &provenance);

// Entree de la piece d'adresse `address` pour ce document : celle de son element et
// de son cote dans la variante de `data`, ses cles a repli consommees ajoutees a la
// fin de `keys`, optionalKeys vide. Le rang de l'adresse est ignore, et son cote
// hors de CeilingBlock et CeilingSlab. Leve std::invalid_argument, prefixe
// "Provenance : ", dans cet ordre : variante non remplie (ElementProvenances) ;
// cellaPlan d'une autre forme que celle des cles indicees
// ('cellaPlan.stepHeights', 'cellaPlan.crossWalls', 'cellaPlan.crossWalls[1].door'),
// quel que soit l'element ; element sans entree dans la variante, nomme par son
// rang dans TempleElement ; une cle de `keys` que ce document ne consomme pas,
// nommee.
ElementProvenance ElementProvenanceOf (const MonumentData &data, const TempleAddress &address);

} // namespace classical
} // namespace cgarchi
