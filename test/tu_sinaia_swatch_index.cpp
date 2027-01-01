//
// Pastilles de l'arbre des matériaux de sinaia (sinaia/SwatchIndex.h, sans wxWidgets),
// sur un 3DS assemblé pièce par pièce : des milliers d'objets, dont la moitié sont des
// groupes vides, qui se partagent quelques matériaux.
//
#include <gtest/gtest.h>

#include <cstdio>
#include <string>

#include "synthetic_3ds.h"
#include "../sinaia/SwatchIndex.h"
#include "../src/cgmesh/material.h"
#include "../src/cgmesh/vmeshes.h"
#include "../src/cgmesh/vmeshes_io.h"

using namespace synthetic_3ds;

namespace {

// Un groupe : aucun sommet, et pas de bloc de faces.
std::string EmptyObject (const std::string& name)
{
	return Object (name, Vertices ({}));
}

std::string TriangleObject (const std::string& name, const std::string& material)
{
	return Object (name, Vertices ({ 0, 0, 0, 1, 0, 0, 0, 1, 0 }) + Faces ({ 0, 1, 2 }, MaterialGroup (material, { 0 })));
}

} // namespace

TEST (SinaiaSwatchIndex, ManyMeshesSharingFewMaterialsNeedOneImagePerColor)
{
	const int pairs = 2000;

	std::string editor = MaterialEntry ("red", 200, 10, 10) + MaterialEntry ("blue", 10, 10, 200);
	for (int i = 0; i < pairs; ++i)
	{
		// Nom en Latin-1, invalide en UTF-8.
		editor += EmptyObject ("r\xE9" "f " + std::to_string (i));
		editor += TriangleObject ("stud " + std::to_string (i), i % 2 ? "red" : "blue");
	}

	const std::string path = "tu_sinaia_swatch_index.3ds";
	ASSERT_TRUE (WriteFile (path, editor));

	VMeshes meshes;
	const bool loaded = VMeshesIO::load (meshes, path.c_str ());
	std::remove (path.c_str ());
	ASSERT_TRUE (loaded);
	ASSERT_EQ (meshes.GetNMeshes (), 2u * pairs);
	EXPECT_EQ (meshes.GetNVertices (), 3u * pairs);
	EXPECT_EQ (meshes.GetNFaces (), 1u * pairs);

	// Le parcours de l'arbre : deux pastilles, diffuse et ambiante, par materiau.
	sinaia::SwatchIndex swatches;
	int images = 2;   // les deux icones fixes de la liste
	int rows = 0;
	auto add = [&] (const sinaia::SwatchColor&) { return images++; };
	for (Mesh* mesh : meshes.GetMeshes ())
		for (unsigned int i = 0; i < mesh->GetNMaterials (); ++i)
		{
			auto* color = dynamic_cast<MaterialColorExt*> (mesh->GetMaterial (i));
			if (!color)
				continue;
			for (const float* c : { color->m_fDiffuse, color->m_fAmbient })
			{
				const int expected = c[0] > c[2] ? 1 : 0;   // "blue" vient en premier
				EXPECT_EQ (swatches.IndexOf (sinaia::ToSwatchColor (c[0], c[1], c[2]), add), 2 + expected);
				++rows;
			}
		}

	EXPECT_EQ (rows, 2 * pairs);
	EXPECT_EQ (images, 4);
}

TEST (SinaiaSwatchIndex, ComponentsOutsideUnitRangeAreClamped)
{
	const sinaia::SwatchColor c = sinaia::ToSwatchColor (-1.f, 0.5f, 7.f);
	EXPECT_EQ (c.r, 0);
	EXPECT_EQ (c.g, 128);
	EXPECT_EQ (c.b, 255);
}
