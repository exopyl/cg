#include "overlay_buffers.h"

#include <cstring>
#include <vector>

#include "../cgmesh/mesh.h"
#include "../cgmesh/mesh_data_manager.h"
#include "diagnostics.h"
#include "overlay_geometry.h"

namespace cgre
{

void OverlayBuffers::Free (Buffer &b)
{
	if (b.id != 0)
		glDeleteBuffers (1, &b.id);
	b = Buffer ();
}

void OverlayBuffers::Release ()
{
	for (Buffer *b : { &m_positions, &m_colors, &m_wireframe, &m_lines, &m_points,
	                   &m_nonManifold, &m_borders, &m_normals })
		Free (*b);
}

void OverlayBuffers::Retain (const Request &r)
{
	const bool indexed = r.points || r.wireframe || r.elementLines || r.elementPoints || r.warning;
	if (!indexed)                      Free (m_positions);
	if (!(r.points && r.pointColors))  Free (m_colors);
	if (!r.wireframe)                  Free (m_wireframe);
	if (!r.elementLines)               Free (m_lines);
	if (!r.elementPoints)              Free (m_points);
	if (!r.warning)                  { Free (m_nonManifold); Free (m_borders); }
	if (!r.vertexNormals)              Free (m_normals);
}

size_t OverlayBuffers::AllocatedBytes () const
{
	size_t n = 0;
	for (const Buffer *b : { &m_positions, &m_colors, &m_wireframe, &m_lines, &m_points,
	                         &m_nonManifold, &m_borders, &m_normals })
		n += b->bytes;
	return n;
}

// Le tampon est alloue a sa taille MAXIMALE puis rempli EN PLACE par
// glMapBuffer : aucune copie intermediaire en memoire centrale, ce qui compte
// pour les ~670 Mo d'indices du fil de fer d'un maillage de 28 M triangles.
// Un glBufferData refuse faute de VRAM fait echouer le glMapBuffer : la
// surcouche n'est alors pas dessinee, et l'echec est retenu pour la revision
// (pas de nouvelle tentative a chaque image).
template <class Fill>
bool OverlayBuffers::Ensure (Buffer &b, GLenum target, uint64_t revision, size_t maxBytes, Fill fill)
{
	if (b.revision == revision)
		return !b.failed;

	Free (b);
	b.revision = revision;
	if (maxBytes == 0)
		return true;   // rien a dessiner : count reste 0

	glGenBuffers (1, &b.id);
	glBindBuffer (target, b.id);
	glBufferData (target, (GLsizeiptr)maxBytes, nullptr, GL_STATIC_DRAW);
	void *p = glMapBuffer (target, GL_WRITE_ONLY);
	bool ok = p != nullptr;
	if (ok)
	{
		b.count = (GLsizei)fill (p);
		ok = glUnmapBuffer (target) == GL_TRUE;
	}
	glBindBuffer (target, 0);
	if (!ok)
	{
		Logf ("cgre: surcouche non dessinee, tampon de %.1f Mo refuse par le pilote\n",
		      maxBytes / 1048576.0);
		Free (b);
		b.revision = revision;
		b.failed = true;
		return false;
	}
	b.bytes = maxBytes;
	return true;
}

bool OverlayBuffers::EnsurePositions (const Mesh &mesh)
{
	const std::vector<float> &v = mesh.GetVertices ();
	const size_t nV = mesh.GetNVertices ();
	if (v.size () < 3 * nV)
		return false;
	return Ensure (m_positions, GL_ARRAY_BUFFER, mesh.GetRevision (), 3 * nV * sizeof (float),
	               [&] (void *p) { memcpy (p, v.data (), 3 * nV * sizeof (float)); return nV; });
}

bool OverlayBuffers::DrawIndexed (const Mesh &mesh, Buffer &ibo, GLenum mode)
{
	if (ibo.count == 0)
		return true;
	if (!EnsurePositions (mesh) || m_positions.id == 0)
		return false;

	glBindBuffer (GL_ARRAY_BUFFER, m_positions.id);
	glEnableClientState (GL_VERTEX_ARRAY);
	glVertexPointer (3, GL_FLOAT, 0, nullptr);
	glBindBuffer (GL_ELEMENT_ARRAY_BUFFER, ibo.id);
	glDrawElements (mode, ibo.count, GL_UNSIGNED_INT, nullptr);
	glBindBuffer (GL_ELEMENT_ARRAY_BUFFER, 0);
	glBindBuffer (GL_ARRAY_BUFFER, 0);
	glDisableClientState (GL_VERTEX_ARRAY);
	return true;
}

// Indices copies d'un vecteur. Les paires invalides sont ecartees ; le cas
// courant (toutes valides) copie le vecteur tel quel, sans intermediaire.
template <class Ensure_>
static bool EnsureFromIndices (Ensure_ ensure, const std::vector<unsigned int> &idx,
                               unsigned int nV, bool pairs)
{
	const bool clean = pairs ? overlay::AllPairsValid (idx, nV)
	                         : overlay::ValidIndices (idx, nV).size () == idx.size ();
	std::vector<unsigned int> filtered;
	if (!clean)
		filtered = pairs ? overlay::ValidPairs (idx, nV) : overlay::ValidIndices (idx, nV);
	const std::vector<unsigned int> &src = clean ? idx : filtered;
	return ensure (src.size () * sizeof (unsigned int), [&] (void *p)
	{
		if (!src.empty ())
			memcpy (p, src.data (), src.size () * sizeof (unsigned int));
		return src.size ();
	});
}

bool OverlayBuffers::DrawWireframe (const Mesh &mesh)
{
	const bool ok = Ensure (m_wireframe, GL_ELEMENT_ARRAY_BUFFER, mesh.GetRevision (),
	                        overlay::WireframeIndexBound (mesh) * sizeof (unsigned int),
	                        [&] (void *p) { return overlay::FillWireframeIndices (mesh, (unsigned int *)p); });
	return ok && DrawIndexed (mesh, m_wireframe, GL_LINES);
}

bool OverlayBuffers::DrawElementLines (const Mesh &mesh)
{
	const bool ok = EnsureFromIndices ([&] (size_t bytes, auto fill)
		{ return Ensure (m_lines, GL_ELEMENT_ARRAY_BUFFER, mesh.GetRevision (), bytes, fill); },
		mesh.GetLines (), mesh.GetNVertices (), true);
	return ok && DrawIndexed (mesh, m_lines, GL_LINES);
}

bool OverlayBuffers::DrawElementPoints (const Mesh &mesh)
{
	const bool ok = EnsureFromIndices ([&] (size_t bytes, auto fill)
		{ return Ensure (m_points, GL_ELEMENT_ARRAY_BUFFER, mesh.GetRevision (), bytes, fill); },
		mesh.GetPoints (), mesh.GetNVertices (), false);
	return ok && DrawIndexed (mesh, m_points, GL_POINTS);
}

// Les avertissements sont lus dans le cache de MeshDataManager, lui aussi
// indexe par revision : la meme revision designe donc les memes aretes.
bool OverlayBuffers::DrawNonManifoldEdges (const Mesh &mesh)
{
	Mesh *m = const_cast<Mesh *> (&mesh);   // l'API du cache prend un Mesh*
	if (m_nonManifold.revision != mesh.GetRevision ())
	{
		const auto &issues = MeshDataManager::GetInstance ().GetTopologicIssues (m);
		EnsureFromIndices ([&] (size_t bytes, auto fill)
			{ return Ensure (m_nonManifold, GL_ELEMENT_ARRAY_BUFFER, mesh.GetRevision (), bytes, fill); },
			issues.nonManifoldEdges, mesh.GetNVertices (), true);
	}
	return !m_nonManifold.failed && DrawIndexed (mesh, m_nonManifold, GL_LINES);
}

bool OverlayBuffers::DrawBorders (const Mesh &mesh)
{
	Mesh *m = const_cast<Mesh *> (&mesh);
	if (m_borders.revision != mesh.GetRevision ())
	{
		const auto &issues = MeshDataManager::GetInstance ().GetTopologicIssues (m);
		EnsureFromIndices ([&] (size_t bytes, auto fill)
			{ return Ensure (m_borders, GL_ELEMENT_ARRAY_BUFFER, mesh.GetRevision (), bytes, fill); },
			issues.borders, mesh.GetNVertices (), true);
	}
	return !m_borders.failed && DrawIndexed (mesh, m_borders, GL_LINES);
}

bool OverlayBuffers::DrawPoints (const Mesh &mesh, bool vertexColors)
{
	const size_t nV = mesh.GetNVertices ();
	if (nV == 0)
		return true;
	if (!EnsurePositions (mesh) || m_positions.id == 0)
		return false;
	if (vertexColors)
	{
		const std::vector<float> &c = mesh.GetVertexColors ();
		if (c.size () < 3 * nV)
			vertexColors = false;
		else if (!Ensure (m_colors, GL_ARRAY_BUFFER, mesh.GetRevision (), 3 * nV * sizeof (float),
		                  [&] (void *p) { memcpy (p, c.data (), 3 * nV * sizeof (float)); return nV; }))
			vertexColors = false;   // repli : la couleur courante (prop.point_color)
	}

	glBindBuffer (GL_ARRAY_BUFFER, m_positions.id);
	glEnableClientState (GL_VERTEX_ARRAY);
	glVertexPointer (3, GL_FLOAT, 0, nullptr);
	if (vertexColors)
	{
		glBindBuffer (GL_ARRAY_BUFFER, m_colors.id);
		glEnableClientState (GL_COLOR_ARRAY);
		glColorPointer (3, GL_FLOAT, 0, nullptr);
	}
	glDrawArrays (GL_POINTS, 0, (GLsizei)nV);
	if (vertexColors)
		glDisableClientState (GL_COLOR_ARRAY);
	glDisableClientState (GL_VERTEX_ARRAY);
	glBindBuffer (GL_ARRAY_BUFFER, 0);
	return true;
}

bool OverlayBuffers::DrawVertexNormals (const Mesh &mesh, float scale)
{
	if (m_normals.revision != mesh.GetRevision ())
	{
		const std::vector<float> seg = overlay::VertexNormalSegments (mesh, scale);
		Ensure (m_normals, GL_ARRAY_BUFFER, mesh.GetRevision (), seg.size () * sizeof (float),
		        [&] (void *p) { memcpy (p, seg.data (), seg.size () * sizeof (float)); return seg.size () / 3; });
	}
	if (m_normals.failed)
		return false;
	if (m_normals.count == 0)
		return true;
	glBindBuffer (GL_ARRAY_BUFFER, m_normals.id);
	glEnableClientState (GL_VERTEX_ARRAY);
	glVertexPointer (3, GL_FLOAT, 0, nullptr);
	glDrawArrays (GL_LINES, 0, m_normals.count);
	glDisableClientState (GL_VERTEX_ARRAY);
	glBindBuffer (GL_ARRAY_BUFFER, 0);
	return true;
}

}
