#pragma once

// TAMPONS GPU DES SURCOUCHES d'un maillage (debt_cgre.md, 🔴 n°2).
//
// Une instance par element de MeshRenderer. Chaque tampon est construit a la
// PREMIERE image qui en a besoin, puis gardé tant que la revision du maillage
// ne change pas (les revisions sont uniques entre maillages depuis
// debt_cgmesh.md A#2 : une revision egale designe bien la meme geometrie).
//
//   positions    vec3 par sommet, partagees par toutes les surcouches indexees
//   colors       vec3 par sommet (points colores)
//   wireframe    paires GL_LINES, aretes de chaque face (overlay_geometry.h)
//   lines/points elements 'l' et 'p' du fichier, indices bornes
//   nonManifold / borders   avertissements, depuis MeshDataManager
//   normals      segments des normales par sommet, non indexes
//
// MEMOIRE. Rien n'est alloue tant qu'aucune surcouche n'est affichee, et
// Retain() rend la VRAM d'une surcouche des qu'elle est eteinte : le fil de fer
// de 28 M triangles occupe ~670 Mo d'indices (plus ~1 Go de positions), qu'il
// ne faut pas garder une fois le fil de fer masque.
//
// CONTEXTE GL. Comme VBOManager : un contexte du groupe de partage doit etre
// courant a chaque appel, Release() compris. Le destructeur n'appelle PAS GL
// (le singleton MeshRenderer est detruit a la sortie, sans contexte) :
// MeshRenderer::RemoveMesh appelle Release().
//
// ETAT GL. Chaque Draw* pose ses tableaux clients puis les retire, et laisse
// GL_ARRAY_BUFFER et GL_ELEMENT_ARRAY_BUFFER a 0 -- l'etat que VBOManager
// laisse lui-meme. Couleurs, epaisseurs et modes restent a la charge de
// mesh_draw, sous son glPushAttrib.

#include <cstddef>
#include <cstdint>

#include "gl_wrapper.h"

class Mesh;

namespace cgre
{

class OverlayBuffers
{
public:
	//! Surcouches demandees pour l'image courante.
	struct Request
	{
		bool points = false;          //!< nuage de sommets (dont le nuage nu)
		bool pointColors = false;     //!< ... colores par sommet
		bool vertexNormals = false;
		bool wireframe = false;
		bool elementLines = false;    //!< elements 'l'
		bool elementPoints = false;   //!< elements 'p'
		bool warning = false;         //!< aretes non-manifold et bords
	};

	OverlayBuffers () = default;
	OverlayBuffers (const OverlayBuffers &) = delete;
	OverlayBuffers &operator= (const OverlayBuffers &) = delete;

	//! Libere les tampons que `r` ne demande pas.
	void Retain (const Request &r);

	//! Libere tout (contexte GL courant requis).
	void Release ();

	// Dessins. Chacun construit ce qui manque ou est perime, puis dessine. Rend
	// faux, sans rien dessiner, si un tampon n'a pas pu etre alloue (VRAM).
	bool DrawPoints (const Mesh &mesh, bool vertexColors);
	bool DrawVertexNormals (const Mesh &mesh, float scale);
	bool DrawWireframe (const Mesh &mesh);
	bool DrawElementLines (const Mesh &mesh);
	bool DrawElementPoints (const Mesh &mesh);
	bool DrawNonManifoldEdges (const Mesh &mesh);
	bool DrawBorders (const Mesh &mesh);

	//! Octets alloues en VRAM (somme des tailles demandees a glBufferData).
	size_t AllocatedBytes () const;

private:
	static constexpr uint64_t kNone = ~(uint64_t)0;

	struct Buffer
	{
		GLuint   id = 0;
		GLsizei  count = 0;          //!< indices, ou sommets pour un tableau
		size_t   bytes = 0;
		uint64_t revision = kNone;
		bool     failed = false;     //!< allocation refusee pour cette revision
	};

	// Construit `b` si sa revision differe de `revision`. `fill` ecrit au plus
	// `maxBytes` octets et rend le nombre d'elements (count) ecrits.
	template <class Fill>
	bool Ensure (Buffer &b, GLenum target, uint64_t revision, size_t maxBytes, Fill fill);

	bool EnsurePositions (const Mesh &mesh);
	bool DrawIndexed (const Mesh &mesh, Buffer &ibo, GLenum mode);
	static void Free (Buffer &b);

	Buffer m_positions, m_colors, m_wireframe, m_lines, m_points,
	       m_nonManifold, m_borders, m_normals;
};

}
