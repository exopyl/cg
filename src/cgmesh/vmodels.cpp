#include "vmodels.h"

#include "mesh.h"

#include <memory>
#include <vector>
#ifndef __EMSCRIPTEN__
#include <future>
#include <system_error>
#endif

// Un BVH par maillage, construits EN PARALLELE : les maillages sont
// independants (chacun lit sa propre geometrie, glutess n'a pas d'etat global),
// et un modele en compte souvent plusieurs -- 19 pour un OBJ decoupe en objets.
// L'ordre de m_bvhs reste celui des maillages. Sous Emscripten, ou si un fil ne
// peut etre cree, la construction redevient sequentielle.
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

	// Les maillages 1..nAsync partent chacun dans un fil ; le fil appelant
	// traite le 0 et tout ce qui n'a pas pu etre confie. Il ne lit aucune case
	// confiee a un fil avant de l'avoir attendu.
	size_t nAsync = 0;
#ifndef __EMSCRIPTEN__
	std::vector<std::future<void>> pending;
	for (size_t i = 1; i < todo.size(); ++i)
	{
		try
		{
			pending.push_back(std::async(std::launch::async, buildOne, i));
		}
		catch (const std::system_error&) { break; }   // plus de fil : le reste en sequentiel
	}
	nAsync = pending.size();
#endif
	for (size_t i = 0; i < todo.size(); ++i)
		if (i == 0 || i > nAsync)
			buildOne(i);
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
