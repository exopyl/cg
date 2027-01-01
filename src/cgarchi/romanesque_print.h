#pragma once

// ============================================================================
//  Export d'un edifice roman pour l'impression 3D
// ============================================================================
//
// L'eglise, la basilique et l'eglise voutee se derivent une seconde fois pour l'export, avec ou sans la
// geometrie de leurs tuiles (romanesque_tile_relief.h) ; la forme et son maillage affiche
// n'en savent rien. Cotes : src/cgarchi/docs/romanesque_print_relief.md.
//
//   STL : piece imprimee, en millimetres, a l'echelle 1/N.
//   GLB : edifice en vraie grandeur, en metres une fois lu, avec ses materiaux.
//   3MF : piece imprimee, comme le STL, avec une couleur par matiere et un objet par matiere principale.

#include <array>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include <cgarchi/romanesque_stone_relief.h>
#include <cgarchi/romanesque_tile_relief.h>
#include <cgarchi/shape_grammar_core.h>

#include "mesh_io_3mf.h"

class Mesh;

namespace cgarchi
{

struct RomanesqueDerivation
{
	std::unique_ptr<Mesh> mesh;   // en metres
	std::size_t           pieces = 0;
	std::vector<cg3mf::Part> parts;   // une par piece
	std::optional<shape_grammar::TileReliefReport>  relief;
	std::optional<shape_grammar::StoneReliefReport> stones;
	std::vector<std::string> notes;   // ce que l'export pour l'impression a retire ou change, une phrase par ecart
};

struct PrintOptions
{
	bool relief = true;                        // tuiles
	bool stones = false;                       // moellons et pierres de taille
	shape_grammar::PrintReliefOptions sizes;   // l'echelle est aussi celle du STL ; `minDetail` est sans effet sans relief
};

// Derive `grammar` (de pieces a etiquette RomanPiece : bibliotheques `roman` et `gothique`), pose ses materiaux et, si `print` n'est pas nul, les reliefs qu'il
// demande. `inspect` voit les pieces, reliefs compris, avant leur maillage. Leve GrammarError ; std::invalid_argument si un relief est refuse ou n'a rien a couvrir.
RomanesqueDerivation DeriveRomanesque (const std::shared_ptr<const shape_grammar::GrammarTree> &grammar, const shape_grammar::GrammarParameters &params,
                                       const PrintOptions *print = nullptr, const std::function<void (const shape_grammar::MeshSink &)> &inspect = {});

// Remplace les pieces de `sink` par les memes avec les reliefs que demande `print`, les tuiles d'abord ; `relief` et `stones` de
// `into` en recoivent le compte. Leve comme DeriveRomanesque.
void AddPrintReliefs (shape_grammar::MeshSink &sink, const PrintOptions &print, RomanesqueDerivation &into);

// Forme qui sait se deriver pour l'impression.
class RomanesquePrintable
{
public:
	virtual ~RomanesquePrintable () = default;

	// Derive les reglages courants, bornes, sans modifier la forme, son maillage ni son erreur. Leve comme DeriveRomanesque.
	virtual RomanesqueDerivation DeriveForPrint (const PrintOptions &options) const = 0;
};

enum class PrintFormat { Stl, Glb, ThreeMf };

// Une matiere d'un 3MF.
struct PrintMatter
{
	std::string name;            // du materiau ; vide pour un modele sans matieres
	std::string label;           // a lire, UTF-8
	std::size_t triangles = 0;   // de cette couleur, dans tous les objets
	std::size_t pieces = 0;      // de son objet ; nul si elle n'en a pas
	std::size_t objectTriangles = 0;
};

struct ThreeMfFile
{
	std::string              bytes;
	std::vector<PrintMatter> matters;   // dans l'ordre du fichier
};

struct PrintFile
{
	std::string           bytes;
	std::size_t           triangles = 0;
	std::array<double, 3> extentMm {};   // de la piece imprimee, a l'echelle, dans tous les formats
	std::optional<shape_grammar::TileReliefReport>  relief;
	std::optional<shape_grammar::StoneReliefReport> stones;
	std::vector<PrintMatter> matters;   // 3MF seul
	std::vector<std::string> notes;     // de RomanesqueDerivation
};

// Le modele ne tient pas dans la memoire disponible, ou dans le format ; what () dit comment l'alleger.
struct PrintTooLarge : std::runtime_error
{
	using std::runtime_error::runtime_error;
};

// Fichier d'impression de `shape` ; `name` : en-tete du STL. Leve comme DeriveForPrint ; std::invalid_argument si l'echelle est hors
// de [1, 1000] ; PrintTooLarge faute de memoire, ou pour un 3MF de plus de 4 Gio ; std::runtime_error si l'ecriture echoue autrement. Memes octets que `cgarchi-cli grammar --stl` ou `--glb`, pour les memes
// parametres sur une meme plateforme, a l'en-tete du STL pres.
PrintFile BuildPrintFile (const RomanesquePrintable &shape, PrintFormat format, const PrintOptions &options, const std::string &name);

// Une plage par piece de `parts`.
std::vector<cg3mf::Part> PartsOf (const std::vector<shape_grammar::MeshPart> &parts);

// 3MF de `printed`, a l'echelle d'impression, fait des pieces `parts`. Ses materiaux sont ceux d'ApplyRomanMaterials ou d'une autre
// palette de couleurs unies ; sans materiau, le fichier a un seul objet, gris. Une piece n'est jamais coupee : elle va dans l'objet
// de sa matiere principale : la tuile si elle en porte, sinon celle de la plus grande aire, l'enduit ne comptant que s'il est
// seul ; ses autres triangles y portent leur couleur. Registre PR-28 a PR-31. Leve comme cg3mf::export_bytes.
ThreeMfFile BuildThreeMf (const Mesh &printed, const std::vector<cg3mf::Part> &parts, const std::string &title);

// Metres -> millimetres, puis millimetres -> piece imprimee a l'echelle 1/`scale`.
void ScaleToMillimeters (Mesh &mesh);
void ScaleToPrint (Mesh &mesh, double scale);

} // namespace cgarchi
