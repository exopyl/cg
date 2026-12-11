// ============================================================================
//  Composantes connexes d'un Mesh et decoupage par composante
// ============================================================================
//
// Declarations et contrat : mesh.h (ComputeConnectedComponents, ExtractFaces,
// SplitConnectedComponents). Unite compilee en natif ET en WebAssembly (liste
// EMSCRIPTEN de src/cgmesh/CMakeLists.txt).
//
// Union-find sur les FACES. La racine d'un ensemble est toujours sa plus petite
// face : la numerotation finale (ordre de premiere face) ne depend ainsi ni de
// l'ordre des unions ni du tri des aretes.
// ============================================================================

#include "mesh.h"

#include <algorithm>
#include <numeric>
#include <string>
#include <utility>

namespace {

constexpr unsigned int kNone = Mesh::kNoComponent;

unsigned int findRoot (std::vector<unsigned int> &parent, unsigned int i)
{
	while (parent[i] != i)
	{
		parent[i] = parent[parent[i]];   // compression par moitie
		i = parent[i];
	}
	return i;
}

void unite (std::vector<unsigned int> &parent, unsigned int a, unsigned int b)
{
	a = findRoot (parent, a);
	b = findRoot (parent, b);
	if (a == b)
		return;
	if (a < b)
		parent[b] = a;
	else
		parent[a] = b;
}

}  // namespace

unsigned int Mesh::ComputeConnectedComponents (std::vector<unsigned int> &faceComponent,
                                               Connectivity connectivity) const
{
	const unsigned int nf = GetNFaces ();
	faceComponent.assign (nf, kNone);

	std::vector<unsigned int> parent (nf);
	std::iota (parent.begin (), parent.end (), 0u);
	auto live = [&] (unsigned int fi) { return FaceExists (fi) && FaceArity (fi) > 0; };

	if (connectivity == Connectivity::SharedVertex)
	{
		std::vector<unsigned int> firstFace (m_nVertices, kNone);
		for (unsigned int fi = 0; fi < nf; ++fi)
		{
			if (!live (fi))
				continue;
			const unsigned int b = FaceBegin (fi), n = FaceArity (fi);
			for (unsigned int k = 0; k < n; ++k)
			{
				const unsigned int v = m_faceVertices[b + k];
				if (v >= m_nVertices)
					continue;
				if (firstFace[v] == kNone)
					firstFace[v] = fi;
				else
					unite (parent, firstFace[v], fi);
			}
		}
	}
	else
	{
		// (arete non orientee, face), triees : les faces d'une meme arete sont
		// contigues.
		std::vector<std::pair<uint64_t, unsigned int>> edges;
		edges.reserve (m_faceVertices.size ());
		for (unsigned int fi = 0; fi < nf; ++fi)
		{
			if (!live (fi))
				continue;
			const unsigned int b = FaceBegin (fi), n = FaceArity (fi);
			for (unsigned int k = 0; k < n; ++k)
			{
				unsigned int u = m_faceVertices[b + k];
				unsigned int w = m_faceVertices[b + (k + 1) % n];
				if (u == w || u >= m_nVertices || w >= m_nVertices)
					continue;
				if (u > w)
					std::swap (u, w);
				edges.emplace_back (((uint64_t)u << 32) | w, fi);
			}
		}
		std::sort (edges.begin (), edges.end ());
		for (size_t i = 1; i < edges.size (); ++i)
			if (edges[i].first == edges[i - 1].first)
				unite (parent, edges[i - 1].second, edges[i].second);
	}

	unsigned int count = 0;
	std::vector<unsigned int> label (nf, kNone);
	for (unsigned int fi = 0; fi < nf; ++fi)
	{
		if (!live (fi))
			continue;
		const unsigned int r = findRoot (parent, fi);
		if (label[r] == kNone)
			label[r] = count++;
		faceComponent[fi] = label[r];
	}
	return count;
}

