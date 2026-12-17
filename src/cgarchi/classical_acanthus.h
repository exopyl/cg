#pragma once

#include <memory>
#include <optional>
#include <vector>

#include <cgarchi/classical_lathe.h>
#include <cgarchi/classical_orders.h>
#include <cgarchi/classical_profile.h>
#include "mesh.h"

namespace cgarchi::classical
{

// Niveau de detail des ornements du chapiteau. None : aucun ornement.
// Sculpted : F, E, C, D, G et vrilles de Heavy ; V et H plus fines (registres AC-84
// et AC-102).
enum class OrnamentDetail { None, Light, Heavy, Sculpted };

// Rang ou famille d'une piece d'ornement du chapiteau corinthien (lettres de
// la planche XXV de Vignole).
enum class CapitalPieceKind
{
	LowerLeaf,    // F · foglie di sotto
	MiddleLeaf,   // E · foglie di mezzo
	MinorLeaf,    // D · foglie minori
	Cauliculus,   // C · caulicoli : tige
	Volute,       // C : volute d'angle
	Helix,        // C : helice
	Fleuron,      // G · fiore
	Tendril       // vrille sous la corne (AcanthusOptions::cornerTendrils)
};

struct AcanthusOptions
{
	OrnamentDetail detail = OrnamentDetail::Light;
	double scale = 1.0;           // unites monde par partie de module ; fini, > 0
	// Secteurs du tour qui portera l'ornement (LatheOptions::radialSegments ; un
	// profil cannele prend la grille de ses cannelures) : le dos des fleurons et le
	// jour des vrilles au tour se calent sur la corde de ce maillage.
	int    radialSegments = 48;
	// Debord des becs des feuilles F et E, dans [0, 1] (registre AC-94 a AC-96) :
	// 0, saillie de la pl. XXV (cone de Vignole) ; 1, bec du rang aux plans
	// verticaux des cornes de l'abaque moins le jeu (detail::BeakShift) ;
	// interpolation lineaire du depart du bec entre les deux. Un rang deja
	// au-dela de ces plans a 0 garde sa saillie.
	double beakOverhang = 0.0;
	// Vrille sous chaque corne de l'abaque (detail::BuildTendril), ecart a la
	// pl. XXV (registre AC-109) : false, aucune ; true, une piece de plus par
	// corne, apres les fleurons. Sans effet pour OrnamentDetail::None.
	bool   cornerTendrils = false;
	// Helices jointives, ecart a la pl. XXVI (registre AC-101, AC-111) : false,
	// jour de la paire d'helices sur l'axe de face au releve (2,2 +- 0,6 p) ;
	// true, helices plus grosses, jour c / 2 (detail::DefaultHelixSpec). Sans
	// effet pour OrnamentDetail::None ; les autres pieces sont inchangees.
	bool   jointHelices = false;
};

// Plage d'une piece dans CapitalOrnament::mesh, intervalles semi-ouverts. Les
// faces d'une piece ne referencent que les sommets de sa plage.
struct CapitalPiece
{
	CapitalPieceKind kind = CapitalPieceKind::LowerLeaf;
	unsigned faceBegin = 0, faceEnd = 0;
	unsigned vertexBegin = 0, vertexEnd = 0;
};

// Ornements du chapiteau en un seul maillage ; `pieces` couvre ses faces et ses
// sommets, contigus, dans l'ordre de construction. `mesh` n'est jamais nul.
struct CapitalOrnament
{
	std::unique_ptr<Mesh>      mesh;
	std::vector<CapitalPiece> pieces;
};

// Feuilles d'acanthe des rangs F (foglie di sotto) et E (foglie di mezzo),
// tiges des caulicoles (C), feuilles D (foglie minori), volutes et helices des
// caulicoles autour de la corbeille
// corinthienne, repere du tour (axe Z, y du profil fois `scale`) : 8 pieces par
// rang F, E, C, F et C a pi/8 + k pi/4, E a k pi/4 (detail::RankTheta, phase
// des planches XXV et XXVI de Vignole), et deux feuilles D par tige, D interieur
// vers l'axe de face et D exterieur vers la corne (detail::MinorLeafSide) ;
// une volute (vers la corne) et une helice (vers l'axe de face) par tige
// (detail::BuildVoluteRibbon, DefaultVoluteSpec, DefaultHelixSpec : helices au
// releve de la pl. XXVI, ou jointives si options.jointHelices) ; un
// fleuron G au milieu de chaque face de l'abaque, theta = k pi/2
// (detail::BuildFleuron, DefaultFleuronSpec), dos cale sur le tour du
// profil a options.radialSegments ; si options.cornerTendrils, une vrille
// sous chaque corne, theta = pi/4 + k pi/2 (detail::BuildTendril,
// DefaultTendrilSpec), a clearance au moins du meme tour.
// Cotes de la corbeille lues dans les membres d'ornement du chapiteau
// (detail::ReadCapitalEnvelope) ; F et E sont le gabarit Olive du niveau plaque
// sur sa porteuse (detail::BuildLeafSheet), D le gabarit OliveMinor
// (detail::DefaultMinorLeafPlacement), chaque tige un cornet cannele a levre
// (detail::BuildCauliculusSheet ; cylindre a bague si mouthRadius = 0). F, E et C : une piece par rang est construite
// puis copiee par rotation de k pi/4 ; D : les quatre poses des tiges 0 et 1
// sont construites puis copiees par rotation de pi/2 ; volutes et helices : les
// pieces des tiges 0 et 1 (images miroir par theta = pi/4) sont construites puis
// copiees par rotation de pi/2 ; fleurons : celui de la face 0 est construit
// puis copie par rotation de k pi/2 ; vrilles : celle de la corne pi/4 (symetrique
// par ce plan) est construite puis copiee par rotation de k pi/2. `pieces` : 8 F,
// 8 E, 8 C, theta croissant, puis 16 D, tige k croissante, D interieur puis D
// exterieur, puis 8 volutes et 8 helices, tige k croissante, puis 4 G, theta
// croissant, puis, si options.cornerTendrils, 4 vrilles, theta croissant ; ce
// prefixe ne depend pas de cornerTendrils. Une piece F, E, C ou D est une coque
// fermee ; une volute ou une helice, deux (ruban, puis oeil) ; un fleuron G, deux
// (rosace, puis tige) ; une vrille, une ; ses sommets et ses faces dans l'ordre
// de sa construction. Light et Heavy different par les gabarits et l'echantillonnage
// des tiges ; Sculpted : F, E, C, D, G et vrilles de Heavy, V et H plus fines (AC-102) ; None ne construit
// rien mais valide le profil comme les autres.
// Leve std::invalid_argument si l'ordre n'est pas corinthien, si les options
// sont hors domaine (scale non fini ou <= 0, detail hors de l'enumeration,
// beakOverhang hors de [0, 1] ou NaN) ou
// si le profil ne porte pas les membres du chapiteau, quel que soit `detail`.
CapitalOrnament BuildCorinthianOrnament (const OrderData &order, const ColumnProfile &profile,
                                         const AcanthusOptions &options = {});

// Les donnees que BuildCorinthianOrnament lit dans `order` sont presentes :
// ordre corinthien, bloc chapiteau avec au moins un membre de saillie
// noyau/enveloppe, et une fois chacun les membres de l'abaque et de sa cimaise,
// sous les noms de la table de ce module (ceux de Vignole). Ne construit rien et
// ne garantit pas la construction (cotes, contiguite des bandes). Capacite
// "acanthus" de detail::OrderHasData (classical_column_detail.h) et champ
// `acanthe` de colonne.ordre (shape_grammar_column.h).
bool HasAcanthusData (const OrderData &order);

// Corde maximale de la grille fine du tour sur la mouluration haute de
// l'abaque corinthien (LatheRefinement::maxChord) et pas des anneaux du dessus
// (LatheRefinement::topStep), en parties ; registre AC-125.
constexpr double kAbacusMouldingMaxChord = 1.5;
constexpr double kAbacusMouldingTopStep = 2.0;

// Raffinement du tour pour la mouluration haute de l'abaque corinthien :
// anneaux du dernier sommet du membre B (abaque) au dernier sommet du membre A
// (cimaise, talon), corde kAbacusMouldingMaxChord, pas du dessus
// kAbacusMouldingTopStep. Le premier sommet de B reste sur la grille
// grossiere : les flancs de B font la transition. Rien (nullopt), et le tour
// reste celui d'avant, si HasAcanthusData (order) est faux, si le profil ne
// porte pas exactement une fois chacun de ces deux membres du chapiteau avec
// au moins un sommet (profil partiel de la grammaire : chapiteau absent,
// filtre ou empile), ou si le dernier sommet de A precede celui de B.
std::optional<LatheRefinement> AbacusMouldingRefinement (const OrderData &order, const ColumnProfile &profile);

} // namespace cgarchi::classical
