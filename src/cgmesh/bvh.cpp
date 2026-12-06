#include "bvh.h"
#include "mesh.h"
#include "parallel_ranges.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdlib>
#include <utility>
#ifndef __EMSCRIPTEN__
#include <future>
#include <system_error>
#endif

namespace
{
	// Möller–Trumbore ray/triangle intersection, WITHOUT back-face culling
	// unless cullBackFaces is set. orig/dir define the ray (dir is assumed
	// normalised, so the returned t is the Euclidean distance). Hits at
	// t <= tMin are rejected — this skips the faces incident to the start
	// vertex (distance ~0). Returns true and writes *tOut on a valid hit.
	//
	// The determinant a = e1 . (dir x e2) equals -dir . (e1 x e2): it is
	// positive exactly when the ray meets the triangle's front (winding) side.
	bool intersectRayTriangle (const Vector3f &orig, const Vector3f &dir,
	                           const float *v0f, const float *v1f, const float *v2f,
	                           float tMin, bool cullBackFaces, float *tOut)
	{
		Vector3f v0, v1, v2, e1, e2, h, s, q;
		v0.Set (v0f[0], v0f[1], v0f[2]);
		v1.Set (v1f[0], v1f[1], v1f[2]);
		v2.Set (v2f[0], v2f[1], v2f[2]);

		e1 = v1 - v0;
		e2 = v2 - v0;

		h = (dir).CrossProduct (e2);
		float a = (e1).DotProduct (h);
		if (cullBackFaces ? (a < 1e-12f) : (fabs (a) < 1e-12f))
			return false;                 // parallel to the plane, or culled back face

		float invA = 1.f / a;
		s = orig - v0;
		float u = invA * (s).DotProduct (h);
		if (u < 0.f || u > 1.f)
			return false;

		q = (s).CrossProduct (e1);
		float v = invA * (dir).DotProduct (q);
		if (v < 0.f || u + v > 1.f)
			return false;

		float t = invA * (e2).DotProduct (q);
		if (t <= tMin)
			return false;                 // behind origin / self-intersection

		*tOut = t;
		return true;
	}
}

// Nombre de noeuds attendu pour `count` triangles, pour les reserve () de la
// construction. Une feuille garde de 2 a 4 triangles (un noeud de plus de
// LEAF triangles se coupe en deux moities d'au moins 2), soit 0,6 noeud par
// triangle mesure sur un STL de 28 M triangles. L'estimation (5/8) le couvre
// sans le depasser de beaucoup ; un arbre plus gros fait simplement grandir le
// vector.
//
// L'ancienne reserve -- 2 noeuds par triangle, a la racine ET pour chaque
// sous-arbre parallele -- engageait 9 Go de plus que necessaire pendant la
// construction pour 28 M triangles (pic de PagefileUsage 3,15 -> 12,15 Go),
// charge memoire comptee par Windows meme sans toucher les pages.
static size_t NodeEstimate (size_t count)
{
	return count / 8 * 5 + 16;
}

void BVH::build (const Mesh &mesh)
{
	// Le compte se lit sur la TRIANGULATION, jamais sur mesh.GetNFaces () : sur
	// un maillage polygonal, GetTriangles () developpe un quad en DEUX
	// triangles, un n-gone en N-2, et tous doivent etre indexes.
	build (mesh.GetVertices ().data (), (unsigned int)mesh.GetNVertices (), mesh.GetTriangles ());
}

void BVH::build (const float *verts, unsigned int nv, std::vector<unsigned int> tri)
{
	m_verts = verts;
	m_nv    = nv;
	m_tri   = std::move (tri);

	// Out-of-range triangles are compacted away: the box computation below
	// reads their vertices unchecked.
	size_t kept = 0;
	for (size_t f = 0; f + 2 < m_tri.size (); f += 3)
		if (m_tri[f] < nv && m_tri[f+1] < nv && m_tri[f+2] < nv)
		{
			m_tri[kept] = m_tri[f]; m_tri[kept+1] = m_tri[f+1]; m_tri[kept+2] = m_tri[f+2];
			kept += 3;
		}
	m_tri.resize (kept);

	const unsigned int nf = (unsigned int)(m_tri.size () / 3u);

	// Tableau NON initialise (new Prim[], pas vector::resize, qui mettrait 1 Go
	// a zero pour 28 M triangles), rempli en parallele.
	m_prims.reset (nf ? new Prim[nf] : nullptr);
	cgmesh_internal::ParallelRanges (nf, 1u << 16, [this] (unsigned int b, unsigned int e)
	{
		for (unsigned int f = b; f < e; ++f)
		{
			Prim &p = m_prims[f];
			p.id = f;
			const unsigned int a = m_tri[3*f], bb = m_tri[3*f+1], c = m_tri[3*f+2];
			for (int d = 0; d < 3; ++d)
			{
				const float va = m_verts[3*a+d], vb = m_verts[3*bb+d], vc = m_verts[3*c+d];
				const float mn = std::min (va, std::min (vb, vc));
				const float mx = std::max (va, std::max (vb, vc));
				p.tmin[d] = mn; p.tmax[d] = mx; p.cmid[d] = 0.5f * (mn + mx);
			}
		}
	});
	m_nodes.clear ();
	m_nodes.reserve (NodeEstimate (nf));
	if (nf > 0) buildRange (0u, nf, m_nodes, 0u);

	m_order.resize (nf);
	cgmesh_internal::ParallelRanges (nf, 1u << 18, [this] (unsigned int b, unsigned int e)
	{
		for (unsigned int i = b; i < e; ++i)
			m_order[i] = m_prims[i].id;
	});
	m_prims.reset ();
}

