#include <gtest/gtest.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <regex>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include <cgarchi/classical_material_palettes.h>
#include "../src/cgmesh/material.h"
#include "../src/cgmesh/mesh.h"

// ===========================================================================
//  Affectation d'un materiau par classe a des plages de faces
// ===========================================================================
//
// Famille fictive de deux pieces : ce fichier ne nomme aucun type du temple.

using cgarchi::classical::ApplyClassMaterials;
using cgarchi::classical::ClassifiedRange;
using cgarchi::classical::MaterialPalette;

namespace
{

constexpr unsigned kNoMaterial = static_cast<unsigned> (MATERIAL_NONE);

// Bande de `faces` triangles.
std::unique_ptr<Mesh> MakeStrip (unsigned faces)
{
	auto mesh = std::make_unique<Mesh> (faces + 2, faces);
	for (unsigned v = 0; v < faces + 2; ++v)
		mesh->SetVertex (v, static_cast<float> (v), static_cast<float> (v % 2), 0.f);
	for (unsigned f = 0; f < faces; ++f)
		mesh->FaceAt (f)->SetTriangle (f, f + 1, f + 2);
	return mesh;
}

std::unique_ptr<Material> MakeColor (int r, int g, int b)
{
	return std::make_unique<MaterialColor> (static_cast<unsigned char> (r), static_cast<unsigned char> (g),
	                                        static_cast<unsigned char> (b));
}

MaterialPalette TwoClassPalette ()
{
	return {{"fictif:pied", [] { return MakeColor (255, 0, 0); }}, {"fictif:tige", [] { return MakeColor (0, 0, 255); }}};
}

// Donne a la face `face` un materiau nomme "present", d'id 0.
void AddPresentMaterial (Mesh &mesh, unsigned face)
{
	std::unique_ptr<Material> present = MakeColor (9, 9, 9);
	present->SetName ("present");
	mesh.SetFaceMaterialId (face, mesh.Material_Add (present.release ()));
}

std::vector<unsigned> FaceMaterials (const Mesh &mesh)
{
	std::vector<unsigned> ids;
	for (unsigned f = 0; f < mesh.GetNFaces (); ++f)
		ids.push_back (static_cast<unsigned> (mesh.GetFaceMaterialId (f)));
	return ids;
}

// Message du refus de l'affectation, vide si elle est acceptee.
std::string RefusalOf (Mesh &mesh, const std::vector<ClassifiedRange> &ranges, const MaterialPalette &palette)
{
	try
	{
		ApplyClassMaterials (mesh, ranges.data (), ranges.size (), palette);
	}
	catch (const std::invalid_argument &e)
	{
		return e.what ();
	}
	return {};
}

// Refus, sur une bande de 6 faces, qui contient chacun des `fragments` et laisse
// intacts les ids des faces, les materiaux et la revision.
void ExpectRefusedUnchanged (const std::vector<ClassifiedRange> &ranges, const MaterialPalette &palette,
                             const std::vector<std::string> &fragments)
{
	const auto mesh = MakeStrip (6);
	AddPresentMaterial (*mesh, 1);
	const std::vector<unsigned> before = FaceMaterials (*mesh);
	const std::uint64_t revision = mesh->GetRevision ();

	const std::string refusal = RefusalOf (*mesh, ranges, palette);
	EXPECT_EQ (refusal.rfind ("Materiaux : ", 0), 0u) << "refus : '" << refusal << "'";
	for (const std::string &fragment : fragments)
		EXPECT_NE (refusal.find (fragment), std::string::npos) << "'" << fragment << "' absent de '" << refusal << "'";
	EXPECT_EQ (FaceMaterials (*mesh), before);
	ASSERT_EQ (mesh->GetNMaterials (), 1u);
	EXPECT_EQ (mesh->GetMaterial (0u)->GetName (), "present");
	EXPECT_EQ (mesh->GetRevision (), revision);
}

// Fichiers du depot atteints par les inclusions de `root` (chemin relatif a
// src/), lui compris : cloture transitive, sans preprocesseur, donc branches
// #if comprises. Une inclusion se cherche dans le dossier de l'incluant, puis
// dans src/, puis dans les dossiers publics des bibliotheques ; celle qui n'y
// est pas est externe a src/ et n'est pas suivie.
std::set<std::string> IncludeClosure (const std::string &root)
{
	namespace fs = std::filesystem;
	const fs::path src = (fs::path (CG_TEST_SOURCE_DIR) / "src").lexically_normal ();
	const std::regex include ("^\\s*#\\s*include\\s*[<\"]([^>\"]+)[>\"].*");
	std::set<std::string> reached;
	std::vector<fs::path> pending = {(src / root).lexically_normal ()};
	while (!pending.empty ())
	{
		const fs::path file = pending.back ();
		pending.pop_back ();
		if (!reached.insert (file.lexically_relative (src).generic_string ()).second)
			continue;
		std::ifstream in (file);
		EXPECT_TRUE (in.is_open ()) << file.generic_string ();
		const std::vector<fs::path> bases = {file.parent_path (), src, src / "cgmesh", src / "cgimg", src / "cgmath"};
		std::string line;
		while (std::getline (in, line))
		{
			if (!line.empty () && line.back () == '\r')
				line.pop_back ();
			std::smatch match;
			if (line.find ("include") == std::string::npos || !std::regex_match (line, match, include))
				continue;
			for (const fs::path &base : bases)
			{
				const fs::path candidate = (base / match[1].str ()).lexically_normal ();
				if (fs::is_regular_file (candidate))
				{
					pending.push_back (candidate);
					break;
				}
			}
		}
	}
	return reached;
}

// Fichiers de cgarchi atteints depuis `root`, hors ceux du module generique :
// tout autre en-tete de cgarchi compte comme en-tete de famille.
std::set<std::string> FamilyHeaders (const std::string &root)
{
	std::set<std::string> families;
	for (const std::string &file : IncludeClosure (root))
		if (file.rfind ("cgarchi/", 0) == 0 && file.rfind ("cgarchi/classical_material_palettes.", 0) != 0)
			families.insert (file);
	return families;
}

} // namespace

