#pragma once

// Allocateur de stb_image, a inclure AVANT chaque <stb/stb_image.h> qui definit
// STB_IMAGE_IMPLEMENTATION. Memoire mise a zero : d'un JPEG dont un marqueur de
// reprise manque, stb rend l'image sans avoir ecrit les blocs perdus, donc le contenu
// du tas. Les agrandissements (STBI_REALLOC) ne le sont pas : stb n'en lit que les
// octets deja ecrits (sortie de zlib, blocs IDAT, vues d'un GIF anime).

#include <stdlib.h>

#define STBI_MALLOC(size)       calloc (1, (size))
#define STBI_REALLOC(p, size)   realloc ((p), (size))
#define STBI_FREE(p)            free (p)
