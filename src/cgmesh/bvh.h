#pragma once
#include <cgmath/TVector3.h>   // en-tetes fins plutot que cgmath.h (debt_cgmath.md n° 4)
#include <memory>
#include <vector>

class Mesh;

//
// Median-split BVH over the triangles of a Mesh or of a raw triangle soup.
// Queries: nearest hit (nearest), any hit within [tMin, tMax] (occluded),
// closest surface point (closest_distance2). Ray queries see BOTH sides of a
// triangle -- an inward ray must register the opposite, back-facing wall, so
// this cannot reuse Mesh::GetIntersectionWithRay, which culls for rendering --
// except occluded on request (cullBackFaces).
//
// Robust to anisotropic (thin / elongated) meshes where a spatial-median
// octree degenerates: each triangle lands in exactly ONE leaf (no straddling
// duplication), node AABBs adapt to the geometry, build is O(F log F). Built
// once, then queried read-only and concurrently from many threads.
//
class BVH
{
public:
	// Build over the mesh's CURRENT geometry. Vertex positions are referenced
	// (mesh.GetVertices () must outlive the BVH and stay un-reallocated); the
	// triangle vertex indices are copied. Polygonal meshes are accepted: the
	// faces go through Mesh::GetTriangles (), so a quad contributes two
	// triangles and an n-gon N-2 -- all of them indexed, none dropped.
	void build (const Mesh &mesh);
	// The positions are referenced: a temporary Mesh would leave them dangling.
	void build (const Mesh &&) = delete;

	// Build over a raw triangle soup: `verts` holds 3*nv floats and is
	// referenced (it must outlive the BVH and stay un-reallocated); `tri`
	// holds 3 vertex indices per triangle and is taken over. A triangle with
	// an index >= nv is discarded.
	void build (const float *verts, unsigned int nv, std::vector<unsigned int> tri);

	// Nearest opposite-face distance along the ray (orig, dir); -1 if the ray
	// hits nothing. dir must be normalised so the result is a Euclidean
	// distance. Hits at t <= tMin are rejected (skips the faces incident to a
	// start vertex). const + member-read-only -> safe to call concurrently.
	float nearest (const Vector3f &orig, const Vector3f &dir, float tMin) const;

	// Any-hit query: true as soon as one triangle is hit at tMin < t <= tMax,
	// with the same interval convention as nearest (t <= tMin rejected). The
	// traversal stops at the first such hit and prunes boxes beyond tMax.
	// dir must be normalised for tMin / tMax to be Euclidean distances.
	// cullBackFaces = true ignores triangles whose winding normal
	// (v1-v0) x (v2-v0) faces along dir.
	// Read-only -> safe to call concurrently.
	bool occluded (const Vector3f &orig, const Vector3f &dir, float tMin, float tMax,
	               bool cullBackFaces = false) const;

	// Squared distance from p to the closest point on the mesh surface (any
	// triangle), found by an AABB-distance-pruned descent. Returns -1 if the
	// BVH is empty. If closest_out is non-null it receives the closest point.
	// Read-only -> safe to call concurrently. General-purpose proximity query
	// (used by Hausdorff distance, signed-distance fields, snapping, ...).
	float closest_distance2 (const Vector3f &p, Vector3f *closest_out = nullptr) const;

private:
	struct Node
	{
		float bmin[3], bmax[3];
		int   left, right;     // children indices; leaf when left < 0
		int   start, count;    // leaf triangle range into m_order
	};

	int         buildRange (unsigned int begin, unsigned int end, std::vector<Node> &nodes, unsigned int depth);
	static bool slabHit (const Node &nd, const Vector3f &o, const Vector3f &dir, float t0, float t1);

	static constexpr unsigned int LEAF = 4u;       // target triangles per leaf
	// Construction parallele : un fil par sous-arbre droit sur les
	// PARALLEL_DEPTH premiers niveaux (jusqu'a 2^5 = 32 fils), et seulement pour
	// une plage d'au moins PARALLEL_MIN triangles -- en deca, creer un fil coute
	// plus que le travail.
	static constexpr unsigned int PARALLEL_DEPTH = 5u;
	static constexpr unsigned int PARALLEL_MIN   = 1u << 15;
	// Boite d'un noeud calculee en parallele au-dela de cette taille de plage.
	static constexpr unsigned int PARALLEL_BOX_MIN = 1u << 20;

	const float              *m_verts = nullptr;   // shared mesh vertices
	unsigned int              m_nv = 0;
	std::vector<unsigned int> m_tri;               // 3*nf vertex indices (owned)
	std::vector<unsigned int> m_order;             // triangle ids, reordered
	std::vector<Node>         m_nodes;

	// Per-triangle AABB + centroid, used only during build (freed afterwards).
	// Contigus par triangle : c'est ce bloc que buildRange permute.
	struct Prim
	{
		float        cmid[3], tmin[3], tmax[3];
		unsigned int id;
	};
	std::unique_ptr<Prim[]>   m_prims;
};
