// ============================================================================
//  3ds Max (.max) import -- PARTIEL
// ============================================================================
//
// Deux points d'entree (mesh_io.h), comme pour le FBX :
//
//   * MeshIO::import_max_parts : un Mesh par noeud lu. C'est ce que sert
//     VMeshesIO::load ;
//   * MeshIO::import_max : tous ces noeuds fusionnes en un seul Mesh. C'est ce
//     que sert Mesh::load (natif).
//
// Il n'existe ni specification publique ni bibliotheque libre de reference :
// ce lecteur a ete ecrit a partir de l'OBSERVATION de fichiers .max (format de
// donnees, aucun code ni SDK Autodesk). Il lit ce qui est STOCKE dans le
// fichier ; de ce que 3ds Max recalcule a l'ouverture, il ne refait que les
// primitives et les modificateurs cites ci-dessous. Le conteneur est commun (max_file.h) ; la suite depend de la version,
// donnee par le nom de la table des classes.
//
// 3ds Max R1 et R2, 1997-1999 (ClassDirectory, ClassDirectory2) -- max_legacy.cpp,
// max_legacy_edit_mesh.cpp, max_legacy_transform.cpp, max_legacy_primitives.cpp et
// max_legacy_materials.cpp :
//   lu       : MeshObject et Editable Mesh (sommets, faces, UV, ID de materiau,
//              groupes de lissage), Box, Tube, Cylinder et demi-Sphere, eventuellement sous des
//              modificateurs Edit Mesh, XForm et Normal, qui sont APPLIQUES ; transformations
//              du noeud et de ses parents APPLIQUEES, materiaux Standard et Multi/Sub-Object en MaterialPbr, cartes de
//              diffuse et d'opacite (Bitmap, Mask, Composite) cherchees a cote du
//              .max puis dans maps/ ; relief en carte de normales, avec les
//              tangentes du maillage ;
//   SIGNALE  : UVW Map, dont le plaquage n'est pas refait, et Smooth, dont les groupes de
//              lissage ne le sont pas : l'objet est rendu, sa texture ou son ombrage peut
//              differer. Autres classes d'objets (cameras,
//              lumieres, assistants, autres primitives), tout autre MODIFICATEUR, tout
//              Edit Mesh, XForm, Normal ou primitive dont une donnee n'est pas comprise, Box
//              sans materiau et au nom par defaut : l'objet est IGNORE, jamais rendu sous sa forme
//              de base ; autres canaux de carte, autres classes de carte,
//              animation, textures absentes.
//
// Versions suivantes (ClassDirectory3) -- ce fichier :
//   lu       : Editable Poly (sommets, polygones triangules), nom du noeud,
//              materiau Standard (nom + couleur diffuse du shader Blinn/Phong) ;
//   SIGNALE  : tout noeud dont l'objet n'est pas un Editable Poly (primitives,
//              objets a MODIFICATEURS, Editable Mesh...) est IGNORE avec un
//              message sur stderr -- jamais remplace en silence par sa forme de
//              base ; idem pour une transformation non identite (non appliquee)
//              et un materiau autre que Standard (gris par defaut) ;
//   absent   : textures et UV, Multi/Sub-Object (ID de materiau par face
//              ignore), animation.
//
// Unites : les coordonnees sont reprises telles quelles, 1 unite Max = 1 mm du
// depot.
//
// Valide sur quatre fichiers reels R1 et R2, un seul fichier reel de version
// posterieure (3ds Max 2018, un Editable Poly, un Standard) et des fichiers
// synthetiques (test/data/max/). Voir test/tu_cgmesh_io_max.cpp.
// ============================================================================

#include "mesh_io.h"
#include "mesh.h"
#include "material.h"
#include "max_file.h"
#include "max_legacy.h"
#include "material_pbr.h"
#include "tangents.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace {

using cgmax::asFloat;
using cgmax::Chunk;
using cgmax::ClassKey;
using cgmax::isNode;
using cgmax::isStandardMtl;
using cgmax::loadScene;
using cgmax::refList;
using cgmax::refMap;
using cgmax::Scene;
using cgmax::utf16ToUtf8;

