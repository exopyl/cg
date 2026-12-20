#pragma once

#include <cstdint>
#include <filesystem>
#include <vector>

#include <cgarchi/gothic_rose_roughness.h>

namespace cgarchi::roughness
{

// ---------------------------------------------------------------------------
// Image raster -> Bitmap de l'instrument de rugosite (critere R4-h)
// ---------------------------------------------------------------------------
//
// Chaine d'un dessin publie (convention C14 du registre) :
//   1. gris : L = (19595 R + 38470 G + 7471 B + 0x8000) >> 16, la formule `L`
//      de PIL ;
//   2. recadrage eventuel sur un rectangle de pixels (CropGrey) ;
//   3. boite englobante serree des pixels sombres (gris < seuil) ;
//   4. reechantillonnage a `width` pixels de large, hauteur
//      round (hauteur * width / largeur), arrondi au pair sur un ,5 ; plus
//      proche voisin au centre exact du pixel : le pixel (x, y) de l'image
//      lit le pixel source floor ((x + 0,5) * largeur / width), borne au
//      dernier ;
//   5. noir si gris < seuil.
// Le dessin est donc cadre sur ses propres pixels sombres, comme les dessins de
// Samper et Herrera (SH) : leur pourtour en fixe l'echelle.

struct GreyImage
{
	int width = 0, height = 0;
	std::vector<std::uint8_t> pixels;   // ligne par ligne, de haut en bas

	std::uint8_t At (int x, int y) const
	{
		return pixels[static_cast<std::size_t> (y) * static_cast<std::size_t> (width) + static_cast<std::size_t> (x)];
	}
};

// Seuil des pixels sombres (gris < 128).
constexpr int kDarkThreshold = 128;

// Image du fichier `path` (PNG, JPEG, BMP, TGA, PNM, GIF : decodage par cgimg,
// Img::load_from_memory, sans dependre de CGIMG_WITH_PNG), convertie en gris.
// Leve std::runtime_error si le fichier ne se lit pas ou ne se decode pas.
GreyImage LoadGreyImage (const std::filesystem::path &path);

// Rectangle [x0, x1[ x [y0, y1[ de `image` ; leve std::invalid_argument s'il
// est vide ou deborde de l'image.
GreyImage CropGrey (const GreyImage &image, int x0, int y0, int x1, int y1);

// Etapes 3 a 5 ; leve std::invalid_argument si `image` n'a aucun pixel sombre
// ou si `width` <= 0.
Bitmap BitmapFromGrey (const GreyImage &image, int width = kImageWidth, int threshold = kDarkThreshold);

} // namespace cgarchi::roughness
