#include <gtest/gtest.h>

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>

#include <cgarchi/romanesque_print.h>
#include <cgarchi/shape_grammar_roman.h>

#include "../../src/cgmesh/mesh.h"
#include "../../src/cgmesh/mesh_io.h"
#include "thread_allocations.h"

// ===========================================================================
//  Export pour l'impression 3D face aux echecs d'allocation
// ===========================================================================
//
// Chaque GRANDE allocation echoue a tour de role, jusqu'au succes. Les petites ne sont pas
// injectees : le destructeur de nlohmann::json, noexcept, alloue.

namespace
{

constexpr std::size_t kLarge = 64 * 1024;
constexpr long kMaxAllocations = 1000;   // garde de boucle

std::unique_ptr<Mesh> Strip()
{
    constexpr unsigned kFaces = 20000;
    auto mesh = std::make_unique<Mesh>(kFaces + 2, kFaces);
    for (unsigned v = 0; v < kFaces + 2; ++v)
        mesh->SetVertex(v, static_cast<float>(v), static_cast<float>(v % 2), 0.f);
    for (unsigned f = 0; f < kFaces; ++f)
        mesh->FaceAt(f)->SetTriangle(f, f + 1, f + 2);
    return mesh;
}

struct StripShape : cgarchi::RomanesquePrintable
{
    cgarchi::RomanesqueDerivation DeriveForPrint(const cgarchi::PrintOptions &) const override
    {
        cgarchi::RomanesqueDerivation d;
        d.mesh = Strip();
        return d;
    }
};

// Mur de 20 m x 6 m et ses pierres.
struct WallShape : cgarchi::RomanesquePrintable
{
    const std::shared_ptr<const cgarchi::shape_grammar::GrammarTree> tree = cgarchi::shape_grammar::LoadRomanGrammar(
        "grammar essai/v2\nuses roman\naxiom A\nA --> roman.mur(\"sud\", \"moellon\") {\n"
        "contour = polygone u [-10, 10, 10, -10] h [0, 0, 6, 6] m\ncontourInterieur = polygone u [-10, 10, 10, -10] h [0, 0, 6, 6] m\n"
        "position = 0 m\nepaisseur = 0.5 m\nsegments = 32 1\n}\n", "essai");
    cgarchi::RomanesqueDerivation DeriveForPrint(const cgarchi::PrintOptions &options) const override
    {
        return cgarchi::DeriveRomanesque(tree, {}, &options);
    }
};

void EveryFailureNamesTheRemedy(cgarchi::PrintFormat format, const std::string &remedy, const cgarchi::RomanesquePrintable &shape = StripShape(),
                                const cgarchi::PrintOptions &options = {})
{
    if (DebugStandardLibrary())
        GTEST_SKIP() << "debug standard library: noexcept operations allocate";
    long failures = 0;
    bool succeeded = false;
    for (long k = 1; !succeeded && k <= kMaxAllocations; ++k)
    {
        SCOPED_TRACE("allocation " + std::to_string(k));
        std::string motif;
        bool tooLarge = false, written = false;
        ArmThreadAllocationFailure(k, kLarge);
        try
        {
            written = !cgarchi::BuildPrintFile(shape, format, options, "x").bytes.empty();
        }
        catch (const cgarchi::PrintTooLarge &e)
        {
            tooLarge = true;
            motif = e.what();
        }
        catch (const std::exception &e)
        {
            motif = e.what();
        }
        if (!DisarmThreadAllocationFailure())
        {
            succeeded = true;
            EXPECT_TRUE(written) << motif;
            continue;
        }
        ++failures;
        ASSERT_TRUE(tooLarge) << motif;
        ASSERT_NE(motif.find(remedy), std::string::npos) << motif;
        ASSERT_EQ(motif.find("retirer le relief des pierres") != std::string::npos, options.stones) << motif;
    }
    EXPECT_TRUE(succeeded);
    EXPECT_GT(failures, 0) << "aucune grande allocation ne passe par operator new";
    ::testing::Test::RecordProperty("allocation_failures", std::to_string(failures));
}

} // namespace

TEST(TEST_cgarchi_romanesque_print_faults, a_glb_too_large_says_how_to_lighten_it)
{
    EveryFailureNamesTheRemedy(cgarchi::PrintFormat::Glb, "exporter en STL");
}

TEST(TEST_cgarchi_romanesque_print_faults, an_stl_too_large_says_how_to_lighten_it)
{
    EveryFailureNamesTheRemedy(cgarchi::PrintFormat::Stl, "reduire les segments");
}

TEST(TEST_cgarchi_romanesque_print_faults, stones_too_many_say_how_to_lighten_them)
{
    const WallShape wall;
    cgarchi::PrintOptions options;
    options.relief = false;
    options.stones = true;
    ASSERT_GT(cgarchi::BuildPrintFile(wall, cgarchi::PrintFormat::Stl, options, "x").stones->stones, 1000u);
    EveryFailureNamesTheRemedy(cgarchi::PrintFormat::Stl, "reduire les segments", wall, options);
    EveryFailureNamesTheRemedy(cgarchi::PrintFormat::Glb, "exporter en STL", wall, options);
}

TEST(TEST_cgarchi_romanesque_print_faults, a_3mf_too_large_says_how_to_lighten_it)
{
    cgarchi::PrintOptions options;
    options.relief = false;
    options.stones = true;
    EveryFailureNamesTheRemedy(cgarchi::PrintFormat::ThreeMf, "3MF trop lourd", WallShape(), options);
}

// Le fichier precedent est intact, et rien d'autre n'est cree.
TEST(TEST_cgmesh_stl_binary_faults, an_allocation_failure_is_an_ordinary_error)
{
    if (DebugStandardLibrary())
        GTEST_SKIP() << "debug standard library: noexcept operations allocate";
    namespace fs = std::filesystem;
    const std::string dir = "./tu_stl_faults_dir", path = dir + "/x.stl";
    fs::remove_all(dir);
    fs::create_directory(dir);
    std::ofstream(path, std::ios::binary) << "avant";
    const std::unique_ptr<Mesh> mesh = Strip();
    int result = 0;
    ArmThreadAllocationFailure(1, kLarge);
    EXPECT_NO_THROW(result = MeshIO::export_stl_binary(*mesh, path.c_str()));
    EXPECT_TRUE(DisarmThreadAllocationFailure());
    EXPECT_EQ(result, -1);
    {
        std::ifstream in(path, std::ios::binary);
        EXPECT_EQ(std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>()), "avant");
    }
    EXPECT_EQ(std::distance(fs::directory_iterator(dir), fs::directory_iterator()), 1);
    EXPECT_EQ(MeshIO::export_stl_binary(*mesh, path.c_str()), 0);
    fs::remove_all(dir);
}
