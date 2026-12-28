#pragma once

// Transformations des scenes 3ds Max R1 et R2 : noeuds et modificateur XForm. En-tete
// INTERNE a cgmesh ; format, preuves et refus : max_legacy_transform.cpp.

#include "max_file.h"

#include <array>
#include <string>

namespace cgmax {

using Matrix3 = std::array<std::array<double, 3>, 3>;

// Vecteurs colonnes : p -> m p + t. Identite par defaut.
struct Transform
{
	Matrix3 m {{ {{ 1, 0, 0 }}, {{ 0, 1, 0 }}, {{ 0, 0, 1 }} }};
	std::array<double, 3> t {{ 0, 0, 0 }};

	std::array<double, 3> apply (const std::array<double, 3>& p) const;
};

Transform multiply (const Transform& a, const Transform& b);
double determinant (const Matrix3& m);

// T . R . (A S At) ; un bloc absent ou trop court vaut l'identite.
Transform compose (const Chunk* position, const Chunk* orientation, const Chunk* scale);

// Controleur Position/Rotation/Scale.
bool isPrs (const ClassKey& k);

// XForm lu en entier : la transformation, et la boite (min, max) du maillage qu'il a recu.
struct XForm
{
	Transform transform;
	bool mirrored = false;   // determinant negatif
	std::array<float, 6> box {{ 0, 0, 0, 0, 0, 0 }};
};

bool isXForm (const ClassKey& k);

// false, avec le motif dans `err`, si une donnee n'est pas comprise. Cout borne quel que
// soit le contenu des objets designes.
bool readXForm (const Scene& scene, const Chunk& modifier, const Chunk& context, XForm& out, std::string& err);

} // namespace cgmax
