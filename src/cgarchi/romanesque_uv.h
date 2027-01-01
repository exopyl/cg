#pragma once

// ============================================================================
//  Coordonnees de texture de l'architecture romane
// ============================================================================
//
// Chaque groupe de faces est pose sur une surface, donnee par le constructeur de
// la piece, et developpe en metres dans le repere de l'edifice (+X a l'est, +Y au
// nord, Z vertical) : deux pieces d'un meme plan ont la meme image, et les
// assises d'un mur sont a la meme hauteur sur tous les autres.
//
// Image vue de dehors de la piece : U vers la droite, V vers le bas (V = 0 en haut
// de l'image, convention de cgmesh et de glTF), jamais en miroir. Sur une face
// verticale V = -z ; sur une pente, V la descend et U est horizontal. Bois : TimberUv ; tuiles
// faitieres : RidgeUv.
//
// Etirement : aucun sur un plan ; ailleurs, voir chaque surface. Registre RM-22 a
// RM-26 de src/cgarchi/docs/romanesque_church_implementation.md.

#include <array>
#include <variant>
#include <vector>

#include <cgarchi/romanesque_wall.h>   // Point2, Point3, ArchedBay

class Mesh;

namespace cgarchi
{
namespace romanesque
{

// Pas des canaux de tuiles de l'image `tuile` ; l'axe d'un couvrant est a un
// demi-pas du bord de l'image (tools/make_romanesque_textures.py : meters / CHANNELS).
constexpr double kTileChannelMeters = 0.2;

// Face plane. U horizontal ; sur un plan horizontal, U suit X.
struct PlaneUv
{
	Point3 normal {0.0, 0.0, 1.0};   // unitaire, sortante
};

// Face d'une piece de bois. U suit le fil sur les faces qui le longent ; sur un
// bout, face que le fil traverse, d'aplomb ou en biais, le developpement est celui de PlaneUv. `shift`, en metres,
// s'ajoute a (U, V) : deux pieces paralleles ne montrent pas le meme dessin. V n'est donc
// pas -z sur une face verticale.
struct TimberUv
{
	Point3 normal {0.0, 0.0, 1.0};   // unitaire, sortante
	Point3 grain {1.0, 0.0, 0.0};    // unitaire
	Point2 shift {0.0, 0.0};
};

// Bande d'une baie, entre deux etages. Jambages : V = -z, U la profondeur, developpee
// de bande en bande. Appui : U le long du mur, V la profondeur. Cintre : la bande
// deroulee d'une naissance a l'autre, a partir du jambage situe du cote de `across`,
// U gardant son sens et V montant d'un arc de rayon `radius` : joints rayonnants, sans
// rupture sauf a l'autre naissance ; etirement : rayon du cintre sur `radius`. Ressaut
// (`step`) : comme le parement, puis de meme. Arc brise (`offset` > 0) : chaque branche, du cote
// de l'axe ou est le centre de la face, continue son propre jambage autour de son centre, V
// montant de la naissance a la clef ou les deux images se rencontrent ; `radius` est celui d'une branche.
struct BayUv
{
	Point3 origin {};             // axe de la baie, a la naissance, parement exterieur
	Point3 across {};             // horizontal unitaire, le long du mur
	Point3 inward {};             // horizontal unitaire, de l'exterieur vers l'interieur
	double radius = 1.0;
	double depth = 0.0;           // profondeur du debut de la bande
	double jamb = 0.0;            // longueur developpee des bandes precedentes, jambage
	double jambScale = 1.0;       // longueur developpee sur profondeur
	double sill = 0.0;            // de meme, appui
	double sillScale = 1.0;
	int    step = 0;              // face annulaire : -1 tournee vers l'exterieur, 1 vers l'interieur
	double offset = 0.0;          // du centre d'une branche a l'axe (ArchedBay::centerOffset)
};

// Cylindre vertical d'axe (centerX, centerY) : U = angle x rayon, V = -z. Au tour complet, l'image se
// rompt a l'ouest de l'axe. Bande conique d'une
// moulure : V suit sa pente, comptee depuis la cote `level`, `alongSlope` metres de pente par
// metre de hauteur ; `radius` est son plus grand rayon, et U s'y etire de `radius` sur le rayon.
struct CylinderUv
{
	double centerX = 0.0;
	double radius = 1.0;
	int    side = 1;              // 1 : vu de dehors ; -1 : du cote de l'axe
	double level = 0.0;
	double alongSlope = 1.0;
	double centerY = 0.0;
};

// Couverture en demi-cone d'axe (centerX, centerY), en `sectors` triangles de l'egout au
// sommet. V suit la pente. Un triangle ne peut pas porter des canaux qui se
// resserrent : `groupSectors` secteurs portent ensemble `groupChannels` canaux
// entiers, paralleles, centres sur un axe de symetrie de l'image ; deux groupes
// voisins se raccordent en noue, chacun montrant la meme distance a son axe.
// Etirement de U : largeur du groupe a l'egout sur `groupChannels` pas.
struct ConeUv
{
	double centerX = 0.0;
	double eaves = 1.0;           // rayon de l'egout
	double run = 1.0, rise = 0.0; // pente, unitaire ; 0 et 1 : bandeau vertical de l'egout
	int    side = 1;              // 1 : dessus ; -1 : dessous
	int    sectors = 1;
	int    groupSectors = 1;
	int    groupChannels = 1;
	double centerY = 0.0;
};

// Quart de sphere de centre (centerX, centerY, springing), vu du dedans : projection
// azimutale equivalente (Lambert) de centre l'axe a 45 degres. Sans pole ni couture. Sur
// la sphere, aires exactes et etirement de 0,71 a 1,41 au plus loin ; un peu au-dela sur
// ses facettes.
struct DomeUv
{
	double centerX = 0.0;
	double springing = 0.0;
	double radius = 1.0;
	double centerY = 0.0;
};

// Facette d'une tuile courbee autour d'un axe : V suit l'axe, dans le plan de la facette, et U
// vaut `girth` au point `point`, longueur developpee en travers de la tuile. Sans etirement.
struct RidgeUv
{
	Point3 normal {0.0, 0.0, 1.0};   // unitaire, sortante
	Point3 axis {1.0, 0.0, 0.0};     // unitaire, non parallele a la normale
	Point3 point {};
	double girth = 0.0;
};

// Image lineaire : (U, V) vaut `at` en `point`, et croit de `alongU`, `alongV` par metre. Relief
// d'un pan (romanesque_tile_relief.h), dont l'image est celle du pan, vue le long de sa normale.
struct AffineUv
{
	Point3 point {};
	Point2 at {0.0, 0.0};
	Point3 alongU {1.0, 0.0, 0.0};
	Point3 alongV {0.0, -1.0, 0.0};
};

using UvSurface = std::variant<PlaneUv, TimberUv, BayUv, CylinderUv, ConeUv, DomeUv, RidgeUv, AffineUv>;

// Surface de chaque face d'une piece, dans l'ordre de ses faces.
struct UvMap
{
	std::vector<UvSurface> surfaces;
	std::vector<unsigned>  ofFace;    // rang dans `surfaces`
};

// Bandes d'une baie, une par couple d'etages consecutifs. Les bandes qui se suivent
// sans ressaut ont le meme rayon de cintre, moyenne de leurs extremes.
std::vector<UvSurface> BayBands (const ArchedBay &bay, const Point3 &origin, const Point3 &across, const Point3 &inward);

// Groupes de canaux les plus proches de kTileChannelMeters pour `sectors` secteurs
// sur un demi-tour de rayon `eaves`.
ConeUv TiledCone (double centerX, double eaves, double slope, int sectors, int side);

// Piece a faces planes : chaque face va a celle de `normals`, sortantes et
// unitaires, la plus proche de la sienne.
UvMap PlanarUv (const Mesh &mesh, const std::vector<Point3> &normals);

// (U, V) en metres des trois coins d'un triangle, normale sortante.
std::array<Point2, 3> DevelopUv (const UvSurface &surface, const std::array<Point3, 3> &corners);

// Accumule les UV des triangles d'un maillage, puis les pose.
class UvWriter
{
public:
	explicit UvWriter (const Mesh &mesh);

	// UV de la face `face` sur `surface`, un carreau d'image pour `tile` metres.
	// Leve std::invalid_argument si la face n'est pas un triangle, ou si un UV n'est
	// pas fini.
	void Add (unsigned face, const UvSurface &surface, double tile);

	// Pose sur `mesh`, celui du constructeur, un tableau d'UV indexe par coin : un
	// sommet a un seul indice dans toutes les faces ou ses UV sont egaux. Les faces
	// sans UV sont declarees telles. Sans effet si aucune face n'a ete ajoutee.
	void Write (Mesh &mesh) const;

private:
	struct Corner
	{
		unsigned vertex;
		float    u, v;
		unsigned corner;   // 3 x face + rang
	};
	const Mesh         &m_mesh;
	std::vector<Corner> m_corners;
};

} // namespace romanesque
} // namespace cgarchi
