#pragma once

// ============================================================================
//  Relief des tuiles canal pour l'impression 3D
// ============================================================================
//
// Un modele derive d'une grammaire de `roman` (shape_grammar_roman.h) porte ses tuiles
// en image, sur des pans lisses. AddTileRelief en rend une copie ou chaque pan a la
// geometrie de ses tuiles, pour l'export seul : ni la grammaire ni l'affichage ne la
// connaissent. Registre PR-n : src/cgarchi/docs/romanesque_print_relief.md.
//
// Pan : faces de tuile d'un meme plan, tournees vers le haut, d'une piece de couverture.
// Une piece courbee en tuile (faitiere, aretier, chapeau) n'est pas une couverture. Rien
// d'autre n'est suppose de l'edifice.
//
// Le relief se construit dans les coordonnees (U, V) de l'image du pan (romanesque_uv.h)
// et sa normale : il en a les canaux, les rangs et le sens, a l'etirement pres. Une
// file de tuiles, de l'egout au faite, est une seule coque : couvrants bombes d'un cote,
// courants creux de l'autre, en dents de scie d'un rang au suivant.
//
// Chaque coque est fermee, normales sortantes, pleine, et entre dans le corps du toit. Les
// coques se traversent et ne sont pas unies : l'union est laissee au trancheur. Sous une arete couverte de
// faitieres, une piece pleine comble l'intervalle entre elles et le corps.

#include <cstddef>

#include <cgarchi/shape_grammar_core.h>

namespace cgarchi::shape_grammar
{

// Noms donnes aux pieces du relief (MeshPart::terminal) ; aucun terminal ne les porte.
constexpr const char *kTileReliefPiece = "relief.tuiles";
constexpr const char *kRidgeFillPiece = "relief.arete";   // remplissage sous des faitieres ou des aretiers

struct TileReliefOptions
{
	double scale = 100.0;     // echelle d'impression : 100 pour 1/100
	double minDetail = 0.2;   // mm sur la piece imprimee : plus petit detail rendu
};

// Cotes, en metres de l'edifice, tirees des options.
struct TileReliefSizes
{
	double lap = 0.0;          // ressaut au bord bas d'un rang
	bool   lapBounded = false; // il est plus petit que `minDetail` a l'echelle
	double tolerance = 0.0;    // fleche admise d'une facette
	int    coverFacets = 0;    // facettes en travers d'un couvrant
	int    panFacets = 0;      // et d'un courant
};

// Leve std::invalid_argument, prefixe "Relief des tuiles : ", si une option n'est pas finie, si
// `scale` sort de [1, 1000], `minDetail` de [0.01, 2], ou si leur produit depasse la
// demi-largeur d'un couvrant.
TileReliefSizes SizeTileRelief (const TileReliefOptions &options);

// Leve std::invalid_argument si l'echelle n'est pas finie ou sort de [1, 1000], relief ou non.
void CheckPrintScale (double scale);

struct TileReliefReport
{
	TileReliefSizes sizes;
	std::size_t     panels = 0;      // pans couverts
	std::size_t     shells = 0;      // coques de tuiles ajoutees
	std::size_t     fills = 0;       // remplissages d'aretes
	std::size_t     triangles = 0;   // des unes et des autres
};

// Ecrit dans `out` les pieces de `in`, dans leur ordre et avec leurs etiquettes, puis les coques
// et les remplissages du relief, etiquetees RomanPiece. Seules changent les pieces de couverture : le dessus de leurs
// pans descend de quelques centimetres sous les courants. Un `in` sans pan de tuile est copie tel quel
// (panels = 0). Meme entree, memes octets sur une meme plateforme.
//
// Leve std::invalid_argument : options refusees (SizeTileRelief), etiquette qui n'a pas une matiere et
// une surface par face, pan non convexe ; std::logic_error si `out` n'est pas vide.
TileReliefReport AddTileRelief (const MeshSink &in, const TileReliefOptions &options, MeshSink &out);

} // namespace cgarchi::shape_grammar