// ---------- Classes reconnues ---------------------------------------------------

constexpr uint32_t kSuperGeom     = 0x0010;
constexpr uint32_t kSuperShader   = 0x10B0;
constexpr uint32_t kSuperPB2      = 0x0082;

bool isEditablePoly (const ClassKey& k) { return k.is (0x1BF8338D, 0x192F6098, kSuperGeom); }

// ---------- Editable Poly --------------------------------------------------------

// Polygone triangule par ses diagonales (indices LOCAUX, par paires) : chaque
// diagonale coupe le sous-polygone qui contient ses deux extremites. A defaut
// (pas de diagonales, ou incoherentes), eventail depuis le premier coin.
void triangulate (const std::vector<uint32_t>& poly, const std::vector<uint32_t>& diag,
                  std::vector<uint32_t>& tris)
{
	const size_t k = poly.size ();
	std::vector<std::vector<uint32_t>> pieces (1);
	for (uint32_t i = 0; i < k; ++i)
		pieces[0].push_back (i);

	for (size_t d = 0; d + 1 < diag.size (); d += 2)
	{
		const uint32_t a = diag[d], b = diag[d + 1];
		for (size_t p = 0; p < pieces.size (); ++p)
		{
			std::vector<uint32_t>& piece = pieces[p];
			size_t ia = piece.size (), ib = piece.size ();
			for (size_t i = 0; i < piece.size (); ++i)
			{
				if (piece[i] == a) ia = i;
				if (piece[i] == b) ib = i;
			}
			if (ia == piece.size () || ib == piece.size ())
				continue;
			if (ia > ib)
				std::swap (ia, ib);
			if (ib - ia < 2 || (ia == 0 && ib == piece.size () - 1))
				break;   // cote, pas diagonale : ignoree
			std::vector<uint32_t> first (piece.begin () + ia, piece.begin () + ib + 1);
			std::vector<uint32_t> second (piece.begin (), piece.begin () + ia + 1);
			second.insert (second.end (), piece.begin () + ib, piece.end ());
			piece = std::move (first);
			pieces.push_back (std::move (second));
			break;
		}
	}
	for (const auto& piece : pieces)
		for (size_t i = 1; i + 1 < piece.size (); ++i)
		{
			tris.push_back (poly[piece[0]]);
			tris.push_back (poly[piece[i]]);
			tris.push_back (poly[piece[i + 1]]);
		}
}

struct Part
{
	std::string name;
	std::vector<float> positions;
	std::vector<unsigned int> corners;
	std::unique_ptr<Material> material;
};

