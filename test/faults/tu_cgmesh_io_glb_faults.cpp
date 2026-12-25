#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "../../src/cgmesh/export_report.h"
#include "../../src/cgmesh/mesh.h"
#include "../../src/cgmesh/mesh_io.h"
#include "thread_allocations.h"

// ===========================================================================
//  Export GLB face aux echecs d'allocation
// ===========================================================================
//
// Chaque GRANDE allocation de l'export -- tableaux de sommets, tampon binaire, fichier
// en memoire -- echoue a tour de role, jusqu'au succes : l'echec est rendu avec son
// motif, sans exception ; le fichier precedent est intact et rien d'autre n'est cree.
// Les petites ne sont pas injectees : le destructeur de nlohmann::json, noexcept,
// alloue.

TEST(TEST_cgmesh_io_glb_faults, an_allocation_failure_is_an_ordinary_error)
{
    if (DebugStandardLibrary())
        GTEST_SKIP() << "debug standard library: noexcept operations allocate";

    namespace fs = std::filesystem;
    const std::string dir = "./tu_glb_faults_dir";
    const std::string path = dir + "/x.glb";
    fs::remove_all(dir);
    fs::create_directory(dir);

    constexpr unsigned kFaces = 20000;
    constexpr std::size_t kLarge = 64 * 1024;
    Mesh mesh(kFaces + 2, kFaces);
    for (unsigned v = 0; v < kFaces + 2; ++v)
        mesh.SetVertex(v, static_cast<float>(v), static_cast<float>(v % 2), 0.f);
    for (unsigned f = 0; f < kFaces; ++f)
        mesh.FaceAt(f)->SetTriangle(f, f + 1, f + 2);
    const std::vector<MeshIO::GlbObject> objects = {{&mesh, "mesh"}};

    constexpr long kMaxAllocations = 1000;   // garde de boucle
    long failures = 0;
    bool succeeded = false;
    for (long k = 1; !succeeded && k <= kMaxAllocations; ++k)
    {
        SCOPED_TRACE("allocation " + std::to_string(k));
        std::ofstream(path, std::ios::binary) << "avant";
        ExportReport report;
        int result = 0;
        ArmThreadAllocationFailure(k, kLarge);
        try
        {
            result = MeshIO::export_glb(objects, path.c_str(), 1.0, &report);
        }
        catch (...)
        {
            DisarmThreadAllocationFailure();
            FAIL() << "une exception sort de l'export";
        }
        if (!DisarmThreadAllocationFailure())
        {
            succeeded = true;
            EXPECT_EQ(result, 0) << report.error;
            continue;
        }
        ++failures;
        std::ifstream in(path, std::ios::binary);
        const std::string kept((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        ASSERT_EQ(result, -1);
        ASSERT_FALSE(report.error.empty());
        ASSERT_EQ(kept, "avant");
        ASSERT_EQ(std::distance(fs::directory_iterator(dir), fs::directory_iterator()), 1);
    }
    EXPECT_TRUE(succeeded);
    EXPECT_GT(failures, 0) << "aucune grande allocation ne passe par operator new";
    RecordProperty("allocation_failures", std::to_string(failures));
    fs::remove_all(dir);
}
