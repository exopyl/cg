#include "gl_wrapper.h"

#include "vertex_buffer_manager.h"

#include "diagnostics.h"
#include "gl_program.h"
#include "material_renderer.h"
#include "phong_extras.h"
#include "polygon_offset.h"
#include "surface_program.h"
#include "../cgmesh/mesh_data_manager.h"
// Obtenus aujourd'hui par transitivite via material_renderer.h : les nommer ici
// rend ce fichier independant de ce que cet en-tete inclura demain.
#include "../cgmesh/material_pbr.h"

#include <cstddef>

// ---------------------------------------------------------------------------
//  Le pont entre cgpbr::MapSlot et cgre::PbrTextureUnit
// ---------------------------------------------------------------------------
// Les unites d'echantillonnage valent l'indice de l'emplacement DECALE DE DEUX,
// pour laisser au pipeline fixe les unites 0 et 1 (cf. surface_program.h). Les
// deux enumerations vivent dans des en-tetes differents et rien dans le langage
// ne les lie : sans ces assertions, une reorganisation de MapSlot ferait pointer
// chaque echantillonneur vers la mauvaise unite EN SILENCE.
//
// Le symptome serait un modele faux, pas un plantage -- une carte de rugosite
// lue comme emissive -- et AUCUN des quatre harnais ne l'attraperait : ils
// gardent le chemin non PBR, que ce decalage ne touche pas.
static constexpr int kPbrUnitOffset = 2;
static_assert (cgre::kPbrUnitBaseColor ==
               (int)cgpbr::MapSlot::base_color + kPbrUnitOffset, "unite PBR desaccordee");
static_assert (cgre::kPbrUnitNormal ==
               (int)cgpbr::MapSlot::normal + kPbrUnitOffset, "unite PBR desaccordee");
static_assert (cgre::kPbrUnitMetallicRoughness ==
               (int)cgpbr::MapSlot::metallic_roughness + kPbrUnitOffset, "unite PBR desaccordee");
static_assert (cgre::kPbrUnitOcclusion ==
               (int)cgpbr::MapSlot::occlusion + kPbrUnitOffset, "unite PBR desaccordee");
static_assert (cgre::kPbrUnitEmissive ==
               (int)cgpbr::MapSlot::emissive + kPbrUnitOffset, "unite PBR desaccordee");

//
// VBO
//
// Server-side buffers (positions, normals, optional UVs, optional colors,
// triangle indices) driving glDrawElements via the fixed-function client-
// state API. Buffers are rebuilt on demand whenever the underlying Mesh's
// revision counter changes — keeps the visual in sync with in-place edits
// from the remote console (e.g. the `flip` command).
//
VBOManager::VBOManager()
{
	m_idCurrent = 0;
}

VBOManager::~VBOManager()
{
	for (auto& kv : m_mapVBO)
		releaseBuffers(kv.second);
	m_mapVBO.clear();
	m_idCurrent = 0;
}

void VBOManager::releaseBuffers(vboInfo& info)
{
	GLuint ids[] = { info.vboPositions, info.vboNormals,
	                 info.vboColors,    info.vboTexCoords,
	                 info.vboTangents,  info.vboAO,
	                 info.iboIndices };
	for (GLuint& id : ids)
	{
		if (id != 0)
		{
			glDeleteBuffers(1, &id);
			id = 0;
		}
	}
	info.vboPositions = 0;
	info.vboNormals   = 0;
	info.vboColors    = 0;
	info.vboTexCoords = 0;
	info.vboTangents  = 0;
	info.vboAO        = 0;
	info.iboIndices   = 0;
}

// ---------------------------------------------------------------------------
//  Faut-il televerser les tangentes de ce maillage ?
// ---------------------------------------------------------------------------
// DEUX CONDITIONS REUNIES, et la seconde n'est pas de la prudence : un attribut
// televerse et jamais echantillonne coute 16 octets par sommet de rendu, soit
// un tiers de plus qu'un sommet position + normale + UV, pour rien.
//
// La question se pose au MAILLAGE et non a la plage : le tampon de sommets est
// unique, et une seule plage porteuse d'une carte de normales suffit a le
// justifier.
//
// AreTangentsValid distingue des tangentes accordees a la geometrie courante de
// tangentes devenues perimees par une edition : sans elle, un maillage modifie
// rendrait un relief calcule sur une forme qui n'existe plus.
static bool MeshNeedsTangents (const Mesh* mesh)
{
	if (!mesh || !mesh->AreTangentsValid ())
		return false;

	for (unsigned int i = 0; i < mesh->GetNMaterials (); ++i)
	{
		const MaterialPbr* pbr = dynamic_cast<const MaterialPbr*> (mesh->GetMaterial (i));
		if (pbr && pbr->HasMap (cgpbr::MapSlot::normal))
			return true;
	}
	return false;
}