bool readEditablePoly (const Chunk& obj, Part& part, std::string& err)
{
	const Chunk* geo = obj.find (0x08FE);
	const Chunk* vc  = geo ? geo->find (0x0100) : nullptr;
	const Chunk* fc  = geo ? geo->find (0x011A) : nullptr;
	if (!vc || !fc || vc->container || fc->container)
	{
		err = "Editable Poly without vertex / face data";
		return false;
	}

	// Sommets : u32 n, puis n x { u32 drapeaux, 3 x f32 }.
	uint32_t nv;
	if (!vc->u32 (0, nv) || (uint64_t)nv * 16 + 4 > vc->size)
	{
		err = "truncated vertex list";
		return false;
	}
	part.positions.resize ((size_t)nv * 3);
	for (size_t i = 0; i < nv; ++i)
		for (size_t c = 0; c < 3; ++c)
		{
			uint32_t u;
			vc->u32 (4 + 16 * i + 4 + 4 * c, u);
			part.positions[3 * i + c] = asFloat (u);
		}

	// Polygones : u32 n, puis { u32 k, k x u32 sommets, u16 drapeaux,
	//   [0x01 : u32] [0x08 : u16 ID materiau] [0x10 : u32 groupes de lissage]
	//   [0x20 : 2(k-3) x u32 diagonales] }.
	uint32_t nf;
	if (!fc->u32 (0, nf))
	{
		err = "truncated face list";
		return false;
	}
	size_t off = 4;
	std::vector<uint32_t> poly, diag;
	part.corners.reserve ((size_t)nf * 3);
	for (uint32_t f = 0; f < nf; ++f)
	{
		uint32_t k;
		if (!fc->u32 (off, k) || k > (fc->size - off) / 4)
		{
			err = "truncated face list";
			return false;
		}
		off += 4;
		poly.resize (k);
		for (uint32_t i = 0; i < k; ++i)
		{
			fc->u32 (off, poly[i]);
			off += 4;
			if (poly[i] >= nv)
			{
				err = "vertex index out of range";
				return false;
			}
		}
		if (off + 2 > fc->size)
		{
			err = "truncated face list";
			return false;
		}
		const uint16_t flags = (uint16_t)(fc->data[off] | (fc->data[off + 1] << 8));
		off += 2;
		if (flags & ~0x39u)
		{
			// Un drapeau inconnu porte une charge de taille inconnue : la suite
			// de la liste n'est plus lisible.
			char buf[64];
			std::snprintf (buf, sizeof (buf), "unknown face flags 0x%x", flags);
			err = buf;
			return false;
		}
		if (flags & 0x01) off += 4;
		if (flags & 0x08) off += 2;
		if (flags & 0x10) off += 4;
		diag.clear ();
		if ((flags & 0x20) && k > 3)
		{
			const size_t nd = 2 * ((size_t)k - 3);
			if (off > fc->size || (fc->size - off) / 4 < nd)
			{
				err = "truncated face list";
				return false;
			}
			diag.resize (nd);
			for (size_t i = 0; i < nd; ++i)
			{
				fc->u32 (off, diag[i]);
				off += 4;
				if (diag[i] >= k)
					diag[i] = 0;   // incoherent : diagonale neutralisee
			}
		}
		if (off > fc->size)
		{
			err = "truncated face list";
			return false;
		}
		if (k >= 3)
			triangulate (poly, diag, part.corners);
	}
	if (part.corners.empty ())
	{
		err = "Editable Poly without polygons";
		return false;
	}
	return true;
}

// ---------- Transformations ------------------------------------------------------

bool isZero (float v) { return std::fabs (v) < 1e-6f; }

// La transformation n'est PAS appliquee : on verifie seulement qu'elle est
// l'identite, et on le signale sinon. Sont regardes : le decalage d'objet du
// noeud (0x096a position, 0x096b quaternion, 0x096c echelle) et les valeurs
// constantes des controleurs du PRS (Bezier Float 0x2501, Bezier Scale 0x2505).
bool chunkIsIdentityFloats (const Chunk* c, const std::vector<float>& expect)
{
	if (!c || c->container || c->size < 4 * expect.size ())
		return true;   // absent : rien a redire
	for (size_t i = 0; i < expect.size (); ++i)
	{
		uint32_t u;
		c->u32 (4 * i, u);
		if (!isZero (asFloat (u) - expect[i]))
			return false;
	}
	return true;
}

bool controllerIsIdentity (const Scene& scene, int32_t idx, int depth)
{
	const Chunk* o = scene.object (idx);
	if (!o || depth > 8)
		return true;
	// Bezier Float : valeur dans 0x7127 / 0x2501.
	if (const Chunk* k = o->find (0x7127))
		if (!chunkIsIdentityFloats (k->find (0x2501), { 0.f }))
			return false;
	// Bezier Scale : 3 facteurs + quaternion d'axe.
	if (!chunkIsIdentityFloats (o->find (0x2505), { 1.f, 1.f, 1.f }))
		return false;
	for (int32_t r : refList (*o))
		if (r >= 0 && !controllerIsIdentity (scene, r, depth + 1))
			return false;
	for (const auto& r : refMap (*o))
		if (r.second >= 0 && !controllerIsIdentity (scene, r.second, depth + 1))
			return false;
	return true;
}

bool nodeTransformIsIdentity (const Scene& scene, const Chunk& node)
{
	if (!chunkIsIdentityFloats (node.find (0x096A), { 0.f, 0.f, 0.f })
	    || !chunkIsIdentityFloats (node.find (0x096B), { 0.f, 0.f, 0.f, 1.f })
	    || !chunkIsIdentityFloats (node.find (0x096C), { 1.f, 1.f, 1.f }))
		return false;
	const auto refs = refMap (node);
	const auto tm = refs.find (0);
	return tm == refs.end () || controllerIsIdentity (scene, tm->second, 0);
}

