#pragma once

#include <cstring>
#include <string>

#include "../src/cgmesh/mesh.h"

// True when two meshes have bitwise-identical vertices and identical faces;
// otherwise `why` describes the first difference.
inline bool SameMesh (const Mesh &a, const Mesh &b, std::string &why)
{
	if (a.GetNVertices () != b.GetNVertices () || a.GetNFaces () != b.GetNFaces ())
	{
		why = "comptes " + std::to_string (a.GetNVertices ()) + "/" + std::to_string (a.GetNFaces ()) + " contre " +
		      std::to_string (b.GetNVertices ()) + "/" + std::to_string (b.GetNFaces ());
		return false;
	}
	for (unsigned v = 0; v < a.GetNVertices (); ++v)
	{
		float pa[3], pb[3];
		a.GetVertex (v, pa);
		b.GetVertex (v, pb);
		if (std::memcmp (pa, pb, sizeof pa) != 0)
		{
			why = "sommet " + std::to_string (v);
			return false;
		}
	}
	for (unsigned f = 0; f < a.GetNFaces (); ++f)
	{
		const unsigned n = static_cast<unsigned> (a.GetFaceNVertices (f));
		bool same = n == static_cast<unsigned> (b.GetFaceNVertices (f));
		for (unsigned k = 0; same && k < n; ++k)
			same = a.GetFaceVertex (f, k) == b.GetFaceVertex (f, k);
		if (!same)
		{
			why = "face " + std::to_string (f);
			return false;
		}
	}
	return true;
}
