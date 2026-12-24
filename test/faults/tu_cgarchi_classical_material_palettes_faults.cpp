#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <new>
#include <string>
#include <vector>

#include <cgarchi/classical_material_palettes.h>
#include "../../src/cgmesh/material.h"
#include "../../src/cgmesh/mesh.h"
#include "thread_allocations.h"

// ===========================================================================
//  ApplyClassMaterials face aux echecs d'allocation
// ===========================================================================
//
// L'operator new du programme (tu_cgarchi_gothic_print_faults.cpp) fait echouer
// la k-ieme allocation du thread appelant. Sous une bibliotheque standard de
// debogage, des operations noexcept allouent : le test est alors saute.

using cgarchi::classical::ApplyClassMaterials;
using cgarchi::classical::ClassifiedRange;
using cgarchi::classical::MaterialPalette;

namespace
{
    constexpr unsigned kFaces = 8;

    std::unique_ptr<Material> makeColor (unsigned char shade)
    {
        return std::make_unique<MaterialColor>(shade, shade, shade);
    }

    // Bande de kFaces triangles ; la face 1 porte un materiau deja present, d'id 0.
    std::unique_ptr<Mesh> makeMesh ()
    {
        auto mesh = std::make_unique<Mesh>(kFaces + 2, kFaces);
        for (unsigned v = 0; v < kFaces + 2; ++v)
            mesh->SetVertex(v, static_cast<float>(v), static_cast<float>(v % 2), 0.f);
        for (unsigned f = 0; f < kFaces; ++f)
            mesh->FaceAt(f)->SetTriangle(f, f + 1, f + 2);
        std::unique_ptr<Material> present = makeColor(9);
        present->SetName("present");
        mesh->SetFaceMaterialId(1, mesh->Material_Add(present.release()));
        return mesh;
    }

    std::vector<unsigned> faceMaterials (const Mesh &mesh)
    {
        std::vector<unsigned> ids;
        for (unsigned f = 0; f < mesh.GetNFaces(); ++f)
            ids.push_back(static_cast<unsigned>(mesh.GetFaceMaterialId(f)));
        return ids;
    }
}

// Chaque allocation d'une affectation a trois classes echoue a tour de role,
// jusqu'au succes : std::bad_alloc sort, les ids des faces, les materiaux et la
// revision sont inchanges, et aucun bloc pris pendant l'appel ne reste vivant
// (un materiau cede au maillage avant d'y etre range fuirait).
TEST(TEST_cgarchi_classical_material_palettes_faults, an_allocation_failure_leaves_the_mesh_unchanged)
{
    if (DebugStandardLibrary())
        GTEST_SKIP() << "debug standard library: noexcept operations allocate";

    // Cles plus longues que le tampon interne de std::string : leurs copies allouent.
    const std::string foot = "fictif:un-pied-de-colonne-au-nom-long", stem = "fictif:une-tige-de-colonne-au-nom-long",
                      head = "fictif:une-tete-de-colonne-au-nom-long";
    const MaterialPalette palette = {{foot, [] { return makeColor(1); }},
                                     {stem, [] { return makeColor(2); }},
                                     {head, [] { return makeColor(3); }}};
    const std::vector<ClassifiedRange> ranges = {{0, 2, foot}, {2, 3, stem}, {5, 1, foot}, {6, 2, head}};

    constexpr long kMaxAllocations = 1000;   // garde de boucle
    long failures = 0;
    bool succeeded = false;
    for (long k = 1; !succeeded && k <= kMaxAllocations; ++k)
    {
        SCOPED_TRACE("allocation " + std::to_string(k));
        const std::unique_ptr<Mesh> mesh = makeMesh();
        const std::vector<unsigned> before = faceMaterials(*mesh);
        const std::uint64_t revision = mesh->GetRevision();

        bool threw = false;
        const ThreadAllocationPeak memory = MeasureThreadAllocationPeak([&] {
            // Arme ici : la construction du std::function peut elle-meme allouer.
            ArmThreadAllocationFailure(k);
            try
            {
                ApplyClassMaterials(*mesh, ranges.data(), ranges.size(), palette);
            }
            catch (const std::bad_alloc &)
            {
                threw = true;
            }
        });
        const bool fired = DisarmThreadAllocationFailure();
        ASSERT_EQ(threw, fired);
        if (!fired)
        {
            succeeded = true;
            EXPECT_EQ(faceMaterials(*mesh), (std::vector<unsigned>{1, 1, 2, 2, 2, 1, 3, 3}));
            EXPECT_EQ(mesh->GetNMaterials(), 4u);
            continue;
        }
        ++failures;
        EXPECT_EQ(faceMaterials(*mesh), before);
        EXPECT_EQ(mesh->GetNMaterials(), 1u);
        EXPECT_EQ(mesh->GetRevision(), revision);
        EXPECT_EQ(memory.liveBlocks, 0u) << memory.liveBytes << " octets perdus";
    }
    EXPECT_TRUE(succeeded);
    EXPECT_GT(failures, 0) << "aucune allocation ne passe par operator new";
    RecordProperty("allocation_failures", std::to_string(failures));
}
