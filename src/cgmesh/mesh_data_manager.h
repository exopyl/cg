#pragma once

#include <cstddef>
#include <map>
#include <memory>
#include <mutex>
#include <vector>
#include <stdint.h>
#include "mesh.h"
#include "mesh_half_edge.h"

/**
 * class MeshDataManager
 * 
 * Manages derived data from Mesh, such as Mesh_half_edge and topological issues,
 * with a revision-based invalidation system.
 */
class MeshDataManager
{
public:
    struct TopologicIssues
    {
        std::vector<unsigned int> nonManifoldEdges;
        std::vector<unsigned int> borders;
    };

private:
    struct CachedHalfEdge
    {
        std::unique_ptr<Mesh_half_edge> pHalfEdge;
        uint64_t revision;
    };

    struct CachedTopologicIssues
    {
        TopologicIssues issues;
        uint64_t revision;
    };

    struct CachedTriangles
    {
        std::vector<unsigned int> triangles;
        uint64_t revision;
    };

    std::map<Mesh*, CachedHalfEdge> m_halfEdges;
    std::map<Mesh*, CachedTopologicIssues> m_topologicIssues;
    std::map<Mesh*, CachedTriangles> m_triangles;

    // VERROU. sinaia interroge le cache depuis un fil de calcul (topologie
    // calculee pendant les BVH) ; le crochet de destruction peut venir de
    // n'importe quel fil. Recursif : la destruction d'une entree de demi-aretes
    // detruit une copie de maillage, qui rappelle OnMeshDestroyed.
    mutable std::recursive_mutex m_mutex;

    // Crochet pose a la construction, retire a la destruction : un maillage
    // detruit en fin de programme, apres ce singleton, ne l'appelle plus.
    MeshDataManager() { Mesh::SetDestroyCallback(&MeshDataManager::OnMeshDestroyed); }
    ~MeshDataManager() { Mesh::SetDestroyCallback(nullptr); }

    static void OnMeshDestroyed(Mesh* pMesh) { GetInstance().Invalidate(pMesh); }

public:
    static MeshDataManager& GetInstance()
    {
        static MeshDataManager instance;
        return instance;
    }

    // Purely geometric methods

    // If it doesn't exist or is outdated, it will be recomputed.
    Mesh_half_edge* GetHalfEdge(Mesh* pMesh)
    {
        if (!pMesh) return nullptr;
        std::lock_guard<std::recursive_mutex> lock(m_mutex);

        uint64_t currentRevision = pMesh->GetRevision();
        auto it = m_halfEdges.find(pMesh);

        if (it != m_halfEdges.end())
        {
            if (it->second.revision == currentRevision)
            {
                return it->second.pHalfEdge.get();
            }
            // Outdated, recompute
            it->second.pHalfEdge = std::make_unique<Mesh_half_edge>(pMesh);
            it->second.revision = currentRevision;
            return it->second.pHalfEdge.get();
        }

        // Not found, create
        CachedHalfEdge cached;
        cached.pHalfEdge = std::make_unique<Mesh_half_edge>(pMesh);
        cached.revision = currentRevision;
        Mesh_half_edge* ptr = cached.pHalfEdge.get();
        m_halfEdges[pMesh] = std::move(cached);
        return ptr;
    }

    const TopologicIssues& GetTopologicIssues(Mesh* pMesh)
    {
        static TopologicIssues emptyIssues;
        if (!pMesh) return emptyIssues;
        std::lock_guard<std::recursive_mutex> lock(m_mutex);

        uint64_t currentRevision = pMesh->GetRevision();
        auto it = m_topologicIssues.find(pMesh);

        if (it != m_topologicIssues.end() && it->second.revision == currentRevision)
        {
            return it->second.issues;
        }

        // Recompute
        CachedTopologicIssues cached;
        pMesh->GetTopologicIssues(cached.issues.nonManifoldEdges, cached.issues.borders);
        cached.revision = currentRevision;
        m_topologicIssues[pMesh] = std::move(cached);
        return m_topologicIssues[pMesh].issues;
    }

    const std::vector<unsigned int>& GetTriangles(Mesh* pMesh)
    {
        static std::vector<unsigned int> emptyTriangles;
        if (!pMesh) return emptyTriangles;
        std::lock_guard<std::recursive_mutex> lock(m_mutex);

        uint64_t currentRevision = pMesh->GetRevision();
        auto it = m_triangles.find(pMesh);

        if (it != m_triangles.end() && it->second.revision == currentRevision)
        {
            return it->second.triangles;
        }

        // Recompute — use BuildTriangulation so quads / n-gons emit all
        // their triangles (the legacy GetTriangles() only writes vertices
        // 0,1,2 per face, which produces visible holes on n-gon meshes).
        CachedTriangles cached;
        cached.triangles = pMesh->BuildTriangulation();
        cached.revision = currentRevision;
        m_triangles[pMesh] = std::move(cached);
        return m_triangles[pMesh].triangles;
    }

    // Number of LIVE entries across the three caches.
    //
    // PURGE AUTOMATIQUE (2026-12-01, debt_cgmesh.md A#2). Les caches sont
    // indexes par Mesh* ; Invalidate n'avait aucun appelant, si bien que les
    // donnees d'un maillage detruit restaient en memoire, et qu'une adresse
    // reutilisee heritait de la topologie de son predecesseur. Desormais le
    // destructeur de Mesh appelle OnMeshDestroyed, et les revisions sont
    // uniques entre maillages (Mesh::NextRevision).
    //
    // This counter exists so that such growth is MEASURABLE instead of being
    // assumed: it yields an exact integer, where a process memory footprint
    // only yields a noisy trend.
    std::size_t CachedEntryCount() const
    {
        std::lock_guard<std::recursive_mutex> lock(m_mutex);
        return m_halfEdges.size() + m_topologicIssues.size() + m_triangles.size();
    }

    // Invalidate all cached data for a specific mesh
    //
    // Les entrees sont SORTIES des tables avant d'etre detruites, et detruites
    // hors du verrou : la destruction d'un Mesh_half_edge detruit sa copie du
    // maillage, qui rappelle Invalidate pendant ce temps.
    void Invalidate(Mesh* pMesh)
    {
        CachedHalfEdge halfEdge;
        CachedTopologicIssues issues;
        CachedTriangles triangles;
        {
            std::lock_guard<std::recursive_mutex> lock(m_mutex);
            auto h = m_halfEdges.find(pMesh);
            if (h != m_halfEdges.end()) { halfEdge = std::move(h->second); m_halfEdges.erase(h); }
            auto t = m_topologicIssues.find(pMesh);
            if (t != m_topologicIssues.end()) { issues = std::move(t->second); m_topologicIssues.erase(t); }
            auto r = m_triangles.find(pMesh);
            if (r != m_triangles.end()) { triangles = std::move(r->second); m_triangles.erase(r); }
        }
        // halfEdge, issues et triangles sont detruits ici, hors des tables.
    }

    // Clear all caches
    void Clear()
    {
        std::map<Mesh*, CachedHalfEdge> halfEdges;
        std::map<Mesh*, CachedTopologicIssues> issues;
        std::map<Mesh*, CachedTriangles> triangles;
        {
            std::lock_guard<std::recursive_mutex> lock(m_mutex);
            halfEdges.swap(m_halfEdges);
            issues.swap(m_topologicIssues);
            triangles.swap(m_triangles);
        }
    }
};
