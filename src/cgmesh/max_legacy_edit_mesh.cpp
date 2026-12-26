// ============================================================================
//  3ds Max R1 et R2 : objets a modificateurs, Edit Mesh
// ============================================================================
//
// Format OBSERVE sur 237 Edit Mesh de fichiers R2 (aucune specification publique,
// aucun code ni SDK Autodesk). R1 : aucun exemple, blocs supposes identiques [H].
//
// OBJET DERIVE, id de bloc 0x2032, hors de la table des classes :
//   references = modificateurs, le DERNIER applique en tete, puis l'objet de base ;
//     celui-ci peut etre un autre objet derive ;
//   0x2500 = un contexte par modificateur, dans l'ordre des references ; 0x2501 vide.
//
// EDIT MESH, deux blocs : 0x39BF, qui contient 0x0100 vide ; 0x2800 = u16 de 0 a 2.
//
// CONTEXTE 0x2500, quatre blocs :
//   0x2510 = matrice 4 x 3 (objet -> repere du modificateur, vecteurs lignes) + u32
//     de sens inconnu, 0, 4 ou 6 ;
//   0x2511 = boite englobante, dans ce repere ;
//   0x2513 = u32 drapeaux, de sens inconnu ;
//   0x2512 = donnees de l'Edit Mesh. Elles sont dans le repere de l'OBJET : ni la
//     matrice ni la boite ne servent a les appliquer.
//
// DONNEES 0x2512, une difference entre le maillage recu et le maillage rendu :
//   0x2740 = u32, 4 ou 5, de sens inconnu et sans effet constate ;
//   0x2750, 0x2755, 0x2756 = selections (sommets, faces, aretes), sans effet ;
//   0x3000 = u32 nombre de sommets rendus, aucun deplace ; sinon
//   0x2760 = 3 f32 par sommet RENDU : deplacement ;
//   0x2765 = topologie :
//     0x2820, 0x2810 = u32 : sommets et faces RECUS ;
//     0x2770 = u32 par sommet duplique : son modele ;
//     0x2790, 0x2800 = u32 par sommet, par face supprimes : rang AU MOMENT de la
//       suppression, les suivants etant deja redescendus d'un cran ;
//     0x2771 = 3 f32 par sommet cree ; 0x2772 = 3 f32 par UVW cree ;
//     par face GARDEE, dans l'ordre : 0x2780 = 3 u32 sommets et 0x2781 = 3 u32 UVW,
//       numeros du maillage rendu, ffffffff = inchange ;
//       0x2830 = u32 ID de materiau, en deux formes : bit 31 pose, drapeaux de face
//       dans les 16 bits bas et ID au-dessus ; sinon ID a partir du bit 5, les bits
//       29 et 30 marquant une face editee ; ffffffff, jamais rencontre, est refuse ;
//     0x2840 = u32 groupes de lissage, autant que de faces gardees mais ranges par
//       face RECUE : ceux des dernieres faces n'y sont pas ;
//     0x3010, 0x3020, 0x3030 = u32 compte : 0x2780, 0x2781, 0x2830 sans changement ;
//       0x3040 = u32 compte, u32 groupes : les memes pour toutes les faces ;
//     0x2775 = 20 octets par face creee, comme dans 0x0912 ; 0x2776 = ses UVW.
//   Sommets rendus : recus puis dupliques, moins les supprimes, puis les crees.
//   Faces rendues : gardees, puis creees. UVW : recus, puis crees.
//
// APPUIS. Comptes et tailles se recoupent sur tous les objets. L'ordre des
// suppressions et des modificateurs se verifie face par face contre 0x2780 et les ID
// de la base. Repere : deux objets d'echelles 1,28 et 36,4 deplaces ensemble portent
// le meme deplacement une fois mis a l'echelle. Groupes de lissage : sur les cinq
// objets a faces supprimees et groupes non retouches, 0x2840 egale le debut de la liste
// de la base, faces supprimees comprises.
//
// HYPOTHESES [H]. Les groupes absents de 0x2840 sont ceux de la face recue. Sans face
// supprimee, 0x2840 est pris tel quel : un objet reel l'a decale de un puis deux rangs
// par rapport a sa base, sans qu'aucun bloc ne l'explique.
//
// TOUT OU RIEN. Un bloc, une taille, une valeur ou une combinaison hors de ce qui precede fait
// ecarter l'objet : la forme de base n'est jamais rendue a sa place.

