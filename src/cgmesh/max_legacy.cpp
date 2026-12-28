// ============================================================================
//  3ds Max R1 et R2 : noeuds et maillages
// ============================================================================
//
// Format OBSERVE sur des fichiers R1 et R2 (aucune specification publique, aucun
// code ni SDK Autodesk).
//
//   Node (classe 1, 0) : references 0 = transformation, 1 = objet, 3 = materiau ;
//     0x0960 = u32 index du parent, drapeaux ; 0x0962 = nom ; decalage d'objet :
//     0x096A position, 0x096B quaternion, 0x096C echelle + quaternion d'axe.
//   Position/Rotation/Scale (0x2005) : references 0, 1, 2 = controleurs, dont la
//     valeur constante est en 0x2503 (3 f32), 0x2504 (quaternion x y z w) et
//     0x2505 (3 f32 + quaternion d'axe).
//   MeshObject (9, 0) et Editable Mesh (0xE44F10B3, 0), memes blocs, conteneur 0x08FE :
//     0x0914 = u32 n, n x 3 f32 : sommets ;
//     0x0912 = u32 n, n x { 3 u32 sommets, u32 groupes de lissage, u32 drapeaux
//              dont les 16 bits hauts sont l'ID de materiau } ;
//     0x0916 = u32 n, n x 3 f32 : UVW ;
//     0x0918 = 3 u32 par face : indices d'UVW, sans compte.
//   Objet a modificateurs (bloc 0x2032, hors de la table des classes) : un maillage ou une
//     primitive sous des Edit Mesh, XForm, UVW Map, Normal et Smooth se lit une fois la
//     pile appliquee ;
//     toute autre pile fait ecarter le noeud (max_legacy_edit_mesh.cpp).
//   Box, Tube, Cylinder et Sphere : refaits d'apres leurs parametres
//     (max_legacy_primitives.cpp). Une Box sans materiau et au nom par defaut, Box suivi de
//     chiffres, passe pour un repere de construction et est ecartee [H] : les treize exemples
//     sont des Box01, dont huit copies d'un meme repere. La regle ne vaut ni
//     pour les autres primitives, faute d'exemple, ni pour les maillages, dont beaucoup n'ont pas
//     de materiau.
//
// REPERE. Monde = parent . T . R . (A S At) . decalage d'objet, en vecteurs
// colonnes. Le quaternion de Max est l'INVERSE de la convention usuelle : il se
// conjugue avant la formule standard. Une transformation de determinant negatif
// retourne l'enroulement des faces. Coordonnees natives, Z vers le haut : le
// fichier ne porte pas d'unite, 1 unite Max = 1 mm du depot.
//
// NORMALES. Au coin d'une face de groupes g, somme des normales ponderees par
// l'aire des faces du sommet qui partagent au moins un bit avec g ; g = 0 donne
// la facette, une somme nulle la normale de la face.
//
// Une transformation animee est prise a sa valeur constante. Un controleur qui
// n'est pas un Position/Rotation/Scale vaut l'identite, et se signale.

#include "max_legacy.h"
#include "max_legacy_edit_mesh.h"
#include "max_legacy_materials.h"
#include "max_legacy_primitives.h"
#include "max_legacy_transform.h"

#include "io_path_guard.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <map>
#include <set>
#include <unordered_map>
#include <utility>

