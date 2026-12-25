// ============================================================================
//  FBX import (Autodesk FBX, binaire et ASCII) via ufbx
// ============================================================================
//
// Deux points d'entree (mesh_io.h) :
//
//   * MeshIO::import_fbx_parts : UN Mesh par (noeud, maillage) de la scene --
//     un maillage instancie par plusieurs noeuds sort autant de fois, comme en
//     glTF. C'est ce que sert VMeshesIO::load (sinaia, sulina) ;
//   * MeshIO::import_fbx : la scene ENTIERE fusionnee en un seul Mesh. C'est ce
//     que sert Mesh::load -- natif (mesh_io.cpp) ET WebAssembly
//     (mesh_io_wasm.cpp), donc le noeud mesh.io.load de cggraph et maker.
//
// Cette unite ne depend NI de VMeshesIO NI de stb_image : elle est compilee
// telle quelle pour la cible WebAssembly de maker (liste EMSCRIPTEN de
// src/cgmesh/CMakeLists.txt). Les images sont decodees par cgimg
// (Img::load_from_memory), present des deux cotes.
//
// ufbx (extern/ufbx, MIT / domaine public, un seul fichier C) lit les deux
// variantes du format, versions 6100 a 7700, sans le SDK Autodesk.
//
// ---------- Repere -----------------------------------------------------------
//
// Le depot travaille en Z-up et en MILLIMETRES (cf. import glTF dans
// vmeshes_io.cpp). Un FBX declare ses propres axes et son unite (Y-up et
// centimetre chez Maya, variable chez Blender...). ufbx convertit lui-meme :
// target_axes + target_unit_meters, en mode MODIFY_GEOMETRY. geometry_to_world
// contient alors TOUTE la chaine (noeuds, pivots, geometric transform,
// conversion) : il suffit de l'appliquer.
//
// ---------- Geometrie ------------------------------------------------------
//
//   * positions PARTAGEES : le tableau de sommets de l'FBX est repris tel quel,
//     sans decoupage aux coutures d'UV ni aux aretes vives. Un modele ferme
//     reste ferme, ce qui compte pour l'impression ;
//   * UV PAR COIN, comme l'OBJ (f v/vt) : les faces adressent le tableau d'UV
//     par leurs propres indices ;
//   * polygones triangules par ufbx_triangulate_face (n-gones non convexes
//     compris) ; points et lignes ecartes ;
//   * normales RECALCULEES (ComputeNormals), comme l'OBJ ignore ses `vn` : des
//     normales par coin imposeraient de dupliquer les sommets. Les aretes vives
//     modelisees par normales sont lissees -- limite assumee ;
//   * transformation MIROIR (determinant negatif) : ordre des coins inverse.
//
// ---------- Materiaux -------------------------------------------------------
//
// Un Material du depot par materiau FBX utilise, indice de materiau par face.
// La carte diffuse (fbx.diffuse_color, a defaut pbr.base_color) est chargee si
// possible : contenu EMBARQUE d'abord, puis fichier a cote du modele. Une
// texture introuvable laisse un materiau couleur. Comme pour le 3DS, une map
// diffuse REMPLACE la couleur diffuse (blanc).
//
// Non couvert : animation, skinning / blend shapes (pose de repos), cameras,
// lumieres, cartes autres que diffuse.
// ============================================================================

#include "io_path_guard.h"
#include "mesh_io.h"
#include "mesh.h"
#include "material.h"

