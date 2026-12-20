#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <cgarchi/architecture_gothic_region.h>   // GothicRing

namespace cgarchi::roughness
{

// ---------------------------------------------------------------------------
// Parametre de rugosite par comptage de boites (SH p. 400-406, formules (5) a (8))
// ---------------------------------------------------------------------------
//
// Un dessin est rasterise sur une image de kImageWidth pixels de large ; on
// compte, sur des grilles de 32, 16, 8 et 4 pixels, les boites qui contiennent
// au moins un pixel noir : s5, s6, s7, s8 (2^5 a 2^8 boites par cote d'une image
// de 1024). Avec yi = ln s(5+i) et h = ln 2 :
//   Ps = (-2 y0 + 9 y1 - 18 y2 + 11 y3) / (6 h)
//   Pr = pente de la regression de ln s_n sur ln 2^n, n = 5..8
//      = somme (n - 6,5) ln s_n / (5 h).
//
// Rasterisation (convention du registre, RC-11) :
//   - dessin plein : un pixel est noir si son centre est dans la region, regle
//     pair-impair (independante de l'orientation des anneaux) ;
//   - dessin au trait : chaque anneau est une polyligne fermee d'un pixel
//     d'epaisseur ; un pixel est noir si un segment le traverse (couverture de
//     toutes les cellules traversees).
// La fenetre de rasterisation est un rectangle du plan, +Y vers le haut : sa
// largeur couvre l'image, sa hauteur en pixels est arrondie au plus proche.
// Les boites partent du coin haut gauche ; une derniere rangee incomplete
// compte comme une rangee de boites.

constexpr int kImageWidth = 1024;
constexpr std::array<int, 4> kBoxSizes = {32, 16, 8, 4};   // s5, s6, s7, s8

struct Window
{
	double xMin = 0.0, yMin = 0.0, xMax = 0.0, yMax = 0.0;
};

struct Bitmap
{
	int width = 0, height = 0;
	std::vector<std::uint8_t> pixels;   // ligne par ligne, de haut en bas ; 1 = noir

	Bitmap () = default;
	Bitmap (int w, int h) : width (w), height (h), pixels (static_cast<std::size_t> (w) * static_cast<std::size_t> (h), 0) {}
	bool At (int x, int y) const { return pixels[static_cast<std::size_t> (y) * static_cast<std::size_t> (width) + static_cast<std::size_t> (x)] != 0; }
	void Set (int x, int y) { pixels[static_cast<std::size_t> (y) * static_cast<std::size_t> (width) + static_cast<std::size_t> (x)] = 1; }
	std::size_t Black () const;
};

struct Roughness
{
	std::array<std::size_t, 4> counts {};   // s5, s6, s7, s8
	double ps = 0.0;
	double pr = 0.0;
};

// Hauteur en pixels de l'image de `width` pixels de large pour `window` ; leve
// std::invalid_argument pour une fenetre vide, non finie ou une largeur nulle.
int ImageHeight (const Window &window, int width = kImageWidth);

// Image vide de `width` x ImageHeight (window, width) pixels.
Bitmap EmptyBitmap (const Window &window, int width = kImageWidth);

// Dessin plein de `rings` (pair-impair, centres des pixels). Les parties hors de
// la fenetre sont ignorees ; un sommet non fini leve std::invalid_argument.
Bitmap FilledBitmap (const std::vector<GothicRing> &rings, const Window &window, int width = kImageWidth);

// Dessin au trait de `rings`, polylignes fermees d'un pixel. Chaque segment est
// decoupe a la fenetre avant le parcours des cellules ; un sommet non fini leve
// std::invalid_argument.
Bitmap LineBitmap (const std::vector<GothicRing> &rings, const Window &window, int width = kImageWidth);

// s5..s8 de `bitmap`.
std::array<std::size_t, 4> CountBoxes (const Bitmap &bitmap);

// Ps et Pr de quatre comptes s5..s8, tous > 0 ; leve std::invalid_argument sinon.
Roughness FromCounts (const std::array<double, 4> &counts);

// CountBoxes puis FromCounts.
Roughness Measure (const Bitmap &bitmap);

} // namespace cgarchi::roughness
