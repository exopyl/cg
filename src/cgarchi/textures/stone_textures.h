#pragma once

#include <map>
#include <string>
#include <string_view>

namespace cgarchi
{

// ============================================================================
//  Textures de pierre embarquees (cible cgarchi_stone_textures)
// ============================================================================
//
// Octets des PNG de src/cgarchi/data/textures, produits par
// tools/make_stone_textures.py (registre MT-19 a MT-22,
// classical_orders_implementation.md section 10.26). Cible a part : cgarchi, donc
// maker, ne les porte pas ; seul un programme qui la lie en paie les 2,8 Mo.

std::string_view PentelicMarblePng ();
std::string_view ParianMarblePng ();
std::string_view PiraeusStonePng ();

// Image de chaque classe de MatterView (classical_matter_view.h), par sa cle :
// "matiere:marbre-pentelique", "matiere:marbre-paros", "matiere:pierre-piree".
std::map<std::string, std::string_view> StoneTextures ();

} // namespace cgarchi
