#pragma once

// GEOMETRIE DES SURCOUCHES -- calcul pur, sans GL.
//
// Les surcouches (fil de fer, avertissements topologiques, points, normales,
// elements 'l' / 'p' du fichier) etaient emises en mode immediat a CHAQUE
// image : un glVertex3f par extremite, soit ~168 M appels par image et par
// surcouche sur un STL de 28 M triangles (debt_cgre.md, 🔴 n°2). Elles sont
// desormais construites UNE FOIS par revision du maillage dans des tampons GPU
// (overlay_buffers.h), puis dessinees par glDrawElements / glDrawArrays.
//
// Ce fichier produit le CONTENU de ces tampons. Il est separe de la partie GL
// pour etre teste sans contexte : chaque fonction reproduit, sommet pour sommet
// et dans le meme ordre, ce qu'emettait l'ancienne boucle glBegin / glEnd --
// c'est ce qui garantit une image identique (meme rasterisation, meme ordre
// de recouvrement).
//
// BORNES. Tout indice designe un sommet existant : une arete ou un point dont
// un indice est >= nVertices est ecarte. L'ancien code ne bornait que les
// elements 'l' / 'p' ; le fil de fer et les avertissements lisaient hors du
// tableau de positions (debt_cgre.md, 🔴 n°1).

#include <cstddef>
#include <vector>

class Mesh;

namespace cgre
{
namespace overlay
{
	//! Nombre MAXIMAL d'indices du fil de fer : deux par arete de face (chaque
	//! face de n coins a n aretes). Sert a dimensionner le tampon avant de le
	//! remplir ; le nombre reellement ecrit peut etre inferieur (aretes ecartees).
	size_t WireframeIndexBound (const Mesh &mesh);

	//! Fil de fer en paires GL_LINES : pour chaque face, dans l'ordre, les aretes
	//! (c[j], c[(j+1) % n]). Ecrit au plus WireframeIndexBound indices dans
	//! `out` ; rend le nombre ecrit.
	size_t FillWireframeIndices (const Mesh &mesh, unsigned int *out);

	//! Les paires (a, b) de `pairs` dont les deux indices sont < nVertices, dans
	//! l'ordre. Un dernier indice isole (taille impaire) est ignore, comme
	//! GL_LINES l'ignorait.
	std::vector<unsigned int> ValidPairs (const std::vector<unsigned int> &pairs,
	                                      unsigned int nVertices);

	//! Vrai si toutes les paires sont valides et la taille paire : le vecteur
	//! peut alors etre televerse tel quel, sans copie.
	bool AllPairsValid (const std::vector<unsigned int> &pairs, unsigned int nVertices);

	//! Les indices de `indices` qui sont < nVertices, dans l'ordre.
	std::vector<unsigned int> ValidIndices (const std::vector<unsigned int> &indices,
	                                        unsigned int nVertices);

	//! Segments des normales par sommet, en GL_LINES non indexees : pour chaque
	//! sommet i, p_i puis p_i + scale * n_i (6 flottants par sommet). Vide si le
	//! maillage n'a pas de normales par sommet.
	std::vector<float> VertexNormalSegments (const Mesh &mesh, float scale);
}
}