void VBOManager::uploadMesh(Mesh* mesh, vboInfo& info, bool flat, float creaseAngleDeg)
{
	info.pMesh = mesh;

	// Flat: every face expanded into its own corners carrying the face normal.
	// Smooth: normals with a crease angle -- smooth across facets flatter than
	// the threshold, sharp beyond. A negative threshold selects the per-vertex
	// normals of the mesh instead (Mesh::BuildCreaseRenderData).
	const Mesh::PolygonRenderData rd = flat
		? mesh->BuildPolygonRenderData(true)
		: mesh->BuildCreaseRenderData(creaseAngleDeg);

	info.hasNormals   = !rd.normals.empty();
	info.hasColors    = !rd.colors.empty();
	info.hasTexCoords = !rd.texCoords.empty();
	// `rd.tangents` peut etre peuple sans qu'aucun materiau ne les lise : c'est
	// la demande qui decide, pas la disponibilite.
	info.hasTangents  = !rd.tangents.empty() && MeshNeedsTangents (mesh);
	// BuildRenderData n'emet le canal que si l'AO est valide pour la revision
	// courante : une AO perimee n'atteint jamais le GPU.
	info.hasAO        = !rd.ambientOcclusion.empty();

	const size_t nRenderVerts = rd.positions.size() / 3;

	// Positions
	if (info.vboPositions == 0) glGenBuffers(1, &info.vboPositions);
	glBindBuffer(GL_ARRAY_BUFFER, info.vboPositions);
	glBufferData(GL_ARRAY_BUFFER, rd.positions.size() * sizeof(float),
	             rd.positions.data(), GL_STATIC_DRAW);

	if (info.hasNormals)
	{
		if (info.vboNormals == 0) glGenBuffers(1, &info.vboNormals);
		glBindBuffer(GL_ARRAY_BUFFER, info.vboNormals);
		glBufferData(GL_ARRAY_BUFFER, rd.normals.size() * sizeof(float),
		             rd.normals.data(), GL_STATIC_DRAW);
	}
	else if (info.vboNormals != 0)
	{
		glDeleteBuffers(1, &info.vboNormals);
		info.vboNormals = 0;
	}

	if (info.hasColors)
	{
		if (info.vboColors == 0) glGenBuffers(1, &info.vboColors);
		glBindBuffer(GL_ARRAY_BUFFER, info.vboColors);
		glBufferData(GL_ARRAY_BUFFER, rd.colors.size() * sizeof(float),
		             rd.colors.data(), GL_STATIC_DRAW);
	}
	else if (info.vboColors != 0)
	{
		glDeleteBuffers(1, &info.vboColors);
		info.vboColors = 0;
	}

	if (info.hasTexCoords)
	{
		if (info.vboTexCoords == 0) glGenBuffers(1, &info.vboTexCoords);
		glBindBuffer(GL_ARRAY_BUFFER, info.vboTexCoords);
		glBufferData(GL_ARRAY_BUFFER, rd.texCoords.size() * sizeof(float),
		             rd.texCoords.data(), GL_STATIC_DRAW);
	}
	else if (info.vboTexCoords != 0)
	{
		glDeleteBuffers(1, &info.vboTexCoords);
		info.vboTexCoords = 0;
	}

	if (info.hasTangents)
	{
		if (info.vboTangents == 0) glGenBuffers(1, &info.vboTangents);
		glBindBuffer(GL_ARRAY_BUFFER, info.vboTangents);
		glBufferData(GL_ARRAY_BUFFER, rd.tangents.size() * sizeof(float),
		             rd.tangents.data(), GL_STATIC_DRAW);
	}
	else if (info.vboTangents != 0)
	{
		// Un materiau qui perd sa carte de normales rend le tampon inutile :
		// meme regle que les trois autres tampons optionnels, il est LIBERE et non
		// conserve.
		glDeleteBuffers(1, &info.vboTangents);
		info.vboTangents = 0;
	}

	if (info.hasAO)
	{
		if (info.vboAO == 0) glGenBuffers(1, &info.vboAO);
		glBindBuffer(GL_ARRAY_BUFFER, info.vboAO);
		glBufferData(GL_ARRAY_BUFFER, rd.ambientOcclusion.size() * sizeof(float),
		             rd.ambientOcclusion.data(), GL_STATIC_DRAW);
	}
	else if (info.vboAO != 0)
	{
		glDeleteBuffers(1, &info.vboAO);
		info.vboAO = 0;
	}

	if (!rd.indices.empty())
	{
		if (info.iboIndices == 0) glGenBuffers(1, &info.iboIndices);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, info.iboIndices);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER,
		             rd.indices.size() * sizeof(unsigned int),
		             rd.indices.data(), GL_STATIC_DRAW);
		info.count = (int)rd.indices.size();
	}
	else
	{
		info.count = 0;
	}

	info.materialRanges = rd.materialRanges;

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

	info.revision = mesh->GetRevision();
	info.aoKey = mesh->GetVertexAmbientOcclusionKey();
	info.flat = flat;
	info.creaseAngleDeg = creaseAngleDeg;
	(void)nRenderVerts;

	// Un glBufferData a court de VRAM echoue en silence : sans ce controle, le
	// symptome est une geometrie qui disparait, pas un message.
	CGRE_CHECK_GL ("VBOManager::uploadMesh");
}

void VBOManager::removeMesh (int id)
{
	if (id < 0) return;

	const auto it = m_mapVBO.find ((unsigned int)id);
	if (it == m_mapVBO.end ())
		return;

	releaseBuffers (it->second);
	m_mapVBO.erase (it);

	CGRE_CHECK_GL ("VBOManager::removeMesh");
}

