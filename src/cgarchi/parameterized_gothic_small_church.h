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
// Petite eglise gothique d'Ile-de-France (« Gothic Small Church », shape.gothic.small_church)
// ---------------------------------------------------------------------------
//
// Enveloppe dediee de la grammaire embarquee gothic-small-church/v2
// (shape_grammar_gothic.h ; conventions : src/cgarchi/docs/gothic_small_church_implementation.md).
// Nef a piles rondes et voutes sexpartites, triforium a passage, murs boutants caches sous les appentis,
// abside a cinq pans ; aux defauts, Nesles-la-Vallee.
// Chaque reglage plat est un parametre de la grammaire, de meme domaine et de meme defaut :
//
//   Nave width           largeur       5 .. 9 m       defaut 5,9    d'axe en axe des piles
//   Aisle width          basCote       2,5 .. 5 m     defaut 3,5    de l'axe des piles au mur
//   Bays                 travees       2 .. 6         defaut 4
//   Bay length           travee        3,5 .. 9 m     defaut 4,5
//   Choir length         choeur        3,5 .. 9 m     defaut 6,4
//   Vault crown          hauteur       9 .. 16 m      defaut 11,6   sous les doubleaux
//   Vault springing      naissance     5 .. 12 m      defaut 8,2
//   Arcade springing     tailloir      2 .. 5 m       defaut 3,2
//   Triforium floor      solTriforium  4,5 .. 9 m     defaut 5,6
//   Triforium            triforium     Twin arches (jumele, defaut), None (non)
//   Pier diameter        fut           0,5 .. 1,1 m   defaut 0,65
//   Wall thickness       epaisseur     0,7 .. 1,2 m   defaut 0,85
//   Buttress projection  contrefort    0,4 .. 1,5 m   defaut 0,85
//   Roof slope           comble        0,4 .. 1,2     defaut 0,58
//   Door leaves          vantaux       Open (ouverts, defaut), Closed (fermes), None (non)
//   Glazing              vitrages      Yes (oui), No (non, defaut)
//   Roof framing         charpente     Yes (oui, defaut), No (non)
//   Segments             segments      16 .. 64       defaut 32
//   Materials            materiaux     Yes (oui, defaut), No (non), Textured (textures)
//
// Materials et l'ecriture des reels : comme ParameterizedRomanesqueVaulted. Le maillage est en
// metres : +X a l'est, +Y au nord, Z vertical, sol a z = 0, x = 0 a la premiere ligne de piles.
//
// Le produit des bornes admet des combinaisons que la grammaire refuse (voute sous le plein cintre,
// grandes arcades plus hautes que le triforium...) : Regenerate rend alors un maillage VIDE et
// LastError () nomme le refus, « <categorie> (<sujet>) : <message> ». Une autre exception de
// la derivation est rapportee de meme, « exception : <message> ».
//
// Piece imprimee : sans vitrages ni charpente, trop minces ; elle prend le relief des tuiles, et refuse celui des pierres.
class ParameterizedGothicSmallChurch : public ParameterizedMesh, public RomanesquePrintable
{
public:
	struct Settings
	{
		float naveWidth          = 5.9f;
		float aisleWidth         = 3.5f;
		int   bays               = 4;
		float bayLength          = 4.5f;
		float choirLength        = 6.4f;
		float vaultCrown         = 11.6f;
		float vaultSpringing     = 8.2f;
		float arcadeSpringing    = 3.2f;
		float triforiumFloor     = 5.6f;
		int   triforium          = 0;     // 0 : arcs jumeles, 1 : non
		float pierDiameter       = 0.65f;
		float wallThickness      = 0.85f;
		float buttressProjection = 0.85f;
		float roofSlope          = 0.58f;
		int   doorLeaves         = 0;     // 0 : ouverts, 1 : fermes, 2 : non
		int   glazing            = 1;     // 0 : oui, 1 : non
		int   timbers            = 0;     // 0 : oui, 1 : non
		int   segments           = 32;
		int   materials          = 0;     // 0 : oui, 1 : non, 2 : textures
	};

	// Reglage numerique : nom du parametre de la forme, nom dans la grammaire,
	// membre et bornes.
	struct FloatRange { const char *name; const char *grammar; float Settings::*field; float min, max; };
	struct IntRange { const char *name; const char *grammar; int Settings::*field; int min, max; };
	static const std::vector<FloatRange> &FloatRanges ();
	static const std::vector<IntRange> &IntRanges ();

	ParameterizedGothicSmallChurch ();
	std::vector<Parameter> GetParameters () override;
	void Regenerate () override;
	std::string GetName () const override { return "Gothic Small Church"; }
	RomanesqueDerivation DeriveForPrint (const PrintOptions &options) const override;

	// Reglages courants. SetSettings les remplace sans regenerer ; Regenerate
	// les borne en place avant de deriver.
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
void ClampGothicSmallChurchSettings (ParameterizedGothicSmallChurch::Settings &settings);

// Parametres de gothic-small-church/v2 pour `settings`, tous ecrits. Reels finis
// (ClampGothicSmallChurchSettings).
shape_grammar::GrammarParameters GothicSmallChurchGrammarParameters (const ParameterizedGothicSmallChurch::Settings &settings);

// Derivation de la piece imprimee : `vitrages` et `charpente` y sont `non` ; `notes` le dit de ceux qui etaient demandes.
RomanesqueDerivation DeriveGothicSmallChurchForPrint (shape_grammar::GrammarParameters params, const PrintOptions &options);

} // namespace cgarchi
