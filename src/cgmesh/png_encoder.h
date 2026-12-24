#pragma once

// Encodeur PNG minimal : 8 bits par canal, RGB ou RGBA, non entrelace.
//
// Vit dans cgmesh et non dans cgimg : la compression vient de la zlib liee a
// cgmesh, que cgimg ne lie pas. L'en-tete n'expose rien de zlib.

#include <string>

namespace cgpng {

// `rgba` : width x height pixels RGBA8 entrelaces, premiere ligne en haut.
// `keepAlpha` faux : le canal alpha est ecarte et le fichier est en RGB.
//
// Rend les octets d'un fichier PNG entier, ou une chaine VIDE : dimension nulle,
// image de plus de 2^30 octets, echec de la compression, ou cgmesh bati sans
// zlib (CG_HAS_ZLIB absent).
std::string encode (const unsigned char* rgba, unsigned int width, unsigned int height, bool keepAlpha);

} // namespace cgpng
