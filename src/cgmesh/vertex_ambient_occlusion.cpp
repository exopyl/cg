#include "vertex_ambient_occlusion.h"
#include "bvh.h"
#include "mesh.h"
#include "parallel_ranges.h"

#include <cgmath/TVector3.h>
#include <cgmath/context.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

namespace
{
	// Integer hash (lowbias32): a well-mixed 32-bit value from the vertex rank,
	// with no shared state between threads.
	std::uint32_t Hash32 (std::uint32_t x)
	{
		x ^= x >> 16; x *= 0x7feb352dU;
		x ^= x >> 15; x *= 0x846ca68bU;
		x ^= x >> 16;
		return x;
	}

	// [0, 1) from the 24 high bits.
	float ToUnit (std::uint32_t x)
	{
		return (float)(x >> 8) * (1.f / 16777216.f);
	}

	// Orthonormal basis (t, b, n) from a unit normal, without branching on a
	// threshold (Duff et al., "Building an Orthonormal Basis, Revisited", 2017).
	void Basis (const Vector3f &n, Vector3f &t, Vector3f &b)
	{
		const float sign = std::copysign (1.f, n[2]);
		const float a = -1.f / (sign + n[2]);
		const float c = n[0] * n[1] * a;
		t.Set (1.f + sign * n[0] * n[0] * a, sign * c, -sign * n[0]);
		b.Set (c, sign + n[1] * n[1] * a, -n[1]);
	}

	bool FinitePoint (const float *p)
	{
		return std::isfinite (p[0]) && std::isfinite (p[1]) && std::isfinite (p[2]);
	}

	// Area-weighted vertex normals of a triangulation, not normalised.
	void TriangleNormals (const float *v, unsigned int nv, const std::vector<unsigned int> &tri, float *nrm)
	{
		const size_t nt = tri.size () / 3u;
		for (size_t f = 0; f < nt; ++f)
		{
			const unsigned int i0 = tri[3*f], i1 = tri[3*f+1], i2 = tri[3*f+2];
			if (i0 >= nv || i1 >= nv || i2 >= nv) continue;
			const float e1[3] = { v[3*i1] - v[3*i0], v[3*i1+1] - v[3*i0+1], v[3*i1+2] - v[3*i0+2] };
			const float e2[3] = { v[3*i2] - v[3*i0], v[3*i2+1] - v[3*i0+1], v[3*i2+2] - v[3*i0+2] };
			const float c[3]  = { e1[1]*e2[2] - e1[2]*e2[1], e1[2]*e2[0] - e1[0]*e2[2], e1[0]*e2[1] - e1[1]*e2[0] };
			for (const unsigned int i : { i0, i1, i2 })
				for (int d = 0; d < 3; ++d)
					nrm[3*i+d] += c[d];
		}
	}

	// The scene as one triangle soup: every vertex gets a global rank (mesh m
	// owns [first[m], first[m+1])), and the triangles index the concatenated
	// arrays, so that one BVH answers for the whole scene in a single
	// traversal per ray.
	struct FlatScene
	{
		std::vector<unsigned int> first;     // scene.size () + 1 entries
		std::vector<float>        verts;     // 3 per vertex
		std::vector<float>        normals;   // 3 per vertex, not normalised
		std::vector<unsigned int> tris;      // 3 per triangle
		unsigned int Total () const { return first.back (); }
	};

