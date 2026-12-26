// ============================================================================
//  3ds Max R1 et R2 : maillages et transformations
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
//   Objet a modificateurs (bloc 0x2032, hors de la table des classes) : un maillage
//     sous des Edit Mesh se lit une fois edite ; toute autre pile fait ecarter le
//     noeud (max_legacy_edit_mesh.cpp).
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

#include "io_path_guard.h"

#include <array>
#include <cmath>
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
	if (m_seen.insert (message).second)
		std::fprintf (stderr, "%s: %s\n", m_caller.c_str (), message.c_str ());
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

bool isPrs (const ClassKey& k) { return k.is (0x2005, 0, 0x9008); }

// ---------- Transformations -------------------------------------------------------

using Matrix3 = std::array<std::array<double, 3>, 3>;

struct Transform
{
	Matrix3 m {{ {{ 1, 0, 0 }}, {{ 0, 1, 0 }}, {{ 0, 0, 1 }} }};
	std::array<double, 3> t {{ 0, 0, 0 }};
};

Matrix3 multiply (const Matrix3& a, const Matrix3& b)
{
	Matrix3 r {};
	for (size_t i = 0; i < 3; ++i)
		for (size_t j = 0; j < 3; ++j)
			for (size_t k = 0; k < 3; ++k)
				r[i][j] += a[i][k] * b[k][j];
	return r;
}

Transform multiply (const Transform& a, const Transform& b)
{
	Transform r;
	r.m = multiply (a.m, b.m);
	for (size_t i = 0; i < 3; ++i)
		r.t[i] = a.m[i][0] * b.t[0] + a.m[i][1] * b.t[1] + a.m[i][2] * b.t[2] + a.t[i];
	return r;
}

double determinant (const Matrix3& m)
{
	return m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1])
	     - m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0])
	     + m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
}

// Quaternion de Max (x, y, z, w) -> matrice en vecteurs colonnes : formule
// standard appliquee au CONJUGUE. Un quaternion nul donne l'identite.
Matrix3 rotation (const float q[4])
{
	const double n = std::sqrt ((double)q[0] * q[0] + (double)q[1] * q[1] + (double)q[2] * q[2] + (double)q[3] * q[3]);
	if (!(n > 1e-12) || !std::isfinite (n))
		return Transform ().m;
	const double x = -q[0] / n, y = -q[1] / n, z = -q[2] / n, w = q[3] / n;
	return {{ {{ 1 - 2 * (y * y + z * z), 2 * (x * y - z * w),     2 * (x * z + y * w) }},
	          {{ 2 * (x * y + z * w),     1 - 2 * (x * x + z * z), 2 * (y * z - x * w) }},
	          {{ 2 * (x * z - y * w),     2 * (y * z + x * w),     1 - 2 * (x * x + y * y) }} }};
}

// T . R . (A S At) ; un bloc absent ou trop court vaut l'identite.
Transform compose (const Chunk* position, const Chunk* orientation, const Chunk* scale)
{
	float p[3] = { 0, 0, 0 }, q[4] = { 0, 0, 0, 1 }, s[7] = { 1, 1, 1, 0, 0, 0, 1 };
	if (position)
		position->f32 (0, 3, p);
	if (orientation)
		orientation->f32 (0, 4, q);
	if (scale && !scale->f32 (0, 7, s))
		scale->f32 (0, 3, s);

	const Matrix3 axis = rotation (s + 3);
	Matrix3 stretch {};
	for (size_t i = 0; i < 3; ++i)
		for (size_t j = 0; j < 3; ++j)
			for (size_t k = 0; k < 3; ++k)
				stretch[i][j] += axis[i][k] * s[k] * axis[j][k];
	Transform r;
	r.m = multiply (rotation (q), stretch);
	r.t = {{ p[0], p[1], p[2] }};
	return r;
}

class Reader
{
public:
	Reader (const Scene& scene, const char* filename, Reporter& report)
		: m_scene (scene), m_report (report), m_materials (scene, filename, report) {}

