// ============================================================================
//  3ds Max R1 et R2 : objets a modificateurs, Edit Mesh, UVW Map, Normal, Smooth
// ============================================================================
//
// Format OBSERVE sur 885 Edit Mesh de fichiers R2 (aucune specification publique,
// aucun code ni SDK Autodesk). R1 : aucun exemple, blocs supposes identiques [H].
//
// OBJET DERIVE, id de bloc 0x2032, hors de la table des classes :
//   references = modificateurs, le DERNIER applique en tete, puis l'objet de base ;
//     celui-ci peut etre un autre objet derive, ou une primitive (max_legacy_primitives.cpp) ;
//     Une seule liste, dense 0x2034 ; la forme creuse 0x2035 est admise si elle est
//     coherente [H, jamais rencontree] ;
//   0x2500 = un contexte par modificateur, dans l'ordre des references ;
//   0x2501 vide, present une fois.
//
// XFORM : max_legacy_transform.cpp. Sa boite 0x2511 doit etre celle du maillage qu'il recoit,
// Edit Mesh d'en dessous compris. Au-dessus d'un Edit Mesh dont le niveau 0x2800 n'est pas nul,
// il est refuse : ce niveau designe une partie du maillage [H], a laquelle il se limiterait.
//
// UVW MAP, NORMAL, SMOOTH ne deplacent aucun sommet. Contexte commun : 0x2510 (52 octets),
// 0x2511 (24), 0x2513 = drapeaux de sens inconnu, combinaison de 0x40 (sauf Normal), 0x100,
// 0x04000000 et 0x10000000. La boite n'est pas toujours celle du maillage recu : elle ne prouve rien.
//   UVW Map, sous 269 noeuds : references vers un gizmo et un ParamBlock ; 0x39BF, suivi ou non
//     d'un 0x0100 vide. Le plaquage n'est PAS recalcule : UV recues, noeud signale.
//   Normal, sous 58 noeuds : ParamBlock de version 0, deux entiers, 0 puis 1, qui RETOURNE toutes les faces.
//     Appui : les 50 pieces de WASP et WASPM qui en portent un, toutes fermees, ont un volume
//     negatif avant lui ; les 36 qui ont leur noeud dans WASPL, enregistre sans modificateur, y ont
//     un volume positif. Refuses, faute d'exemple : d'autres valeurs, un drapeau 0x40, une
//     selection, un Edit Mesh pose au-dessus qui reecrit des coins, un miroir pose au-dessus.
//   Smooth, 10 exemples : groupes de lissage, NON recalcules : groupes recus, noeud signale, sauf
//     si un Edit Mesh pose au-dessus les reecrit tous.
//
// MIROIR. Un XForm negatif laisse l'enroulement tel quel, comme 3ds Max : la piece y est vue
// a l'envers. Appuis : les pieces de trineo enregistrees sans modificateur gardent cet envers ;
// au-dessus d'un tel XForm, un Normal, ou un Edit Mesh qui inverse les coins de TOUTES les
// faces (4 pieces de YFZR750R, YFZRR-L et YFZRR-M), les redresse. Celles que rien n'a
// redressees ensuite le sont a la fin de la pile. CHOIX, et non effet de 3ds Max : les 151 pieces
// de ce genre (trineo, 2-6-4) fermees a 97 % des aretes au moins avaient leurs faces dehors avant
// le miroir. Les faces creees apres le miroir gardent leur enroulement. Une face a redresser dont
// un Edit Mesh change un sommet fait ecarter l'objet : rien ne dit si l'auteur l'a retournee.
//
// EDIT MESH : 0x39BF, qui contient 0x0100, vide ou de 4 octets de sens inconnu
// (max_legacy_blocks.h) ; 0x2800 = u16 de 0 a 3 ; facultatifs, 0x2805 et 0x2806 = noms des
// selections nommees de sommets et de faces, sans effet.
//
// CONTEXTE 0x2500, quatre blocs :
//   0x2510 = matrice 4 x 3 (objet -> repere du modificateur, vecteurs lignes) + u32
//     de sens inconnu, 0, 4 ou 6 ;
//   0x2511 = boite englobante, dans ce repere ;
//   0x2513 = u32 drapeaux, de sens inconnu, quatorze valeurs rencontrees (kEditFlags) ;
//   0x2512 = donnees de l'Edit Mesh. Elles sont dans le repere de l'OBJET : ni la
//     matrice ni la boite ne servent a les appliquer.
//
// DONNEES 0x2512, une difference entre le maillage recu et le maillage rendu :
//   0x2740 = u32, 4 ou 5, de sens inconnu et sans effet constate ; 0 = Edit Mesh VIDE, qui
//     n'a que 0x2820 et 0x2810, aux comptes quelconques, et rend le maillage recu ;
//   0x2750, 0x2755, 0x2756 = selections (sommets, faces, aretes), sans effet ;
//   0x2845, 0x2846 = selections nommees : un champ de bits par sommet ou par face, sans effet ;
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
//       28 a 30 etant des marques sans effet sur lui ; ffffffff, jamais rencontre, est refuse ;
//     0x2840 = u32 groupes de lissage, autant que de faces gardees mais ranges par
//       face RECUE : ceux des dernieres faces n'y sont pas ;
//     0x3010, 0x3020, 0x3030 = u32 compte : 0x2780, 0x2781, 0x2830 sans changement ;
//       0x3040 = u32 compte, u32 groupes : les memes pour toutes les faces ;
//     0x2775 = 20 octets par face creee, comme dans 0x0912 ; 0x2776 = ses UVW.
//   Sommets rendus : recus puis dupliques, moins les supprimes, puis les crees.
//   Faces rendues : gardees, puis creees. UVW : recus, puis crees. Un maillage recu sans
//     UVW peut en recevoir s'il ne garde aucune face.
//
// APPUIS. Comptes et tailles se recoupent sur tous les objets. L'ordre des
// suppressions et des modificateurs se verifie face par face contre 0x2780 et les ID
// de la base. Repere : deux objets d'echelles 1,28 et 36,4 deplaces ensemble portent
// le meme deplacement une fois mis a l'echelle. Groupes de lissage : sur les cinq
// objets a faces supprimees et groupes non retouches, 0x2840 egale le debut de la liste
// de la base, faces supprimees comprises.
//
// Edit Mesh vide : dans les 179 piles qui en ont un sous un autre, celui-ci annonce les
// comptes du maillage de base. Bit 28 de 0x2830 : l'ID egale celui de la face recue sur les
// 1 418 faces qui le portent.
//
// HYPOTHESES [H]. Les groupes absents de 0x2840 sont ceux de la face recue. Sans face
// supprimee, 0x2840 est pris tel quel : un objet reel l'a decale de un puis deux rangs
// par rapport a sa base, sans qu'aucun bloc ne l'explique.
//
// TOUT OU RIEN. Un bloc, une taille, une valeur ou une combinaison hors de ce qui precede fait
// ecarter l'objet : la forme de base n'est jamais rendue a sa place.

