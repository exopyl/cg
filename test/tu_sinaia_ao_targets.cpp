#include <gtest/gtest.h>

#include "../sinaia/AmbientOcclusionTargets.h"
#include "../src/cgmesh/mesh.h"

#include <limits>
#include <vector>

// ============================================================================
//  sinaia::ApplyAOTargets : application TOUT OU RIEN d'un calcul d'AO
// ============================================================================
//
// La regle que MyGLCanvas::OnAmbientOcclusionFinished applique sur le fil UI.
// Chaque refus est verifie AVEC son effet : aucun maillage ne recoit d'AO.
//
// ============================================================================

namespace {

void MakeTriangle (Mesh &m, float z = 0.f)
{
	m.Init (3, 1);
	m.SetVertex (0, 0.f, 0.f, z);
	m.SetVertex (1, 1.f, 0.f, z);
	m.SetVertex (2, 0.f, 1.f, z);
	m.FaceAt (0)->SetTriangle (0, 1, 2);
}

struct Scene
{
	Mesh a, b;
	std::vector<sinaia::AOTarget>    targets;
	std::vector<std::vector<float>>  ao;
	std::vector<Mesh*>               current;

	Scene ()
	{
		MakeTriangle (a, 0.f);
		MakeTriangle (b, 1.f);
		targets = { { &a, a.GetRevision () }, { &b, b.GetRevision () } };
		ao      = { { 0.1f, 0.2f, 0.3f }, { 0.4f, 0.5f, 0.6f } };
		current = { &a, &b };
	}

	bool NothingApplied () const
	{
		return a.GetVertexAmbientOcclusion ().empty () && b.GetVertexAmbientOcclusion ().empty ();
	}
};

} // namespace

TEST (TEST_sinaia_ao_targets, an_unchanged_model_receives_every_array)
{
	Scene s;
	EXPECT_EQ (sinaia::ApplyAOTargets (s.targets, s.ao, s.current, false), sinaia::AOTargetCheck::Ok);
	EXPECT_TRUE (s.a.IsVertexAmbientOcclusionValid ());
	EXPECT_TRUE (s.b.IsVertexAmbientOcclusionValid ());
	EXPECT_EQ (s.b.GetVertexAmbientOcclusion (), (std::vector<float> { 0.4f, 0.5f, 0.6f }));
}

TEST (TEST_sinaia_ao_targets, a_cancel_accepted_after_the_end_applies_nothing)
{
	// Le calcul a fini et son resultat est valide ; l'annulation est arrivee
	// avant le traitement du rappel. Elle l'emporte.
	Scene s;
	EXPECT_EQ (sinaia::ApplyAOTargets (s.targets, s.ao, s.current, true),
	           sinaia::AOTargetCheck::Cancelled);
	EXPECT_TRUE (s.NothingApplied ());
}

TEST (TEST_sinaia_ao_targets, an_edited_mesh_refuses_the_whole_model)
{
	Scene s;
	s.b.FaceAt (0)->SetTriangle (0, 2, 1);   // edition de b pendant le calcul
	EXPECT_EQ (sinaia::ApplyAOTargets (s.targets, s.ao, s.current, false),
	           sinaia::AOTargetCheck::RevisionChanged);
	EXPECT_TRUE (s.NothingApplied ()) << "a, intact, ne recoit rien non plus";
}

TEST (TEST_sinaia_ao_targets, a_new_mesh_at_a_reused_address_is_refused)
{
	// Meme adresse, meme geometrie, mais maillage NEUF : Init tire une revision
	// nouvelle du compteur global.
	Scene s;
	MakeTriangle (s.a, 0.f);
	EXPECT_EQ (s.current[0], s.targets[0].mesh);
	EXPECT_EQ (sinaia::ApplyAOTargets (s.targets, s.ao, s.current, false),
	           sinaia::AOTargetCheck::RevisionChanged);
	EXPECT_TRUE (s.NothingApplied ());
}

TEST (TEST_sinaia_ao_targets, a_wrongly_sized_array_is_refused)
{
	Scene s;
	s.ao[1].push_back (0.7f);
	EXPECT_EQ (sinaia::ApplyAOTargets (s.targets, s.ao, s.current, false),
	           sinaia::AOTargetCheck::SizeMismatch);
	EXPECT_TRUE (s.NothingApplied ());
}

TEST (TEST_sinaia_ao_targets, an_invalid_value_is_refused_before_any_write)
{
	// Le premier tableau est valide, le second non : sans validation prealable,
	// a serait ecrit avant que b ne soit refuse.
	Scene s;
	s.ao[1][2] = std::numeric_limits<float>::quiet_NaN ();
	EXPECT_EQ (sinaia::ApplyAOTargets (s.targets, s.ao, s.current, false),
	           sinaia::AOTargetCheck::InvalidValue);
	EXPECT_TRUE (s.NothingApplied ());
}

TEST (TEST_sinaia_ao_targets, a_changed_composition_is_refused)
{
	{
		Scene s;
		Mesh added;
		MakeTriangle (added, 2.f);
		s.current.push_back (&added);   // maillage ajoute au modele pendant le calcul
		EXPECT_EQ (sinaia::ApplyAOTargets (s.targets, s.ao, s.current, false),
		           sinaia::AOTargetCheck::CompositionChanged) << "ajout";
		EXPECT_TRUE (s.NothingApplied ());
		EXPECT_TRUE (added.GetVertexAmbientOcclusion ().empty ());
	}
	{
		Scene s;
		s.current.pop_back ();
		EXPECT_EQ (sinaia::ApplyAOTargets (s.targets, s.ao, s.current, false),
		           sinaia::AOTargetCheck::CompositionChanged) << "retrait";
		EXPECT_TRUE (s.NothingApplied ());
	}
	{
		Scene s;
		std::swap (s.current[0], s.current[1]);
		EXPECT_EQ (sinaia::ApplyAOTargets (s.targets, s.ao, s.current, false),
		           sinaia::AOTargetCheck::CompositionChanged) << "ordre";
		EXPECT_TRUE (s.NothingApplied ());
	}
	{
		Scene s;
		s.current.clear ();
		EXPECT_EQ (sinaia::ApplyAOTargets (s.targets, s.ao, s.current, false),
		           sinaia::AOTargetCheck::CompositionChanged) << "modele disparu";
	}
}

TEST (TEST_sinaia_ao_targets, the_check_alone_writes_nothing)
{
	Scene s;
	EXPECT_EQ (sinaia::CheckAOTargets (s.targets, s.ao, s.current, false), sinaia::AOTargetCheck::Ok);
	EXPECT_TRUE (s.NothingApplied ());
}
