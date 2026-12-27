#pragma once

// Materiaux des scenes 3ds Max R1 et R2. En-tete INTERNE a cgmesh ; format et
// conventions : max_legacy_materials.cpp.

#include "material.h"
#include "max_file.h"
#include "max_legacy.h"

#include <cstdint>
#include <map>
#include <memory>
#include <set>
#include <string>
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
	// d'abord). `steps` compte le travail : cartes evaluees, points mesures compris.
	struct Limits
	{
		uint64_t decodedColour = 256ull << 20;
		uint64_t decodedRelief = 64ull << 20;
		uint64_t baked         = 256ull << 20;
		uint64_t steps         = 1ull << 30;
	};

	LegacyMaterials (const Scene& scene, const char* maxFilename, Reporter& report);
	LegacyMaterials (const Scene& scene, const char* maxFilename, Reporter& report, const Limits& limits);
	~LegacyMaterials ();
	LegacyMaterials (const LegacyMaterials&) = delete;
	LegacyMaterials& operator= (const LegacyMaterials&) = delete;

	// Entree du materiau `object` (-1 : aucun) pour une face d'ID `faceId`, les
	// materiaux composes etant suivis. Une entree par (materiau montre, presence d'UV) :
	// un maillage sans UV recoit la teinte seule. `up` est la composante verticale de la
	// normale, dans le monde ; elle ne compte que si usesNormals.
	unsigned int entryFor (int32_t object, uint32_t faceId, bool hasUv, double up = 1.0);

	// Vrai si le materiau peut dependre de l'orientation des faces.
	bool usesNormals (int32_t object);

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

	void resolve (int32_t object, uint32_t faceId, double up, int depth, int& blends, std::vector<int32_t>& path);

	const Scene& m_scene;
	Reporter& m_report;
	std::unique_ptr<Baker> m_baker;
	std::vector<Entry> m_entries;
	std::map<std::vector<int32_t>, unsigned int> m_index;   // (chemin de resolve, UV) -> entree
	std::set<int32_t> m_told;                               // materiaux composes deja commentes
	std::set<int32_t> m_upward;                             // materiaux menant a un Top/Bottom
	bool m_upwardKnown = false;
	size_t m_mixedEntries = 0;                              // entrees nees d'un Blend
};

} // namespace cgmax
