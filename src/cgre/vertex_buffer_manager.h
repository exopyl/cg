#pragma once

#include <map>
using namespace std;

#include "../cgmesh/cgmesh.h"
#include "../cgmesh/mesh_crease_normals.h"

typedef struct vboInfo
{
	Mesh*     pMesh;        // kept for revision-based re-upload
	uint64_t  revision;     // last uploaded mesh revision
	bool      flat;         // last uploaded shading mode (flat vs smooth normals)
	float     creaseAngleDeg; // last uploaded crease threshold (smooth only)

	GLuint    vboPositions; // GL_ARRAY_BUFFER — vec3 per vertex
	GLuint    vboNormals;   // 0 if absent
	GLuint    vboColors;    // 0 if absent (vec3)
	GLuint    vboTexCoords; // 0 if absent (vec2)
	// TANGENTES, vec4 : xyz la tangente, w la POIGNEE, dont la bitangente se
	// deduit par cross(N, T) * w. Televersees sous DEUX conditions reunies --
	// des tangentes valides ET au moins un materiau portant une carte de
	// normales -- parce qu'un attribut televerse et jamais lu est de la bande
	// passante pure : 16 octets par sommet de rendu, pour rien.
	GLuint    vboTangents;  // 0 if absent (vec4)
	// OCCLUSION AMBIANTE PAR SOMMET (float), televersee seulement quand le
	// maillage en porte une valide (Mesh::IsVertexAmbientOcclusionValid). Lue
	// par l'attribut generique cgre::kVertexAOAttribLocation des variantes
	// « AO » des programmes.
	GLuint    vboAO;        // 0 if absent (float)
	GLuint    iboIndices;   // GL_ELEMENT_ARRAY_BUFFER

	int       count;        // 3 * m_nFaces — index count for glDrawElements
	bool      hasNormals;
	bool      hasColors;
	bool      hasTexCoords;
	bool      hasTangents;
	bool      hasAO;
	// Mesh::GetVertexAmbientOcclusionKey au dernier televersement : poser ou
	// effacer l'AO ne change pas la revision, d'ou cette seconde cle.
	uint64_t  aoKey;

	// One run of the index buffer per material (see Mesh::MaterialRange).
	// Empty meshes / single-material meshes still draw via 'count'.
	std::vector<Mesh::MaterialRange> materialRanges;
} vboInfo;

// ETAT DE SURFACE demande au dessin. Sous programme lie, ni GL_LIGHTING, ni
// GL_COLOR_MATERIAL, ni GL_TEXTURE_2D ne decident plus rien : ce que le
// fragment doit savoir lui arrive par ici, puis par un uniforme.
//
// Une structure plutot que quatre booleens consecutifs : a l'appel, quatre
// `bool` de suite s'echangent sans que le compilateur dise un mot.
struct SurfaceDrawState
{
	//! Normales par face plutot que par sommet.
	bool flat = false;

	//! Ombrage lisse (flat faux) : seuil d'angle des normales, en degres
	//! (Mesh::BuildCreaseRenderData). Negatif (kCreaseAngleMeshNormals) : les
	//! normales par sommet du maillage. Change de valeur => reteleversement.
	float creaseAngleDeg = kDefaultCreaseAngleDeg;

	//! A FAUX : le materiau neutre est lie une fois, et les materiaux du
	//! maillage -- donc leurs textures -- sont ignores quel que soit le contenu
	//! du maillage. Sans lui, ce chemin, celui du remplissage par defaut,
	//! activerait les textures quel que soit le mode d'ombrage demande, et le
	//! mode « neutre » ne changerait rien a l'ecran.
	bool useMeshMaterials = true;

	//! Le programme PBR peut-il servir ? A FAUX -- mode « Materiaux sans PBR » --
	//! un materiau PBR est rendu par sa projection de Phong, via la variante
	//! enrichie du programme de surface (cgre::PhongExtrasProgram). Sans effet
	//! quand useMeshMaterials est faux : aucun materiau n'est alors active.
	bool allowPbr = true;

	//! Mode d'ombrage « couleurs par sommet ». Le pipeline fixe l'obtenait par
	//! glEnable(GL_COLOR_MATERIAL), qui n'a plus d'effet sous programme lie --
	//! le shader doit donc se le faire dire.
	bool useVertexColors = false;

	//! Meme raison. glEnable/glDisable(GL_LIGHTING), pose par l'hote a chaque
	//! image, est ignore des qu'un programme est lie ; sans lui la bascule
	//! « lighting » ne toucherait plus les surfaces.
	bool lighting = true;
};

class VBOManager
{
public:
	VBOManager ();
	~VBOManager ();

	int addMesh (Mesh *mesh);

	// RETRAIT D'UN MAILLAGE : libere ses six objets GL (positions, normales,
	// couleurs, UV, tangentes, indices) et rend l'entree.
	//
	// Il n'existait pas. releaseBuffers etait PRIVEE et n'etait appelee que par
	// ~VBOManager -- lequel appartient au singleton MeshRenderer, cree par un
	// `new` jamais rendu, donc jamais execute. Consequence : MeshRenderer::RemoveMesh
	// se contentait de marquer l'emplacement vacant et tous les tampons restaient
	// en VRAM pour la duree du processus. Sur un maillage de 2 M de triangles,
	// c'est de l'ordre de 72 Mo abandonnes a chaque cycle recharger / fermer, sans
	// aucun message -- le module n'ayant aucun controle d'erreur GL, un
	// glBufferData finissant par manquer de memoire se serait traduit par une
	// geometrie qui disparait.
	//
	// PRECONDITION : un contexte GL du groupe de partage doit etre courant, sinon
	// glDeleteBuffers ne fait rien. C'est pourquoi ~MyGLCanvas pose le sien avant
	// sa boucle de retrait.
	//
	// Les identifiants ne sont JAMAIS reutilises (m_idCurrent ne fait
	// qu'augmenter) : un identifiant perime ne peut donc pas designer les tampons
	// d'un autre maillage, la recherche echoue simplement.
	void removeMesh (int id);

	void Draw (int id);

	// Draw the mesh grouped by material: one glDrawElements per material run,
	// activating the matching renderer material in between. rendererIds maps a
	// mesh material index to a MaterialRenderer id (see
	// MeshRenderer::GetMaterialRendererIds).
	// Les quatre volets de l'etat de surface sont documentes sur SurfaceDrawState.
	void DrawMaterialGroups (int id, const std::vector<int>& rendererIds,
	                         const SurfaceDrawState& state = {});

	// GEOMETRIE SEULE, pour une pre-passe hors ecran : positions et indices,
	// tous les triangles d'un seul appel, avec le decalage de profondeur de la
	// surface. Ni materiau, ni programme, ni autre tableau : le programme lie par
	// l'appelant sert. `state` est celui du dessin principal, pour que la
	// decision de reteleversement soit la meme (une pre-passe ne change pas les
	// tampons que le dessin principal trouvera).
	void DrawGeometry (int id, const SurfaceDrawState& state);

private:
	// Reteleverse si la revision, l'AO, le mode plat/lisse ou le seuil d'angle
	// (en lisse) ont change depuis le dernier televersement.
	void refreshIfStale (vboInfo& info, const SurfaceDrawState& state);
	void uploadMesh(Mesh* mesh, vboInfo& info, bool flat, float creaseAngleDeg);
	void releaseBuffers(vboInfo& info);

	int m_idCurrent;
	std::map<unsigned int,vboInfo> m_mapVBO;
};
