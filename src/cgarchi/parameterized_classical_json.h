#pragma once

// Document JSON des reglages d'une colonne classique (ClassicalColumnSettings),
// schema "classical-column/v1" : src/cgarchi/schemas/classical-column-v1.schema.
//
// Un objet plat, un champ par reglage, tous requis sauf source,
// capitalOrnaments, slenderness, entasis, beakOverhang, cornerTendrils et
// jointHelices :
//
//   schema          "classical-column/v1"
//   source          cle de la source des donnees (classical::OrderSourceKey) :
//                   "vignole", "vitruve", "serlio", "palladio", "scamozzi" ;
//                   facultatif : absent vaut "vignole" ; ecrit seulement s'il
//                   n'est pas "vignole", si bien qu'un document de Vignole
//                   reste identique a l'octet et lisible par un lecteur qui
//                   ignore le champ
//   order           cle de l'ordre (classical::OrderKey) : "toscan", "dorique",
//                   "ionique", "corinthien", "composite"
//   module          nombre, [kClassicalModuleMin, kClassicalModuleMax], borne
//                   controlee sur la valeur arrondie en float
//   pedestal, entablature, envelope, volutes, flutes   booleens
//   doricCornice    "dentils" | "mutules"            (classical::DoricCornice)
//   doricFlutes     "segment60" | "semicircle"       (classical::FluteSection)
//   capitalOrnaments "none" | "light" | "heavy" | "sculpted"
//                                                    (classical::OrnamentDetail),
//                   facultatif : absent vaut "none" ; ecrit seulement s'il n'est
//                   pas "none", si bien qu'un document sans ornement reste
//                   lisible par un lecteur qui ignore le champ
//   radialSegments  entier, [kClassicalRadialSegmentsMin, kClassicalRadialSegmentsMax]
//   curveSegments   entier, [kClassicalCurveSegmentsMin, kClassicalCurveSegmentsMax]
//   slenderness     nombre, [kClassicalSlendernessMin, kClassicalSlendernessMax],
//                   borne controlee sur la valeur arrondie en float ;
//                   facultatif : absent vaut 1 ; ecrit seulement s'il n'est pas 1
//   entasis         booleen ; facultatif : absent vaut true ; ecrit seulement
//                   s'il est false
//                   Un document aux deux defauts reste identique a l'octet et
//                   lisible par un lecteur qui ignore ces champs.
//   beakOverhang    nombre, [kClassicalBeakOverhangMin, kClassicalBeakOverhangMax],
//                   borne controlee sur la valeur arrondie en float ;
//                   facultatif : absent vaut 0 ; ecrit seulement s'il n'est
//                   pas 0, si bien qu'un document au defaut reste identique a
//                   l'octet et lisible par un lecteur qui ignore le champ
//   cornerTendrils  booleen ; facultatif : absent vaut false ; ecrit seulement
//                   s'il est true, si bien qu'un document au defaut reste
//                   identique a l'octet et lisible par un lecteur qui ignore
//                   le champ
//   jointHelices    booleen ; facultatif : absent vaut false ; ecrit seulement
//                   s'il est true, meme raison
//
// Les domaines sont ceux des Parameter de ParameterizedClassicalColumn.

#include <optional>
#include <string>

#include <cgarchi/parameterized_classical.h>

namespace cgarchi
{

struct GothicBuildReport;

// Identifiant du schema ecrit et seul accepte.
constexpr const char *kClassicalColumnSchema = "classical-column/v1";

// Lecture stricte d'un document "classical-column/v1". Rend les reglages, ou
// nullopt si le document est refuse. Refus, chacun nomme par le chemin JSON du
// champ dans `report` (codes json_* de GothicBuildError) :
//   - json_parse : texte illisible ;
//   - json_schema : `schema` autre que "classical-column/v1" (version future
//     comprise), champ inconnu, cle en double ;
//   - json_missing : `schema` ou un reglage requis absent ;
//   - json_type : type faux, racine non objet ;
//   - json_value : valeur hors domaine, ordre inconnu, nombre non fini (en
//     double ou une fois arrondi en float).
// Une cle en double est signalee pendant le parsing : si le texte est ensuite
// illisible (tronque apres le doublon), le rapport porte les deux diagnostics,
// json_schema puis json_parse.
// Les messages citent les nombres en locale classique.
std::optional<ClassicalColumnSettings> LoadClassicalColumnFromJson (const std::string &jsonText,
                                                                    GothicBuildReport *report = nullptr);

// Document canonique de `settings` : cles dans l'ordre lexicographique,
// indentation de 2 espaces, `\n` sans fin de ligne finale, nombres en locale
// classique, `module` ecrit par la plus courte ecriture decimale qui redonne
// le meme float (std::to_chars). LoadClassicalColumnFromJson le relit a
// l'identique.
// Leve std::invalid_argument si un reglage est hors du domaine de son
// Parameter (module NaN compris) : un document ecrit est toujours relisible.
// Leve std::logic_error si l'ecriture de `module`, de `slenderness` ou de `beakOverhang` ne se relit pas en le meme
// float, ce que le contrat de std::to_chars exclut.
std::string ExportClassicalColumnJson (const ClassicalColumnSettings &settings);

} // namespace cgarchi
