#pragma once

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <vector>
#include <memory>
#include <optional>
#include <cstdint>

#include <cgmath/TVector3.h>
#include <cgmath/TMatrix3.h>
#include <cgmath/geometry.h>   // en-tetes fins plutot que cgmath.h (debt_cgmath.md n° 4)
#include "material.h"
#include "tensor.h"
#include "bounding_box.h"

struct CreaseNormals;   // mesh_crease_normals.h

//
// class Mesh
//
typedef int (*funcptr_v)(float x, float y, float z);
class Mesh : public Geometry
{
public:
	Mesh ();
	Mesh (unsigned int nVertices, unsigned int nFaces);
	~Mesh() override;

	// Copie PROFONDE : le maillage copie ne partage rien de mutable avec
	// l'original. `= default` suffit, chaque membre etant un type valeur -- ne pas
	// enumerer les membres ici, ce serait une chose de plus a maintenir.
	//
	// ⚠ Seule exception : l'image d'une MaterialTexture est partagee par comptage
	// de references, donc traitee comme IMMUABLE.
	Mesh (const Mesh &) = default;
	Mesh& operator= (const Mesh &) = default;

	void Dump() const;

	// from class Geometry
	bool GetIntersectionBboxWithRay (const Vector3f &o, const Vector3f &d) const override;

	// Chemin NON ACCELERE : tous les triangles testes, sans structure spatiale.
	// Existe parce que Geometry la declare virtuelle pure -- la retirer rendrait
	// Mesh abstraite -- et sert les appelants qui ne voient qu'un `Geometry*`.
	// Pour du lancer de rayon repete, utiliser mesh_raycast.h : un octree detenu
	// par l'appelant et la fonction libre qui l'exploite.
	int GetIntersectionWithRay (const Vector3f &o, const Vector3f &d, float *_t, Vector3f &i, Vector3f &n) const override;
	int GetIntersectionWithSegment (const Vector3f &vStart, const Vector3f &vEnd, float *_t, Vector3f &i, Vector3f &n) const override;
	const void* GetMaterial (void) const override;

private:
	void DeleteFaces (void);

	// Init
protected:
	void InitVertices (unsigned int nVertices);
	void InitFaces (unsigned int nFaces);
	// InitFaces avec les coins fournis, 3 par face, adoptes. Cf. SetTriangleFaces.
	void InitTriangleFaces (std::vector<unsigned int> corners);
public:
	void Init (void);
	void Init (unsigned int nVertices, unsigned int nFaces);
	void InitVertexColors (float r = 0., float g = 0., float b = 0.);
	void InitVertexColorsFromCurvatures (CurvatureType curvature);
	void InitVertexColorsFromArray (float *array, char *defined = nullptr);

	// Couleurs par sommet : 3 flottants par sommet, ou VIDE (pas de couleurs).
	// Mixtes par nature -- importees d'un fichier ou derivees des courbures.
	//
	// Ecrire une couleur NE TOUCHE PAS la revision de geometrie, et ce n'est pas
	// un choix de confort : InitVertexColorsFromCurvatures lit AreTensorsValid()
	// pour avertir d'un cache perime. Si colorier incrementait la revision, un
	// second coloriage depuis les memes tenseurs avertirait a tort -- or c'est
	// exactement ce que fait le recoloriage a la volee de l'interface.
	const std::vector<float>& GetVertexColors (void) const { return m_vertexColors; }
	int SetVertexColor (unsigned int i, float r, float g, float b);
	// Une SEULE composante (dim = 0, 1 ou 2), pour les lecteurs de fichiers qui
	// les recoivent une par une.
	int SetVertexColorComponent (unsigned int i, unsigned int dim, float value);
	// Remplace le tableau entier. Taille acceptee : 3 * GetNVertices(), ou 0.
	int SetVertexColors (std::vector<float> colors);

	// Revision : compteur MONOTONE des ecritures de DONNEES SOURCE. Sert de cle
	// aux caches indexes sur le maillage (mesh_data_manager.h, cgre) et de tampon
	// de validite aux tenseurs de courbure.
	//
	// INCREMENTE par : positions, topologie et orientation des faces, attributs
	// PAR FACE (materiau, UV, drapeau d'UV), UV du maillage, points, segments,
	// materiaux.
	//
	// N'INCREMENTE PAS : les DERIVATIONS mises en cache -- normales par sommet et
	// par face, bbox, tenseurs -- ni les couleurs par sommet, pour la raison dite
	// plus haut.
	//
	// L'increment est porte par le mutateur le plus FIN. Une operation en lot
	// (FlipFaces, ApplyMaterial) incremente donc une fois par element et n'ajoute
	// aucun increment de lot : les caches comparent la revision A LA LECTURE, si
	// bien que N increments ne declenchent pas N recalculs, et un mutateur
	// unitaire appele seul reste couvert.
	// HORS LIGNE, et ce n'est pas un oubli : MESURE FAITE.
	//
	// L'idee de rapatrier ici les cinq accesseurs triviaux de mesh.cpp
	// (GetRevision, IncrementRevision, bbox, GetNVertices, GetNFaces) vient de
	// debt_cgmesh.md, qui l'assortit d'une reserve : mesurer d'abord. La reserve
	// etait justifiee -- la mesure ne montre AUCUN gain :
	//
	//   suite TEST_cgmesh* (760 tests), 2 a 3 executions par branche
	//     Debug   hors ligne 121,4 s | en ligne 126,2 s  (4 % plus LENT)
	//     Release hors ligne  27,2 s | en ligne  27,4 s  (dans le bruit)
	//
	// En Debug, MSVC compile avec /Od /Ob0 et n'inline rien : deplacer un corps
	// dans l'en-tete n'y change que le nombre d'unites qui le compilent. En
	// Release, les 43 conditions de boucle citees par la fiche existent bien, mais
	// cette charge de travail n'est pas dominee par elles -- elle l'est par les
	// entrees-sorties et les allocations.
	//
	// Conclusion : le rapatriement se paierait en recompilation de 96 unites a
	// chaque retouche de ces corps, pour un gain non mesurable. A ne reprendre que
	// sur une charge de travail ou ces accesseurs sont demontres chauds.
	uint64_t GetRevision() const;

	// Appele a la destruction de CHAQUE maillage, avec son adresse : permet a
	// un cache indexe par Mesh* (MeshDataManager) de purger ses entrees. Un
	// seul crochet ; nullptr le retire. Cf. mesh.cpp, « revisions uniques ».
	using DestroyCallback = void (*) (Mesh *);
	static void SetDestroyCallback (DestroyCallback callback);
	void IncrementRevision();

	// Curvature tensors validity
	// The tensors are computed for a given geometry; a later geometry edit
	// bumps the revision and leaves the tensors stale. MarkTensorsComputed()
	// stamps them against the current revision; AreTensorsValid() reports
	// whether they still match it.
	void MarkTensorsComputed();
	bool AreTensorsValid() const;

	// Replace this mesh's per-vertex curvature tensors with a deep copy of
	// src's, and stamp them valid against the current geometry revision.
	// Used to bring tensors computed on a Mesh_half_edge working copy back
	// onto the rendered mesh, so the curvature colour can later be re-derived
	// (InitVertexColorsFromCurvatures) for a different CurvatureType without
	// recomputing the tensor field. src must share this mesh's vertex order
	// and count (it is the half-edge copy of *this*); on a size mismatch the
	// tensors are cleared instead of copied.
	void AdoptTensorsFrom(const Mesh& src);

	// Getters / Setters
	std::vector<unsigned int> GetTriangles (void) const;

	// Triangulation utility: returns a flat triangle-index list covering
	// every face. Triangles emit as-is; quads fan-triangulate from vertex
	// 0; faces with N>=5 or detected concave are routed through glutess.
	// Returned vector size is 3 * (sum of (N-2) over all faces). Useful
	// for any code that needs raw triangle topology; the rendering path
	// uses BuildPolygonRenderData() instead, which preserves polygon
	// identity (one normal per polygon).
	std::vector<unsigned int> BuildTriangulation() const;