namespace cgmax {

std::string logName (const std::string& name)
{
	return "\"" + io_guard::forLog (name) + "\"";
}

void Reporter::once (const std::string& message)
{
	if (m_seen.size () > kMaxMessages || !m_seen.insert (message).second)
		return;
	const std::string& line = m_seen.size () > kMaxMessages ? "too many messages, the next ones are not shown" : message;
	if (m_held)
		m_lines.push_back (line);
	else
		std::fprintf (stderr, "%s: %s\n", m_caller.c_str (), line.c_str ());
}

void Reporter::releaseTo (Reporter& target) const
{
	for (const std::string& line : m_lines)
		target.once (line);
}

namespace {

// Plafonds du total des triangles de la scene, un maillage comptant autant de fois
// que de noeuds le designent. La part STOCKEE est proportionnelle a la taille du
// fichier ; la part due aux seules repetitions, qui ne coute que quelques octets de
// fichier par noeud, a son propre plafond.
constexpr uint64_t kMaxTriangles         = 100000000;
constexpr uint64_t kMaxRepeatedTriangles = 2000000;
// Ensembles de groupes de lissage distincts autour d'un sommet, au-dela desquels
// il est rendu en facettes : leur combinaison est quadratique.
constexpr int kMaxSmoothingSets = 256;
// Doublons de sommet examines avant d'en ajouter un sans chercher davantage.
constexpr int kMaxSlotSearch = 64;
constexpr unsigned int kNone = 0xFFFFFFFFu;
// Noeuds nommes, par classe d'objet non convertie.
constexpr size_t kMaxNamedNodes = 5;
// Lignes propres a un noeud, ecarte ou seulement annote ; les suivantes sont comptees.
constexpr size_t kMaxSkippedLines = 1000, kMaxNoteLines = 500;

bool isMaterial (const ClassKey& k) { return k.super == 0x0C00; }
bool isMultiMaterial (const ClassKey& k) { return k.is (0x200, 0, 0x0C00); }

// Nom donne par 3ds Max a une primitive : sa classe, puis des chiffres.
bool isDefaultName (const std::string& name, const std::string& kind)
{
	return name.size () > kind.size () && name.compare (0, kind.size (), kind) == 0
	    && std::all_of (name.begin () + (std::ptrdiff_t)kind.size (), name.end (), [] (char c) { return c >= '0' && c <= '9'; });
}

// Vrai si un Edit Mesh de la pile fixe l'ID de chaque face qu'il garde. A appeler sur une pile
// deja appliquee, dont les blocs sont donc connus.
bool setsMaterialIds (const ModifierStack& stack)
{
	return std::any_of (stack.entries.begin (), stack.entries.end (), [] (const ModifierStack::Entry& e) {
		const Chunk* data = e.kind == ModifierKind::editMesh ? e.context->find (0x2512) : nullptr;
		const Chunk* topology = data ? data->find (0x2765) : nullptr;
		return topology && topology->find (0x2830);
	});
}

class Reader
{
public:
	Reader (const Scene& scene, const char* filename, Reporter& report)
		: m_scene (scene), m_report (report), m_materials (scene, filename, m_materialReport), m_views (scene) {}

	// Ce qui manque au modele est dit d'abord : l'appelant peut ne garder que le debut.
	bool read (LegacyModel& model)
	{
		const bool ok = convert (model);
		m_skipped.releaseTo (m_report, " other skipped node(s) not listed");
		for (const std::string& line : m_classLines)
			m_report.once (line);
		m_notes.releaseTo (m_report, " other message(s) about nodes not shown");
		m_materialReport.releaseTo (m_report);
		return ok;
	}

private:
	struct RawMesh
	{
		std::string name;
		std::vector<float> positions;         // monde
		std::vector<uint32_t> corners;
		std::vector<uint32_t> smoothing;      // par face
		std::vector<uint32_t> ids;            // par face, ID de materiau ; vide apres assignMaterials
		std::vector<unsigned int> entries;    // par face, entree de LegacyMaterials
		std::vector<float> uvs;               // 2 par coin, brutes ; vide sans UV
	};

	// Valeur d'un controleur de transformation, et ce qui en a ete ignore.
	struct Placement { Transform transform; std::vector<std::string> notes; };
	// Pile d'un objet derive, ou motif du refus.
	struct Stack { bool ok = false; ModifierStack stack; std::string err; };

	// Lignes propres aux noeuds, dans l'ordre, chacune avec son nombre de noeuds : deux
	// noeuds de meme nom et de meme motif n'en donnent qu'une.
	class NodeLines
	{
	public:
		explicit NodeLines (size_t max) : m_max (max) {}
		void add (const std::string& name, const std::string& text);
		void releaseTo (Reporter& report, const std::string& others) const;

	private:
		size_t m_max, m_unlisted = 0;
		std::map<std::string, size_t> m_lines;
		std::vector<std::map<std::string, size_t>::const_iterator> m_order;
	};

	bool convert (LegacyModel& model);
	const Placement& placementOf (int32_t controller);
	const Stack& stackOf (int32_t object);
	Transform local (const Chunk& node, const std::string& name);
	Transform world (int64_t node);
	const MeshBlocks& meshOf (int32_t object);
	bool withinBudget ();
	const ClassKey* materialClass (int32_t material) const;
	bool usablePrimitive (int32_t object, const ModifierStack* stack, int32_t material, const std::string& name,
	                      Primitive& out, std::string& err) const;
	bool readObject (int32_t object, int32_t material, RawMesh& mesh, std::string& err);
	bool readMesh (const MeshBlocks& blocks, RawMesh& mesh, std::string& err);
	void assignMaterials (int32_t material, RawMesh& mesh);
	void cornerNormals (const RawMesh& mesh, std::vector<float>& normals);
	LegacyPart weld (RawMesh& mesh, const std::vector<unsigned int>& materialOf, const std::vector<char>& relief);

