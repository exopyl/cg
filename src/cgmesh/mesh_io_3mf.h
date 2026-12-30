#pragma once

// ============================================================================
//  Ecriture 3MF (norme 3MF Core, sans extension)
// ============================================================================
//
// Un maillage decoupe en objets, chacun d'une couleur, avec des triangles d'une autre s'il le faut. Le fichier, en
// millimetres, a une liste de couleurs unies (<basematerials>), un <object> par objet, nomme, et, s'il y en a
// plusieurs, un objet parent qui les reunit : un trancheur y voit une seule piece, faite de parties nommees.
//
// Un objet est une suite de plages du maillage, chacune une ou plusieurs coques closes : elle garde ses sommets partages, et
// rien n'est soude d'une plage a l'autre. Les coordonnees sont celles du maillage, dans la forme la plus courte qui les
// redonne au bit pres ; c'est la transformation du plateau (<item>) qui pose la piece.

#include <cstddef>
#include <string>
#include <vector>

class Mesh;

namespace cg3mf
{

struct Color
{
	std::string   name;   // UTF-8, lisible : les trancheurs l'affichent
	unsigned char r = 0, g = 0, b = 0, a = 255;   // sRGB
};

// Plage de sommets, et de triangles qui n'ont pas d'autres sommets.
struct Part
{
	unsigned firstVertex = 0, vertexCount = 0;
	unsigned firstFace = 0, faceCount = 0;
};

struct Object
{
	std::string       name;        // UTF-8
	std::size_t       color = 0;   // rang dans Model::colors
	std::vector<Part> parts;
};

struct Model
{
	std::string              title;   // UTF-8
	const Mesh              *mesh = nullptr;   // triangles, en millimetres
	std::vector<Color>       colors;
	std::vector<unsigned>    faceColor;   // couleur de chaque face du maillage ; vide : celle de son objet
	std::vector<Object>      objects;     // du premier au dernier dans le fichier
};

// Octets du fichier, piece posee sur le plateau : z au moins nul, x et y aussi.
//
// Leve std::invalid_argument si le modele n'est pas ecrivable : aucun objet, objet ou couleur hors des bornes, plage hors du
// maillage, face qui n'est pas un triangle, coordonnee non finie, plage ouverte ou mal orientee (chaque arete doit servir a deux
// triangles exactement, une fois dans chaque sens) ; ZipManager::TooLarge au-dela de 4 Gio ; std::bad_alloc.
std::string export_bytes (const Model &model);

} // namespace cg3mf