int VBOManager::addMesh (Mesh *mesh)
{
	if (!mesh) return -1;

	vboInfo info{};
	uploadMesh(mesh, info, false, kDefaultCreaseAngleDeg); // smooth by default; re-uploaded on demand
	if (info.iboIndices == 0)
		return -1;

	m_mapVBO[m_idCurrent++] = info;
	return m_idCurrent - 1;
}


void VBOManager::Draw (int id)
{
	auto it = m_mapVBO.find(id);
	if (it == m_mapVBO.end())
		return;
	vboInfo& info = it->second;

	// Pick up in-place mesh mutations (e.g. RemoteConsole `flip`), preserving
	// the current shading mode.
	if (info.pMesh && info.pMesh->GetRevision() != info.revision)
		uploadMesh(info.pMesh, info, info.flat, info.creaseAngleDeg);

	glEnableClientState(GL_VERTEX_ARRAY);
	glBindBuffer(GL_ARRAY_BUFFER, info.vboPositions);
	glVertexPointer(3, GL_FLOAT, 0, nullptr);

	if (info.hasNormals)
	{
		glEnableClientState(GL_NORMAL_ARRAY);
		glBindBuffer(GL_ARRAY_BUFFER, info.vboNormals);
		glNormalPointer(GL_FLOAT, 0, nullptr);
	}

	if (info.hasColors)
	{
		glEnableClientState(GL_COLOR_ARRAY);
		glBindBuffer(GL_ARRAY_BUFFER, info.vboColors);
		glColorPointer(3, GL_FLOAT, 0, nullptr);
	}

	if (info.hasTexCoords)
	{
		glEnableClientState(GL_TEXTURE_COORD_ARRAY);
		glBindBuffer(GL_ARRAY_BUFFER, info.vboTexCoords);
		glTexCoordPointer(2, GL_FLOAT, 0, nullptr);
	}

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, info.iboIndices);

	// Decalage du remplissage sous les surimpressions : polygon_offset.h.
	glEnable(GL_POLYGON_OFFSET_FILL);
	glPolygonOffset(cgre::kSurfacePolygonOffsetFactor, cgre::kSurfacePolygonOffsetUnits);

	glDrawElements(GL_TRIANGLES, info.count, GL_UNSIGNED_INT, nullptr);

	glDisable(GL_POLYGON_OFFSET_FILL);

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);

	if (info.hasTexCoords) glDisableClientState(GL_TEXTURE_COORD_ARRAY);
	if (info.hasColors)    glDisableClientState(GL_COLOR_ARRAY);
	if (info.hasNormals)   glDisableClientState(GL_NORMAL_ARRAY);
	glDisableClientState(GL_VERTEX_ARRAY);
}

// ---------------------------------------------------------------------------
//  Liaison des cartes PBR, unites 2 a 6
// ---------------------------------------------------------------------------
// DEUX REGLES, et elles font qu'aucune unite n'est a defaire.
//
// 1. LES UNITES 0 ET 1 NE SONT PAS TOUCHEES : elles appartiennent au pipeline
//    fixe, qui y trouve l'albedo et la carte de reflexion, et les surcouches les
//    echantillonnent apres la boucle -- mesh_renderer ne desactive jamais
//    GL_TEXTURE_2D. Le chemin PBR commence a l'unite 2.
// 2. GL_TEXTURE_2D N'EST ACTIVE SUR AUCUNE UNITE. Sous programme lie,
//    l'activation fixe-fonction ne decide rien : c'est l'uniforme
//    d'echantillonneur qui designe l'unite. Une unite laissee LIEE mais
//    DESACTIVEE est inerte pour tout ce qui suit, alors qu'une unite laissee
//    ACTIVEE modulerait la couleur des surcouches.
//
// L'UNITE COURANTE EST RENDUE A 0 avant le retour : ActivateMaterial lie ses
// propres textures sans jamais appeler glActiveTexture, et prendrait donc
// l'unite laissee derriere nous.
//
// Une carte absente ne laisse rien lie : son uniforme de presence est faux, et
// le fragment ne l'echantillonne pas.
static void BindPbrMaps (const cgre::GlProgram* pbr,
                         const MaterialRenderer::MaterialPbrInfo& pbrInfo,
                         bool hasTexCoords, bool hasTangents)
{
	struct Binding { cgpbr::MapSlot slot; int unit; const char* sampler; const char* present; };
	static const Binding kBindings[] = {
		{ cgpbr::MapSlot::base_color,         cgre::kPbrUnitBaseColor,
		  "uBaseColorMap",         "uHasBaseColorMap"         },
		{ cgpbr::MapSlot::normal,             cgre::kPbrUnitNormal,
		  "uNormalMap",            "uHasNormalMap"            },
		{ cgpbr::MapSlot::metallic_roughness, cgre::kPbrUnitMetallicRoughness,
		  "uMetallicRoughnessMap", "uHasMetallicRoughnessMap" },
		{ cgpbr::MapSlot::emissive,           cgre::kPbrUnitEmissive,
		  "uEmissiveMap",          "uHasEmissiveMap"          },
	};

	for (const Binding& b : kBindings)
	{
		const std::size_t slot = static_cast<std::size_t> (b.slot);
		// Sans jeu d'UV televerse, aucune carte n'est echantillonnable : le
		// fragment lirait gl_TexCoord[0] non ecrit.
		//
		// La carte de NORMALES exige en plus une base tangente. Sans elle,
		// `aTangent` vaudrait l'attribut generique par defaut -- (0,0,0,1) --
		// et le repere serait degenere : la garde vaut donc aussi pour la base.
		bool present = hasTexCoords && pbrInfo.hasMap[slot];
		if (b.slot == cgpbr::MapSlot::normal && !hasTangents)
			present = false;
		pbr->SetInt (b.sampler, b.unit);
		pbr->SetInt (b.present, present ? 1 : 0);
		if (!present)
			continue;

		glActiveTexture (GL_TEXTURE0 + b.unit);
		glBindTexture (GL_TEXTURE_2D, pbrInfo.mapTex[slot]);
	}

	// OCCLUSION : la decision du repli de Phong enrichi (MakePhongExtras), pour
	// que les deux chemins appliquent la carte dans les memes cas -- carte
	// presente, au jeu d'UV 0 televerse, force non nulle.
	const cgre::PhongExtras extras = cgre::MakePhongExtras (pbrInfo, hasTexCoords);
	pbr->SetInt   ("uOcclusionMap",      cgre::kPbrUnitOcclusion);
	pbr->SetInt   ("uHasOcclusionMap",   extras.useOcclusionMap ? 1 : 0);
	pbr->SetFloat ("uOcclusionStrength", extras.occlusionStrength);
	if (extras.useOcclusionMap)
	{
		glActiveTexture (GL_TEXTURE0 + cgre::kPbrUnitOcclusion);
		glBindTexture (GL_TEXTURE_2D,
		               pbrInfo.mapTex[static_cast<std::size_t> (cgpbr::MapSlot::occlusion)]);
	}
	glActiveTexture (GL_TEXTURE0);

	const cgpbr::Factors& f = pbrInfo.factors;
	pbr->SetVec4  ("uBaseColorFactor", f.baseColor);
	pbr->SetVec3  ("uEmissiveFactor",  f.emissive);
	pbr->SetFloat ("uMetallicFactor",  f.metallic);
	pbr->SetFloat ("uRoughnessFactor", f.roughness);
	pbr->SetFloat ("uNormalScale",     f.normalScale);
}

