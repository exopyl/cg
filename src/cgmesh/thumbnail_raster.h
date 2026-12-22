#pragma once

// Rendu logiciel d'un modele en vignette : projection orthographique de trois
// quarts, Z vers le haut, tampon de profondeur, eclairage diffus a deux faces.
// Aucun contexte OpenGL : utilisable dans un processus sans fenetre.
//
// Couleur : texture ou diffuse du materiau, a defaut couleurs par sommet, a
// defaut gris. Un maillage sans face est rendu en nuage de points, avec ses
// segments s'il en a.

#include <cstdint>
#include <vector>

class Mesh;

struct ThumbnailImage
{
	int size = 0;
	std::vector<std::uint8_t> rgba;   // size * size * 4, ligne du haut d'abord, fond transparent
};

// `supersample` : echantillons par pixel et par axe. Faux, `out` inchange, si
// aucun sommet n'est fini ou si les parametres sont invalides.
bool RenderThumbnail (const std::vector<Mesh*>& meshes, int size, ThumbnailImage& out, int supersample = 2);
