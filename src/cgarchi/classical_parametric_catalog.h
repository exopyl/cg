#pragma once

#include <vector>

#include "parametric_catalog.h"   // ParametricShapeEntry

namespace cgarchi
{

// Formes parametriques de l'architecture classique, sans ressource (les donnees
// des cinq ordres et les documents des monuments sont embarques) : « Classical
// Column », « Classical Colonnade », « Greek Temple », puis « Tholos » (grammaire
// embarquee tholos/v2). Elles ne figurent
// ni dans ParametricShapes () ni dans GothicParametricShapes () ; la reunion
// vit chez les consommateurs (cggraph_nodes : shapes/shape_catalog.h). Ordre
// stable. Categorie « classical » ; identifiants « shape.classical.* ».
const std::vector<ParametricShapeEntry> &ClassicalParametricShapes ();

} // namespace cgarchi