// ---------- Materiaux --------------------------------------------------------------

// Couleur d'un ParamBlock2 : bloc 0x100e de 27 octets, u16 index de parametre,
// couleur 3 x f32 a l'offset 15.
bool pb2Color (const Chunk& pb, uint16_t param, float rgb[3])
{
	for (const Chunk& c : pb.children)
	{
		if (c.id != 0x100E || c.container || c.size != 27)
			continue;
		if ((uint16_t)(c.data[0] | (c.data[1] << 8)) != param)
			continue;
		for (int i = 0; i < 3; ++i)
		{
			uint32_t u;
			c.u32 (15 + 4 * i, u);
			rgb[i] = asFloat (u);
		}
		return true;
	}
	return false;
}

float clamp01 (float v)
{
	return v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
}

std::unique_ptr<Material> convertMaterial (const Scene& scene, int32_t idx, const std::string& nodeName)
{
	auto m = std::make_unique<MaterialColorExt> ();
	float d[3] = { 0.8f, 0.8f, 0.8f };
	std::string name = "max_material";

	const Chunk* mtl = scene.object (idx);
	const ClassKey* k = idx >= 0 ? scene.classOf ((size_t)idx) : nullptr;
	if (mtl && k && isStandardMtl (*k))
	{
		if (const Chunk* base = mtl->find (0x4000))
		{
			const std::string n = utf16ToUtf8 (base->find (0x4001));
			if (!n.empty ())
				name = n;
		}
		// Standard : reference 2 = shader (Blinn, Phong...), dont la reference 0
		// est le ParamBlock2 des couleurs (0 ambiante, 1 diffuse, 2 speculaire).
		const auto refs = refList (*mtl);
		const int32_t shader = refs.size () > 2 ? refs[2] : -1;
		const ClassKey* sk = shader >= 0 ? scene.classOf ((size_t)shader) : nullptr;
		bool ok = false;
		if (sk && sk->super == kSuperShader)
		{
			const auto srefs = refList (*scene.object (shader));
			const int32_t pb = srefs.empty () ? -1 : srefs[0];
			const ClassKey* pk = pb >= 0 ? scene.classOf ((size_t)pb) : nullptr;
			if (pk && pk->super == kSuperPB2)
				ok = pb2Color (*scene.object (pb), 1, d);
		}
		if (!ok)
			std::fprintf (stderr, "MeshIO::import_max: material \"%s\" of node \"%s\": diffuse colour not found, grey used\n",
			              name.c_str (), nodeName.c_str ());
	}
	else if (mtl && k)
	{
		std::fprintf (stderr, "MeshIO::import_max: material class \"%s\" of node \"%s\" not supported, grey used\n",
		              k->name.c_str (), nodeName.c_str ());
	}

	m->SetName (name);
	m->SetAmbient (0.2f * clamp01 (d[0]), 0.2f * clamp01 (d[1]), 0.2f * clamp01 (d[2]), 1.f);
	m->SetDiffuse (clamp01 (d[0]), clamp01 (d[1]), clamp01 (d[2]), 1.f);
	// Brillance du Blinn non decodee : pas de speculaire (cf. import_fbx).
	m->SetSpecular (0.f, 0.f, 0.f, 1.f);
	m->SetShininess (0.f);
	return m;
}

// ---------- Scene -> pieces ----------------------------------------------------------

bool openScene (const char* filename, Scene& scene, const char* caller)
{
	if (!filename)
		return false;
	std::string err;
	if (loadScene (filename, scene, err))
		return true;
	std::fprintf (stderr, "%s: %s: %s\n", caller, filename, err.c_str ());
	return false;
}

