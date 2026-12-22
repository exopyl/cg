#pragma once

#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <string>

#include "material.h"

class Mesh;

namespace cgarchi
{
namespace classical
{

// ============================================================================
//  Materiaux par classe : plages de faces classees, palette, affectation
// ============================================================================
//
// Contrat commun a toutes les familles de cgarchi : la vue d'une famille classe
// ses pieces en ClassifiedRange, une palette associe un materiau a chaque cle,
// et ApplyClassMaterials les affecte au maillage deja assemble. La cle est
// opaque ici. Ce module n'inclut l'en-tete d'aucune famille.

struct ClassifiedRange   // faces [firstFace, firstFace + faceCount), toutes de la classe `key`
{
	unsigned    firstFace = 0, faceCount = 0;
	std::string key;
};

// Rend un materiau neuf a chaque appel : le maillage possede les siens.
using MaterialFactory = std::function<std::unique_ptr<Material> ()>;

// Cle de classe -> fabrique de son materiau.
using MaterialPalette = std::map<std::string, MaterialFactory>;

// Ajoute a `mesh` un materiau par classe rencontree, nomme par sa cle, dans
// l'ordre de premiere rencontre et a la suite des materiaux presents, puis donne
// son id a chaque face des plages. Une classe est rencontree si l'une de ses
// plages a au moins une face, meme si toutes ses faces sont retirees
// (Mesh::RemoveFace) : son materiau est alors ajoute sans qu'aucune face le
// porte. Une face hors de toute plage garde son id. La fabrique d'une classe
// rencontree est appelee une seule fois.
// Cout, hors fabriques : O(F + n (log n + log P) + C M), F faces couvertes, n
// plages, P cles de la palette, C classes rencontrees, M materiaux deja
// presents, dont le nom est compare a chacune des C cles.
// Leve std::invalid_argument, prefixe "Materiaux : ", si :
//   - une plage, vide ou non, sort du maillage, ou sa cle est absente de la
//     palette ;
//   - deux plages se recouvrent ;
//   - un materiau du maillage porte deja le nom d'une classe rencontree
//     (Mesh::GetMaterialId ne rendrait que le premier) ;
//   - la fabrique d'une classe rencontree est vide ou rend un pointeur nul.
// Toute exception, celles des fabriques comprises, laisse le maillage inchange.
void ApplyClassMaterials (Mesh &mesh, const ClassifiedRange *ranges, std::size_t count, const MaterialPalette &palette);

} // namespace classical
} // namespace cgarchi