	const Scene& m_scene;
	Reporter& m_report;
	Reporter m_materialReport;
	NodeLines m_skipped { kMaxSkippedLines }, m_notes { kMaxNoteLines };
	std::vector<std::string> m_classLines;
	LegacyMaterials m_materials;
	struct World { Transform transform; bool done = false; };
	std::unordered_map<int64_t, World> m_world;
	// Par objet, une seule lecture quel que soit le nombre de noeuds qui le designent.
	ObjectViews m_views;
	std::unordered_map<int32_t, MeshBlocks> m_meshes;
	std::unordered_map<int32_t, Placement> m_placements;
	std::unordered_map<int32_t, Stack> m_stacks;
};

void Reader::NodeLines::add (const std::string& name, const std::string& text)
{
	const std::string line = "node " + logName (name) + text;
	const auto known = m_lines.find (line);
	if (known != m_lines.end ())
		++known->second;
	else if (m_order.size () < m_max)
		m_order.push_back (m_lines.emplace (line, 1).first);
	else
		++m_unlisted;
}

void Reader::NodeLines::releaseTo (Reporter& report, const std::string& others) const
{
	for (const auto& line : m_order)
		report.once (line->first + (line->second > 1 ? " (" + std::to_string (line->second) + " nodes)" : ""));
	if (m_unlisted != 0)
		report.once (std::to_string (m_unlisted) + others);
}

const Reader::Placement& Reader::placementOf (int32_t controller)
{
	const auto known = m_placements.find (controller);
	if (known != m_placements.end ())
		return known->second;
	Placement& p = m_placements[controller];
	const ClassKey* k = m_scene.classOf ((size_t)controller);
	if (!k || !isPrs (*k))
	{
		p.notes.push_back ("transform controller " + (k ? logName (k->name) : logName ("?")) + " not converted, identity used");
		return p;
	}
	const ObjectViews::View& prs = m_views[controller];
	const Chunk* values[3] = { nullptr, nullptr, nullptr };
	bool animated = false;
	for (uint32_t i = 0; i < 3; ++i)
	{
		const int32_t part = prs.reference (i);
		if (!m_scene.object (part))
			continue;
		const ObjectViews::View& value = m_views[part];
		values[i] = value.find ((uint16_t)(0x2503 + i));
		if (!values[i])
			p.notes.push_back (std::string (i == 0 ? "position" : i == 1 ? "rotation" : "scale")
			                   + " controller without a constant value, identity used");
		// Cles d'animation, telles qu'observees dans un fichier R2.
		animated = animated || value.find (0x2522) || value.find (0x2524);
	}
	if (animated)
		p.notes.push_back ("animation not converted, constant value used");
	p.transform = compose (values[0], values[1], values[2]);
	return p;
}

Transform Reader::local (const Chunk& node, const std::string& name)
{
	const auto refs = slotReferences (node);
	const auto tm = refs.find (0);
	if (tm == refs.end () || !m_scene.object (tm->second))
		return Transform ();
	const Placement& p = placementOf (tm->second);
	for (const std::string& note : p.notes)
		m_notes.add (name, ": " + note);
	return p.transform;
}

// Remonte les parents jusqu'au premier noeud deja connu, au noeud racine ou a une
// boucle, puis compose en redescendant : aucune recursion, la profondeur vient du
// fichier.
Transform Reader::world (int64_t node)
{
	std::vector<int64_t> path;
	Transform top;
	int64_t current = node;
	while (true)
	{
		const auto known = m_world.find (current);
		if (known != m_world.end ())
		{
			// Un noeud vu mais non termine est sur le chemin en cours.
			if (known->second.done)
				top = known->second.transform;
			else
				m_notes.add (utf16ToUtf8 (m_scene.objects[(size_t)current].find (0x0962)), ": parent loop, link ignored");
			break;
		}
		const Chunk* o = m_scene.object (current);
		const ClassKey* k = o ? m_scene.classOf ((size_t)current) : nullptr;
		if (!k || !isNode (*k))
			break;
		m_world.emplace (current, World ());
		path.push_back (current);
		uint32_t parent = 0;
		const Chunk* link = o->find (0x0960);
		if (!link || !link->u32 (0, parent))
			break;
		current = parent;
	}
	for (auto it = path.rbegin (); it != path.rend (); ++it)
	{
		const Chunk& o = m_scene.objects[(size_t)*it];
		top = multiply (top, local (o, utf16ToUtf8 (o.find (0x0962))));
		m_world[*it] = { top, true };
	}
	return top;
}

const Reader::Stack& Reader::stackOf (int32_t object)
{
	const auto known = m_stacks.find (object);
	if (known != m_stacks.end ())
		return known->second;
	Stack& s = m_stacks[object];
	s.ok = readModifierStack (m_scene, object, s.stack, s.err);
	return s;
}

const MeshBlocks& Reader::meshOf (int32_t object)
{
	const auto known = m_meshes.find (object);
	if (known != m_meshes.end ())
		return known->second;
	return m_meshes.emplace (object, meshBlocks (*m_scene.object (object))).first->second;
}

// nullptr si `material` ne designe pas un materiau.
const ClassKey* Reader::materialClass (int32_t material) const
{
	const ClassKey* k = m_scene.object (material) ? m_scene.classOf ((size_t)material) : nullptr;
	return k && isMaterial (*k) ? k : nullptr;
}

// Lit la primitive d'un noeud. false, avec le motif dans `err`, si le noeud est a ecarter.
bool Reader::usablePrimitive (int32_t object, const ModifierStack* stack, int32_t material, const std::string& name,
                              Primitive& out, std::string& err) const
{
	if (!readPrimitive (m_scene, object, out, err))
		return false;
	if (out.kind == PrimitiveKind::box && !materialClass (material) && isDefaultName (name, out.name ()))
		return fail (err, std::string (out.name ()) + " without a material, taken for a scene helper");
	// Un Edit Mesh designe les elements par leur rang ; les autres modificateurs, non.
	if (!out.numbered && stack
	    && std::any_of (stack->entries.begin (), stack->entries.end (),
	                    [] (const ModifierStack::Entry& e) { return e.kind == ModifierKind::editMesh; }))
		return fail (err, std::string (out.name ()) + ": unknown vertex order under an Edit Mesh");
	return true;
}

// Compte les triangles annonces, avant toute allocation. Une liste de faces trop
// courte pour son compte ne coute rien : readMesh la refuse. Un objet a modificateurs
// compte pour le travail de sa pile, et repete le maillage qu'il a pour base. Les faces
// d'une primitive ne sont portees par aucun octet : elles comptent toutes comme repetees,
// sauf celles des noeuds que readObject ecarte sans les construire.
bool Reader::withinBudget ()
{
	uint64_t total = 0, repeated = 0;
	std::set<int32_t> seen;
	for (size_t i = 0; i < m_scene.objects.size (); ++i)
	{
		const ClassKey* k = m_scene.classOf (i);
		if (!k || !isNode (*k))
			continue;
		const auto refs = slotReferences (m_scene.objects[i]);
		const auto link = refs.find (1);
		const Chunk* object = link == refs.end () ? nullptr : m_scene.object (link->second);
		const auto usable = [&] (int32_t base, const ModifierStack* stack, Primitive& primitive) {
			const auto mtl = refs.find (3);
			std::string err;
			return usablePrimitive (base, stack, mtl == refs.end () ? -1 : mtl->second,
			                        utf16ToUtf8 (m_scene.objects[i].find (0x0962)), primitive, err);
		};
		if (object && isDerivedObject (m_scene, *object))
		{
			const Stack& read = stackOf (link->second);
			if (!read.ok)
				continue;
			const ModifierStack& stack = read.stack;
			Primitive primitive;
			const bool made = isPrimitive (*m_scene.classOf ((size_t)stack.base));
			if (made && !usable (stack.base, &stack, primitive))
				continue;
			const MeshSize size = made ? primitive.size () : sizeOf (meshOf (stack.base));
			const StackCost cost = costOf (stack, size);
			total += cost.faces + cost.repeated;
			repeated += cost.repeated + (!seen.insert (stack.base).second ? cost.faces : made ? size.largest () : 0);
			// Mesurer une pile coute deja son travail : on s'arrete au plafond.
			if (total > kMaxTriangles || repeated > kMaxRepeatedTriangles)
				return false;
			continue;
		}
		const ClassKey* ok = object ? m_scene.classOf ((size_t)link->second) : nullptr;
		if (ok && isPrimitive (*ok))
		{
			Primitive primitive;
			if (!usable (link->second, nullptr, primitive))
				continue;
			total += primitive.size ().largest ();
			repeated += primitive.size ().largest ();
			continue;
		}
		if (!ok || !isMeshObject (*ok))
			continue;
		const Chunk* fc = meshOf (link->second).faces;
		uint32_t nf = 0;
		if (!fc || !fc->u32 (0, nf) || (uint64_t)nf * 20 + 4 > fc->size)
			continue;
		total += nf;
		if (!seen.insert (link->second).second)
			repeated += nf;
	}
	return total <= kMaxTriangles && repeated <= kMaxRepeatedTriangles;
}

bool Reader::readObject (int32_t object, int32_t material, RawMesh& mesh, std::string& err)
{
	const bool derived = isDerivedObject (m_scene, *m_scene.object (object));
	const Stack* read = derived ? &stackOf (object) : nullptr;
	if (read && !read->ok)
		return fail (err, read->err);
	const int32_t baseIndex = read ? read->stack.base : object;

	OwnedMesh made;
	MeshBlocks base;
	std::string assumed;   // ID de materiau non etablis, s'ils choisissent le materiau
	if (isPrimitive (*m_scene.classOf ((size_t)baseIndex)))
	{
		Primitive primitive;
		if (!usablePrimitive (baseIndex, read ? &read->stack : nullptr, material, mesh.name, primitive, err))
			return false;
		const ClassKey* mk = materialClass (material);
		if (!primitive.identified && mk && isMultiMaterial (*mk))
			assumed = std::string (primitive.name ()) + ": material IDs assumed, its materials may differ";
		buildPrimitive (primitive, made);
		base = made.blocks ();
	}
	else
		base = meshOf (baseIndex);
	if (!derived)
	{
		if (!assumed.empty ())
			m_notes.add (mesh.name, ": " + assumed);
		return readMesh (base, mesh, err);
	}

	EditedMesh edited;
	std::string note;
	if (!edited.build (m_scene, read->stack, base, note, err))
		return false;
	if (!assumed.empty () && !setsMaterialIds (read->stack))
		note = assumed + (note.empty () ? "" : "; ") + note;
	if (!note.empty ())
		m_notes.add (mesh.name, ": " + note);
	return readMesh (edited.blocks (), mesh, err);
}

bool Reader::readMesh (const MeshBlocks& blocks, RawMesh& mesh, std::string& err)
{
	const Chunk* vc = blocks.vertices;
	const Chunk* fc = blocks.faces;
	uint32_t nv = 0, nf = 0;
	if (!vc || !fc || !vc->u32 (0, nv) || !fc->u32 (0, nf))
	{
		err = "mesh without vertex / face data";
		return false;
	}
	if ((uint64_t)nv * 12 + 4 > vc->size)
	{
		err = "truncated vertex list";
		return false;
	}
	if ((uint64_t)nf * 20 + 4 > fc->size)
	{
		err = "truncated face list";
		return false;
	}
	if (nf == 0)
	{
		err = "mesh without faces";
		return false;
	}

	const Chunk* tv = blocks.uvs;
	const Chunk* tf = blocks.uvFaces;
	uint32_t nt = 0;
	bool hasUv = false;
	if (tv && tf)
	{
		hasUv = tv->u32 (0, nt) && (uint64_t)nt * 12 + 4 <= tv->size && (uint64_t)nf * 12 <= tf->size;
		uint32_t t = 0;
		for (size_t c = 0; hasUv && c < (size_t)nf * 3; ++c)
			hasUv = tf->u32 (4 * c, t) && t < nt;
		if (!hasUv)
			m_notes.add (mesh.name, ": inconsistent UVs ignored");
	}

	mesh.corners.resize ((size_t)nf * 3);
	mesh.smoothing.resize (nf);
	mesh.ids.resize (nf);
	if (hasUv)
		mesh.uvs.resize ((size_t)nf * 6);
	// Seuls les sommets designes par une face sont repris, dans l'ordre de leur
	// premier usage : le cout d'un noeud suit ses faces, quel que soit le nombre de
	// sommets du maillage. Table directe quand elle reste petite devant les faces.
	const bool dense = nv <= (uint64_t)nf * 6;
	std::vector<uint32_t> denseIndex (dense ? nv : 0, kNone);
	std::unordered_map<uint32_t, uint32_t> sparseIndex;
	const auto localIndex = [&] (uint32_t v) {
		uint32_t& index = dense ? denseIndex[v] : sparseIndex.emplace (v, kNone).first->second;
		if (index == kNone)
		{
			index = (uint32_t)(mesh.positions.size () / 3);
			float p[3] = { 0, 0, 0 };
			vc->f32 (4 + 12 * (size_t)v, 3, p);
			mesh.positions.insert (mesh.positions.end (), p, p + 3);
		}
		return index;
	};
	for (size_t f = 0; f < nf; ++f)
	{
		const size_t off = 4 + 20 * f;
		for (size_t c = 0; c < 3; ++c)
		{
			uint32_t v = 0;
			fc->u32 (off + 4 * c, v);
			if (v >= nv)
			{
				err = "vertex index out of range";
				return false;
			}
			mesh.corners[3 * f + c] = localIndex (v);
			if (hasUv)
			{
				uint32_t t = 0;
				float uv[2] = { 0, 0 };
				tf->u32 (4 * (3 * f + c), t);
				tv->f32 (4 + 12 * (size_t)t, 2, uv);
				for (size_t k = 0; k < 2; ++k)
					mesh.uvs[6 * f + 2 * c + k] = std::isfinite (uv[k]) ? uv[k] : 0.f;
			}
		}
		fc->u32 (off + 12, mesh.smoothing[f]);
		uint32_t flags = 0;
		fc->u32 (off + 16, flags);
		mesh.ids[f] = flags >> 16;
	}
	return true;
}

// Materiau de chaque face d'un maillage deja place dans le monde.
void Reader::assignMaterials (int32_t material, RawMesh& mesh)
{
	const bool hasUv = !mesh.uvs.empty ();
	mesh.entries.resize (mesh.ids.size ());
	if (m_materials.usesNormals (material))
	{
		std::vector<float> normals;
		cornerNormals (mesh, normals);
		for (size_t f = 0; f < mesh.ids.size (); ++f)
		{
			double sum[3] = { 0, 0, 0 };
			for (size_t c = 0; c < 9; ++c)
				sum[c % 3] += normals[9 * f + c];
			const double length = std::sqrt (sum[0] * sum[0] + sum[1] * sum[1] + sum[2] * sum[2]);
			mesh.entries[f] = m_materials.entryFor (material, mesh.ids[f], hasUv, length > 0.0 ? sum[2] / length : 0.0);
		}
	}
	else
	{
		std::unordered_map<uint32_t, unsigned int> entryOfId;
		for (size_t f = 0; f < mesh.ids.size (); ++f)
		{
			const auto known = entryOfId.find (mesh.ids[f]);
			mesh.entries[f] = known != entryOfId.end () ? known->second
				: entryOfId.emplace (mesh.ids[f], m_materials.entryFor (material, mesh.ids[f], hasUv)).first->second;
		}
	}
	mesh.ids = std::vector<uint32_t> ();
}

// Normales par coin (3 flottants), unitaires.
void Reader::cornerNormals (const RawMesh& mesh, std::vector<float>& normals)
{
	const size_t nv = mesh.positions.size () / 3;
	const size_t nf = mesh.smoothing.size ();
	using Vector = std::array<double, 3>;
	const auto unit = [] (Vector v, Vector fallback) {
		const double n = std::sqrt (v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
		if (!(n > 0.0))
			return fallback;
		return Vector {{ v[0] / n, v[1] / n, v[2] / n }};
	};

	std::vector<Vector> face (nf);
	for (size_t f = 0; f < nf; ++f)
	{
		const float* a = &mesh.positions[3 * (size_t)mesh.corners[3 * f]];
		const float* b = &mesh.positions[3 * (size_t)mesh.corners[3 * f + 1]];
		const float* c = &mesh.positions[3 * (size_t)mesh.corners[3 * f + 2]];
		const double u[3] = { (double)b[0] - a[0], (double)b[1] - a[1], (double)b[2] - a[2] };
		const double v[3] = { (double)c[0] - a[0], (double)c[1] - a[1], (double)c[2] - a[2] };
		face[f] = {{ u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0] }};
	}

	// Par sommet, une chaine de cumuls : un par ensemble de groupes distinct.
	struct Set { uint32_t groups; unsigned int next; Vector sum; Vector normal; };
	std::vector<Set> sets;
	std::vector<unsigned int> head (nv, kNone);
	std::vector<unsigned int> setOf (3 * nf, kNone);   // kNone : facette
	bool crowded = false;
	for (size_t f = 0; f < nf; ++f)
	{
		const uint32_t groups = mesh.smoothing[f];
		if (groups == 0)
			continue;
		for (size_t c = 0; c < 3; ++c)
		{
			const uint32_t v = mesh.corners[3 * f + c];
			int length = 0;
			unsigned int s = head[v];
			while (s != kNone && sets[s].groups != groups)
			{
				s = sets[s].next;
				++length;
			}
			if (s == kNone)
			{
				if (length >= kMaxSmoothingSets)
				{
					crowded = true;
					continue;
				}
				s = (unsigned int)sets.size ();
				sets.push_back ({ groups, head[v], {{ 0, 0, 0 }}, {{ 0, 0, 0 }} });
				head[v] = s;
			}
			for (size_t k = 0; k < 3; ++k)
				sets[s].sum[k] += face[f][k];
			setOf[3 * f + c] = s;
		}
	}
	if (crowded)
		m_notes.add (mesh.name, ": too many smoothing groups around a vertex, facets used there");
	for (size_t v = 0; v < nv; ++v)
		for (unsigned int s = head[v]; s != kNone; s = sets[s].next)
			for (unsigned int o = head[v]; o != kNone; o = sets[o].next)
				if (sets[o].groups & sets[s].groups)
					for (size_t k = 0; k < 3; ++k)
						sets[s].normal[k] += sets[o].sum[k];

	normals.resize (9 * nf);
	for (size_t f = 0; f < nf; ++f)
	{
		const Vector facet = unit (face[f], {{ 0, 0, 1 }});
		const double area = std::sqrt (face[f][0] * face[f][0] + face[f][1] * face[f][1] + face[f][2] * face[f][2]);
		for (size_t c = 0; c < 3; ++c)
		{
			Vector n = facet;
			const unsigned int s = setOf[3 * f + c];
			if (s != kNone)
			{
				const Vector& sum = sets[s].normal;
				const double length = std::sqrt (sum[0] * sum[0] + sum[1] * sum[1] + sum[2] * sum[2]);
				if (length > 1e-6 * area)
					n = unit (sum, facet);
			}
			for (size_t k = 0; k < 3; ++k)
				normals[9 * f + 3 * c + k] = (float)n[k];
		}
	}
}

// Un sommet par (sommet du fichier, normale, UV) distincts. Sous un materiau a
// relief, un sommet ne sert qu'a UN materiau et a UN sens de parametrisation : la
// tangente, stockee par sommet, serait sinon la moyenne de deux bases opposees.
LegacyPart Reader::weld (RawMesh& mesh, const std::vector<unsigned int>& materialOf, const std::vector<char>& relief)
{
	std::vector<float> normals;
	cornerNormals (mesh, normals);

	LegacyPart part;
	part.name = mesh.name;
	const bool hasUv = !mesh.uvs.empty ();
	const size_t nf = mesh.smoothing.size ();
	std::vector<unsigned int> head (mesh.positions.size () / 3, kNone), next;
	std::vector<uint64_t> basis;   // par sommet produit ; 0 : sans relief
	part.corners.resize (3 * nf);
	part.triMaterial.resize (nf);
	for (size_t f = 0; f < nf; ++f)
	{
		part.triMaterial[f] = materialOf[mesh.entries[f]];
		uint64_t faceBasis = 0;
		if (hasUv && relief[mesh.entries[f]])
		{
			const float* t = &mesh.uvs[6 * f];
			const double area = ((double)t[2] - t[0]) * ((double)t[5] - t[1]) - ((double)t[4] - t[0]) * ((double)t[3] - t[1]);
			faceBasis = 2 * (uint64_t)part.triMaterial[f] + (area < 0.0 ? 2 : 1);
		}
		for (size_t c = 0; c < 3; ++c)
		{
			const uint32_t v = mesh.corners[3 * f + c];
			const float* n = &normals[9 * f + 3 * c];
			float uv[2] = { 0, 0 };
			if (hasUv)
			{
				uv[0] = mesh.uvs[6 * f + 2 * c];
				uv[1] = mesh.uvs[6 * f + 2 * c + 1];
				m_materials.mapUv (mesh.entries[f], uv[0], uv[1]);
			}
			unsigned int s = head[v];
			int searched = 0;
			for (; s != kNone; s = next[s])
			{
				const float* sn = &part.normals[3 * (size_t)s];
				if (basis[s] == faceBasis && sn[0] == n[0] && sn[1] == n[1] && sn[2] == n[2]
				    && (!hasUv || (part.uvs[2 * (size_t)s] == uv[0] && part.uvs[2 * (size_t)s + 1] == uv[1])))
					break;
				if (++searched >= kMaxSlotSearch)
				{
					s = kNone;
					break;
				}
			}
			if (s == kNone)
			{
				s = (unsigned int)next.size ();
				next.push_back (head[v]);
				basis.push_back (faceBasis);
				head[v] = s;
				part.positions.insert (part.positions.end (), &mesh.positions[3 * (size_t)v], &mesh.positions[3 * (size_t)v] + 3);
				part.normals.insert (part.normals.end (), n, n + 3);
				if (hasUv)
					part.uvs.insert (part.uvs.end (), uv, uv + 2);
			}
			part.corners[3 * f + c] = s;
		}
	}
	return part;
}

bool Reader::convert (LegacyModel& model)
{
	if (!withinBudget ())
	{
		m_report.once ("too many triangles in the scene, repeated meshes included: file refused");
		return false;
	}
	std::vector<RawMesh> meshes;
	struct Skipped { int count = 0; std::vector<std::string> names; };
	std::map<std::string, Skipped> skipped;            // deux classes de meme nom se confondent
	std::map<const ClassKey*, Skipped*> skippedClass;   // evite de comparer un nom par noeud
	for (size_t i = 0; i < m_scene.objects.size (); ++i)
	{
		const ClassKey* k = m_scene.classOf (i);
		if (!k || !isNode (*k))
			continue;
		const Chunk& node = m_scene.objects[i];
		const auto refs = slotReferences (node);
		const auto link = refs.find (1);
		if (link == refs.end () || link->second < 0)
			continue;
		const Chunk* object = m_scene.object (link->second);
		const ClassKey* ok = m_scene.classOf ((size_t)link->second);
		if (!object || (!isDerivedObject (m_scene, *object) && (!ok || (!isMeshObject (*ok) && !isPrimitive (*ok)))))
		{
			Skipped*& known = skippedClass[ok];
			if (!known)
				known = &skipped[ok ? ok->name : "?"];
			Skipped& s = *known;
			if (++s.count <= (int)kMaxNamedNodes)
				s.names.push_back (logName (utf16ToUtf8 (node.find (0x0962))));
			continue;
		}

		RawMesh mesh;
		mesh.name = utf16ToUtf8 (node.find (0x0962));
		const auto mtl = refs.find (3);
		std::string err;
		if (!readObject (link->second, mtl == refs.end () ? -1 : mtl->second, mesh, err))
		{
			m_skipped.add (mesh.name, " skipped: " + err);
			continue;
		}

		const Transform m = multiply (world ((int64_t)i),
		                              compose (node.find (0x096A), node.find (0x096B), node.find (0x096C)));
		bool finite = true;
		for (size_t v = 0; v + 2 < mesh.positions.size (); v += 3)
		{
			const std::array<double, 3> p = m.apply ({{ mesh.positions[v], mesh.positions[v + 1], mesh.positions[v + 2] }});
			for (size_t r = 0; r < 3; ++r)
			{
				mesh.positions[v + r] = (float)p[r];
				finite = finite && std::isfinite (mesh.positions[v + r]);
			}
		}
		if (!finite)
		{
			m_skipped.add (mesh.name, " skipped: non-finite coordinates");
			continue;
		}
		if (determinant (m.m) < 0.0)
			for (size_t f = 0; f < mesh.smoothing.size (); ++f)
			{
				std::swap (mesh.corners[3 * f + 1], mesh.corners[3 * f + 2]);
				if (!mesh.uvs.empty ())
				{
					std::swap (mesh.uvs[6 * f + 2], mesh.uvs[6 * f + 4]);
					std::swap (mesh.uvs[6 * f + 3], mesh.uvs[6 * f + 5]);
				}
			}
		assignMaterials (mtl == refs.end () ? -1 : mtl->second, mesh);
		for (size_t c = 0; 2 * c < mesh.uvs.size (); ++c)
			m_materials.extend (mesh.entries[c / 3], mesh.uvs[2 * c], mesh.uvs[2 * c + 1]);
		meshes.push_back (std::move (mesh));
	}
	for (const auto& s : skipped)
	{
		std::string message = std::to_string (s.second.count) + " node(s) with object class " + logName (s.first) + " not converted: ";
		const size_t named = s.second.names.size ();
		for (size_t n = 0; n < named; ++n)
			message += (n == 0 ? "" : ", ") + s.second.names[n];
		m_classLines.push_back (message + ((size_t)s.second.count > named ? "..." : ""));
	}
	if (meshes.empty ())
		return false;

	// Seules les entrees employees par un maillage RETENU donnent un materiau.
	std::vector<char> used (m_materials.size (), 0);
	for (const RawMesh& mesh : meshes)
		for (unsigned int e : mesh.entries)
			used[e] = 1;
	m_materials.convert ();
	std::vector<unsigned int> materialOf (used.size (), 0);
	std::vector<char> relief (used.size (), 0);
	for (size_t e = 0; e < used.size (); ++e)
		if (used[e])
		{
			relief[e] = m_materials.hasRelief ((unsigned int)e);
			materialOf[e] = (unsigned int)model.materials.size ();
			model.materials.push_back (m_materials.take ((unsigned int)e));
		}

	model.parts.reserve (meshes.size ());
	for (RawMesh& mesh : meshes)
	{
		model.parts.push_back (weld (mesh, materialOf, relief));
		mesh = RawMesh ();
	}
	return true;
}

} // namespace

bool readLegacyScene (const Scene& scene, const char* filename, Reporter& report, LegacyModel& model)
{
	Reader reader (scene, filename, report);
	if (reader.read (model))
		return true;
	report.once ("no supported mesh in " + io_guard::forLog (filename));
	return false;
}

} // namespace cgmax
