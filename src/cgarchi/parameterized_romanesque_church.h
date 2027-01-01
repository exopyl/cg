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
// Petite eglise rurale romane du Beauvaisis (« Romanesque Church », shape.romanesque.church)
// ---------------------------------------------------------------------------
//
// Enveloppe dediee de la grammaire embarquee romanesque-church/v2
// (shape_grammar_roman.h ; conventions : src/cgarchi/docs/
// romanesque_church_implementation.md). Chaque reglage plat est un parametre de
// la grammaire, de meme domaine et de meme defaut :
//
//   Width                largeur          3 .. 12 m     defaut 6
//   Length               longueur         5 .. 40 m     defaut 14
//   Wall height          hauteur          3 .. 14 m     defaut 6
//   Bays                 travees          1 .. 10       defaut 4
//   Wall thickness       epaisseur        0,5 .. 2 m    defaut 0,9
//   Roof slope           pente            0,2 .. 1,2    defaut 0,4
//   Roof framing         charpente        Yes (oui), No (non)
//   Ridge tiles          faitieres        Yes (oui), No (non)
//   Cornices             corniche         Arcaded (beauvaisine), No (non), Corbels (modillons)
//   String courses       bandeaux         Yes (oui), No (non)
//   Opening surrounds    encadrements     Yes (oui), No (non)
//   Quoins               chaines          Yes (oui), No (non)
//   Sanctuary            chevet           Square (carre), Apse (rond)
//   Apse diameter        abside           2 .. 10 m     defaut 4,5
//   Apse height          hauteurAbside    1,5 .. 10 m   defaut 3,6
//   Apse windows         fenetresAbside   0 .. 3        defaut 3
//   Sanctuary steps      marches          0 .. 3        defaut 2
//   Window width         fenetre          0,15 .. 2 m   defaut 0,5
//   Window ratio         elancement       1 .. 4        defaut 2,4
//   Window sill          appui            0,5 .. 12 m   defaut 3
//   Window splay         ebrasement       1 .. 2,5      defaut 1,7
//   Facade window        fenetreFacade    Yes (oui), No (non)
//   Portal width         portail          0,8 .. 4 m    defaut 1,5
//   Portal orders        ressauts         0 .. 3        defaut 2
//   Portal columns       colonnettes      Yes (oui), No (non)
//   Tympanum             tympan           Yes (oui), No (non), Plain (nu)
//   Gabled portal        pignonPortail    Yes (oui), No (non)      defaut No
//   Door leaves          vantaux          Open (ouverts), Closed (fermes), None (non)
//   Glazing              vitrages         Yes (oui), No (non)
//   Buttress projection  saillie          0 .. 1 m      defaut 0,3 ; 0 : aucun ;
//                                         entre 0 et 0,01 : portee a 0,01
//   Corner buttresses    contrefortsAngle Yes (oui), No (non)
//   Belfry               clocher          Bell gable (mur), Tower (tour), None (aucun)
//   Spire                fleche           Stone (pierre), Pavilion (pavillon), Saddleback (batiere)
//   Bell openings        baies            1 .. 3        defaut 2
//   Bell opening width   baie             0,3 .. 2 m    defaut 0,8
//   Belfry width         largeurClocher   0 .. 12 m     defaut 0 (deduite des baies)
//   Bells                cloches          Yes (oui), No (non)
//   Segments             segments         32 .. 512     defaut 96
//   Materials            materiaux        Yes (oui), No (non), Textured (textures)
//
// Roof framing = Yes : fermes, pannes et chevrons de bois sous les toits de la nef. No : rien
// sous la couverture ; les autres pieces sont les memes, hors des corniches et des
// contreforts qui les portent : la tablette touche les chevrons, ou la tuile sans eux.
//
// Sanctuary = Square : salle de la largeur et de la profondeur d'Apse diameter, sous un berceau ; Apse windows = 1 : a l'est ;
// 2 : aux flancs ; 3 : une par mur. Apse : mur en demi-cercle et cul-de-four. Sanctuary steps : marches sous l'arc triomphal.
//
// Ridge tiles = Yes : tuiles faitieres sur la nef, le sanctuaire carre et le clocher-mur, tuiles d'aretier et chapeau sur
// le toit en pavillon de la tour. No : aretes vives ; les autres pieces sont les memes.
//
// Cornices = Arcaded : tablette de pierre chanfreinee sur une petite arcature double, portee par des corbeaux, sous l'egout de la nef et du
// sanctuaire carre ; Corbels : sur des modillons, comme toujours a l'abside ; et chaperon sur les rampants du clocher-mur. String courses = Yes :
// bandeaux de pierre a l'appui des fenetres et des baies de cloches. Opening surrounds = Yes :
// jambages et arc a claveaux autour des memes baies, dehors, mais non du portail. Quoins = Yes :
// chaines de pierre aux angles libres : ceux du clocher et, sans contrefort, ceux de la nef. Une piece qui
// rencontrerait une baie, un toit ou une autre piece est omise ; aucun reglage n'est refuse
// a cause d'elles.
//
// Portal columns = Yes : dans chaque ressaut du portail et de chaque cote, une colonnette sur
// socle, une imposte continue et une archivolte ; le passage garde ses cotes. Sans effet si
// Portal orders = 0. Gabled portal = Yes : avant-corps a pignon devant le portail, la fenetre de facade montee d'autant. Corner buttresses = Yes :
// contreforts de facade en equerre avec ceux des flancs, hors de la tour. Tympanum = Plain ou Yes, celui-ci sur deux corbeaux : linteau a la naissance du cintre, et tympan au-dessus ; le
// passage n'a plus que les trois quarts de sa hauteur, et l'un et l'autre sont omis s'il lui
// restait moins de 1,9 m (Portal width sous 1,27 m environ).
//
// Door leaves : deux vantaux de bois au portail, sous le linteau ou sous le cintre. Open : rabattus contre
// le mur interieur ou, faute de place, d'equerre avec lui ; omis s'ils n'ont place ni l'un ni l'autre. Glazing = Yes :
// un vitrage opaque et ses barlotieres dans chaque fenetre ; celles de l'abside n'en ont pas si son mur est
// trop courbe pour un panneau plan. Bells = Yes : une cloche par baie du clocher-mur ou d'une
// face de la tour, avec le plancher et le beffroi de celle-ci ; sans effet si Belfry = None.
//
// Materials = Yes : chaque face porte l'un des materiaux de
// romanesque_materials.h, en couleur unie. No : aucun materiau, modele uni.
// Textured : ceux de Yes, sur la meme geometrie, avec des coordonnees de texture
// (romanesque_uv.h) et les images enregistrees par RegisterMatterImages ; sans elles, et pour
// le verre, le fer et le bronze, les couleurs unies. Le volume est toujours le meme ; de Yes ou Textured a No,
// deux parements sont decoupes autrement (convention RM-20).
//
// Spire ne joue que sur une tour. Bell openings, Bell opening width et Belfry width sont sans effet si Belfry =
// None. Un reel est ecrit par ShortestFloatText (parameterized_tholos.h) : aux
// defauts, la derivation est celle de `cgarchi-cli grammar
// romanesque-church/v2`, au bit pres. Le maillage est en metres : +X a l'est,
// +Y au nord, Z vertical, sol a z = 0.
//
// Le produit des bornes admet des combinaisons que la grammaire refuse (fenetre
// trop large pour la travee, abside plus large que la nef...) : Regenerate rend
// alors un maillage VIDE et LastError () nomme le refus, « <categorie> (<sujet>)
// : <message> ». Une autre exception de la derivation est rapportee de meme,
// « exception : <message> ».
class ParameterizedRomanesqueChurch : public ParameterizedMesh, public RomanesquePrintable
{
public:
	struct Settings
	{
		float width              = 6.f;
		float length             = 14.f;
		float wallHeight         = 6.f;
		int   bays               = 4;
		float wallThickness      = 0.9f;
		float roofSlope          = 0.4f;
		float apseDiameter       = 4.5f;
		float apseHeight         = 3.6f;
		int   apseWindows        = 3;
		float windowWidth        = 0.5f;
		float windowRatio        = 2.4f;
		float windowSill         = 3.f;
		float windowSplay        = 1.7f;
		int   facadeWindow       = 0;     // 0 : oui, 1 : non
		float portalWidth        = 1.5f;
		int   portalOrders       = 2;
		float buttressProjection = 0.3f;
		int   belfry             = 0;     // 0 : clocher-mur, 1 : tour, 2 : aucun
		int   bellOpenings       = 2;
		float bellOpeningWidth   = 0.8f;
		float belfryWidth        = 0.f;   // 0 : deduite des baies
		int   segments           = 96;
		int   roofFraming        = 0;     // 0 : oui, 1 : non
		int   ridgeTiles         = 0;     // 0 : oui, 1 : non
		int   cornices           = 0;     // 0 : beauvaisine, 1 : non, 2 : modillons
		int   stringCourses      = 0;     // 0 : oui, 1 : non
		int   openingSurrounds   = 0;     // 0 : oui, 1 : non
		int   quoins             = 0;     // 0 : oui, 1 : non
		int   portalColumns      = 0;     // 0 : oui, 1 : non
		int   tympanum           = 0;     // 0 : oui, 1 : non, 2 : nu
		int   doorLeaves         = 0;     // 0 : ouverts, 1 : fermes, 2 : non
		int   glazing            = 0;     // 0 : oui, 1 : non
		int   bells              = 0;     // 0 : oui, 1 : non
		int   materials          = 0;     // 0 : oui, 1 : non, 2 : textures
		int   sanctuary          = 0;     // 0 : carre, 1 : rond
		int   sanctuarySteps     = 2;
		int   spire              = 0;     // 0 : pierre, 1 : pavillon, 2 : batiere
		int   cornerButtresses   = 0;     // 0 : oui, 1 : non
		int   gabledPortal       = 1;     // 0 : oui, 1 : non
	};

