#pragma once

#include <array>
#include <vector>

#include <cgarchi/classical_temple.h>

class Mesh;

namespace cgarchi
{
namespace classical
{

// ============================================================================
//  Coordonnees de texture du temple, posees sur le maillage assemble
// ============================================================================
//
// Une coordonnee par coin de face, a l'echelle du maillage : un carreau de
// texture (0 a 1 en U et en V) couvre tileSize x tileSize unites du maillage.
// Ne pas texturer un temple, c'est ne rien appeler d'ici.
//
// Image vue de l'exterieur de la piece : U vers la droite, V vers le bas (V = 0
// en haut de l'image, convention de cgmesh et de glTF), jamais en miroir.
//
// Projection, piece par piece, depuis le centre de sa boite :
//   - toute piece autre qu'une colonne, sur des plans. Une face dont la normale
//     est a moins de kTempleUvPlaneAngleDeg d'un axe du temple se projette
//     suivant cet axe ; une autre (rampant, pan de toit, moulure), sur le plan
//     de la premiere face rencontree dont la normale est a moins de cet angle
//     de la sienne. L'etirement ne depasse donc pas 1 - cos (angle), 0,5 %. U
//     est horizontal et V suit la pente ; sur un plan horizontal, U suit X ;
//   - colonne : TempleColumnUv.

constexpr double kTempleUvPlaneAngleDeg = 5.7;

enum class TempleColumnUv
{
	// Cylindre autour de l'axe de la colonne, incline ou non, du centre de son pied
	// a celui de son sommet : U = angle x rayon moyen (pondere par l'aire) des faces
	// du cylindre, V = longueur le long du meridien. Une face a cheval sur l'angle
	// +-pi garde ses trois coins du meme cote. Projetees sur des plans : les faces
	// horizontales (pied, dessus, marches du profil), a kTempleUvPlaneAngleDeg
	// pres, et les faces de l'abaque. U est continu autour de la colonne, sauf a
	// l'angle +-pi ; V saute entre deux bandes dont les pentes different de plus de
	// kTempleUvPlaneAngleDeg. Etire partout ou la surface s'ecarte du cylindre
	// moyen : cannelures, diminution, echine.
	Cylinder,
	// Developpement : chaque face est posee dans son plan, contre sa voisine deja
	// posee, tant que l'arete commune est plus douce que kDefaultCreaseAngleDeg et
	// que l'echelle de la face reste a kTempleUvUnrollTolerance pres. Sinon, une
	// couture. Les aretes des cannelures sont des coutures. La place des autres
	// tient a des comparaisons de flottants : elle peut changer d'une plateforme a
	// l'autre, l'echelle non.
	Unrolled
};

// Ecart d'echelle admis pour prolonger un developpement au lieu de le couper.
constexpr double kTempleUvUnrollTolerance = 0.005;

struct TempleUvSettings
{
	double         tileSize = 0.0;       // cote du carreau, en unites du maillage ; > 0, sans defaut
	bool           pieceOffset = true;   // decalage TempleUvOffset ; faux : deux pieces egales ont les memes UV
	TempleColumnUv columns = TempleColumnUv::Cylinder;
};

// Vrai pour les elements projetes comme des colonnes : peristyle, porches,
// interieur et colonnade du naos.
bool IsTempleColumn (TempleElement element);

// Decalage (U, V) d'une piece, en carreaux, dans [0, 1[ ; ne depend que de
// l'adresse. Deux rangs consecutifs du meme cote du meme element different d'au
// moins 0,24 carreau, modulo 1, en U comme en V.
std::array<double, 2> TempleUvOffset (const TempleAddress &address);

// Pose des UV sur toutes les faces de `mesh`, dont `parts` donne les pieces
// (BuildTempleMesh, MonumentBuild::parts), et remplace ceux qu'il porterait. A
// appeler avant BuildCreaseSplitMesh. Positions, indices de sommet, materiaux et
// nombre de faces sont inchanges ; une mise a l'echelle ulterieure du maillage ne
// change pas les UV.
// Les UV sont un tableau du maillage, adresse par des indices de coin
// (Mesh::SetTextureCoordinates, Face::SetTexCoord (coin, indice)) : c'est la
// forme que lisent Mesh::SplitVerticesByUVSeams, Mesh::BuildPolygonRenderData et
// donc l'export GLB, qui ignorent les valeurs par coin de
// Face::SetTexCoord (coin, u, v). Un meme sommet a les memes UV, donc un seul
// indice, dans toutes les faces ou ils sont egaux. Des valeurs par coin et un
// second jeu (Mesh::SetTextureCoordinates1) deja presents restent tels quels.
// Leve std::invalid_argument, prefixe "UV : ", maillage inchange, si tileSize n'est
// pas fini et > 0, si une plage sort du maillage ou en recouvre une autre, si une
// face n'est dans aucune plage, n'est pas un triangle, ou a un sommet hors de la
// plage de sa piece, ou si un sommet, ou un UV en float, n'est pas fini.
void GenerateTempleUv (Mesh &mesh, const std::vector<TempleMeshPart> &parts, const TempleUvSettings &settings);

} // namespace classical
} // namespace cgarchi