bool readParts (const Scene& scene, const char* filename, std::vector<Part>& parts, const char* caller)
{
	std::string err;
	for (size_t i = 0; i < scene.objects.size (); ++i)
	{
		const ClassKey* k = scene.classOf (i);
		if (!k || !isNode (*k))
			continue;
		const Chunk& node = scene.objects[i];
		const std::string name = utf16ToUtf8 (node.find (0x0962));
		const auto refs = refMap (node);

		// Emplacement 1 : l'objet (absent sur le noeud racine).
		const auto obj = refs.find (1);
		if (obj == refs.end ())
			continue;
		const ClassKey* ok = scene.classOf ((size_t)obj->second);
		if (!ok || !isEditablePoly (*ok))
		{
			std::fprintf (stderr, "%s: node \"%s\" skipped: object class \"%s\" not supported "
			              "(only Editable Poly without modifiers)\n",
			              caller, name.c_str (), ok ? ok->name.c_str () : "?");
			continue;
		}

		Part part;
		part.name = name;
		if (!readEditablePoly (*scene.object (obj->second), part, err))
		{
			std::fprintf (stderr, "%s: node \"%s\" skipped: %s\n", caller, name.c_str (), err.c_str ());
			continue;
		}
		if (!nodeTransformIsIdentity (scene, node))
			std::fprintf (stderr, "%s: node \"%s\": non-identity transform NOT applied\n", caller, name.c_str ());

		const auto mtl = refs.find (3);
		part.material = convertMaterial (scene, mtl == refs.end () ? -1 : mtl->second, name);
		parts.push_back (std::move (part));
	}

	if (parts.empty ())
	{
		std::fprintf (stderr, "%s: no supported mesh in %s\n", caller, filename);
		return false;
	}
	return true;
}

Mesh* buildMesh (std::vector<Part*> parts)
{
	size_t nVertices = 0, nCorners = 0;
	for (const Part* p : parts)
	{
		nVertices += p->positions.size () / 3;
		nCorners += p->corners.size ();
	}
	if (nCorners == 0)
		return nullptr;

	std::vector<float> positions;
	std::vector<unsigned int> corners;
	positions.reserve (3 * nVertices);
	corners.reserve (nCorners);
	for (const Part* p : parts)
	{
		const unsigned int vOff = (unsigned int)(positions.size () / 3);
		positions.insert (positions.end (), p->positions.begin (), p->positions.end ());
		for (unsigned int v : p->corners)
			corners.push_back (v + vOff);
	}

	auto* mesh = new Mesh ();
	mesh->Init ((unsigned int)nVertices, 0);
	mesh->SetVertices (std::move (positions));
	mesh->SetTriangleFaces (std::move (corners));
	mesh->SetName (parts.size () == 1 ? parts[0]->name : std::string ());

	size_t tri = 0;
	for (Part* p : parts)
	{
		const int matId = (int)mesh->GetNMaterials ();
		mesh->Material_Add (p->material.release ());
		const size_t n = p->corners.size () / 3;
		for (size_t t = 0; t < n; ++t, ++tri)
			mesh->FaceAt ((unsigned int)tri)->SetMaterialId (matId);
	}
	mesh->ComputeNormals ();
	return mesh;
}

// ---------- Scenes R1 et R2 -----------------------------------------------------------

