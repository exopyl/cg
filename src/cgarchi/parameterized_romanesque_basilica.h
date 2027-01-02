#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include <cgarchi/romanesque_print.h>     // RomanesquePrintable
#include <cgarchi/shape_grammar_core.h>   // GrammarParameters
#include "parameterized_shapes.h"         // ParameterizedMesh, Mesh

namespace cgarchi
{

// ---------------------------------------------------------------------------
// Basilique romane charpentee (« Romanesque Basilica », shape.romanesque.basilica)
// ---------------------------------------------------------------------------
//
// Enveloppe dediee de la grammaire embarquee romanesque-basilica/v2
// (shape_grammar_roman.h ; conventions : src/cgarchi/docs/
// romanesque_basilica_implementation.md). Chaque reglage plat est un parametre de
// la grammaire, de meme domaine et de meme defaut :
//
//   Nave width           largeur          4 .. 14 m     defaut 9
//   Aisle width          basCote          1,5 .. 8 m    defaut 4,2
//   Bay length           travee           2 .. 8 m      defaut 5,2
//   Bays                 travees          2 .. 12       defaut 5
//   Pier width           pile             0,5 .. 3 m    defaut 1,1
//   Wall thickness       epaisseur        0,5 .. 2 m    defaut 0,9
//   Nave wall height     hauteur          6 .. 25 m     defaut 16,5
//   Aisle wall height    hauteurBasCote   3 .. 14 m     defaut 6,4
//   Roof slope           pente            0,2 .. 1,2    defaut 0,4
//   Aisle roof slope     penteBasCote     0 .. 1,2      defaut 0 : Roof slope ; sinon 0,2 au moins
//   Roof framing         charpente        Yes (oui), No (non)
//   Flat ceiling         plafond          Yes (oui), No (non) ; defaut No
//   Ridge tiles          faitieres        Yes (oui), No (non)
//   Cornices             corniche         Yes (oui), No (non) ; defaut No
//   String courses       bandeaux         Yes (oui), No (non) ; defaut No
//   Opening surrounds    encadrements     Yes (oui), No (non) ; defaut No
//   Quoins               chaines          Yes (oui), No (non) ; defaut No
//   Supports             supports         Piers (piles), Columns (colonnes) ; defaut Piers
//   Column diameter      colonne          0,3 .. 1,2 m  defaut 0,8 ; au pied du fut
//   Capital              chapiteau        Bell (corbeille), Cushion (cubique) ; defaut Bell
//   Capital height       hauteurChapiteau 0,3 .. 2 m    defaut 1 ; tailloir compris
//   Arcade springing     naissance        1 .. 10 m     defaut 3,85
//   Arcade stilting      surhaussement    0 .. 1 m      defaut 0
//   Arcade frames        cadres           Yes (oui), No (non) ; defaut No
//   Pilaster projection  dosseret         0 .. 0,5 m    defaut 0,15 ; 0 : aucun
//   Impost projection    imposte          0 .. 0,3 m    defaut 0,08 ; 0 : aucun
//   Apse diameter        abside           2 .. 12 m     defaut 7
//   Apse height          hauteurAbside    1,5 .. 14 m   defaut 6
//   Apse windows         fenetresAbside   0 .. 3        defaut 3
//   Transept             transept         Yes (oui), No (non) ; defaut No
//   Transept projection  bras             0,5 .. 10 m   defaut 4 ; au-dela des bas-cotes
//   Choir length         choeur           2 .. 12 m     defaut 6
//   Crossing springing   arcCroisee       3 .. 18 m     defaut 10
//   Crossing set-back    retraitCroisee   0,1 .. 0,6 m  defaut 0,2
//   Transept apses       absidiole        0 .. 5 m      defaut 0 : aucune ; sinon 1,5 au moins ; diametre
//   Transept windows     fenetresBras     Yes (oui), No (non) ; defaut Yes
//   Gable windows        fenetresPignon   0 .. 2        defaut 0
//   Lombard panels       panneaux         Yes (oui), No (non) ; defaut No
//   Aisle windows        fenetresBasCote  Yes (oui), No (non) ; defaut Yes
//   Window width         fenetre          0,15 .. 2 m   defaut 0,9
//   Window ratio         elancement       1 .. 4        defaut 3,2 ; fenetres hautes et de la facade
//   Lower window ratio   elancementBas    1 .. 4        defaut 2 ; bas-cotes et abside
//   Clerestory sill      appuiHaut        2 .. 20 m     defaut 10,9
//   Aisle window sill    appuiBasCote     0,5 .. 12 m   defaut 3,4
//   Window splay         ebrasement       1 .. 2,5      defaut 1,7
//   Portal width         portail          0,8 .. 4 m    defaut 2
//   Portal orders        ressauts         0 .. 3        defaut 2
//   Tympanum             tympan           Yes (oui), No (non) ; defaut No
//   Sanctuary steps      marches          0 .. 3        defaut 2 ; 0 : sol de plain-pied
//   Door leaves          vantaux          Open (ouverts), Closed (fermes), None (non) ; defaut None
//   Glazing              vitrages         Yes (oui), No (non) ; defaut No
//   Buttress projection  saillie          0 .. 1 m      defaut 0,3 ; 0 : aucun
//   Segments             segments         32 .. 512     defaut 96
//   Materials            materiaux        Yes (oui), No (non), Textured (textures)
//
// Une saillie (Pilaster, Impost, Buttress projection) entre 0 et 0,01 m est
// portee a 0,01 m, minimum de la grammaire ; de meme, Aisle roof slope entre 0 et 0,2 est portee a 0,2, et Transept apses
// entre 0 et 1,5 m a 1,5 m.
//
// Supports = Columns : colonnes rondes sous un tailloir carre, qui deborde de Impost projection, non nulle, le plus large du
// mur et de Pier width, plein laisse entre deux arcades ; une demi-pile a chaque bout de file. Pilaster projection est alors
// sans effet, comme Column diameter, Capital et Capital height avec Piers. Arcade frames : montants et bandeau autour des grandes
// arcades, vers la nef, omis avec des dosserets ou si les fenetres hautes sont trop basses. Flat ceiling : planches sous les
// entraits de la nef. Aisle windows = No : ni fenetre ni bandeau aux murs des bas-cotes, facade et mur est compris ; Aisle window
// sill est alors sans effet, et Lower window ratio ne regle que l'abside.
//
// Transept = Yes : entre la nef et l'abside, une croisee carree, du vide de la nef, ouverte par quatre arcs pareils, deux bras et un
// choeur sans bas-cotes, sous des toits de la hauteur de celui de la nef. Un plafond couvre alors la nef, la croisee, les bras et
// le choeur, quel que soit Flat ceiling. Arcade stilting vaut aussi pour les arcs de la croisee. Transept apses : une absidiole a
// l'est de chaque bras, a la hauteur des arcades. Transept windows : une fenetre haute a l'ouest de chaque bras ; Gable windows :
// fenetres de chaque pignon, a Aisle window sill. Lombard panels : panneau en retrait, borde de petits arcs, autour des premieres ; omis
// faute de place. Transept = No : les huit autres reglages sont sans effet.
//
// Roof framing = Yes : fermes, pannes et chevrons de bois sous les toits de la
// nef et des bas-cotes. No : rien
// sous la couverture ; les autres pieces sont les memes, hors des dosserets, qui
// montent alors plus pres des toits, et des corniches avec les contreforts qui les portent :
// la tablette touche les chevrons, ou la tuile sans eux.
//
// Ridge tiles = Yes : tuiles faitieres sur la nef, le transept et le choeur. No : arete
// vive ; les autres pieces sont les memes.
//
// Cornices = Yes : tablette de pierre sur modillons sous l'egout de la nef, du transept,
// du choeur, des bas-cotes et de l'abside. String courses = Yes : bandeaux de pierre a l'appui des
// fenetres. Opening surrounds = Yes : jambages et arc a claveaux autour des fenetres, dehors.
// Quoins = Yes : chaines de pierre aux angles de la nef, du transept, du choeur et, sans
// contrefort, des bas-cotes. Une piece qui rencontrerait une baie, un toit ou une autre piece est omise ;
// aucun reglage n'est refuse a cause d'elles.
//
// Tympanum = Yes : linteau et tympan de pierre sous le cintre du portail, omis si le passage libre serait plus bas que
// 1,9 m. Sanctuary steps : marches de 0,16 m sous l'arc triomphal, et sol de l'abside releve d'autant ; refusees si les fenetres ou le
// cul-de-four de l'abside sont trop bas pour elles.
//
// Door leaves : deux vantaux de bois au portail, sous son cintre ou son linteau. Open : rabattus contre
// le mur interieur ou, faute de place, d'equerre avec lui ; omis s'ils n'ont place ni l'un ni l'autre. Glazing = Yes :
// un vitrage opaque et ses barlotieres dans chaque fenetre ; celles de l'abside n'en ont pas si son mur est
// trop courbe pour un panneau plan.
//
// Materials = Yes : chaque face porte l'un des materiaux de
// romanesque_materials.h, en couleur unie. No : aucun materiau, modele uni.
// Textured : ceux de Yes, sur la meme geometrie, avec des coordonnees de texture
// (romanesque_uv.h) et les images enregistrees par RegisterMatterImages ; sans elles, et pour
// le verre et le fer, les couleurs unies. Le volume est toujours le meme ; de Yes ou Textured a No,
// quelques parements sont decoupes autrement (les murs de nef et le mur est, et ceux du transept).
//
// Un reel est ecrit par ShortestFloatText (parameterized_tholos.h) : aux defauts,
// la derivation est celle de `cgarchi-cli grammar romanesque-basilica/v2`, au bit
// pres. Le maillage est en metres : +X a l'est, +Y au nord, Z vertical, sol a z = 0.
//
// Le produit des bornes admet des combinaisons que la grammaire refuse (arcades
// plus hautes que l'appentis, abside plus large que la nef...) : Regenerate rend
// alors un maillage VIDE et LastError () nomme le refus, « <categorie> (<sujet>)
// : <message> ». Une autre exception de la derivation est rapportee de meme,
// « exception : <message> ».
class ParameterizedRomanesqueBasilica : public ParameterizedMesh, public RomanesquePrintable
{
public:
	struct Settings
	{
		float naveWidth          = 9.f;
		float aisleWidth         = 4.2f;
		float bayLength          = 5.2f;
		int   bays               = 5;
		float pierWidth          = 1.1f;
		float wallThickness      = 0.9f;
		float naveWallHeight     = 16.5f;
		float aisleWallHeight    = 6.4f;
		float roofSlope          = 0.4f;
		float aisleRoofSlope     = 0.f;
		int   supports           = 0;     // 0 : piles, 1 : colonnes
		float columnDiameter     = 0.8f;
		int   capital            = 0;     // 0 : corbeille, 1 : cubique
		float capitalHeight      = 1.f;
		float arcadeStilting     = 0.f;
		int   arcadeFrames       = 1;     // 0 : oui, 1 : non
		int   flatCeiling        = 1;     // 0 : oui, 1 : non
		float arcadeSpringing    = 3.85f;
		float pilasterProjection = 0.15f;
		float impostProjection   = 0.08f;
		float apseDiameter       = 7.f;
		float apseHeight         = 6.f;
		int   apseWindows        = 3;
		int   transept           = 1;     // 0 : oui, 1 : non
		float transeptProjection = 4.f;
		float choirLength        = 6.f;
		float crossingSpringing  = 10.f;
		float crossingSetBack    = 0.2f;
		float transeptApses      = 0.f;
		int   transeptWindows    = 0;     // 0 : oui, 1 : non
		int   gableWindows       = 0;
		int   lombardPanels      = 1;     // 0 : oui, 1 : non
		int   aisleWindows       = 0;     // 0 : oui, 1 : non
		float windowWidth        = 0.9f;
		float windowRatio        = 3.2f;
		float lowerWindowRatio   = 2.f;
		float clerestorySill     = 10.9f;
		float aisleWindowSill    = 3.4f;
		float windowSplay        = 1.7f;
		float portalWidth        = 2.f;
		int   portalOrders       = 2;
		int   sanctuarySteps     = 2;
		float buttressProjection = 0.3f;
		int   segments           = 96;
		int   roofFraming        = 0;     // 0 : oui, 1 : non
		int   ridgeTiles         = 0;     // 0 : oui, 1 : non
		int   cornices           = 1;     // 0 : oui, 1 : non
		int   stringCourses      = 1;     // 0 : oui, 1 : non
		int   openingSurrounds   = 1;     // 0 : oui, 1 : non
		int   quoins             = 1;     // 0 : oui, 1 : non
		int   tympanum           = 1;     // 0 : oui, 1 : non
		int   doorLeaves         = 2;     // 0 : ouverts, 1 : fermes, 2 : non
		int   glazing            = 1;     // 0 : oui, 1 : non
		int   materials          = 0;     // 0 : oui, 1 : non, 2 : textures
	};

	// Reglage numerique : nom du parametre de la forme, nom dans la grammaire,
	// membre et bornes.
	struct FloatRange { const char *name; const char *grammar; float Settings::*field; float min, max; };
	struct IntRange { const char *name; const char *grammar; int Settings::*field; int min, max; };
	static const std::vector<FloatRange> &FloatRanges ();
	static const std::vector<IntRange> &IntRanges ();

	ParameterizedRomanesqueBasilica ();
	std::vector<Parameter> GetParameters () override;
	void Regenerate () override;
	std::string GetName () const override { return "Romanesque Basilica"; }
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
void ClampRomanesqueBasilicaSettings (ParameterizedRomanesqueBasilica::Settings &settings);

// Parametres de romanesque-basilica/v2 pour `settings`, tous ecrits. Reels finis
// (ClampRomanesqueBasilicaSettings).
shape_grammar::GrammarParameters RomanesqueBasilicaGrammarParameters (const ParameterizedRomanesqueBasilica::Settings &settings);

} // namespace cgarchi
