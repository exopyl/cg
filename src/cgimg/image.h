#pragma once

#include <stdio.h>
#include <vector>
// (cgmath.h retire : aucun type de cgmath utilise ici, debt_cgmath.md n° 4)
#include "palette.h"


// Les décodeurs PNG / JPEG (stb_image) sont gardés par CGIMG_WITH_PNG /
// CGIMG_WITH_JPG, définies par le CMakeLists de cgimg (options du même nom, ON par
// défaut) et PRIVATE : elles ne concernent que les .cpp de la bibliothèque.
//
// Elles s'appelaient auparavant PNG / JPG et étaient #define ici même, ce qui avait
// deux défauts : la définition CMake en devenait inerte (cet en-tête étant inclus
// avant tout #ifdef, la fonctionnalité ne pouvait pas être désactivée), et deux
// macros aux noms très communs fuyaient dans chaque unité de compilation incluant
// cgimg.

class Img
{
public:
	// Les traitements sont hors d'Img, dans des classes dediees par domaine, sur le
	// modele historique d'ImgIO : methodes statiques prenant l'Img en premier
	// parametre, declarees amies pour atteindre le tampon de pixels et les aides
	// privees (resize_memory, compute_colormap).
	//
	// Objectif : ajouter un algorithme ne doit plus imposer de modifier CET en-tete,
	// donc de recompiler tous les consommateurs de cgimg. Img ne garde que ce qui
	// releve du conteneur (pixels, palette, geometrie, E/S, colorimetrie de base).
	//
	//   ImgIO          image_io.h            import / export
	//   ImgFilter      image_filter.h        convolution, flous, colorimetrie
	//   ImgBinarize    image_binarization.h  seuillage, tramage
	//   ImgDraw        image_drawing.h       primitives 2D
	//   ImgQuantize    image_quantization.h  quantification de couleurs
	//   ImgGeodesic    image_geodesic.h      transformee geodesique
	//   ImgHistogram   image_histogram.h     histogramme, egalisation
	//   ImgTestPattern image_test_pattern.h  mires de test
	friend class ImgIO;
	friend class ImgFilter;
	friend class ImgBinarize;
	friend class ImgDraw;
	friend class ImgQuantize;
	friend class ImgGeodesic;
	friend class ImgHistogram;
	friend class ImgTestPattern;

	static int AreIdentical (const Img &img1, const Img &img2);

	enum grayscale_method_type
	{
		GRAYSCALE_LUMINOSITY,
		GRAYSCALE_LIGHTNESS,
		GRAYSCALE_AVERAGE
	};
	Img (unsigned int w=0, unsigned int h=0, bool use_palette=false);
	Img (const Img &img);
	Img &operator= (const Img &img);   // règle des 3/5 : copie profonde (cf. ~Img/copie)
	~Img ();

	int load (char const *filename, char const *path = nullptr);
	int save (char const *filename);

	// Decodage depuis un buffer EN MEMOIRE, sans passer par le systeme de
	// fichiers. Rend 0 en cas de succes, -1 sinon ; l'image est laissee vide en
	// cas d'echec (comme load, qui repart de zero avant de decoder).
	//
	// Existe pour les appelants qui n'ONT PAS de fichier : sous WebAssembly les
	// octets arrivent du JavaScript, et le detour par MEMFS que maker pratique
	// aujourd'hui (/tmp/maker_img_N, gardes vivants pour la duree de la page)
	// laisse derriere lui des fichiers que personne ne supprime. C'est aussi ce
	// que reclame un noeud SOURCE de cggraph, sur le modele de Font::loadFromMemory.
	//
	// Le format est reconnu au CONTENU (nombres magiques), pas a l'extension :
	// il n'y a pas de nom de fichier ici. La couverture est donc plus large que
	// celle de load -- PNG, JPEG, BMP, TGA, PNM, GIF, PSD, HDR, PIC, TIFF
	// (image_tiff.h) et CEL d'Autodesk Animator (image_cel.h) -- et ne
	// depend pas de CGIMG_WITH_PNG / CGIMG_WITH_JPG.
	int load_from_memory (const unsigned char *data, size_t size);

	// getters / setters
	inline unsigned int width (void) const { return m_iWidth; };
	inline unsigned int height (void) const { return m_iHeight; };

	// Raw pixel buffer (RGBA8, interleaved, width*height*4 bytes). Exposed so
	// external consumers (GL upload, memcpy, scanline walks) keep working now
	// that the members are private; the RGBA8 layout is the documented contract.
	inline unsigned char*       data (void)       { return m_pPixels; }
	inline const unsigned char* data (void) const { return m_pPixels; }
	inline bool uses_palette (void) const { return bUsePalette != 0; }

	int init_color (unsigned char r, unsigned char g, unsigned char b, unsigned char a);