// ---------------------------------------------------------------------------
//  Programme de Phong enrichi (mode « Materiaux sans PBR »)
// ---------------------------------------------------------------------------
// LES DEUX REGLES DE BindPbrMaps VALENT ICI, et pour la meme raison : les cartes
// sont liees aux unites du chemin PBR -- ou UploadPbrMaps les a deja televersees
// -- sans jamais activer GL_TEXTURE_2D, et l'unite courante est rendue a 0.
//
// Les uniformes COMMUNS au programme de surface (unites 0 et 1, couleurs par
// sommet, eclairage) sont reposes ici : ils sont un etat du PROGRAMME, et ceux
// que DrawMaterialGroups pose avant sa boucle ne touchent que SurfaceProgram.
static void BindPhongExtras (const cgre::GlProgram* p,
                             const MaterialRenderer::MaterialPbrInfo& pbrInfo,
                             const cgre::PhongExtras& x,
                             bool useColorArray, bool lighting)
{
	p->SetInt ("uAlbedo", 0);
	p->SetInt ("uReflection", 1);
	p->SetInt ("uUseVertexColors", useColorArray ? 1 : 0);
	p->SetInt ("uLighting", lighting ? 1 : 0);

	struct Binding { cgpbr::MapSlot slot; int unit; const char* sampler; bool use; };
	const Binding kBindings[] = {
		{ cgpbr::MapSlot::emissive,  cgre::kPbrUnitEmissive,  "uEmissiveMap",  x.useEmissiveMap  },
		{ cgpbr::MapSlot::occlusion, cgre::kPbrUnitOcclusion, "uOcclusionMap", x.useOcclusionMap },
		{ cgpbr::MapSlot::normal,    cgre::kPbrUnitNormal,    "uNormalMap",    x.useNormalMap    },
	};
	for (const Binding& b : kBindings)
	{
		// L'unite est posee meme quand la carte ne sert pas : deux
		// echantillonneurs laisses a l'unite 0 par defaut y designeraient
		// l'albedo, ce qui est inerte mais trompeur a l'inspection.
		p->SetInt (b.sampler, b.unit);
		if (!b.use)
			continue;
		glActiveTexture (GL_TEXTURE0 + b.unit);
		glBindTexture (GL_TEXTURE_2D, pbrInfo.mapTex[static_cast<std::size_t> (b.slot)]);
	}
	glActiveTexture (GL_TEXTURE0);

	p->SetVec3  ("uEmissiveFactor",    x.emissive);
	p->SetInt   ("uUseEmissiveMap",    x.useEmissiveMap  ? 1 : 0);
	p->SetInt   ("uUseOcclusionMap",   x.useOcclusionMap ? 1 : 0);
	p->SetFloat ("uOcclusionStrength", x.occlusionStrength);
	p->SetInt   ("uUseNormalMap",      x.useNormalMap    ? 1 : 0);
	p->SetFloat ("uNormalScale",       x.normalScale);
	p->SetFloat ("uAlphaCutoff",       x.alphaCutoff);
}