	// Hybrid render data layout:
	//   - Triangle faces (N==3) index directly into the shared topology
	//     slots (positions = m_pVertices, normals = m_vertexNormals) →
	//     no duplication, smooth shading preserved.
	//   - Polygon faces (N>=4) append N fresh "expansion" slots that
	//     duplicate the corner positions but carry the face's Newell
	//     polygon normal uniformly → eliminates fan-diagonal kinks on
	//     non-planar n-gons.
	// A mesh of pure triangles emits exactly m_nVertices render-vertices
	// (same as the topology); only n-gons pay the duplication cost.
	// A contiguous run of 'indices' that shares one material. Lets the VBO
	// path draw a multi-material mesh as one buffer + several glDrawElements
	// calls (activating each material in turn) instead of falling back to slow
	// immediate mode.
	struct MaterialRange
	{
		unsigned int materialId; // mesh material index, or MATERIAL_NONE
		unsigned int offset;     // first index into 'indices'
		unsigned int count;      // number of indices (multiple of 3)
	};

	struct PolygonRenderData
	{
		std::vector<float>        positions;  // 3 floats per render-vertex
		std::vector<float>        normals;    // 3 floats per render-vertex
		std::vector<float>        texCoords;  // 2 floats per render-vertex (empty if absent)
		std::vector<float>        texCoords1; // 2 floats per render-vertex (empty if absent)
		std::vector<float>        tangents;   // 4 floats per render-vertex (empty if absent)
		std::vector<float>        colors;     // 3 floats per render-vertex (empty if absent)
		// 1 float per render-vertex, the value of its source vertex. Empty unless
		// IsVertexAmbientOcclusionValid ().
		std::vector<float>        ambientOcclusion;
		std::vector<unsigned int> indices;    // triangle indices into the above,
		                                      // grouped by material
		std::vector<MaterialRange> materialRanges; // one run per material
	};
	// flat=false (smooth): triangles share topology slots and use per-vertex
	// normals. flat=true: every face (triangles included) is expanded into its
	// own non-shared corners carrying the face normal, so each triangle is
	// uniformly shaded (true flat shading, independent of vertex welding).
	//
	// ⚠ REGLE EN VIGUEUR : CETTE FONCTION EST APPELEE AU (RE)TELEVERSEMENT DU
	// VBO, JAMAIS PAR IMAGE. Les deux moteurs qui l'utilisent la gardent :
	// VBOManager::Draw ne rappelle uploadMesh que si la revision du maillage a
	// change (src/cgre/vertex_buffer_manager.cpp), et sulina ne passe que par
	// CgreQuickItem::rebuildMeshBuffers, appele sur evenement et non depuis
	// onBeforeRenderPassRecording.
	//
	// Cette regle est une CONDITION D'ACCEPTABILITE, pas une observation : les
	// tableaux tangents et texCoords1 ajoutent 24 octets par sommet de rendu
	// (4 flottants + 2), soit un tiers de plus que les 44 octets d'un sommet
	// position + normale + UV + couleur. Le cout est nul tant que le maillage
	// ne porte ni tangentes ni second jeu -- les tableaux restent VIDES -- mais
	// un appelant qui rappellerait cette fonction par image le paierait a
	// chaque image. Un tel appelant doit mettre en cache, pas etre absous.
	PolygonRenderData BuildPolygonRenderData(bool flat = false) const;

	// Ombrage lisse a ARETES VIVES : les normales sont celles de
	// ComputeCreaseNormals (mesh_crease_normals.h), calculees ici a partir de la
	// geometrie, et non m_vertexNormals. Chaque face, triangle ou polygone, est
	// developpee en ses coins ; deux coins d'un meme sommet ne partagent un
	// sommet de rendu que s'ils portent la meme normale (et, pour des UV par
	// coin, le meme indice d'UV). Une surface lisse partage donc ses sommets, une
	// arete vive les dedouble. Le maillage n'est pas modifie.
	//
	// Les normales sont toujours emises, meme sur un maillage sans normales par
	// sommet. Les tangentes sont reorthogonalisees contre la normale de coin.
	// Memes regles d'appel que BuildPolygonRenderData : au (re)televersement,
	// jamais par image.
	//
	// Seuil negatif (kCreaseAngleMeshNormals) : BuildPolygonRenderData (false),
	// donc les normales par sommet du maillage.
	PolygonRenderData BuildCreaseRenderData(float creaseAngleDeg) const;

	// Normales a seuil du maillage, MISES EN CACHE : recalculees seulement quand
	// la revision ou le seuil changent. Le cache coute 12 octets par coin, plus
	// les offsets ; ReleaseCreaseNormals le libere. Une copie du maillage partage
	// le resultat, qui est immuable.
	//
	// ⚠ Pas de synchronisation : deux fils qui appellent ces methodes sur le
	// MEME maillage se disputent le cache.
	std::shared_ptr<const CreaseNormals> GetCreaseNormals(float creaseAngleDeg) const;
	void ReleaseCreaseNormals() const;

	// Replace every N-gon face (N>=4) with (N-2) triangle Face objects
	// (fan for convex, glutess for concave). Triangles are kept as-is.
	// Material ids are propagated to each emitted sub-triangle. After
	// triangulation, ComputeNormals() is called and the revision is
	// bumped so render caches refresh on the next draw.
	void Triangulate();
	inline int GetVertex (unsigned int i, float v[3]) const {
		if (i>=m_nVertices) return -1;
		i*=3;
		v[0] = m_pVertices[i];
		v[1] = m_pVertices[i+1];
		v[2] = m_pVertices[i+2];
		return 0;
	};
	// Vector3f overload (migration vers TVector3 ; la version vec3 reste le temps de la transition)
	inline int GetVertex (unsigned int i, Vector3f &v) const {
		if (i>=m_nVertices) return -1;
		i*=3;
		v.Set (m_pVertices[i], m_pVertices[i+1], m_pVertices[i+2]);
		return 0;
	};
	inline int GetFaceVertex (unsigned int fi, unsigned int vi) const { return FaceAt (fi)->GetVertex (vi); };

	// Remplace toutes les faces par nFaces faces neuves. Contrairement a
	// Init (nv, nf), NE TOUCHE PAS aux sommets. Incremente la revision.
	void SetNFaces (unsigned int nFaces);

	// Supprime la face fi et laisse un TROU : le compte ne change pas, mais
	// FaceAt (fi) devient invalide. Incremente la revision.
	void RemoveFace (unsigned int fi);

	//
	// Reference sur une face : (maillage, indice), et non un pointeur vers le
	// stockage. Classe imbriquee, donc elle atteint le prive de Mesh sans
	// declaration friend.
	//
	// operator-> renvoie l'objet lui-meme, ce qui permet d'ecrire
	// mesh.FaceAt (i)->GetVertex (0).
	//
	// ⚠ Une reference devient caduque des que le nombre de faces change
	// (InitFaces, SetNFaces, Append...), comme un iterateur de vector apres un
	// push_back.
	class ConstFaceRef
	{
	public:
		ConstFaceRef (void) : m_mesh (nullptr), m_index (0) {}
		ConstFaceRef (const Mesh *mesh, unsigned int index)
			: m_mesh (mesh), m_index (index) {}

		// Faux pour un indice hors bornes ET pour un TROU (cf. Mesh::RemoveFace).
		bool IsValid (void) const
			{ return m_mesh && m_mesh->FaceExists (m_index); }
		explicit operator bool (void) const { return IsValid (); }
		unsigned int GetIndex (void) const { return m_index; }

		const ConstFaceRef *operator-> (void) const { return this; }

		int GetNVertices (void) const
			{ return IsValid () ? (int)m_mesh->FaceArity (m_index) : 0; }