// Contrat generique : une famille quelconque, ici deux pieces, n'a besoin que de
// plages et de cles. Les plages arrivent dans le desordre et laissent la face 3
// libre.
TEST (TEST_cgarchi_classical_material_palettes, a_fictitious_family_of_two_ranges_gets_the_exact_id_on_each_face)
{
	const auto mesh = MakeStrip (7);
	const std::vector<ClassifiedRange> ranges = {{4, 3, "fictif:tige"}, {0, 3, "fictif:pied"}};
	ApplyClassMaterials (*mesh, ranges.data (), ranges.size (), TwoClassPalette ());

	EXPECT_EQ (FaceMaterials (*mesh), (std::vector<unsigned> {1, 1, 1, kNoMaterial, 0, 0, 0}));
	ASSERT_EQ (mesh->GetNMaterials (), 2u);
	EXPECT_EQ (mesh->GetMaterial (0u)->GetName (), "fictif:tige");
	EXPECT_EQ (mesh->GetMaterial (1u)->GetName (), "fictif:pied");
	const auto *stem = dynamic_cast<const MaterialColor *> (mesh->GetMaterial (0u));
	ASSERT_NE (stem, nullptr);
	EXPECT_EQ (stem->GetFloatRed (), 0.f);
	EXPECT_EQ (stem->GetFloatBlue (), 1.f);
}

// Une classe de plusieurs plages n'a qu'un materiau, fabrique une fois ; une
// classe citee par une seule plage vide n'en a pas.
TEST (TEST_cgarchi_classical_material_palettes, there_is_one_material_per_class_met)
{
	int made = 0;
	MaterialPalette palette = TwoClassPalette ();
	palette["fictif:pied"] = [&made] {
		++made;
		return MakeColor (1, 2, 3);
	};
	const auto mesh = MakeStrip (6);
	const std::vector<ClassifiedRange> ranges = {{0, 2, "fictif:pied"}, {2, 0, "fictif:tige"}, {2, 4, "fictif:pied"}};
	ApplyClassMaterials (*mesh, ranges.data (), ranges.size (), palette);
	EXPECT_EQ (made, 1);
	ASSERT_EQ (mesh->GetNMaterials (), 1u);
	EXPECT_EQ (mesh->GetMaterial (0u)->GetName (), "fictif:pied");
	EXPECT_EQ (FaceMaterials (*mesh), std::vector<unsigned> (6, 0u));
}

TEST (TEST_cgarchi_classical_material_palettes, the_materials_already_there_keep_their_ids)
{
	const auto mesh = MakeStrip (3);
	AddPresentMaterial (*mesh, 0);
	const std::vector<ClassifiedRange> ranges = {{1, 1, "fictif:pied"}, {2, 1, "fictif:tige"}};
	ApplyClassMaterials (*mesh, ranges.data (), ranges.size (), TwoClassPalette ());
	EXPECT_EQ (FaceMaterials (*mesh), (std::vector<unsigned> {0, 1, 2}));
	ASSERT_EQ (mesh->GetNMaterials (), 3u);
	EXPECT_EQ (mesh->GetMaterial (0u)->GetName (), "present");
	EXPECT_EQ (mesh->GetMaterial (1u)->GetName (), "fictif:pied");
	EXPECT_EQ (mesh->GetMaterial (2u)->GetName (), "fictif:tige");
}

TEST (TEST_cgarchi_classical_material_palettes, no_range_changes_nothing)
{
	const auto mesh = MakeStrip (2);
	const std::uint64_t revision = mesh->GetRevision ();
	ApplyClassMaterials (*mesh, nullptr, 0, TwoClassPalette ());
	EXPECT_EQ (mesh->GetNMaterials (), 0u);
	EXPECT_EQ (mesh->GetRevision (), revision);
}