	// Acces par pixel. Un (i,j) hors limites est un bug d'APPELANT, pas une
	// condition de donnee : ces methodes renvoient false et ne touchent a rien,
	// et un assert le fait remonter au developpement. Elles n'ecrivent PLUS sur
	// la console -- une bibliotheque n'a pas a le faire, et le diagnostic partait
	// d'un accesseur appele une fois par pixel : une boucle fautive noyait la
	// sortie sous des millions de lignes.
	bool set_pixel (unsigned int i, unsigned int j,
			unsigned char r, unsigned char g, unsigned char b, unsigned char a);
	bool set_pixel_int (unsigned int i, unsigned int j, int c);
	bool set_pixel_index (unsigned int i, unsigned int j, unsigned int index);
	// En echec, les quatre canaux sont mis a 0 (comportement conserve).
	bool get_pixel (unsigned int i, unsigned int j,
			unsigned char *r, unsigned char *g, unsigned char *b, unsigned char *a) const;

	// Ces six-la portent la VALEUR dans leur retour : il n'y reste pas de place
	// pour un booleen. Hors limites, get_r/g/b/a renvoient 0 -- indistinguable
	// d'un pixel noir legitime -- et get_pixel_index renvoie -1. Preferer
	// get_pixel() quand l'appelant doit pouvoir detecter l'echec.
	int get_pixel_int (unsigned int i, unsigned int j) const;
	int get_pixel_index (unsigned int i, unsigned int j) const;
	unsigned char get_r (unsigned int i, unsigned int j) const;
	unsigned char get_g (unsigned int i, unsigned int j) const;
	unsigned char get_b (unsigned int i, unsigned int j) const;
	unsigned char get_a (unsigned int i, unsigned int j) const;
	void get_nearest_pixel (float u, float v,
				unsigned char *r, unsigned char *g, unsigned char *b, unsigned char *a) const;
	
	//
	// palette
	//
	int palettize (const Img &src);
	Palette* get_palette (void);
	int flood_fill (unsigned int x, unsigned int y, unsigned char r, unsigned char g, unsigned char b);

	// Étiquetage des composantes connexes 4-connexes de couleur identique (RGB ;
	// l'alpha n'entre pas dans l'égalité). `labels` reçoit un indice de composante
	// par pixel, dans l'ordre de première rencontre en balayage raster ; `colors`,
	// s'il est fourni, reçoit la couleur de chaque composante. Renvoie le nombre de
	// composantes, ou -1 si l'image est vide.
	//
	// Complète flood_fill, qui REMPLIT sans étiqueter : il ne rend aucune carte de
	// composantes exploitable.
	int label_components (std::vector<int>& labels, std::vector<Color>* colors = nullptr) const;

	void convert_to_grayscale (grayscale_method_type grayscale_method_id = GRAYSCALE_LUMINOSITY, unsigned char nlevels = 255);

	// Mires de test -> ImgTestPattern (image_test_pattern.h)
	// Histogramme   -> ImgHistogram   (image_histogram.h)

	void invert (void);
	void contrast (float k);

	// 
	int get_mean_value (void) const;
	int get_median_value (void) const;

	int multiply (const Img &src);

	// Filtres et colorimetrie -> ImgFilter   (image_filter.h)
	// Quantification          -> ImgQuantize (image_quantization.h)
	// Binarisation            -> ImgBinarize (image_binarization.h)
	// Geodesique              -> ImgGeodesic (image_geodesic.h)

	//
	// crop / resample
	//
	int crop (const Img &src, int x, int y, unsigned int width, unsigned int height);
	// mode 0 : nearest neighbour
	//      1 : bilinear
	//      2 : couleur majoritaire du superpixel, pas CONSTANT (m_iWidth/width en
	//          division entière) -- les dernières colonnes/lignes de la source ne
	//          sont pas lues quand les dimensions ne se divisent pas. Historique.
	//      3 : couleur majoritaire du superpixel, bornes de bloc EXACTES
	//          [i*W/w, (i+1)*W/w) -- couvre le reste de la division, contrairement
	//          au mode 2. Égalité départagée par valeur RGB croissante, pour que le
	//          résultat ne dépende pas de l'ordre de parcours.
	int resize (unsigned int width, unsigned int height, int mode=1);
	int resize_pixel (unsigned int n);

	int copy (unsigned int x, unsigned int y, const Img &src);
	int concatenate (const Img &src);

	int rotate (int mode);

	int resize_canvas (unsigned int width, unsigned int height, int positioning,
			   unsigned char bg_r, unsigned char bg_g, unsigned char bg_b, unsigned char bg_a);

	// Primitives de trace + smooth_transition -> ImgDraw (image_drawing.h)

private:
	void copyFrom (const Img &img);   // copie profonde partagée (ctor de copie + operator=)
	int resize_memory (unsigned int width, unsigned int height, bool use_palette=false);
	// The per-format import_*/export_* helpers (+ compute_colormap) were moved to
	// ImgIO (image_io.h). Img::load/save remain below as thin delegators.

private:
	// Representation (RGBA8 interleaved). Accessed externally only through
	// data()/width()/height()/get_palette()/uses_palette(); friends (ImgIO) and
	// Img's own methods use them directly.
	unsigned char *m_pPixels;
	unsigned int m_iWidth, m_iHeight;

	// use a palette
	int bUsePalette;
	Palette *m_pPalette;
};