		int GetVertex (unsigned int i) const
			{
				if (!IsValid () || i >= m_mesh->FaceArity (m_index)) return -1;
				return (int)m_mesh->m_faceVertices[m_mesh->FaceBegin (m_index) + i];
			}

		int GetTexCoordIndex (unsigned int i) const
			{
				if (!IsValid () || i >= m_mesh->FaceArity (m_index)) return -1;
				if (m_mesh->m_faceTexIndices.empty ()) return -1;
				return (int)m_mesh->m_faceTexIndices[m_mesh->FaceBegin (m_index) + i];
			}
		int GetTexCoord (unsigned int i, float uv[2]) const
			{
				if (!IsValid () || i >= m_mesh->FaceArity (m_index)) return -1;
				if (m_mesh->m_faceTexCoords.empty ()) return -1;
				const unsigned int k = 2 * (m_mesh->FaceBegin (m_index) + i);
				uv[0] = m_mesh->m_faceTexCoords[k];
				uv[1] = m_mesh->m_faceTexCoords[k+1];
				return 0;
			}

		// Propriete du MAILLAGE, non de la face : les UV sont optionnels, et ces
		// tableaux sont vides quand le maillage n'en porte pas.
		bool HasTexCoordIndices (void) const
			{ return m_mesh && !m_mesh->m_faceTexIndices.empty (); }
		bool HasCornerTexCoords (void) const
			{ return m_mesh && !m_mesh->m_faceTexCoords.empty (); }

		// Drapeau PAR FACE, independant de la presence des tableaux.
		bool UsesTextureCoordinates (void) const
			{
				if (!IsValid () || m_mesh->m_faceHasTex.empty ()) return false;
				return m_mesh->m_faceHasTex[m_index] != 0;
			}

		int GetMaterialId (void) const
			{
				if (!IsValid ()) return (int)MATERIAL_NONE;
				return (int)m_mesh->m_faceMaterial[m_index];
			}

	protected:
		const Mesh *m_mesh;
		unsigned int m_index;
	};

	class FaceRef : public ConstFaceRef
	{
	public:
		FaceRef (void) {}
		FaceRef (Mesh *mesh, unsigned int index) : ConstFaceRef (mesh, index) {}

		const FaceRef *operator-> (void) const { return this; }

		int SetNVertices (unsigned int n) const
			{
				if (!IsValid ()) return -1;
				M ()->SetFaceArity (m_index, n);
				return 0;
			}

		int SetVertex (unsigned int i, unsigned int vi) const
			{
				if (!IsValid () || i >= m_mesh->FaceArity (m_index)) return -1;
				M ()->m_faceVertices[m_mesh->FaceBegin (m_index) + i] = vi;
				M ()->IncrementRevision ();
				return 1;
			}

		// SetNVertices et SetVertex portent chacun leur increment : ces deux
		// raccourcis n'en ajoutent pas.
		void SetTriangle (unsigned int a, unsigned int b, unsigned int c) const
			{
				SetNVertices (3);
				SetVertex (0, a); SetVertex (1, b); SetVertex (2, c);
			}
		void SetQuad (unsigned int a, unsigned int b, unsigned int c, unsigned int d) const
			{
				SetNVertices (4);
				SetVertex (0, a); SetVertex (1, b); SetVertex (2, c); SetVertex (3, d);
			}

		// L'orientation decide du resultat d'un lancer de rayon (faces arriere
		// eliminees) et du sens des normales : c'est de la geometrie, donc la
		// revision bouge. Une face de moins de deux coins n'a rien a retourner.
		void Flip (void) const
			{
				if (!IsValid ()) return;
				const unsigned int n = m_mesh->FaceArity (m_index);
				if (n < 2) return;
				const unsigned int b = m_mesh->FaceBegin (m_index);
				Mesh *m = M ();
				for (unsigned int i = 0; i < n/2; i++)
					std::swap (m->m_faceVertices[b+i], m->m_faceVertices[b+n-1-i]);
				m->IncrementRevision ();
			}

		// Alloues a la demande, dimensionnes sur le pool entier : activer pour une
		// face active pour tout le maillage.
		//
		// L'activation change ce que le maillage EXPOSE -- HasCornerTexCoords ()
		// bascule, et BuildPolygonRenderData emet des UV la ou il n'en emettait
		// pas -- donc la revision bouge. Les helpers Ensure* restent de purs
		// allocateurs : la politique est ici, sur les entrees publiques.
		int ActivateTextureCoordinatesIndices (void) const
			{
				if (!IsValid ()) return -1;
				Mesh *m = M ();
				m->EnsureTexIndices ();
				m->IncrementRevision ();
				return 1;
			}
		int ActivateTextureCoordinates (void) const
			{
				if (!IsValid ()) return -1;
				Mesh *m = M ();
				m->EnsureTexCoords ();
				m->IncrementRevision ();
				return 1;
			}

		bool InitTexCoord (void) const
			{
				if (!IsValid ()) return false;
				Mesh *m = M ();
				m->EnsureTexIndices ();
				const unsigned int n = m_mesh->FaceArity (m_index);
				const unsigned int b = m_mesh->FaceBegin (m_index);
				for (unsigned int i = 0; i < n; i++)
					m->m_faceTexIndices[b+i] = m->m_faceVertices[b+i];
				m->IncrementRevision ();
				return true;
			}

		int SetTexCoord (unsigned int i, unsigned int ti) const
			{
				if (!IsValid () || i >= m_mesh->FaceArity (m_index)) return -1;
				Mesh *m = M ();
				m->EnsureTexIndices ();
				m->m_faceTexIndices[m_mesh->FaceBegin (m_index) + i] = ti;
				m->IncrementRevision ();
				return 1;
			}
		int SetTexCoord (unsigned int i, float u, float v) const
			{
				if (!IsValid () || i >= m_mesh->FaceArity (m_index)) return -1;
				Mesh *m = M ();
				m->EnsureTexCoords ();
				const unsigned int k = 2 * (m_mesh->FaceBegin (m_index) + i);
				m->m_faceTexCoords[k]   = u;
				m->m_faceTexCoords[k+1] = v;
				m->IncrementRevision ();
				return 1;
			}

		void SetUsesTextureCoordinates (bool b) const
			{
				if (!IsValid ()) return;
				// Un drapeau faux sur un maillage qui n'en a aucun n'a rien a ecrire.
				if (!b && m_mesh->m_faceHasTex.empty ()) return;
				Mesh *m = M ();
				m->EnsureHasTexFlags ();
				m->m_faceHasTex[m_index] = b ? 1 : 0;
				m->IncrementRevision ();
			}

		// Le materiau n'est pas de la geometrie, mais le RENDU en depend et les
		// caches de rendu s'indexent sur la revision -- meme regle que
		// Mesh::SetMaterial et Mesh::Material_Add.
		void SetMaterialId (unsigned int mi) const
			{
				if (!IsValid ()) return;
				Mesh *m = M ();
				m->m_faceMaterial[m_index] = mi;
				m->IncrementRevision ();
			}

	private:
		// Le const_cast est confine ici : FaceRef ne se construit que depuis un
		// Mesh* non const, donc le maillage vise n'est pas const.
		Mesh *M (void) const { return const_cast<Mesh *>(m_mesh); }
	};

	// Hors bornes ou sur un trou : reference invalide, jamais un comportement
	// indefini.
	FaceRef FaceAt (unsigned int fi)
		{ return FaceExists (fi) ? FaceRef (this, fi) : FaceRef (); }
	ConstFaceRef FaceAt (unsigned int fi) const
		{ return FaceExists (fi) ? ConstFaceRef (this, fi) : ConstFaceRef (); }

