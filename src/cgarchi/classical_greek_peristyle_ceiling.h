#pragma once

#include <array>
#include <cfloat>
#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

#include <cgarchi/classical_greek_cella_frieze.h>
#include <cgarchi/classical_greek_pediment.h>
#include <cgarchi/classical_krepis.h>
#include <cgarchi/classical_peristyle.h>

class Mesh;

namespace cgarchi
{
namespace classical
{

// ============================================================================
//  Plafonds des pteras est et ouest de la cella generalisee : poutres
//  longitudinales, blocs intermediaires et dalles a caissons
// ============================================================================
//
// Pose sur la frise de la cella (CellaFriezeLayout, thranos des porches) et
// contre la face interieure de l'anneau de l'entablement. Repere du temple
// (classical_temple.h, D2-5) : X le long de la facade, Y en profondeur, facade
// avant (est) en Y < 0 ; cotes Z absolues. Les reglages sont des longueurs de
// segments, sans signe ; les positions signees en sont deduites
// (LayoutGreekPteronCeilings). Les champs des refus sont ceux de l'objet
// 'ceilings.pteronEastWest' du format (registre MO-P10, CG-20, PA-48 a PA-51).
//
// Disposition de chaque pteron, avant (Front, est) et arriere (Back, ouest),
// symetriques par rapport a Y = 0, R = demi-profondeur de la face interieure de
// l'anneau, L = beamLength :
//   - poutres paralleles a Y, axes en X centres sur Y : (k - (n - 1) / 2)
//     beamSpacing, un seul produit ; de |Y| = R (contre l'anneau) a R - L (bout
//     sur le thranos du porche) ; pied sur le dessus du thranos de la frise
//     (CellaFriezeLayout::top), dessus a + beamHeight ;
//   - travees en X entre les faces des poutres voisines, et, aux bouts, de la
//     face de la poutre extreme a la face interieure de l'anneau ;
//   - deux blocs intermediaires par travee, de la longueur de la travee, de
//     largeur blockWidth en Y : l'un contre l'anneau (|Y| de R - blockWidth a
//     R), l'autre au bout des poutres (|Y| de R - L a R - L + blockWidth) ; pied
//     des poutres, dessus a + blockHeight (PA-50) ;
//   - une dalle par travee (CE-38) : en X, de l'axe d'une poutre + g a l'axe de
//     la suivante - g, g = (beamSpacing - slabLength) / 2, et, aux travees de
//     bout, de l'axe de la poutre extreme +- g a la face de l'anneau ; en Y,
//     depuis la face du bloc cote anneau (|Y| = R - blockWidth) vers le porche,
//     sur la somme des trois largeurs (dalle interieure eastInnerSlabWidth a
//     l'avant, slabInnerWidth a l'arriere, PA-45) ; du dessus des poutres a
//     + slabThickness (PA-51) ;
//   - caissons a deux ressauts (CE-37) : ouverture carree cofferOpening, fond
//     cofferFloor (cadre (ouverture - fond) / 2), profondeur cofferDepth ; en
//     X, cofferRows caissons par dalle, centres, au pas
//     (slabLength - ouverture - 2 cofferMargin) / (cofferRows - 1) ; en Y,
//     cofferColumns caissons au pas uniforme sur la largeur de la dalle de la
//     travee (PA-48) ;
//   - poche du comble (CE-34) : emprise X de la face interieure de l'anneau a
//     l'autre, Y celle des poutres, plafond le dessus des dalles.
//
// Pteras nord et sud, facultatifs (PteronFlankSettings, CG-21, PA-52 a PA-56),
// a gauche (Left, X < 0) et a droite (Right, X > 0), symetriques par rapport a
// X = 0 ; W = nu exterieur des murs lateraux (CellaFriezeLayout::wallOuter) :
//   - en Y, des bouts des poutres des pteras est et ouest a l'autre :
//     [-(R - L), R - L] (PA-52) ;
//   - un bloc continu par flanc, au nu exterieur du mur : |X| de W - blockWidth
//     a W, pied sur le dessus du thranos de la frise, dessus a + blockHeight
//     (PA-53) ;
//   - un solide de dalles-poutres par flanc, joints non modelises (CG-21) : |X|
//     du nu interieur du bloc (W - blockWidth) a la face interieure de l'anneau,
//     du dessus du bloc a + slabThickness (PA-54) ; slabCount dalles-poutres,
//     l'entier le plus proche de 2 (R - L) / slabPitch, au pas uniforme
//     2 (R - L) / slabCount, l'egalite a un demi-pas arrondie vers le haut
//     (std::round, PA-56) ;
//   - caissons a deux ressauts (CE-37) : en X, cofferRows caissons au pas
//     uniforme sur la portee libre, de W a la face interieure de l'anneau ; en
//     Y, un caisson centre par dalle-poutre (PA-55) ;
//   - poche du comble (CE-34) : emprise X du solide, Y celle du flanc, plafond
//     le dessus du solide.
//
// Porches, facultatifs (PorchCeilingSettings, CG-22, PA-46, PA-47, PA-57 a
// PA-60), avant (Front, pronaos) et arriere (Back, opisthonaos), entre les
// retours (CellaFriezeLayout::returnInner) ; murs : le premier mur transversal
// pour le porche avant, le dernier pour le porche arriere :
//   - poutres paralleles a Y, axes en X centres sur 0 : (k - (n - 1) / 2)
//     beamSpacing, un seul produit ;
//   - demi-poutres le long des retours, de largeur halfBeamWidth, en saillie de
//     halfBeamOverhang sur la face interieure des retours ;
//   - en Y, poutres et demi-poutres des bouts des poutres des pteras est et
//     ouest (|Y| = R - L) jusque dans le mur transversal, a 1 / wallBearing de
//     son epaisseur depuis son nu cote porche (PA-58) ; pied sur le dessus du
//     thranos de la frise, dessus a + beamHeight ;
//   - une dalle par travee : en X, de l'axe d'une poutre + slabRib a l'axe de la
//     suivante - slabRib, et, aux travees de bout, jusqu'a l'axe de la
//     demi-poutre - slabRib ; en Y, du nu du mur cote porche a la face
//     interieure du thranos du porche ; du dessus des poutres a + slabThickness
//     (PA-59) ;
//   - caissons a deux ressauts (CE-37) : en X, cofferRows caissons au pas
//     uniforme sur la dalle ; en Y, cofferColumns caissons au pas uniforme sur
//     la dalle (PA-60) ;
//   - poche du comble (CE-34) : emprise X des dalles, Y du nu du mur cote
//     porche aux bouts des poutres des pteras est et ouest, au contact de la
//     poche du pteron ; plafond le dessus des dalles.

// Bornes d'interface, pas des valeurs du domaine. Une cote X ajoute au plus
// kPteronCeilingMaxBeams + 3 termes bornes par kKrepisMaxLength ; une cote Y,
// au plus six ; une cote Z, au plus trois a celle du thranos de la frise : elle
// reste finie en float.
constexpr std::size_t kPteronCeilingMaxBeams = 64;
constexpr std::size_t kPteronCeilingMaxCoffers = 64;
static_assert ((kPteronCeilingMaxBeams + 3) * kKrepisMaxLength < FLT_MAX,
              "une cote des plafonds des pteras doit rester finie en float");
constexpr std::size_t kPteronFlankMaxSlabs = 256;

// Pteras nord et sud ; champs des refus : ceux de l'objet
// 'ceilings.pteronFlanks' du format (registre MO-P11, CG-21, PA-52 a PA-56).
struct PteronFlankSettings
{
	double slabPitch = 0.0;                          // pas vise des dalles-poutres, en Y
	double slabThickness = 0.0;
	double cofferOpening = 0.0, cofferFloor = 0.0;   // cotes carrees
	double cofferDepth = 0.0;
	std::size_t cofferRows = 0;                      // par dalle-poutre, en X ; de 1 a kPteronCeilingMaxCoffers
	double blockWidth = 0.0, blockHeight = 0.0;      // bloc cote mur : largeur en X, hauteur
};

// Porches ; champs des refus : ceux de l'objet 'ceilings.porches' du format
// (registre MO-P12, CG-22, PA-46, PA-47, PA-57 a PA-60).
struct PorchCeilingSettings
{
	std::size_t beamCount = 0;                       // poutres par porche, de 1 a kPteronCeilingMaxBeams
	double beamSpacing = 0.0;                        // d'axe en axe
	double beamWidth = 0.0, beamHeight = 0.0;        // hauteur : poutres et demi-poutres
	double halfBeamWidth = 0.0;
	double halfBeamOverhang = 0.0;                   // saillie sur la face interieure des retours
	double wallBearing = 0.0;                        // rapport 1 : r, appui = epaisseur du mur / r ; r >= 1
	double slabThickness = 0.0;
	double slabRib = 0.0;                            // nervure decouverte de chaque cote d'une poutre
	double cofferOpening = 0.0, cofferFloor = 0.0;   // cotes carrees
	double cofferDepth = 0.0;
	std::size_t cofferRows = 0;                      // par dalle, en X ; de 1 a kPteronCeilingMaxCoffers
	std::size_t cofferColumns = 0;                   // par dalle, en Y ; de 1 a kPteronCeilingMaxCoffers
};

struct PteronCeilingSettings
{
	std::size_t eastBeamCount = 0, westBeamCount = 0;   // de 1 a kPteronCeilingMaxBeams (Front, Back)
	double beamSpacing = 0.0;                            // d'axe en axe
	double beamWidth = 0.0, beamHeight = 0.0;
	double beamLength = 0.0;                             // face interieure de l'anneau -> bout cote porche
	double blockWidth = 0.0, blockHeight = 0.0;          // blocs intermediaires : largeur en Y, hauteur
	double slabLength = 0.0;                             // en X, dalles courantes
	double slabOuterWidth = 0.0, slabMiddleWidth = 0.0, slabInnerWidth = 0.0;   // en Y, de l'anneau vers le porche
	double eastInnerSlabWidth = 0.0;                     // dalle interieure du pteron avant (PA-45)
	double slabThickness = 0.0;
	double cofferOpening = 0.0, cofferFloor = 0.0;       // cotes carrees
	double cofferMargin = 0.0;                           // bout d'une dalle courante -> ouverture, en X
	double cofferDepth = 0.0;
	std::size_t cofferRows = 0;                          // par dalle, en X ; de 2 a kPteronCeilingMaxCoffers
	std::size_t cofferColumns = 0;                       // par travee, en Y ; de 1 a kPteronCeilingMaxCoffers
	std::optional<PteronFlankSettings> flanks;           // absents : pteras est et ouest seuls, au bit pres
	std::optional<PorchCeilingSettings> porches;         // absents : sans plafonds des porches, au bit pres
};

// Un pteron. Bornes [y0, y1], y0 < y1, signees (Front : Y < 0).
struct PteronCeilingLayout
{
	PeristyleSide side = PeristyleSide::Front;   // Front (est) ou Back (ouest)
	std::vector<double> beamAxes;                // X croissants
	std::vector<std::array<double, 2>> bays;     // [X0, X1], n + 1 travees, de -ringX a +ringX
	std::vector<std::array<double, 2>> slabs;    // [X0, X1] de la dalle de chaque travee
	std::array<double, 2> beams {};              // Y des poutres
	std::array<double, 2> ringBlocks {};         // Y des blocs contre l'anneau
	std::array<double, 2> porchBlocks {};        // Y des blocs au bout des poutres
	std::array<double, 2> slabY {};              // Y des dalles
	double cofferPitchY = 0.0;                   // largeur des dalles / cofferColumns
	RoofPocket pocket;                           // X [-ringX, ringX], Y des poutres, plafond slabTop
};

// Un flanc. Bornes [x0, x1], x0 < x1, signees (Left : X < 0).
struct PteronFlankLayout
{
	PeristyleSide side = PeristyleSide::Left;    // Left (X < 0) ou Right (X > 0)
	std::array<double, 2> block {};              // X du bloc cote mur
	std::array<double, 2> slab {};               // X du solide : nu interieur du bloc -> anneau
	std::array<double, 2> span {};               // X de la portee libre : nu exterieur du mur -> anneau
	RoofPocket pocket;                           // X du solide, Y du flanc, plafond slabTop
};

struct PteronFlanksLayout
{
	PteronFlankLayout left, right;
	std::array<double, 2> y {};                  // Y du flanc : -(R - L), R - L
	std::size_t slabCount = 0;                   // dalles-poutres par flanc
	double slabPitch = 0.0;                      // 2 (R - L) / slabCount
	double blockFoot = 0.0, blockTop = 0.0;      // frieze.top ; + blockHeight
	double slabTop = 0.0;                        // blockTop + slabThickness
	double cofferPitchX = 0.0;                   // portee libre / cofferRows
	double cofferFrame = 0.0;                    // (opening - floor) / 2
};

// Un porche. Bornes [y0, y1], y0 < y1, signees (Front : Y < 0).
struct PorchCeilingLayout
{
	PeristyleSide side = PeristyleSide::Front;   // Front (pronaos) ou Back (opisthonaos)
	std::array<double, 2> beams {};              // Y des poutres et demi-poutres : dans le mur -> R - L
	std::array<double, 2> slabY {};              // Y des dalles : nu du mur -> face interieure du thranos du porche
	double cofferPitchY = 0.0;                   // longueur des dalles / cofferColumns
	RoofPocket pocket;                           // X des dalles, Y du nu du mur a R - L, plafond slabTop
};

struct PorchCeilingsLayout
{
	PorchCeilingLayout front, back;
	std::vector<double> beamAxes;                // X croissants
	std::array<double, 2> leftHalfBeam {};       // X de la demi-poutre en X < 0
	std::array<double, 2> rightHalfBeam {};      // X de la demi-poutre en X > 0
	std::vector<std::array<double, 2>> slabs;    // X des dalles, beamCount + 1, X croissants
	double beamFoot = 0.0, beamTop = 0.0;        // frieze.top ; + beamHeight
	double slabTop = 0.0;                        // beamTop + slabThickness
	double cofferFrame = 0.0;                    // (opening - floor) / 2
};

struct PteronCeilingsLayout
{
	PteronCeilingLayout east, west;
	double ringX = 0.0;                          // |X| de la face interieure de l'anneau
	double beamFoot = 0.0, beamTop = 0.0;        // frieze.top ; + beamHeight
	double blockTop = 0.0;                       // beamFoot + blockHeight
	double slabTop = 0.0;                        // beamTop + slabThickness
	double cofferPitchX = 0.0;                   // (slabLength - opening - 2 margin) / (rows - 1)
	double cofferFrame = 0.0;                    // (opening - floor) / 2
	std::optional<PteronFlanksLayout> flanks;    // avec PteronCeilingSettings::flanks
	std::optional<PorchCeilingsLayout> porches;  // avec PteronCeilingSettings::porches
};

// Contraintes de LayoutGreekPteronCeilings, refus std::invalid_argument prefixe
// "Plafonds des pteras : " et, sauf le premier, champ entre apostrophes
// ('ceilings.pteronEastWest.beamLength'), dans cet ordre :
//   - frise vide ou hors de l'anneau (« Plafonds des pteras : frise de la
//     cella vide ou hors de l'anneau … ») : faces des thranos des porches non
//     ordonnees front.outer < front.inner < 0 < back.inner < back.outer,
//     anneau non fini, ou face exterieure d'un thranos au plus a la face
//     interieure de l'anneau ;
//   - comptes : de 1 a kPteronCeilingMaxBeams poutres par pteron
//     ('eastBeamCount', 'westBeamCount'), de 2 a kPteronCeilingMaxCoffers
//     caissons par dalle ('cofferRows'), de 1 a kPteronCeilingMaxCoffers en
//     travers ('cofferColumns') ;
//   - longueur non finie, <= 0 ou hors de [FLT_MIN, kKrepisMaxLength] ;
//   - 'beamSpacing' au plus 'beamWidth' : les poutres se touchent ;
//   - pied et dessus des poutres confondus en float ('beamHeight') ;
//   - face exterieure de la poutre extreme au contact de la face interieure de
//     l'anneau ou au-dela, comparees en float ('eastBeamCount',
//     'westBeamCount') ;
//   - 'slabLength' au moins 'beamSpacing' (dalles voisines au contact), puis au
//     plus 'beamSpacing' - 'beamWidth' (dalle qui ne porte pas sur les
//     poutres) ;
//   - bout des poutres, a chaque pteron, avant puis arriere : au-dela de la face
//     interieure du thranos du porche (R - L < |inner|), puis n'atteignant pas
//     sa face exterieure (R - L >= |outer|) ('beamLength') ;
//   - deux fois 'blockWidth' au moins 'beamLength' : les deux blocs d'une
//     travee se touchent ; faces d'un bloc (cote anneau ou cote porche)
//     confondues en float ; bloc cote porche au-dela de la face exterieure du
//     thranos ('blockWidth') ;
//   - 'blockHeight' plus grand que 'beamHeight', puis pied et dessus des blocs
//     confondus en float ;
//   - dalles au-dela de la face exterieure du thranos du porche, avant puis
//     arriere ('eastInnerSlabWidth', 'slabInnerWidth') ;
//   - 'cofferFloor' au moins 'cofferOpening' : pas de cadre ;
//   - 'cofferDepth' : pied, deux ressauts et dessus de la dalle non strictement
//     croissants en float ;
//   - pas des caissons en X au plus l'ouverture ('cofferMargin') ; pas en Y au
//     plus l'ouverture, avant puis arriere ('cofferColumns') ;
//   - deux lignes voisines de la grille d'une dalle confondues en float
//     ('cofferOpening' si un plein s'ecrase, 'cofferFloor' si un fond ou un
//     cadre s'ecrase) ; detail::GridSolidMesh ne leve donc pas.
// Puis, avec des flancs, champ 'ceilings.pteronFlanks.<cle>', dans cet ordre :
//   - murs lateraux de la frise vides ou hors de l'anneau (« Plafonds des
//     pteras : murs lateraux de la frise vides ou hors de l'anneau … ») : nus
//     non ordonnes 0 < wallInner < wallOuter, ou nu exterieur au contact de la
//     face interieure de l'anneau ou au-dela, compares en float ;
//   - 'cofferRows' : de 1 a kPteronCeilingMaxCoffers ;
//   - longueur non finie, <= 0 ou hors de [FLT_MIN, kKrepisMaxLength] ;
//   - 'blockWidth' plus large que le mur (bloc au-dela du nu interieur), puis
//     faces du bloc confondues en float ;
//   - 'blockHeight' : pied et dessus du bloc confondus en float ;
//   - 'slabPitch' : moins d'une dalle-poutre (2 (R - L) / slabPitch < 1/2), ou
//     plus de kPteronFlankMaxSlabs ;
//   - 'cofferFloor' au moins 'cofferOpening' : pas de cadre ;
//   - 'cofferDepth' : pied, deux ressauts et dessus du solide non strictement
//     croissants en float ;
//   - pas des caissons au plus l'ouverture : en X ('cofferRows'), en Y
//     ('slabPitch') ;
//   - deux lignes voisines de la grille confondues en float ('cofferOpening',
//     'cofferFloor', comme aux pteras est et ouest).
// Puis, avec des porches, champ 'ceilings.porches.<cle>', dans cet ordre :
//   - retours ou murs transversaux de la frise vides ou hors des porches
//     (« Plafonds des pteras : retours ou murs transversaux de la frise … ») :
//     faces des retours non ordonnees 0 < returnInner < returnOuter, moins de
//     deux murs transversaux, nus d'un mur non ordonnes, ou premier (dernier)
//     mur au-dela de la face interieure du thranos du porche avant (arriere) ;
//   - comptes : de 1 a kPteronCeilingMaxBeams poutres ('beamCount'), de 1 a
//     kPteronCeilingMaxCoffers caissons ('cofferRows', 'cofferColumns') ;
//   - longueur non finie, <= 0 ou hors de [FLT_MIN, kKrepisMaxLength] ;
//     'wallBearing' non fini ou < 1 (appui au-dela du mur) ;
//   - 'beamSpacing' au plus 'beamWidth' : les poutres se touchent ;
//   - 'halfBeamOverhang' au moins 'halfBeamWidth', ou face exterieure de la
//     demi-poutre sur la face interieure des retours en float : aucun appui sur
//     les retours (les deux faces de la demi-poutre sont alors distinctes en
//     float) ; 'halfBeamWidth' : demi-poutre au-dela de la face exterieure des
//     retours ; avec des flancs, au contact du bloc du flanc ou au-dela, compares
//     en float ;
//   - 'beamSpacing' : poutre extreme au contact de la demi-poutre ou au-dela,
//     comparees en float ;
//   - faces d'une poutre ('beamWidth') confondues en float ; pied et dessus des
//     poutres ('beamHeight') ;
//   - bout des poutres et nu du mur confondus en float ('wallBearing') ;
//   - 'slabRib' : un bord de dalle hors de l'intervalle ouvert des faces de sa
//     poutre ou de sa demi-poutre, en double ou en float ; la dalle n'y porte
//     pas ;
//   - 'cofferFloor' au moins 'cofferOpening' : pas de cadre ;
//   - 'cofferDepth' : pied, deux ressauts et dessus des dalles non strictement
//     croissants en float ;
//   - pas des caissons au plus l'ouverture : en X sur la dalle la plus courte
//     ('cofferRows'), en Y, avant puis arriere ('cofferColumns') ;
//   - deux lignes voisines de la grille confondues en float ('cofferOpening',
//     'cofferFloor').
// `frieze` : la mise en place de la frise de la cella (CellaFriezeLayout) ;
// `ringInnerHalfWidth`, `ringInnerHalfDepth` : la face interieure de l'anneau,
// par l'expression de SweepRectangularRing. Le dessus des dalles n'est pas
// borne ici : c'est l'affaire du temple (poches du comble, CE-55).
PteronCeilingsLayout LayoutGreekPteronCeilings (const PteronCeilingSettings &settings, const CellaFriezeLayout &frieze,
                                                double ringInnerHalfWidth, double ringInnerHalfDepth);

enum class PteronCeilingElement { Beam, Block, Slab, PorchBeam, PorchHalfBeam, PorchSlab };

struct PteronCeilingPiece
{
	PteronCeilingElement element = PteronCeilingElement::Beam;
	PeristyleSide side = PeristyleSide::Front;   // Front (est), Back (ouest), Left ou Right (flancs) ; porche : le sien
	int index = 0;
	std::unique_ptr<Mesh> mesh;                  // repere du temple, triangles, ferme
};

// Pieces, pteron avant puis arriere, chacun dans cet ordre (31 avec 7
// poutres) : poutres (Beam, rang par X croissants), boites ; blocs (Block,
// rang 2 b pour le bloc contre l'anneau de la travee b, 2 b + 1 pour celui du
// bout des poutres), boites ; dalles (Slab, rang de la travee), solides de
// detail::GridSolidMesh. Puis, avec des flancs, gauche puis droite : le bloc
// cote mur (Block, rang 0), boite, et le solide des dalles-poutres (Slab, rang
// 0). Puis, avec des porches, avant puis arriere, chacun dans cet ordre :
// poutres (PorchBeam, rang par X croissants), demi-poutres (PorchHalfBeam, 0 en
// X < 0, 1 en X > 0), boites ; dalles (PorchSlab, rang de la travee par X
// croissants), solides de detail::GridSolidMesh. `layout` doit etre celui de LayoutGreekPteronCeilings
// sur les memes reglages (aucune validation n'est refaite) ; refus
// std::invalid_argument « Plafonds des pteras : disposition vide » si `layout`
// n'a aucune poutre.
std::vector<PteronCeilingPiece> BuildGreekPteronCeilingPieces (const PteronCeilingSettings &settings,
                                                               const PteronCeilingsLayout &layout);

} // namespace classical
} // namespace cgarchi
