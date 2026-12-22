#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <cgarchi/classical_greek_doric_column.h>
#include <cgarchi/classical_greek_entablature.h>
#include <cgarchi/classical_krepis.h>
#include <cgarchi/classical_peristyle.h>
#include <cgarchi/classical_temple.h>

namespace cgarchi
{
namespace classical
{

// ============================================================================
//  Document du monument "monument/v25" : valeurs du README du monument, avec
//  leur unite, leur statut, leurs sources et leur lieu ; conversion vers les
//  reglages du temple
// ============================================================================
//
// Le document a la forme de sa source : sections et valeurs du README, chacune
// dans l'unite ou le README l'ecrit (metres, pouces et pieds de Stuart et
// Revett, millimetres), dans le repere du README (x vers l'est, y vers le nord,
// z vers le haut depuis le dessus du stylobate, origine au centre du
// stylobate). Il est ecrit par le script du monument (src/cgarchi/data/
// <monument>_from_readme.py, moteur monument_from_readme.py),
// jamais a la main, et embarque a la build (classical_monument_data.h). Schema :
// src/cgarchi/schemas/monument-v25.schema.
//
// Statuts : les mots du README, liste fermee. Une valeur "manquant" n'a pas de
// cle "value" ; toute autre en a une. "lu", "mesure" et "restitution" citent au
// moins une source ; "deduit" et "convention" peuvent n'en citer aucune ;
// "manquant" n'en cite aucune. Toute valeur porte son lieu dans le README
// ("readme"). "restitution" : valeur proposee par l'auteur cite, sans vestige
// (README du Parthenon, section 13) ; comme tout statut autre que "manquant",
// elle est consommee par la conversion et rend sa partie complete (registre
// PA-6, classical_orders_implementation.md section 10.15).
//
// Unites (D3-37, amende par D3-52, D3-75, le registre MO, unite "ratio", et le
// registre section 10.14, unites de longueur, et RF8, centimetres) : chaque
// valeur porte "unit", liste fermee "m", "in", "mm", "1", "ft", "ft+in", "°",
// "ratio", "cm". Longueurs : "m", "in", "mm", "ft" (pieds decimaux) et "cm",
// partout ou une longueur est lue ;
// "ft+in" pour une cote en pieds et pouces, valeur [pieds, pouces], pieds
// entiers >= 1 et pouces finis >= 0, sur une valeur de longueur seulement (ni
// suite, ni polygone, ni controle). "1" pour un compte et lui seul ; "°"
// (degre) pour un angle et lui seul (entablature.soffitSlope, et le controle
// pedimentControls.rakingSlope) ; "ratio" pour un rapport "1 : r" du README et
// lui seul, valeur r reelle > 0 (pediment.rakingRun). Une valeur manquante
// porte l'unite attendue. Le document garde chaque valeur dans l'unite de sa
// source ; la conversion en metres, reference interne, est ici
// (MonumentLength), jamais dans le script : 1 in = 0,0254 m, 1 ft = 12 in =
// 0,3048 m (README section 1.1), 1 cm = 1 m / 100.
//
// Valeur provisoire (D3-38, D3-45) : une longueur "manquant" peut porter un objet
// "provisional" { "value", "unit", "status": "convention" }, la convention que
// le README ecrit pour elle ; il n'est permis sur aucune autre valeur. Une
// conversion qui emploie une valeur manquante prend sa provisoire ; sans
// provisoire, elle refuse la valeur, comme toute valeur manquante.
//
// Formes de valeur (plan 3 section 20.5, choix de format) : une cote en pieds et
// pouces est une seule valeur ; la division du triglyphe est une suite (values,
// kinds) lue telle qu'ecrite, mots du README "demi-canal", "bande", "canal" ;
// les hauteurs de la corniche rampante, de meme (mots "listel", "filet",
// "larmier", "gorge de la sous-face (bec)") ; la section de la corniche
// rampante est un polygone, deux listes u et h de meme rang (regle R11 du
// script, plan 3 section 24.23.7).
//
// Conversion de repere (registre MO2, classical_orders_implementation.md
// section 10.9) : la facade de D2-5 (rangee front, le long de X, en Y < 0) est
// l'entree du monument, la facade est du README. Front le long de y, flank le
// long de x ; (X, Y, Z) = (y, -x, z + stylobateTop), quart de tour direct ;
// cotes : est = Front, nord = Right, ouest = Back, sud = Left.

constexpr const char *kMonumentSchema = "monument/v25";

// Pouce anglais en metres (README section 1.1).
constexpr double kMonumentInch = 0.0254;

// Pied anglais en metres, 12 pouces (README section 1.1).
constexpr double kMonumentFoot = 0.3048;

// Statuts du README, dans l'ordre : "lu", "déduit", "mesuré", "convention",
// "manquant", "restitution".
enum class MonumentStatus { Read, Deduced, Measured, Convention, Missing, Restitution };

// Unites du document, dans l'ordre : "m", "in", "mm", "1", "ft", "ft+in", "°",
// "ratio", "cm".
enum class MonumentUnit { Metre, Inch, Millimetre, One, Foot, FootInch, Degree, Ratio, Centimetre };

// Valeur provisoire d'une longueur manquante, au statut "convention" : nombre
// fini > 0 dans une unite de longueur scalaire ("m", "in", "mm", "ft", "cm").
struct MonumentProvisional
{
	double       value = 0.0;
	MonumentUnit unit = MonumentUnit::Metre;
};

struct MonumentValue
{
	std::optional<double>    value;     // vide si et seulement si status == Missing ; "ft+in" : les pieds
	double                   inches = 0.0;   // "ft+in" : les pouces de la cote ; 0 pour toute autre unite
	MonumentUnit             unit = MonumentUnit::Metre;   // presente aussi pour manquant : unite attendue
	MonumentStatus           status = MonumentStatus::Missing;
	std::vector<std::string> sources;   // identifiants de MonumentData::sources
	std::string              readme;    // lieu de la valeur dans le README : "§3.2, l. 86"
	std::optional<MonumentProvisional> provisional;   // seulement si status == Missing
};

// Longueur `value` exprimee en `unit`, en metres, par un seul produit (ou un
// seul quotient pour "mm" et "cm") : "in" vaut kMonumentInch, "ft"
// kMonumentFoot, "mm" 1 / 1000, "cm" 1 / 100. Leve
// std::invalid_argument, prefixe "Monument : " et cle entre apostrophes, si
// unit est "1" (sans dimension), "ft+in" (une cote a deux nombres : passer par
// MonumentLength), "°" (un angle), "ratio" (un rapport) ou hors de
// l'enumeration.
double MonumentMetres (double value, MonumentUnit unit, std::string_view key);

// Valeur d'une longueur en metres, entree unique des longueurs : "m", "in",
// "mm", "ft" et "cm" par MonumentMetres, la provisoire d'une valeur manquante
// qui en porte une ; "ft+in" par (pieds x 12 + pouces) x
// kMonumentInch, ou le produit par 12 est exact et le produit par le pouce vient
// en dernier, si bien que le resultat ne depend pas d'une contraction FMA (plan
// 3, MS-40). Leve std::invalid_argument, prefixe "Monument : " et cle entre
// apostrophes, si la valeur est manquante sans provisoire, sans dimension, un angle, un
// rapport, ou une cote "ft+in" dont les pieds ne sont pas un entier >= 1 ou
// dont les pouces ne sont pas finis et >= 0.
double MonumentLength (const MonumentValue &v, std::string_view key);

// Rapport "1 : r" du README : la valeur r. Leve std::invalid_argument, prefixe
// "Monument : " et cle entre apostrophes, si la valeur manque sans provisoire ou si son unite
// n'est pas "ratio".
double MonumentRatio (const MonumentValue &v, std::string_view key);

struct MonumentSourceDocument
{
	std::string   document;    // chemin du README, relatif a la racine des documents
	std::string   sha256;      // 64 chiffres hexadecimaux minuscules
	std::uint64_t bytes = 0;
	std::string   derivedBy;   // script qui a ecrit le document, relatif au depot
};

struct MonumentKrepis      // README section 3.2
{
	MonumentValue stylobateWidth, stylobateLength, stepCount;
	MonumentValue stylobateHeight, secondStepHeight, thirdStepHeight;
	MonumentValue secondStepTread;   // giron du 2e degre : son debord au-dela du stylobate
	MonumentValue thirdStepTread;    // giron du 3e degre : son debord au-dela du 2e
	MonumentValue cornerMargin;      // debord du stylobate au-dela du nu des colonnes d'angle (controle)
	MonumentValue euthynteriaHeight; // hauteur de l'euthynteria, assise pleine sous le 3e degre
	MonumentValue euthynteriaTread;  // ressaut de l'euthynteria au-dela du pied du 3e degre
};

struct MonumentPeristyle   // README sections 2 et 4.2
{
	MonumentValue frontColumns, flankColumns;
	MonumentValue frontSpacing, flankSpacing, frontCornerSpacing, flankCornerSpacing;
};

// README sections 4.1, 4.4 et 5. Retraits depuis le nu de l'abaque, profondeurs
// sous le lit de l'abaque (README section 5.2, profil de l'echine) ; annelets :
// retraits de leur sommet et de leur pied (section 5.2, ligne "Annelets").
struct MonumentColumns
{
	MonumentValue lowerDiameter, cornerLowerDiameter, upperDiameter, height;
	MonumentValue fluteCount, fluteDepth;
	MonumentValue entasisSagitta, entasisHeight;
	MonumentValue abacusHeight, abacusHalfWidth, echinusHeight;
	MonumentValue echinusJunctionDepth, echinusJunctionRetreat, echinusTopRetreat, echinusLipRadius;
	MonumentValue annuletCount, annuletsHeight, annuletsTopRetreat, annuletsBottomRetreat;
	MonumentValue hypotrachelionHeight, grooveHeight, grooveDepth;
};

// Resultats imprimes par le README, sans statut, en metres. Le lieu de chacun
// est lu et controle par le lecteur, sans etre conserve.
struct MonumentControls
{
	std::vector<double> frontAxesY, flankAxesX;   // section 4.3, repere du README, strictement croissants
	// Section 12, sommes de facade et de flanc ; cles facultatives, vides si absentes.
	std::optional<double> frontSum, flankSum;
};

// Controles de la krepis (bloc krepisControls), memes regles que MonumentControls :
// emprise de l'euthynteria imprimee par le README, largeur (facade) et longueur.
// Cles exigees du bloc : valeurs significatives si et seulement si
// MonumentBlocks::krepisControls ; 0 sinon.
struct MonumentKrepisControls
{
	double footprintWidth = 0.0, footprintLength = 0.0;
};

// README section 7.8 : cella et porches, longueurs de segments sans signe, dans le
// repere du README (est, ouest, sud). Les parties Cella et Porches (MO-P3) se
// partagent le bloc ; MissingMonumentKeys dit lesquelles chacune consomme.
struct MonumentCella
{
	MonumentValue toichobateRise, pteronEast, pteronWest, toichobateOverhang;
	MonumentValue longWallThickness, longWallSpan, wallTop;
	MonumentValue eastCrossWallPosition, eastCrossWallThickness, westCrossWallPosition, westCrossWallThickness;
	MonumentValue doorWidth, lintelHeight, doorJambOffset;   // jambage sud depuis le nu interieur du mur sud
	MonumentValue thresholdLength, thresholdProjection, thresholdDepth, naosFloorHeight;
	MonumentValue eastAntaRetreat, westAntaRetreat, antaInnerProjection, antaOuterProjection, antaHeadLength;
	MonumentValue porchColumnDiameter, porchColumnHeight, porchColumnOffset, pronaosColumnAxis, opisthodomosColumnAxis;
	MonumentValue porchArchitraveHeight, porchFriezeHeight, porchEntablatureDepth, porchEntablatureFront;
};

// Controles de la cella (bloc cellaControls, regle R13 du script), sans statut, en
// metres : coordonnees signees du repere du README, cotes z depuis le dessus du
// stylobate, grandeurs des notations « ± » (InnerY, OuterY), cotes de controle.
// 0 si le bloc est absent.
struct MonumentCellaControls
{
	double toichobateBottomZ = 0.0, toichobateEastX = 0.0, toichobateWestX = 0.0, toichobateWidth = 0.0;
	double longWallInnerY = 0.0, longWallOuterY = 0.0, longWallLength = 0.0;
	double eastCrossWallEastX = 0.0, eastCrossWallWestX = 0.0, westCrossWallWestX = 0.0, westCrossWallEastX = 0.0;
	double naosLength = 0.0, doorLintelZ = 0.0, eastAntaX = 0.0, westAntaX = 0.0, antaInnerY = 0.0, antaFaceWidth = 0.0;
	double porchArchitraveBottomZ = 0.0, porchArchitraveTopZ = 0.0, porchFriezeTopZ = 0.0;
};

// Cella generalisee (bloc cellaPlan, monument/v25 ; registre CG-1 a CG-8 et
// MO-P7), exclusive du bloc cella : longueurs de segments sans signe, dans le
// repere du README (est, ouest) ; listes ordonnees du bas vers le haut (degres)
// ou d'est en ouest (murs transversaux, salles). treads[k] : saillie du degre k
// sur le degre k + 1, en facade est, en facade ouest et sur les flancs. Salles :
// roomLengths porte les longueurs donnees, d'est en ouest, la salle deduite
// omise ; deducedRoom et naosRoom sont des rangs d'est en ouest comptes depuis 1
// (unite "1"). Porte d'un mur et antes : objets facultatifs, absents pour un mur
// plein et une cella sans antes.
struct MonumentCellaPlanTread
{
	MonumentValue east, west, flank;
};

struct MonumentCellaPlanDoor
{
	MonumentValue width, lintelHeight;
};

struct MonumentCellaPlanWall
{
	MonumentValue                        thickness;
	std::optional<MonumentCellaPlanDoor> door;
};

struct MonumentCellaPlanAntae
{
	MonumentValue innerProjection, outerProjection, headLength;
};

struct MonumentCellaPlan
{
	std::vector<MonumentValue>          stepHeights;
	std::vector<MonumentCellaPlanTread> treads;
	MonumentValue pteronEast, pteronWest, wallRetreat, sideWallThickness, sideWallSpan, wallTop;
	MonumentValue eastWallPosition, westWallPosition;
	std::vector<MonumentCellaPlanWall>  crossWalls;
	std::vector<MonumentValue>          roomLengths;
	MonumentValue                       deducedRoom, naosRoom;
	std::optional<MonumentCellaPlanAntae> antae;
};

// Porches prostyles (bloc prostylePorches, monument/v25 ; registre CG-9 a CG-13,
// PA-20, PA-21), qui demandent le bloc cellaPlan : un porche par facade du README,
// est et ouest. Colonne d'un porche (PA-21) : diametres inferieur et superieur,
// hauteur, hauteur du chapiteau, largeur de l'abaque, cannelures (compte) ;
// meanSpacing n'est lu qu'a partir de quatre colonnes. Frise continue de la
// cella (objet facultatif frieze, decision P7-1 ; registre MO-P8, CG-16, PA-30
// a PA-33) : hauteurs de l'assise des murs longs, de la frise et du thranos,
// consommees par la partie Porches ; absente, la cella n'a pas de frise.
struct MonumentProstyleColumn
{
	MonumentValue lowerDiameter, upperDiameter, height, capitalHeight, abacus, fluteCount;
};

struct MonumentProstylePorch
{
	MonumentValue          columnCount, endSpacing, meanSpacing, axisPosition;
	MonumentProstyleColumn column;
};

struct MonumentCellaFrieze
{
	MonumentValue wallArchitraveHeight, friezeHeight, thranosHeight;
};

struct MonumentProstylePorches
{
	MonumentProstylePorch              east, west;
	MonumentValue                      architraveHeight, architraveDepth;
	std::optional<MonumentCellaFrieze> frieze;
};

// Colonnade interieure du naos de la cella generalisee (bloc naosColonnade,
// monument/v25 ; registre MO-P9, CG-18, CG-19, PA-35 a PA-41), de la partie
// Interior, qui demande le bloc cellaPlan et exclut le bloc interior. Cles de
// NaosColonnadeSettings, dans son ordre, repere du README (est = avant) :
// flancs (compte par flanc, colonne d'angle comprise ; premier axe depuis le nu
// arriere du mur est ; entraxe moyen, lu a partir de trois colonnes ; entraxe
// du bout ouest), fond (compte entre les colonnes d'angle ; entraxe moyen, lu
// a partir de deux colonnes), ecart des axes des flancs, colonnes inferieure et
// superieure (comme celle d'un porche prostyle, PA-21), hauteurs et sous-faces
// des deux architraves. Thranos : objet facultatif thranos, sa hauteur ; absent,
// la colonnade n'a pas de thranos.
struct MonumentNaosColonnadeFlank
{
	MonumentValue columnCount, firstAxis, meanSpacing, backSpacing;
};

struct MonumentNaosColonnadeBack
{
	MonumentValue columnCount, meanSpacing;
};

struct MonumentNaosColonnadeThranos
{
	MonumentValue height;
};

struct MonumentNaosColonnade
{
	MonumentNaosColonnadeFlank flank;
	MonumentNaosColonnadeBack  back;
	MonumentValue              axisSpan;
	MonumentProstyleColumn     lowerColumn, upperColumn;
	MonumentValue              lowerArchitraveHeight, lowerArchitraveSoffit, upperArchitraveHeight, upperArchitraveSoffit;
	std::optional<MonumentNaosColonnadeThranos> thranos;
};

// Plafonds du peristyle de la cella generalisee (bloc ceilings, monument/v25 ;
// registre MO-P10, CG-20, CE-55, PA-44 a PA-51), de la partie Ceilings, qui
// demande le bloc prostylePorches et sa frise (prostylePorches.frieze) et exclut
// les blocs eastCeiling et flankCeilings. Objet pteronEastWest, pteras est et
// ouest : cles de PteronCeilingSettings, dans son ordre (est = avant) ; comptes :
// eastBeamCount, westBeamCount, cofferRows, cofferColumns. Objet facultatif
// pteronFlanks, pteras nord et sud (monument/v25 ; registre MO-P11, CG-21,
// PA-52 a PA-56) : cles de PteronFlankSettings, dans son ordre ; compte :
// cofferRows.
struct MonumentPteronEastWest
{
	MonumentValue eastBeamCount, westBeamCount, beamSpacing, beamWidth, beamHeight, beamLength, blockWidth, blockHeight,
	              slabLength, slabOuterWidth, slabMiddleWidth, slabInnerWidth, eastInnerSlabWidth, slabThickness,
	              cofferOpening, cofferFloor, cofferMargin, cofferDepth, cofferRows, cofferColumns;
};

struct MonumentPteronFlanks
{
	MonumentValue slabPitch, slabThickness, cofferOpening, cofferFloor, cofferDepth, cofferRows, blockWidth, blockHeight;
};

// Objet facultatif porches, plafonds du pronaos et de l'opisthonaos
// (monument/v25 ; registre MO-P12, CG-22, PA-46, PA-47, PA-57 a PA-60) : cles de
// PorchCeilingSettings, dans son ordre ; comptes : beamCount, cofferRows,
// cofferColumns ; rapport : wallBearing.
struct MonumentPorchCeilings
{
	MonumentValue beamCount, beamSpacing, beamWidth, beamHeight, halfBeamWidth, halfBeamOverhang, wallBearing,
	              slabThickness, slabRib, cofferOpening, cofferFloor, cofferDepth, cofferRows, cofferColumns;
};

struct MonumentCeilings
{
	MonumentPteronEastWest pteronEastWest;
	std::optional<MonumentPteronFlanks> pteronFlanks;
	std::optional<MonumentPorchCeilings> porches;
};

// README section 7.9 : interieur du naos, longueurs de segments sans signe depuis
// les nus du naos de la section 7.8, cotes z depuis le dessus du stylobate, dans
// le repere du README (est, ouest). Colonnade : entraxe, axe de la premiere
// colonne des flancs depuis le nu est, axe ouest depuis le nu ouest (controle de
// fermeture), axes des flancs depuis les nus des murs longs ; niveau de la nef
// (pied des colonnes). Colonnes inferieures et superieures : hauteur, chapiteau
// compris, diametres inferieur et superieur, hauteur du chapiteau, cote de
// l'abaque ; cannelures (compte, aux deux etages). Epistyles : hauteur et
// sous-face. Assise XVII interieure : hauteur et epaisseur. Corniche
// interieure : hauteur et saillie. Poche du comble : plafond, debord sur les nus.
struct MonumentInterior
{
	MonumentValue spacing, eastAxisOffset, westAxisOffset, wallAxisOffset, naveLevel;
	MonumentValue lowerColumnHeight, lowerColumnLowerDiameter, lowerColumnUpperDiameter, lowerCapitalHeight, lowerAbacus;
	MonumentValue lowerEpistyleHeight, lowerEpistyleSoffit;
	MonumentValue upperColumnHeight, upperColumnLowerDiameter, upperColumnUpperDiameter, upperCapitalHeight, upperAbacus;
	MonumentValue fluteCount;
	MonumentValue upperEpistyleHeight, upperEpistyleSoffit;
	MonumentValue courseHeight, courseThickness, corniceHeight, corniceProjection;
	MonumentValue pocketCeiling, pocketMargin;
};

// Controles de l'interieur (bloc interiorControls, regle R13 du script), sans
// statut, en metres : coordonnees signees du repere du README (nu est, axes des
// flancs de l'est vers l'ouest, axe et nu ouest, emprise de la poche),
// grandeurs des notations « ± » (axes lateraux, demi-largeur de la poche),
// longueur du naos et cotes z. 0 si le bloc est absent.
struct MonumentInteriorControls
{
	double eastWallX = 0.0;
	std::array<double, 5> flankAxesX {};
	double westAxisX = 0.0, westWallX = 0.0, naosLength = 0.0, lateralAxisY = 0.0;
	double lowerAbacusTopZ = 0.0, lowerEpistyleTopZ = 0.0, upperAbacusTopZ = 0.0, upperEpistyleTopZ = 0.0;
	double courseTopZ = 0.0, corniceTopZ = 0.0, pocketBottomZ = 0.0;
	double pocketEastX = 0.0, pocketWestX = 0.0, pocketHalfWidthY = 0.0;
};

// README section 7.10 : assise XVII exterieure (epicranitis et couronnement de
// la frise des porches). Hauteur sur le dessus des murs ; face interieure depuis
// le nu interieur des murs du naos ; hauteurs du listel et du filet, saillies du
// listel et de la bande a meandre sur le nu, en pouces de [S].
struct MonumentEpicranitis
{
	MonumentValue height, innerOffset, listelHeight, filletHeight, listelProjection, bandProjection;
};

// Controles du couronnement (bloc epicranitisControls, regle R13 du script),
// sans statut, en metres : dessus commun, dessous et hauteur du couronnement de
// la frise des porches, cotes z depuis le dessus du stylobate ; grandeurs des
// notations « ± » (face interieure de l'epicranitis, nu de la bande a meandre
// des murs longs) ; nus des bandes des couronnements est et ouest, coordonnees
// signees du repere du README. 0 si le bloc est absent.
struct MonumentEpicranitisControls
{
	double topZ = 0.0, porchCrownBottomZ = 0.0, porchCrownHeight = 0.0;
	double innerFaceY = 0.0, wallBandY = 0.0, eastBandX = 0.0, westBandX = 0.0;
};

// README section 7.10 : prolongement est de l'entablement des porches, longueur
// par cote, des faces exterieures des antes a la face interieure de
// l'entablement du peristyle.
struct MonumentPorchExtension
{
	MonumentValue eastSpan;
};

// Controles du prolongement est (bloc porchExtensionControls, regle R13), sans
// statut, en metres : grandeur de la face interieure de l'entablement du
// peristyle (« ± »), dessous de l'architrave prolongee. 0 si le bloc est absent.
struct MonumentPorchExtensionControls
{
	double ringInnerY = 0.0, architraveFootZ = 0.0;
};

// README section 7.11 : plafond du pteron est et corniche des fronts des porches.
// Poutres (nombre et rangs de caissons : comptes) ; bout ouest depuis le nu de la
// frise des porches ; massif de bout depuis la face interieure de l'entablement
// du peristyle ; saillie de la corniche, ouverture et cadre des caissons en
// pouces de [S].
struct MonumentEastCeiling
{
	MonumentValue beamCount, beamSpacing, beamWidth, beamHeight, beamWestBearing, endMassifWidth, corniceHeight,
	              corniceProjection, bandHeight, corniceDepth, cofferPitch, cofferOpening, cofferFrame, cofferDepth,
	              cofferRows;
};

// Controles du plafond est (bloc eastCeilingControls, regle R13), sans statut, en
// metres : grandeurs des notations « ± », cotes z depuis le dessus du stylobate,
// coordonnees signees du repere du README, longueurs. 0 si le bloc est absent.
struct MonumentEastCeilingControls
{
	double beamOuterAxisY = 0.0, beamBottomZ = 0.0, beamTopZ = 0.0, beamWestEndX = 0.0, beamEastEndX = 0.0;
	double beamLength = 0.0, clearBay = 0.0, massifFaceY = 0.0, edgeBay = 0.0, corniceTopZ = 0.0, bandTopZ = 0.0;
	double slabThickness = 0.0, cofferFloor = 0.0, cofferRun = 0.0, cofferMargin = 0.0;
};

// README section 7.11 : plafonds des pterons nord et sud. Poutres transversales
// (pas, premier axe depuis l'axe transversal, nombres a l'est et a l'ouest :
// comptes), section, bout cote peristyle depuis la face interieure de
// l'entablement du flanc, rangs de caissons.
struct MonumentFlankCeilings
{
	MonumentValue beamSpacing, firstBeamOffset, eastBeamCount, westBeamCount, beamWidth, beamHeight, peristyleGap,
	              cofferRows;
};

// Controles des plafonds des flancs (bloc flankCeilingsControls, regle R13), sans
// statut, en metres. 0 si le bloc est absent.
struct MonumentFlankCeilingsControls
{
	double lastEastAxisX = 0.0, lastWestAxisX = 0.0, wallEndY = 0.0, peristyleEndY = 0.0, beamLength = 0.0;
	double cofferRun = 0.0, cofferMargin = 0.0;
};

// Blocs presents au document. Un bloc absent est une partie non documentee : ses
// valeurs restent celles par defaut, manquantes.
struct MonumentBlocks
{
	bool krepis = false, peristyle = false, columns = false, entablature = false, pediment = false, cella = false,
	     interior = false, epicranitis = false, porchExtension = false, eastCeiling = false, flankCeilings = false;
	bool controls = false, krepisControls = false, columnControls = false, entablatureControls = false,
	     pedimentControls = false, cellaControls = false, interiorControls = false, epicranitisControls = false,
	     porchExtensionControls = false, eastCeilingControls = false, flankCeilingsControls = false;
	bool refinements = false, refinementControls = false;
	bool cellaPlan = false, prostylePorches = false, naosColonnade = false, ceilings = false, roof = false;
};

// Controle de la colonne : nombre imprime par le README, avec son unite.
struct MonumentControlValue
{
	double       value = 0.0;
	MonumentUnit unit = MonumentUnit::Metre;
};

// Points d'un profil, de haut en bas : profondeurs strictement croissantes.
struct MonumentProfileControl
{
	std::vector<double> depths, retreats;
	MonumentUnit        unit = MonumentUnit::Metre;
};

// Controles de la colonne (README sections 4.4, 5 et 12), sans statut.
struct MonumentColumnControls
{
	MonumentControlValue   shaftHeight, footFluteChord, fluteCentralRadius, fluteLateralRadius, topFluteDepth;
	MonumentControlValue   cornerFluteChord, cornerFluteDepth;
	MonumentControlValue   capitalHeight, annuletsAndRelief, upperRadius, echinusLipRetreat;
	MonumentProfileControl echinusProfile;
};

// Suite de largeurs lue par la regle R5 du script (README section 6.3, ligne
// "Division du triglyphe"), mots du README "demi-canal", "bande", "canal".
enum class MonumentDivisionKind { HalfChannel, Band, Channel };

struct MonumentDivisions
{
	std::vector<double>               values;   // > 0, finies, de gauche a droite
	std::vector<MonumentDivisionKind> kinds;    // meme taille que values
	MonumentUnit                      unit = MonumentUnit::Metre;
	MonumentStatus                    status = MonumentStatus::Missing;   // jamais manquant au document
	std::vector<std::string>          sources;
	std::string                       readme;
};

// README sections 6.1 a 6.4 : entablement du peristyle. Hauteurs ; saillies
// depuis la ligne des axes des colonnes (README section 6.2). Regulae et
// gouttes (section 6.1, ligne "gouttes (sous la regula)" ; section 6.2, lignes
// "Regulae" et "Gouttes des regulae") : saillie de la face de la regula ; nombre
// de gouttes par regula, diametre et vide (au pied, EN19) ; saillies de la
// generatrice avant en tete et au pied. Mutules (section 6.4, lignes "Mutules"
// et "Profondeur des mutules") : largeur en pieds et pouces ; profondeur, du
// devant au dos, le long de la sous-face. Sous-face du geison (section 6.4,
// ligne "Sous-face du geison") : pente, en degres. Gouttes des mutules
// (section 6.4, ligne "Gouttes des mutules") : diametres de tete des trois
// rangs, du devant vers le dos ; vides entre tetes ; hauteur, normale a la
// sous-face ; axe des gouttes extremes d'un rang depuis le bord du mutule ;
// gouttes par rang (compte) ; evasement du pied, en diametre.
struct MonumentEntablature
{
	MonumentValue architraveHeight, taeniaHeight, regulaHeight, guttaeHeight, architraveFaceHeight;
	MonumentValue friezeHeight, triglyphCapitalHeight;
	MonumentValue corniceHeight, mutulePlateHeight, dripHeight, coronaHeight, filletHeight, crownHeight;
	MonumentValue architraveTopProjection, architraveFootProjection, taeniaProjection, triglyphFace;
	MonumentValue triglyphCapitalBandProjection, triglyphCapitalListelProjection;
	MonumentValue triglyphCapitalListelHeight, triglyphCapitalBandHeight;   // partage, convention de la source
	MonumentValue metopeFace;                                               // nu des metopes
	MonumentValue mutulePlateProjection, dripProjection, coronaProjection, filletProjection, crownProjection;
	MonumentValue innerFace;                                                // face interieure du peristyle
	MonumentValue triglyphWidth;
	MonumentValue metopeWidth;                                              // metope lue : controle
	MonumentDivisions triglyphDivisions;
	MonumentValue channelDepth;                                             // profondeur mesuree : controle de EN11
	MonumentValue regulaProjection, regulaGuttaCount, regulaGuttaDiameter, regulaGuttaGap;
	MonumentValue regulaGuttaTopProjection, regulaGuttaFootProjection;
	MonumentValue mutuleWidth, mutuleDepth;
	MonumentValue soffitSlope;                                              // "°"
	MonumentValue mutuleGuttaFrontDiameter, mutuleGuttaMiddleDiameter, mutuleGuttaRearDiameter;
	MonumentValue mutuleGuttaFrontGap, mutuleGuttaRearGap, mutuleGuttaHeight, mutuleGuttaEdgeAxis;
	MonumentValue mutuleGuttaPerRow, mutuleGuttaFootFlare;
};

// Controles de l'entablement (README sections 6.1 a 6.4 et 12), sans statut ;
// les comptes sont en "1", entiers >= 1. Angle de la frise (README section
// 6.3, ligne "Metopes d'angle") : premiere solution, celle du modele (EN15) :
// centre du triglyphe d'angle au-dela de l'axe d'angle, distance d'angle de
// facade (entraxe d'angle plus ce centre), metopes d'angle de facade et de
// flanc, decalage de l'intermediaire vers l'angle ; seconde solution
// (intermediaire au milieu de la travee) : metopes interieure et exterieure, de
// facade et de flanc. Gouttes des regulae (section 6.1, ligne "gouttes (sous la
// regula)" ; section 12, ligne "Regula") : marge de chaque bout, reste de la
// largeur de la regula, nombre ; dos des mutules depuis l'axe, sous une
// sous-face horizontale (section 6.4, ligne "Profondeur des mutules"). Gouttes
// des mutules (section 6.4, ligne "Gouttes des mutules") : nombre de rangs et
// diviseur du pas (comptes), axes des rangs du milieu et de l'arriere depuis
// l'arete avant, pas en largeur, evasement en rayon, sa valeur non arrondie,
// avant du pied de la goutte avant depuis l'axe. Profondeur sous la pente
// (section 6.4, ligne "Profondeur des mutules") : marge arriere des tetes,
// projection horizontale, dos depuis l'axe. Sous-face du geison (section 6.4,
// ligne "Sous-face du geison") : cotes du pivot, de l'arete avant-haute du
// mutule, du dessous au dos et du haut du bec, depuis le stylobate ; montee ;
// ressaut vertical au dos ; saillie du pivot.
struct MonumentEntablatureControls
{
	MonumentControlValue total, corniceSum, triglyphDivisionSum, frontMetope, flankMetope;
	MonumentControlValue metopeCount, frontTriglyphs, flankTriglyphs;
	MonumentControlValue channelBottom, metopeRecess;
	MonumentControlValue cornerTriglyphOffset, frontCornerDistance, frontCornerMetope, flankCornerMetope;
	MonumentControlValue intermediateShift;
	MonumentControlValue frontMidBayInnerMetope, frontMidBayOuterMetope, flankMidBayInnerMetope, flankMidBayOuterMetope;
	MonumentControlValue regulaGuttaMargin, regulaGuttaShortfall, regulaGuttaCountCheck, mutuleBack;
	MonumentControlValue mutuleGuttaRows, mutuleGuttaPitchCount;
	MonumentControlValue mutuleGuttaMiddleAxis, mutuleGuttaRearAxis, mutuleGuttaPitch;
	MonumentControlValue mutuleRearMargin, mutuleHorizontalDepth, mutuleInclinedBack;
	MonumentControlValue soffitPivotZ, mutuleFrontTopZ, soffitBackZ, soffitRise, geisonBackStep, dripTopZ;
	MonumentControlValue soffitPivotProjection;
	MonumentControlValue mutuleGuttaRadialFlare, mutuleGuttaRadialFlareExact, mutuleGuttaFrontFootProjection;
};

// Membres de la corniche rampante nommes par la suite des hauteurs (README
// section 9, ligne "Corniche rampante : hauteur"), dans l'ordre : "listel",
// "filet", "larmier",
// "gorge de la sous-face (bec)".
enum class MonumentRakingMember { Listel, Fillet, Corona, Drip };

// Suite des hauteurs normales de la corniche rampante (regle R5 du script),
// de haut en bas, telle qu'ecrite.
struct MonumentRakingHeights
{
	std::vector<double>               values;   // > 0, finies, de haut en bas
	std::vector<MonumentRakingMember> kinds;    // meme taille que values
	MonumentUnit                      unit = MonumentUnit::Metre;
	MonumentStatus                    status = MonumentStatus::Missing;   // jamais manquant au document
	std::vector<std::string>          sources;
	std::string                       readme;
};

// Polygone lu par la regle R11 du script : sommets (u[k], h[k]) dans l'ordre du
// README, ferme du dernier au premier.
struct MonumentPolygon
{
	std::vector<double>      u, h;   // meme taille, au moins 3 ; finies et >= 0
	MonumentUnit             unit = MonumentUnit::Metre;
	MonumentStatus           status = MonumentStatus::Missing;   // jamais manquant au document
	std::vector<std::string> sources;
	std::string              readme;
};

// README section 9 : fronton. Hauteur du dessus de la corniche horizontale au
// haut de la corniche rampante dans l'axe, en pieds et pouces (ligne « Hauteur
// du fronton ») ; pente 1 : r, rapport (« Pente des rampants ») ; saillie de la
// corniche rampante depuis le nu du tympan, en pieds et pouces, et nu du tympan
// depuis l'axe des colonnes de la facade ; hauteurs des membres ; section (u
// depuis le nu du tympan, h normale a la pente depuis le dessous de la
// section) ; sima, acroteres et tuiles.
struct MonumentPediment
{
	MonumentValue         apexRise, rakingRun, rakingProjection, tympanumFace;
	MonumentRakingHeights rakingHeights;
	MonumentPolygon       rakingSection;
	MonumentValue         sima;
};

// Couverture (bloc roof, monument/v25 ; registre MO-P13, PA-61 a PA-63), de la partie Roof. Objet sima, sima
// rampante : section en polygone (u depuis le nu du tympan, h normale a la pente depuis le lit) et saillie, le plus
// grand u.
struct MonumentSima
{
	MonumentPolygon section;
	MonumentValue   projection;
};

// Couverture des pans (objet facultatif roof.tiles, monument/v25 ; registre MO-P14, PA-64 a PA-67) : epaisseur de
// la couche, rangs par flanc, rangs pour intervalles d'antefixes, couvre-joints etroits et larges, un large sur
// wideCoverEvery.
struct MonumentRoofTiles
{
	MonumentValue tileThickness, rowCount, tileRows, antefixIntervals, coverWidth, coverHeight, wideCoverWidth,
	              wideCoverHeight, wideCoverEvery;
};

// Egout (objet facultatif roof.eaves, monument/v25 ; registre MO-P15, PA-73 a PA-75) : tuile d'egout (face, dos,
// feuillure) et antefixes (hauteur, largeur et hauteur de la plinthe, epaisseur a la base). Demande roof.tiles.
struct MonumentRoofEaves
{
	MonumentValue face, back, rebate, antefixHeight, antefixPlinthWidth, antefixPlinthHeight, antefixDepth;
};

struct MonumentRoof
{
	MonumentSima sima;
	std::optional<MonumentRoofTiles> tiles;   // absent : sans couverture des pans
	std::optional<MonumentRoofEaves> eaves;   // absent : sans egout ; demande tiles
};

// Controles du fronton (README section 9), sans statut : hauteur ; pente, en
// degres, et pied du haut de la corniche rampante sur le dessus de la corniche
// horizontale, depuis l'axe du temple (eaveHalfSpan, egout du comble) ; hauteur
// de la corniche rampante, normale en pouces et en metres, verticale en pouces
// et en metres ; saillie, nu du tympan, saillies du listel, du larmier et du
// filet du bas, ecart des larmiers.
struct MonumentPedimentControls
{
	MonumentControlValue apexRise, rakingSlope, eaveHalfSpan;
	MonumentControlValue rakingHeight, rakingHeightM, rakingVerticalHeight, rakingVerticalHeightM;
	MonumentControlValue rakingProjection, tympanumFaceM, rakingListelProjection, rakingCoronaProjection;
	MonumentControlValue rakingBottomFilletProjection, rakingCoronaGap;
};

// README section 8 : raffinements optiques. Fleches de la courbure du stylobate
// au milieu de chaque bord, cotes du README (nord, sud, est, ouest), et
// inclinaison des colonnes vers l'interieur, deplacement horizontal du dessus de
// l'abaque d'une colonne courante. Bloc facultatif, sans partie : il ne change
// aucune partie construite par BuildMonumentMesh ; MonumentRefinementSettings le
// convertit a la demande.
struct MonumentRefinements
{
	MonumentValue northSagitta, southSagitta, eastSagitta, westSagitta, columnInclination;
};

// Controles des raffinements (README section 8), sans statut : fleches en
// centimetres, ecrites a cote des pieds ; inclinaison et hauteur de colonne du
// Parthenon dont le README tire l'inclinaison ; montee du champ au centre du
// stylobate. Valeurs par defaut si le bloc est absent.
struct MonumentRefinementControls
{
	MonumentControlValue northSagittaCm, southSagittaCm, eastSagittaCm, westSagittaCm;
	MonumentControlValue parthenonInclination, parthenonColumnHeight, centreLift;
};

struct MonumentData
{
	std::string                        monument;
	MonumentSourceDocument             source;
	std::map<std::string, std::string> sources;   // identifiant -> libelle
	MonumentKrepis                     krepis;
	MonumentPeristyle                  peristyle;
	MonumentColumns                    columns;
	MonumentControls                   controls;
	MonumentColumnControls             columnControls;
	MonumentEntablature                entablature;
	MonumentEntablatureControls        entablatureControls;
	MonumentPediment                   pediment;
	MonumentPedimentControls           pedimentControls;
	MonumentKrepisControls             krepisControls;
	MonumentCella                      cella;
	MonumentCellaControls              cellaControls;
	MonumentInterior                   interior;
	MonumentInteriorControls           interiorControls;
	MonumentEpicranitis                epicranitis;
	MonumentEpicranitisControls        epicranitisControls;
	MonumentPorchExtension             porchExtension;
	MonumentPorchExtensionControls     porchExtensionControls;
	MonumentEastCeiling                eastCeiling;
	MonumentEastCeilingControls        eastCeilingControls;
	MonumentFlankCeilings              flankCeilings;
	MonumentFlankCeilingsControls      flankCeilingsControls;
	MonumentRefinements                refinements;
	MonumentRefinementControls         refinementControls;
	MonumentCellaPlan                  cellaPlan;
	MonumentProstylePorches            prostylePorches;
	MonumentNaosColonnade              naosColonnade;
	MonumentCeilings                   ceilings;
	MonumentRoof                       roof;
	MonumentBlocks                     present;
};

// Lecture stricte d'un document "monument/v25" (json_reader::StrictReader). Leve
// std::runtime_error si le document est refuse ; le message porte chaque refus,
// une ligne chacun, "monument/v25 <chemin> : <motif>". Blocs facultatifs (registre
// MO-P2) : krepis, peristyle, columns, entablature, pediment, cella, interior,
// epicranitis, porchExtension, eastCeiling, flankCeilings, refinements, cellaPlan,
// prostylePorches, naosColonnade, ceilings et roof ; un bloc present porte toutes ses cles, hors des objets
// facultatifs de cellaPlan (crossWalls[i].door, antae), dont la presence est la
// forme du plan (MO-P7), de l'objet facultatif prostylePorches.frieze (frise
// continue, decision P7-1), de l'objet facultatif naosColonnade.thranos (MO-P9) et
// des objets facultatifs ceilings.pteronFlanks (MO-P11) et ceilings.porches (MO-P12) et
// de l'objet facultatif roof.tiles (MO-P14) ;
// un objet facultatif present porte toutes ses cles.
// Refus :
// texte illisible ; cle en double ; schema autre que "monument/v25" ; cle
// inconnue, a tout niveau ; cle absente d'un
// bloc present (controls.frontSum et controls.flankSum exceptees) ; liste de
// cellaPlan qui n'est pas un tableau d'objets ou de valeurs (stepHeights,
// treads, crossWalls, roomLengths), stepHeights vide ("empty array"), crossWalls
// de moins de deux murs ("fewer than 2 cross walls") ; cellaPlan avec cella
// ("excludes block \"cella\"", decision P6-2), naosColonnade avec interior
// ("excludes block \"interior\"", decision P8-1), ceilings avec eastCeiling ou
// flankCeilings ("excludes block \"eastCeiling\"", "excludes block
// \"flankCeilings\"", MO-P10), ceilings sans la frise des porches ("requires
// object \"prostylePorches.frieze\""), prostylePorches et
// naosColonnade sans cellaPlan, ceilings sans prostylePorches ;
// peristyle sans
// controls, controls sans peristyle, krepisControls sans krepis, columnControls
// sans columns, entablatureControls sans entablature, pedimentControls sans
// pediment, cellaControls sans cella, interior sans cella, interiorControls sans
// interior, epicranitis sans cella, epicranitisControls sans epicranitis,
// porchExtension sans epicranitis, porchExtensionControls sans porchExtension,
// eastCeiling sans porchExtension, eastCeilingControls sans eastCeiling,
// flankCeilings sans eastCeiling, flankCeilingsControls sans flankCeilings,
// refinementControls sans refinements, roof sans pediment
// ("requires block \"<partie>\"") ; controle de cellaControls,
// d'interiorControls, d'epicranitisControls, de porchExtensionControls,
// d'eastCeilingControls ou de flankCeilingsControls non fini ; null ; type faux ; status hors des six ; unit hors des neuf,
// "1", "°" ou "ratio" sur une longueur, "ft+in" ailleurs que sur une valeur de
// longueur (suite, polygone, controle, profil), autre que "1" sur un compte,
// autre que "°" sur un angle, autre que "ratio" sur un rapport ; value absente
// pour un statut autre que manquant, presente pour manquant ; longueur, angle ou
// rapport non fini ou <= 0 ; compte non entier ou < 1 ; cote "ft+in" qui n'est
// pas une liste de deux nombres, pieds non entiers ou < 1, pouces < 0 ; identifiant
// de source, cle de la table ou reference d'une valeur, hors de [A-Z][a-z]* ; source inconnue de la table, ou
// entree de la table jamais citee ; lu, mesure ou restitution sans source ; manquant avec une
// source ; readme vide ; sha256 hors de [0-9a-f]{64} ; bytes < 1 ; liste de
// coordonnees de controle vide, coordonnee non finie, ou coordonnees non
// strictement croissantes ; controle de longueur non fini ou <= 0, ou sans
// dimension ; controle de compte autre que "1" ou non entier >= 1 ; profil de
// controle vide, de listes de longueurs differentes, ou de profondeurs non
// strictement croissantes ; suite de divisions ou de hauteurs vide, de listes de
// tailles differentes, de valeur non finie ou <= 0, de mot hors de sa liste, sans
// dimension, ou manquante ; polygone de moins de 3 sommets, de listes u et h de
// tailles differentes, de coordonnee non finie ou < 0, sans dimension, ou
// manquant ; controle d'angle autre que "°" ; objet "provisional" (D3-38), refus
// nommes "<cle>.provisional" : sur une valeur non manquante, statut autre que
// "convention", unite hors des neuf ou autre qu'une longueur scalaire, valeur
// absente, non finie ou <= 0, cle inconnue ; sur une valeur qui n'est pas une
// longueur, "provisional" est une cle inconnue.
MonumentData ParseMonument (std::string_view jsonText);

// Document embarque du monument `name` : "temple-hephaistos"
// (data/temple_hephaistos.json), "temple-ares" (data/temple_ares.json) ou
// "temple-parthenon" (data/temple_parthenon.json), lu une fois. Leve std::invalid_argument, prefixe "Monument : " et nom entre
// apostrophes, pour tout autre nom ; une lecture en echec leve a chaque appel. La
// reference designe un objet statique local : valide pour la duree du programme,
// premiere lecture sure entre fils.
const MonumentData &EmbeddedMonument (std::string_view name);

// EmbeddedMonument ("temple-hephaistos").
const MonumentData &HephaistosMonument ();

// Point du repere du README dans le repere du temple (D2-5, D3-16) :
// (X, Y, Z) = (y, -x, z + stylobateTop), stylobateTop etant la cote du dessus
// du stylobate au-dessus du pied de la krepis (KrepisLayout::stylobateTop).
struct MonumentFramePoint
{
	double x = 0.0, y = 0.0, z = 0.0;
};
MonumentFramePoint TempleFrameFromMonument (double x, double y, double z, double stylobateTop);

// Conversions vers les reglages du temple : facade du README le long de X,
// flancs le long de Y (voir l'en-tete). Levent std::invalid_argument, prefixe
// "Monument : " et cle entre apostrophes ('krepis.thirdStepHeight'), si une
// valeur employee est manquante, si une longueur employee est sans dimension
// (MonumentLength), si un compte n'est pas un entier >= 1, ou si stepCount
// n'est pas 3 (les trois hauteurs de degre du schema). Krepis (KR3, amende par
// la convention Q6) : stylobate, puis lowerSteps de haut en bas, 2e degre,
// 3e degre et euthynteria, assise pleine de hauteur euthynteriaHeight et de
// debord euthynteriaTread sur les deux axes, pied de la krepis a son pied. Les
// reglages rendus ne sont pas valides par la conversion : LayoutKrepis,
// LayoutPeristyle et LayoutTemple les valident.
KrepisSettings    MonumentKrepisSettings (const MonumentData &data);
PeristyleSettings MonumentPeristyleSettings (const MonumentData &data);

// Colonne du README (section 5), courante ou d'angle (corner : diametre
// inferieur cornerLowerDiameter, tout le reste identique, README section 4.4).
// Memes regles d'erreur que MonumentKrepisSettings, plus un refus si
// annuletCount depasse kGreekDoricMaxAnnulets (avant toute allocation) ; reglages non
// valides ici (LayoutTemple et BuildGreekDoricColumnProfile les valident).
// Conversion (R = upperDiameter / 2, A = abacusHalfWidth, retraits depuis le nu
// de l'abaque ; registre classical_orders_implementation.md section 10.6) :
//   - entasis : f = entasisSagitta, zf = entasisHeight lu (GD1) ;
//   - cannelures a trois centres, rapport profondeur / corde
//     fluteDepth / (lowerDiameter sin (pi / N)), au diametre inferieur courant
//     pour les deux jeux (section homothetique, README section 4.4, ligne
//     "Cannelures au pied" ; GD2a) ;
//   - rainure portee par le chapiteau du modele, sous le gorgerin :
//     hypotrachelionHeight = gorgerin + rainure, grooveHeight = rainure (GD3c) ;
//     grooveDepth lue si elle est donnee ou si, manquante, elle porte une
//     provisoire (employee, RF12 ; la colonne ecrete les aretes si
//     elle n'atteint pas le fond des cannelures, GD3e) ; manquante sans provisoire,
//     R (1 - fond des cannelures au sommet) + grooveHeight (GD3d) ;
//   - annelets : annuletCount gradins egaux de hauteur et de retrait, faces
//     verticales et lits horizontaux, face puis lit (GD3a) ; le listel du haut
//     a pour saillie celle du pied de l'echine, au bit pres ;
//   - echine : pied au retrait du sommet des annelets, jonction et tete aux
//     retraits et profondeurs du profil, levre de rayon echinusLipRadius (GD4a) ;
//   - abaque : demi-cote A, soit une saillie A - R (GD5a) ;
//   - resolution : valeurs par defaut des reglages.
GreekDoricColumnSettings MonumentColumnSettings (const MonumentData &data, bool corner);

// Entablement du README (sections 6.1 a 6.4 ; registre EN1, EN2, EN5, EN8, EN9,
// EN11, EN15, EN17 a EN24, classical_orders_implementation.md section 10.10).
// Memes regles d'erreur que les autres conversions (MonumentLength ;
// regulaGuttaCount et mutuleGuttaPerRow comme des comptes), plus les refus
// nommes :
//   - 'entablature.triglyphCapitalBandHeight' si bande + listel s'ecarte de la
//     hauteur du chapiteau de plus de 1e-9 in, longueur de reference ;
//   - 'entablature.triglyphDivisions' si la suite est vide, de listes de tailles
//     differentes, sans demi-canal a chaque bout, avec un demi-canal a
//     l'interieur, sans canal, ou si les canaux, ou les deux demi-canaux, n'ont
//     pas tous la meme largeur ;
//   - 'entablature.soffitSlope' si elle manque, n'est pas en degres, ou n'est pas
//     dans ]0, 90[ degres.
// Onze bandes, de bas en haut, valeurs telles qu'ecrites (EN9) : face
// lisse de l'architrave, inclinee de la saillie du pied a celle du haut ; zone
// des regulae et des gouttes, verticale au nu du haut de l'architrave ; tenia ;
// frise (friezeBand = 3), au nu des metopes, hauteur de la frise moins le
// chapiteau du triglyphe ; bande et listel du chapiteau du triglyphe, continus
// (EN8) ; plaque des mutules, verticale au dos des mutules sous la sous-face
// inclinee (EN21, EN22, D3-67) : avec P = mutulePlateProjection et L = mutuleDepth,
// theta = soffitSlope x pi / 180, dos P - L cos theta, calcule dans l'unite
// commune de P et L puis converti en metres en dernier (un seul produit par le
// pouce pour deux valeurs en pouces), ou depuis P et L en metres si leurs
// unites different (registre section 10.14) ;
// bec sous le larmier ; larmier ; filet ; listel de couronnement. innerFace =
// entablature.innerFace si elle est donnee ou porte une provisoire (MonumentLength,
// RF12), saillie du pied de la face de l'architrave sinon (EN1 en repli, CE-32). Triglyphe : largeur en pieds et pouces,
// face, divisions lues, canal pour tout mot autre que "bande" ; profondeurs par
// l'angle droit (EN11) : canal, la moitie de sa largeur ; demi-canal, sa
// largeur. La profondeur mesuree (channelDepth) n'entre pas. Angle de la frise
// (EN15) : CornerTriglyphEqualMetopes, triglyphe d'angle et deux metopes egales
// dans la travee d'angle (README section 6.3, ligne "Metopes d'angle", premiere
// solution) ; le peristyle garde
// la contraction relevee (MonumentPeristyleSettings), la contraction calculee
// n'etant que rapportee (ReportDoricCorners). Regulae (EN17 a EN20) : hauteur
// regulaHeight, face regulaProjection, regulaGuttaCount gouttes de diametre au
// pied regulaGuttaDiameter (EN19), vide regulaGuttaGap, generatrice avant de
// regulaGuttaFootProjection au pied a regulaGuttaTopProjection en tete, 8 cotes
// (format) ; hauteur des gouttes : zone des regulae moins la regula. Mutules
// (EN21, EN22) : bande 6, largeur en pieds et pouces, face mutulePlateProjection
// (pivot de la sous-face), montee L sin theta, meme regle d'unite que le dos. Gouttes des
// mutules (EN23, EN24, D3-76 a D3-78) : diametres de tete et vides entre tetes lus,
// du devant vers le dos ; mutuleGuttaPerRow par rang ; axes extremes a
// mutuleGuttaEdgeAxis ; hauteur mutuleGuttaHeight ; conicity, radiale, la moitie de
// l'evasement en diametre mutuleGuttaFootFlare ; 8 cotes (format). Reglages non
// valides ici (LayoutTemple et ValidateGreekEntablatureSettings
// les valident).
GreekEntablatureSettings MonumentEntablatureSettings (const MonumentData &data);

// Fronton du README (section 9 ; registre PE1, PE2' a PE4', PE5,
// classical_orders_implementation.md section 10.11) :
//   - apexRise = MonumentLength (apexRise), (pieds x 12 + pouces) x
//     kMonumentInch pour une cote "ft+in", jusqu'au haut de la corniche
//     rampante ;
//   - rakingRun = MonumentRatio (rakingRun), la pente 1 : r ;
//   - tympanumFace = MonumentLength (tympanumFace) ;
//   - rakingSection : un sommet (u, z) par sommet (u[k], h[k]) du polygone, dans
//     son ordre, chaque coordonnee convertie par un seul produit
//     (MonumentMetres) ; u depuis le nu du tympan, z la hauteur normale a la pente.
// La suite des hauteurs (rakingHeights) n'entre pas : elle n'est que confrontee
// au polygone par les tests. La sima (sima), donnee ou manquante, n'entre pas :
// le comble de PE4' n'en porte pas. X_e n'est pas un reglage : la bibliotheque le
// derive de l'anneau, et n'en fait qu'une borne. Memes regles d'erreur que les autres conversions, plus le
// refus nomme 'pediment.rakingSection' si le polygone est manquant, vide, ou de
// listes de tailles differentes. Reglages non valides ici (LayoutTemple et
// ValidateGreekPedimentSettings les valident).
GreekPedimentSettings MonumentPedimentSettings (const MonumentData &data);

// Temple du README : krepis, peristyle, colonne courante, colonne d'angle,
// entablement (MonumentEntablatureSettings) et fronton
// (MonumentPedimentSettings). Sans cella : le temple exterieur, que les
// raffinements acceptent ; la cella s'y ajoute par MonumentCellaSettings.
TempleSettings MonumentTempleSettings (const MonumentData &data);

// Ecart de corde des stations d'un temple du README raffine, en metres (registre
// RF7 : README section 8, "Ordre d'application", cible e*). Constante du
// module : la notation 5e-5 du README n'est pas lue (D3-114).
constexpr double kMonumentChordDeviation = 5e-5;

// Raffinements du README (section 8 ; registre RF7, RF8 et MO2,
// classical_orders_implementation.md sections 10.9 et 10.12), a la demande :
// MonumentTempleSettings ne les pose pas, l'appelant les pose sur le temple
// exterieur,
//   TempleSettings t = MonumentTempleSettings (data);
//   t.refinement = MonumentRefinementSettings (data);
// une cella, un interieur, une epicranitis, un prolongement est ou des
// plafonds refusant le raffinement (contrats CE-9 de classical_temple.h).
// Chaque longueur par MonumentLength, un seul produit ou quotient, la
// provisoire d'une valeur manquante comprise ; cotes du README vers celles du
// temple (MO2) : northSagitta -> sagittaRight, southSagitta -> sagittaLeft,
// eastSagitta -> sagittaFront, westSagitta -> sagittaBack ; columnInclination ->
// inclination ; chordDeviation = kMonumentChordDeviation. Les controles
// (refinementControls) n'entrent pas. Leve std::invalid_argument, prefixe
// "Monument : ", "'refinements'" si le bloc est absent, sinon avec les memes
// regles d'erreur que les autres conversions. Reglages non valides ici
// (ValidateTempleSettings et LayoutTemple les valident).
TempleRefinementSettings MonumentRefinementSettings (const MonumentData &data);

// Cella du README (section 7.8 ; registre CE-1 a CE-9,
// classical_orders_implementation.md section 10.16), sans colonnes de porche :
// chaque longueur par MonumentLength, un seul produit, dans le repere du temple
// (MO2) : est = Front, ouest = Back ; pteronEast -> frontPteron, pteronWest ->
// backPteron, eastCrossWall* -> frontCrossWall*, westCrossWall* ->
// backCrossWall*, eastAntaRetreat -> frontAntaRetreat, westAntaRetreat ->
// backAntaRetreat, pronaosColumnAxis -> frontPorchAxis, opisthodomosColumnAxis ->
// backPorchAxis ; doorJambOffset, depuis le nu interieur du mur sud (y < 0 au
// README, X < 0 au temple), est celui du mur Left. Les autres cles gardent leur
// nom. Memes regles d'erreur que les autres conversions ; reglages non valides
// ici (LayoutGreekCella et LayoutTemple les valident).
CellaSettings MonumentCellaSettings (const MonumentData &data);

// Colonnes des porches (registre CE-6) : la colonne courante du README
// (MonumentColumnSettings (data, false)), diametre inferieur
// cella.porchColumnDiameter et hauteur cella.porchColumnHeight ; le chapiteau et
// le diametre superieur sont ceux du peristyle (README section 7.3, section 11
// point 4), le fut seul est raccourci ; cannelures au meme rapport profondeur /
// corde, entasis mise a l'echelle du fut : fleche et cote du maximum
// multipliees par le rapport des hauteurs de fut, porche sur peristyle. Ecart
// des axes : cella.porchColumnOffset. Memes regles d'erreur que
// MonumentColumnSettings.
GreekPorchColumnsSettings MonumentPorchSettings (const MonumentData &data);

// Interieur du README (section 7.9 ; registre CE-15 et suivantes,
// classical_orders_implementation.md section 10.16) : longueurs par
// MonumentLength, dans le repere du temple (MO2) : eastAxisOffset ->
// frontAxisOffset, westAxisOffset -> backAxisOffset ; les autres cles gardent
// leur nom. Colonnes de chaque etage (registre CE-16 a CE-18), depuis la
// colonne courante du README (MonumentColumnSettings (data, false)) :
//   - diametres inferieur et superieur et hauteur lus ; fluteCount cannelures,
//     au rapport profondeur / corde du peristyle (section homothetique) ;
//   - entasis : fleche multipliee par le rapport des diametres inferieurs,
//     cote du maximum par le rapport des hauteurs de fut (meme position
//     relative sur le fut) ;
//   - chapiteau : hauteurs de ses membres (rainure, gorgerin, annelets, droite
//     et levre de l'echine, abaque) multipliees par kh = hauteur lue / hauteur
//     du chapiteau du peristyle ; saillies depuis le sommet du fut (GD5)
//     multipliees par kp = (abaque lu / 2 - diametre superieur lu / 2) /
//     saillie de l'abaque du peristyle, si bien que l'abaque est celui lu et
//     contient l'echine reduite ; rayon de la levre multiplie par le rapport
//     des demi-cordes jonction-tete (arc semblable) ; rainure par GD3d sur le
//     nouveau fut.
// Memes regles d'erreur que les autres conversions (fluteCount comme un
// compte) ; reglages non valides ici (LayoutGreekNaosInterior et LayoutTemple
// les valident).
NaosInteriorSettings MonumentInteriorSettings (const MonumentData &data);

// Couronnement du README (section 7.10 ; registre CE-23 et suivantes) : chaque
// longueur par MonumentLength (les pouces de [S] convertis par un seul produit),
// les cles gardent leur nom. Memes regles d'erreur que les autres conversions ;
// reglages non valides ici (LayoutGreekEpicranitis et LayoutTemple les
// valident).
EpicranitisSettings MonumentEpicranitisSettings (const MonumentData &data);

// Prolongement est du README (section 7.10) : eastSpan par MonumentLength.
// Memes regles d'erreur ; reglage non valide ici (LayoutGreekPorchExtension).
PorchExtensionSettings MonumentPorchExtensionSettings (const MonumentData &data);

// Plafond est du README (section 7.11 ; registre CE-32 et suivantes) : chaque
// longueur par MonumentLength (les pouces de [S] convertis par un seul produit),
// beamCount et cofferRows comme des comptes (RequiredCount, comme fluteCount) ;
// corniceHeight, corniceProjection, bandHeight et corniceDepth vont a
// EastCeilingSettings::cornice, cofferPitch, cofferOpening, cofferFrame et
// cofferDepth a EastCeilingSettings::coffers. Memes regles d'erreur que les
// autres conversions ; reglages non valides ici (LayoutGreekEastCeiling et
// LayoutTemple les valident).
EastCeilingSettings MonumentEastCeilingSettings (const MonumentData &data);

// Plafonds des flancs du README (section 7.11) : longueurs par MonumentLength,
// comptes comme fluteCount ; est et ouest du README deviennent front et back du
// temple (MO2) : eastBeamCount -> frontBeamCount, westBeamCount ->
// backBeamCount. Memes regles d'erreur ; reglages non valides ici.
FlankCeilingSettings MonumentFlankCeilingSettings (const MonumentData &data);

// Cella generalisee du README (bloc cellaPlan ; registre CG-1 a CG-8, MO-P7) :
// chaque longueur par MonumentLength, un seul produit, dans le repere du temple
// (MO2) : est = Front, ouest = Back ; pteronEast -> frontPteron, pteronWest ->
// backPteron, eastWallPosition -> frontWallPosition, westWallPosition ->
// backWallPosition, treads[k].east -> front, west -> back, flank -> side ; les
// listes gardent leur ordre (degres du bas vers le haut, murs et salles d'est
// en ouest, soit d'avant en arriere). Salles : la longueur absente (nullopt) est
// inseree au rang deducedRoom - 1, les longueurs donnees occupant les autres
// rangs dans leur ordre ; naosRoom - 1 devient naosRoom. Leve
// std::invalid_argument, prefixe "Monument : ", "'cellaPlan'" si le bloc est
// absent, "'cellaPlan.deducedRoom'" si le rang depasse roomLengths.size () + 1,
// sinon avec les memes regles d'erreur que les autres conversions (deducedRoom
// et naosRoom comme des comptes, champs indices : 'cellaPlan.stepHeights[1]',
// 'cellaPlan.crossWalls[2].door.width'). Reglages non valides ici
// (LayoutGreekCellaPlan et LayoutTemple les valident, refus "Cella :
// 'cellaPlan.<champ>'" dans le repere du temple).
CellaPlanSettings MonumentCellaPlanSettings (const MonumentData &data);

// Porches prostyles du README (bloc prostylePorches ; registre CG-9 a CG-13,
// PA-20, PA-21) : est -> front, ouest -> back (MO2). Colonne de chaque porche
// par la mise a l'echelle CE-16/17 de la colonne courante du README
// (MonumentColumnSettings (data, false)), comme une colonne de l'interieur
// (MonumentInteriorSettings) : diametres, hauteur, chapiteau, abaque et
// cannelures du porche, rainure par GD3d. columnCount comme un compte ;
// meanSpacing lu seulement avec au moins quatre colonnes (0 sinon). Leve
// std::invalid_argument, prefixe "Monument : ", "'prostylePorches'" si le bloc
// est absent, sinon avec les memes regles d'erreur que les autres conversions.
// Reglages non valides ici (LayoutGreekProstylePorches et LayoutTemple).
ProstylePorchesSettings MonumentProstylePorchesSettings (const MonumentData &data);

// Frise continue de la cella du README (objet prostylePorches.frieze, decision
// P7-1 ; registre MO-P8, CG-16, PA-30 a PA-33) : les trois hauteurs, telles
// quelles.
// Leve std::invalid_argument, prefixe "Monument : ", "'prostylePorches'" si le
// bloc est absent, "'prostylePorches.frieze'" si l'objet l'est, sinon avec les
// memes regles d'erreur que les autres conversions
// ('prostylePorches.frieze.friezeHeight'). Reglages non valides ici
// (LayoutGreekCellaFrieze et LayoutTemple).
CellaFriezeSettings MonumentCellaFriezeSettings (const MonumentData &data);

// Colonnade interieure du naos du README (bloc naosColonnade ; registre MO-P9,
// CG-18, PA-35 a PA-41) : chaque cle sous son nom, dans le repere du temple
// (MO2 : le nu arriere du mur est est celui du mur avant du naos, l'entraxe du
// bout ouest celui du bout arriere). Colonnes inferieure et superieure par la
// mise a l'echelle CE-16/17 de la colonne courante du README
// (MonumentColumnSettings (data, false)), comme une colonne d'un porche
// prostyle : diametres, hauteur, chapiteau, abaque et cannelures de l'etage,
// rainure par GD3d. Comptes comme des comptes ; flank.meanSpacing lu seulement
// avec au moins trois colonnes par flanc, back.meanSpacing avec au moins deux
// au fond (0 sinon) ; thranos.height dans thranosHeight si l'objet est present,
// sans thranos sinon. Leve std::invalid_argument, prefixe "Monument : ",
// "'naosColonnade'" si le bloc est absent, sinon avec les memes regles d'erreur
// que les autres conversions, dans l'ordre du document
// ('naosColonnade.lowerColumn.fluteCount', 'naosColonnade.thranos.height').
// Reglages non valides ici (LayoutGreekNaosColonnade et LayoutTemple).
NaosColonnadeSettings MonumentNaosColonnadeSettings (const MonumentData &data);

// Plafonds des pteras est et ouest du README (bloc ceilings, objet
// pteronEastWest ; registre MO-P10, CG-20, PA-44 a PA-51) : chaque longueur par
// MonumentLength, chaque cle sous son nom, dans l'ordre du document ; comptes
// comme des comptes (eastBeamCount, westBeamCount, cofferRows, cofferColumns).
// Est = avant (MO2) : eastBeamCount -> pteron Front, eastInnerSlabWidth -> sa
// dalle interieure. Leve std::invalid_argument, prefixe "Monument : ",
// "'ceilings'" si le bloc est absent, sinon avec les memes regles d'erreur que
// les autres conversions ('ceilings.pteronEastWest.beamLength'). Avec l'objet
// pteronFlanks (MO-P11), PteronCeilingSettings::flanks, de meme, dans l'ordre du
// document ('ceilings.pteronFlanks.slabPitch') ; sans lui, absents. Avec l'objet
// porches (MO-P12), PteronCeilingSettings::porches, de meme ; wallBearing par
// MonumentRatio ('ceilings.porches.wallBearing') ; sans lui, absents. Reglages non
// valides ici (LayoutGreekPteronCeilings et LayoutTemple).
PteronCeilingSettings MonumentCeilingsSettings (const MonumentData &data);

// Sima rampante du README (bloc roof, objet sima ; registre MO-P13, PA-61) : section en metres (un produit par
// coordonnee, MonumentMetres) et saillie. Leve std::invalid_argument "Monument : 'roof' : bloc absent du
// document" si le bloc est absent ; "Monument : 'roof.sima.section' manquante, vide, ou de listes u et h de
// tailles differentes" ; les refus de conversion de 'roof.sima.projection' ; avec une hauteur 'pediment.sima'
// lue, "Monument : 'roof.sima.section' : hauteur ... " si le plus grand h s'en ecarte de plus d'une
// demi-unite du troisieme chiffre decimal, 0,0005 dans l'unite de 'pediment.sima', en pouces pour une cote en
// pieds et pouces (registre CG-23). Reglages
// non valides ici (ValidateGreekSimaSettings et LayoutTemple).
GreekSimaSettings MonumentSimaSettings (const MonumentData &data);

// Couverture des pans du README (objet facultatif roof.tiles ; registre MO-P14) : longueurs en metres, comptes
// par RequiredCount, dans l'ordre du document ('roof.tiles.tileThickness' ... 'roof.tiles.wideCoverEvery'). Sans
// l'objet, std::nullopt. Leve std::invalid_argument "Monument : 'roof' : bloc absent du document" si le bloc
// est absent, sinon avec les memes regles d'erreur que les autres conversions. Reglages non valides ici
// (ValidateGreekRoofTileSettings et LayoutTemple).
std::optional<GreekRoofTileSettings> MonumentRoofTileSettings (const MonumentData &data);

// Egout du README (objet facultatif roof.eaves ; registre MO-P15) : longueurs en metres, dans l'ordre du document
// ('roof.eaves.face' ... 'roof.eaves.antefixDepth'). Sans l'objet, std::nullopt. Leve std::invalid_argument
// "Monument : 'roof' : bloc absent du document" si le bloc est absent, sinon avec les memes regles d'erreur que
// les autres conversions. Reglages non valides ici (ValidateGreekRoofEavesSettings et LayoutTemple).
std::optional<GreekRoofEavesSettings> MonumentRoofEavesSettings (const MonumentData &data);

// ============================================================================
//  Mode partiel : seules les parties completement renseignees sont construites
// ============================================================================
//
// Registre MO-P1 a MO-P6 (classical_orders_implementation.md section 10.13).
// Dependances (MO-P3, table, chaque partie avec toutes ses dependances, dans
// l'ordre de l'enumeration) : peristyle <- krepis ; colonnes <- krepis,
// peristyle ; entablement <- krepis, peristyle, colonnes ; fronton <- krepis,
// peristyle, colonnes, entablement ; cella <- krepis ; porches <- krepis,
// peristyle, colonnes, cella ; interieur <- krepis, peristyle, colonnes, cella
// (ses colonnes derivent de celle du peristyle) ; epicranitis <- krepis, cella ;
// prolongement est <- krepis, peristyle, colonnes, entablement, cella,
// epicranitis (il pose sur les abaques et bute contre l'anneau) ; plafond est <-
// les memes, plus le prolongement est (il pose sur son couronnement et bute
// contre l'anneau) ; plafonds des flancs <- les memes, plus le plafond est
// (grille des caissons, dessous des dalles) ; plafonds des pteras (Ceilings,
// MO-P10) <- krepis, peristyle, colonnes, entablement, cella, porches (ils
// posent sur le thranos de la frise des porches et butent contre l'anneau) ;
// couverture (Roof, MO-P13) <- krepis, peristyle, colonnes, entablement, fronton
// (la sima pose sur la corniche rampante).
// Aucun plafond ne depend du fronton
// ni de l'interieur : sans fronton, pas de comble ni de poche. Pour les cinq
// premieres parties, c'est la chaine
// krepis <- peristyle <- colonnes <- entablement <- fronton. Une partie est
// complete quand son bloc est present et que toutes les cles que sa conversion
// consomme sont renseignees (MO-P1) ; une cle lue sans reglage (pediment.sima,
// donnee ou manquante, PE4' ; avec un bloc roof, elle controle la hauteur de la
// sima, CG-23) n'est pas consommee, ni une cle facultative, a
// repli : columns.grooveDepth (GD3d), entablature.innerFace (EN1). Cella et porches partagent le bloc cella, ou,
// pour la cella generalisee (MO-P7), la cella est le bloc cellaPlan et les porches le bloc prostylePorches ; l'interieur
// est le bloc interior, ou, sur la cella generalisee, le bloc naosColonnade (MO-P9) ;
// l'epicranitis, le prolongement est et les plafonds ont chacun le leur
// (epicranitis, porchExtension, eastCeiling, flankCeilings), et les plafonds des
// pteras le bloc ceilings, sur la cella generalisee. Une partie n'est
// construite que si elle est complete et que toutes ses dependances le sont. Le
// peristyle n'a pas de geometrie propre (MO-P4) : sans colonnes, il n'est que
// valide par LayoutPeristyle (MO-P5).

enum class MonumentPart
{
	Krepis, Peristyle, Columns, Entablature, Pediment, Cella, Porches, Interior, Epicranitis, PorchExtension,
	EastCeiling, FlankCeilings, Ceilings, Roof
};

constexpr std::size_t kMonumentPartCount = 14;

// Dependances de `part` (MO-P3), dans l'ordre de l'enumeration.
std::vector<MonumentPart> MonumentPartDependencies (MonumentPart part);

// Built : construite. CompleteNotBuilt : complete, dependances completes, sans
// geometrie (peristyle sans colonnes, valide par LayoutPeristyle). Incomplete :
// bloc present, cles consommees manquantes (missingKeys). Absent : bloc absent.
// Blocked : complete, une dependance ne l'est pas (blockedBy). Un bloc absent
// est Absent et un bloc incomplet Incomplete, quelles que soient ses dependances.
enum class MonumentPartState { Built, CompleteNotBuilt, Incomplete, Absent, Blocked };

struct MonumentPartReport
{
	MonumentPart              part = MonumentPart::Krepis;
	MonumentPartState         state = MonumentPartState::Absent;
	std::vector<std::string>  missingKeys;   // Incomplete : cles consommees manquantes, ordre du document
	std::optional<MonumentPart> blockedBy;   // Blocked : premiere dependance non complete, dans l'ordre de la table
};

struct MonumentBuild
{
	std::unique_ptr<Mesh>                              mesh;     // jamais nul ; vide si aucune partie n'est construite
	std::vector<TempleMeshPart>                        parts;    // plages du maillage, comme BuildTempleMesh
	std::array<MonumentPartReport, kMonumentPartCount> report;   // indice : static_cast<int> (MonumentPart)
};

// Cles consommees par la conversion de `part` et manquantes sans provisoire dans `data`, chemin
// complet ("columns.height"), dans l'ordre du document : toutes les cles
// consommees si le bloc est absent. Une suite (entablature.triglyphDivisions) ou
// un polygone (pediment.rakingSection) est manquant si son statut l'est ou s'il
// est vide. Cles consommees : krepis 10 (toutes sauf cornerMargin), peristyle 6,
// colonnes 21 (toutes sauf grooveDepth, facultative a repli), entablement 45 (toutes sauf
// architraveHeight, corniceHeight, innerFace, facultative a repli, metopeWidth et
// channelDepth),
// fronton 4 (apexRise, rakingRun, tympanumFace, rakingSection), cella 30 (toutes
// sauf porchColumnDiameter et porchColumnOffset), porches 3 (porchColumnDiameter,
// porchColumnHeight, porchColumnOffset), la hauteur consommee aussi par la cella
// (pied de l'architrave des porches) ; les axes des porches sont lus par la
// cella, dont les porches dependent ; interieur 26 (toutes) ; epicranitis 6
// (toutes) ; prolongement est 1 (eastSpan). Cella generalisee (MO-P7) : toutes les
// valeurs du bloc cellaPlan, chemins indices ('cellaPlan.stepHeights[0]',
// 'cellaPlan.crossWalls[1].door.width') ; porches prostyles : toutes celles du
// bloc prostylePorches, frise comprise quand elle est presente
// ('prostylePorches.frieze.friezeHeight'), sauf meanSpacing d'un porche dont
// columnCount a une valeur inferieure a 4. Sans bloc cella ni cellaPlan, la cella liste les cles
// du bloc cella ; sans bloc cella ni prostylePorches, les porches de meme. Colonnade
// du naos (MO-P9) : toutes les valeurs du bloc naosColonnade, dans l'ordre du
// document, thranos compris quand il est present ('naosColonnade.thranos.height'),
// sauf flank.meanSpacing si flank.columnCount a une valeur inferieure a 3 et
// back.meanSpacing si back.columnCount a une valeur inferieure a 2 ; sans bloc
// interior ni naosColonnade, l'interieur liste les cles du bloc interior.
// Plafonds des pteras (MO-P10) : les 20 valeurs de ceilings.pteronEastWest, dans
// l'ordre du document ('ceilings.pteronEastWest.beamLength'). Couverture
// (MO-P13) : 'roof.sima.section' puis 'roof.sima.projection', puis, avec l'objet
// tiles (MO-P14), ses neuf valeurs dans l'ordre du document.
std::vector<std::string> MissingMonumentKeys (const MonumentData &data, MonumentPart part);

// Cles que la conversion de `part` consomme dans `data`, manquantes ou non : celles de MissingMonumentKeys, dans le
// meme ordre, puis la cle facultative a repli de la partie si elle est donnee ou porte une provisoire
// (columns.grooveDepth, entablature.innerFace). Vide si la partie est absente du document.
std::vector<std::string> ConsumedMonumentKeys (const MonumentData &data, MonumentPart part);

// Statut et sources d'une valeur, d'une suite ou d'un polygone, tels que le document les ecrit : une valeur manquante
// reste Missing, meme si elle porte une provisoire.
struct MonumentOrigin
{
	MonumentStatus           status = MonumentStatus::Missing;
	std::vector<std::string> sources;   // identifiants de MonumentData::sources, ordre du document
};

// Origine de chaque cle de ConsumedMonumentKeys, toutes parties reunies.
std::map<std::string, MonumentOrigin> MonumentOrigins (const MonumentData &data);

// Document prive de la partie `part` : son bloc et ses controles retires
// (drapeau faux, valeurs par defaut), puis, de proche en proche, tout bloc qui
// exigeait un bloc retire (table MO-P2 du lecteur : controles, interieur et
// epicranitis sur la cella, prolongement est sur l'epicranitis). Cella et
// Porches retirent le meme bloc, cella ; avec la cella generalisee, Cella retire
// cellaPlan et, par MO-P2, prostylePorches, et Porches retire prostylePorches,
// frise comprise ; Interior retire interior, ou naosColonnade sans lui (retire aussi,
// par MO-P2, avec cellaPlan). Porches retire en outre naosColonnade quand la
// colonnade serait construite et que son dessus n'est pas strictement sous celui
// des murs : sans frise, le temple la refuserait (CG-19, decision D2) ; ce calcul
// pose la krepis, le plan et la colonnade, dont les refus remontent tels quels.
// Ceilings retire ceilings ; Porches et Cella le retirent aussi, par MO-P2
// (ceilings demande prostylePorches). Roof retire roof ; Pediment le retire
// aussi, par MO-P2 (roof demande pediment). Le resultat respecte MO-P2.
MonumentData MonumentWithoutPart (const MonumentData &data, MonumentPart part);

// Temple exterieur du document : MonumentWithoutPart (data, Cella), qui retire la
// cella (in antis ou generalisee), les porches, l'interieur, l'epicranitis, le
// prolongement est, les plafonds et la colonnade du naos, avec leurs controles ; ces
// parties sont alors Absent au rapport.
MonumentData MonumentExterior (const MonumentData &data);

// Rapport des quatorze parties, celui que BuildMonumentMesh rend, sans maillage ni
// validation : Absent, Incomplete (missingKeys), Blocked (blockedBy, premiere
// dependance non complete dans l'ordre de la table), Built pour une partie
// complete dont toutes les dependances le sont, sauf le peristyle :
// CompleteNotBuilt quand les colonnes ne sont pas construites. Leve d'abord
// std::invalid_argument "Monument : '<bloc>' demande le bloc '<bloc>'" si les
// drapeaux `present` contredisent les dependances de blocs du lecteur (MO-P2),
// par la meme table : un MonumentData modifie a la main ne peut pas presenter un
// bloc sans celui qu'il exige. Puis, dans cet ordre, "Monument : 'cellaPlan' et
// 'cella' s'excluent", "Monument : 'naosColonnade' et 'interior' s'excluent",
// "Monument : 'ceilings' et 'eastCeiling' s'excluent" (de meme avec
// 'flankCeilings', MO-P10) et "Monument : 'ceilings' demande la frise des
// porches ('prostylePorches.frieze')".
std::array<MonumentPartReport, kMonumentPartCount> ReportMonumentParts (const MonumentData &data);

// Bloc present qui exclut la partie `part` (P9-18) : nullptr si la partie est presente, ou si l'un de ses blocs
// (Cella : cella ou cellaPlan ; Porches : cella ou prostylePorches ; Interior : interior ou naosColonnade ; les
// autres, le bloc du meme nom) n'est exclu par aucun bloc present ; sinon le bloc present qui exclut son premier
// bloc. Un bloc est exclu par un bloc present de la table des blocs exclusifs du lecteur (decisions P6-2, P8-1,
// registre MO-P10), ou, transitivement, s'il exige (table des dependances de blocs, MO-P2) un bloc exclu : au
// Parthenon, epicranitis (exige cella) et porchExtension (exige epicranitis) par cellaPlan (decision F2). Une partie
// exclue est Absent au rapport ; les rapports a l'utilisateur (GreekTempleMonumentWarning, opus) ne la listent pas
// parmi les absentes. Ne valide pas le document.
const char *MonumentPartExcludedBy (const MonumentData &data, MonumentPart part);

// Maillage des parties construites et rapport des quatorze parties. Aiguillage :
//   - colonnes construites : TempleSettings des parties construites
//     (entablement, fronton, cella, interieur, epicranitis, prolongement est,
//     plafond est et plafonds des flancs seulement s'ils le sont ; colonnes des
//     porches avec la cella si les porches le sont), puis BuildTempleMesh ; les
//     quatorze parties construites,
//     exactement BuildTempleMesh de MonumentTempleSettings (data) augmente de
//     MonumentCellaSettings (data), de MonumentPorchSettings (data), de
//     MonumentInteriorSettings (data), de MonumentEpicranitisSettings (data), de
//     MonumentPorchExtensionSettings (data), de MonumentEastCeilingSettings
//     (data) et de MonumentFlankCeilingSettings (data), ou, pour la cella
//     generalisee, de MonumentCellaPlanSettings (data) (TempleSettings::cellaPlan)
//     et de MonumentProstylePorchesSettings (data) (prostylePorches), avec sa frise,
//     de MonumentCellaFriezeSettings (data) (cellaFrieze), et, avec sa colonnade,
//     de MonumentNaosColonnadeSettings (data) (naosColonnade), et, avec ses
//     plafonds, de MonumentCeilingsSettings (data) (pteronCeilings) ; sans cella au document,
//     exactement BuildTempleMesh (MonumentTempleSettings (data)) ; dans les deux
//     cas, avec la couverture construite, augmente de MonumentSimaSettings (data)
//     (TempleSettings::sima), de MonumentRoofTileSettings (data)
//     (TempleSettings::roofTiles) et de MonumentRoofEavesSettings (data)
//     (TempleSettings::roofEaves) ;
//   - sinon krepis construite : LayoutPeristyle si le peristyle est complete
//     et non bloque, puis BuildKrepisMesh, une partie KrepisStep par degre
//     (adresse KrepisStep, index du degre, 16 sommets et 12 faces chacune),
//     puis, si la cella est construite, ses pieces (LayoutGreekCella,
//     BuildGreekCellaPieces ; adresse TempleAddressOf), sans colonnes de porche,
//     puis, si l'epicranitis est construite, ses pieces (LayoutGreekEpicranitis,
//     BuildGreekEpicranitisPieces), sans controle contre l'anneau ; pour la
//     cella generalisee, ses pieces (LayoutGreekCellaPlan,
//     BuildGreekCellaPlanPieces ; adresse TempleAddressOf), sans porches ;
//   - sinon maillage vide.
// Le refus MO-P2 de ReportMonumentParts, puis les exceptions des conversions et des validations (LayoutPeristyle,
// LayoutKrepis, LayoutTemple) remontent telles quelles. Le peristyle construit
// avec les colonnes est Built. TE3 et TE4 (pieds sur le stylobate, colonnes
// disjointes) ne sont controles qu'avec les colonnes.
MonumentBuild BuildMonumentMesh (const MonumentData &data);

} // namespace classical
} // namespace cgarchi