	bool read (LegacyModel& model);

private:
	struct RawMesh
	{
		std::string name;
		std::vector<float> positions;         // monde
		std::vector<uint32_t> corners;
		std::vector<uint32_t> smoothing;      // par face
		std::vector<unsigned int> entries;    // par face, entree de LegacyMaterials
		std::vector<float> uvs;               // 2 par coin, brutes ; vide sans UV
	};

	Transform local (const Chunk& node, const std::string& name);
	Transform world (int64_t node);
	const MeshBlocks& meshOf (int32_t object);
	bool withinBudget ();
	bool readObject (int32_t object, int32_t material, RawMesh& mesh, std::string& err);
	bool readMesh (const MeshBlocks& blocks, int32_t material, RawMesh& mesh, std::string& err);
	void cornerNormals (const RawMesh& mesh, std::vector<float>& normals);
	LegacyPart weld (RawMesh& mesh, const std::vector<unsigned int>& materialOf, const std::vector<char>& relief);

	const Scene& m_scene;
	Reporter& m_report;
	LegacyMaterials m_materials;
	struct World { Transform transform; bool done = false; };
	std::unordered_map<int64_t, World> m_world;
	std::unordered_map<int32_t, MeshBlocks> m_meshes;
};

Transform Reader::local (const Chunk& node, const std::string& name)
{
	const auto refs = slotReferences (node);
	const auto tm = refs.find (0);
	const Chunk* prs = tm == refs.end () ? nullptr : m_scene.object (tm->second);
	if (!prs)
		return Transform ();
	const ClassKey* k = m_scene.classOf ((size_t)tm->second);
	if (!k || !isPrs (*k))
	{
		m_report.once ("node " + logName (name) + ": transform controller " + (k ? logName (k->name) : logName ("?"))
		               + " not converted, identity used");
		return Transform ();
	}
	const auto parts = slotReferences (*prs);
	const Chunk* values[3] = { nullptr, nullptr, nullptr };
	for (uint32_t i = 0; i < 3; ++i)
	{
		const auto r = parts.find (i);
		const Chunk* controller = r == parts.end () ? nullptr : m_scene.object (r->second);
		if (!controller)
			continue;
		values[i] = controller->find ((uint16_t)(0x2503 + i));
		if (!values[i])
			m_report.once ("node " + logName (name) + ": " + (i == 0 ? "position" : i == 1 ? "rotation" : "scale")
			               + " controller without a constant value, identity used");
		// Cles d'animation, telles qu'observees dans un fichier R2.
		if (controller->find (0x2522) || controller->find (0x2524))
			m_report.once ("node " + logName (name) + ": animation not converted, constant value used");
	}
	return compose (values[0], values[1], values[2]);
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
				m_report.once ("node " + logName (utf16ToUtf8 (m_scene.objects[(size_t)current].find (0x0962)))
				               + ": parent loop, link ignored");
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

// Un objet designe par plusieurs noeuds n'est fouille qu'une fois.
const MeshBlocks& Reader::meshOf (int32_t object)
{
	const auto known = m_meshes.find (object);
	if (known != m_meshes.end ())
		return known->second;
	return m_meshes.emplace (object, meshBlocks (*m_scene.object (object))).first->second;
}

// Compte les triangles annonces, avant toute allocation. Une liste de faces trop
// courte pour son compte ne coute rien : readMesh la refuse. Un objet a modificateurs
// compte pour le travail de sa pile, et repete le maillage qu'il a pour base.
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
		if (object && isDerivedObject (m_scene, *object))
		{
			ModifierStack stack;
			std::string err;
			if (!readModifierStack (m_scene, link->second, stack, err))
				continue;
			const StackCost cost = costOf (stack, meshOf (stack.base));
			total += cost.faces + cost.repeated;
			repeated += cost.repeated + (seen.insert (stack.base).second ? 0 : cost.faces);
			// Mesurer une pile coute deja son travail : on s'arrete au plafond.
			if (total > kMaxTriangles || repeated > kMaxRepeatedTriangles)
				return false;
			continue;
		}
		const ClassKey* ok = object ? m_scene.classOf ((size_t)link->second) : nullptr;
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
	if (!isDerivedObject (m_scene, *m_scene.object (object)))
		return readMesh (meshOf (object), material, mesh, err);

	ModifierStack stack;
	EditedMesh edited;
	std::string note;
	if (!readModifierStack (m_scene, object, stack, err) || !edited.build (stack, meshOf (stack.base), note, err))
		return false;
	if (!note.empty ())
		m_report.once ("node " + logName (mesh.name) + ": " + note);
	return readMesh (edited.blocks (), material, mesh, err);
}

