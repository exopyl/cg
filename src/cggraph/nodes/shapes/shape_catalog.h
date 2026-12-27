#pragma once
//
//  Catalogue REUNI des formes parametriques sans ressource.
//
// Quatre listes de fabriques, tenues par leurs proprietaires : celle de cgmesh
// (ParametricShapes, parametric_catalog.h), celle des formes gothiques
// (GothicParametricShapes, gothic_parametric_catalog.h), celle des formes
// classiques (ClassicalParametricShapes, classical_parametric_catalog.h) et
// celle des formes romanes (RomanesqueParametricShapes,
// romanesque_parametric_catalog.h). La reunion est faite ICI, chez le consommateur, et nulle part ailleurs : ni
// enregistrement statique, ni registre mutable. L'adaptateur generique et les
// pages de maker lisent cette liste-ci.
//
// Ordre stable : les formes de cgmesh dans leur ordre, puis les formes
// gothiques, classiques, puis romanes, chacune dans le leur. Les noms sont
// uniques sur la reunion (verifie par test) ; c'est la cle de recherche.
//
// L'identifiant (type de noeud des documents) et la categorie (page de maker)
// de chaque forme se lisent dans son entree : aucun consommateur n'en tient de
// copie. Identifiants uniques et categories connues : verifie par test.
//
#include <memory>
#include <string>
#include <vector>

#include "../../../cgmesh/parametric_catalog.h"   // ParametricShapeEntry

namespace cggraph_nodes
{

// Adresses stables pour la duree du programme.
const std::vector<ParametricShapeEntry> &CatalogShapes ();

// Nul si le nom est inconnu. Ne CONSTRUIT rien : le constructeur de chaque
// forme appelle Regenerate ().
const ParametricShapeEntry *FindCatalogShape (const std::string &name);

// Nul si le nom est inconnu.
std::unique_ptr<IParameterized> MakeCatalogShape (const std::string &name);

// Nul si l'identifiant est inconnu. Ne CONSTRUIT rien. C'est la recherche des
// consommateurs qui designent une forme de facon stable : l'identifiant ne
// change pas quand le nom change.
const ParametricShapeEntry *FindCatalogShapeById (const std::string &id);

} // namespace cggraph_nodes