// Les donnees de chaque triangle (boite, centre, identifiant) sont CONTIGUES et
// c'est elles que nth_element deplace. L'ancienne version permutait un tableau
// d'identifiants et allait lire boites et centres par indirection, au hasard de
// la memoire, a chaque comparaison et a chaque calcul de boite : 1,5 s sur 7 M
// triangles. Les comparaisons etant les memes sur la meme suite d'elements,
// nth_element produit la meme permutation, donc le MEME arbre.
//
// PARALLELE sur les premiers niveaux : les deux moities d'un noeud sont des
// plages disjointes de m_prims, construites independamment. Le sous-arbre droit
// part dans un fil, dans son PROPRE tableau de noeuds, puis est recolle derriere
// le gauche avec ses indices decales -- c'est exactement la disposition
// prefixe (noeud, gauche, droite) de la construction sequentielle : l'arbre
// produit est identique noeud pour noeud. Sous Emscripten (pas de fils sans
// -pthread), ou si un fil ne peut etre cree, la voie sequentielle s'applique.
int BVH::buildRange (unsigned int begin, unsigned int end, std::vector<Node> &nodes, unsigned int depth)
{
	const int idx = (int)nodes.size ();
	nodes.push_back (Node{});

	// Boite des triangles et des centres. Sur une grande plage (les premiers
	// niveaux, sequentiels par nature), reduction PARALLELE par sous-plages :
	// min et max ne dependent pas de l'ordre, le resultat est identique.
	struct Box { float bmin[3], bmax[3], cmin[3], cmax[3]; };
	auto boxOf = [this] (unsigned int b, unsigned int e)
	{
		Box x = { { 1e30f, 1e30f, 1e30f }, { -1e30f, -1e30f, -1e30f },
		          { 1e30f, 1e30f, 1e30f }, { -1e30f, -1e30f, -1e30f } };
		for (unsigned int i = b; i < e; ++i)
		{
			const Prim &p = m_prims[i];
			for (int d = 0; d < 3; ++d)
			{
				x.bmin[d] = std::min (x.bmin[d], p.tmin[d]);
				x.bmax[d] = std::max (x.bmax[d], p.tmax[d]);
				x.cmin[d] = std::min (x.cmin[d], p.cmid[d]);
				x.cmax[d] = std::max (x.cmax[d], p.cmid[d]);
			}
		}
		return x;
	};
	Box box;
	if (end - begin < (cgmesh_internal::Tuning ().forcedThreads ? 2u : PARALLEL_BOX_MIN))
		box = boxOf (begin, end);
	else
	{
		constexpr unsigned int kParts = 16;
		Box parts[kParts];
		cgmesh_internal::ParallelRanges (kParts, 1u, [&] (unsigned int pb, unsigned int pe)
		{
			for (unsigned int k = pb; k < pe; ++k)
				parts[k] = boxOf (begin + (unsigned int)((unsigned long long)(end - begin) * k / kParts),
				                  begin + (unsigned int)((unsigned long long)(end - begin) * (k + 1) / kParts));
		});
		box = parts[0];
		for (unsigned int k = 1; k < kParts; ++k)
			for (int d = 0; d < 3; ++d)
			{
				box.bmin[d] = std::min (box.bmin[d], parts[k].bmin[d]);
				box.bmax[d] = std::max (box.bmax[d], parts[k].bmax[d]);
				box.cmin[d] = std::min (box.cmin[d], parts[k].cmin[d]);
				box.cmax[d] = std::max (box.cmax[d], parts[k].cmax[d]);
			}
	}
	const float *bmin = box.bmin, *bmax = box.bmax, *cmin = box.cmin, *cmax = box.cmax;
	for (int d = 0; d < 3; ++d) { nodes[idx].bmin[d] = bmin[d]; nodes[idx].bmax[d] = bmax[d]; }

	const unsigned int count = end - begin;
	int axis = 0; float ext = cmax[0] - cmin[0];
	if (cmax[1] - cmin[1] > ext) { axis = 1; ext = cmax[1] - cmin[1]; }
	if (cmax[2] - cmin[2] > ext) { axis = 2; ext = cmax[2] - cmin[2]; }

	if (count <= LEAF || ext <= 0.f)          // small or degenerate -> leaf
	{
		nodes[idx].left = nodes[idx].right = -1;
		nodes[idx].start = (int)begin; nodes[idx].count = (int)count;
		return idx;
	}

	const unsigned int mid = begin + count / 2u;
	std::nth_element (m_prims.get () + begin, m_prims.get () + mid, m_prims.get () + end,
	    [axis](const Prim &A, const Prim &B) { return A.cmid[axis] < B.cmid[axis]; });

#ifndef __EMSCRIPTEN__
	if (depth < PARALLEL_DEPTH && count >= (cgmesh_internal::Tuning ().forcedThreads ? 2u : PARALLEL_MIN))
	{
		std::vector<Node> rightNodes;
		rightNodes.reserve (NodeEstimate (end - mid));
		std::future<void> right;
		try
		{
			right = std::async (std::launch::async,
			    [this, mid, end, depth, &rightNodes] { buildRange (mid, end, rightNodes, depth + 1u); });
		}
		catch (const std::system_error &) {}   // pas de fil disponible : sequentiel

		if (right.valid ())
		{
			const int l = buildRange (begin, mid, nodes, depth + 1u);
			right.get ();   // relance une eventuelle exception du fil

			const int off = (int)nodes.size ();
			// Croissance GEOMETRIQUE : reserver au compte exact ici ferait
			// reallouer au prochain ajout, a chaque niveau de fusion.
			const size_t needed = nodes.size () + rightNodes.size ();
			if (nodes.capacity () < needed)
				nodes.reserve ((std::max) (needed, 2 * nodes.capacity ()));
			for (Node n : rightNodes)
			{
				if (n.left >= 0) { n.left += off; n.right += off; }
				nodes.push_back (n);
			}
			nodes[idx].left = l; nodes[idx].right = off;
			nodes[idx].start = nodes[idx].count = 0;
			return idx;
		}
	}
#else
	(void)depth;
#endif

	const int l = buildRange (begin, mid, nodes, depth + 1u);
	const int r = buildRange (mid, end, nodes, depth + 1u);
	nodes[idx].left = l; nodes[idx].right = r;
	nodes[idx].start = nodes[idx].count = 0;
	return idx;
}