#include "max_legacy_edit_mesh.h"
#include "max_legacy.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <utility>

namespace cgmax {

std::map<uint32_t, int32_t> slotReferences (const Chunk& object)
{
	if (!object.find (0x2034))
		return refMap (object);
	std::map<uint32_t, int32_t> r;
	const std::vector<int32_t> list = refList (object);
	for (size_t i = 0; i < list.size (); ++i)
		r[(uint32_t)i] = list[i];
	return r;
}

bool isMeshObject (const ClassKey& k) { return k.is (9, 0, 0x0010) || k.is (0xE44F10B3, 0, 0x0010); }

bool isDerivedObject (const Scene& scene, const Chunk& object)
{
	return object.id == 0x2032 && object.id >= scene.classes.size ();
}

namespace {

// Modificateurs d'une pile, objets derives imbriques compris : borne aussi une pile
// qui se contient elle-meme.
constexpr size_t kMaxModifiers = 64;
// Enfants d'un Edit Mesh et de son contexte, tous presents dans chaque exemple.
constexpr size_t kModifierBlocks = 2;
constexpr size_t kContextBlocks = 4;
constexpr uint32_t kUnchanged = 0xFFFFFFFFu;
// Drapeaux 0x2513 rencontres sur des Edit Mesh qui s'appliquent. Un autre pourrait
// designer un modificateur desactive.
constexpr uint32_t kKnownContextFlags = 0x14000140u;

bool isEditMesh (const ClassKey& k) { return k.is (0x50, 0, 0x0810); }

std::string hex (uint32_t v)
{
	char text[16];
	std::snprintf (text, sizeof (text), "0x%04x", (unsigned int)v);
	return text;
}

// Nom de classe pour un message. Le nom, de longueur quelconque, n'est pas copie.
std::string className (const ClassKey* k)
{
	return k ? logName (k->name) : logName ("?");
}

bool fail (std::string& err, const std::string& what)
{
	err = "Edit Mesh: " + what;
	return false;
}

// Enfants de `parent` tous attendus, et une seule fois chacun.
bool onlyKnown (const Chunk& parent, std::initializer_list<uint16_t> ids, std::string& err)
{
	std::vector<uint16_t> seen;
	for (const Chunk& c : parent.children)
	{
		if (std::find (ids.begin (), ids.end (), c.id) == ids.end ())
			return fail (err, "unknown block " + hex (c.id) + " in " + hex (parent.id));
		if (std::find (seen.begin (), seen.end (), c.id) != seen.end ())
			return fail (err, "repeated block " + hex (c.id));
		seen.push_back (c.id);
	}
	return true;
}

// Bloc feuille facultatif fait d'enregistrements de `stride` octets.
struct Records
{
	const Chunk* chunk = nullptr;
	size_t count = 0;
	uint32_t at (size_t i) const
	{
		uint32_t v = 0;
		chunk->u32 (4 * i, v);
		return v;
	}
	std::array<uint32_t, 3> triple (size_t i) const { return {{ at (3 * i), at (3 * i + 1), at (3 * i + 2) }}; }
};

bool readRecords (const Chunk& parent, uint16_t id, size_t stride, Records& r, std::string& err)
{
	r.chunk = parent.find (id);
	if (!r.chunk)
		return true;
	if (r.chunk->container || r.chunk->size % stride != 0)
		return fail (err, "inconsistent size of block " + hex (id));
	r.count = r.chunk->size / stride;
	return true;
}

bool readCount (const Chunk& parent, uint16_t id, uint32_t& value, std::string& err)
{
	const Chunk* c = parent.find (id);
	if (!c || c->size != 4 || !c->u32 (0, value))
		return fail (err, "missing or invalid block " + hex (id));
	return true;
}

// Bloc feuille d'exactement `size` octets.
bool isLeaf (const Chunk* c, size_t size) { return c && !c->container && c->size == size; }

// Donnee par element : soit le bloc `same` (compte, et `sameSize` octets), soit un
// enregistrement par element dans `each`. Rien n'est requis pour zero element.
bool readPerItem (const Chunk& parent, uint16_t same, size_t sameSize, uint16_t each, size_t stride, size_t items,
                  Records& r, std::string& err)
{
	if (!readRecords (parent, each, stride, r, err))
		return false;
	const Chunk* s = parent.find (same);
	uint32_t count = 0;
	if (s && (s->size != sameSize || !s->u32 (0, count)))
		return fail (err, "inconsistent size of block " + hex (same));
	if ((s && r.chunk) || (!s && !r.chunk && items != 0))
		return fail (err, "exactly one of blocks " + hex (same) + " and " + hex (each) + " expected");
	if ((s && count != items) || (r.chunk && r.count != items))
		return fail (err, "block " + hex (s ? same : each) + " does not match the edited mesh");
	return true;
}

// Rangs restants d'une suite dont on retire des elements un par un, designes par leur
// rang courant : arbre de Fenwick, le nombre de retraits venant du fichier.
class Survivors
{
public:
	explicit Survivors (size_t n) : m_tree (n + 1), m_alive (n, 1), m_left (n)
	{
		for (size_t i = 1; i <= n; ++i)
			m_tree[i] = (uint32_t)(i & (~i + 1));
		while (m_top * 2 <= n)
			m_top *= 2;
	}

