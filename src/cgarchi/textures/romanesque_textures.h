#pragma once

#include <string_view>

#include <cgarchi/romanesque_materials.h>

namespace cgarchi
{

// ============================================================================
//  Textures romanes embarquees (cible cgarchi_romanesque_textures)
// ============================================================================
//
// Octets des PNG de src/cgarchi/data/textures_romanes, produits par
// tools/make_romanesque_textures.py (registre RM-22 a RM-26 et RM-34,
// src/cgarchi/docs/romanesque_church_implementation.md). Cible a part : cgarchi ne
// les porte pas ; seul un programme qui la lie en paie les 1,5 Mo.

std::string_view RomanesqueRubblePng ();
std::string_view RomanesqueCutStonePng ();
std::string_view RomanesquePlasterPng ();
std::string_view RomanesqueTilePng ();
std::string_view RomanesquePavingPng ();
std::string_view RomanesqueTimberPng ();

// Image de chaque matiere, par son nom (romanesque::MatterName).
romanesque::MatterImages RomanesqueTextures ();

// Enregistre ces images (romanesque::RegisterMatterImages), une fois, au demarrage.
void UseRomanesqueTextures ();

} // namespace cgarchi
