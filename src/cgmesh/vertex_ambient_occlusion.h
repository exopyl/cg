#pragma once
#include <vector>

class Mesh;
class Context;

//
// Per-vertex ambient occlusion by ray casting.
//
// For every vertex, `rays` rays are cast over the cosine-weighted hemisphere
// around the vertex normal, and the value stored is the fraction of rays that
// travel `maxDistanceRel * scene diagonal` without meeting any triangle of the
// scene: 1 = fully open, 0 = fully enclosed. The cosine weighting is carried
// by the sampling density, so the plain fraction already is the
// cosine-weighted visibility.
//
struct VertexAOParams
{
	int   rays           = 32;     // rays per vertex, >= 1
	float maxDistanceRel = 0.1f;   // ray length, fraction of the scene bbox diagonal, > 0
	// true: both sides of a triangle occlude. false: a ray passes through the
	// back (winding) side, so a vertex buried inside another closed,
	// outward-oriented solid (interpenetrating parts) is not blackened by it.
	bool  twoSided       = false;
};

// Occluders are ALL the meshes of `scene`: a vertex of one mesh is darkened by
// the others. out receives one vector per entry of `scene`, of size
// GetNVertices () (empty for a null entry).
//
// Normals: the mesh's vertex normals when it has exactly one per vertex,
// otherwise area-weighted normals of its triangulation, computed locally. A
// vertex without a usable normal or with a non-finite position gets 1, and a
// triangle with an out-of-range index or a non-finite vertex occludes
// nothing. The meshes are only read, never modified, so the call may run in
// a background thread while another thread reads the same meshes.
//
// Sampling is deterministic, seeded by the vertex rank in the scene: the
// result does not depend on the number of threads (up to floating-point
// contraction differences between compilers).
//
// Returns false, with out left EMPTY, when the parameters are invalid
// (rays < 1, maxDistanceRel not finite or <= 0) or when ctx->IsAborted ()
// turns true during the computation. An empty scene, or one without any
// triangle, gives true and 1 everywhere.
bool ComputeVertexAmbientOcclusion (const std::vector<Mesh*> &scene,
                                    const VertexAOParams &params,
                                    std::vector<std::vector<float>> &out,
                                    const Context *ctx = nullptr);
