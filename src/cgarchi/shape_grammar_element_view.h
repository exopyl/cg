#pragma once

#include <string>
#include <vector>

#include <cgarchi/classical_material_palettes.h>
#include <cgarchi/shape_grammar_core.h>

namespace cgarchi::shape_grammar
{

// ============================================================================
//  Vue par element des pieces d'une derivation, et ses palettes
// ============================================================================
//
// Conventions : registre MT-30 et MT-31 (classical_orders_implementation.md,
// section 10.26). La classe d'une piece ne depend que de MeshPart::terminal et
// de MeshPart::tag :
//   temple.*          classe de sa TempleAddress (classical::ElementView)
//   colonne.tour      element:corps-tourne   tout le profil tourne, piedestal et
//                                            entablement compris
//   colonne.volutes   element:volutes
//   colonne.acanthe   element:acanthe
//   rose.extrusion    element:pierre         toute la pierre, en une piece
// Les pieces de colonne et de rose sont sans etiquette. Les bibliotheques tholos
// et roman n'ont pas de vue par element : leur etiquette donne des matieres.

// Cles que GrammarElementRanges peut rendre, chacune une fois, dans l'ordre de la
// legende : temple, colonne, rose.
std::vector<std::string> GrammarElementClasses ();

// Une plage par piece qui a au moins une face, dans l'ordre de `parts`. Leve
// std::invalid_argument, qui nomme le rang et le terminal de la piece, si une
// piece, vide ou non, est d'un autre terminal ou porte une etiquette d'un autre
// type que celui de son terminal.
std::vector<classical::ClassifiedRange> GrammarElementRanges (const std::vector<MeshPart> &parts);

// Une couleur unie par classe. La palette du temple est classical::ElementPalette.
classical::MaterialPalette ColumnElementPalette ();
classical::MaterialPalette RoseElementPalette ();

// Reunion des palettes des trois familles : une cle commune a deux familles y a la
// meme teinte.
classical::MaterialPalette GrammarElementPalette ();

} // namespace cgarchi::shape_grammar