float BVH::nearest (const Vector3f &orig, const Vector3f &dir, float tMin) const
{
	if (m_nodes.empty ()) return -1.f;
	float best = -1.f;
	// Explicit DFS stack. Fixed capacity: a median-split BVH has depth
	// ~log2(nf), so 64 covers ~1.8e19 triangles. std::array keeps it
	// stack-allocated (zero per-query heap allocation — nearest() is on the hot
	// path), unlike std::vector.
	std::array<int, 64> stack;
	int sp = 0;
	stack[sp++] = 0;
	while (sp > 0)
	{
		const Node &nd = m_nodes[stack[--sp]];
		if (!slabHit (nd, orig, dir, tMin, (best >= 0.f) ? best : 1e30f))
			continue;
		if (nd.left < 0)
		{
			const int e = nd.start + nd.count;
			for (int i = nd.start; i < e; ++i)
			{
				const unsigned int f = m_order[i];
				const unsigned int a = m_tri[3*f], b = m_tri[3*f+1], c = m_tri[3*f+2];
				if (a >= m_nv || b >= m_nv || c >= m_nv) continue;
				float t;
				if (intersectRayTriangle (orig, dir,
				        &m_verts[3*a], &m_verts[3*b], &m_verts[3*c], tMin, false, &t))
					if (best < 0.f || t < best) best = t;
			}
		}
		else
		{
			// The capacity is a safety net (see above). assert() surfaces any
			// breach in debug instead of silently dropping nodes (which would
			// under-report the thickness).
			assert (sp + 2 <= (int)stack.size () && "BVH traversal stack overflow");
			if (sp + 2 <= (int)stack.size ())
			{
				stack[sp++] = nd.left;
				stack[sp++] = nd.right;
			}
		}
	}
	return best;
}

