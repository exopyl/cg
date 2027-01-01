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
// Eglise romane a trois nefs voutees (« Romanesque Vaulted Church », shape.romanesque.vaulted)
// ---------------------------------------------------------------------------
//
// Enveloppe dediee de la grammaire embarquee romanesque-vaulted/v2
// (shape_grammar_roman.h ; conventions : src/cgarchi/docs/
// romanesque_vaulted_implementation.md, romanesque_vaulted_finishes_belfry.md et romanesque_vaulted_extensions.md). Berceau central, bas-cotes en demi-berceaux ou en voutes d'aretes, nef sans
// fenetres hautes, toit unique a deux versants, une abside, deux absidioles et une tour a l'ouest en option : le type poitevin. Chaque reglage plat
// est un parametre de la grammaire, de meme domaine et de meme defaut :
//
//   Nave width           largeur          3 .. 10 m     defaut 5
//   Aisle width          basCote          1,5 .. 6 m    defaut 3,1
//   Bay length           travee           2,5 .. 8 m    defaut 4,6
//   Bays                 travees          2 .. 12       defaut 5
//   Wall thickness       epaisseur        0,6 .. 2 m    defaut 1
//   Outer wall height    hauteur          5 .. 20 m     defaut 11,8
//   Roof slope           pente            0,3 .. 1,2    defaut 0,72
//   Vault springing      naissance        4 .. 18 m     defaut 12,6
//   Vault pointedness    brisure          0,5 .. 1      defaut 0,71 ; 0,5 : plein cintre ; 1 : tiers-point
//   Aisle vaults         voutesBasCotes   Half-barrel (demiBerceaux), Groin (aretes), Groin with ribs (aretesDoubleaux)
//   Rib projection       doubleau         0,1 .. 0,5 m  defaut 0,25
//   Pier width           pile             0,6 .. 2,5 m  defaut 1,1
//   Arcade springing     arcade           2 .. 15 m     defaut 9,6
//   Arcade pointedness   brisureArcades   0,5 .. 1      defaut 0,5 ; comme Vault pointedness
//   Impost projection    imposte          0 .. 0,3 m    defaut 0,08 ; 0 : aucun
//   Column diameter      colonne          0,2 .. 0,6 m  defaut 0,4
//   Apse diameter        abside           2 .. 9 m      defaut 4,6
//   Apse height          hauteurAbside    2 .. 14 m     defaut 8,4
//   Apse windows         fenetresAbside   0 .. 3        defaut 3
//   Aisle apses          absidioles       Yes (oui), No (non) ; defaut No
//   Aisle apse diameter  absidiole        1,2 .. 4 m    defaut 2,4
//   Aisle apse height    hauteurAbsidioles 2 .. 12 m    defaut 6,6 ; naissance de leur voute
//   Window width         fenetre          0,15 .. 2 m   defaut 0,8
//   Window ratio         elancement       1 .. 5        defaut 3
//   Window splay         ebrasement       1 .. 2,5      defaut 1,7
//   Window pointedness   brisureFenetres  0,5 .. 1      defaut 0,5 ; toutes les fenetres
//   Aisle window sill    appui            0,5 .. 15 m   defaut 5,6
//   Facade window sill   appuiFacade      2 .. 16 m     defaut 8,4
//   Portal width         portail          0,8 .. 4 m    defaut 2
//   Portal orders        ressauts         0 .. 3        defaut 2
//   Portal pointedness   brisurePortail   0,5 .. 1      defaut 0,5
//   Buttress projection  saillie          0 .. 1,5 m    defaut 0,6 ; 0 : aucun
//   Belfry               clocher          None (aucun), Tower (tour)
//   Spire                fleche           Cone (cone), Pyramid roof (pavillon)
//   Bell openings        baies            1 .. 3        defaut 2 ; par face
//   Bell opening width   baie             0,3 .. 2 m    defaut 1,4
//   Belfry width         largeurClocher   0 .. 12 m     defaut 0 (murs dans le prolongement de ceux de la nef)
//   Bells                cloches          Yes (oui), No (non)
//   Cornices             corniche         Yes (oui), No (non), Arches (arceaux)
//   Facade               facade           Plain (nue), Poitevin (poitevine) ; defaut Poitevin
//   Opening surrounds    encadrements     Yes (oui), No (non) ; autour des fenetres
//   Door leaves          vantaux          Open (ouverts), Closed (fermes), None (non)
//   Glazing              vitrages         Yes (oui), No (non)
//   Segments             segments         32 .. 512     defaut 96
//   Materials            materiaux        Yes (oui), No (non), Textured (textures)
//
// Une saillie (Impost, Buttress projection) entre 0 et 0,01 m est portee a 0,01 m, minimum de la grammaire.
//
// Aisle width regle aussi la hauteur des bas-cotes : leur demi-berceau, un quart de cercle, monte d'autant
// et finit a Vault springing. Aisle vaults = Groin : un berceau par bas-cote, penetre d'une lunette de meme rayon par travee, sans
// arceau, ni colonne, ni dosseret ; Groin with ribs : les memes voutes, un doubleau sur deux colonnes entre deux travees. Leur clef
// est aussi haute que le toit le permet, au plus a Vault springing ; un bas-cote plus large que la travee est refuse.
// Vault pointedness ne touche que les voutes. Arcade, Window et Portal pointedness
// brisent les grandes arcades, les fenetres et le portail sans changer la hauteur des baies, du seuil a la clef, ni la naissance
// des arcades, dont la clef monte. L'arc triomphal et les baies de cloches restent en plein cintre.
//
// Belfry = Tower : tour carree hors oeuvre, dans l'axe, devant la facade. Elle en prend le portail et la fenetre, et tient
// lieu de ses deux contreforts du milieu ; la nef n'a plus de jour a l'ouest. Sous Spire = Cone, une dalle, un cone de pierre et
// quatre pinacles ; Pyramid roof, un toit de tuiles a quatre pans. Spire, Bell openings, Bell opening width, Belfry width et
// Bells sont sans effet si Belfry = None.
//
// Aisle apses = Yes : une absidiole au bout de chaque bas-cote, ouverte par un arc, avec une fenetre aux cotes des autres si Apse
// windows n'est pas nul ; elle remplace la fenetre est du bas-cote. Aisle apse diameter et height sont sans effet sinon.
//
// Cornices = Arches : aux bas-cotes, de petits pleins cintres entre des corbeaux en tetes epannelees, sous la tablette ; les modillons faute
// de place. L'abside et les absidioles gardent leurs modillons.
//
// Facade = Poitevin : deux registres d'arcatures sur colonnettes, des bandeaux, et un portail a colonnettes, imposte et archivoltes ;
// sous Belfry = Tower, leur milieu est sur la tour. Un registre ou un bandeau sans place est omis, aucun reglage n'est refuse.
//
// Les pieces de Facade, Cornices, Opening surrounds, Door leaves, Glazing et Bells suivent toutes les autres, sans les changer. Celles des
// absidioles, finitions comprises, viennent a leur suite. Une piece qui rencontrerait une baie, un toit ou une autre piece est
// omise ; des vantaux ouverts aussi, s'ils n'ont pas la place de pivoter.
//
// Materials = Yes : chaque face porte l'un des materiaux de
// romanesque_materials.h, en couleur unie. No : aucun materiau, modele uni.
// Textured : ceux de Yes, sur la meme geometrie, avec des coordonnees de texture
// (romanesque_uv.h) et les images enregistrees par RegisterMatterImages ; sans elles, les
// couleurs unies. Le volume est toujours le meme ; de Yes ou Textured a No,
// trois parements sont decoupes autrement (les murs de nef et le mur est).
//
// Un reel est ecrit par ShortestFloatText (parameterized_tholos.h) : aux defauts,
// la derivation est celle de `cgarchi-cli grammar romanesque-vaulted/v2`, au bit
// pres. Le maillage est en metres : +X a l'est, +Y au nord, Z vertical, sol a z = 0.
//
// Le produit des bornes admet des combinaisons que la grammaire refuse (toit trop bas pour les voutes,
// abside plus large que la nef...) : Regenerate rend
// alors un maillage VIDE et LastError () nomme le refus, « <categorie> (<sujet>)
// : <message> ». Une autre exception de la derivation est rapportee de meme,
// « exception : <message> ».
class ParameterizedRomanesqueVaulted : public ParameterizedMesh, public RomanesquePrintable
{
public:
	struct Settings
	{
		float naveWidth          = 5.f;
		float aisleWidth         = 3.1f;
		float bayLength          = 4.6f;
		int   bays               = 5;
		float wallThickness      = 1.f;
		float outerWallHeight    = 11.8f;
		float roofSlope          = 0.72f;
		float vaultSpringing     = 12.6f;
		float vaultPointedness   = 0.71f;
		int   aisleVaults        = 0;     // 0 : demi-berceaux, 1 : aretes, 2 : aretes et doubleaux
		float ribProjection      = 0.25f;
		float pierWidth          = 1.1f;
		float arcadeSpringing    = 9.6f;
		float arcadePointedness  = 0.5f;
		float impostProjection   = 0.08f;
		float columnDiameter     = 0.4f;
		float apseDiameter       = 4.6f;
		float apseHeight         = 8.4f;
		int   apseWindows        = 3;
		int   aisleApses         = 1;     // 0 : oui, 1 : non
		float aisleApseDiameter  = 2.4f;
		float aisleApseHeight    = 6.6f;
		float windowWidth        = 0.8f;
		float windowRatio        = 3.f;
		float windowSplay        = 1.7f;
		float windowPointedness  = 0.5f;
		float aisleWindowSill    = 5.6f;
		float facadeWindowSill   = 8.4f;
		float portalWidth        = 2.f;
		int   portalOrders       = 2;
		float portalPointedness  = 0.5f;
		float buttressProjection = 0.6f;
		int   belfry             = 0;     // 0 : aucun, 1 : tour
		int   spire              = 0;     // 0 : cone, 1 : pavillon
		int   bellOpenings       = 2;
		float bellOpeningWidth   = 1.4f;
		float belfryWidth        = 0.f;   // 0 : deduite de la nef
		int   bells              = 0;     // 0 : oui, 1 : non
		int   cornices           = 0;     // 0 : oui, 1 : non, 2 : arceaux
		int   facade             = 1;     // 0 : nue, 1 : poitevine
		int   openingSurrounds   = 0;     // 0 : oui, 1 : non
		int   doorLeaves         = 0;     // 0 : ouverts, 1 : fermes, 2 : non
		int   glazing            = 0;     // 0 : oui, 1 : non
		int   segments           = 96;
		int   materials          = 0;     // 0 : oui, 1 : non, 2 : textures
	};

	// Reglage numerique : nom du parametre de la forme, nom dans la grammaire,
	// membre et bornes.
	struct FloatRange { const char *name; const char *grammar; float Settings::*field; float min, max; };
	struct IntRange { const char *name; const char *grammar; int Settings::*field; int min, max; };
	static const std::vector<FloatRange> &FloatRanges ();
	static const std::vector<IntRange> &IntRanges ();

	ParameterizedRomanesqueVaulted ();
	std::vector<Parameter> GetParameters () override;
	void Regenerate () override;
	std::string GetName () const override { return "Romanesque Vaulted Church"; }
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
void ClampRomanesqueVaultedSettings (ParameterizedRomanesqueVaulted::Settings &settings);

// Parametres de romanesque-vaulted/v2 pour `settings`, tous ecrits. Reels finis
// (ClampRomanesqueVaultedSettings).
shape_grammar::GrammarParameters RomanesqueVaultedGrammarParameters (const ParameterizedRomanesqueVaulted::Settings &settings);

} // namespace cgarchi