	// COINS EN BLOC, pour qui doit parcourir toutes les faces vite (tampons de
	// rendu des surcouches, cgre/overlay_geometry.cpp). Rend le pool de coins
	// quand TOUTES les faces ont la meme arite et qu'aucune n'est retiree : les
	// coins de la face i sont alors [i * arity, (i + 1) * arity). Sinon nullptr,
	// et l'appelant passe par FaceAt -- un FaceAt par face coute plusieurs
	// controles par coin, soit de l'ordre de la seconde sur 28 M de triangles.
	const unsigned int *UniformFaceCorners (unsigned int &arity) const
		{
			if (m_faceArity == 0 || !m_faceRemoved.empty ()
			    || m_faceVertices.size () < (size_t)m_faceMaterial.size () * m_faceArity)
				return nullptr;
			arity = m_faceArity;
			return m_faceVertices.data ();
		}

	inline int GetFaceNVertices (unsigned int fi) const { return FaceAt (fi)->GetNVertices (); };
	inline int GetFaceMaterialId (unsigned int fi) const { return FaceAt (fi)->GetMaterialId (); };
	inline void SetFaceMaterialId (unsigned int fi, unsigned int mi) { FaceAt (fi)->SetMaterialId (mi); };
	void GetFaceBarycenter (unsigned int fi, Vector3f &bar) const
		{
			auto f = FaceAt (fi);
			if (f->GetNVertices () == 3)
			{
				unsigned int a = (unsigned int)f->GetVertex (0);
				unsigned int b = (unsigned int)f->GetVertex (1);
				unsigned int c = (unsigned int)f->GetVertex (2);
				bar.Set (
					   (m_pVertices[3*a] + m_pVertices[3*b] + m_pVertices[3*c]) / 3.f,
					   (m_pVertices[3*a+1] + m_pVertices[3*b+1] + m_pVertices[3*c+1]) / 3.f,
					   (m_pVertices[3*a+2] + m_pVertices[3*b+2] + m_pVertices[3*c+2]) / 3.f );
			}
		};

	int SetVertices(unsigned int nVertices, const float* pVertices);
	// Meme contrat, mais le tableau est ADOPTE (deplace) au lieu d'etre copie :
	// 3 flottants par sommet, taille multiple de 3, sinon -1 et rien ne change.
	// Pour les lecteurs de gros fichiers -- 1 Go de sommets pour un STL de 28 M
	// triangles, qu'une copie doublerait en memoire au pic.
	int SetVertices(std::vector<float> vertices);
	int SetVertexNormals(unsigned int nVerticesNormals, const float* pVerticesNormals);
	// Remplace le tableau entier. La taille doit valoir 3 * GetNVertices().
	int SetVertexNormals(std::vector<float> normals);

	// Normales par sommet : DERIVATION mise en cache, 3 flottants par sommet,
	// donc de taille 3 * GetNVertices() une fois remplies et VIDE avant. Comme la
	// bbox et les normales de face, rien ne detecte qu'elles sont perimees.
	//
	// Ecrire une normale NE TOUCHE PAS la revision de geometrie : une normale
	// n'est pas de la geometrie, elle s'en derive.
	const std::vector<float>& GetVertexNormals (void) const { return m_vertexNormals; }
	int SetVertexNormal (unsigned int i, float x, float y, float z);
	// Une SEULE composante (dim = 0, 1 ou 2). Existe pour les lecteurs de fichiers
	// qui recoivent les composantes une par une (rappel RPly).
	int SetVertexNormalComponent (unsigned int i, unsigned int dim, float value);
	// 3 * GetNVertices() zeros.
	void InitVertexNormals (void);

	// Tangentes par sommet : 4 flottants par sommet -- xyz la tangente, w le
	// signe de main (+1 ou -1), convention de l'attribut TANGENT de glTF 2.0 et
	// de cgre2::VertexPBR. Le nuanceur en tire la bitangente par
	// cross (N, T) * w.
	//
	// OPTIONNELLES, donc VIDES par defaut : c'est l'absence du tableau qui dit
	// « ce maillage n'a pas de tangentes », comme pour m_faceRemoved et les
	// tableaux d'UV par face. Un remplissage par defaut masquerait l'absence
	// derriere une donnee d'apparence valide.
	//
	// DERIVATION, comme les normales par sommet : les ecrire NE TOUCHE PAS la
	// revision de geometrie. Le calcul vit dans tangents.h, en fonctions libres.
	//
	// TROIS categories d'operations, et la troisieme est la dangereuse :
	//
	//  - CE QUI LES PERD, comme les couleurs et les normales par sommet :
	//    Append, SetVertices avec un compte DIFFERENT, et toute operation qui
	//    construit un maillage NEUF -- la decimation (simplification.h)
	//    notamment. Cas benin : l'absence du tableau est le signal.
	//  - CE QUI LES TRANSPORTE : DeleteVertices, SplitVerticesByUVSeams (recopie
	//    exacte vers les duplicats du sommet source), MergeVertices (recopie
	//    celles du REPRESENTANT, approximatives apres soudure -- les tangentes
	//    ne sont pas un critere de fusion).
	//  - CE QUI LES REND FAUSSES SANS LES PERDRE : toute operation qui deplace
	//    les sommets a compte CONSTANT -- SetVertices avec le meme compte, donc
	//    smoothing_laplacian et smoothing_taubin, les transformations
	//    geometriques, add_gaussian_noise. Le tableau survit, parallele et
	//    d'apparence valide, mais decrit la geometrie d'AVANT.
	//
	// C'est cette troisieme categorie que AreTangentsValid() detecte : elle
	// confronte l'estampille posee a l'ecriture a la revision de geometrie
	// courante, exactement comme AreTensorsValid() pour les tenseurs.
	unsigned int GetNTangents (void) const
		{ return (unsigned int)(m_vertexTangents.size () / 4); }
	const std::vector<float>& GetVertexTangents (void) const { return m_vertexTangents; }
	// Remplace le tableau entier. Taille acceptee : 4 * GetNVertices(), ou 0.
	// Toute autre taille est refusee et laisse le tableau inchange.
	//
	// Estampille les tangentes contre la revision courante, ou invalide
	// l'estampille quand le tableau rendu est vide.
	int SetVertexTangents (std::vector<float> tangents);
	// Ecriture d'UNE tangente. NE RE-ESTAMPILLE PAS : une ecriture partielle ne
	// dit rien de la fraicheur du reste du tableau. Un remplissage sommet par
	// sommet apres une edition de geometrie doit donc finir par
	// SetVertexTangents, ou assumer que AreTangentsValid() rende faux.
	int SetVertexTangent (unsigned int i, float x, float y, float z, float w);
	// Vrai quand le maillage porte des tangentes ET qu'aucune edition de
	// geometrie n'a eu lieu depuis leur ecriture.
	//
	// CONSERVATEUR par construction : la reponse est « calculees sur CETTE
	// geometrie », pas « exactes ». Deux situations rendent faux sur des
	// tangentes pourtant justes :
	//
	//  - une operation qui les TRANSPORTE sans deplacer de sommet --
	//    DeleteVertices -- incremente tout de meme la revision ;
	//  - une ecriture posee AVANT d'autres editions du maillage, meme
	//    etrangeres aux positions : ecrire les faces, poser les indices d'UV
	//    ou changer un materiau incremente la revision et perime l'estampille.
	//
	// Consequence pour tout producteur de tangentes : appeler
	// SetVertexTangents EN DERNIER, une fois la geometrie figee. Un faux
	// « perime » coute un recalcul ; un faux « valide » donnerait un eclairage
	// faux sans signal.
	bool AreTangentsValid (void) const;

