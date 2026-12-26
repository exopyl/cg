#pragma once

// Primitives parametriques des scenes 3ds Max R1 et R2 : Box et Tube. En-tete INTERNE a
// cgmesh ; format, preuves et refus : max_legacy_primitives.cpp.

#include "max_file.h"
#include "max_legacy_blocks.h"

#include <cstdint>
#include <string>

namespace cgmax {

bool isPrimitive (const ClassKey& k);

// Parametres verifies : tout ce qui suit la lecture est borne par eux.
struct Primitive
{
	bool tube = false;
	float length = 0, width = 0, height = 0;   // Y, X, Z ; Box, sauf height
	float outer = 0, inner = 0;                // rayons ; Tube
	uint32_t sides = 0;                        // Tube

	const char* kind () const { return tube ? "Tube" : "Box"; }
	MeshSize size () const;
};

// N'alloue rien a la mesure des parametres. false, avec le motif dans `err`, si l'un d'eux
// n'est pas compris ou sort de ce qui a ete observe.
bool readPrimitive (const Scene& scene, int32_t index, Primitive& out, std::string& err);

// Maillage de la primitive, sous la forme des blocs d'un maillage ordinaire.
void buildPrimitive (const Primitive& p, OwnedMesh& out);

} // namespace cgmax