void VBOManager::refreshIfStale (vboInfo& info, const SurfaceDrawState& state)
{
	// Re-upload if the geometry changed (revision) OR the shading mode changed
	// (flat vs smooth uses a different vertex/normal layout) OR, in smooth
	// shading, the crease threshold changed.
	if (info.pMesh && (info.pMesh->GetRevision() != info.revision || info.flat != state.flat ||
	                   info.pMesh->GetVertexAmbientOcclusionKey() != info.aoKey ||
	                   (!state.flat && info.creaseAngleDeg != state.creaseAngleDeg)))
		uploadMesh(info.pMesh, info, state.flat, state.creaseAngleDeg);
}

void VBOManager::DrawGeometry (int id, const SurfaceDrawState& state)
{
	auto it = m_mapVBO.find(id);
	if (it == m_mapVBO.end())
		return;
	vboInfo& info = it->second;

	refreshIfStale (info, state);
	if (info.count <= 0 || info.vboPositions == 0 || info.iboIndices == 0)
		return;

	glEnableClientState(GL_VERTEX_ARRAY);
	glBindBuffer(GL_ARRAY_BUFFER, info.vboPositions);
	glVertexPointer(3, GL_FLOAT, 0, nullptr);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, info.iboIndices);

	glEnable(GL_POLYGON_OFFSET_FILL);
	glPolygonOffset(cgre::kSurfacePolygonOffsetFactor, cgre::kSurfacePolygonOffsetUnits);

	glDrawElements(GL_TRIANGLES, info.count, GL_UNSIGNED_INT, nullptr);

	glDisable(GL_POLYGON_OFFSET_FILL);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glDisableClientState(GL_VERTEX_ARRAY);

	CGRE_CHECK_GL ("VBOManager::DrawGeometry");
}

