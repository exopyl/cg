#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include <cgarchi/romanesque_print.h>     // RomanesquePrintable
#include <cgarchi/shape_grammar_core.h>   // GrammarParameters
#include "parameterized_shapes.h"         // ParameterizedMesh, Mesh

namespace cgarchi
{

// ---------------------------------------------------------------------------
// Eglise gothique (« Gothic Church », shape.gothic.church)
// ---------------------------------------------------------------------------
//
// Enveloppe dediee de la grammaire embarquee gothic-church/v2 (shape_grammar_gothic.h ;
// conventions et domaines : src/cgarchi/docs/gothic_church_plan.md). Chaque reglage plat est un
// parametre de la grammaire, de meme domaine et de meme defaut :
//
//   Nave width               largeur      8,4 .. 14,7 m     defaut 12
//   Nave height ratio        elancement   1,5 .. 2,9        defaut 2       en largeurs de nef
//   Bays                     travees      3 .. 9            defaut 7
//   Bay length ratio         travee       0,39 .. 0,59      defaut 0,5     en largeurs
//   Aisle width ratio        basCote      0,37 .. 0,59      defaut 0,5     en largeurs
//   Arch pointedness         brisure      0,667 .. 1        defaut 0,667   rayon des doubleaux, en portees
//   Arcade pointedness       brisureArcades 0,667 .. 1      defaut 0,667   rayon des grandes arcades, en portees
//   Arcade springing level   chapiteau    0,24 .. 0,33      defaut 0,29    en hauteurs de nef
//   Triforium floor level    triforium    0,42 .. 0,57      defaut 0,48    en hauteurs
//   Clerestory sill level    appui        0,59 .. 0,68      defaut 0,66    en hauteurs
//   Clerestory sill slope height glacis   1,2 .. 1,7 m      defaut 1,2     du haut du triforium au bas du vitrage
//   Nave wall top level      arase        1,03 .. 1,12      defaut 1,09    en hauteurs
//   Aisle wall thickness     murBasCote   1 .. 1,3 m        defaut 1
//   Buttress projection      contrefort   1,4 .. 3 m        defaut 1,8
//   Flyer soffit level       teteArc      0,25 .. 0,8       defaut 0,5     de la naissance de la voute (0) a sa clef (1)
//   Flyer top level          teteRampant  0,5 .. 1,05       defaut 0,85    de meme
//   Flyer tiers              batteries    One (1), Two (2)
//   Lower flyer soffit level teteArcBas   -0,2 .. 0,4       defaut -0,17   de meme ; sans effet avec une batterie
//   Lower flyer top level    teteRampantBas 0,1 .. 0,7      defaut 0,23    de meme
//   Flyer slope              rampant      0,5 .. 0,71       defaut 0,625
//   Flyer pier ratio         culee        0,45 .. 0,95      defaut 0,49    en portees d'arc-boutant
//   Roof slope               comble       1,19 .. 2,15      defaut 1,6
//   Web rise                 bombement    0 .. 0,5 m        defaut 0,5     fleche de la ligne de clef
//   Web thickness            voutain      0,1 .. 0,2 m      defaut 0,12
//   Nave piers               piles        Four columns (cantonnee), One shaft (colonnette), Round (ronde)
//   West front               facade       Plain (nue), Gabled porch (pignon)
//   Lancets                  lancettes    By width (0), Two (2), Four (4), Single (1)
//   Glazing                  vitrages     Yes (oui), No (non) ; defaut No
//   Roof framing             charpente    Yes (oui), No (non)
//   Materials                materiaux    Yes (oui), No (non), Textured (textures)
//   Segments                 segments     16 .. 64          defaut 32
//
// Un reel est ecrit par ShortestFloatText (parameterized_tholos.h) : aux defauts, la derivation est celle de
// `cgarchi-cli grammar gothic-church/v2`, au bit pres. Le maillage est en metres : +X a l'est, +Y au nord, Z
// vertical, sol a z = 0.
//
// Le produit des bornes admet des combinaisons que la grammaire refuse (voute du bas-cote plus haute que le sol du
// triforium, triforium trop bas pour son arcature...) : Regenerate rend alors un maillage VIDE et LastError ()
// nomme le refus, « <categorie> (<parametre de la grammaire>) : <message> ». Une autre exception de la derivation est
// rapportee de meme, « exception : <message> ».
//
// L'export pour l'impression suit gothic_church_print.h : ce qu'il retire ou epaissit est dans RomanesqueDerivation::notes.
class ParameterizedGothicChurch : public ParameterizedMesh, public RomanesquePrintable
{
public:
	struct Settings
	{
		float naveWidth          = 12.f;
		float naveHeight         = 2.f;
		int   bays               = 7;
		float bayLength          = 0.5f;
		float aisleWidth         = 0.5f;
		float pointedness        = 0.667f;
		float arcadePointedness  = 0.667f;
		float arcadeSpringing    = 0.29f;
		float triforiumFloor     = 0.48f;
		float clerestorySill     = 0.66f;
		float sillSlope          = 1.2f;
		float wallTop            = 1.09f;
		float aisleWallThickness = 1.f;
		float buttressProjection = 1.8f;
		float flyerSoffit        = 0.5f;
		float flyerTop           = 0.85f;
		float lowerFlyerSoffit   = -0.17f;
		float lowerFlyerTop      = 0.23f;
		float flyerSlope         = 0.625f;
		float flyerPier          = 0.49f;
		float roofSlope          = 1.6f;
		float webRise            = 0.5f;
		float webThickness       = 0.12f;
		int   segments           = 32;
		int   flyerTiers         = 0;     // 0 : une batterie, 1 : deux
		int   piers              = 0;     // 0 : cantonnees, 1 : a une colonnette, 2 : rondes
		int   westFront          = 0;     // 0 : nue, 1 : a pignon
		int   lancets            = 0;     // 0 : selon la largeur, 1 : deux, 2 : quatre
		int   glazing            = 1;     // 0 : oui, 1 : non
		int   roofFraming        = 0;     // 0 : oui, 1 : non
		int   materials          = 0;     // 0 : oui, 1 : non, 2 : textures
	};

