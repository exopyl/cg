#pragma once

// Decoupage d'un travail en plages contigues sur les fils materiels.
//
// En-tete INTERNE a cgmesh (mesh.cpp, mesh_io.cpp) : pas d'API publique.
//
// ParallelRanges (n, minPerThread, fn) appelle fn (debut, fin) pour des plages
// contigues qui couvrent [0, n), la derniere dans le fil appelant. Une seule
// plage -- donc aucun fil -- quand chaque fil aurait moins de `minPerThread`
// elements, sous Emscripten (std::thread leve sans -pthread), ou si aucun fil
// ne peut etre cree. Les plages sont disjointes : fn ne doit ecrire que dans
// la sienne. Une exception levee dans un fil est relancee dans l'appelant.

#include <algorithm>
#include <vector>
#ifndef __EMSCRIPTEN__
#include <future>
#include <system_error>
#include <thread>
#endif

namespace cgmesh_internal
{
	template <class Fn>
	void ParallelRanges (unsigned int n, unsigned int minPerThread, Fn fn)
	{
		unsigned int nThreads = 1;
#ifndef __EMSCRIPTEN__
		const unsigned int hw = std::thread::hardware_concurrency ();
		if (hw > 1 && minPerThread > 0)
			nThreads = (std::max) (1u, (std::min) (hw, n / minPerThread));
#endif
		if (nThreads <= 1) { fn (0u, n); return; }

#ifndef __EMSCRIPTEN__
		std::vector<std::future<void>> pending;
		unsigned int done = 0;   // debut de la premiere plage non confiee
		for (unsigned int t = 0; t + 1 < nThreads; ++t)
		{
			const unsigned int b = (unsigned int)((unsigned long long)n * t / nThreads);
			const unsigned int e = (unsigned int)((unsigned long long)n * (t + 1) / nThreads);
			try { pending.push_back (std::async (std::launch::async, fn, b, e)); }
			catch (const std::system_error &) { break; }
			done = e;
		}
		fn (done, n);
		for (auto &f : pending)
			f.get ();
#endif
	}
}