#include "max_legacy_edit_mesh.h"
#include "max_legacy.h"
#include "max_legacy_primitives.h"
#include "max_legacy_transform.h"

#include <algorithm>
#include <cmath>
#include <cstring>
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
// Drapeaux 0x2513 rencontres sur des Edit Mesh.
constexpr std::initializer_list<uint32_t> kEditFlags = {
	0u,          0x40u,       0x100u,
	0x04000000u, 0x04000040u, 0x04000100u,
	0x10000000u, 0x10000040u, 0x10000100u, 0x10000140u,
	0x14000000u, 0x14000040u, 0x14000100u, 0x14000140u };
// Classes nommees dans un motif de refus.
constexpr size_t kMaxNamedClasses = 5;
// 0x40 est de sens inconnu. Un Edit Mesh qui le porte est applique comme les autres [H] ; un
// Normal ou un XForm, jamais vus avec lui, sont refuses.
constexpr uint32_t kUnexplainedFlag = 0x40u;
// Drapeaux 0x2513 des modificateurs qui ne deplacent rien.
constexpr uint32_t kStillFlags = kUnexplainedFlag | 0x100u | 0x04000000u | 0x10000000u;
// Enfants d'un modificateur et de son contexte : aucun exemple n'en a davantage.
constexpr size_t modifierBlocks (ModifierKind kind)
{
	return kind == ModifierKind::editMesh ? 4 : kind == ModifierKind::uvwMap ? 3 : 2;
}
constexpr size_t kContextBlocks = 4;
constexpr uint32_t kUnchanged = 0xFFFFFFFFu;
// Ecart tolere entre la boite d'un XForm et le maillage recu, en part de sa taille et de
// ses coordonnees. Ecart des fichiers : nul.
constexpr double kBoxTolerance = 1e-4, kRoundingTolerance = 1e-6;

