#pragma once

// Controles de blocs communs aux lecteurs 3ds Max R1 et R2. En-tete INTERNE a cgmesh.

#include "max_file.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <initializer_list>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

namespace cgmax {

inline std::string hexId (uint32_t v)
{
	char text[16];
	std::snprintf (text, sizeof (text), "0x%04x", (unsigned int)v);
	return text;
}

inline bool fail (std::string& err, const std::string& what)
{
	err = what;
	return false;
}

// Bloc feuille d'exactement `size` octets.
inline bool isLeaf (const Chunk* c, size_t size) { return c && !c->container && c->size == size; }

// Enfants de `parent` tous attendus, et une seule fois chacun. S'arrete au premier qui ne
// l'est pas : le cout ne depend pas du nombre d'enfants. A appeler avant tout `find`.
inline bool onlyKnown (const Chunk& parent, std::initializer_list<uint16_t> ids, std::string& err)
{
	std::vector<uint16_t> seen;
	for (const Chunk& c : parent.children)
	{
		if (std::find (ids.begin (), ids.end (), c.id) == ids.end ())
			return fail (err, "unknown block " + hexId (c.id) + " in " + hexId (parent.id));
		if (std::find (seen.begin (), seen.end (), c.id) != seen.end ())
			return fail (err, "repeated block " + hexId (c.id));
		seen.push_back (c.id);
	}
	return true;
}

// Bloc feuille fait exactement de ces mots.
inline bool isWords (const Chunk* c, std::initializer_list<uint32_t> words)
{
	if (!isLeaf (c, 4 * words.size ()))
		return false;
	size_t off = 0;
	for (const uint32_t expected : words)
	{
		uint32_t v = 0;
		c->u32 (off, v);
		if (v != expected)
			return false;
		off += 4;
	}
	return true;
}

inline bool isOneOf (uint32_t v, std::initializer_list<uint32_t> values)
{
	return std::find (values.begin (), values.end (), v) != values.end ();
}

// Contenu commun a tous les modificateurs lus : 0x39BF, qui contient 0x0100, vide ou de
// quatre octets [H : deux caracteres, "jh" dans le seul fichier ou il n'est pas vide].
// `modifier` a deja ete borne par onlyKnown.
inline bool hasModifierHeader (const Chunk& modifier, std::string& err)
{
	const Chunk* own = modifier.find (0x39BF);
	if (own && !onlyKnown (*own, { 0x0100 }, err))
		return false;
	const Chunk* text = own ? own->find (0x0100) : nullptr;
	return isLeaf (text, 0) || isLeaf (text, 4) || fail (err, "missing or invalid block 0x39bf");
}

inline void append (std::vector<uint8_t>& out, uint32_t v)
{
	for (int shift = 0; shift < 32; shift += 8)
		out.push_back ((uint8_t)(v >> shift));
}

template <size_t N>
void append (std::vector<uint8_t>& out, const std::array<uint32_t, N>& values)
{
	for (uint32_t v : values)
		append (out, v);
}

// ---------- Objets partages ---------------------------------------------------------------

// Un objet designe par beaucoup d'autres n'est parcouru qu'une fois, a sa premiere
// demande : le cout ne depend plus du nombre de ceux qui le designent.
class ObjectViews
{
public:
	struct View
	{
		std::map<uint32_t, int32_t> references;   // par emplacement, vides absents
		uint32_t slots = 0;                       // emplacements, vides compris
		std::map<uint16_t, const Chunk*> blocks;  // premier enfant de chaque identifiant

		const Chunk* find (uint16_t id) const
		{
			const auto it = blocks.find (id);
			return it == blocks.end () ? nullptr : it->second;
		}
		int32_t reference (uint32_t slot) const
		{
			const auto it = references.find (slot);
			return it == references.end () ? -1 : it->second;
		}
	};

	explicit ObjectViews (const Scene& scene) : m_scene (scene) {}

	// Vide si `index` ne designe rien. La reference rendue reste valable.
	const View& operator[] (int32_t index)
	{
		const Chunk* o = m_scene.object (index);
		if (!o)
			return m_none;
		const auto known = m_views.find (index);
		if (known != m_views.end ())
			return known->second;
		View& v = m_views[index];
		for (const Chunk& c : o->children)
			v.blocks.emplace (c.id, &c);
		if (const Chunk* list = v.find (0x2034))
		{
			v.slots = (uint32_t)(list->size / 4);
			for (uint32_t i = 0; i < v.slots; ++i)
			{
				uint32_t r = 0;
				list->u32 (4 * (size_t)i, r);
				if ((int32_t)r >= 0)
					v.references.emplace_hint (v.references.end (), i, (int32_t)r);
			}
		}
		else
			for (const auto& r : refMap (*o))
			{
				v.slots = r.first + 1;
				if (r.second >= 0)
					v.references.emplace_hint (v.references.end (), r.first, r.second);
			}
		return v;
	}

private:
	const Scene& m_scene;
	const View m_none {};
	std::unordered_map<int32_t, View> m_views;
};

// ---------- Maillage --------------------------------------------------------------------

// Blocs d'un maillage, nuls s'ils manquent.
struct MeshBlocks
{
	const Chunk* vertices = nullptr;   // 0x0914
	const Chunk* faces = nullptr;      // 0x0912
	const Chunk* uvs = nullptr;        // 0x0916
	const Chunk* uvFaces = nullptr;    // 0x0918
};

struct MeshSize
{
	uint64_t vertices = 0, faces = 0, uvs = 0;
	uint64_t largest () const { return std::max ({ vertices, faces, uvs }); }
};

// Octets d'un maillage fabrique, sous la forme des blocs du fichier.
class OwnedMesh
{
public:
	OwnedMesh () = default;
	OwnedMesh (const OwnedMesh&) = delete;
	OwnedMesh& operator= (const OwnedMesh&) = delete;

	std::vector<uint8_t> vertices, faces, uvs, uvFaces;   // uvs vide : sans UV

	// Valables tant que l'objet vit et que ses octets ne changent pas.
	MeshBlocks blocks ()
	{
		const std::vector<uint8_t>* const bytes[4] = { &vertices, &faces, &uvs, &uvFaces };
		for (size_t i = 0; i < 4; ++i)
		{
			m_chunks[i].data = bytes[i]->data ();
			m_chunks[i].size = bytes[i]->size ();
		}
		MeshBlocks b;
		b.vertices = &m_chunks[0];
		b.faces = &m_chunks[1];
		if (!uvs.empty ())
		{
			b.uvs = &m_chunks[2];
			b.uvFaces = &m_chunks[3];
		}
		return b;
	}

private:
	std::array<Chunk, 4> m_chunks;
};

} // namespace cgmax