	// Occlusion ambiante par sommet : 1 flottant par sommet dans [0, 1],
	// 1 = libre, 0 = occulte (ComputeVertexAmbientOcclusion,
	// vertex_ambient_occlusion.h). OPTIONNELLE, donc VIDE par defaut.
	//
	// DONNEE DE RENDU estampillee, sur le modele des tangentes : l'ecrire ne
	// touche pas la revision de geometrie, et toute ecriture qui l'incremente
	// (positions, topologie, materiaux) la rend perimee. Elle est videe la ou
	// les tangentes le sont (Init, InitVertices, SetVertices a compte different,
	// Append). Les operations qui transportent les tangentes ne la transportent
	// PAS : elle y devient perimee, et un tableau de taille desaccordee est
	// refuse par IsVertexAmbientOcclusionValid.
	//
	// Consommateurs : lire le tableau seulement si IsVertexAmbientOcclusionValid.
	// BuildPolygonRenderData n'emet le canal qu'a cette condition.
	const std::vector<float>& GetVertexAmbientOcclusion (void) const { return m_vertexAO; }
	// Remplace le tableau entier. Taille acceptee : GetNVertices(), ou 0 (efface).
	// Valeurs acceptees : [0, 1], NaN exclu. Tout refus rend -1 et laisse le
	// tableau inchange. Estampille contre la revision courante et change la cle
	// GetVertexAmbientOcclusionKey.
	int SetVertexAmbientOcclusion (std::vector<float> ao);
	// Vrai quand le tableau a un flottant par sommet ET qu'aucune ecriture de
	// donnees source n'a eu lieu depuis SetVertexAmbientOcclusion.
	bool IsVertexAmbientOcclusionValid (void) const;
	// Cle de cache des consommateurs de rendu (VBOManager) : change a chaque
	// SetVertexAmbientOcclusion, effacement compris, et a Init. La revision de
	// geometrie ne suffit pas : poser l'AO ne l'incremente pas.
	uint64_t GetVertexAmbientOcclusionKey (void) const { return m_aoKey; }

	// Remplace TOUTES les faces par nFaces faces de meme arite, en liberant les
	// anciennes. Incremente la revision.
	//
	// ⚠ pTextureCoordinates est IGNORE, et l'a toujours ete -- le corps ne le lit
	// nulle part. Aucun appelant ne le renseigne. Conserve pour ne pas casser les
	// signatures ; a supprimer, pas a implementer, faute de contrat clair sur ce
	// qu'il designerait (indices par coin ? par face ?).
	int SetFaces (unsigned int nFaces, unsigned int nVerticesPerFace,
		      unsigned int *pFaces, unsigned int *pTextureCoordinates=nullptr);
	// Remplace TOUTES les faces par des triangles, 3 indices par face, tableau
	// ADOPTE (deplace) au lieu d'etre copie. Meme effet que SetFaces (n, 3, ...).
	// Taille multiple de 3, sinon -1 et rien ne change. Incremente la revision.
	int SetTriangleFaces (std::vector<unsigned int> indices);
	//int SetTextureCoordinates (unsigned int nTextureCoordinates, float *pTextureCoordinates);

	int SetVertex (unsigned int i, float x, float y, float z);
	// Une SEULE composante (dim = 0, 1 ou 2), pour les lecteurs de fichiers qui
	// les recoivent une par une (rappels RPly).
	int SetVertexComponent (unsigned int i, unsigned int dim, float value);
	// Vector3f overload (migration vers TVector3 ; les versions scalaires restent)
	inline int SetVertex (unsigned int i, const Vector3f &v) { return SetVertex (i, v.x, v.y, v.z); }
	int SetFace (unsigned int i,
		     unsigned int a, unsigned int b, unsigned int c);
	int SetFace (unsigned int i,
		     unsigned int a, unsigned int b, unsigned int c, unsigned int d);

	//
	// Curvature tensors
	//
	// Vertex-parallel derived cache: one slot per vertex, a null slot meaning
	// "no tensor at this vertex" (border / non-manifold vertex). The cache is
	// stamped against the geometry revision (MarkTensorsComputed /
	// AreTensorsValid), which the tensors only ever READ: a tensor is not
	// geometry, so writing one leaves the revision alone -- were it bumped, the
	// stamp would never match and the cache could never be valid.
	//
	// Stockage par valeur : vector<optional<Tensor>>. L'option VIDE est
	// l'emplacement vide, ce qu'un vector<Tensor> nu ne saurait pas exprimer.
	//
	// SetTensor prend possession de `t` : la valeur est copiee dans l'emplacement,
	// l'argument est libere. nullptr vide l'emplacement -- c'est ainsi que les
	// estimateurs marquent un sommet de bord.
	unsigned int GetNTensors () const { return (unsigned int)m_tensors.size (); }
	Tensor* GetTensor (unsigned int index);
	const Tensor* GetTensor (unsigned int index) const;
	// An index outside the current slot count deletes `t` instead of growing the
	// array: the slots are vertex-parallel, growing them would break that.
	void SetTensor (unsigned int index, Tensor *t);
	// One null slot per vertex.
	void InitTensors (void);
	void ClearTensors (void);

	// Treatments on vertices
//	bool ColorizeVerticesDensity_Traverse (Octree &o, void *data);
	int ColorizeVerticesDensity (float k);

	// La revision bouge une fois PAR FACE, Flip () la portant : pas d'increment de
	// lot ici. Un increment supplementaire serait redondant, et un increment
	// deplace au niveau du lot laisserait FaceAt (i)->Flip () muet quand il est
	// appele seul.
	void FlipFaces (void)
		{
			for (unsigned int i=0; i<GetNFaces (); i++)
				FaceAt (i)->Flip();
		}

	// edit
	int DeleteVertices (funcptr_v func);

	// Split vertices along UV seams so that UVs become VERTEX-PARALLEL (one UV
	// per vertex, m_texCoords sized 2*m_nVertices). A topological
	// vertex carrying several UVs (a seam / "wedge") is duplicated into one
	// vertex per distinct UV; positions (and per-vertex colours/normals) are
	// copied, faces are reindexed. This is the standard "explode UV wedges"
	// operation — general-purpose (rendering, decimation that must carry UVs,
	// export). No-op if the mesh has no UVs or its UVs are already
	// vertex-parallel. Bumps the geometry revision.
	//
	// LE DECOUPAGE PORTE SUR LES COUTURES DU JEU 0, ET C'EST SUFFISANT tant que
	// le jeu 1 reste parallele aux sommets : un jeu deja parallele n'a pas de
	// couture. Le jeu 1, les tangentes, les couleurs et les normales sont
	// simplement RECOPIES depuis le sommet source vers ses duplicats.
	//
	// ⚠ Cette suffisance est CONDITIONNELLE a l'asymetrie des deux jeux, dont
	// la portee est enoncee une seule fois : voir GetTextureCoordinates1.
	void SplitVerticesByUVSeams (void);
	// Dedouble les sommets dont les coins portent des normales differentes, et
	// ecrit ces normales par sommet. `cornerNormals` : 3 flottants par coin,
	// faces dans l'ordre, coins dans l'ordre de la face, aucun pour une face
	// supprimee -- la disposition de CreaseNormals (mesh_crease_normals.h).
	//
	// Le sommet v garde son indice et prend la normale de son premier coin ;
	// chaque autre normale distincte (egalite exacte des trois composantes)
	// ajoute un doublon en fin de tableau. Les points et les lignes, qui
	// designent des sommets par indice, restent donc valides. Un sommet sans
	// coin garde sa normale si elle est non nulle, et prend (0, 0, 1) sinon.
	//
	// Les couleurs, les UV paralleles aux sommets (jeux 0 et 1), les tangentes
	// et les tenseurs sont recopies du sommet source vers ses doublons ; un
	// indice d'UV de coin qui designait le sommet designe son doublon. Les
	// tangentes sont ensuite reorthogonalisees contre la normale du sommet.
	//
	// Tableaux NON paralleles aux sommets : des UV du jeu 0 en pool ne sont pas
	// touches (les indices de coin y renvoient) ; le jeu 1, les tangentes et les
	// tenseurs sont VIDES, faute de pouvoir les reindexer.
	//
	// Rend -1 et ne modifie rien si la taille ne vaut pas 3 fois le nombre de
	// coins ; le nombre de sommets ajoutes sinon. Incremente la revision.
	int SplitVerticesByCornerNormals (const std::vector<float> &cornerNormals);
	// Weld vertices closer than `tolerance`. The weld is geometric: vertex
	// normals are NOT a criterion (callers recompute them afterwards), so all
	// coincident vertices weld — including across facet boundaries of an STL —
	// and the operation is idempotent. UV seams and per-vertex colour islands
	// are preserved (coincident vertices whose UV/colour differ are kept).
	int MergeVertices (float tolerance = 1e-6f);

