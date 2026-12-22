#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include <cgarchi/classical_monument.h>
#include <cgarchi/classical_temple_labels.h>
#include "../src/cgmesh/material.h"
#include "../src/cgmesh/mesh.h"

// ===========================================================================
//  Vue du temple et plages classees, jusqu'aux materiaux du Parthenon
// ===========================================================================

using namespace cgarchi::classical;

namespace
{

// Vue fictive : trois classes, qui dependent de l'element et du cote.
class FictitiousView : public TemplePieceView
{
public:
	std::string ClassOf (const TempleAddress &address) const override
	{
		if (address.element != TempleElement::Column)
			return "fictif:reste";
		return address.side == PeristyleSide::Front ? "fictif:colonne-avant" : "fictif:colonne";
	}
	std::vector<std::string> Classes () const override
	{
		return {"fictif:colonne-avant", "fictif:colonne", "fictif:reste"};
	}
};

MaterialPalette PaletteOf (const TemplePieceView &view)
{
	MaterialPalette palette;
	unsigned char shade = 0;
	for (const std::string &key : view.Classes ())
	{
		shade = static_cast<unsigned char> (shade + 40);
		palette[key] = [shade] { return std::make_unique<MaterialColor> (shade, shade, shade); };
	}
	return palette;
}

double ElapsedMs (const std::function<void ()> &f)
{
	const auto start = std::chrono::steady_clock::now ();
	f ();
	return std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now () - start).count ();
}

double Median (std::vector<double> values)
{
	std::sort (values.begin (), values.end ());
	return values[values.size () / 2];
}

} // namespace

TEST (TEST_cgarchi_classical_temple_labels, each_part_becomes_one_range_of_its_class_in_order)
{
	const std::vector<TempleMeshPart> parts = {
		{{TempleElement::KrepisStep, PeristyleSide::Front, 0}, 0, 8, 0, 12},
		{{TempleElement::Column, PeristyleSide::Front, 1}, 8, 50, 12, 90},
		{{TempleElement::Column, PeristyleSide::Left, 1}, 58, 50, 102, 90},
	};
	const std::vector<ClassifiedRange> ranges = ClassifyTempleParts (FictitiousView (), parts);
	const char *const keys[] = {"fictif:reste", "fictif:colonne-avant", "fictif:colonne"};
	ASSERT_EQ (ranges.size (), parts.size ());
	for (std::size_t i = 0; i < parts.size (); ++i)
	{
		EXPECT_EQ (ranges[i].firstFace, parts[i].firstFace) << i;
		EXPECT_EQ (ranges[i].faceCount, parts[i].faceCount) << i;
		EXPECT_EQ (ranges[i].key, keys[i]) << i;
	}
	EXPECT_TRUE (ClassifyTempleParts (FictitiousView (), {}).empty ());
}

// Les plages du Parthenon couvrent chaque face exactement une fois, et chaque
// face recoit le materiau de la classe de sa piece. La classe attendue vient
// d'une table par face remplie depuis les parties, sans les plages classees.
TEST (TEST_cgarchi_classical_temple_labels, every_face_of_the_parthenon_gets_the_material_of_its_part)
{
	const MonumentBuild build = BuildMonumentMesh (EmbeddedMonument ("temple-parthenon"));
	ASSERT_TRUE (build.mesh);
	Mesh &mesh = *build.mesh;
	const unsigned faces = mesh.GetNFaces ();
	ASSERT_GT (faces, 0u);
	ASSERT_EQ (mesh.GetNMaterials (), 0u);

	const FictitiousView view;
	std::vector<unsigned> cover (faces, 0u);
	std::vector<const TempleMeshPart *> partOf (faces, nullptr);
	std::set<std::string> met;
	std::size_t emptyParts = 0;
	for (const TempleMeshPart &part : build.parts)
	{
		ASSERT_LE (part.firstFace, faces);
		ASSERT_LE (part.faceCount, faces - part.firstFace);
		emptyParts += part.faceCount == 0 ? 1u : 0u;
		met.insert (view.ClassOf (part.address));
		for (unsigned f = part.firstFace; f < part.firstFace + part.faceCount; ++f)
		{
			++cover[f];
			partOf[f] = &part;
		}
	}
	EXPECT_EQ (emptyParts, 0u);
	ASSERT_EQ (static_cast<std::size_t> (std::count (cover.begin (), cover.end (), 1u)), cover.size ());
	ASSERT_EQ (met.size (), 3u);

	const std::vector<ClassifiedRange> ranges = ClassifyTempleParts (view, build.parts);
	ApplyClassMaterials (mesh, ranges.data (), ranges.size (), PaletteOf (view));
	ASSERT_EQ (mesh.GetNMaterials (), met.size ());
	std::map<std::string, unsigned> idOf;
	for (unsigned id = 0; id < mesh.GetNMaterials (); ++id)
		idOf[mesh.GetMaterial (id)->GetName ()] = id;
	ASSERT_EQ (idOf.size (), met.size ());

	std::size_t wrong = 0;
	for (unsigned f = 0; f < faces; ++f)
	{
		const auto expected = idOf.find (view.ClassOf (partOf[f]->address));
		if (expected == idOf.end () || static_cast<unsigned> (mesh.GetFaceMaterialId (f)) != expected->second)
			++wrong;
	}
	EXPECT_EQ (wrong, 0u) << "sur " << faces << " faces";
}

// Instrument, hors suite (--gtest_also_run_disabled_tests) : medianes de 5
// mesures sur le Parthenon, apres un appel de chauffe, de BuildMonumentMesh et
// du classement suivi de l'affectation, sur un maillage neuf a chaque mesure.
TEST (TEST_cgarchi_classical_temple_labels, DISABLED_assignment_cost_on_the_parthenon)
{
	const MonumentData &data = EmbeddedMonument ("temple-parthenon");
	const FictitiousView view;
	const MaterialPalette palette = PaletteOf (view);
	MonumentBuild build = BuildMonumentMesh (data);
	std::vector<double> buildMs, assignMs;
	for (int run = 0; run < 5; ++run)
	{
		build = MonumentBuild ();   // le maillage precedent est libere hors mesure
		buildMs.push_back (ElapsedMs ([&] { build = BuildMonumentMesh (data); }));
		assignMs.push_back (ElapsedMs ([&] {
			const std::vector<ClassifiedRange> ranges = ClassifyTempleParts (view, build.parts);
			ApplyClassMaterials (*build.mesh, ranges.data (), ranges.size (), palette);
		}));
	}
	std::printf ("COUT %u faces, %zu plages : BuildMonumentMesh %.1f ms, affectation %.2f ms, rapport %.2f %%\n",
	             build.mesh->GetNFaces (), build.parts.size (), Median (buildMs), Median (assignMs),
	             100.0 * Median (assignMs) / Median (buildMs));
}
