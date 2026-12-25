#pragma once

// Champ de hauteurs -> carte de normales tangentes.
//
// Convention de glTF 2.0 : X vers la DROITE de l'image, Y vers le HAUT de l'image
// (rouge et vert croissants), Z vers l'exterieur de la surface ; 8 bits par
// composante, n = 2 c / 255 - 1. Une hauteur plus grande est plus loin de la
// surface : le bord gauche d'une bosse regarde vers -X. La base qui l'accompagne
// est celle de generateTangents (tangents.h).

#include "../cgimg/cgimg.h"

#include <memory>
#include <vector>

struct NormalMapOptions
{
	// Pente de la surface en fonction du gradient de l'image :
	//   (pente X, pente Y) = slope x (dh / texel vers la droite, dh / texel vers le haut).
	// Diagonale pour une texture posee droite ; les termes croises servent a une
	// texture dont les axes ne sont pas perpendiculaires sur la surface.
	double slope[2][2] = { { 1.0, 0.0 }, { 0.0, 1.0 } };

	// Par axe, la derniere colonne (ligne) est voisine de la premiere. Sinon la
	// pente du bord se mesure d'un seul cote.
	bool repeat[2] = { true, true };
};

// `heights` : width x height valeurs, premiere ligne en haut ; une valeur non finie
// vaut 0. Rend une image RGBA opaque, ou nullptr si les dimensions sont nulles ou
// ne correspondent pas au tableau.
std::shared_ptr<Img> normalMapFromHeights (const std::vector<float>& heights, unsigned int width,
                                           unsigned int height, const NormalMapOptions& options = {});