#include <ufbx/ufbx.h>

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace {

std::string toStd (const ufbx_string& s)
{
	return std::string (s.data, s.length);
}

std::string dirOf (const std::string& path)
{
	const size_t slash = path.find_last_of ("/\\");
	return slash == std::string::npos ? std::string (".") : path.substr (0, slash);
}

std::string baseOf (const std::string& path)
{
	const size_t slash = path.find_last_of ("/\\");
	return slash == std::string::npos ? path : path.substr (slash + 1);
}

std::shared_ptr<Img> decodeImage (const unsigned char* bytes, size_t size)
{
	if (!bytes || size == 0)
		return nullptr;
	auto img = std::make_shared<Img> ();
	if (img->load_from_memory (bytes, size) != 0 || img->width () == 0 || img->height () == 0)
		return nullptr;
	return img;
}

std::shared_ptr<Img> decodeFile (const std::string& path)
{
	if (path.empty ())
		return nullptr;
	std::ifstream in (path, std::ios::binary);
	if (!in)
		return nullptr;
	std::vector<unsigned char> bytes ((std::istreambuf_iterator<char> (in)),
	                                  std::istreambuf_iterator<char> ());
	return decodeImage (bytes.data (), bytes.size ());
}

// Image d'une texture FBX : contenu embarque, puis chemin resolu par ufbx
// (relatif au .fbx), puis chemin absolu enregistre, puis nom nu a cote du .fbx.
std::shared_ptr<Img> loadTextureImage (const ufbx_texture* tex, const std::string& fbxDir)
{
	if (!tex)
		return nullptr;
	// Texture en couches / procedurale : premiere texture fichier qu'elle porte.
	if (tex->type != UFBX_TEXTURE_FILE)
	{
		if (tex->file_textures.count == 0)
			return nullptr;
		tex = tex->file_textures.data[0];
	}

	if (tex->content.size > 0)
		if (auto img = decodeImage ((const unsigned char*)tex->content.data, tex->content.size))
			return img;

	const std::string resolved = toStd (tex->filename);
	const std::string absolute = toStd (tex->absolute_filename);
	const std::string relative = toStd (tex->relative_filename);
	for (const std::string* path : { &resolved, &absolute })
		if (auto img = decodeFile (*path))
		{
			io_guard::reportOutsideFile ("MeshIO::import_fbx", *path, fbxDir);
			return img;
		}
	const std::string& named = !relative.empty () ? relative : absolute;
	return named.empty () ? nullptr : decodeFile (fbxDir + "/" + baseOf (named));
}

float clamp01 (double v)
{
	return v < 0.0 ? 0.f : (v > 1.0 ? 1.f : (float)v);
}

// Materiau du depot pour un materiau FBX. `textured` dit si une carte diffuse a
// ete chargee : seules les faces de ces materiaux activent leurs UV (activer
// les UV sans texture liee fait passer le rendu en blanc, cf. mesh_io_3dm.cpp).
std::unique_ptr<Material> convertMaterial (const ufbx_material* mat, const std::string& fbxDir,
                                           bool& textured)
{
	textured = false;
	const std::string name = mat && mat->name.length > 0 ? toStd (mat->name) : std::string ("fbx_material");

	if (!mat)
	{
		auto m = std::make_unique<MaterialColorExt> ();
		m->SetName (name);
		return m;
	}

	// Opacite : ufbx la derive des proprietes du fichier (Opacity, ou
	// 1 - TransparencyFactor * TransparentColor) dans pbr.opacity.
	const float alpha = mat->pbr.opacity.has_value ? clamp01 (mat->pbr.opacity.value_real) : 1.f;

	const ufbx_texture* diffuseTex = mat->fbx.diffuse_color.texture;
	if (!diffuseTex)
		diffuseTex = mat->pbr.base_color.texture;

	if (diffuseTex)
	{
		if (std::shared_ptr<Img> img = loadTextureImage (diffuseTex, fbxDir))
		{
			auto t = std::make_unique<MaterialTexture> (name, std::move (img));
			t->SetName (name);
			t->SetAmbient (1.f, 1.f, 1.f, 1.f);
			t->SetDiffuse (1.f, 1.f, 1.f, alpha);
			t->SetSpecular (0.f, 0.f, 0.f, 1.f);
			t->SetShininess (0.f);
			textured = true;
			return t;
		}
	}

	auto m = std::make_unique<MaterialColorExt> ();
	m->SetName (name);

	// Couleur diffuse : diffuse_color * diffuse_factor (modele FBX classique),
	// a defaut base_color (materiaux PBR : Stingray, 3ds Max Physical, Blender
	// Principled exporte).
	ufbx_vec3 d;
	d.x = d.y = d.z = 0.8;
	if (mat->fbx.diffuse_color.has_value)
	{
		d = mat->fbx.diffuse_color.value_vec3;
		const double k = mat->fbx.diffuse_factor.has_value ? mat->fbx.diffuse_factor.value_real : 1.0;
		d.x *= k; d.y *= k; d.z *= k;
	}
	else if (mat->pbr.base_color.has_value)
	{
		d = mat->pbr.base_color.value_vec3;
	}
	m->SetAmbient (0.2f * clamp01 (d.x), 0.2f * clamp01 (d.y), 0.2f * clamp01 (d.z), 1.f);
	m->SetDiffuse (clamp01 (d.x), clamp01 (d.y), clamp01 (d.z), alpha);

	// Speculaire : seulement si un exposant est donne. Un exposant nul rend
	// pow(N.H, 0) == 1 partout et sature le rendu (cf. import_3ds).
	const double exponent = mat->fbx.specular_exponent.has_value ? mat->fbx.specular_exponent.value_real : 0.0;
	if (mat->fbx.specular_color.has_value && exponent > 0.0)
	{
		const ufbx_vec3 s = mat->fbx.specular_color.value_vec3;
		const double k = mat->fbx.specular_factor.has_value ? mat->fbx.specular_factor.value_real : 1.0;
		m->SetSpecular (clamp01 (s.x * k), clamp01 (s.y * k), clamp01 (s.z * k), 1.f);
		// Exposant de Phong en fraction de 128, comme le Ns du MTL.
		m->SetShininess ((float)(exponent > 128.0 ? 1.0 : exponent / 128.0));
	}
	else
	{
		m->SetSpecular (0.f, 0.f, 0.f, 1.f);
		m->SetShininess (0.f);
	}

	if (mat->fbx.emission_color.has_value)
	{
		const ufbx_vec3 e = mat->fbx.emission_color.value_vec3;
		const double k = mat->fbx.emission_factor.has_value ? mat->fbx.emission_factor.value_real : 1.0;
		m->SetEmission (clamp01 (e.x * k), clamp01 (e.y * k), clamp01 (e.z * k), 1.f);
	}

	return m;
}

constexpr unsigned int kNoMaterial = ~0u;

// Une instance (noeud) d'un maillage FBX, deja transformee et triangulee, mais
// pas encore posee dans un Mesh : la meme piece sert l'import par objets et
// l'import fusionne.
struct Part
{
	std::string name;
	std::vector<float> positions;              // 3 par sommet
	std::vector<unsigned int> corners;         // 3 indices de sommet par triangle
	std::vector<unsigned int> triMaterial;     // indice dans `materials`, ou kNoMaterial
	std::vector<std::unique_ptr<Material>> materials;
	std::vector<bool> textured;                // parallele a `materials`
	std::vector<float> uv;                     // 2 par valeur d'UV (V deja retourne)
	std::vector<unsigned int> cornerUV;        // parallele a `corners`, vide sans UV
};

bool partFromNode (const ufbx_node* node, const std::string& fbxDir, Part& part)
{
	const ufbx_mesh* fm = node->mesh;
	if (!fm || fm->num_vertices == 0 || fm->num_triangles == 0)
		return false;

	const ufbx_matrix& xf = node->geometry_to_world;
	const bool mirrored = ufbx_matrix_determinant (&xf) < 0.0;

	part.name = toStd (node->name).empty () ? toStd (fm->name) : toStd (node->name);

	part.positions.resize (3 * fm->num_vertices);
	for (size_t i = 0; i < fm->num_vertices; ++i)
	{
		const ufbx_vec3 p = ufbx_transform_position (&xf, fm->vertices.data[i]);
		part.positions[3 * i]     = (float)p.x;
		part.positions[3 * i + 1] = (float)p.y;
		part.positions[3 * i + 2] = (float)p.z;
	}

	// Materiaux de l'INSTANCE d'abord : un noeud FBX peut reassigner ceux de son
	// maillage partage.
	const ufbx_material_list& mats = node->materials.count > 0 ? node->materials : fm->materials;
	std::map<uint32_t, unsigned int> localMaterial;   // indice FBX -> indice de la piece

	const bool hasUV = fm->vertex_uv.exists && fm->vertex_uv.values.count > 0;
	std::vector<uint32_t> tri (3 * fm->max_face_triangles);
	part.corners.reserve (3 * fm->num_triangles);
	part.triMaterial.reserve (fm->num_triangles);
	if (hasUV)
		part.cornerUV.reserve (3 * fm->num_triangles);

	for (size_t f = 0; f < fm->faces.count; ++f)
	{
		const ufbx_face face = fm->faces.data[f];
		if (face.num_indices < 3)
			continue;

		unsigned int mat = kNoMaterial;
		const uint32_t fbxIdx = fm->face_material.count > f ? fm->face_material.data[f] : 0u;
		if (fbxIdx < mats.count)
		{
			auto it = localMaterial.find (fbxIdx);
			if (it == localMaterial.end ())
			{
				bool textured = false;
				part.materials.push_back (convertMaterial (mats.data[fbxIdx], fbxDir, textured));
				part.textured.push_back (textured);
				it = localMaterial.emplace (fbxIdx, (unsigned int)part.materials.size () - 1).first;
			}
			mat = it->second;
		}

		const uint32_t n = ufbx_triangulate_face (tri.data (), tri.size (), fm, face);
		for (uint32_t t = 0; t < n; ++t)
		{
			uint32_t c[3] = { tri[3 * t], tri[3 * t + 1], tri[3 * t + 2] };
			if (mirrored)
				std::swap (c[1], c[2]);
			for (int k = 0; k < 3; ++k)
			{
				part.corners.push_back (fm->vertex_indices.data[c[k]]);
				if (hasUV)
					part.cornerUV.push_back (fm->vertex_uv.indices.data[c[k]]);
			}
			part.triMaterial.push_back (mat);
		}
	}
	if (part.triMaterial.empty ())
		return false;

	// Les UV ne sont gardes que si un materiau texture les lira.
	if (hasUV && std::find (part.textured.begin (), part.textured.end (), true) != part.textured.end ())
	{
		const size_t nUV = fm->vertex_uv.values.count;
		part.uv.resize (2 * nUV);
		for (size_t i = 0; i < nUV; ++i)
		{
			part.uv[2 * i] = (float)fm->vertex_uv.values.data[i].x;
			// Origine des V en BAS dans l'FBX, comme l'OBJ et le 3DS ; la
			// premiere ligne d'image est echantillonnee a V = 0.
			part.uv[2 * i + 1] = 1.0f - (float)fm->vertex_uv.values.data[i].y;
		}
	}
	else
	{
		part.cornerUV.clear ();
	}
	return true;
}

// Pose une ou plusieurs pieces dans UN Mesh : sommets, UV et materiaux
// concatenes, indices decales. Les materiaux sont CEDES au Mesh.
//
// Mesh::Append n'est pas utilise : il ne concatene pas le tableau d'UV du
// maillage et ne decale pas les indices d'UV par coin.
Mesh* buildMesh (std::vector<Part*> parts)
{
	size_t nVertices = 0, nTriangles = 0, nUV = 0;
	for (const Part* p : parts)
	{
		nVertices  += p->positions.size () / 3;
		nTriangles += p->triMaterial.size ();
		nUV        += p->uv.size () / 2;
	}
	if (nTriangles == 0)
		return nullptr;

	std::vector<float> positions;
	std::vector<unsigned int> corners;
	std::vector<float> uv;
	positions.reserve (3 * nVertices);
	corners.reserve (3 * nTriangles);
	uv.reserve (2 * nUV);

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

	bool uvActivated = false;
	size_t tri = 0;
	for (Part* p : parts)
	{
		const unsigned int matOff = mesh->GetNMaterials ();
		const unsigned int uvOff  = (unsigned int)(uv.size () / 2);
		uv.insert (uv.end (), p->uv.begin (), p->uv.end ());
		const bool partUV = !p->uv.empty () && p->cornerUV.size () == p->corners.size ();

		for (auto& m : p->materials)
			mesh->Material_Add (m.release ());

		for (size_t t = 0; t < p->triMaterial.size (); ++t, ++tri)
		{
			const unsigned int lm = p->triMaterial[t];
			if (lm == kNoMaterial)
				continue;
			auto face = mesh->FaceAt ((unsigned int)tri);
			face->SetMaterialId ((int)(lm + matOff));
			if (!partUV || !p->textured[lm])
				continue;
			// Alloue les tableaux d'indices une seule fois (pool entier).
			if (!uvActivated)
			{
				face->ActivateTextureCoordinatesIndices ();
				uvActivated = true;
			}
			face->SetUsesTextureCoordinates (true);
			for (unsigned int k = 0; k < 3; ++k)
				face->SetTexCoord (k, p->cornerUV[3 * t + k] + uvOff);
		}
		p->materials.clear ();
	}

	if (!uv.empty ())
	{
		const unsigned int count = (unsigned int)(uv.size () / 2);
		mesh->SetTextureCoordinates (std::move (uv), count);
	}

	mesh->ComputeNormals ();
	return mesh;
}

// Lit la scene et en tire une piece par (noeud, maillage). false si le fichier
// n'est pas lisible ou ne porte aucun maillage.
bool readParts (const char* filename, std::vector<Part>& parts, const char* caller)
{
	if (!filename)
		return false;

	ufbx_load_opts opts = {};
	opts.target_axes          = ufbx_axes_right_handed_z_up;
	opts.target_unit_meters   = (ufbx_real)0.001;       // millimetres
	opts.space_conversion     = UFBX_SPACE_CONVERSION_MODIFY_GEOMETRY;
	opts.load_external_files  = false;                  // textures lues a part, a la demande
	opts.ignore_missing_external_files = true;
	// FBX IMPOSE. ufbx lit aussi l'OBJ et le MCX et detecte le format par le
	// CONTENU : un OBJ renomme en .fbx serait accepte. Le dispatch par
	// extension promet un FBX ; un autre contenu est une erreur.
	opts.file_format          = UFBX_FILE_FORMAT_FBX;

	ufbx_error error;
	ufbx_scene* scene = ufbx_load_file (filename, &opts, &error);
	if (!scene)
	{
		char buf[512];
		ufbx_format_error (buf, sizeof (buf), &error);
		std::fprintf (stderr, "%s: %s\n", caller, buf);
		return false;
	}

	const std::string fbxDir = dirOf (filename);
	for (size_t i = 0; i < scene->nodes.count; ++i)
	{
		const ufbx_node* node = scene->nodes.data[i];
		if (!node->mesh)
			continue;
		Part part;
		if (partFromNode (node, fbxDir, part))
			parts.push_back (std::move (part));
	}
	ufbx_free_scene (scene);

	if (parts.empty ())
	{
		std::fprintf (stderr, "%s: no mesh in %s\n", caller, filename);
		return false;
	}
	return true;
}

}  // namespace