	// Reglage numerique : nom du parametre de la forme, nom dans la grammaire, membre et bornes.
	struct FloatRange { const char *name; const char *grammar; float Settings::*field; float min, max; };
	struct IntRange { const char *name; const char *grammar; int Settings::*field; int min, max; };
	// Reglage a choix : valeurs de la grammaire, dans l'ordre des choix.
	struct EnumRange { const char *name; const char *grammar; int Settings::*field; std::vector<std::string> choices, values; };
	static const std::vector<FloatRange> &FloatRanges ();
	static const std::vector<IntRange> &IntRanges ();
	static const std::vector<EnumRange> &EnumRanges ();

	ParameterizedGothicChurch ();
	std::vector<Parameter> GetParameters () override;
	void Regenerate () override;
	std::string GetName () const override { return "Gothic Church"; }
	RomanesqueDerivation DeriveForPrint (const PrintOptions &options) const override;

	// Reglages courants. SetSettings les remplace sans regenerer ; Regenerate les borne en place avant de deriver.
	const Settings &GetSettings () const { return m_settings; }
	void SetSettings (const Settings &settings) { m_settings = settings; }

	// Erreur de la derniere generation ; vide si elle a produit un maillage.
	const std::string &LastError () const { return m_lastError; }

	// Pieces emises par la derniere generation ; 0 si elle a echoue.
	std::size_t PieceCount () const { return m_pieces; }

private:
	Settings m_settings;
	std::string m_lastError;
	std::size_t m_pieces = 0;
};

// Reglages bornes a leurs intervalles ; un reel non fini est remis a son defaut.
void ClampGothicChurchSettings (ParameterizedGothicChurch::Settings &settings);

// Parametres de gothic-church/v2 pour `settings`, tous ecrits. Reels finis (ClampGothicChurchSettings).
shape_grammar::GrammarParameters GothicChurchGrammarParameters (const ParameterizedGothicChurch::Settings &settings);

} // namespace cgarchi