void VBOManager::DrawMaterialGroups (int id, const std::vector<int>& rendererIds,
                                     const SurfaceDrawState& state)
{
	auto it = m_mapVBO.find(id);
	if (it == m_mapVBO.end())
		return;
	vboInfo& info = it->second;

	// Done first so the material-less fallback below also sees the up-to-date
	// buffers.
	refreshIfStale (info, state);

	// No per-material grouping available: fall back to a single draw (the
	// caller is expected to have activated the material already).
	if (info.materialRanges.empty())
	{
		Draw(id);
		return;
	}

	glEnableClientState(GL_VERTEX_ARRAY);
	glBindBuffer(GL_ARRAY_BUFFER, info.vboPositions);
	glVertexPointer(3, GL_FLOAT, 0, nullptr);

	if (info.hasNormals)
	{
		glEnableClientState(GL_NORMAL_ARRAY);
		glBindBuffer(GL_ARRAY_BUFFER, info.vboNormals);
		glNormalPointer(GL_FLOAT, 0, nullptr);
	}

	// LE TABLEAU DE COULEURS SUIT LE MODE D'OMBRAGE, PAS LA DONNEE.
	//
	// `info.hasColors` ne distingue rien : Mesh::InitVertices remplit
	// m_vertexColors d'un gris 0,5 pour TOUT maillage, et hasColors n'est que la
	// non-vacuite de ce tableau. Le lier sur ce seul critere revient a le lier
	// toujours, et fait prendre au pipeline fixe une couleur que le mode ne
	// demande pas -- le tableau PRIME sur glColor des que GL_COLOR_MATERIAL est
	// actif, et il est lu directement quand l'eclairage est eteint. Le programme
	// de surface, lui, n'honore le tableau que si uUseVertexColors : les deux
	// chemins divergeaient sur la meme donnee.
	//
	// Meme condition que l'uniforme pose plus bas : les deux chemins LIENT
	// desormais le tableau dans exactement les memes cas. Ils ne le LISENT pas
	// pour autant dans les memes cas -- le fixe l'ignore sous
	// glDisable(GL_COLOR_MATERIAL) et eclairage allume, ce qui est precisement
	// l'inertie par laquelle ce changement ne deplace aucun pixel sous eclairage.
	const bool useColorArray = (info.hasColors && state.useVertexColors);

	if (useColorArray)
	{
		glEnableClientState(GL_COLOR_ARRAY);
		glBindBuffer(GL_ARRAY_BUFFER, info.vboColors);
		glColorPointer(3, GL_FLOAT, 0, nullptr);
	}

	if (info.hasTexCoords)
	{
		glEnableClientState(GL_TEXTURE_COORD_ARRAY);
		glBindBuffer(GL_ARRAY_BUFFER, info.vboTexCoords);
		glTexCoordPointer(2, GL_FLOAT, 0, nullptr);
	}

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, info.iboIndices);

	CGRE_CHECK_GL ("VBOManager::DrawMaterialGroups (etat client)");

	// Decalage du remplissage sous les surimpressions : polygon_offset.h.
	glEnable(GL_POLYGON_OFFSET_FILL);
	glPolygonOffset(cgre::kSurfacePolygonOffsetFactor, cgre::kSurfacePolygonOffsetUnits);

	// Hors du mode « materiaux », un seul materiau pour tout le maillage : il est
	// lie UNE FOIS, avant la boucle, et les plages ne le changent plus.
	if (state.useMeshMaterials)
		MaterialRenderer::ActivateDefaultMaterial ();
	else
		MaterialRenderer::ActivateNeutralMaterial ();

	// SECOND CHEMIN DE DESSIN. Le programme n'est lie que pour la surface, et
	// delie juste apres la boucle : les surcouches, le repere et la grille
	// continuent en fixe-fonction, ce que le contexte de compatibilite autorise.
	// Si la construction du programme a echoue, `prog` est nul et l'on reste sur
	// le pipeline fixe -- degrade, jamais casse.
	//
	// OCCLUSION AMBIANTE PAR SOMMET : quand le VBO porte le canal, TOUS les
	// programmes de ce dessin sont les variantes « AO », et le tableau
	// d'attribut, a location imposee, sert a chacune. Un maillage sans AO prend
	// les programmes de base. La variante de surface est
	// le repli commun : si elle ne se construit pas, l'AO n'est pas rendue.
	// Le pipeline fixe (`shader off`) ne rend jamais l'AO.
	//
	// AO EN ESPACE ECRAN : quand l'hote a pose une liaison active, TOUS les
	// programmes de ce dessin sont les variantes « AO ecran », qui lisent aussi
	// l'attribut d'AO par sommet ; sans AO par sommet, l'attribut vaut 1
	// (valeur courante, tableau desactive). Le repli commun est la variante de
	// surface : si elle ne se construit pas, l'AO ecran n'est pas composee.
	const cgre::GlProgram* prog = nullptr;
	bool useAO = false;      // tableau d'AO par sommet actif
	bool screenAO = false;   // variantes « AO ecran »
	const cgre::ScreenAOBinding& screenBinding = cgre::GetScreenAOBinding ();
	if (cgre::IsSurfaceShaderEnabled ())
	{
		if (screenBinding.active)
		{
			prog     = cgre::SurfaceScreenAOProgram ();
			screenAO = (prog != nullptr);
			useAO    = screenAO && info.hasAO && info.vboAO != 0;
		}
		if (!prog && info.hasAO && info.vboAO != 0)
		{
			prog  = cgre::SurfaceAOProgram ();
			useAO = (prog != nullptr);
		}
		if (!prog)
			prog = cgre::SurfaceProgram ();
	}
	// Uniformes de l'AO ecran, poses sur le programme lie.
	auto setScreenAOUniforms = [&](const cgre::GlProgram* p) {
		if (!screenAO)
			return;
		p->SetInt   ("uScreenAO", cgre::kScreenAOUnit);
		p->SetInt   ("uScreenAODepth", cgre::kScreenAODepthUnit);
		const float invSize[4] = { screenBinding.invWidth, screenBinding.invHeight, 0.f, 0.f };
		p->SetVec4  ("uScreenAOInvSize", invSize);
		p->SetVec4  ("uScreenAOProj", screenBinding.proj);
		p->SetFloat ("uScreenAOForce", screenBinding.force);
		p->SetFloat ("uScreenAOMaxTol", screenBinding.maxTolerance);
	};
	// Programme COURANT, suivi explicitement : la boucle en change quand elle
	// rencontre un materiau PBR, et doit revenir au programme de surface ensuite.
	// Les uniformes sont un etat du PROGRAMME, pas du contexte : ceux poses avant
	// la boucle survivent a un aller-retour, il n'y a rien a reposer.
	const cgre::GlProgram* current = prog;
	// Le tableau de tangentes n'est active qu'a la premiere plage PBR qui le
	// reclame, et desactive une fois apres la boucle : un tableau d'attribut
	// generique laisse actif serait lu par tout dessin suivant. On retient la
	// location ACTIVEE (-1 : aucune), c'est elle que la desactivation vise.
	int tangentLocOn = -1;

	// LE TABLEAU GENERIQUE SE DESACTIVE AU BASCULEMENT DE PROGRAMME, pas
	// seulement en fin de boucle. En profil de compatibilite, la specification
	// n'exclut pas que les attributs generiques d'indice >= 1 soient ALIASES sur
	// les attributs conventionnels : laisse actif pendant que le programme de
	// surface dessine, le tampon de tangentes alimenterait gl_Normal ou
	// gl_MultiTexCoord0. Le materiel de mesure n'aliase pas -- ce qui ne
	// contraint que lui.
	auto disableTangentArray = [&]() {
		if (tangentLocOn >= 1)
		{
			glDisableVertexAttribArray ((GLuint)tangentLocOn);
			tangentLocOn = -1;
		}
	};
	if (useAO)
	{
		glBindBuffer (GL_ARRAY_BUFFER, info.vboAO);
		glVertexAttribPointer ((GLuint)cgre::kVertexAOAttribLocation, 1, GL_FLOAT, GL_FALSE, 0, nullptr);
		glEnableVertexAttribArray ((GLuint)cgre::kVertexAOAttribLocation);
	}
	else if (screenAO)
	{
		glDisableVertexAttribArray ((GLuint)cgre::kVertexAOAttribLocation);
		glVertexAttrib1f ((GLuint)cgre::kVertexAOAttribLocation, 1.f);
	}
	if (screenAO)
	{
		glActiveTexture (GL_TEXTURE0 + cgre::kScreenAOUnit);
		glBindTexture (GL_TEXTURE_2D, (GLuint)screenBinding.aoTexture);
		glActiveTexture (GL_TEXTURE0 + cgre::kScreenAODepthUnit);
		glBindTexture (GL_TEXTURE_2D, (GLuint)screenBinding.depthTexture);
		glActiveTexture (GL_TEXTURE0);
	}
	if (prog)
	{
		prog->Use ();
		setScreenAOUniforms (prog);
		// Unites d'echantillonnage, fixees une fois : ce sont celles auxquelles
		// MaterialRenderer::ActivateMaterial lie deja ses textures.
		prog->SetInt ("uAlbedo", 0);
		prog->SetInt ("uReflection", 1);
		// Meme condition que la liaison du tableau de couleurs ci-dessus : le
		// mode « couleurs par sommet » n'a de sens que si le maillage en porte.
		prog->SetInt ("uUseVertexColors", useColorArray ? 1 : 0);
		prog->SetInt ("uLighting", state.lighting ? 1 : 0);
		// Etat par defaut, valable pour le materiau neutre comme pour celui par
		// defaut : ni texture ni reflet. Chaque plage qui en a le corrige.
		prog->SetInt   ("uUseTexture", 0);
		prog->SetInt   ("uUseReflection", 0);
		prog->SetFloat ("uReflAmount", 0.f);
	}

	CGRE_CHECK_GL ("VBOManager::DrawMaterialGroups (materiau de base)");

	for (const Mesh::MaterialRange& r : info.materialRanges)
	{
		const bool activated =
		    state.useMeshMaterials &&
		    r.materialId != MATERIAL_NONE &&
		    r.materialId < rendererIds.size() &&
		    rendererIds[r.materialId] != -1;

		if (activated)
		{
			MaterialRenderer::getInstance()->ActivateMaterial(rendererIds[r.materialId]);

			// CHEMIN PBR quand le materiau en est un ET que son programme se
			// construit. Le programme est demande ICI, au premier materiau PBR
			// rencontre : une session qui n'en croise aucun ne le compile jamais,
			// donc son rendu ne peut pas dependre de lui.
			const MaterialRenderer::MaterialPbrInfo pbrInfo =
				MaterialRenderer::getInstance()->GetPbrInfo (rendererIds[r.materialId]);
			//
			// `allowPbr` faux -- mode « Materiaux sans PBR » -- et le programme
			// PBR n'est ni pris ni meme construit : le materiau suit la branche
			// de Phong ci-dessous, enrichie de ce que sa projection a jete.
			// Variante PBR retenue, notee au choix : la location de la tangente
			// en depend, et la redemander construirait les autres variantes.
			// Repli symetrique : variante ecran, puis variante AO par sommet,
			// puis programme de base. Chaque variante n'est demandee que si le
			// dessin en a besoin.
			enum class PbrVariant { base, vertexAO, screenAO };
			PbrVariant pbrVariant = PbrVariant::base;
			const cgre::GlProgram* pbr = nullptr;
			if (prog && pbrInfo.isPbr && state.allowPbr)
			{
				if (screenAO && (pbr = cgre::PbrScreenAOProgram ()) != nullptr)
					pbrVariant = PbrVariant::screenAO;
				else if ((useAO || screenAO) && (pbr = cgre::PbrAOProgram ()) != nullptr)
					pbrVariant = PbrVariant::vertexAO;
				else
					pbr = cgre::PbrProgram ();
			}
			const cgre::GlProgram* extras =
				(prog && pbrInfo.isPbr && !state.allowPbr)
					? ((screenAO && cgre::PhongExtrasScreenAOProgram ()) ? cgre::PhongExtrasScreenAOProgram ()
					   : (useAO || screenAO) && cgre::PhongExtrasAOProgram () ? cgre::PhongExtrasAOProgram ()
					   : cgre::PhongExtrasProgram ()) : nullptr;

			if (pbr)
			{
				if (current != pbr) { pbr->Use (); current = pbr; }

				// TABLEAU DE TANGENTES, active a la PREMIERE plage PBR qui en a
				// besoin et desactive apres la boucle. La location est celle que
				// le compilateur a choisie, jamais 0 -- cf. PbrTangentAttribLocation.
				// Lue ICI, apres l'obtention de `pbr` : elle n'existe qu'une fois
				// le programme construit. C'est celle de la variante retenue
				// (`pbrVariant`), lue en cache, sans appel GL ni construction.
				const int tangentLoc = (pbrVariant == PbrVariant::screenAO) ? cgre::PbrScreenAOTangentAttribLocation ()
				                     : (pbrVariant == PbrVariant::vertexAO) ? cgre::PbrAOTangentAttribLocation ()
				                                                            : cgre::PbrTangentAttribLocation ();
				const bool useTangents =
					info.hasTangents && info.vboTangents != 0 && tangentLoc >= 1;
				if (useTangents && tangentLocOn != tangentLoc)
				{
					disableTangentArray ();
					glBindBuffer (GL_ARRAY_BUFFER, info.vboTangents);
					glVertexAttribPointer ((GLuint)tangentLoc, 4, GL_FLOAT, GL_FALSE, 0, nullptr);
					glEnableVertexAttribArray ((GLuint)tangentLoc);
					tangentLocOn = tangentLoc;
				}

				BindPbrMaps (pbr, pbrInfo, info.hasTexCoords, useTangents);
				pbr->SetInt ("uLighting", state.lighting ? 1 : 0);
				// Canal d'inspection : etat GLOBAL du moteur, pose comme les
				// autres uniformes a chaque plage parce qu'un uniforme n'est
				// pose que sur le programme lie. `off` hors mesure.
				pbr->SetInt ("uChannel", (int) cgre::GetPbrChannel ());
				setScreenAOUniforms (pbr);

				// ENVIRONNEMENT. Pose ici et non dans le bloc d'uniformes qui
				// precede la boucle : ce bloc lie le programme DE SURFACE, alors
				// que le programme PBR n'est obtenu qu'ici, paresseusement, a la
				// premiere plage PBR rencontree. Un uniforme ne se pose que sur
				// le programme lie.
				const cgre::PbrEnvironment env = cgre::GetPbrEnvironment ();
				pbr->SetInt   ("uEnvEnabled", env.enabled ? 1 : 0);
				pbr->SetFloat ("uEnvSky",     env.sky);
				pbr->SetFloat ("uEnvGround",  env.ground);
			}
			else if (prog)
			{
				// Le programme PBR ne s'est pas construit, n'est pas autorise, ou
				// le materiau n'en est pas un : la projection de Phong reste le
				// chemin, et c'est elle que ActivateMaterial vient d'installer.
				//
				// Materiau PBR hors PBR : la VARIANTE enrichie du programme de
				// surface quand elle se construit. Tout autre cas garde
				// SurfaceProgram, donc exactement le rendu d'avant.
				const cgre::GlProgram* phong = extras ? extras : prog;
				if (current != phong) { disableTangentArray (); phong->Use (); current = phong; }

				if (extras)
				{
					BindPhongExtras (extras, pbrInfo,
					                 cgre::MakePhongExtras (pbrInfo, info.hasTexCoords),
					                 useColorArray, state.lighting);
					setScreenAOUniforms (extras);
				}

				// Sous programme lie, glEnable(GL_TEXTURE_2D) ne decide plus
				// rien : c'est l'uniforme qui dit au fragment s'il doit
				// echantillonner.
				const MaterialRenderer::MaterialGlInfo mi =
					MaterialRenderer::getInstance()->GetGlInfo (rendererIds[r.materialId]);
				phong->SetInt   ("uUseTexture", (mi.hasTexture && info.hasTexCoords) ? 1 : 0);
				phong->SetInt   ("uUseReflection", mi.hasReflection ? 1 : 0);
				phong->SetFloat ("uReflAmount", mi.reflAmount);
			}
		}
		else if (state.useMeshMaterials)
		{
			// UNE PLAGE SANS MATERIAU EST UNE PLAGE A ETAT, elle aussi : sans ce
			// bloc elle garde la texture liee, les uniformes et les canaux de
			// materiau de la plage precedente. Les plages etant triees par
			// identifiant et MATERIAL_NONE valant (unsigned)-1, c'est la DERNIERE
			// du maillage -- elle heritait donc systematiquement du dernier
			// materiau dessine.
			//
			// L'ETAT EFFECTIF repose est celui d'avant la boucle. Trois etats
			// inertes ne le sont pas et n'ont pas a l'etre : la texture reste
			// liee sur l'unite 0 mais GL_TEXTURE_2D est desactive, le mode de
			// glColorMaterial subsiste mais la fonctionnalite aussi est
			// desactivee, et l'unite 1 garde sa grille GL_COMBINE alors qu'elle
			// n'echantillonne plus. Aucun de ces trois n'atteint un fragment.
			//
			// Hors du mode « materiaux » rien n'a perturbe l'etat, d'ou la garde.
			MaterialRenderer::ActivateDefaultMaterial ();
			if (prog)
			{
				if (current != prog) { disableTangentArray (); prog->Use (); current = prog; }
				prog->SetInt   ("uUseTexture", 0);
				prog->SetInt   ("uUseReflection", 0);
				prog->SetFloat ("uReflAmount", 0.f);
			}
		}
		glDrawElements(GL_TRIANGLES, r.count, GL_UNSIGNED_INT,
		               (const GLvoid*)(size_t)(r.offset * sizeof(unsigned int)));
	}

	// HORS DE LA BOUCLE, deliberement. glGetError peut serialiser le pipeline :
	// un controle par plage de materiau rendait l'application inutilisable sur un
	// maillage a nombreux materiaux des que `glcheck` etait allume. La file
	// d'erreurs etant globale, un controle apres la boucle attrape les memes
	// erreurs -- il dit seulement « dans la boucle » plutot que « a la plage 47 »,
	// ce qui suffit largement pour localiser.
	disableTangentArray ();
	if (useAO)
		glDisableVertexAttribArray ((GLuint)cgre::kVertexAOAttribLocation);
	if (screenAO)
	{
		glActiveTexture (GL_TEXTURE0 + cgre::kScreenAOUnit);
		glBindTexture (GL_TEXTURE_2D, 0);
		glActiveTexture (GL_TEXTURE0 + cgre::kScreenAODepthUnit);
		glBindTexture (GL_TEXTURE_2D, 0);
		glActiveTexture (GL_TEXTURE0);
	}

	if (current) cgre::GlProgram::Unuse ();

	CGRE_CHECK_GL ("VBOManager::DrawMaterialGroups (boucle de dessin)");

	glDisable(GL_POLYGON_OFFSET_FILL);

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);

	if (info.hasTexCoords) glDisableClientState(GL_TEXTURE_COORD_ARRAY);
	if (useColorArray)     glDisableClientState(GL_COLOR_ARRAY);
	if (info.hasNormals)   glDisableClientState(GL_NORMAL_ARRAY);
	glDisableClientState(GL_VERTEX_ARRAY);

	CGRE_CHECK_GL ("VBOManager::DrawMaterialGroups");
}
