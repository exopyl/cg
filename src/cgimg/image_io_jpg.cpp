#include "image.h"
#include "image_io.h"

// JPEG decoding via stb_image (header-only, no libjpeg dependency). Calqué sur
// image_io_png.cpp : STB_IMAGE_STATIC garde les symboles du décodeur internes à
// cette unité de compilation pour ne pas entrer en conflit avec les copies
// compilées dans image_io_png.cpp et cgmesh (vmeshes.cpp) lorsqu'elles sont
// liées ensemble. (stb ne fournit pas d'encodeur : pas d'export JPEG ici.)
#ifdef CGIMG_WITH_JPG
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#include "stb_image_alloc.h"
#include <stb/stb_image.h>

int ImgIO::import_jpg (Img& img, const char *filename)
{
	int w = 0, h = 0, channels = 0;

	// Force 4 composantes : chaque pixel revient en RGBA quel que soit l'espace
	// colorimétrique du JPEG (niveaux de gris / YCbCr).
	unsigned char *data = stbi_load (filename, &w, &h, &channels, 4);
	if (!data || w <= 0 || h <= 0)
	{
		if (data) stbi_image_free (data);
		printf ("[import_jpg] failed to load %s: %s\n",
		        filename, data ? "invalid dimensions" : stbi_failure_reason ());
		return -1;
	}

	// Le code de retour etait ignore : sur echec d'allocation, les dimensions
	// sont posees mais le tampon reste nul, et les set_pixel qui suivent
	// ecrivaient dedans.
	if (img.resize_memory (w, h) != 0)
	{
		stbi_image_free (data);
		return -1;
	}
	// Calcul de l'offset en size_t, et non en int : stb accepte jusqu'a 2^24 par
	// cote, donc `4 * (y * w + x)` debordait un int 32 bits bien avant cette limite
	// -- un debordement signe, comportement indefini, avant meme d'indexer.
	for (int y = 0; y < h; y++)
		for (int x = 0; x < w; x++)
		{
			const unsigned char *p = data + 4 * ((size_t)y * (size_t)w + (size_t)x);
			img.set_pixel (x, y, p[0], p[1], p[2], p[3]);
		}

	stbi_image_free (data);
	return 0;
}
#endif // CGIMG_WITH_JPG
