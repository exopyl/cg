#pragma once

#include <string>
#include <vector>

#include <cgarchi/architecture_gothic.h>   // GothicBuildReport
#include <cgarchi/shape_grammar_core.h>    // GrammarParameters
#include <cgarchi/shape_grammar_rose.h>    // RoseDerivationContext
#include "parameterized_shapes.h"          // ParameterizedMesh

namespace cgarchi
{

// ---------------------------------------------------------------------------
// Rose gothique a roue (« Gothic Rose Window », shape.gothic.rose_window)
// ---------------------------------------------------------------------------
//
// Enveloppe dediee de la grammaire embarquee rose-roue/v2 (shape_grammar_rose.h,
// contrat : src/cgarchi/docs/rose_grammar_contract.md). Chaque reglage plat est
// un parametre de la grammaire, ecrit en texte au max_digits10 du double qui
// porte la valeur (GothicRoseGrammarParameters) ; `sortie` vaut toujours
// `maillage`.
//
//   Diameter      diametre        0,1 .. 600     defaut 9,6
//   Count         n               3 .. 48        defaut 12
//   Phase         phase           Void on axis (vide_sur_axe), Member on axis (rayon_sur_axe)
//   Head          tete            Round (plein_cintre), Pointed (brisee), Trefoil (trilobee)
//   Eye ratio     oeil            0 .. 0,45      defaut 0,1
//   Member width  membre          0,001 .. 0,08  defaut 0,019
//   Extrusion     epaisseur       0,01 .. 10     defaut 0,3
//
// Chaque borne, convertie en double, est dans le domaine du parametre de la
// grammaire. Le maillage est dans l'unite du diametre : pierre extrudee de
// z = 0 a z = Extrusion, plan XY, +Y vertical.
//
// Le produit des bornes admet des combinaisons hors du domaine faisable du
// compartiment (C2 : sin(180/n) > membre / (2 (oeil + membre)), naissance de la
// tete au-dessus du fond) : Regenerate rend alors un maillage VIDE et
// LastError () nomme l'erreur du rapport. Une exception de la derivation
// (std::exception) est rapportee de meme, en construction_failed
// « exception : ... ». Une pierre extrudee malgre une region invalide
// (MeshNotStrict) garde son maillage ; Report () la porte, et Warnings () aussi.
// Regenerate remet a zero LastError, Warnings et Layers avant de deriver.
class ParameterizedGothicRose : public ParameterizedMesh
{
public:
	struct Settings
	{
		float diameter  = 9.6f;
		int   count     = 12;
		int   phase     = 0;   // 0 : vide_sur_axe, 1 : rayon_sur_axe
		int   head      = 0;   // 0 : plein_cintre, 1 : brisee, 2 : trilobee
		float eye       = 0.1f;
		float member    = 0.019f;
		float extrusion = 0.3f;
	};

	static constexpr float kDiameterMin = 0.1f, kDiameterMax = 600.f;
	static constexpr int   kCountMin = 3, kCountMax = 48;
	static constexpr float kEyeMin = 0.f, kEyeMax = 0.45f;
	static constexpr float kMemberMin = 0.001f, kMemberMax = 0.08f;
	static constexpr float kExtrusionMin = 0.01f, kExtrusionMax = 10.f;

	ParameterizedGothicRose ();
	std::vector<Parameter> GetParameters () override;
	void Regenerate () override;
	std::string GetName () const override { return "Gothic Rose Window"; }

	// Reglages courants. SetSettings les remplace sans regenerer ; Regenerate
	// les borne en place avant de deriver.
	const Settings &GetSettings () const { return m_settings; }
	void SetSettings (const Settings &settings) { m_settings = settings; }

	// Erreur de la derniere generation, « code (parametre) : message » ; vide
	// si elle a produit un maillage.
	const std::string &LastError () const { return m_lastError; }

	// Avertissements de la derniere generation (FeatureDropped, garde,
	// MeshNotStrict...), un par ligne ; vide s'il n'y en a pas.
	const std::string &Warnings () const { return m_warnings; }

	// Rapport et calques de la derniere derivation (repere canonique).
	const GothicBuildReport &Report () const { return m_layers.report; }
	const shape_grammar::RoseDerivationContext &Layers () const { return m_layers; }

protected:
	// Derivation de la grammaire : DeriveRose (params). Une classe derivee peut
	// la remplacer (autre grammaire, derivation instrumentee).
	virtual shape_grammar::RoseDerivation Derive (const shape_grammar::GrammarParameters &params) const;

private:
	Settings m_settings;
	shape_grammar::RoseDerivationContext m_layers;
	std::string m_lastError, m_warnings;
};

// Reglages bornes a leurs intervalles (Phase et Head a leurs choix).
void ClampGothicRoseSettings (ParameterizedGothicRose::Settings &settings);

// Parametres de rose-roue/v2 pour `settings` : chaque reel au max_digits10 du
// double qui porte le float, `sortie = maillage`.
shape_grammar::GrammarParameters GothicRoseGrammarParameters (const ParameterizedGothicRose::Settings &settings);

} // namespace cgarchi