	// Reglage numerique : nom du parametre de la forme, nom dans la grammaire,
	// membre et bornes. Ordre de GetParameters, choix a part.
	struct FloatRange { const char *name; const char *grammar; float Settings::*field; float min, max; };
	struct IntRange { const char *name; const char *grammar; int Settings::*field; int min, max; };
	static const std::vector<FloatRange> &FloatRanges ();
	static const std::vector<IntRange> &IntRanges ();

	// Maillage et nombre de pieces d'une derivation reussie.
	using Derivation = RomanesqueDerivation;

	ParameterizedRomanesqueChurch ();
	std::vector<Parameter> GetParameters () override;
	void Regenerate () override;
	std::string GetName () const override { return "Romanesque Church"; }
	RomanesqueDerivation DeriveForPrint (const PrintOptions &options) const override;

	// Reglages courants. SetSettings les remplace sans regenerer ; Regenerate
	// les borne en place avant de deriver.
	const Settings &GetSettings () const { return m_settings; }
	void SetSettings (const Settings &settings) { m_settings = settings; }

	// Erreur de la derniere generation ; vide si elle a produit un maillage.
	const std::string &LastError () const { return m_lastError; }

	// Pieces emises par la derniere generation ; 0 si elle a echoue.
	std::size_t PieceCount () const { return m_pieces; }

protected:
	// Instancie et derive romanesque-church/v2, materiaux poses. Leve GrammarError pour un refus
	// de la grammaire. Une classe derivee peut la remplacer.
	virtual Derivation Derive (const shape_grammar::GrammarParameters &params) const;

private:
	Settings m_settings;
	std::string m_lastError;
	std::size_t m_pieces = 0;
};

// Reglages bornes a leurs intervalles ; un reel non fini est remis a son defaut.
void ClampRomanesqueChurchSettings (ParameterizedRomanesqueChurch::Settings &settings);

// Parametres de romanesque-church/v2 pour `settings`, tous ecrits. Reels finis
// (ClampRomanesqueChurchSettings).
shape_grammar::GrammarParameters RomanesqueChurchGrammarParameters (const ParameterizedRomanesqueChurch::Settings &settings);

} // namespace cgarchi
