#pragma once

// ============================================================================
//  Matieres des edifices antiques, en couleurs unies
// ============================================================================
//
// Une table unique pour les monuments releves (classical_monument_matters.h) et
// la tholos (shape_grammar_tholos.h) : une matiere commune a plusieurs edifices a
// un seul nom et une seule teinte. Teintes et attribution : registre MT-25 a
// MT-29 de classical_orders_implementation.md, par. 10.26, et TH-34 a TH-36 de
// src/cgarchi/docs/tholos_grammar_implementation.md.

#include <array>

#include <cgarchi/classical_material_palettes.h>   // MaterialPalette

namespace cgarchi
{
namespace classical
{

enum class PlainMatter : unsigned char
{
	// Monuments releves.
	PentelicMarble,
	ParianMarble,
	PiraeusStone,
	Poros,
	// Tholos, sans carriere ni monument.
	Marble,
	CutStone,
	Plaster,
	Tile,
	Paving
};

constexpr std::array<PlainMatter, 9> kPlainMatters = {
    PlainMatter::PentelicMarble, PlainMatter::ParianMarble, PlainMatter::PiraeusStone, PlainMatter::Poros, PlainMatter::Marble,
    PlainMatter::CutStone,       PlainMatter::Plaster,      PlainMatter::Tile,         PlainMatter::Paving};

// Nom du materiau, en ASCII sans espace (les noms d'un .mtl n'en admettent pas) :
// "marbre_pentelique", "marbre_paros", "pierre_piree", "poros", "marbre",
// "pierre_taillee", "enduit", "tuile", "dallage". Leve std::invalid_argument
// hors de l'enumeration.
const char *PlainMatterName (PlainMatter matter);

// Une couleur unie (MaterialColor) par matiere, sous son nom.
MaterialPalette PlainMatterPalette ();

} // namespace classical
} // namespace cgarchi