std::unique_ptr<Mesh> Mesh::BuildSubMesh (const std::vector<unsigned int> &faces,
                                          std::vector<unsigned int> &vertexMap,
                                          std::vector<unsigned int> &uvMap,
                                          const std::vector<unsigned int> &lines,
                                          const std::vector<unsigned int> &points) const
{
	auto out = std::make_unique<Mesh> ();
	out->m_name = m_name;

	const bool texIdx  = !m_faceTexIndices.empty ();
	const bool texUV   = !m_faceTexCoords.empty ();
	const bool texFlag = !m_faceHasTex.empty ();
	const bool faceNrm = m_faceNormals.size () == 3 * (size_t)GetNFaces ();

	std::vector<unsigned int> usedVertices, usedUV;
	std::vector<unsigned int> materialMap (m_materials.size (), kNone);

	auto mapVertex = [&] (unsigned int v) {
		if (v >= m_nVertices)
			return kNone;   // deja invalide dans la source : le reste
		if (vertexMap[v] == kNone)
		{
			vertexMap[v] = (unsigned int)usedVertices.size ();
			usedVertices.push_back (v);
		}
		return vertexMap[v];
	};

	// ---- faces : forme MIXTE, recompactee a la fin ----
	for (unsigned int fi : faces)
	{
		if (!FaceExists (fi))
			continue;
		const unsigned int b = FaceBegin (fi), n = FaceArity (fi);
		out->m_faceOffsets.push_back ((unsigned int)out->m_faceVertices.size ());
		out->m_faceCorners.push_back (n);
		for (unsigned int k = 0; k < n; ++k)
		{
			out->m_faceVertices.push_back (mapVertex (m_faceVertices[b + k]));
			if (texIdx)
			{
				const unsigned int t = m_faceTexIndices[b + k];
				unsigned int nt = kNone;
				if (t < m_nTexCoords)
				{
					if (uvMap[t] == kNone)
					{
						uvMap[t] = (unsigned int)usedUV.size ();
						usedUV.push_back (t);
					}
					nt = uvMap[t];
				}
				out->m_faceTexIndices.push_back (nt);
			}
			if (texUV)
			{
				out->m_faceTexCoords.push_back (m_faceTexCoords[2 * ((size_t)b + k)]);
				out->m_faceTexCoords.push_back (m_faceTexCoords[2 * ((size_t)b + k) + 1]);
			}
		}

		unsigned int mat = m_faceMaterial[fi];
		if (mat != (unsigned int)MATERIAL_NONE)
		{
			if (mat < m_materials.size ())
			{
				if (materialMap[mat] == kNone)
				{
					materialMap[mat] = (unsigned int)out->m_materials.size ();
					out->m_materials.push_back (m_materials[mat]);   // MaterialPtr : clone
				}
				mat = materialMap[mat];
			}
			else
			{
				mat = (unsigned int)MATERIAL_NONE;
			}
		}
		out->m_faceMaterial.push_back (mat);
		if (texFlag)
			out->m_faceHasTex.push_back (m_faceHasTex[fi]);
		if (faceNrm)
			out->m_faceNormals.insert (out->m_faceNormals.end (),
			                           m_faceNormals.begin () + 3 * (size_t)fi,
			                           m_faceNormals.begin () + 3 * (size_t)fi + 3);
	}
	out->m_faceArity = 0;
	out->CompactFaceArity ();

	// ---- lignes et points dont tous les sommets sont repris ----
	for (unsigned int li : lines)
	{
		const unsigned int a = m_lines[2 * (size_t)li], b = m_lines[2 * (size_t)li + 1];
		if (a < m_nVertices && b < m_nVertices && vertexMap[a] != kNone && vertexMap[b] != kNone)
		{
			out->m_lines.push_back (vertexMap[a]);
			out->m_lines.push_back (vertexMap[b]);
		}
	}
	for (unsigned int pi : points)
	{
		const unsigned int v = m_points[pi];
		if (v < m_nVertices && vertexMap[v] != kNone)
			out->m_points.push_back (vertexMap[v]);
	}

	// ---- attributs par sommet, repris s'ils couvrent tous les sommets ----
	const size_t nv = usedVertices.size ();
	auto gather = [&] (const std::vector<float> &src, size_t stride, std::vector<float> &dst) {
		if (src.size () != stride * (size_t)m_nVertices)
			return false;
		dst.resize (stride * nv);
		for (size_t i = 0; i < nv; ++i)
			std::copy_n (src.begin () + stride * usedVertices[i], stride, dst.begin () + stride * i);
		return true;
	};
	out->m_nVertices = (unsigned int)nv;
	gather (m_pVertices, 3, out->m_pVertices);
	gather (m_vertexNormals, 3, out->m_vertexNormals);
	gather (m_vertexColors, 3, out->m_vertexColors);
	gather (m_texCoords1, 2, out->m_texCoords1);

	out->m_nTexCoords = (unsigned int)usedUV.size ();
	out->m_texCoords.resize (2 * usedUV.size ());
	for (size_t i = 0; i < usedUV.size (); ++i)
	{
		out->m_texCoords[2 * i]     = m_texCoords[2 * (size_t)usedUV[i]];
		out->m_texCoords[2 * i + 1] = m_texCoords[2 * (size_t)usedUV[i] + 1];
	}

	out->IncrementRevision ();

	// Derivations estampillees (tangentes, occlusion) : reprises seulement si
	// elles sont a jour dans la source, via leurs setters qui posent l'estampille.
	std::vector<float> tmp;
	if (AreTangentsValid () && gather (m_vertexTangents, 4, tmp))
		out->SetVertexTangents (std::move (tmp));
	tmp.clear ();
	if (IsVertexAmbientOcclusionValid () && gather (m_vertexAO, 1, tmp))
		out->SetVertexAmbientOcclusion (std::move (tmp));

	// Tableaux de travail rendus vierges (cout proportionnel a la piece).
	for (unsigned int v : usedVertices)
		vertexMap[v] = kNone;
	for (unsigned int t : usedUV)
		uvMap[t] = kNone;
	return out;
}

