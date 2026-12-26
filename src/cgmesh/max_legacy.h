#pragma once

// Scenes 3ds Max R1 et R2 (1997-1999) : maillages, transformations, UV et
// materiaux. En-tete INTERNE a cgmesh. Format, conventions et limites :
// max_legacy.cpp (geometrie) et max_legacy_materials.cpp (materiaux).

#include "material.h"
#include "max_file.h"

#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace cgmax {

// Messages sur stderr, prefixes par la fonction appelante. Un message deja emis
// n'est pas repete : un materiau partage par cent noeuds se signale une fois. Au-dela de
// kMaxMessages, une derniere ligne dit que la suite est tue.
class Reporter
{
public:
	explicit Reporter (std::string caller) : m_caller (std::move (caller)) {}
	// Sans appelant : les messages, sous les memes regles, attendent releaseTo.
	Reporter () : m_held (true) {}
	void once (const std::string& message);
	void releaseTo (Reporter& target) const;
	static constexpr size_t kMaxMessages = 2000;

private:
	std::string m_caller;
	bool m_held = false;
	std::vector<std::string> m_lines;
	std::set<std::string> m_seen;
};

// Nom lu dans le fichier, entre guillemets et neutralise pour un message.
std::string logName (const std::string& name);

// Un noeud porteur d'un maillage, en coordonnees MONDE, sommets dedoubles aux
// coutures d'UV et aux aretes vives : positions, normales et UV sont paralleles.
struct LegacyPart
{
	std::string name;
	std::vector<float> positions;           // 3 par sommet
	std::vector<float> normals;             // 3 par sommet, unitaires
	std::vector<float> uvs;                 // 2 par sommet, V vers le BAS ; vide sans UV
	std::vector<unsigned int> corners;      // 3 par triangle
	std::vector<unsigned int> triMaterial;  // par triangle, indice dans LegacyModel::materials
};

struct LegacyModel
{
	std::vector<LegacyPart> parts;
	std::vector<std::unique_ptr<Material>> materials;   // un par materiau UTILISE
};

// false si la scene ne porte aucun maillage lisible (message emis).
bool readLegacyScene (const Scene& scene, const char* filename, Reporter& report, LegacyModel& model);

} // namespace cgmax