	// Triangles with an out-of-range index or a non-finite vertex are dropped:
	// they could not occlude anything, and a NaN box would break the BVH split.
	FlatScene FlattenScene (const std::vector<Mesh*> &scene)
	{
		FlatScene fs;
		fs.first.assign (scene.size () + 1, 0u);
		size_t corners = 0;
		for (size_t m = 0; m < scene.size (); ++m)
		{
			fs.first[m + 1] = fs.first[m] + (scene[m] ? (unsigned int)scene[m]->GetNVertices () : 0u);
			if (scene[m]) corners += 3 * (size_t)scene[m]->GetNFaces ();
		}
		const unsigned int total = fs.Total ();
		fs.verts.resize (3 * (size_t)total);
		fs.normals.assign (3 * (size_t)total, 0.f);
		fs.tris.reserve (corners);   // exact for triangle meshes; polygons grow geometrically

		for (size_t m = 0; m < scene.size (); ++m)
		{
			if (!scene[m]) continue;
			const Mesh &mesh = *scene[m];
			const unsigned int base = fs.first[m];
			const unsigned int nv = fs.first[m + 1] - base;
			const std::vector<float> &v = mesh.GetVertices ();
			std::copy (v.begin (), v.begin () + 3 * (size_t)nv, fs.verts.begin () + 3 * (size_t)base);

			const std::vector<unsigned int> t = mesh.GetTriangles ();
			const std::vector<float> &vn = mesh.GetVertexNormals ();
			if (vn.size () == 3 * (size_t)nv)
				std::copy (vn.begin (), vn.end (), fs.normals.begin () + 3 * (size_t)base);
			else
				TriangleNormals (v.data (), nv, t, fs.normals.data () + 3 * (size_t)base);

			for (size_t f = 0; f + 2 < t.size (); f += 3)
				if (t[f] < nv && t[f+1] < nv && t[f+2] < nv
				    && FinitePoint (&v[3*(size_t)t[f]]) && FinitePoint (&v[3*(size_t)t[f+1]])
				    && FinitePoint (&v[3*(size_t)t[f+2]]))
					fs.tris.insert (fs.tris.end (), { t[f] + base, t[f+1] + base, t[f+2] + base });
		}
		return fs;
	}

	// Centre and diagonal of the box of the finite vertices; diag = 0 when
	// there is none.
	void SceneBox (const std::vector<float> &verts, float centre[3], float &diag)
	{
		const float inf = std::numeric_limits<float>::infinity ();
		float lo[3] = { inf, inf, inf }, hi[3] = { -inf, -inf, -inf };
		bool any = false;
		for (size_t i = 0; i + 2 < verts.size (); i += 3)
		{
			if (!FinitePoint (&verts[i])) continue;
			any = true;
			for (int d = 0; d < 3; ++d)
			{
				lo[d] = std::min (lo[d], verts[i+d]);
				hi[d] = std::max (hi[d], verts[i+d]);
			}
		}
		diag = 0.f;
		for (int d = 0; d < 3; ++d) centre[d] = 0.f;
		if (!any) return;
		double s = 0.0;
		for (int d = 0; d < 3; ++d)
		{
			centre[d] = 0.5f * (lo[d] + hi[d]);
			s += (double)(hi[d] - lo[d]) * (double)(hi[d] - lo[d]);
		}
		diag = (float)std::sqrt (s);
	}

	struct RayParams
	{
		int   rays;
		float invRays;
		float offset;   // origin lift along the normal
		float tMax;
		bool  cull;
	};

	// Fraction of the cosine-weighted rays of vertex g that escape. 1 for a
	// vertex without a usable normal or position.
	float VertexAO (const BVH &bvh, const float *p, const float *nrm, std::uint32_t g, const RayParams &rp)
	{
		constexpr float kTwoPi  = 6.28318530717958647692f;
		constexpr float kGolden = 0.61803398874989484820f;
		// Largest float below 1: keeps cos(theta) > 0 for the last stratum,
		// whose (k + r1) / N may round up to 1.
		constexpr float kBelowOne = 1.f - 1.f / 16777216.f;

		Vector3f n (nrm[0], nrm[1], nrm[2]);
		const float len = n.getLength ();
		if (!(len > 1e-30f) || !std::isfinite (len) || !FinitePoint (p))
			return 1.f;
		n = n * (1.f / len);
		Vector3f t, bt;
		Basis (n, t, bt);

		const Vector3f o (p[0] + rp.offset * n[0], p[1] + rp.offset * n[1], p[2] + rp.offset * n[2]);

		const std::uint32_t h1 = Hash32 (g);
		const float r1 = ToUnit (h1);
		const float r2 = ToUnit (Hash32 (h1 ^ 0x9e3779b9U));

		int hits = 0;
		for (int k = 0; k < rp.rays; ++k)
		{
			// Stratified radius, golden-ratio azimuth, both shifted by the
			// vertex seed.
			const float u1 = std::min (((float)k + r1) * rp.invRays, kBelowOne);
			float u2 = (float)k * kGolden + r2;
			u2 -= std::floor (u2);
			const float sinT = std::sqrt (u1);
			const float cosT = std::sqrt (1.f - u1);
			const float phi  = kTwoPi * u2;
			const float x = sinT * std::cos (phi), y = sinT * std::sin (phi);
			Vector3f dir (x * t[0] + y * bt[0] + cosT * n[0],
			              x * t[1] + y * bt[1] + cosT * n[1],
			              x * t[2] + y * bt[2] + cosT * n[2]);
			dir.Normalize ();
			if (bvh.occluded (o, dir, 0.f, rp.tMax, rp.cull))
				++hits;
		}
		return 1.f - (float)hits * rp.invRays;
	}
}