bool BVH::occluded (const Vector3f &orig, const Vector3f &dir, float tMin, float tMax,
                    bool cullBackFaces) const
{
	if (m_nodes.empty () || !(tMax > tMin)) return false;
	std::array<int, 64> stack;   // same depth bound as nearest
	int sp = 0;
	stack[sp++] = 0;
	while (sp > 0)
	{
		const Node &nd = m_nodes[stack[--sp]];
		if (!slabHit (nd, orig, dir, tMin, tMax))
			continue;
		if (nd.left < 0)
		{
			const int e = nd.start + nd.count;
			for (int i = nd.start; i < e; ++i)
			{
				const unsigned int f = m_order[i];
				const unsigned int a = m_tri[3*f], b = m_tri[3*f+1], c = m_tri[3*f+2];
				if (a >= m_nv || b >= m_nv || c >= m_nv) continue;
				float t;
				if (intersectRayTriangle (orig, dir,
				        &m_verts[3*a], &m_verts[3*b], &m_verts[3*c], tMin, cullBackFaces, &t)
				    && t <= tMax)
					return true;
			}
		}
		else
		{
			assert (sp + 2 <= (int)stack.size () && "BVH traversal stack overflow");
			if (sp + 2 <= (int)stack.size ())
			{
				stack[sp++] = nd.left;
				stack[sp++] = nd.right;
			}
		}
	}
	return false;
}

namespace
{
	// Squared distance from point p to an AABB (0 if inside). Lower bound on the
	// distance to anything in the node -> used to prune the closest-point descent.
	float aabbDist2 (const float bmin[3], const float bmax[3], const Vector3f &p)
	{
		float d2 = 0.f;
		for (int d = 0; d < 3; ++d)
		{
			const float v = p[d];
			if (v < bmin[d]) { const float e = bmin[d] - v; d2 += e * e; }
			else if (v > bmax[d]) { const float e = v - bmax[d]; d2 += e * e; }
		}
		return d2;
	}
}

float BVH::closest_distance2 (const Vector3f &p, Vector3f *closest_out) const
{
	if (m_nodes.empty ()) return -1.f;

	float best2 = 1e30f;
	Vector3f bestPt (0.f, 0.f, 0.f);

	std::array<int, 64> stack;
	int sp = 0;
	stack[sp++] = 0;
	while (sp > 0)
	{
		const Node &nd = m_nodes[stack[--sp]];
		if (aabbDist2 (nd.bmin, nd.bmax, p) >= best2)
			continue;                               // whole node is farther than best

		if (nd.left < 0)
		{
			const int e = nd.start + nd.count;
			for (int i = nd.start; i < e; ++i)
			{
				const unsigned int f = m_order[i];
				const unsigned int a = m_tri[3*f], b = m_tri[3*f+1], c = m_tri[3*f+2];
				if (a >= m_nv || b >= m_nv || c >= m_nv) continue;
				Vector3f cl;
				const float d2 = point_triangle_distance2 (p, &m_verts[3*a], &m_verts[3*b], &m_verts[3*c], cl);
				if (d2 < best2) { best2 = d2; bestPt[0]=cl[0]; bestPt[1]=cl[1]; bestPt[2]=cl[2]; }
			}
		}
		else
		{
			// Visit the nearer child first (push it last) so best2 shrinks early
			// and prunes the farther subtree harder.
			const Node &L = m_nodes[nd.left];
			const Node &R = m_nodes[nd.right];
			const float dl = aabbDist2 (L.bmin, L.bmax, p);
			const float dr = aabbDist2 (R.bmin, R.bmax, p);
			assert (sp + 2 <= (int)stack.size () && "BVH closest-point stack overflow");
			if (sp + 2 <= (int)stack.size ())
			{
				if (dl < dr) { stack[sp++] = nd.right; stack[sp++] = nd.left; }
				else         { stack[sp++] = nd.left;  stack[sp++] = nd.right; }
			}
		}
	}

	if (best2 >= 1e30f) return -1.f;
	if (closest_out) *closest_out = bestPt;
	return best2;
}

// Robust ray/AABB slab test on [t0, t1]; handles dir component == 0 (ray
// parallel to an axis) without producing a 0*inf NaN.
bool BVH::slabHit (const Node &nd, const Vector3f &o, const Vector3f &dir, float t0, float t1)
{
	for (int d = 0; d < 3; ++d)
	{
		if (dir[d] != 0.f)
		{
			const float inv = 1.f / dir[d];
			float tn = (nd.bmin[d] - o[d]) * inv;
			float tf = (nd.bmax[d] - o[d]) * inv;
			if (tn > tf) std::swap (tn, tf);
			if (tn > t0) t0 = tn;
			if (tf < t1) t1 = tf;
			if (t0 > t1) return false;
		}
		else if (o[d] < nd.bmin[d] || o[d] > nd.bmax[d])
			return false;             // parallel to axis & outside the slab
	}
	return true;
}
