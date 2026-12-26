#pragma once

#include <string>
#include <vector>

#include <cgarchi/parameterized_gothic_rose_base.h>

namespace cgarchi
{

// ---------------------------------------------------------------------------
// Rose gothique a zones (« Gothic Rose Zones », shape.gothic.rose_zones)
// ---------------------------------------------------------------------------
//
// Enveloppe dediee de la grammaire embarquee rose-zones/v2 (shape_grammar_rose.h,
// contrat : src/cgarchi/docs/rose_zones_contract.md) : oeil, zone interieure de
// `Inner count` compartiments, zone exterieure du double. Chaque reglage plat est
// un parametre de la grammaire, de meme defaut que lui, sauf Outer zone, qui en
// fixe deux ; un reel est ecrit au max_digits10 du double qui porte la valeur
// (GothicRoseZonesGrammarParameters) ;
// `n_ext` vaut toujours 2 n_int, et `sortie` toujours `maillage`.
//
//   Diameter      diametre        0,1 .. 600     defaut 9,6
//   Inner count   n_int           3 .. 24        defaut 12
//   Phase         phase           Void on axis (vide_sur_axe), Member on axis (rayon_sur_axe)
//   Head          tete            Round (plein_cintre), Pointed (brisee), Trefoil (trilobee),
//                                 Trefoil on jambs (trilobee_piedroits, defaut)
//   Lobe ratio    lobe            0,2 .. 0,5     defaut 0,35
//   Lobe spacing  recouvrement    0 .. 1,5       defaut 1,06
//   Eye ratio     oeil            0 .. 0,45      defaut 0,078
//   Eye ring      anneau_oeil     0,001 .. 0,08  defaut 0,024
//   Member width  colonnette      0,001 .. 0,08  defaut 0,0135
//   Inner crown   cle_interieure  0 .. 0,5       defaut 0,265
//   Outer zone    fond, ecoincons Offset, open spandrels (decale, ajoures, defaut),
//                                 Offset, blind spandrels (decale, aveugles),
//                                 Arc (arc, aveugles)
//   Arcature width arcature       0,001 .. 0,08  defaut 0,0255
//   Outer floor   fond_exterieur  0 .. 0,5       defaut 0,27
//   Border width  bord            0,001 .. 0,08  defaut 0,02
//   Extrusion     epaisseur       0,01 .. 10     defaut 0,3
//
// Lobe ratio et Lobe spacing n'agissent que sur la tete Trefoil on jambs ;
// Arcature width que sur une zone exterieure Offset ; Outer floor que sur Arc.
// Une tete trilobee trop etroite retombe sur le plein cintre, et des ecoincons
// ajoures trop petits restent aveugles : maillage garde, FeatureDropped dans
// Warnings ().
//
// Chaque borne, convertie en double, est dans le domaine du parametre de la
// grammaire. Le maillage est dans l'unite du diametre : pierre extrudee de
// z = 0 a z = Extrusion, plan XY, +Y vertical.
//
// Le produit des bornes admet des combinaisons que la grammaire (`require`) ou la
// bibliotheque refuse : maillage vide et LastError (), cf.
// ParameterizedGothicRoseBase.
class ParameterizedGothicRoseZones : public ParameterizedGothicRoseBase
{
public:
	struct Settings
	{
		float diameter      = 9.6f;
		int   innerCount    = 12;
		int   phase         = 0;   // 0 : vide_sur_axe, 1 : rayon_sur_axe
		int   head          = 3;   // 0 : plein_cintre, 1 : brisee, 2 : trilobee, 3 : trilobee_piedroits
		float lobe          = 0.35f;
		float lobeSpacing   = 1.06f;
		float eye           = 0.078f;
		float eyeRing       = 0.024f;
		float member        = 0.0135f;
		float innerCrown    = 0.265f;
		int   outerZone     = 0;   // 0 : decale et ajoures, 1 : decale et aveugles, 2 : arc et aveugles
		float arcatureWidth = 0.0255f;
		float outerFloor    = 0.27f;
		float borderWidth   = 0.02f;
		float extrusion     = 0.3f;
	};

	static constexpr float kDiameterMin = 0.1f, kDiameterMax = 600.f;
	static constexpr int   kInnerCountMin = 3, kInnerCountMax = 24;
	static constexpr float kLobeMin = 0.2f, kLobeMax = 0.5f;
	static constexpr float kLobeSpacingMin = 0.f, kLobeSpacingMax = 1.5f;
	static constexpr float kEyeMin = 0.f, kEyeMax = 0.45f;
	static constexpr float kInnerCrownMin = 0.f, kInnerCrownMax = 0.5f;
	static constexpr float kOuterFloorMin = 0.f, kOuterFloorMax = 0.5f;
	// Eye ring, Member width, Arcature width et Border width.
	static constexpr float kWidthMin = 0.001f, kWidthMax = 0.08f;
	static constexpr float kExtrusionMin = 0.01f, kExtrusionMax = 10.f;

	ParameterizedGothicRoseZones ();
	std::vector<Parameter> GetParameters () override;
	std::string GetName () const override { return "Gothic Rose Zones"; }

	// Reglages courants. SetSettings les remplace sans regenerer ; Regenerate
	// les borne en place avant de deriver.
	const Settings &GetSettings () const { return m_settings; }
	void SetSettings (const Settings &settings) { m_settings = settings; }

protected:
	void ClampSettings () override;
	shape_grammar::GrammarParameters DerivationParameters () const override;
	const char *GrammarId () const override { return "rose-zones/v2"; }
	// DeriveRose (RoseZonesGrammar (), params).
	shape_grammar::RoseDerivation Derive (const shape_grammar::GrammarParameters &params) const override;

private:
	Settings m_settings;
};

// Reglages bornes a leurs intervalles (Phase, Head et Outer zone a leurs choix).
void ClampGothicRoseZonesSettings (ParameterizedGothicRoseZones::Settings &settings);

// Parametres de rose-zones/v2 pour `settings` : chaque reel au max_digits10 du
// double qui porte le float, `n_ext = 2 n_int`, `sortie = maillage`.
shape_grammar::GrammarParameters GothicRoseZonesGrammarParameters (const ParameterizedGothicRoseZones::Settings &settings);

} // namespace cgarchi