bool ComputeVertexAmbientOcclusion (const std::vector<Mesh*> &scene,
                                    const VertexAOParams &params,
                                    std::vector<std::vector<float>> &out,
                                    const Context *ctx)
{
	out.clear ();
	if (params.rays < 1 || !std::isfinite (params.maxDistanceRel) || !(params.maxDistanceRel > 0.f))
		return false;

	FlatScene fs = FlattenScene (scene);
	const unsigned int total = fs.Total ();
	out.resize (scene.size ());
	for (size_t m = 0; m < scene.size (); ++m)
		out[m].assign (fs.first[m + 1] - fs.first[m], 1.f);

	float centre[3], diag;
	SceneBox (fs.verts, centre, diag);
	if (!(diag > 0.f) || fs.tris.empty ())
		return true;   // nothing can occlude

	// Coordinates relative to the box centre: they are then bounded by diag/2,
	// so the origin lift below stays far above their float resolution wherever
	// the scene lies. The subtraction is exact for a coordinate within a factor
	// of 2 of the centre, and otherwise rounds to no coarser than the
	// coordinate's own resolution; a shared vertex stays shared.
	for (size_t i = 0; i < fs.verts.size (); ++i)
		fs.verts[i] -= centre[i % 3];

	auto abort = [&out, ctx]
	{
		if (!ctx || !ctx->IsAborted ()) return false;
		out.clear ();
		return true;
	};
	if (abort ()) return false;

	BVH bvh;
	bvh.build (fs.verts.data (), total, std::move (fs.tris));
	if (abort ()) return false;

	RayParams rp;
	rp.rays    = params.rays;
	rp.invRays = 1.f / (float)params.rays;
	rp.offset  = 1e-5f * diag;   // far below any feature size, ~170 ulps of diag/2
	rp.tMax    = params.maxDistanceRel * diag;
	rp.cull    = !params.twoSided;

	std::vector<float> ao (total, 1.f);

	// Dynamic scheduling: the cost per vertex varies by orders of magnitude
	// (an enclosed vertex stops at its first hit, an open one traverses the
	// tree for every ray), so the workers pull fixed-size blocks.
	constexpr unsigned int kBlock = 256u;
	std::atomic<unsigned int> next (0u);
	std::atomic<bool>         aborted (false);
	cgmesh_internal::ParallelRanges (cgmesh_internal::HardwareThreads (), 1u, [&] (unsigned int, unsigned int)
	{
		for (;;)
		{
			if (aborted.load (std::memory_order_relaxed))
				return;
			if (ctx && ctx->IsAborted ())
			{
				aborted.store (true, std::memory_order_relaxed);
				return;
			}
			const unsigned int blk = next.fetch_add (1u, std::memory_order_relaxed);
			if ((unsigned long long)blk * kBlock >= total)
				return;
			const unsigned int b = blk * kBlock;
			const unsigned int e = std::min (total, b + kBlock);
			for (unsigned int g = b; g < e; ++g)
				ao[g] = VertexAO (bvh, &fs.verts[3*(size_t)g], &fs.normals[3*(size_t)g], g, rp);
		}
	});

	if (aborted.load ())
	{
		out.clear ();
		return false;
	}

	for (size_t m = 0; m < scene.size (); ++m)
		std::copy (ao.begin () + fs.first[m], ao.begin () + fs.first[m + 1], out[m].begin ());
	return true;
}
