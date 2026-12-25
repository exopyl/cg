#pragma once

// Materiaux des scenes 3ds Max R1 et R2. En-tete INTERNE a cgmesh ; format et
// conventions : max_legacy_materials.cpp.

#include "material.h"
#include "max_file.h"
#include "max_legacy.h"

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace cgmax {

// Conversion en DEUX TEMPS, parce que la zone d'une texture cuite depend des UV
// qui l'utilisent :
//   1. entryFor puis extend, pour chaque coin de chaque maillage ;
//   2. convert, une fois ;
//   3. mapUv et take.
class LegacyMaterials
{
public:
	// Plafonds, en pixels, toutes textures d'un fichier : images decodees pour la
	// couleur, images decodees pour le relief seul, textures cuites (la couleur
	// d'abord).
	struct Limits
	{
		uint64_t decodedColour = 256ull << 20;
		uint64_t decodedRelief = 64ull << 20;
		uint64_t baked         = 256ull << 20;
	};

	LegacyMaterials (const Scene& scene, const char* maxFilename, Reporter& report);
	LegacyMaterials (const Scene& scene, const char* maxFilename, Reporter& report, const Limits& limits);
	~LegacyMaterials ();
	LegacyMaterials (const LegacyMaterials&) = delete;
	LegacyMaterials& operator= (const LegacyMaterials&) = delete;

	// Entree du materiau `object` (-1 : aucun) pour une face d'ID `faceId`, un
	// Multi/Sub-Object etant suivi. Une entree par (materiau, presence d'UV) :
	// un maillage sans UV recoit la teinte seule.
	unsigned int entryFor (int32_t object, uint32_t faceId, bool hasUv);

	// Etend a (u, v) la zone d'UV brutes ou l'entree est employee.
	void extend (unsigned int entry, float u, float v);

	void convert ();

	// UV brute du fichier -> UV du maillage (V vers le bas).
	void mapUv (unsigned int entry, float& u, float& v) const;

	// Vrai si le materiau porte une carte de normales. Avant take.
	bool hasRelief (unsigned int entry) const;

	std::unique_ptr<Material> take (unsigned int entry);

	size_t size () const;

private:
	struct Entry;
	struct Baker;

	int32_t resolve (int32_t object, uint32_t faceId);

	const Scene& m_scene;
	Reporter& m_report;
	std::unique_ptr<Baker> m_baker;
	std::vector<Entry> m_entries;
	std::unordered_map<int64_t, unsigned int> m_index;   // (objet, UV) -> entree
};

} // namespace cgmax
