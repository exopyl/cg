#pragma once

#include <vector>

#include "parametric_catalog.h"   // ParametricShapeEntry

namespace cgarchi
{

// Formes parametriques de l'architecture romane, sans ressource : « Romanesque
// Church » (grammaire embarquee romanesque-church/v2), « Romanesque Basilica »
// (romanesque-basilica/v2), « Romanesque Vaulted Church » (romanesque-vaulted/v2) et « Romanesque
// Provencal Church » (romanesque-provence/v2). Elles ne figurent dans
// aucune autre liste de formes ; la reunion vit chez les consommateurs
// (cggraph_nodes : shapes/shape_catalog.h). Ordre stable. Categorie
// « romanesque » ; identifiants « shape.romanesque.* ».
const std::vector<ParametricShapeEntry> &RomanesqueParametricShapes ();

} // namespace cgarchi
