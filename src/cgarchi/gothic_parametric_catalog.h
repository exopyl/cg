#pragma once

#include <vector>

#include "parametric_catalog.h"   // ParametricShapeEntry

namespace cgarchi
{

// Formes parametriques gothiques sans ressource : « Gothic Window »,
// « Gothic Block », « Gothic Rose Window », « Gothic Rose Zones », puis « Gothic Church ». Elles ne
// figurent pas dans ParametricShapes () ; la recherche qui reunit les trois listes (cgmesh,
// gothique, classique) vit chez leurs consommateurs (cggraph_nodes :
// shapes/shape_catalog.h). Ordre stable. Categorie « gothic » ; identifiants
// « shape.gothic.* ».
const std::vector<ParametricShapeEntry> &GothicParametricShapes ();

} // namespace cgarchi
