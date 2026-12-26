#pragma once

// Pile de modificateurs des scenes 3ds Max R1 et R2. En-tete INTERNE a cgmesh ;
// format, preuves et refus : max_legacy_edit_mesh.cpp.

#include "max_file.h"

#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace cgmax {

// References par emplacement : liste dense 0x2034 (vides gardes, a -1) ou creuse 0x2035.
std::map<uint32_t, int32_t> slotReferences (const Chunk& object);

// MeshObject ou Editable Mesh : seul l'identifiant de classe les distingue.
bool isMeshObject (const ClassKey& k);

// Objet derive : un objet et les modificateurs qui s'y appliquent. Son
// identifiant de bloc ne designe aucune classe de la table.
bool isDerivedObject (const Scene& scene, const Chunk& object);

// Blocs d'un maillage, nuls s'ils manquent.
struct MeshBlocks
{
	const Chunk* vertices = nullptr;   // 0x0914
	const Chunk* faces = nullptr;      // 0x0912
	const Chunk* uvs = nullptr;        // 0x0916
	const Chunk* uvFaces = nullptr;    // 0x0918
};

// Cherche les blocs de l'objet : cout proportionnel au nombre de ses enfants, a ne
// pas repeter pour chaque noeud qui le designe.
MeshBlocks meshBlocks (const Chunk& object);

struct ModifierStack
{
	struct Entry { const Chunk* modifier; const Chunk* context; };
	std::vector<Entry> entries;     // dans l'ordre d'APPLICATION
	int32_t base = -1;              // objet maillage sous la pile
};

// Parcourt la pile de l'objet derive `index`. false, avec le motif dans `err`, si
// elle porte autre chose que des Edit Mesh sur un maillage.
bool readModifierStack (const Scene& scene, int32_t index, ModifierStack& stack, std::string& err);

// Majorant du travail et des triangles d'une pile sur sa base, lu dans les seules
// tailles de blocs. `repeated` est la part qui n'est pas portee par des octets de
// fichier : a chaque etage au-dela du premier, le maillage qu'il recoit, elements crees
// par les etages precedents compris.
struct StackCost { uint64_t faces = 0, repeated = 0; };
StackCost costOf (const ModifierStack& stack, const MeshBlocks& base);

// Maillage obtenu, sous la forme des blocs d'un maillage ordinaire.
class EditedMesh
{
public:
	// false, avec le motif dans `err`, si une donnee d'un Edit Mesh n'est pas
	// comprise. `note` recoit ce qui a ete approche, vide sinon.
	bool build (const ModifierStack& stack, const MeshBlocks& base, std::string& note, std::string& err);

	// Valables tant que l'objet vit.
	MeshBlocks blocks () const;

private:
	struct Face
	{
		std::array<uint32_t, 3> v;
		uint32_t smoothing;
		uint32_t flags;             // ID de materiau dans les 16 bits hauts
		std::array<uint32_t, 3> t;
		bool ungrouped;             // groupes absents du dernier Edit Mesh
	};
	using Point = std::array<uint32_t, 3>;   // trois f32, bits du fichier

	bool load (const MeshBlocks& base, std::string& err);
	bool apply (const ModifierStack::Entry& entry, std::string& err);
	void store ();

	std::vector<Point> m_vertices, m_uvs;
	std::vector<Face> m_faces;
	bool m_mapped = false;
	bool m_regrouped = false;       // une face au moins a change de groupes
	std::vector<uint8_t> m_vertexBytes, m_faceBytes, m_uvBytes, m_uvFaceBytes;
	Chunk m_vertexBlock, m_faceBlock, m_uvBlock, m_uvFaceBlock;
};

} // namespace cgmax
