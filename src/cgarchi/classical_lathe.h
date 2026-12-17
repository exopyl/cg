#pragma once

#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

#include <cgarchi/classical_profile.h>

class Mesh;

namespace cgarchi
{
namespace classical
{

// ============================================================================
//  Tour sur plan : profil de colonne -> maillage ferme
// ============================================================================
//
// Chaque sommet du profil devient un anneau : un point par angle theta, a la
// distance Ring::RadiusAt (theta) de l'axe Z, a la hauteur y. Deux anneaux
// consecutifs sont relies par des quads coupes en deux triangles ; le premier
// et le dernier anneau sont fermes par un eventail depuis l'axe. Axe vertical
// Z, pied a z = 0, comme CreateCylinder.
//
// Echantillonnage : `radialSegments` angles reguliers (multiple de 8, pour que
// les coins des carres et les cornes des carres concaves soient des sommets),
// plus les coins des anneaux canneles ecretes (RingCorners et leurs images par
// la symetrie d'ordre 8), plus, si `splitAtPlanCrossings`, les angles ou deux anneaux d'une jonction
// plate se croisent (RingCrossings et leurs images par la symetrie d'ordre 8).
// A une jonction plate, un sommet de l'anneau du dessus qui coincide avec
// celui du dessous est le MEME sommet : la bande plate y degenere en triangle.
// Une jonction croisee devient ainsi la difference symetrique exacte des deux
// sections, sans recouvrement ; sans le decoupage, les deux triangles du
// secteur croise se recouvrent.
//
// Orientation : normales sortantes (volume signe positif).
//
// Raffinement (LatheOptions::refinement) : les anneaux d'indices [first, last]
// sont echantillonnes sur la grille fine RefinedLatheAngles, les autres sur
// LatheAngles. Une bande dont un anneau au moins est fin est triangulee par
// secteur de la grille la plus grossiere des deux (une chaine de sommets par
// anneau, de bout en bout du secteur) : parmi les triangulations de la bande
// sans sommet ajoute, celle qui maximise le plus petit angle (egalite a 1e-9
// radian pres : premiere trouvee, en avancant d'abord sur l'anneau du
// dessous). Dans une bande plane, un triangle dont l'aire signee en projection
// est nulle ou de signe oppose a celle de la bande n'est pas admis (pas de
// triangle retourne ni plat). Si `last` est le dernier sommet du profil, le
// dessus est ferme par des anneaux decales vers l'interieur au lieu de
// l'eventail ; il doit
// alors etre un carre concave creuse, chaque face un arc de centre (xc, 0) et
// de rayon rho pour la face theta = 0 (images par k pi/2). L'anneau j (j = 1,
// 2, ...) est decale de d = j topStep : memes centres, rayon rho + d, cornes
// ou les arcs voisins se coupent sur les diagonales ; chacune de ses faces a
// n = ceil (longueur de l'arc / topStep) segments egaux en angle autour du
// centre de l'arc. Le premier anneau ou n < 2, ou dont le milieu de face
// atteindrait l'axe a 1e-9 xc pres, n'est pas construit ; le dernier
// construit est ferme en eventail depuis l'axe. Les bandes entre anneaux sont triangulees face par
// face, de corne a corne, comme ci-dessus. Sans raffinement, le maillage est
// celui decrit plus haut.

struct LatheRefinement
{
	std::size_t first = 0;      // premier anneau fin (indice dans profile.vertices), >= 1
	std::size_t last = 0;       // dernier anneau fin, first <= last < nombre de sommets
	double      maxChord = 0.0; // borne de la corde d'un secteur grossier divisee par son nombre de parts (parties), > 0 ;
	                            // les sous-cordes, egales en angle, peuvent la depasser (voir RefinedLatheAngles)
	double      topStep = 0.0;  // dessus raffine : pas des anneaux decales et longueur visee des segments (parties), > 0
};

// Bornes du raffinement : angles de la grille fine, et sommets du dessus
// raffine ; au-dela, refus (corde ou pas trop petit).
constexpr std::size_t kMaxRefinedAngles = 65536;
constexpr std::size_t kMaxRefinedTopVertices = 4194304;

// Grille fine et indice, dans `angles`, de chaque angle de la grille grossiere.
struct RefinedAngles
{
	std::vector<double>      angles;
	std::vector<std::size_t> coarseToFine;
};

struct LatheOptions
{
	int    radialSegments = 48;          // arrondi au multiple de 8 superieur, >= 8
	bool   splitAtPlanCrossings = true;
	double scale = 1.0;                  // unites monde par partie
	std::optional<LatheRefinement> refinement;
};

// Reunion de deux jeux d'angles, croissante dans [0, 2 pi), chaque jeu
// dedoublonne a kFluteAngleTolerance : un angle de `secondary` a moins de cette
// tolerance d'un angle de `primary` est ecarte, et l'angle de `primary` reste
// exact (une arete de cannelure n'est jamais remplacee par un croisement).
std::vector<double> MergeAngles (std::vector<double> primary, const std::vector<double> &secondary);

// Angles d'echantillonnage, croissants dans [0, 2 pi) : grille reguliere ou
// grille des cannelures, puis coins des anneaux ecretes et angles de
// croisement (MergeAngles).
std::vector<double> LatheAngles (const ColumnProfile &profile, const LatheOptions &options);

// Grille fine : chaque secteur [t_k, t_k+1) de `coarse` (angles croissants de
// [0, 2 pi), le dernier secteur se refermant sur t_0 + 2 pi) coupe en n_k
// angles egaux, n_k le plus petit entier tel que la corde du secteur divise
// par n_k soit <= maxChord (a 1e-9 pres) sur chaque anneau fin. Les parts sont
// egales en angle, pas en longueur : sur un anneau non circulaire une
// sous-corde peut depasser maxChord. Les angles de `coarse` sont recopies tels
// quels, ceux du dernier secteur peuvent depasser 2 pi. Leve
// std::invalid_argument si le raffinement est hors domaine (voir
// LatheRefinement), si `coarse` est vide, ou si la grille fine depasserait
// kMaxRefinedAngles angles.
RefinedAngles RefinedLatheAngles (const ColumnProfile &profile, const std::vector<double> &coarse, const LatheRefinement &refinement);

// Leve std::invalid_argument si le profil a moins de deux sommets, si le
// raffinement est hors domaine, si le dessus raffine n'est pas un carre
// concave creuse dont la grille fine porte les quatre cornes, ou s'il
// depasserait kMaxRefinedAngles segments par face ou kMaxRefinedTopVertices
// sommets ; std::logic_error si une bande plane n'a pas de triangulation admise.
std::unique_ptr<Mesh> LatheColumnProfile (const ColumnProfile &profile, const LatheOptions &options);

} // namespace classical
} // namespace cgarchi
