#pragma once

// Primitives parametriques des scenes 3ds Max R1 et R2 : Box, Tube, Cylinder et Sphere.
// En-tete INTERNE a cgmesh ; format, preuves et refus : max_legacy_primitives.cpp.

#include "max_file.h"
#include "max_legacy_blocks.h"

#include <cstdint>
#include <string>

namespace cgmax {

// Bloc de valeur d'un parametre : f32, i32, u32 booleen.
constexpr uint16_t kReal = 0x0100, kInteger = 0x0101, kBoolean = 0x0104;

// Valeurs d'un ParamBlock, en bits du fichier.
using ParamValues = std::array<uint32_t, 11>;

// Les `count` parametres, de types `types`, du ParamBlock de version `wanted` que designe `link`,
// une liste d'une reference. `count` ne depasse pas la taille de ParamValues.
bool readParamBlock (const Scene& scene, const Chunk* link, uint8_t wanted, const uint16_t* types, uint32_t count,
                     ParamValues& values, std::string& err);

bool isPrimitive (const ClassKey& k);

enum class PrimitiveKind : uint8_t { box, tube, cylinder, sphere };

// Parametres verifies : tout ce qui suit la lecture est borne par eux.
struct Primitive
{
	PrimitiveKind kind = PrimitiveKind::box;
	float length = 0, width = 0;     // Y, X ; Box
	float height = 0;                // Z ; negative : vers le bas ; sauf Sphere
	float outer = 0, inner = 0;      // rayons ; inner : Tube
	uint32_t sides = 0;              // autour de Z ; sauf Box
	uint32_t lengthSegments = 1, widthSegments = 1, heightSegments = 1, capSegments = 1;
	bool firstRelease = false;       // fichier R1 ; Cylinder
	bool quarterTurn = false;        // anneaux partant de +Y et non de +X ; Sphere
	bool numbered = true;            // rang de chaque sommet et de chaque face etabli
	bool identified = true;          // ID de materiau de chaque face etabli

	const char* name () const;
	MeshSize size () const;
};

// N'alloue rien a la mesure des parametres. false, avec le motif dans `err`, si l'un d'eux
// n'est pas compris ou sort de ce qui a ete observe.
bool readPrimitive (const Scene& scene, int32_t index, Primitive& out, std::string& err);

// Maillage de la primitive, sous la forme des blocs d'un maillage ordinaire.
void buildPrimitive (const Primitive& p, OwnedMesh& out);

} // namespace cgmax