	bool remove (size_t rank)
	{
		if (rank >= m_left)
			return false;
		size_t at = 0;
		for (size_t step = m_top; step != 0; step /= 2)
			if (at + step < m_tree.size () && m_tree[at + step] <= rank)
			{
				at += step;
				rank -= m_tree[at];
			}
		m_alive[at] = 0;
		for (size_t i = at + 1; i < m_tree.size (); i += i & (~i + 1))
			--m_tree[i];
		--m_left;
		return true;
	}

	bool alive (size_t i) const { return m_alive[i] != 0; }
	size_t left () const { return m_left; }

private:
	std::vector<uint32_t> m_tree;
	std::vector<char> m_alive;
	size_t m_left;
	size_t m_top = 1;
};

uint32_t asBits (float f)
{
	uint32_t u;
	std::memcpy (&u, &f, 4);
	return u;
}

void append (std::vector<uint8_t>& out, uint32_t v)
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

// ID de materiau d'un mot 0x2830.
bool materialId (uint32_t word, uint32_t& id)
{
	if (word == kUnchanged)
		return false;   // jamais rencontre : valeur ou "inchange", rien ne le dit
	if (word >> 31)
	{
		id = (word >> 16) & 0x7FFFu;
		return true;
	}
	id = (word >> 5) & 0xFFFFu;
	return (word & 0x1FE0001Fu) == 0;
}

} // namespace

MeshBlocks meshBlocks (const Chunk& object)
{
	MeshBlocks blocks;
	if (const Chunk* geo = object.find (0x08FE))
	{
		blocks.vertices = geo->find (0x0914);
		blocks.faces = geo->find (0x0912);
		blocks.uvs = geo->find (0x0916);
		blocks.uvFaces = geo->find (0x0918);
	}
	return blocks;
}

// ---------- Pile ----------------------------------------------------------------------

bool readModifierStack (const Scene& scene, int32_t index, ModifierStack& stack, std::string& err)
{
	std::vector<ModifierStack::Entry> found;   // du dernier applique au premier
	std::vector<const ClassKey*> foreign;
	const Chunk* object = scene.object (index);
	size_t levels = 0;
	bool oversized = false;
	while (object && isDerivedObject (scene, *object))
	{
		// Avant tout parcours : plusieurs noeuds peuvent designer le meme objet.
		if (++levels > kMaxModifiers || object->children.size () > kMaxModifiers + 8)
		{
			err = "modifier stack too deep or cyclic";
			return false;
		}
		const Chunk* list = object->find (0x2034);
		if (!list)
			list = object->find (0x2035);
		if (!list || list->container)
		{
			err = "modifier stack without references";
			return false;
		}
		if (list->size > 4 + 8 * (kMaxModifiers + 1))
		{
			err = "modifier stack too deep or cyclic";
			return false;
		}
		const std::map<uint32_t, int32_t> refs = slotReferences (*object);
		std::vector<const Chunk*> contexts;
		for (const Chunk& c : object->children)
			if (c.id == 0x2500)
				contexts.push_back (&c);
			else if (c.id != 0x2034 && c.id != 0x2035 && !(c.id == 0x2501 && isLeaf (&c, 0)))
			{
				err = "unknown block " + hex (c.id) + " in the modifier stack";
				return false;
			}
		if (refs.empty () || refs.rbegin ()->first != refs.size () - 1 || contexts.size () != refs.size () - 1)
		{
			err = "inconsistent modifier stack";
			return false;
		}
		for (const auto& r : refs)
		{
			index = r.second;
			object = scene.object (index);
			if (r.first == contexts.size ())
				break;
			const ClassKey* k = object ? scene.classOf ((size_t)index) : nullptr;
			if (!k || !isEditMesh (*k))
			{
				if (std::find (foreign.begin (), foreign.end (), k) == foreign.end ())
					foreign.push_back (k);
			}
			else if (object->children.size () > kModifierBlocks || contexts[r.first]->children.size () > kContextBlocks)
				oversized = true;
			found.push_back ({ object, contexts[r.first] });
		}
		if (found.size () > kMaxModifiers)
		{
			err = "modifier stack too deep or cyclic";
			return false;
		}
	}

	const ClassKey* base = object ? scene.classOf ((size_t)index) : nullptr;
	err.clear ();
	std::vector<std::string> names;
	for (const ClassKey* k : foreign)
	{
		const std::string name = className (k);
		if (std::find (names.begin (), names.end (), name) != names.end ())
			continue;
		err += (err.empty () ? "modifier(s) " : ", ") + name;
		names.push_back (name);
	}
	if (!base || !isMeshObject (*base))
		err += (err.empty () ? "" : " and ") + std::string ("base object ") + className (base);
	if (!err.empty ())
	{
		err += " not converted";
		return false;
	}
	if (oversized)
		return fail (err, "too many blocks in the modifier or its context");
	std::reverse (found.begin (), found.end ());
	stack.entries = std::move (found);
	stack.base = index;
	return true;
}

StackCost costOf (const ModifierStack& stack, const MeshBlocks& base)
{
	const auto records = [] (const Chunk* c, size_t stride) -> uint64_t { return c ? c->size / stride : 0; };
	uint64_t vertices = records (base.vertices, 12), faces = records (base.faces, 20), uvs = records (base.uvs, 12);
	StackCost cost;
	cost.faces = std::max ({ vertices, faces, uvs });
	for (size_t i = 0; i < stack.entries.size (); ++i)
	{
		if (i != 0)
			cost.repeated += std::max ({ vertices, faces, uvs });
		const Chunk* data = stack.entries[i].context->find (0x2512);
		if (!data)
			continue;
		for (const Chunk& c : data->children)
		{
			cost.faces += 1 + c.size / 20;
			for (const Chunk& d : c.children)
			{
				cost.faces += 1 + d.size / 20;
				if (d.id == 0x2770)
					vertices += d.size / 4;
				else if (d.id == 0x2771)
					vertices += d.size / 12;
				else if (d.id == 0x2772)
					uvs += d.size / 12;
				else if (d.id == 0x2775)
					faces += d.size / 20;
			}
		}
	}
	return cost;
}

// ---------- Maillage --------------------------------------------------------------------

bool EditedMesh::load (const MeshBlocks& base, std::string& err)
{
	const Chunk* vc = base.vertices;
	const Chunk* fc = base.faces;
	const Chunk* tv = base.uvs;
	const Chunk* tf = base.uvFaces;
	uint32_t nv = 0, nf = 0, nt = 0;
	if (!vc || !fc || !vc->u32 (0, nv) || !fc->u32 (0, nf)
	    || (uint64_t)nv * 12 + 4 > vc->size || (uint64_t)nf * 20 + 4 > fc->size)
	{
		err = "missing or truncated base mesh";
		return false;
	}
	m_mapped = tv && tf;
	if (m_mapped && (!tv->u32 (0, nt) || (uint64_t)nt * 12 + 4 > tv->size || (uint64_t)nf * 12 > tf->size))
	{
		err = "inconsistent UVs in the base mesh";
		return false;
	}
	const auto points = [] (const Chunk& c, uint32_t n) {
		std::vector<Point> out (n);
		for (size_t i = 0; i < n; ++i)
			for (size_t k = 0; k < 3; ++k)
				c.u32 (4 + 12 * i + 4 * k, out[i][k]);
		return out;
	};
	m_vertices = points (*vc, nv);
	if (m_mapped)
		m_uvs = points (*tv, nt);
	m_faces.resize (nf);
	for (size_t f = 0; f < nf; ++f)
	{
		Face& face = m_faces[f];
		face.t = {{ 0, 0, 0 }};
		face.ungrouped = false;
		for (size_t c = 0; c < 3; ++c)
		{
			fc->u32 (4 + 20 * f + 4 * c, face.v[c]);
			if (m_mapped)
				tf->u32 (12 * f + 4 * c, face.t[c]);
			if (face.v[c] >= nv || (m_mapped && face.t[c] >= nt))
			{
				err = "index out of range in the base mesh";
				return false;
			}
		}
		fc->u32 (4 + 20 * f + 12, face.smoothing);
		fc->u32 (4 + 20 * f + 16, face.flags);
	}
	return true;
}

bool EditedMesh::apply (const ModifierStack::Entry& entry, std::string& err)
{
	if (!onlyKnown (*entry.modifier, { 0x39BF, 0x2800 }, err))
		return false;
	const Chunk* own = entry.modifier->find (0x39BF);
	if (own && !onlyKnown (*own, { 0x0100 }, err))
		return false;
	if (!own || !isLeaf (own->find (0x0100), 0))
		return fail (err, "missing or invalid block 0x39bf");
	const Chunk* level = entry.modifier->find (0x2800);
	if (!isLeaf (level, 2) || level->data[0] > 2 || level->data[1] != 0)
		return fail (err, "missing or invalid block 0x2800 in the modifier");
	const Chunk& context = *entry.context;
	const Chunk* data = context.find (0x2512);
	const Chunk* topology = data ? data->find (0x2765) : nullptr;
	if (!topology)
		return fail (err, "missing block 0x2765");
	uint32_t contextFlags = 0, kind = 0, inVertices = 0, inFaces = 0;
	if (!onlyKnown (context, { 0x2510, 0x2511, 0x2512, 0x2513 }, err)
	    || !onlyKnown (*data, { 0x2740, 0x2750, 0x2755, 0x2756, 0x2760, 0x2765, 0x3000 }, err)
	    || !onlyKnown (*topology, { 0x2770, 0x2771, 0x2772, 0x2775, 0x2776, 0x2780, 0x2781, 0x2790, 0x2800, 0x2810,
	                                0x2820, 0x2830, 0x2840, 0x3010, 0x3020, 0x3030, 0x3040 }, err)
	    || !readCount (context, 0x2513, contextFlags, err) || !readCount (*data, 0x2740, kind, err)
	    || !readCount (*topology, 0x2820, inVertices, err) || !readCount (*topology, 0x2810, inFaces, err))
		return false;
	const Chunk* matrix = context.find (0x2510);
	uint32_t matrixFlags = 0;
	if (!isLeaf (matrix, 52) || !matrix->u32 (48, matrixFlags) || (matrixFlags != 0 && matrixFlags != 4 && matrixFlags != 6))
		return fail (err, "missing or invalid block 0x2510");
	if (!isLeaf (context.find (0x2511), 24))
		return fail (err, "missing or invalid block 0x2511");
	if (contextFlags & ~kKnownContextFlags)
		return fail (err, "unknown flags in block 0x2513");
	if (kind != 4 && kind != 5)
		return fail (err, "unknown value in block 0x2740");
	if (inVertices != m_vertices.size () || inFaces != m_faces.size ())
		return fail (err, "made for another mesh");

	Records clones, removedVertices, newVertices, moves, removedFaces, newFaces, newUvs, newUvFaces;
	if (!readRecords (*topology, 0x2770, 4, clones, err) || !readRecords (*topology, 0x2790, 4, removedVertices, err)
	    || !readRecords (*topology, 0x2771, 12, newVertices, err) || !readRecords (*topology, 0x2800, 4, removedFaces, err)
	    || !readRecords (*topology, 0x2775, 20, newFaces, err) || !readRecords (*topology, 0x2772, 12, newUvs, err)
	    || !readRecords (*topology, 0x2776, 12, newUvFaces, err))
		return false;
	if (m_mapped ? newUvFaces.count != newFaces.count : newUvs.chunk || newUvFaces.chunk)
		return fail (err, "UVs of the created faces do not match the mesh");

	// Sommets : dupliques, supprimes, crees, deplaces.
	for (size_t i = 0; i < clones.count; ++i)
	{
		if (clones.at (i) >= inVertices)
			return fail (err, "index out of range in block 0x2770");
		const Point copy = m_vertices[clones.at (i)];
		m_vertices.push_back (copy);
	}
	if (removedVertices.count != 0)
	{
		Survivors kept (m_vertices.size ());
		for (size_t i = 0; i < removedVertices.count; ++i)
			if (!kept.remove (removedVertices.at (i)))
				return fail (err, "index out of range in block 0x2790");
		size_t n = 0;
		for (size_t i = 0; i < m_vertices.size (); ++i)
			if (kept.alive (i))
				m_vertices[n++] = m_vertices[i];
		m_vertices.resize (n);
	}
	for (size_t i = 0; i < newVertices.count; ++i)
		m_vertices.push_back (newVertices.triple (i));
	const size_t nv = m_vertices.size ();
	if (!readPerItem (*data, 0x3000, 4, 0x2760, 12, nv, moves, err))
		return false;
	for (size_t i = 0; i < moves.count; ++i)
	{
		const Point move = moves.triple (i);
		for (size_t k = 0; k < 3; ++k)
			m_vertices[i][k] = asBits (asFloat (m_vertices[i][k]) + asFloat (move[k]));
	}
	for (size_t i = 0; i < newUvs.count; ++i)
		m_uvs.push_back (newUvs.triple (i));

	// Faces gardees.
	Survivors kept (inFaces);
	for (size_t i = 0; i < removedFaces.count; ++i)
		if (!kept.remove (removedFaces.at (i)))
			return fail (err, "index out of range in block 0x2800");
	const size_t nk = kept.left ();
	Records corners, uvCorners, ids, smoothing;
	if (!readPerItem (*topology, 0x3010, 4, 0x2780, 12, nk, corners, err)
	    || !readPerItem (*topology, 0x3030, 4, 0x2830, 4, nk, ids, err)
	    || !readPerItem (*topology, 0x3040, 8, 0x2840, 4, nk, smoothing, err))
		return false;
	if (m_mapped && !readPerItem (*topology, 0x3020, 4, 0x2781, 12, nk, uvCorners, err))
		return false;
	if (!m_mapped && (topology->find (0x3020) || topology->find (0x2781)))
		return fail (err, "UV edits on a mesh without UVs");
	if (uvCorners.chunk && removedFaces.count != 0)
		return fail (err, "block 0x2781 together with deleted faces");
	uint32_t sameSmoothing = 0;
	if (const Chunk* same = topology->find (0x3040))
		same->u32 (4, sameSmoothing);

	size_t n = 0;
	for (size_t f = 0; f < inFaces; ++f)
	{
		if (!kept.alive (f))
			continue;
		Face face = m_faces[f];
		for (size_t c = 0; c < 3; ++c)
		{
			const uint32_t v = corners.chunk ? corners.at (3 * n + c) : kUnchanged;
			if (v != kUnchanged)
				face.v[c] = v;
			else if (removedVertices.count != 0)
				return fail (err, "face corner left unchanged although vertices were renumbered");
			const uint32_t t = uvCorners.chunk ? uvCorners.at (3 * n + c) : kUnchanged;
			if (t != kUnchanged)
				face.t[c] = t;
			if (face.v[c] >= nv || (m_mapped && face.t[c] >= m_uvs.size ()))
				return fail (err, "index out of range in block 0x2780 or 0x2781");
		}
		if (ids.chunk)
		{
			uint32_t id = 0;
			if (!materialId (ids.at (n), id))
				return fail (err, "unknown face attributes in block 0x2830");
			face.flags = id << 16;
		}
		// Range par face recue : 0x2840 n'a rien pour f au-dela de sa taille.
		face.ungrouped = smoothing.chunk && f >= smoothing.count;
		if (!face.ungrouped)
		{
			const uint32_t groups = smoothing.chunk ? smoothing.at (f) : sameSmoothing;
			m_regrouped = m_regrouped || face.smoothing != groups;
			face.smoothing = groups;
		}
		m_faces[n++] = face;
	}
	m_faces.resize (n);

	for (size_t i = 0; i < newFaces.count; ++i)
	{
		Face face;
		face.v = {{ newFaces.at (5 * i), newFaces.at (5 * i + 1), newFaces.at (5 * i + 2) }};
		face.smoothing = newFaces.at (5 * i + 3);
		face.flags = newFaces.at (5 * i + 4);
		face.t = m_mapped ? newUvFaces.triple (i) : Point {{ 0, 0, 0 }};
		face.ungrouped = false;
		for (size_t c = 0; c < 3; ++c)
			if (face.v[c] >= nv || (m_mapped && face.t[c] >= m_uvs.size ()))
				return fail (err, "index out of range in block 0x2775 or 0x2776");
		m_faces.push_back (face);
	}
	return true;
}

void EditedMesh::store ()
{
	m_vertexBytes.reserve (4 + 12 * m_vertices.size ());
	append (m_vertexBytes, (uint32_t)m_vertices.size ());
	for (const Point& p : m_vertices)
		append (m_vertexBytes, p);
	m_faceBytes.reserve (4 + 20 * m_faces.size ());
	append (m_faceBytes, (uint32_t)m_faces.size ());
	for (const Face& f : m_faces)
	{
		append (m_faceBytes, f.v);
		append (m_faceBytes, f.smoothing);
		append (m_faceBytes, f.flags);
	}
	if (m_mapped)
	{
		m_uvBytes.reserve (4 + 12 * m_uvs.size ());
		append (m_uvBytes, (uint32_t)m_uvs.size ());
		for (const Point& p : m_uvs)
			append (m_uvBytes, p);
		m_uvFaceBytes.reserve (12 * m_faces.size ());
		for (const Face& f : m_faces)
			append (m_uvFaceBytes, f.t);
	}
	const auto wrap = [] (Chunk& c, uint16_t id, const std::vector<uint8_t>& bytes) {
		c.id = id;
		c.data = bytes.data ();
		c.size = bytes.size ();
	};
	wrap (m_vertexBlock, 0x0914, m_vertexBytes);
	wrap (m_faceBlock, 0x0912, m_faceBytes);
	wrap (m_uvBlock, 0x0916, m_uvBytes);
	wrap (m_uvFaceBlock, 0x0918, m_uvFaceBytes);
	m_vertices = {};
	m_uvs = {};
	m_faces = {};
}

bool EditedMesh::build (const ModifierStack& stack, const MeshBlocks& base, std::string& note, std::string& err)
{
	if (!load (base, err))
		return false;
	for (const ModifierStack::Entry& e : stack.entries)
		if (!apply (e, err))
			return false;
	if (m_faces.empty ())
	{
		err = "mesh without faces once edited";
		return false;
	}
	const auto ungrouped = std::count_if (m_faces.begin (), m_faces.end (), [] (const Face& f) { return f.ungrouped; });
	if (ungrouped != 0)
		note = "Edit Mesh: smoothing groups of " + std::to_string (ungrouped) + " face(s) not stored, those before the edit used"
		     + (m_regrouped ? " although it changes others" : "");
	store ();
	return true;
}

MeshBlocks EditedMesh::blocks () const
{
	MeshBlocks blocks;
	blocks.vertices = &m_vertexBlock;
	blocks.faces = &m_faceBlock;
	if (m_mapped)
	{
		blocks.uvs = &m_uvBlock;
		blocks.uvFaces = &m_uvFaceBlock;
	}
	return blocks;
}

} // namespace cgmax
