#pragma once

// ============================================================================
//  Eglise gothique : reglages d'une piece imprimee
// ============================================================================
//
// Regle, a l'echelle 1/N, pour une epaisseur imprimee d'au moins 0,8 mm (gothic_church_plan.md, par. 6, GE-69) :
//
//   vitrages et barlotieres      retires a toute echelle
//   charpente                    retiree a toute echelle, en entier
//   voutains                     epaissis a 0,8 mm, vers le haut, dans la limite de 0,20 m ; entre deux facettes, leur epaisseur est
//                                moindre : la plus faible est mesuree sur la piece, et annoncee sous 0,8 mm
//   toit de la nef               epaissi a 0,8 mm, par-dessous, dans la limite de 0,20 m comptes d'equerre a la pente
//   toits des bas-cotes, meneaux, colonnettes, ogives    inchanges, et signales s'ils passent sous 0,8 mm
//
// Tout ecart est dans les notes, une phrase par ecart, sans accents. Le modele affiche et le GLB ordinaire n'en savent rien.

#include <memory>
#include <string>
#include <vector>

#include <cgarchi/romanesque_print.h>
#include <cgarchi/shape_grammar_core.h>

namespace cgarchi
{

constexpr double kLeastPrintedMm = 0.8;

struct GothicPrintPlan
{
	std::shared_ptr<const shape_grammar::GrammarTree> grammar;      // gothic-church/v2, au toit epaissi s'il le faut
	shape_grammar::GrammarParameters                  parameters;   // tous ecrits
	std::vector<std::string>                          notes;
};

// Grammaire et reglages a imprimer au 1/`scale` pour les reglages `parameters` de gothic-church/v2. Leve GrammarError si la grammaire
// refuse `parameters`, ou leurs voutains epaissis : le motif dit alors l'epaisseur. `scale` : verifie par CheckPrintScale, qui leve.
GothicPrintPlan PlanGothicPrint (const shape_grammar::GrammarParameters &parameters, double scale);

// Epaisseur la plus faible des voutains de `sink`, en metres, comptee d'equerre a leur dessous, la ou aucune autre piece ne les
// double ; HUGE_VAL sans voutain.
double ThinnestWeb (const shape_grammar::MeshSink &sink);

// DeriveRomanesque sur PlanGothicPrint (parameters, options.sizes.scale) ; aux notes du plan s'ajoute celle de ThinnestWeb. Tout
// relief est refuse.
RomanesqueDerivation DeriveGothicChurchForPrint (const shape_grammar::GrammarParameters &parameters, const PrintOptions &options);

} // namespace cgarchi