bool isEditMesh (const ClassKey& k) { return k.is (0x50, 0, 0x0810); }

bool isUvwMap (const ClassKey& k) { return k.is (0x000F72B1, 0, 0x0810); }

bool isNormal (const ClassKey& k) { return k.is (0x000F8614, 0, 0x0810); }

bool isSmooth (const ClassKey& k) { return k.is (0x000F8613, 0, 0x0810); }

bool kindOf (const ClassKey& k, ModifierKind& kind)
{
	if (isEditMesh (k))
		kind = ModifierKind::editMesh;
	else if (isXForm (k))
		kind = ModifierKind::xform;
	else if (isUvwMap (k))
		kind = ModifierKind::uvwMap;
	else if (isNormal (k))
		kind = ModifierKind::normal;
	else if (isSmooth (k))
		kind = ModifierKind::smooth;
	else
		return false;
	return true;
}

const char* nameOf (ModifierKind kind)
{
	switch (kind)
	{
	case ModifierKind::editMesh: return "Edit Mesh";
	case ModifierKind::xform:    return "XForm";
	case ModifierKind::uvwMap:   return "UVW Map";
	case ModifierKind::normal:   return "Normal";
	case ModifierKind::smooth:   break;
	}
	return "Smooth";
}

// Nom de classe pour un message. Le nom, de longueur quelconque, n'est pas copie.
std::string className (const ClassKey* k)
{
	return k ? logName (k->name) : logName ("?");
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
		return fail (err, "inconsistent size of block " + hexId (id));
	r.count = r.chunk->size / stride;
	return true;
}

bool readCount (const Chunk& parent, uint16_t id, uint32_t& value, std::string& err)
{
	const Chunk* c = parent.find (id);
	if (!c || c->size != 4 || !c->u32 (0, value))
		return fail (err, "missing or invalid block " + hexId (id));
	return true;
}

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
		return fail (err, "inconsistent size of block " + hexId (same));
	if ((s && r.chunk) || (!s && !r.chunk && items != 0))
		return fail (err, "exactly one of blocks " + hexId (same) + " and " + hexId (each) + " expected");
	if ((s && count != items) || (r.chunk && r.count != items))
		return fail (err, "block " + hexId (s ? same : each) + " does not match the edited mesh");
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

// Memes sommets dans le meme sens.
bool isRotated (const std::array<uint32_t, 3>& from, const std::array<uint32_t, 3>& to)
{
	for (size_t k = 0; k < 3; ++k)
		if (to[0] == from[k] && to[1] == from[(k + 1) % 3] && to[2] == from[(k + 2) % 3])
			return true;
	return false;
}

uint32_t asBits (float f)
{
	uint32_t u;
	std::memcpy (&u, &f, 4);
	return u;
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
	return (word & 0x0FE0001Fu) == 0;
}

