#pragma once

#include "AmbientOcclusionTargets.h"
#include "../src/cgmath/context.h"
#include "../src/cgmesh/vertex_ambient_occlusion.h"

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

class Mesh;

// ============================================================================
//  Calcul d'occlusion ambiante par sommet en TACHE DE FOND, pour une vue
// ============================================================================
//
// Le fil de calcul ne lit JAMAIS les maillages de la scene : Start en prend une
// COPIE (positions, triangulation, normales par sommet) sur le fil UI. La scene
// reste donc libre d'etre modifiee, rechargee ou fermee pendant le calcul, sans
// course ni pointeur pendant.
//
// Le resultat est rendu avec, pour chaque maillage, son adresse et sa revision
// au moment de la copie. La decision d'appliquer est celle d'ApplyAOTargets
// (AmbientOcclusionTargets.h) : tout le modele, inchange, ou rien.
//
// Fil UI : Start, Cancel, IsRunning, Collect, le destructeur. Le rappel de fin
// est appele depuis le fil de calcul, et doit seulement poster un evenement.
//
class AmbientOcclusionJob
{
public:
	// Adresse et revision de chaque maillage copie, dans l'ordre du modele.
	using Target = sinaia::AOTarget;

	enum class Status { Done, Cancelled, Failed };

	struct Result
	{
		Status                          status = Status::Failed;
		std::vector<Target>             targets;
		std::vector<std::vector<float>> ao;          // un tableau par cible
		VertexAOParams                  params;
		double                          snapshotSeconds = 0.0;   // copie, fil UI
		double                          computeSeconds  = 0.0;   // fil de calcul
	};

	AmbientOcclusionJob () = default;
	~AmbientOcclusionJob ();

	AmbientOcclusionJob (const AmbientOcclusionJob&)            = delete;
	AmbientOcclusionJob& operator= (const AmbientOcclusionJob&) = delete;

	// Copie la scene puis lance le fil. false, sans rien lancer, si un calcul
	// est deja en cours ou non collecte, ou si `meshes` est vide.
	// `onFinished` est appele UNE fois, depuis le fil de calcul, a la fin.
	bool Start (const std::vector<Mesh*>& meshes, const VertexAOParams& params,
	            std::function<void ()> onFinished);

	// Demande l'arret ; ne bloque pas. Le rappel de fin est quand meme appele.
	void Cancel ();

	// Vrai entre Start et Collect.
	bool IsRunning () const { return m_thread.joinable (); }

	// Joint le fil et rend le resultat. A appeler apres le rappel de fin ; un
	// appel anticipe attend la fin du calcul.
	Result Collect ();

private:
	class AbortFlag : public Context
	{
	public:
		bool IsAborted () const override { return m_aborted.load (std::memory_order_relaxed); }
		void Abort () { m_aborted.store (true, std::memory_order_relaxed); }
		void Reset () { m_aborted.store (false, std::memory_order_relaxed); }
	private:
		std::atomic<bool> m_aborted { false };
	};

	AbortFlag   m_abort;
	std::thread m_thread;

	// Ecrit par le fil de calcul avant le rappel de fin, lu par Collect apres
	// join : le join ordonne les deux, le mutex documente le partage.
	std::mutex m_mutex;
	Result     m_result;
};
