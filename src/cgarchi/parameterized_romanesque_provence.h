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
// Eglise romane de Provence a nef unique (« Romanesque Provencal Church », shape.romanesque.provence)
// ---------------------------------------------------------------------------
//
// Enveloppe dediee de la grammaire embarquee romanesque-provence/v2
// (shape_grammar_roman.h ; conventions : src/cgarchi/docs/romanesque_provence_implementation.md).
// Berceau sur doubleaux a ressauts, niches, contreforts, toit de tuiles pose sur la
// maconnerie, abside ronde au sol releve ; aux defauts, Saint-Gabriel pres de Tarascon.
// Chaque reglage plat est un parametre de la grammaire, de meme domaine et de meme defaut :
//
//   Nave width           largeur            4 .. 12 m      defaut 5,9
//   Bays                 travees            2 .. 6         defaut 3
//   Bay length           travee             3,5 .. 7 m     defaut 5,7
//   Vault springing      imposte            4 .. 14 m      defaut 8,6
//   Vault crown          clef               6 .. 18 m      defaut 12,1
//   Ridge height         faite              7 .. 20 m      defaut 12,8
//   Roof slope           pente              0,4 .. 0,6     defaut 0,532
//   Niche depth          niche              0 .. 1,6 m     defaut 0,75
//   Back wall thickness  murFond            0,5 .. 2 m     defaut 1,3
//   Niche width          largeurNiche       1,5 .. 6 m     defaut 3,8
//   Niche springing      imposteNiche       2 .. 10 m      defaut 5,6
//   Pilaster projection  pilastre           0,1 .. 0,9 m   defaut 0,65
//   Rib half-width       demiDoubleau       0,2 .. 0,7 m   defaut 0,5
//   Buttress projection  contrefort         0 .. 2,5 m     defaut 1,5
//   Buttress width       largeurContrefort  0,5 .. 2 m     defaut 1,3
//   Apse diameter        abside             2 .. 10 m      defaut 4,7
//   Apse height          hauteurAbside      2 .. 10 m      defaut 5,25
//   Sanctuary steps      marches            0 .. 6         defaut 5
//   Window width         fenetre            0,2 .. 1,2 m   defaut 0,5
//   Window ratio         elancement         1,5 .. 5       defaut 3,6
//   Segments             segments           32 .. 512      defaut 96
//   Facade               facade             Saint-Gabriel (saintGabriel, defaut), Plain (nue)
//   Door leaves          vantaux            Open (ouverts, defaut), Closed (fermes), None (non)
//   Glazing              vitrages           Yes (oui), No (non, defaut)
//   Materials            materiaux          Yes (oui, defaut), No (non), Textured (textures)
//
// Niche depth = 0 : murs lisses, dont Back wall thickness est toute l'epaisseur ; Niche width est
// alors sans effet, et Niche springing ne regle plus que les fenetres. Buttress projection = 0 :
// aucun contrefort, Buttress width sans effet.
//
// Facade = Saint-Gabriel : deux arcs, portail a colonnes et fronton, oculus a anneaux, trois marches, aux
// fractions de la largeur du modele ; refusee sur un edifice trop petit. Plain : mur nu a portail et oculus.
//
// Materials et l'ecriture des reels : comme ParameterizedRomanesqueVaulted. Le maillage est en
// metres : +X a l'est, +Y au nord, Z vertical, sol de la nef a z = 0.
//
// Le produit des bornes admet des combinaisons que la grammaire refuse (clef sous le plein
// cintre, voute trop pres de la tuile...) : Regenerate rend alors un maillage VIDE et
// LastError () nomme le refus, « <categorie> (<sujet>) : <message> ». Une autre exception de
// la derivation est rapportee de meme, « exception : <message> ».
class ParameterizedRomanesqueProvence : public ParameterizedMesh, public RomanesquePrintable
{
public:
	struct Settings
	{
		float naveWidth          = 5.9f;
		int   bays               = 3;
		float bayLength          = 5.7f;
		float vaultSpringing     = 8.6f;
		float vaultCrown         = 12.1f;
		float ridgeHeight        = 12.8f;
		float roofSlope          = 0.532f;
		float nicheDepth         = 0.75f;
		float backWallThickness  = 1.3f;
		float nicheWidth         = 3.8f;
		float nicheSpringing     = 5.6f;
		float pilasterProjection = 0.65f;
		float ribHalfWidth       = 0.5f;
		float buttressProjection = 1.5f;
		float buttressWidth      = 1.3f;
		float apseDiameter       = 4.7f;
		float apseHeight         = 5.25f;
		int   sanctuarySteps     = 5;
		float windowWidth        = 0.5f;
		float windowRatio        = 3.6f;
		int   facade             = 0;     // 0 : Saint-Gabriel, 1 : nue
		int   doorLeaves         = 0;     // 0 : ouverts, 1 : fermes, 2 : non
		int   glazing            = 1;     // 0 : oui, 1 : non
		int   segments           = 96;
		int   materials          = 0;     // 0 : oui, 1 : non, 2 : textures
	};

	// Reglage numerique : nom du parametre de la forme, nom dans la grammaire,
	// membre et bornes.
	struct FloatRange { const char *name; const char *grammar; float Settings::*field; float min, max; };
	struct IntRange { const char *name; const char *grammar; int Settings::*field; int min, max; };
	static const std::vector<FloatRange> &FloatRanges ();
	static const std::vector<IntRange> &IntRanges ();

	ParameterizedRomanesqueProvence ();
	std::vector<Parameter> GetParameters () override;
	void Regenerate () override;
	std::string GetName () const override { return "Romanesque Provencal Church"; }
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
void ClampRomanesqueProvenceSettings (ParameterizedRomanesqueProvence::Settings &settings);

// Parametres de romanesque-provence/v2 pour `settings`, tous ecrits. Reels finis
// (ClampRomanesqueProvenceSettings).
shape_grammar::GrammarParameters RomanesqueProvenceGrammarParameters (const ParameterizedRomanesqueProvence::Settings &settings);

} // namespace cgarchi
