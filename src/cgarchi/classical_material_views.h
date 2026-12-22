#pragma once

#include <cstddef>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include <cgarchi/classical_material_palettes.h>
#include <cgarchi/classical_monument.h>
#include <cgarchi/classical_peristyle.h>
#include <cgarchi/classical_temple.h>
#include <cgarchi/classical_temple_labels.h>

namespace cgarchi
{
namespace classical
{

// ============================================================================
//  Vues de provenance du temple et leurs palettes
// ============================================================================
//
// Une piece est classee par les sources ou par les statuts des valeurs du
// document dont dependent ses dimensions (classical_monument_provenance.h).
// Registre MT-1, MT-2 et MT-10, classical_orders_implementation.md section 10.26.

// Source : identifiants de MonumentData::sources, "source:P". Status : statuts du
// document, "statut:lu".
enum class ProvenanceAxis { Source, Status };

// Carrier : les sources, ou le statut, de la seule cle porteuse. ExactSet :
// l'ensemble des sources, ou des statuts, de toutes les cles du jeu.
enum class ProvenanceLevel { Carrier, ExactSet };

// Cles de classe : le prefixe de l'axe, puis les valeurs de l'ensemble, chacune
// une fois, jointes par '+' dans l'ordre de l'axe :
//   - sources : ordre de la table MonumentData::sources, celui des octets des
//     identifiants, puis "sans-source" si l'une des cles considerees n'a aucune
//     source : "source:Or+P", "source:P+W", "source:P+sans-source" ;
//   - statuts : du plus sur au moins sur (MT-1), sans accents : mesure, lu,
//     deduit, restitution, convention, manquant : "statut:lu+convention".
// kNoSourceClass : aucune cle consideree ne cite de source. Une valeur manquante
// est au statut manquant, meme si elle porte une provisoire.
constexpr const char *kNoSourceClass = "source:sans-source";

class TempleProvenanceView final : public TemplePieceView
{
public:
	// Classe d'avance chaque (element, cote) du document. Leve
	// std::invalid_argument, prefixe "Provenance : " : les refus de
	// ElementProvenances et d'ElementProvenanceOf pour la variante et la forme de
	// la cella, avec leur message ; sur l'axe Source, une source absente de la
	// table, citee par une cle consideree au niveau `level`.
	TempleProvenanceView (const MonumentData &data, ProvenanceAxis axis,
	                      ProvenanceLevel level = ProvenanceLevel::Carrier);

	// Le rang de l'adresse est ignore. Leve std::invalid_argument, avec le message
	// d'ElementProvenanceOf, pour une piece sans entree dans la variante ou dont
	// une cle n'est pas consommee par le document.
	std::string ClassOf (const TempleAddress &address) const override;

	// Exactement les classes que ClassOf rend pour les pieces que le document
	// decrit. Ordre de la legende : les classes d'une valeur, puis de deux, puis
	// de trois..., a nombre egal dans l'ordre de l'axe ; kNoSourceClass en dernier.
	std::vector<std::string> Classes () const override;

private:
	MonumentData                                                    m_data;     // nomme le refus d'une piece non classee
	std::map<std::pair<TempleElement, PeristyleSide>, std::string> m_classOf;
	std::vector<std::string>                                        m_legend;
};

// Nombre de teintes de source : la table d'un document en a au plus autant.
constexpr std::size_t kSourceHueCount = 12;

// Nombre de couleurs des ensembles de plusieurs sources, au niveau ExactSet.
constexpr std::size_t kSourceSetColorCount = 16;

// Palette de l'axe Source pour la table `sources` (MonumentData::sources) et les
// classes `classes` (TempleProvenanceView::Classes) au niveau `level` : une
// couleur unie par source de la table, citee par une piece ou non ; kNoSourceClass en gris clair ; une
// source avec "sans-source", la teinte de la source eclaircie a mi-chemin du
// blanc. Une classe a plusieurs sources, avec ou sans "sans-source", prend :
//   - Carrier : une meme couleur pour toutes, qui n'est celle d'aucune source ;
//   - ExactSet : la couleur de son rang parmi les classes a plusieurs sources
//     distinctes de `classes`, prise dans une liste fixe ; elle depend donc du
//     document.
// La teinte d'une source est celle de son rang dans la table, prise dans une
// liste fixe : elle ne depend ni de `classes`, donc ni de la vue ni du niveau, ni
// des pieces construites. Une source ajoutee a la table decale la teinte de
// celles qui la suivent.
// Leve std::invalid_argument, prefixe "Palette : ", si la table a plus de
// kSourceHueCount sources (deux sources n'ont jamais la meme teinte), si un
// identifiant de la table est vide, contient '+' ou vaut "sans-source", si une
// classe n'est pas une cle de l'axe Source faite de sources de la table, ou, au
// niveau ExactSet, si `classes` a plus de kSourceSetColorCount classes a plusieurs
// sources.
MaterialPalette SourcePalette (const std::map<std::string, std::string> &sources,
                               const std::vector<std::string> &classes, ProvenanceLevel level);

// Nombre de couleurs des ensembles de plusieurs statuts.
constexpr std::size_t kStatusSetColorCount = 12;

// Palette de l'axe Status pour les classes `classes`
// (TempleProvenanceView::Classes) : les six statuts seuls, chacun a sa couleur,
// presents ou non dans `classes` ; chaque ensemble de plusieurs statuts, celle de
// son rang parmi les ensembles distincts de `classes`, prise dans une liste fixe.
// La couleur d'un ensemble depend donc du document ; celle d'un statut seul, non.
// Leve std::invalid_argument, prefixe "Palette : ", si `classes` a plus de
// kStatusSetColorCount ensembles de plusieurs statuts, ou si une classe n'est pas
// une cle de l'axe Status.
MaterialPalette StatusPalette (const std::vector<std::string> &classes);

} // namespace classical
} // namespace cgarchi
