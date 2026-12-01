#include "overlay_geometry.h"

#include "../cgmesh/mesh.h"

namespace cgre
{
namespace overlay
{

size_t WireframeIndexBound (const Mesh &mesh)
{
	unsigned int arity = 0;
	if (mesh.UniformFaceCorners (arity))
		return 2 * (size_t)mesh.GetNFaces () * arity;
	size_t n = 0;
	for (unsigned int i = 0; i < mesh.GetNFaces (); i++)
		n += 2 * (size_t)mesh.FaceAt (i)->GetNVertices ();
	return n;
}

size_t FillWireframeIndices (const Mesh &mesh, unsigned int *out)
{
	const unsigned int nV = mesh.GetNVertices ();
	size_t w = 0;
	auto emit = [&] (unsigned int a, unsigned int b)
	{
		if (a < nV && b < nV)
		{
			out[w++] = a;
			out[w++] = b;
		}
	};

	unsigned int arity = 0;
	if (const unsigned int *corners = mesh.UniformFaceCorners (arity))
	{
		const size_t nF = mesh.GetNFaces ();
		if (arity == 3)   // cas courant, deroule
		{
			for (size_t f = 0; f < nF; f++)
			{
				const unsigned int *c = corners + 3 * f;
				emit (c[0], c[1]);
				emit (c[1], c[2]);
				emit (c[2], c[0]);
			}
		}
		else
		{
			for (size_t f = 0; f < nF; f++)
			{
				const unsigned int *c = corners + arity * f;
				for (unsigned int j = 0; j < arity; j++)
					emit (c[j], c[(j + 1) % arity]);
			}
		}
		return w;
	}

	// Forme mixte (ou faces retirees) : par FaceAt, exactement comme l'ancienne
	// boucle. GetVertex rend -1 pour un coin absent, que l'unsigned rend
	// enorme : l'arete est alors ecartee.
	for (unsigned int i = 0; i < mesh.GetNFaces (); i++)
	{
		auto face = mesh.FaceAt (i);
		const unsigned int n = (unsigned int)face->GetNVertices ();
		for (unsigned int j = 0; j < n; j++)
			emit ((unsigned int)face->GetVertex (j), (unsigned int)face->GetVertex ((j + 1) % n));
	}
	return w;
}

bool AllPairsValid (const std::vector<unsigned int> &pairs, unsigned int nVertices)
{
	if (pairs.size () % 2)
		return false;
	for (unsigned int k : pairs)
		if (k >= nVertices)
			return false;
	return true;
}

std::vector<unsigned int> ValidPairs (const std::vector<unsigned int> &pairs,
                                      unsigned int nVertices)
{
	std::vector<unsigned int> out;
	out.reserve (pairs.size () & ~(size_t)1);
	for (size_t k = 0; k + 1 < pairs.size (); k += 2)
		if (pairs[k] < nVertices && pairs[k + 1] < nVertices)
		{
			out.push_back (pairs[k]);
			out.push_back (pairs[k + 1]);
		}
	return out;
}

std::vector<unsigned int> ValidIndices (const std::vector<unsigned int> &indices,
                                        unsigned int nVertices)
{
	std::vector<unsigned int> out;
	out.reserve (indices.size ());
	for (unsigned int k : indices)
		if (k < nVertices)
			out.push_back (k);
	return out;
}

std::vector<float> VertexNormalSegments (const Mesh &mesh, float scale)
{
	const std::vector<float> &v = mesh.GetVertices ();
	const std::vector<float> &n = mesh.GetVertexNormals ();
	const size_t nV = mesh.GetNVertices ();
	std::vector<float> out;
	if (n.size () < 3 * nV || v.size () < 3 * nV)
		return out;
	out.resize (6 * nV);
	for (size_t i = 0; i < nV; i++)
	{
		float *o = &out[6 * i];
		o[0] = v[3*i];
		o[1] = v[3*i+1];
		o[2] = v[3*i+2];
		// Meme expression que l'ancien glVertex3f : meme arrondi.
		o[3] = v[3*i]   + scale * n[3*i];
		o[4] = v[3*i+1] + scale * n[3*i+1];
		o[5] = v[3*i+2] + scale * n[3*i+2];
	}
	return out;
}

}
}