bool Reader::readMesh (const MeshBlocks& blocks, int32_t material, RawMesh& mesh, std::string& err)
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
			m_report.once ("node " + logName (mesh.name) + ": inconsistent UVs ignored");
	}

	mesh.corners.resize ((size_t)nf * 3);
	mesh.smoothing.resize (nf);
	mesh.entries.resize (nf);
	if (hasUv)
		mesh.uvs.resize ((size_t)nf * 6);
	std::unordered_map<uint32_t, unsigned int> entryOfId;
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
		const uint32_t id = flags >> 16;
		const auto known = entryOfId.find (id);
		mesh.entries[f] = known != entryOfId.end () ? known->second
			: entryOfId.emplace (id, m_materials.entryFor (material, id, hasUv)).first->second;
	}
	return true;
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
					m_report.once ("node " + logName (mesh.name) + ": too many smoothing groups around a vertex, facets used there");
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

bool Reader::read (LegacyModel& model)
{
	if (!withinBudget ())
	{
		m_report.once ("too many triangles in the scene, repeated meshes included: file refused");
		return false;
	}
	std::vector<RawMesh> meshes;
	std::map<const ClassKey*, int> skippedClasses;   // classe d'objet -> nombre de noeuds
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
		if (!object || (!isDerivedObject (m_scene, *object) && (!ok || !isMeshObject (*ok))))
		{
			++skippedClasses[ok];
			continue;
		}

		RawMesh mesh;
		mesh.name = utf16ToUtf8 (node.find (0x0962));
		const auto mtl = refs.find (3);
		std::string err;
		if (!readObject (link->second, mtl == refs.end () ? -1 : mtl->second, mesh, err))
		{
			m_report.once ("node " + logName (mesh.name) + " skipped: " + err);
			continue;
		}

		const Transform m = multiply (world ((int64_t)i),
		                              compose (node.find (0x096A), node.find (0x096B), node.find (0x096C)));
		bool finite = true;
		for (size_t v = 0; v + 2 < mesh.positions.size (); v += 3)
		{
			const double p[3] = { mesh.positions[v], mesh.positions[v + 1], mesh.positions[v + 2] };
			for (size_t r = 0; r < 3; ++r)
			{
				mesh.positions[v + r] = (float)(m.m[r][0] * p[0] + m.m[r][1] * p[1] + m.m[r][2] * p[2] + m.t[r]);
				finite = finite && std::isfinite (mesh.positions[v + r]);
			}
		}
		if (!finite)
		{
			m_report.once ("node " + logName (mesh.name) + " skipped: non-finite coordinates");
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
		for (size_t c = 0; 2 * c < mesh.uvs.size (); ++c)
			m_materials.extend (mesh.entries[c / 3], mesh.uvs[2 * c], mesh.uvs[2 * c + 1]);
		meshes.push_back (std::move (mesh));
	}
	std::map<std::string, int> skipped;   // deux classes de meme nom se confondent
	for (const auto& s : skippedClasses)
		skipped[s.first ? s.first->name : "?"] += s.second;
	for (const auto& s : skipped)
		m_report.once (std::to_string (s.second) + " node(s) with object class " + logName (s.first) + " not converted");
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
