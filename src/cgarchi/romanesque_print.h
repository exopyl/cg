#pragma once

// ============================================================================
//  Export d'un edifice roman pour l'impression 3D
// ============================================================================
//
// L'eglise et la basilique se derivent une seconde fois pour l'export, avec ou sans la
// geometrie de leurs tuiles (romanesque_tile_relief.h) ; la forme et son maillage affiche
// n'en savent rien. Cotes : src/cgarchi/docs/romanesque_print_relief.md.
//
//   STL : piece imprimee, en millimetres, a l'echelle 1/N.
//   GLB : edifice en vraie grandeur, en metres une fois lu, avec ses materiaux.

#include <array>
#include <cstddef>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>

#include <cgarchi/romanesque_tile_relief.h>
#include <cgarchi/shape_grammar_core.h>

class Mesh;

namespace cgarchi
{

struct RomanesqueDerivation
{
	std::unique_ptr<Mesh> mesh;   // en metres
	std::size_t           pieces = 0;
	std::optional<shape_grammar::TileReliefReport> relief;
};

// Derive `grammar` (de la bibliotheque `roman`), pose ses materiaux et, si `relief` n'est pas nul, la geometrie des
// tuiles. Leve GrammarError ; std::invalid_argument si le relief est refuse ou si aucun toit n'est de tuiles.
RomanesqueDerivation DeriveRomanesque (const std::shared_ptr<const shape_grammar::GrammarTree> &grammar, const shape_grammar::GrammarParameters &params,
                                       const shape_grammar::TileReliefOptions *relief = nullptr);

struct PrintOptions
{
	bool relief = true;                       // sans lui, `sizes.minDetail` est sans effet
	shape_grammar::TileReliefOptions sizes;   // l'echelle est aussi celle du STL
};

// Forme qui sait se deriver pour l'impression.
class RomanesquePrintable
{
public:
	virtual ~RomanesquePrintable () = default;

	// Derive les reglages courants, bornes, sans modifier la forme, son maillage ni son erreur. Leve comme DeriveRomanesque.
	virtual RomanesqueDerivation DeriveForPrint (const PrintOptions &options) const = 0;
};

enum class PrintFormat { Stl, Glb };

struct PrintFile
{
	std::string           bytes;
	std::size_t           triangles = 0;
	std::array<double, 3> extentMm {};   // de la piece imprimee, a l'echelle, dans les deux formats
	std::optional<shape_grammar::TileReliefReport> relief;
};

// Le modele ne tient pas dans la memoire disponible, ou dans un GLB ; what () dit comment l'alleger.
struct PrintTooLarge : std::runtime_error
{
	using std::runtime_error::runtime_error;
};

// Fichier d'impression de `shape` ; `name` : en-tete du STL. Leve comme DeriveForPrint ; std::invalid_argument si l'echelle est hors
// de [1, 1000] ; PrintTooLarge faute de memoire ; std::runtime_error si l'ecriture echoue autrement. Memes octets que `cgarchi-cli grammar --stl` ou `--glb`, pour les memes
// parametres sur une meme plateforme, a l'en-tete du STL pres.
PrintFile BuildPrintFile (const RomanesquePrintable &shape, PrintFormat format, const PrintOptions &options, const std::string &name);

// Metres -> millimetres, puis millimetres -> piece imprimee a l'echelle 1/`scale`.
void ScaleToMillimeters (Mesh &mesh);
void ScaleToPrint (Mesh &mesh, double scale);

} // namespace cgarchi
