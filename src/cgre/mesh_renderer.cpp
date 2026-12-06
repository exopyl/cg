#include "../cgmesh/mesh.h" // Explicitly include Mesh definition early

#include <stdio.h>
#include <stdlib.h>

#include <type_traits>

#include "gl_wrapper.h"

#include "mesh_renderer.h"
#include "material_renderer.h"
#include "diagnostics.h"
#include "polygon_offset.h"
#include "overlay_buffers.h"
#include "../cgmesh/mesh_data_manager.h"

// VERROU. Cette structure est copiee par valeur a chaque maillage et a chaque
// image ; y remettre un conteneur a allocation dynamique ramenerait le cout
// quadratique qui figeait l'application. Le compilateur le refusera desormais.
static_assert (std::is_trivially_copyable<rendering_properties_s>::value,
               "rendering_properties_s doit rester trivialement copiable : elle est "
               "copiee par maillage et par image. Voir le commentaire de sa definition.");

// SURCOUCHES NON TEXTUREES. Le chemin VBO appelle mesh_draw avec
// `surfaceAlreadyDrawn`, ce qui saute le bloc de remplissage et donc
// l'ActivateDefaultMaterial qui y defait l'etat de texture : apres un materiau
// texture, GL_TEXTURE_2D reste actif sur l'unite 0 (albedo) et, pour une carte de
// reflexion, sur l'unite 1. Sans eclairage, la couleur d'une surcouche est alors
// MODULEE par un texel quelconque -- sans effet sur un trait noir, visible sur
// toute autre couleur.
//
// A appeler APRES un glPushAttrib (GL_ALL_ATTRIB_BITS) : GL_ENABLE_BIT sauve
// l'activation de chaque unite, GL_TEXTURE_BIT l'unite active, et le glPopAttrib
// du bloc restitue donc l'etat exact -- rien n'est change pour ce qui suit.
static void DisableOverlayTexturing ()
{
	glActiveTexture (GL_TEXTURE1);
	glDisable (GL_TEXTURE_2D);
	glActiveTexture (GL_TEXTURE0);
	glDisable (GL_TEXTURE_2D);
}

void rendering_properties_init (rendering_properties_s &prop)
{
	prop.shading = CG_shading_mode::Materials;
	prop.light = 1;
	prop.smooth = 1;
	prop.display_points = 0;
	prop.display_vertex_normals = 0;
	prop.display_face_normals = 0;
	prop.display_wireframe = 0;
	prop.display_fill = 1;
	// Repere ETEINT au demarrage, comme la grille et la base de coupe juste
	// dessous : ce sont trois surcouches d'aide, et la vue par defaut doit
	// montrer le MODELE, pas l'outillage autour. Le bouton de la barre d'outils
	// reste le meme, et RemoteConsole `toggle repere on` le rallume.
	prop.display_repere = 0;
	prop.display_grid = 0;
	prop.display_cutting_mat = 0;
	prop.normalized = 0;
	prop.pointsize = 1.;
	prop.linesize = 1.;
	prop.line_color[0]  = 0.15f; prop.line_color[1]  = 0.45f; prop.line_color[2]  = 0.85f;
	prop.point_color[0] = 0.90f; prop.point_color[1] = 0.20f; prop.point_color[2] = 0.20f;
	prop.display_warning = 0;
	prop.clipping_plane_active = 0;
	prop.clipping_plane_z = 0.0f;
	prop.crease_angle_deg = kDefaultCreaseAngleDeg;
}

float pointsize = 1.;






