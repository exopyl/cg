#pragma once

#include "../src/cgmesh/mesh.h"

#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

// ============================================================================
//  Application d'un calcul d'AO en tache de fond : TOUT OU RIEN
// ============================================================================
//
// Fonctions libres, sans wx ni GL : la decision d'appliquer est testable seule
// (test/tu_sinaia_ao_targets.cpp). MyGLCanvas les appelle sur le fil UI.
//
// Un resultat ne s'applique que si le modele vise est EXACTEMENT celui qui a
// ete copie : memes maillages, dans le meme ordre, chacun a sa revision de
// depart, et un tableau valide par maillage. L'AO d'un maillage depend des
// autres, qui l'occultent : un maillage ajoute, retire ou modifie rend faux le
// resultat de tous. Les revisions sont uniques dans le processus, donc un
// maillage neuf alloue a l'adresse d'un ancien est refuse.
//
namespace sinaia
{

struct AOTarget
{
	const Mesh* mesh     = nullptr;   // compare, jamais dereference ici
	uint64_t    revision = 0;
};

enum class AOTargetCheck
{
	Ok,
	Cancelled,            // annulation acceptee, meme apres la fin du calcul
	CompositionChanged,   // maillage ajoute, retire, remplace ou reordonne
	RevisionChanged,      // un maillage a ete edite pendant le calcul
	SizeMismatch,         // tableau d'AO de mauvaise taille
	InvalidValue          // valeur hors de [0, 1] ou NaN
};

inline const char* AOTargetCheckReason (AOTargetCheck c)
{
	switch (c)
	{
	case AOTargetCheck::Ok:                 return "ok";
	case AOTargetCheck::Cancelled:          return "cancelled";
	case AOTargetCheck::CompositionChanged: return "target model changed during the computation";
	case AOTargetCheck::RevisionChanged:    return "scene changed during the computation";
	case AOTargetCheck::SizeMismatch:       return "result size mismatch";
	case AOTargetCheck::InvalidValue:       return "invalid result value";
	}
	return "unknown";
}

// `current` : les maillages du modele vise AU MOMENT DE L'APPLICATION, dans
// l'ordre du modele. Ne modifie rien.
inline AOTargetCheck CheckAOTargets (const std::vector<AOTarget>& targets,
                                     const std::vector<std::vector<float>>& ao,
                                     const std::vector<Mesh*>& current,
                                     bool cancelRequested)
{
	if (cancelRequested)
		return AOTargetCheck::Cancelled;
	if (current.size () != targets.size () || ao.size () != targets.size ())
		return AOTargetCheck::CompositionChanged;
	for (std::size_t i = 0; i < targets.size (); ++i)
		if (!current[i] || current[i] != targets[i].mesh)
			return AOTargetCheck::CompositionChanged;
	for (std::size_t i = 0; i < targets.size (); ++i)
	{
		if (current[i]->GetRevision () != targets[i].revision)
			return AOTargetCheck::RevisionChanged;
		if (ao[i].size () != (std::size_t)current[i]->GetNVertices ())
			return AOTargetCheck::SizeMismatch;
		for (const float v : ao[i])
			if (!(v >= 0.f && v <= 1.f))
				return AOTargetCheck::InvalidValue;
	}
	return AOTargetCheck::Ok;
}

// Verifie puis applique. Rien n'est ecrit si la verification echoue ; si une
// ecriture echouait malgre tout, celles deja faites sont effacees, pour que le
// modele ne garde jamais une AO partielle.
inline AOTargetCheck ApplyAOTargets (const std::vector<AOTarget>& targets,
                                     std::vector<std::vector<float>>& ao,
                                     const std::vector<Mesh*>& current,
                                     bool cancelRequested)
{
	const AOTargetCheck check = CheckAOTargets (targets, ao, current, cancelRequested);
	if (check != AOTargetCheck::Ok)
		return check;
	for (std::size_t i = 0; i < current.size (); ++i)
		if (current[i]->SetVertexAmbientOcclusion (std::move (ao[i])) != 0)
		{
			for (std::size_t j = 0; j < i; ++j)
				current[j]->SetVertexAmbientOcclusion ({});
			return AOTargetCheck::InvalidValue;
		}
	return AOTargetCheck::Ok;
}

} // namespace sinaia