std::unique_ptr<Mesh> Mesh::ExtractFaces (const std::vector<unsigned int> &faces) const
{
	std::vector<unsigned int> vertexMap (m_nVertices, kNone), uvMap (m_nTexCoords, kNone);
	std::vector<unsigned int> lines (m_lines.size () / 2), points (m_points.size ());
	std::iota (lines.begin (), lines.end (), 0u);
	std::iota (points.begin (), points.end (), 0u);
	std::vector<unsigned int> valid;
	valid.reserve (faces.size ());
	for (unsigned int fi : faces)
		if (FaceExists (fi))
			valid.push_back (fi);
	return BuildSubMesh (valid, vertexMap, uvMap, lines, points);
}

std::vector<std::unique_ptr<Mesh>> Mesh::SplitConnectedComponents (Connectivity connectivity) const
{
	std::vector<std::unique_ptr<Mesh>> parts;
	std::vector<unsigned int> faceComponent;
	const unsigned int count = ComputeConnectedComponents (faceComponent, connectivity);
	if (count == 0)
		return parts;

	std::vector<std::vector<unsigned int>> facesOf (count);
	for (unsigned int fi = 0; fi < faceComponent.size (); ++fi)
		if (faceComponent[fi] != kNone)
			facesOf[faceComponent[fi]].push_back (fi);

	// Lignes et points rattaches a la composante de la PREMIERE face qui utilise
	// leur premier sommet : chacun n'est examine que par une piece.
	std::vector<unsigned int> vertexComponent (m_nVertices, kNone);
	for (unsigned int c = 0; c < count; ++c)
		for (unsigned int fi : facesOf[c])
		{
			const unsigned int b = FaceBegin (fi), n = FaceArity (fi);
			for (unsigned int k = 0; k < n; ++k)
			{
				const unsigned int v = m_faceVertices[b + k];
				if (v < m_nVertices && vertexComponent[v] == kNone)
					vertexComponent[v] = c;
			}
		}
	std::vector<std::vector<unsigned int>> linesOf (count), pointsOf (count);
	for (unsigned int li = 0; li < m_lines.size () / 2; ++li)
	{
		const unsigned int a = m_lines[2 * (size_t)li];
		if (a < m_nVertices && vertexComponent[a] != kNone)
			linesOf[vertexComponent[a]].push_back (li);
	}
	for (unsigned int pi = 0; pi < m_points.size (); ++pi)
	{
		const unsigned int v = m_points[pi];
		if (v < m_nVertices && vertexComponent[v] != kNone)
			pointsOf[vertexComponent[v]].push_back (pi);
	}

	std::vector<unsigned int> vertexMap (m_nVertices, kNone), uvMap (m_nTexCoords, kNone);
	parts.reserve (count);
	for (unsigned int c = 0; c < count; ++c)
	{
		auto part = BuildSubMesh (facesOf[c], vertexMap, uvMap, linesOf[c], pointsOf[c]);
		part->SetName (m_name + "_" + std::to_string (c));
		parts.push_back (std::move (part));
	}
	return parts;
}