bool MeshIO::import_fbx_parts (const char* filename, std::vector<Mesh*>& meshes)
{
	std::vector<Part> parts;
	if (!readParts (filename, parts, "MeshIO::import_fbx_parts"))
		return false;
	for (Part& p : parts)
		if (Mesh* m = buildMesh ({ &p }))
			meshes.push_back (m);
	return !meshes.empty ();
}

int MeshIO::import_fbx (Mesh& mesh, const char* filename)
{
	std::vector<Part> parts;
	if (!readParts (filename, parts, "MeshIO::import_fbx"))
		return -1;

	std::vector<Part*> all;
	for (Part& p : parts)
		all.push_back (&p);
	std::unique_ptr<Mesh> merged (buildMesh (all));
	if (!merged)
		return -1;

	// Mesh n'a pas d'affectation : on recopie dans l'objet de l'appelant en
	// passant par Append sur un maillage vide -- il transporte sommets, faces,
	// materiaux et indices d'UV ; le tableau d'UV et les normales sont reposes
	// ensuite (Append les laisse de cote).
	mesh.Init (0, 0);
	mesh.Append (merged.get ());
	if (!merged->GetTextureCoordinates ().empty ())
		mesh.SetTextureCoordinates (merged->GetTextureCoordinates (),
		                            merged->GetNTextureCoordinates ());
	mesh.ComputeNormals ();
	return 0;
}
