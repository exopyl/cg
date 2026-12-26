#pragma once

#include <string>
#include <vector>

#include <cgarchi/parameterized_gothic_rose_base.h>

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
// tete au-dessus du fond) : maillage vide et LastError (), cf.
// ParameterizedGothicRoseBase.
class ParameterizedGothicRose : public ParameterizedGothicRoseBase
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
	std::string GetName () const override { return "Gothic Rose Window"; }

	// Reglages courants. SetSettings les remplace sans regenerer ; Regenerate
	// les borne en place avant de deriver.
	const Settings &GetSettings () const { return m_settings; }
	void SetSettings (const Settings &settings) { m_settings = settings; }

protected:
	void ClampSettings () override;
	shape_grammar::GrammarParameters DerivationParameters () const override;
	const char *GrammarId () const override { return "rose-roue/v2"; }
	// DeriveRose (params).
	shape_grammar::RoseDerivation Derive (const shape_grammar::GrammarParameters &params) const override;

private:
	Settings m_settings;
};

// Reglages bornes a leurs intervalles (Phase et Head a leurs choix).
void ClampGothicRoseSettings (ParameterizedGothicRose::Settings &settings);

// Parametres de rose-roue/v2 pour `settings` : chaque reel au max_digits10 du
// double qui porte le float, `sortie = maillage`.
shape_grammar::GrammarParameters GothicRoseGrammarParameters (const ParameterizedGothicRose::Settings &settings);

} // namespace cgarchi