// La palette amputee d'une cle est refusee en la nommant, alors que la palette
// entiere est acceptee ; la cle manquante est celle de la derniere plage, apres
// une plage affectable.
TEST (TEST_cgarchi_classical_material_palettes, a_key_missing_from_the_palette_is_refused_by_name)
{
	const std::vector<ClassifiedRange> ranges = {{0, 3, "fictif:pied"}, {3, 3, "fictif:tige"}};
	const auto accepted = MakeStrip (6);
	EXPECT_EQ (RefusalOf (*accepted, ranges, TwoClassPalette ()), "");

	MaterialPalette amputated = TwoClassPalette ();
	ASSERT_EQ (amputated.erase ("fictif:tige"), 1u);
	ExpectRefusedUnchanged (ranges, amputated, {"'fictif:tige'", "absente de la palette"});

	// Une plage vide n'echappe pas au controle de sa cle.
	ExpectRefusedUnchanged ({{0, 2, "fictif:pied"}, {2, 0, "inconnue"}}, TwoClassPalette (),
	                        {"'inconnue'", "absente de la palette"});
}

TEST (TEST_cgarchi_classical_material_palettes, a_range_outside_the_mesh_is_refused)
{
	const std::vector<std::string> fragments = {"'fictif:tige'", "sort du maillage", "6 faces"};
	ExpectRefusedUnchanged ({{0, 3, "fictif:pied"}, {3, 4, "fictif:tige"}}, TwoClassPalette (), fragments);
	ExpectRefusedUnchanged ({{0, 3, "fictif:pied"}, {7, 0, "fictif:tige"}}, TwoClassPalette (), fragments);
	// La somme firstFace + faceCount deborde 32 bits et retombe a 2.
	ExpectRefusedUnchanged ({{0, 3, "fictif:pied"}, {4, 0xFFFFFFFEu, "fictif:tige"}}, TwoClassPalette (), fragments);
}

TEST (TEST_cgarchi_classical_material_palettes, overlapping_ranges_are_refused)
{
	const std::vector<std::string> fragments = {"'fictif:pied'", "'fictif:tige'", "recouvre"};
	ExpectRefusedUnchanged ({{3, 3, "fictif:tige"}, {0, 4, "fictif:pied"}}, TwoClassPalette (), fragments);
	ExpectRefusedUnchanged ({{2, 1, "fictif:tige"}, {2, 1, "fictif:pied"}}, TwoClassPalette (), fragments);
}

TEST (TEST_cgarchi_classical_material_palettes, a_class_named_like_a_present_material_is_refused)
{
	MaterialPalette palette = TwoClassPalette ();
	palette["present"] = [] { return MakeColor (1, 1, 1); };
	ExpectRefusedUnchanged ({{0, 3, "fictif:pied"}, {3, 3, "present"}}, palette, {"'present'", "a deja un materiau"});
}

TEST (TEST_cgarchi_classical_material_palettes, a_factory_without_material_is_refused_and_its_exception_goes_through)
{
	const std::vector<ClassifiedRange> ranges = {{0, 3, "fictif:pied"}, {3, 3, "fictif:tige"}};
	MaterialPalette palette = TwoClassPalette ();
	palette["fictif:tige"] = nullptr;
	ExpectRefusedUnchanged (ranges, palette, {"'fictif:tige'", "aucun materiau"});
	palette["fictif:tige"] = [] { return std::unique_ptr<Material> (); };
	ExpectRefusedUnchanged (ranges, palette, {"'fictif:tige'", "aucun materiau"});

	palette["fictif:tige"] = [] () -> std::unique_ptr<Material> { throw std::runtime_error ("fabrique"); };
	const auto mesh = MakeStrip (6);
	EXPECT_THROW (ApplyClassMaterials (*mesh, ranges.data (), ranges.size (), palette), std::runtime_error);
	EXPECT_EQ (mesh->GetNMaterials (), 0u);
	EXPECT_EQ (FaceMaterials (*mesh), std::vector<unsigned> (6, kNoMaterial));
}

// Le detecteur est valide sur classical_temple_labels.h, qui inclut le temple :
// il y voit l'inclusion directe et, a travers elle, celle de la krepis.
TEST (TEST_cgarchi_classical_material_palettes, the_generic_module_includes_no_family_header)
{
	const std::set<std::string> temple = FamilyHeaders ("cgarchi/classical_temple_labels.h");
	EXPECT_EQ (temple.count ("cgarchi/classical_temple.h"), 1u);
	EXPECT_EQ (temple.count ("cgarchi/classical_krepis.h"), 1u);

	for (const char *file : {"cgarchi/classical_material_palettes.h", "cgarchi/classical_material_palettes.cpp"})
	{
		EXPECT_EQ (FamilyHeaders (file), std::set<std::string> ()) << file;
		EXPECT_EQ (IncludeClosure (file).count ("cgmesh/material.h"), 1u) << file << " : inclusions non suivies";
	}
}
