#include "vmodels.h"

#include "mesh.h"
#include "parallel_ranges.h"

#include <algorithm>
#include <atomic>
#include <memory>
#include <vector>
#ifndef __EMSCRIPTEN__
#include <future>
#include <system_error>
#include <thread>
#endif

// Un BVH par maillage, construits EN PARALLELE : les maillages sont
// independants (chacun lit sa propre geometrie, glutess n'a pas d'etat global),
// et un modele en compte souvent plusieurs -- 19 pour un OBJ decoupe en objets.
// L'ordre de m_bvhs reste celui des maillages. Sous Emscripten, ou si aucun
// fil ne peut etre cree, la construction redevient sequentielle.
void Model::BuildBVH()
{
	m_bvhs.clear();
	std::vector<Mesh*> todo;
	for (Mesh* m : m_meshes.GetMeshes())
		if (m && m->GetNFaces() > 0)   // nuage sans faces -> pas de BVH (repli AABB)
			todo.push_back(m);

	std::vector<std::unique_ptr<BVH>> built(todo.size());
	auto buildOne = [&built, &todo](size_t i) {
		auto bvh = std::make_unique<BVH>();
		bvh->build(*todo[i]);
		built[i] = std::move(bvh);
	};

	// File partagee par un nombre BORNE de fils -- au plus un par coeur, et pas
	// plus que de maillages --, les plus gros maillages d'abord pour equilibrer
	// la charge. (Un fil par maillage, comme d'abord ecrit, en lancait mille
	// pour un modele de mille maillages.) Chaque case de `built` n'est ecrite
	// que par le fil qui a pris son indice ; elles ne sont lues qu'apres
	// l'attente de tous les fils.
	std::vector<size_t> queue(todo.size());
	for (size_t i = 0; i < queue.size(); ++i) queue[i] = i;
	std::stable_sort(queue.begin(), queue.end(), [&todo](size_t x, size_t y) {
		return todo[x]->GetNFaces() > todo[y]->GetNFaces(); });

	std::atomic<size_t> next{0};
	auto worker = [&]() {
		for (size_t q; (q = next.fetch_add(1)) < queue.size(); )
			buildOne(queue[q]);
	};

#ifndef __EMSCRIPTEN__
	const size_t hw = cgmesh_internal::HardwareThreads();
	const size_t nWorkers = (std::min)(hw, todo.size());
	std::vector<std::future<void>> pending;
	for (size_t w = 1; w < nWorkers; ++w)
	{
		try { pending.push_back(std::async(std::launch::async, worker)); }
		catch (const std::system_error&) { break; }   // moins de fils : les autres font le reste
	}
#endif
	worker();
#ifndef __EMSCRIPTEN__
	for (auto& f : pending)
		f.get();   // relance une eventuelle exception d'un fil
#endif

	m_bvhs = std::move(built);
}

bool Model::HasSurface() const
{
	return !m_bvhs.empty();
}

float Model::RayNearestSurface(const float orig[3], const float dir[3]) const
{
	Vector3f o (orig[0], orig[1], orig[2]);
	Vector3f d (dir[0],  dir[1],  dir[2]);
	float best = -1.f;
	for (const auto& bvh : m_bvhs)
	{
		const float t = bvh->nearest(o, d, 0.f);
		if (t >= 0.f && (best < 0.f || t < best))
			best = t;
	}
	return best;
}

const BoundingBox& Model::ComputeBBox()
{
	m_bbox = BoundingBox();   // repart d'une bbox vide
	for (Mesh* m : m_meshes.GetMeshes())
		if (m)
		{
			m_bbox.AddBoundingBox(m->CurrentBBox());
		}
	return m_bbox;
}

Model* VModels::Add(const std::string& name)
{
	m_models.push_back(std::make_unique<Model>(name));
	return m_models.back().get();
}

bool VModels::Remove(std::size_t i)
{
	if (i >= m_models.size())
		return false;
	m_models.erase(m_models.begin() + i);
	return true;
}

void VModels::Clear()
{
	m_models.clear();
}

unsigned int VModels::GetNVertices() const
{
	unsigned int n = 0;
	for (const auto& m : m_models)
		n += m->m_meshes.GetNVertices();
	return n;
}

unsigned int VModels::GetNFaces() const
{
	unsigned int n = 0;
	for (const auto& m : m_models)
		n += m->m_meshes.GetNFaces();
	return n;
}

BoundingBox VModels::AggregateBBox(bool visibleOnly)
{
	BoundingBox bb;
	for (const auto& m : m_models)
	{
		if (visibleOnly && !m->m_visible)
			continue;
		m->ComputeBBox();
		bb.AddBoundingBox(m->m_bbox);
	}
	return bb;
}