	// Bilan de Repair. Faces degenerees : celles que la soudure rend
	// degenerees (indice repete, retirees par MergeVertices) plus celles
	// d'aire < weldTolerance^2 (sommets alignes ou confondus sans etre soudes,
	// par exemple de part et d'autre d'une couture UV).
	//
	// Defauts non manifold : AVANT, sommets de meme position reunis (ce que
	// voit un lecteur qui soude) ; APRES, par indices (ce que montre
	// GetTopologicIssues, et ce que gardent OBJ, GLB, 3MF -- pas le STL, qui
	// n'a pas d'indices).
	struct RepairStats
	{
		float        weldTolerance   = 0.0f;   // tolerance effectivement employee
		unsigned int verticesBefore  = 0, verticesAfter = 0;
		unsigned int facesBefore     = 0, facesAfter    = 0;
		unsigned int degenerateFaces = 0;      // retirees
		unsigned int duplicateFaces  = 0;      // retirees
		unsigned int opposedFacePairs = 0;     // paires de faces opposees retirees (2 faces chacune)
		unsigned int nonManifoldEdgesBefore = 0, nonManifoldVerticesBefore = 0;
		unsigned int nonManifoldEdgesSplit  = 0;   // aretes a plus de deux faces separees
		unsigned int nonManifoldVerticesSplit = 0; // sommets dupliques (au moins une copie)
		unsigned int verticesAddedBySplit   = 0;
		unsigned int nonManifoldEdgesAfter  = 0, nonManifoldVerticesAfter = 0;
	};

	// Reparation topologique, dans cet ordre :
	//  1. soudure des sommets (MergeVertices, tolerance weldTolerance) ;
	//  2. retrait des faces degenerees ;
	//  3. faces en double, a ENSEMBLE de positions egal a celui d'une face
	//     gardee : de meme orientation, la nouvelle est retiree ; d'orientation
	//     opposee (deux volumes colles par cette face), les DEUX sont retirees,
	//     ce qui reunit les deux volumes ;
	//  4. separation des aretes et sommets non manifold. Autour d'une arete a
	//     plus de deux faces, les faces sont rangees par angle et associees deux
	//     a deux, chaque paire bordant un meme volume (d'apres l'orientation des
	//     faces) ; puis chaque sommet recoit une copie par eventail de faces
	//     au-dela du premier. Deux volumes qui se touchaient (seuil contre mur)
	//     deviennent deux coques fermees qui ne partagent plus de sommet. Les
	//     POSITIONS ne changent pas : le contact demeure, et un lecteur qui
	//     soude (STL, ValidateMesh) le revoit non manifold.
	//
	// Les positions se comparent exactement apres soudure ; deux copies d'un
	// sommet gardees par une couture UV comptent pour un seul point.
	// weldTolerance <= 0 : DefaultWeldTolerance (mesh_validation.h). Les
	// sommets que plus aucune face ne cite restent. Les normales sont a
	// recalculer (ComputeNormals). Incremente la revision. Idempotent : une
	// seconde passe ressoude puis resepare a l'identique.
	RepairStats Repair (float weldTolerance = 0.0f);

	// Aretes portees par plus de deux faces et sommets dont les faces forment
	// plusieurs eventails, PAR INDICES de sommets (deux sommets confondus mais
	// distincts ne sont pas reunis). Faces trouees ou a indice hors bornes ignorees.
	void CountNonManifold (unsigned int &edges, unsigned int &vertices) const;

	// Coins des faces (occurrence d'un sommet dans une face), dans l'ordre des
	// faces ; usage interne de Repair et CountNonManifold.
	struct CornerTableData
	{
		std::vector<unsigned int> start;   // nFaces + 1 ; face trouee : aucun coin
		std::vector<unsigned int> vertex;  // coin -> indice de sommet
		std::vector<unsigned int> face;    // coin -> face
		std::vector<unsigned int> slot;    // coin -> position dans le pool des faces
	};
	CornerTableData BuildCornerTable (void) const;

	// noise
	void add_gaussian_noise (float variance);

	void GetTopologicIssues(std::vector<unsigned int>& nonManifoldBorders, std::vector<unsigned int>& borders) const;

	// IO
	// The format-specific import/export helpers now live in class MeshIO
	// (mesh_io.h). The public entry points below are thin delegators.
public:
	int load (const char *filename);
	int save (const char *filename) const;
	int export_stl_binary (const char *filename) const;   // Binary STL (caller chooses format)

	// bbox
	//
	// ⚠ Derivation MISE EN CACHE, et sans detection de peremption : bbox() rend
	// la derniere valeur calculee, telle quelle. C'est a l'appelant d'appeler
	// computebbox() apres toute modification des positions, faute de quoi les
	// trois lectures ci-dessous decrivent une geometrie qui n'existe plus. Sur un
	// maillage jamais passe par computebbox(), la boite est vide.
	int computebbox (void);
	const BoundingBox& bbox() const;
	// Boite A JOUR : recalculee seulement si la revision a change depuis le
	// dernier computebbox(). Sure parce que toute ecriture des positions
	// incremente la revision (voir GetRevision) et qu'Init invalide
	// l'estampille en meme temps qu'il remet la revision a zero.
	const BoundingBox& CurrentBBox ();
	float bbox_diagonal_length (void) const;
	float GetLargestLength(void) const;

	// area
	float GetFaceArea (unsigned int fi) const;
	float GetArea (void) const;
	float* GetAreas (void) const;
	float* GetCumulativeAreas (void) const;

	//
	// normals
	//
	void ComputeNormals (void);

	// Normales par face : DERIVATION mise en cache, 3 flottants par face, dans
	// l'ordre des faces, donc de taille 3 * GetNFaces() des que ComputeNormals()
	// est passe -- et VIDE avant. Comme la bbox, rien ne detecte qu'elles sont
	// perimees : c'est a l'appelant d'appeler ComputeNormals() apres une
	// modification de geometrie.
	//
	// La vue est const et le restera : la seule ecriture legitime est par face,
	// via SetFaceNormal.
	const std::vector<float>& GetFaceNormals (void) const { return m_faceNormals; }
	int SetFaceNormal (unsigned int fi, float x, float y, float z);
	
	//
	// stats
	//
	int stats_vertices_in_faces (int *verticesinfaces, int n) const;

	unsigned int GetNVertices() const;
	// Positions : 3 flottants par sommet. Vue en LECTURE ; l'ecriture passe par
	// SetVertex / SetVertexComponent / SetVertices, qui incrementent la revision
	// de geometrie.
	const std::vector<float>& GetVertices (void) const { return m_pVertices; }
	unsigned int GetNFaces() const;
	// Segments de ligne ('l' d'un OBJ) : les indices vont PAR PAIRES, une
	// polyligne de N sommets donnant N-1 segments. AddLine est la seule ecriture
	// par element, et c'est elle qui garantit la parite -- un push_back nu sur le
	// tableau ne la garantit pas, et un index orphelin serait silencieusement
	// perdu par la division de GetNLines().
	//
	// Ces indices designent des sommets : ils deviennent faux si la numerotation
	// des sommets change, et rien ne le detecte.
	unsigned int GetNLines()  const { return (unsigned int)(m_lines.size() / 2); }
	const std::vector<unsigned int>& GetLines (void) const { return m_lines; }
	void AddLine (unsigned int a, unsigned int b);
	// La taille doit etre PAIRE ; un dernier index impair serait ignore.
	void SetLines (std::vector<unsigned int> lines);
	// Points isoles ('p' d'un OBJ) : un indice de sommet par point. Memes
	// reserves que les segments de ligne -- ces indices designent des sommets et
	// deviennent faux si la numerotation change, sans que rien ne le detecte.
	unsigned int GetNPoints() const { return (unsigned int)m_points.size(); }

