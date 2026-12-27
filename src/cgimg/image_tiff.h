#pragma once

#include <cstddef>
#include <string>
#include <vector>

// Lecteur TIFF, limite a ce que declare probe : premiere image du fichier, en bandes,
// 8 bits par composante entrelacee ; gris, palette ou RVB, avec ou sans alpha ; sans
// compression, LZW ou PackBits, predicteur horizontal compris. Toute autre variante est
// refusee avec sa raison.
namespace cgtiff {

// Vrai si les octets commencent par la signature d'un TIFF.
bool matches (const unsigned char* data, size_t size);

// Dimensions de l'image, sans rien decoder ni allouer selon elles. Rend la raison du
// refus, vide si `decode` sait lire cette variante.
std::string probe (const unsigned char* data, size_t size, unsigned int& width, unsigned int& height);

// RGBA, lignes de haut en bas, alpha non premultiplie ; une composante supplementaire
// qui ne se declare pas alpha est ignoree. Rend la raison de l'echec, vide si l'image est lue.
std::string decode (const unsigned char* data, size_t size, unsigned int& width, unsigned int& height,
                    std::vector<unsigned char>& rgba);

} // namespace cgtiff