void mesh_draw (Mesh *mesh, rendering_properties_s &prop, const vector<int>& materialIds,
                bool surfaceAlreadyDrawn, cgre::OverlayBuffers *overlays)
{
	if (!mesh)
		return;

	// SURCOUCHES EN TAMPONS GPU (debt_cgre.md, 🔴 n°2). Sans tampons fournis
	// (appel direct), un jeu local sert le temps de l'image puis est rendu.
	cgre::OverlayBuffers localOverlays;
	cgre::OverlayBuffers &ovl = overlays ? *overlays : localOverlays;

	// TOUT CE QUI EST CONSTANT POUR LE MAILLAGE, hisse hors des boucles.
	//
	// Ces accesseurs rendent des references (mesh.h), donc rien n'est copie ;
	// mais ils etaient appeles par SOMMET, et surtout leurs gardes DIVERGEAIENT
	// d'une branche a l'autre.
	//
	// C'est de cette divergence qu'est ne le defaut : la garde `.empty()` sur les
	// coordonnees de texture etait presente dans les TROIS copies du bloc
	// triangle et absente des QUATRE copies du bloc quad. Un maillage a faces
	// quadrangulaires dont les faces annoncent des UV sans que le vecteur en
	// porte faisait un operator[] sur un vecteur vide -- donc, cote MSVC, un
	// deref de nullptr des le premier quad.
	//
	// Les normales n'etaient gardees NI par .empty() ni par indice, alors que
	// mesh.h:594 previent que c'est a l'appelant d'appeler ComputeNormals().
	const std::vector<float>& vertices = mesh->GetVertices ();
	const std::vector<float>& vnormals = mesh->GetVertexNormals ();
	const std::vector<float>& fnormals = mesh->GetFaceNormals ();
	const std::vector<float>& uvs      = mesh->GetTextureCoordinates ();
	const std::vector<float>& vcolors  = mesh->GetVertexColors ();
	const bool hasVNormals = !vnormals.empty ();
	const bool hasFNormals = !fnormals.empty ();
	const bool hasVColors  = !vcolors.empty ();

	if (prop.clipping_plane_active)
	{
		GLdouble plane[] = { 0.0, 0.0, -1.0, (GLdouble)prop.clipping_plane_z };
		glClipPlane(GL_CLIP_PLANE0, plane);
		glEnable(GL_CLIP_PLANE0);
	}

	// Renormalise normals on the GPU unconditionally: a safety net so lighting
	// stays correct whatever the vertex-normal magnitude or the modelview scale
	// (per-vertex normals are also unit-normalised at compute time now).
	glEnable(GL_NORMALIZE);

	// normalize the model
	if (prop.normalized)
	{
		const BoundingBox& bbox = mesh->bbox();
		float length = bbox.GetLargestLength();
		float scale = 1.f/ length;

		glPushMatrix ();
		glScalef (scale, scale, scale);
	}

	// points
	//
	// UN NUAGE NU SE DESSINE TOUJOURS. Des sommets, aucune face et aucune
	// primitive explicite : la surcouche ci-dessous est le SEUL chemin capable
	// de l'emettre, exactement comme le bloc des elements 'l'/'p' plus bas est
	// le seul a emettre ceux-la. Le subordonner a display_points, drapeau global
	// au canvas que l'hote deduit de la scene entiere, rendait le nuage
	// INVISIBLE des qu'un autre modele de la vue portait des lignes ou des
	// points -- un .ply de sommets ajoute a cote d'un .obj de segments ne
	// s'affichait plus. La geometrie d'un modele ne depend pas de ce que
	// contiennent ses voisins.
	const bool bareVertexCloud = mesh->GetNVertices () > 0
	                          && mesh->GetNFaces () == 0
	                          && mesh->GetLines ().empty ()
	                          && mesh->GetPoints ().empty ();

	// LES COULEURS PAR SOMMET PRIMENT, mais seulement quand elles ont un
	// sens : sur un NUAGE NU (.ply/.pset/.pts colores, le cas que ce bloc
	// protege) ou quand la vue est en mode « couleurs par sommet ».
	// `hasVColors` seul ne distingue rien -- Mesh::InitVertices remplit le
	// tableau d'un gris 0,5 pour tout maillage qu'elle cree (cf. le chemin
	// VBO, qui fait le meme constat) -- et laisser primer ce remplissage
	// rendait les points gris quel que soit le reglage.
	const bool pointVertexColors =
		hasVColors && (bareVertexCloud || prop.shading == CG_shading_mode::VertexColors);

	// Ce que cette image dessine : le reste des tampons est rendu tout de suite.
	{
		cgre::OverlayBuffers::Request r;
		r.points        = prop.display_points || bareVertexCloud;
		r.pointColors   = pointVertexColors;
		r.vertexNormals = prop.display_vertex_normals && hasVNormals;
		r.wireframe     = prop.display_wireframe != 0;
		r.elementLines  = !mesh->GetLines ().empty ();
		r.elementPoints = !mesh->GetPoints ().empty ();
		r.warning       = prop.display_warning != 0;
		ovl.Retain (r);
	}

	if (prop.display_points || bareVertexCloud)
	{
		glPushAttrib (GL_ALL_ATTRIB_BITS);
		glDisable (GL_LIGHTING);
		DisableOverlayTexturing ();
		// LA COULEUR DU REGLAGE « Point color », et non plus un rouge en dur :
		// prop.point_color ne servait qu'aux elements 'p' du fichier.
		glColor3f (prop.point_color[0], prop.point_color[1], prop.point_color[2]);
		glPointSize (prop.pointsize);

		// L'eclairage est coupe pour cette passe : les couleurs par sommet d'un
		// nuage colore s'appliquent des qu'elles ont un sens (tableau de
		// couleurs), sinon prop.point_color pose ci-dessus.
		ovl.DrawPoints (*mesh, pointVertexColors);
		glPopAttrib ();
	}

	// vertex normals
	// hasVNormals : cet overlay lisait GetVertexNormals()[3*i] sans aucune garde,
	// alors qu'il s'affiche precisement quand on doute des normales -- donc,
	// potentiellement, quand ComputeNormals n'a pas ete appele.
	if (prop.display_vertex_normals && hasVNormals)
	{
		float fVertexNormalsScale = 0.2f;
		glPushAttrib (GL_ALL_ATTRIB_BITS);
		glDisable (GL_LIGHTING);
		glLineWidth (2.f);
		glColor3f (0., 0., 1.);
		ovl.DrawVertexNormals (*mesh, fVertexNormalsScale);
		glPopAttrib ();
	}

	// polygons
	if (prop.display_fill && !surfaceAlreadyDrawn)
	{
		// Decalage du remplissage sous les surimpressions : polygon_offset.h.
		glEnable(GL_POLYGON_OFFSET_FILL);
		glPolygonOffset(cgre::kSurfacePolygonOffsetFactor, cgre::kSurfacePolygonOffsetUnits);

		int i_current_material = -1;

		// LE MODE D'OMBRAGE DECIDE, une fois pour tout le maillage.
		//
		// Hors des modes a materiaux (Materials, MaterialsNoPbr), aucun materiau
		// du maillage n'est active : la
		// couleur vient du materiau NEUTRE, ou des couleurs par sommet. Poser
		// l'etat ici plutot que par face evite de le reposer a chaque triangle,
		// et garde `i_current_material` a -1, ce dont la lecture des couleurs par
		// sommet plus bas se sert deja comme condition.
		//
		// Le mode sans PBR active les memes materiaux : ce chemin, en fixe-
		// fonction, ne connait de toute facon que leur projection de Phong, et
		// n'a pas le programme de surface pour en exploiter davantage.
		const bool useMeshMaterials = ShadingUsesMeshMaterials (prop.shading);
		const bool useVertexColors  = (prop.shading == CG_shading_mode::VertexColors)
		                              && !mesh->GetVertexColors ().empty ();
		if (useMeshMaterials)
		{
			// Le defaut est REPOSE a chaque maillage. Le laisser au reglage du
			// contexte, comme avant, le faisait ecraser par le premier materiau
			// active : la couleur d'un maillage sans materiau dependait alors de
			// ce qui avait ete dessine avant lui.
			MaterialRenderer::ActivateDefaultMaterial ();
		}
		else
		{
			MaterialRenderer::ActivateNeutralMaterial ();
			// Les couleurs par sommet passent par glColor : sans COLOR_MATERIAL
			// elles seraient ignorees sous eclairage, et le maillage sortirait
			// uniformement blanc.
			if (useVertexColors)
			{
				glColorMaterial (GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
				glEnable (GL_COLOR_MATERIAL);
			}
		}

		for (unsigned int i=0; i<mesh->GetNFaces (); i++)
		{
			auto pFace = mesh->FaceAt (i);

			// Constant pour la FACE, plus reevalue par sommet : la meme condition
			// l'etait 3 fois (triangle) ou 4 fois (quad), et chaque pFace->... passe
			// par ConstFaceRef::IsValid() puis Mesh::FaceExists().
			const bool hasUVThisFace = !uvs.empty ()
			                           && pFace->UsesTextureCoordinates ()
			                           && pFace->HasTexCoordIndices ();

			// Material management
			int meshMatId = pFace->GetMaterialId();
			if (useMeshMaterials && meshMatId != MATERIAL_NONE && meshMatId != i_current_material)
			{
				if (!materialIds.empty() && meshMatId < (int)materialIds.size())
				{
					int rendererId = materialIds[meshMatId];
					if (rendererId != -1)
					{
						MaterialRenderer::getInstance()->ActivateMaterial(rendererId);
						i_current_material = meshMatId;
					}
				}
				else {
					// fallback if no cache provided
					Material* mat = mesh->GetMaterial(meshMatId);
					if (mat) {
						int rendererId = MaterialRenderer::getInstance()->AddMaterial(mat);
						MaterialRenderer::getInstance()->ActivateMaterial(rendererId);
						i_current_material = meshMatId;
					}
				}
			}
			if (pFace->GetNVertices () == 3)
			{
				unsigned int a = pFace->GetVertex (0);
				unsigned int b = pFace->GetVertex (1);
				unsigned int c = pFace->GetVertex (2);

				glBegin (GL_TRIANGLES);

				// Face Normal (always used for FLAT shading or as base)
				if (hasFNormals) glNormal3f (fnormals[3*i], fnormals[3*i+1], fnormals[3*i+2]);

				// Vertex A
				if (useVertexColors || (hasVColors && !prop.light && i_current_material == -1))
					glColor3f (vcolors[3*a], vcolors[3*a+1], vcolors[3*a+2]);
				if (hasUVThisFace)
				{
					glColor3f (1., 1., 1.);
					const unsigned int ti = pFace->GetTexCoordIndex (0);
					// Indice issu du FICHIER : il n'etait borne nulle part.
					if (2*ti + 1 < uvs.size ()) glTexCoord2f (uvs[2*ti], uvs[2*ti+1]);
				}
				if (prop.smooth)
					if (hasVNormals) glNormal3f (vnormals[3*a], vnormals[3*a+1], vnormals[3*a+2]);
				glVertex3f (mesh->GetVertices ()[3*a], mesh->GetVertices ()[3*a+1], mesh->GetVertices ()[3*a+2]);
				
				// Vertex B
				if (useVertexColors || (hasVColors && !prop.light && i_current_material == -1))
					glColor3f (vcolors[3*b], vcolors[3*b+1], vcolors[3*b+2]);
				if (hasUVThisFace)
				{
					glColor3f (1., 1., 1.);
					const unsigned int ti = pFace->GetTexCoordIndex (1);
					// Indice issu du FICHIER : il n'etait borne nulle part.
					if (2*ti + 1 < uvs.size ()) glTexCoord2f (uvs[2*ti], uvs[2*ti+1]);
				}
				if (prop.smooth)
					if (hasVNormals) glNormal3f (vnormals[3*b], vnormals[3*b+1], vnormals[3*b+2]);
				glVertex3f (mesh->GetVertices ()[3*b], mesh->GetVertices ()[3*b+1], mesh->GetVertices ()[3*b+2]);
				
				// Vertex C
				if (useVertexColors || (hasVColors && !prop.light && i_current_material == -1))
					glColor3f (vcolors[3*c], vcolors[3*c+1], vcolors[3*c+2]);
				if (hasUVThisFace)
				{
					glColor3f (1., 1., 1.);
					const unsigned int ti = pFace->GetTexCoordIndex (2);
					// Indice issu du FICHIER : il n'etait borne nulle part.
					if (2*ti + 1 < uvs.size ()) glTexCoord2f (uvs[2*ti], uvs[2*ti+1]);
				}
				if (prop.smooth)
					if (hasVNormals) glNormal3f (vnormals[3*c], vnormals[3*c+1], vnormals[3*c+2]);
				glVertex3f (mesh->GetVertices ()[3*c], mesh->GetVertices ()[3*c+1], mesh->GetVertices ()[3*c+2]);

				glEnd ();
			}
			else if (pFace->GetNVertices () == 4)
			{
				unsigned int a = pFace->GetVertex (0);
				unsigned int b = pFace->GetVertex (1);
				unsigned int c = pFace->GetVertex (2);
				unsigned int d = pFace->GetVertex (3);
				glBegin (GL_QUADS);

				if (hasFNormals) glNormal3f (fnormals[3*i], fnormals[3*i+1], fnormals[3*i+2]);
				//if (hasVNormals) glNormal3f (vnormals[3*a], vnormals[3*a+1], vnormals[3*a+2]);
				if (hasUVThisFace)
				{
					glColor3f (1., 1., 1.);
					const unsigned int ti = pFace->GetTexCoordIndex (0);
					// Indice issu du FICHIER : il n'etait borne nulle part.
					if (2*ti + 1 < uvs.size ()) glTexCoord2f (uvs[2*ti], uvs[2*ti+1]);
				}
				glVertex3f (mesh->GetVertices ()[3*a], mesh->GetVertices ()[3*a+1], mesh->GetVertices ()[3*a+2]);
				
				//if (hasVNormals) glNormal3f (vnormals[3*b], vnormals[3*b+1], vnormals[3*b+2]);
				if (hasUVThisFace)
				{
					glColor3f (1., 1., 1.);
					const unsigned int ti = pFace->GetTexCoordIndex (1);
					// Indice issu du FICHIER : il n'etait borne nulle part.
					if (2*ti + 1 < uvs.size ()) glTexCoord2f (uvs[2*ti], uvs[2*ti+1]);
				}
				glVertex3f (mesh->GetVertices ()[3*b], mesh->GetVertices ()[3*b+1], mesh->GetVertices ()[3*b+2]);
				
				//if (hasVNormals) glNormal3f (vnormals[3*c], vnormals[3*c+1], vnormals[3*c+2]);
				if (hasUVThisFace)
				{
					glColor3f (1., 1., 1.);
					const unsigned int ti = pFace->GetTexCoordIndex (2);
					// Indice issu du FICHIER : il n'etait borne nulle part.
					if (2*ti + 1 < uvs.size ()) glTexCoord2f (uvs[2*ti], uvs[2*ti+1]);
				}
				glVertex3f (mesh->GetVertices ()[3*c], mesh->GetVertices ()[3*c+1], mesh->GetVertices ()[3*c+2]);
				
				//if (hasVNormals) glNormal3f (vnormals[3*d], vnormals[3*d+1], vnormals[3*d+2]);
				if (hasUVThisFace)
				{
					glColor3f (1., 1., 1.);
					const unsigned int ti = pFace->GetTexCoordIndex (3);
					// Indice issu du FICHIER : il n'etait borne nulle part.
					if (2*ti + 1 < uvs.size ()) glTexCoord2f (uvs[2*ti], uvs[2*ti+1]);
				}
				glVertex3f (mesh->GetVertices ()[3*d], mesh->GetVertices ()[3*d+1], mesh->GetVertices ()[3*d+2]);
				glEnd ();
			}
			else
			{
				glBegin (GL_POLYGON);
				for (unsigned int j=0; j<pFace->GetNVertices (); j++)
				{
					unsigned int a = pFace->GetVertex (j);
					glVertex3f (mesh->GetVertices ()[3*a], mesh->GetVertices ()[3*a+1], mesh->GetVertices ()[3*a+2]);
				}
				glEnd ();
			}
		}
		glDisable(GL_POLYGON_OFFSET_FILL);
		// COLOR_MATERIAL est REMIS comme il etait : il n'est active que pour les
		// couleurs par sommet, et le laisser ouvert ferait suivre le dernier
		// glColor a tout ce qui est dessine ensuite -- le fil de fer, les
		// reperes, le maillage suivant.
		glDisable (GL_COLOR_MATERIAL);
	}

	// lines
	if (prop.display_wireframe)
	{
		glPushAttrib (GL_ALL_ATTRIB_BITS);
		glDisable (GL_LIGHTING);
		// Le noir en dur rendait la texture inoffensive ; une couleur ne l'est
		// plus -- d'ou la desactivation, qui la protege de toute modulation.
		DisableOverlayTexturing ();
		// LA COULEUR DU REGLAGE « Line color ». Elle ne servait qu'aux elements
		// 'l' du fichier : le fil de fer restait noir quoi qu'on regle.
		glColor3f (prop.line_color[0], prop.line_color[1], prop.line_color[2]);

		glEnable (GL_LINE_SMOOTH);
		glLineWidth (prop.linesize);
			
		glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
		// Aretes de chaque face, dans l'ordre de l'ancienne boucle (meme image),
		// indices hors bornes ecartes : overlay_geometry.h.
		ovl.DrawWireframe (*mesh);
		glPopAttrib ();
	}

	// OBJ line ('l') and point ('p') elements are intrinsic mesh geometry
	// (segments de ligne / points isoles), not an optional overlay: they belong to the
	// mesh and are drawn with it whenever present. A lines/points file has no
	// faces, and the fast face managers (VBO / vertex array) don't know about
	// these primitives, so the immediate-mode path is the only place that can
	// emit them — hence they draw unconditionally here, alongside the surface.
	if (!mesh->GetLines ().empty() || !mesh->GetPoints ().empty())
	{
		glPushAttrib (GL_ALL_ATTRIB_BITS);
		glDisable (GL_LIGHTING);
		DisableOverlayTexturing ();

		if (!mesh->GetLines ().empty())
		{
			glEnable (GL_LINE_SMOOTH);
			glLineWidth (prop.linesize > 0.f ? prop.linesize : 1.f);
			glColor3f (prop.line_color[0], prop.line_color[1], prop.line_color[2]);
			ovl.DrawElementLines (*mesh);   // paires hors bornes ecartees
		}

		if (!mesh->GetPoints ().empty())
		{
			glPointSize (prop.pointsize > 0.f ? prop.pointsize : 1.f);
			glColor3f (prop.point_color[0], prop.point_color[1], prop.point_color[2]);
			ovl.DrawElementPoints (*mesh);   // indices hors bornes ecartes
		}

		glPopAttrib ();
	}

	// warning
	if (prop.display_warning)
	{
		glPushAttrib(GL_ALL_ATTRIB_BITS);
		glDisable(GL_LIGHTING);

		glEnable(GL_LINE_SMOOTH);
		glLineWidth(1.0f);

		glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

		// Aretes lues dans MeshDataManager pour CE maillage, televersees une
		// fois par revision. Une paire dont un indice depasse le nombre de
		// sommets est ecartee : l'ancienne boucle indexait `vertices` sans
		// controle (debt_cgre.md, 🔴 n°1).

		// non manifold
		glColor3f(1., 0., 0.);
		ovl.DrawNonManifoldEdges (*mesh);

		// borders
		glColor3f(1., 1., 0.);
		ovl.DrawBorders (*mesh);

		glPopAttrib();
	}

	if (prop.normalized)
	{
		glPopMatrix ();
	}
	glDisable(GL_NORMALIZE);

	if (prop.clipping_plane_active)
	{
		glDisable(GL_CLIP_PLANE0);
	}

	// Les surcouches (fil de fer, points, normales, diagnostic) passent toutes
	// par ici, APRES DrawMaterialGroups. Sans ce point de controle, une erreur
	// nee dans cette fonction n'etait vidangee qu'au dessin SUIVANT et se voyait
	// donc attribuee a DrawMaterialGroups -- diagnostic trompeur.
	if (!overlays)
		localOverlays.Release ();

	CGRE_CHECK_GL ("mesh_draw");
}



MeshRenderer *MeshRenderer::m_pInstance = new MeshRenderer;

MeshRenderer::MeshRenderer()
{

	m_vboManager = new VBOManager();
}

MeshRenderer::~MeshRenderer()
{
}

int MeshRenderer::AddMesh (Mesh *pMesh, CG_rendering_method method)
{
	if (!pMesh)
		return -1;

	rendering_element_s el;
	el.method = method;
	el.pMesh = pMesh;
	el.id = -1;
	el.overlays = std::make_shared<cgre::OverlayBuffers> ();
	rendering_properties_init (el.properties);

	switch (method)
	{
	case CG_RENDERING_DEFAULT:
		break;
	case CG_RENDERING_VBO:
		el.id = m_vboManager->addMesh (pMesh);
		break;
	default:
		break;
	}

	m_meshes.push_back(el);
	const int id = (int)m_meshes.size() - 1;
	m_meshToId[pMesh] = id;
	return id;
}

void MeshRenderer::RemoveMesh (Mesh *pMesh)
{
	auto it = m_meshToId.find(pMesh);
	if (it == m_meshToId.end())
		return;
	const int id = it->second;
	m_meshToId.erase(it);
	// LIBERER LES MATERIAUX DU MAILLAGE avant de lacher le pointeur.
	//
	// Le maillage est encore vivant a cet instant (les appelants -- fermeture
	// d'onglet, rechargement de modele -- appellent RemoveMesh AVANT de detruire
	// la scene), donc on peut encore enumerer ses materiaux. C'est le seul moment
	// ou c'est possible.
	//
	// Inconditionnel, sans comptage de references : Mesh::m_materials est un
	// vector<unique_ptr<Material>>, chaque maillage possede donc les siens et il
	// n'y a aucun partage entre maillages.
	for (unsigned int i = 0; i < pMesh->GetNMaterials (); i++)
	{
		if (Material *pMaterial = pMesh->GetMaterial (i))
			MaterialRenderer::getInstance ()->RemoveMaterial (pMaterial);
	}

	// LE CACHE TOPOLOGIQUE DE cgmesh (debt_cgre.md, 🔴 n°1). Les aretes de bord
	// d'un STL de 28 M triangles pesent ~670 Mo : elles sont rendues des le
	// retrait, sans attendre la destruction du maillage (qui purge aussi, depuis
	// debt_cgmesh.md A#2).
	MeshDataManager::GetInstance ().Invalidate (pMesh);

	if (id >= 0 && id < (int)m_meshes.size())
	{
		// LIBERER LES TAMPONS GPU DU MAILLAGE. Sans cela, les cinq objets GL
		// (positions, normales, couleurs, UV, indices) restaient en VRAM pour la
		// duree du processus : sur un maillage de 2 M de triangles, de l'ordre de
		// 72 Mo abandonnes a chaque cycle recharger / fermer.
		if (m_meshes[id].method == CG_RENDERING_VBO)
			m_vboManager->removeMesh (m_meshes[id].id);
		m_meshes[id].id = -1;

		// Idem pour les tampons des surcouches (fil de fer, avertissements...).
		if (m_meshes[id].overlays)
		{
			m_meshes[id].overlays->Release ();
			m_meshes[id].overlays.reset ();
		}

		// Mark slot vacant so Draw() skips it; we keep the slot to preserve
		// ids of other entries (other tabs / canvases) into m_meshes.
		m_meshes[id].pMesh = nullptr;

		// Le cache d'identifiants de materiaux devient caduc en meme temps : les
		// emplacements qu'il designe viennent d'etre rendus et seront reattribues.
		// GetMaterialRendererIds rend deja un vecteur vide pour un pMesh nul, mais
		// autant ne pas conserver des indices perimes.
		m_meshes[id].materialCache.rendererIds.clear ();
		m_meshes[id].materialCache.revision = (uint64_t)-1;
	}
}

// Etat de surface du chemin VBO, deduit des proprietes : source unique du
// dessin principal et de la pre-passe, qui doivent prendre la meme decision de
// reteleversement.
static SurfaceDrawState SurfaceStateOf (const rendering_properties_s& p)
{
	SurfaceDrawState state;
	state.flat             = !p.smooth;
	state.creaseAngleDeg   = p.crease_angle_deg;
	state.useMeshMaterials = ShadingUsesMeshMaterials (p.shading);
	state.allowPbr         = ShadingAllowsPbr (p.shading);
	state.useVertexColors  = p.shading == CG_shading_mode::VertexColors;
	state.lighting         = p.light != 0;
	return state;
}

void MeshRenderer::Draw (int id)
{
	if (id < 0 || id >= (int)m_meshes.size())
		return;

	rendering_element_s& el = m_meshes[id];
	if (!el.pMesh)
		return; // slot vacated by RemoveMesh

	// For the fast paths (display list, vertex array, VBO), mesh_draw's per-face
	// material activation loop is bypassed. Activate the mesh's first material
	// here so the GL state is correct before the bulk draw call. This works
	// because cgmesh's ApplyMaterial paints all faces of a mesh with one
	// material id (true for our 3dm import path and most current importers).
	auto activateMeshMaterial = [&]() {
		// Hors des modes a materiaux, et aussi quand le maillage n'en porte AUCUN :
		// le neutre est lie explicitement. Sans cela, l'etat GL herite du
		// maillage precedent s'appliquait -- l'apparence d'un maillage sans
		// materiau dependait de l'ordre de la scene.
		if (!ShadingUsesMeshMaterials (el.properties.shading))
		{
			MaterialRenderer::ActivateNeutralMaterial ();
			return;
		}
		const vector<int>& matIds = GetMaterialRendererIds(id);
		if (!matIds.empty() && matIds[0] != -1)
			MaterialRenderer::getInstance()->ActivateMaterial(matIds[0]);
		else
			MaterialRenderer::ActivateDefaultMaterial ();
	};

	// Enable the clipping plane up here so it covers every draw path
	// (VBO surface, vertex-array surface, mesh_draw overlays). Without this,
	// only the legacy mesh_draw branch saw the clip plane and the VBO
	// surface stayed uncut.
	if (el.properties.clipping_plane_active)
	{
		GLdouble plane[] = { 0.0, 0.0, -1.0, (GLdouble)el.properties.clipping_plane_z };
		glClipPlane(GL_CLIP_PLANE0, plane);
		glEnable(GL_CLIP_PLANE0);
	}

	// The fast paths (VBO / vertex array / display list / vertex buffer) bind a
	// single material for the whole mesh. A mesh carrying several materials
	// (e.g. a 3DS part whose faces mix a white bezel, a dark screen and a grey
	// body) must switch material per face, which only the immediate-mode
	// mesh_draw path does. Route such meshes through it.
	// The VBO path handles multiple materials itself (one draw call per
	// material run, see DrawMaterialGroups). The other fast paths bind a
	// single material for the whole mesh, so a multi-material mesh must go
	// through the immediate-mode mesh_draw which switches material per face.
	// ... et seulement quand les materiaux du maillage servent : en Neutre, il
	// n'y en a plus qu'un, donc les chemins rapides redeviennent utilisables.
	if (ShadingUsesMeshMaterials (el.properties.shading) &&
	    el.pMesh->GetNMaterials() > 1 &&
	    el.method != CG_RENDERING_DEFAULT &&
	    el.method != CG_RENDERING_VBO)
	{
		mesh_draw(el.pMesh, el.properties, GetMaterialRendererIds(id), false, el.overlays.get());

		if (el.properties.clipping_plane_active)
			glDisable(GL_CLIP_PLANE0);
		return;
	}

	switch (el.method)
	{
	case CG_RENDERING_DEFAULT:
		mesh_draw (el.pMesh, el.properties, GetMaterialRendererIds(id), false, el.overlays.get());
		break;
	case CG_RENDERING_VBO:
		if (el.properties.display_fill)
		{
			// One draw call per material run (handles single- and
			// multi-material meshes); activates each material in turn.
			m_vboManager->DrawMaterialGroups (el.id, GetMaterialRendererIds(id),
			                                  SurfaceStateOf (el.properties));
		}

		// Overlays (wireframe, points, vertex normals, warnings) still go
		// through the legacy mesh_draw path. Un DRAPEAU, plus une copie de
		// `el.properties` : celle-ci dupliquait la structure entiere par maillage
		// et par image.
		mesh_draw(el.pMesh, el.properties, GetMaterialRendererIds(id), /*surfaceAlreadyDrawn*/ true,
		          el.overlays.get());
		break;
	default:
		break;
	}

	if (el.properties.clipping_plane_active)
		glDisable(GL_CLIP_PLANE0);

	CGRE_CHECK_GL ("MeshRenderer::Draw");
}

void MeshRenderer::DrawSurfaceGeometry (int id)
{
	if (id < 0 || id >= (int)m_meshes.size())
		return;

	const rendering_element_s& el = m_meshes[id];
	if (!el.pMesh || el.method != CG_RENDERING_VBO || !el.properties.display_fill)
		return;

	if (el.properties.clipping_plane_active)
	{
		GLdouble plane[] = { 0.0, 0.0, -1.0, (GLdouble)el.properties.clipping_plane_z };
		glClipPlane(GL_CLIP_PLANE0, plane);
		glEnable(GL_CLIP_PLANE0);
	}

	m_vboManager->DrawGeometry (el.id, SurfaceStateOf (el.properties));

	if (el.properties.clipping_plane_active)
		glDisable(GL_CLIP_PLANE0);

	CGRE_CHECK_GL ("MeshRenderer::DrawSurfaceGeometry");
}

int MeshRenderer::GetMeshId (Mesh *pMesh, CG_rendering_method method)
{
	auto it = m_meshToId.find(pMesh);
	if (it != m_meshToId.end())
		return it->second;
	
	return AddMesh(pMesh, method);
}

void MeshRenderer::SetProperties(int id, const rendering_properties_s& prop)
{
	if (id >= 0 && id < (int)m_meshes.size() && m_meshes[id].pMesh)
	{
		m_meshes[id].properties = prop;
	}
}

const vector<int>& MeshRenderer::GetMaterialRendererIds(int elementId)
{
	static const vector<int> empty;
	if (elementId < 0 || elementId >= (int)m_meshes.size())
		return empty;
	rendering_element_s& el = m_meshes[elementId];
	if (!el.pMesh)
		return empty;
	uint64_t currentRevision = el.pMesh->GetRevision();

	if (el.materialCache.revision == currentRevision)
		return el.materialCache.rendererIds;

	// Update cache
	el.materialCache.rendererIds.clear();
	el.materialCache.revision = currentRevision;

	for (unsigned int i = 0; i < el.pMesh->GetNMaterials(); i++)
	{
		Material* mat = el.pMesh->GetMaterial(i);
		if (mat)
			el.materialCache.rendererIds.push_back(MaterialRenderer::getInstance()->AddMaterial(mat));
		else
			el.materialCache.rendererIds.push_back(-1);
	}

	return el.materialCache.rendererIds;
}