	// Coordonnees de texture du MAILLAGE : 2 flottants par entree. Les faces y
	// renvoient par leurs indices de coin (cf. Face), donc leur nombre n'est PAS
	// necessairement celui des sommets.
	//
	// ⚠ LE COMPTE ET LE TABLEAU SONT INDEPENDANTS, et c'est un defaut connu :
	// import_3ds remplit le tableau en laissant le compte a zero, si bien que la
	// verification de coherence de MeshIO desactive les UV par face alors que les
	// donnees sont la. C'est pourquoi SetTextureCoordinates exige les deux
	// explicitement -- pour que le desaccord se voie au lieu d'etre subi.
	unsigned int GetNTextureCoordinates (void) const { return m_nTexCoords; }
	const std::vector<float>& GetTextureCoordinates (void) const { return m_texCoords; }
	int SetTextureCoordinate (unsigned int i, float u, float v);
	int SetTextureCoordinates (std::vector<float> uv, unsigned int nTexCoords);

	// SECOND JEU DE COORDONNEES DE TEXTURE (TEXCOORD_1 de glTF), typiquement
	// une parametrisation separee pour l'occlusion ambiante ou une carte de
	// lumiere.
	//
	// UNE SEULE FORME, ET C'EST DELIBERE. Le jeu 0 en a deux -- un tableau du
	// maillage adresse par des indices de coin (modele OBJ) et des valeurs par
	// coin -- parce que deux formats l'exigent. Le jeu 1 n'existe que dans
	// glTF, dont l'accesseur est indexe PAR SOMMET : il est donc PARALLELE AUX
	// SOMMETS, taille 2 * GetNVertices() ou 0, et rien ne l'adresse par coin.
	//
	// Cette asymetrie est ce qui evite d'avoir a decouper les sommets sur
	// l'UNION des coutures des deux jeux : un jeu deja parallele aux sommets
	// n'a aucune couture a decouper. Ajouter un jour un modele par coin pour le
	// jeu 1 rendrait ce decoupage OBLIGATOIRE, et
	// Mesh::SplitVerticesByUVSeams produirait alors plus de sommets qu'aujourd'hui.
	//
	// Le compte n'est PAS un membre separe : il se derive du tableau, ce qui
	// interdit par construction le desaccord dont souffre le jeu 0.
	//
	// Memes operations qui le perdent et le transportent que les tangentes
	// (cf. GetVertexTangents).
	unsigned int GetNTextureCoordinates1 (void) const
		{ return (unsigned int)(m_texCoords1.size () / 2); }
	const std::vector<float>& GetTextureCoordinates1 (void) const { return m_texCoords1; }
	// Remplace le tableau entier. Taille acceptee : 2 * GetNVertices(), ou 0.
	// Toute autre taille est refusee et laisse le tableau inchange.
	int SetTextureCoordinates1 (std::vector<float> uv);
	const std::vector<unsigned int>& GetPoints (void) const { return m_points; }
	void AddPoint (unsigned int v);
	void SetPoints (std::vector<unsigned int> points);
	bool IsTriangleMesh() const;

	// triangulation
	void triangulate_regular_heightfield (unsigned int width, unsigned int height);

	//
	// Materials
	//
	// Ownership: Mesh owns its materials via unique_ptr. SetMaterial and
	// Material_Add take a raw pointer to a heap-allocated Material that the
	// caller has just `new`ed — ownership transfers to Mesh.
	//
	unsigned int GetNMaterials () const { return (unsigned int)m_materials.size(); }

	Material* GetMaterial (unsigned int id)
		{
			if (id < m_materials.size())
				return m_materials[id].get();
			return nullptr;
		}
	const Material* GetMaterial (unsigned int id) const
		{
			if (id < m_materials.size())
				return m_materials[id].get();
			return nullptr;
		}
	int GetMaterialId (const std::string & material_name) const
		{
			for (size_t i = 0; i < m_materials.size(); ++i)
				if (m_materials[i] && m_materials[i]->GetName() == material_name)
					return (int)i;
			return -1;
		}
	// Les materiaux ne sont pas de la geometrie, mais le RENDU en depend, et les
	// caches de rendu s'indexent sur la revision : ces deux ecritures
	// l'incrementent donc. En pratique elles n'ont lieu qu'a l'import ou a la
	// generation, avant qu'aucun accelerateur ni tenseur n'existe.
	void SetMaterial (unsigned int id, Material *pMaterial)
	{
		if (id >= m_materials.size())
			m_materials.resize(id + 1);
		m_materials[id].reset(pMaterial);
		IncrementRevision ();
	};

	unsigned int Material_Add (Material *pMaterial)
	{
		m_materials.emplace_back(pMaterial);
		IncrementRevision ();
		return (unsigned int)m_materials.size() - 1;
	};

	// Comme FlipFaces : la revision bouge une fois par face, SetMaterialId la
	// portant.
	void ApplyMaterial (unsigned int id)
	{
		if (id >= m_materials.size())
			return;
		for (unsigned int i=0; i<GetNFaces (); i++)
			FaceAt (i)->SetMaterialId (id);
	}

	//
	// Transformations
	//
	void centerize (void);
	void scale (float s);
	void scale_xyz (float sx, float sy, float sz);
	void translate (float tx, float ty, float tz);
	void transform (float mrot[9]);
	void transform (const Matrix3f &m);

	//
	unsigned int CountEdges (void) const;
	int Append (Mesh *m);

	//
	// Composantes connexes et decoupage -- mesh_components.cpp
	//
	// La connexite suit les INDICES de sommets, pas les positions : une soupe de
	// triangles (STL non soude) donne une composante par triangle. Souder
	// d'abord avec MergeVertices si besoin.
	//
	//   SharedEdge   : deux faces sont reliees si elles partagent une arete
	//                  (meme non manifold ou mal orientee). Deux solides qui se
	//                  touchent par un seul sommet restent SEPARES ;
	//   SharedVertex : un sommet commun suffit.
	//
	enum class Connectivity { SharedEdge, SharedVertex };
	static constexpr unsigned int kNoComponent = 0xFFFFFFFFu;

	// Remplit faceComponent (une entree par face, indice < GetNFaces ()) et
	// renvoie le nombre de composantes. Numerotation DETERMINISTE : par ordre de
	// premiere face. Les faces supprimees (trous) et les faces sans sommet
	// recoivent kNoComponent.
	unsigned int ComputeConnectedComponents (std::vector<unsigned int> &faceComponent,
	                                         Connectivity connectivity = Connectivity::SharedEdge) const;

	// Nouveau maillage fait des faces listees (dans cet ordre), sommets compactes.
	// Recopie : positions, normales / couleurs / tangentes / occlusion / UV1 par
	// sommet, normales de face, UV (indices et par coin, tableau compacte),
	// materiaux UTILISES (clones, indices renumerotes), et les lignes / points
	// dont tous les sommets sont repris. Nom conserve. Indices de face hors
	// bornes ou de faces supprimees ignores.
	std::unique_ptr<Mesh> ExtractFaces (const std::vector<unsigned int> &faces) const;

	// Un maillage par composante, dans l'ordre de ComputeConnectedComponents,
	// nommes <nom>_<k> (k a partir de 0). Vide si le maillage n'a aucune face.
	std::vector<std::unique_ptr<Mesh>> SplitConnectedComponents (
		Connectivity connectivity = Connectivity::SharedEdge) const;

	// Nom du maillage. Init () le remet a "#NoName#".
	void SetName (const std::string &name) { m_name = name; };
	const std::string& GetName (void) const { return m_name; };

private:
	std::string m_name;

