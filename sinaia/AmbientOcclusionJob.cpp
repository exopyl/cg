#include "AmbientOcclusionJob.h"

#include "../src/cgmesh/mesh.h"

#include <algorithm>
#include <chrono>
#include <exception>
#include <system_error>
#include <utility>

namespace {

using Clock = std::chrono::steady_clock;

double SecondsSince (Clock::time_point t0)
{
	return std::chrono::duration<double> (Clock::now () - t0).count ();
}

// Ce que ComputeVertexAmbientOcclusion lit d'un maillage, et rien d'autre :
// positions, triangulation (indices de sommets inchanges) et normales par
// sommet quand il y en a une par sommet. Les sommets gardent leur rang, donc le
// resultat s'applique tel quel au maillage d'origine.
std::unique_ptr<Mesh> MakeSnapshot (const Mesh& src)
{
	auto snap = std::make_unique<Mesh> ();
	const std::vector<float>& v = src.GetVertices ();
	const std::size_t nv = std::min ((std::size_t)src.GetNVertices (), v.size () / 3);
	snap->SetVertices (std::vector<float> (v.begin (), v.begin () + 3 * nv));
	snap->SetTriangleFaces (src.GetTriangles ());
	const std::vector<float>& n = src.GetVertexNormals ();
	if (n.size () == 3 * nv)
		snap->SetVertexNormals (n);
	return snap;
}

} // namespace

AmbientOcclusionJob::~AmbientOcclusionJob ()
{
	Cancel ();
	if (m_thread.joinable ())
		m_thread.join ();
}

bool AmbientOcclusionJob::Start (const std::vector<Mesh*>& meshes, const VertexAOParams& params,
                                 std::function<void ()> onFinished)
{
	if (m_thread.joinable () || meshes.empty ())
		return false;

	const Clock::time_point t0 = Clock::now ();
	std::vector<Target> targets;
	std::vector<std::unique_ptr<Mesh>> snapshots;
	targets.reserve (meshes.size ());
	snapshots.reserve (meshes.size ());
	for (Mesh* m : meshes)
	{
		targets.push_back ({ m, m ? m->GetRevision () : 0 });
		snapshots.push_back (m ? MakeSnapshot (*m) : nullptr);
	}
	const double snapshotSeconds = SecondsSince (t0);

	m_abort.Reset ();
	{
		std::lock_guard<std::mutex> lock (m_mutex);
		m_result = Result {};
	}

	try
	{
		m_thread = std::thread (
			[this, params, snapshotSeconds,
			 targets   = std::move (targets),
			 snapshots = std::move (snapshots),
			 onFinished = std::move (onFinished)] () mutable
			{
				Result r;
				r.targets         = std::move (targets);
				r.params          = params;
				r.snapshotSeconds = snapshotSeconds;

				std::vector<Mesh*> scene;
				scene.reserve (snapshots.size ());
				for (const auto& s : snapshots)
					scene.push_back (s.get ());

				const Clock::time_point t1 = Clock::now ();
				bool ok = false;
				try
				{
					ok = ComputeVertexAmbientOcclusion (scene, params, r.ao, &m_abort);
				}
				catch (const std::exception&)
				{
					ok = false;
				}
				r.computeSeconds = SecondsSince (t1);
				if (!ok)
					r.ao.clear ();
				r.status = ok ? Status::Done
				              : (m_abort.IsAborted () ? Status::Cancelled : Status::Failed);

				// Les copies sont rendues AVANT la notification : le fil UI
				// n'a plus de raison d'attendre leur liberation.
				snapshots.clear ();
				{
					std::lock_guard<std::mutex> lock (m_mutex);
					m_result = std::move (r);
				}
				if (onFinished)
					onFinished ();
			});
	}
	catch (const std::system_error&)
	{
		return false;
	}
	return true;
}

void AmbientOcclusionJob::Cancel ()
{
	m_abort.Abort ();
}

AmbientOcclusionJob::Result AmbientOcclusionJob::Collect ()
{
	if (m_thread.joinable ())
		m_thread.join ();
	std::lock_guard<std::mutex> lock (m_mutex);
	return std::move (m_result);
}