// Modificateur qui ne deplace aucun sommet : ses donnees doivent etre de la forme connue.
bool isKnownStill (const ModifierStack::Entry& entry, std::string& err)
{
	const Chunk& context = *entry.context;
	uint32_t flags = 0;
	const bool known = entry.kind == ModifierKind::uvwMap ? onlyKnown (*entry.modifier, { 0x2034, 0x39BF, 0x0100 }, err)
	                                                      : onlyKnown (*entry.modifier, { 0x2034, 0x39BF }, err);
	if (!known || !hasModifierHeader (*entry.modifier, err)
	    || !onlyKnown (context, { 0x2510, 0x2511, 0x2513 }, err) || !readCount (context, 0x2513, flags, err))
		return false;
	const Chunk* own = entry.modifier->find (0x0100);
	if (own && !isLeaf (own, 0))
		return fail (err, "invalid block 0x0100");
	if (!isLeaf (context.find (0x2510), 52) || !isLeaf (context.find (0x2511), 24))
		return fail (err, "missing or invalid block 0x2510 or 0x2511");
	const uint32_t allowed = entry.kind == ModifierKind::normal ? kStillFlags & ~kUnexplainedFlag : kStillFlags;
	return (flags & ~allowed) == 0 || fail (err, "unknown flags in block 0x2513");
}