	// =====================================================================
	//  Stockage des faces -- tableaux plats
	// =====================================================================
	//
	// m_faceVertices est le POOL de coins. Les coins de la face i occupent
	// [FaceBegin (i), FaceBegin (i) + FaceArity (i)).
	//
	// DEUX FORMES, decrites par m_faceArity :
	//
	//  - ARITE UNIFORME (m_faceArity >= 1) : m_faceOffsets et m_faceCorners sont
	//    VIDES et FaceBegin (i) vaut i * m_faceArity. Un maillage tout triangles ne
	//    paie donc aucun tableau d'offsets.
	//
	//  - MIXTE (m_faceArity == 0) : m_faceOffsets[i] et m_faceCorners[i] decrivent
	//    la tranche de la face i.
	//
	//    ⚠ Les offsets NE SONT PAS MONOTONES dans cette forme : changer l'arite
	//    d'une face ajoute sa tranche en fin de pool, ce qui garde SetNVertices en
	//    temps constant amorti au prix de tranches orphelines. Ne rien supposer de
	//    la forme offsets[i+1] == offsets[i] + arite.
	//
	// La forme uniforme est un DESCRIPTEUR, pas un second stockage : derivable du
	// pool a tout moment, donc verifiable (AssertFaceStorage).
	std::vector<unsigned int> m_faceVertices;
	std::vector<unsigned int> m_faceOffsets;
	std::vector<unsigned int> m_faceCorners;
	unsigned int m_faceArity = 0;

	// Un par face, TOUJOURS present : c'est lui qui porte le nombre de faces. Il
	// n'existe aucun membre de comptage separe, qui pourrait en diverger.
	std::vector<unsigned int> m_faceMaterial;

	// VIDE quand le maillage n'a aucun trou. Mesh_half_edge::edge_contract
	// supprime des faces sans changer le compte.
	std::vector<uint8_t> m_faceRemoved;

	// UV par face : OPTIONNELS, au niveau du MAILLAGE. Ces trois tableaux sont
	// VIDES tant que personne n'ecrit d'UV.
	//
	// Les deux representations coexistent sans fusion : des indices dans le
	// tableau d'UV du maillage (modele OBJ), et des valeurs par coin.
	std::vector<unsigned int> m_faceTexIndices;  // 1 par coin, indexe comme m_faceVertices
	std::vector<float>        m_faceTexCoords;   // 2 par coin
	std::vector<uint8_t>      m_faceHasTex;      // 1 par face

	// --- Indexation. Le seul endroit qui connait la disposition du pool. ---
	inline unsigned int FaceBegin (unsigned int i) const
		{ return m_faceOffsets.empty () ? i * m_faceArity : m_faceOffsets[i]; }
	inline unsigned int FaceArity (unsigned int i) const
		{ return m_faceCorners.empty () ? m_faceArity : m_faceCorners[i]; }
	inline bool FaceExists (unsigned int i) const
		{
			return i < m_faceMaterial.size ()
			       && (m_faceRemoved.empty () || !m_faceRemoved[i]);
		}

	// Passe de la forme uniforme a la forme mixte, sans changer le contenu.
	// Appelee des qu'une arite par face doit differer des autres.
	void MaterialiseFaceOffsets (void);
	// Change l'arite de la face fi. Ajoute une tranche en fin de pool si elle
	// grandit ; se contente de reduire le compte si elle rapetisse.
	void SetFaceArity (unsigned int fi, unsigned int n);
	// Alloue a la demande les tableaux d'UV, dimensionnes sur le pool.
	void EnsureTexIndices (void);
	void EnsureTexCoords (void);
	void EnsureHasTexFlags (void);
	// Verification du descripteur d'arite contre le pool. Vide en release.
	// Invariants de taille, en temps CONSTANT : appelable par face.
	void AssertFaceStorage (void) const;
	// Verification complete, LINEAIRE : reservee aux operations en masse.
	void AssertFaceStorageFull (void) const;
	// Remet la face a l'etat neuf : triangle, sans materiau, sans UV, vivante.
	void ResetFace (unsigned int fi);
	// Repasse a la forme uniforme quand toutes les arites coincident.
	void CompactFaceArity (void);
	// Ne garde que les faces listees, dans cet ordre, et compacte le pool.
	// Les trous et les tranches orphelines disparaissent.
	void KeepFaces (const std::vector<unsigned int> &keep);

	// Corps de ExtractFaces / SplitConnectedComponents. vertexMap et uvMap sont
	// des tableaux de travail (GetNVertices () et GetNTextureCoordinates ()
	// entrees, tous a kNoComponent) rendus dans cet etat ; lines et points
	// listent les segments / points CANDIDATS (indices dans m_lines / 2 et
	// m_points), repris si tous leurs sommets le sont.
	std::unique_ptr<Mesh> BuildSubMesh (const std::vector<unsigned int> &faces,
	                                    std::vector<unsigned int> &vertexMap,
	                                    std::vector<unsigned int> &uvMap,
	                                    const std::vector<unsigned int> &lines,
	                                    const std::vector<unsigned int> &points) const;

	// Corps commun de BuildPolygonRenderData et BuildCreaseRenderData.
	// `crease` nul : disposition de BuildPolygonRenderData (flat). Non nul :
	// normales de coin de `crease`, sommets de rendu partages par (sommet,
	// normale, indice d'UV de coin) ; `flat` est alors ignore.
	PolygonRenderData BuildRenderData (bool flat, const CreaseNormals *crease) const;

private:
	unsigned int m_nVertices;
	std::vector<float> m_pVertices;

	unsigned int m_nTexCoords;
	std::vector<float> m_texCoords;

	// Jeu 1 : PARALLELE AUX SOMMETS (2 par sommet) ou VIDE. Voir
	// GetTextureCoordinates1.
	std::vector<float> m_texCoords1;

	std::vector<float> m_vertexNormals;
	std::vector<float> m_vertexColors;

	// 4 par sommet (xyz + signe de main) ou VIDE. Voir GetVertexTangents.
	std::vector<float> m_vertexTangents;

	std::vector<MaterialPtr>               m_materials;

	// Points isoles, un indice de sommet par point. Voir GetPoints().
	std::vector<unsigned int> m_points;

	// Segments de ligne, deux indices de sommet par segment. Voir GetLines().
	std::vector<unsigned int> m_lines;

	std::vector<float> m_faceNormals;

	BoundingBox m_bbox;
	// Revision a laquelle m_bbox a ete calculee ; (uint64_t)-1 : jamais.
	uint64_t m_bboxRevision = (uint64_t)-1;

	std::vector<std::optional<Tensor>>     m_tensors;

	uint64_t m_revision = 0;
	// Revision suivante d'un compteur GLOBAL : unique entre tous les maillages.
	static uint64_t NextRevision ();

	// Cache de GetCreaseNormals : resultat, revision et seuil de son calcul.
	mutable std::shared_ptr<const CreaseNormals> m_creaseNormals;
	mutable uint64_t m_creaseRevision = (uint64_t)-1;
	mutable float m_creaseAngle = 0.0f;

	// Geometry revision at which m_tensors was last computed; (uint64_t)-1
	// means "never computed / invalid".
	uint64_t m_tensorsRevision = (uint64_t)-1;
	// Meme role pour m_vertexTangents. Voir GetVertexTangents /
	// AreTangentsValid : c'est le seul moyen de distinguer des tangentes
	// fraiches de tangentes survivantes a un deplacement de sommets.
	uint64_t m_tangentsRevision = (uint64_t)-1;

	// Voir GetVertexAmbientOcclusion : 1 par sommet ou VIDE, revision de son
	// ecriture ((uint64_t)-1 : jamais), et cle de cache du rendu.
	std::vector<float> m_vertexAO;
	uint64_t m_aoRevision = (uint64_t)-1;
	uint64_t m_aoKey = 0;
};
