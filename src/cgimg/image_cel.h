#pragma once

#include <cstddef>
#include <vector>

// Image CEL ou PIC non compressee d'Autodesk Animator Pro, telle qu'OBSERVEE sur un
// fichier : en-tete de 32 octets (0x9119, largeur, hauteur, x, y, 8 bits, compression 0,
// octets de pixels), palette de 256 x 3 valeurs de 0 a 63, puis un octet par pixel, lignes
// de haut en bas. La position x, y est ignoree. [H] L'indice 0 est rendu opaque.
namespace cgcel {

// Vrai si l'en-tete ENTIER est coherent avec la taille des donnees, dimensions rendues.
bool probe (const unsigned char* data, size_t size, unsigned int& width, unsigned int& height);

// RGBA opaque ; faux si probe l'est.
bool decode (const unsigned char* data, size_t size, unsigned int& width, unsigned int& height,
             std::vector<unsigned char>& rgba);

} // namespace cgcel