// References d'un objet derive, une seule liste : dense, ou creuse si elle nomme chaque
// emplacement une fois. La taille de la liste a deja ete bornee.
bool stackReferences (const Chunk& list, std::vector<int32_t>& refs)
{
	uint32_t count = 0;
	if (list.id == 0x2034)
	{
		refs.assign (list.size / 4, -1);
		for (size_t i = 0; i < refs.size (); ++i)
		{
			list.u32 (4 * i, count);
			refs[i] = (int32_t)count;
		}
		return !refs.empty () && list.size % 4 == 0;
	}
	if (!list.u32 (0, count) || count == 0 || list.size != 4 + 8 * (uint64_t)count)
		return false;
	refs.assign (count, -1);
	std::vector<bool> seen (count, false);
	for (size_t i = 0; i < count; ++i)
	{
		uint32_t slot = 0, index = 0;
		list.u32 (4 + 8 * i, slot);
		list.u32 (8 + 8 * i, index);
		if (slot >= count || seen[slot])
			return false;
		seen[slot] = true;
		refs[slot] = (int32_t)index;
	}
	return true;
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

MeshSize sizeOf (const MeshBlocks& blocks)
{
	const auto records = [] (const Chunk* c, size_t stride) -> uint64_t { return c ? c->size / stride : 0; };
	MeshSize s;
	s.vertices = records (blocks.vertices, 12);
	s.faces = records (blocks.faces, 20);
	s.uvs = records (blocks.uvs, 12);
	return s;
}

// ---------- Pile ----------------------------------------------------------------------

bool readModifierStack (const Scene& scene, int32_t index, ModifierStack& stack, std::string& err)
{
	std::vector<ModifierStack::Entry> found;   // du dernier applique au premier
	std::vector<const ClassKey*> foreign;
	const Chunk* object = scene.object (index);
	size_t levels = 0;
	const char* oversized = nullptr;
	while (object && isDerivedObject (scene, *object))
	{
		// Avant tout parcours : plusieurs noeuds peuvent designer le meme objet.
		if (++levels > kMaxModifiers || object->children.size () > kMaxModifiers + 8)
		{
			err = "modifier stack too deep or cyclic";
			return false;
		}
		const Chunk* list = nullptr;
		size_t lists = 0, ends = 0;
		std::vector<const Chunk*> contexts;
		for (const Chunk& c : object->children)
			if (c.id == 0x2500)
				contexts.push_back (&c);
			else if (c.id == 0x2034 || c.id == 0x2035)
			{
				list = &c;
				++lists;
			}
			else if (c.id == 0x2501 && isLeaf (&c, 0))
				++ends;
			else
				return fail (err, "unknown block " + hexId (c.id) + " in the modifier stack");
		if (!list || list->container)
			return fail (err, "modifier stack without references");
		if (list->size > 4 + 8 * (kMaxModifiers + 1))
			return fail (err, "modifier stack too deep or cyclic");
		std::vector<int32_t> refs;
		if (lists != 1 || ends != 1 || !stackReferences (*list, refs) || contexts.size () != refs.size () - 1)
			return fail (err, "inconsistent modifier stack");
		for (size_t slot = 0; slot < refs.size (); ++slot)
		{
			index = refs[slot];
			object = scene.object (index);
			if (slot == contexts.size ())
				break;
			const ClassKey* k = object ? scene.classOf ((size_t)index) : nullptr;
			ModifierKind kind = ModifierKind::editMesh;
			if (!k || !kindOf (*k, kind))
			{
				if (std::find (foreign.begin (), foreign.end (), k) == foreign.end ())
					foreign.push_back (k);
			}
			else if (object->children.size () > modifierBlocks (kind) || contexts[slot]->children.size () > kContextBlocks)
				oversized = nameOf (kind);
			found.push_back ({ object, contexts[slot], kind });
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
		if (names.size () == kMaxNamedClasses)
		{
			err += "...";
			break;
		}
		err += (err.empty () ? "modifier(s) " : ", ") + name;
		names.push_back (name);
	}
	if (!base || (!isMeshObject (*base) && !isPrimitive (*base)))
		err += (err.empty () ? "" : " and ") + std::string ("base object ") + className (base);
	if (!err.empty ())
	{
		err += " not converted";
		return false;
	}
	if (oversized)
		return fail (err, std::string (oversized) + ": too many blocks in the modifier or its context");
	std::reverse (found.begin (), found.end ());
	stack.entries = std::move (found);
	stack.base = index;
	return true;
}

StackCost costOf (const ModifierStack& stack, const MeshSize& base)
{
	MeshSize size = base;
	StackCost cost;
	cost.faces = size.largest ();
	for (size_t i = 0; i < stack.entries.size (); ++i)
	{
		if (i != 0)
			cost.repeated += kStageCost + size.largest ();
		const Chunk* data = stack.entries[i].context->find (0x2512);
		if (!data || stack.entries[i].kind != ModifierKind::editMesh)
			continue;
		for (const Chunk& c : data->children)
		{
			cost.faces += 1 + c.size / 20;
			for (const Chunk& d : c.children)
			{
				cost.faces += 1 + d.size / 20;
				if (d.id == 0x2770)
					size.vertices += d.size / 4;
				else if (d.id == 0x2771)
					size.vertices += d.size / 12;
				else if (d.id == 0x2772)
					size.uvs += d.size / 12;
				else if (d.id == 0x2775)
					size.faces += d.size / 20;
			}
		}
	}
	return cost;
}

// ---------- Maillage --------------------------------------------------------------------

void EditedMesh::Face::turn ()
{
	std::swap (v[1], v[2]);
	std::swap (t[1], t[2]);
	inverted = false;
}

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

bool EditedMesh::applyEditMesh (const ModifierStack::Entry& entry, std::string& err)
{
	if (!onlyKnown (*entry.modifier, { 0x39BF, 0x2800, 0x2805, 0x2806 }, err) || !hasModifierHeader (*entry.modifier, err))
		return false;
	const Chunk* level = entry.modifier->find (0x2800);
	if (!isLeaf (level, 2) || level->data[0] > 3 || level->data[1] != 0)
		return fail (err, "missing or invalid block 0x2800 in the modifier");
	m_selected = level->data[0] != 0;
	const Chunk& context = *entry.context;
	const Chunk* data = context.find (0x2512);
	const Chunk* topology = data ? data->find (0x2765) : nullptr;
	if (!topology)
		return fail (err, "missing block 0x2765");
	uint32_t contextFlags = 0, kind = 0, inVertices = 0, inFaces = 0;
	if (!onlyKnown (context, { 0x2510, 0x2511, 0x2512, 0x2513 }, err)
	    || !onlyKnown (*data, { 0x2740, 0x2750, 0x2755, 0x2756, 0x2760, 0x2765, 0x2845, 0x2846, 0x3000 }, err)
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
	if (!isOneOf (contextFlags, kEditFlags))
		return fail (err, "unknown flags in block 0x2513");
	if (kind == 0)
		return onlyKnown (*data, { 0x2740, 0x2765 }, err) && onlyKnown (*topology, { 0x2810, 0x2820 }, err);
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
	// Aucune face gardee : le plaquage est celui des faces creees.
	if (!m_mapped && newUvFaces.chunk && removedFaces.count == inFaces)
	{
		m_mapped = true;
		m_uvs.clear ();
	}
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
	std::vector<uint32_t> renumbered;   // rang rendu de chaque sommet, si certains sont supprimes
	if (removedVertices.count != 0)
	{
		Survivors kept (m_vertices.size ());
		for (size_t i = 0; i < removedVertices.count; ++i)
			if (!kept.remove (removedVertices.at (i)))
				return fail (err, "index out of range in block 0x2790");
		size_t n = 0;
		renumbered.resize (m_vertices.size (), kUnchanged);
		for (size_t i = 0; i < m_vertices.size (); ++i)
			if (kept.alive (i))
			{
				renumbered[i] = (uint32_t)n;
				m_vertices[n++] = m_vertices[i];
			}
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
	if (m_turned && (corners.chunk || uvCorners.chunk))
		return fail (err, "face corners edited over a Normal");   // l'ordre des coins qu'il rend n'est pas etabli
	uint32_t sameSmoothing = 0;
	if (const Chunk* same = topology->find (0x3040))
		same->u32 (4, sameSmoothing);

	size_t n = 0;
	for (size_t f = 0; f < inFaces; ++f)
	{
		if (!kept.alive (f))
			continue;
		Face face = m_faces[f];
		std::array<uint32_t, 3> received = face.v;
		for (uint32_t& v : received)
			v = renumbered.empty () ? v : renumbered[v];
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
		// Une face degeneree est sa propre inverse : la rotation passe d'abord.
		if (face.inverted && !isRotated (received, face.v))
		{
			if (!isRotated ({{ received[0], received[2], received[1] }}, face.v))
				return fail (err, "face corners replaced over a mirror");
			face.inverted = false;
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
			face.unsmoothed = false;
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
		for (size_t c = 0; c < 3; ++c)
			if (face.v[c] >= nv || (m_mapped && face.t[c] >= m_uvs.size ()))
				return fail (err, "index out of range in block 0x2775 or 0x2776");
		m_faces.push_back (face);
	}
	return true;
}

bool EditedMesh::applyXForm (const Scene& scene, const ModifierStack::Entry& entry, std::string& err)
{
	XForm x;
	if (!readXForm (scene, *entry.modifier, *entry.context, x, err))
		return false;
	if (m_vertices.empty ())
		return true;
	if (m_selected)
		return fail (err, "applied to a selection of an Edit Mesh");
	if (x.mirrored && m_turned)
		return fail (err, "mirror over a Normal");

	std::array<double, 3> low, high;
	for (size_t i = 0; i < m_vertices.size (); ++i)
		for (size_t k = 0; k < 3; ++k)
		{
			const double v = asFloat (m_vertices[i][k]);
			if (!std::isfinite (v))
				return fail (err, "non-finite coordinates");
			low[k] = i == 0 ? v : std::min (low[k], v);
			high[k] = i == 0 ? v : std::max (high[k], v);
		}
	double extent = 0.0, reach = 0.0;
	for (size_t k = 0; k < 3; ++k)
	{
		extent = std::max (extent, high[k] - low[k]);
		reach = std::max ({ reach, std::fabs (low[k]), std::fabs (high[k]) });
	}
	const double tolerance = kBoxTolerance * extent + kRoundingTolerance * reach;
	for (size_t k = 0; k < 3; ++k)
		if (!(std::fabs (x.box[k] - low[k]) <= tolerance) || !(std::fabs (x.box[k + 3] - high[k]) <= tolerance))
			return fail (err, "made for another mesh");

	for (Point& p : m_vertices)
	{
		const std::array<double, 3> moved = x.transform.apply ({{ asFloat (p[0]), asFloat (p[1]), asFloat (p[2]) }});
		for (size_t k = 0; k < 3; ++k)
			p[k] = asBits ((float)moved[k]);
	}
	if (x.mirrored)
		for (Face& f : m_faces)
			f.inverted = !f.inverted;
	return true;
}

// Retourne toutes les faces : seul effet etabli.
bool EditedMesh::applyNormal (const Scene& scene, const ModifierStack::Entry& entry, std::string& err)
{
	constexpr uint16_t types[2] = { kInteger, kInteger };   // unifier, retourner
	ParamValues values {};
	if (!isKnownStill (entry, err) || !readParamBlock (scene, entry.modifier->find (0x2034), 0, types, 2, values, err))
		return false;
	if (values[0] != 0 || values[1] != 1)
		return fail (err, "unknown settings");
	if (m_selected)
		return fail (err, "applied to a selection of an Edit Mesh");
	for (Face& f : m_faces)
		f.turn ();
	m_turned = true;
	return true;
}

void EditedMesh::store ()
{
	m_out.vertices.reserve (4 + 12 * m_vertices.size ());
	append (m_out.vertices, (uint32_t)m_vertices.size ());
	for (const Point& p : m_vertices)
		append (m_out.vertices, p);
	m_out.faces.reserve (4 + 20 * m_faces.size ());
	append (m_out.faces, (uint32_t)m_faces.size ());
	for (const Face& f : m_faces)
	{
		append (m_out.faces, f.v);
		append (m_out.faces, f.smoothing);
		append (m_out.faces, f.flags);
	}
	if (m_mapped)
	{
		m_out.uvs.reserve (4 + 12 * m_uvs.size ());
		append (m_out.uvs, (uint32_t)m_uvs.size ());
		for (const Point& p : m_uvs)
			append (m_out.uvs, p);
		m_out.uvFaces.reserve (12 * m_faces.size ());
		for (const Face& f : m_faces)
			append (m_out.uvFaces, f.t);
	}
	m_vertices = {};
	m_uvs = {};
	m_faces = {};
}

bool EditedMesh::build (const Scene& scene, const ModifierStack& stack, const MeshBlocks& base, std::string& note, std::string& err)
{
	if (!load (base, err))
		return false;
	bool remapped = false;
	for (const ModifierStack::Entry& e : stack.entries)
	{
		const bool ok = e.kind == ModifierKind::editMesh ? applyEditMesh (e, err)
			: e.kind == ModifierKind::xform ? applyXForm (scene, e, err)
			: e.kind == ModifierKind::normal ? applyNormal (scene, e, err) : isKnownStill (e, err);
		if (!ok)
			return fail (err, std::string (nameOf (e.kind)) + ": " + err);
		remapped = remapped || e.kind == ModifierKind::uvwMap;
		if (e.kind == ModifierKind::smooth)
			for (Face& f : m_faces)
				f.unsmoothed = true;
	}
	if (m_faces.empty ())
		return fail (err, "mesh without faces once edited");
	for (Face& f : m_faces)
		if (f.inverted)
			f.turn ();
	const auto add = [&note] (const std::string& text) { note += (note.empty () ? "" : "; ") + text; };
	const auto ungrouped = std::count_if (m_faces.begin (), m_faces.end (), [] (const Face& f) { return f.ungrouped; });
	if (ungrouped != 0)
		add ("Edit Mesh: smoothing groups of " + std::to_string (ungrouped) + " face(s) not stored, those before the edit used"
		     + (m_regrouped ? " although it changes others" : ""));
	if (remapped)
		add ("UVW Map not converted, its textures may be missing or differ");
	if (std::any_of (m_faces.begin (), m_faces.end (), [] (const Face& f) { return f.unsmoothed; }))
		add ("Smooth not converted, its shading may differ");
	store ();
	return true;
}

} // namespace cgmax