// Pose les pieces dans `mesh`, sommets et materiaux concatenes. Les materiaux de
// `model` designes par les pieces sont CLONES : les images restent partagees.
void fillLegacyMesh (Mesh& mesh, const std::vector<const cgmax::LegacyPart*>& parts, const cgmax::LegacyModel& model)
{
	std::vector<float> positions, normals, uvs;
	std::vector<unsigned int> corners;
	size_t nVertices = 0, nCorners = 0;
	bool anyUv = false;
	for (const cgmax::LegacyPart* p : parts)
	{
		nVertices += p->positions.size () / 3;
		nCorners += p->corners.size ();
		anyUv = anyUv || !p->uvs.empty ();
	}
	positions.reserve (3 * nVertices);
	normals.reserve (3 * nVertices);
	corners.reserve (nCorners);
	if (anyUv)
		uvs.reserve (2 * nVertices);
	for (const cgmax::LegacyPart* p : parts)
	{
		const unsigned int offset = (unsigned int)(positions.size () / 3);
		positions.insert (positions.end (), p->positions.begin (), p->positions.end ());
		normals.insert (normals.end (), p->normals.begin (), p->normals.end ());
		for (unsigned int v : p->corners)
			corners.push_back (v + offset);
		if (anyUv)
		{
			uvs.insert (uvs.end (), p->uvs.begin (), p->uvs.end ());
			uvs.resize (2 * (positions.size () / 3), 0.f);   // piece sans UV
		}
	}

	mesh.Init ((unsigned int)nVertices, 0);
	mesh.SetVertices (std::move (positions));
	mesh.SetTriangleFaces (std::move (corners));

	constexpr unsigned int kUnset = 0xFFFFFFFFu;
	std::vector<unsigned int> materialOf (model.materials.size (), kUnset);
	unsigned int tri = 0;
	for (const cgmax::LegacyPart* p : parts)
		for (unsigned int m : p->triMaterial)
		{
			if (materialOf[m] == kUnset)
				materialOf[m] = mesh.Material_Add (model.materials[m]->clone ().release ());
			auto face = mesh.FaceAt (tri++);
			face->SetMaterialId ((int)materialOf[m]);
			// UV paralleles aux sommets : les indices de coin sont ceux des sommets.
			if (!p->uvs.empty ())
			{
				face->SetUsesTextureCoordinates (true);
				face->InitTexCoord ();
			}
		}
	if (anyUv)
		mesh.SetTextureCoordinates (std::move (uvs), (unsigned int)nVertices);

	// ComputeNormals pose les normales de FACE ; celles des sommets portent les
	// groupes de lissage du fichier.
	mesh.ComputeNormals ();
	mesh.SetVertexNormals (std::move (normals));

	// Les tangentes en dernier : elles se derivent des normales et des UV ci-dessus.
	bool relief = false;
	for (unsigned int m = 0; m < mesh.GetNMaterials (); ++m)
		if (const auto* pbr = dynamic_cast<const MaterialPbr*> (mesh.GetMaterial (m)))
			relief = relief || pbr->HasMap (cgpbr::MapSlot::normal);
	if (relief)
		generateTangents (mesh);
}

}  // namespace

bool MeshIO::import_max_parts (const char* filename, std::vector<Mesh*>& meshes)
{
	constexpr const char* caller = "MeshIO::import_max_parts";
	Scene scene;
	if (!openScene (filename, scene, caller))
		return false;
	if (scene.release != cgmax::Release::modern)
	{
		cgmax::Reporter report (caller);
		cgmax::LegacyModel model;
		if (!cgmax::readLegacyScene (scene, filename, report, model))
			return false;
		for (const cgmax::LegacyPart& p : model.parts)
		{
			auto mesh = std::make_unique<Mesh> ();
			fillLegacyMesh (*mesh, { &p }, model);
			mesh->SetName (p.name);
			meshes.push_back (mesh.release ());
		}
		return true;
	}

	std::vector<Part> parts;
	if (!readParts (scene, filename, parts, caller))
		return false;
	for (Part& p : parts)
		if (Mesh* m = buildMesh ({ &p }))
			meshes.push_back (m);
	return !meshes.empty ();
}

int MeshIO::import_max (Mesh& mesh, const char* filename)
{
	constexpr const char* caller = "MeshIO::import_max";
	Scene scene;
	if (!openScene (filename, scene, caller))
		return -1;
	if (scene.release != cgmax::Release::modern)
	{
		cgmax::Reporter report (caller);
		cgmax::LegacyModel model;
		if (!cgmax::readLegacyScene (scene, filename, report, model))
			return -1;
		std::vector<const cgmax::LegacyPart*> all;
		for (const cgmax::LegacyPart& p : model.parts)
			all.push_back (&p);
		fillLegacyMesh (mesh, all, model);
		return 0;
	}

	std::vector<Part> parts;
	if (!readParts (scene, filename, parts, caller))
		return -1;
	std::vector<Part*> all;
	for (Part& p : parts)
		all.push_back (&p);
	std::unique_ptr<Mesh> merged (buildMesh (all));
	if (!merged)
		return -1;
	// Meme recopie que import_fbx (Mesh n'a pas d'affectation).
	mesh.Init (0, 0);
	mesh.Append (merged.get ());
	mesh.ComputeNormals ();
	return 0;
}
