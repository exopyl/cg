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
	// REGLAGE POUR LES TESTS. Les seuils de parallelisme (4 Mo par bloc de
	// fichier, 2^16 elements par fil...) depassent la taille des donnees de
	// test, et le chemin emprunte dependait du nombre de coeurs de la machine :
	// la CI et le poste de developpement ne testaient pas le meme code, et aucun
	// test n'exercait le parallele (debt_cgmesh.md A#3).
	//
	// forcedThreads > 0 : ce nombre de fils exactement, seuils ignores (meme
	// sur 2 elements). chunkBytes : taille des blocs de lecture de fichier.
	// A ne modifier que dans un test, hors de tout calcul en cours ;
	// ScopedParallelTuning restaure les valeurs a la sortie.
	struct ParallelTuning
	{
		unsigned int forcedThreads = 0;            // 0 : automatique
		size_t       chunkBytes    = (size_t)4 << 20;
	};

	inline ParallelTuning &Tuning ()
	{
		static ParallelTuning tuning;
		return tuning;
	}

	struct ScopedParallelTuning
	{
		ParallelTuning saved;
		ScopedParallelTuning (unsigned int threads, size_t chunkBytes) : saved (Tuning ())
		{
			Tuning ().forcedThreads = threads;
			Tuning ().chunkBytes = chunkBytes;
		}
		~ScopedParallelTuning () { Tuning () = saved; }
	};

	// Nombre de fils disponibles : forcedThreads s'il est pose, sinon le materiel
	// (1 sous Emscripten).
	inline unsigned int HardwareThreads ()
	{
		if (Tuning ().forcedThreads > 0)
			return Tuning ().forcedThreads;
#ifdef __EMSCRIPTEN__
		return 1;
#else
		return (std::max) (1u, std::thread::hardware_concurrency ());
#endif
	}

	// Nombre de blocs pour lire `bytes` octets : un par fil, au plus un par
	// chunkBytes.
	inline size_t ChunkCount (size_t bytes)
	{
#ifdef __EMSCRIPTEN__
		(void)bytes;
		return 1;
#else
		const size_t bySize = (std::max<size_t>) (1, bytes / (std::max<size_t>) (1, Tuning ().chunkBytes));
		return (std::min) ((size_t)HardwareThreads (), bySize);
#endif
	}

	template <class Fn>
	void ParallelRanges (unsigned int n, unsigned int minPerThread, Fn fn)
	{
		unsigned int nThreads = 1;
#ifndef __EMSCRIPTEN__
		const unsigned int hw = std::thread::hardware_concurrency ();
		if (Tuning ().forcedThreads > 0)
			nThreads = (std::max) (1u, (std::min) (Tuning ().forcedThreads, n));
		else if (hw > 1 && minPerThread > 0)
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
