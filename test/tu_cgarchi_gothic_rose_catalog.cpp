#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <new>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "clipper2/clipper.h"

#include <cgarchi/architecture_gothic_region.h>
#include <cgarchi/gothic_rose.h>
#include <cgarchi/parameterized_gothic_rose.h>
#include <cgarchi/shape_grammar_rose.h>
#include "../src/cgmesh/contour_validation.h"
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/mesh_validation.h"
#include "../src/cgmesh/polygon_extrude.h"

using namespace cgarchi;                  // fichier de test de cgarchi seul
using Rose = cgarchi::ParameterizedGothicRose;

// ===========================================================================
//  Rose gothique au catalogue (ParameterizedGothicRose)
// ===========================================================================
//
// Criteres R2 du plan (src/cgarchi/docs/rose_grammar_plan.md, par. 5.1, RG4) :
// parametres traduits au max_digits10 ; bornes dans le domaine de la
// grammaire ; matrice par paires des 7 parametres, chaque combinaison donnant
// un maillage strict ou une erreur nommee ; covariance des regions en
// diametre ; temps de Regenerate a n = 12.

namespace
{
    std::size_t defects(const MeshValidationReport &r)
    {
        std::size_t n = 0;
        for (std::size_t c : r.counts)
            n += c;
        return n;
    }

    std::string defectNames(const MeshValidationReport &r)
    {
        std::string s;
        for (std::size_t k = 0; k < kMeshDefectCount; ++k)
            if (r.counts[k])
                s += std::string(" ") + MeshDefectName(static_cast<MeshDefect>(k)) + "=" + std::to_string(r.counts[k]);
        return s;
    }

    std::string describe(const Rose::Settings &s)
    {
        char b[256];
        std::snprintf(b, sizeof b, "D %g, n %d, phase %d, tete %d, oeil %g, membre %g, extrusion %g", s.diameter, s.count,
                      s.phase, s.head, s.eye, s.member, s.extrusion);
        return b;
    }

    enum class Outcome { StrictMesh, KeptNotStrict, NamedError, Wrong };

    // Maillage strict : une composante fermee, sans defaut (ValidateMesh), dans
    // le disque de diametre D et entre z = 0 et z = Extrusion ; maillage garde
    // malgre MeshNotStrict : memes bornes, code dans Warnings () ; ou erreur
    // nommee : maillage vide, LastError commencant par le code d'une erreur
    // comptee au rapport.
    Outcome judge(const Rose &rose, std::string &why)
    {
        const Rose::Settings &s = rose.GetSettings();
        const Mesh *mesh = const_cast<Rose &>(rose).GetMesh();
        if (!mesh)
        {
            why = "maillage nul";
            return Outcome::Wrong;
        }
        std::size_t errors = 0;
        for (std::size_t c : rose.Report().errorCounts)
            errors += c;
        if (mesh->GetNFaces() == 0)
        {
            for (std::size_t k = 0; k < kGothicBuildErrorCount; ++k)
                if (rose.Report().errorCounts[k] &&
                    rose.LastError().rfind(GothicBuildErrorName(static_cast<GothicBuildError>(k)), 0) == 0)
                    return Outcome::NamedError;
            why = "maillage vide sans erreur nommee par son code : « " + rose.LastError() + " », " +
                  std::to_string(errors) + " erreur(s) au rapport";
            return Outcome::Wrong;
        }
        if (!rose.LastError().empty())
        {
            why = "maillage non vide avec LastError : " + rose.LastError();
            return Outcome::Wrong;
        }
        MeshValidationOptions options;
        options.expectedComponents = 1u;
        const MeshValidationReport check = ValidateMesh(*mesh, options);
        const bool notStrict = rose.Report().Count(GothicBuildError::MeshNotStrict) > 0;
        if (defects(check) != 0 && !notStrict)
        {
            why = "maillage non strict sans MeshNotStrict :" + defectNames(check);
            return Outcome::Wrong;
        }
        if (notStrict && rose.Warnings().find("mesh_not_strict") == std::string::npos)
        {
            why = "MeshNotStrict absent de Warnings ()";
            return Outcome::Wrong;
        }
        const double radius = s.diameter / 2.0;
        const double reach = std::max({std::fabs(check.bbMin[0]), std::fabs(check.bbMax[0]), std::fabs(check.bbMin[1]),
                                       std::fabs(check.bbMax[1])});
        if (!(reach <= radius * (1.0 + 1e-6) && reach >= radius * 0.99))
        {
            why = "etendue " + std::to_string(reach) + " pour un rayon " + std::to_string(radius);
            return Outcome::Wrong;
        }
        if (!(std::fabs(check.bbMin[2]) <= 1e-6 * s.extrusion && std::fabs(check.bbMax[2] - s.extrusion) <= 1e-6 * s.extrusion))
        {
            why = "z hors de [0, Extrusion]";
            return Outcome::Wrong;
        }
        return notStrict ? Outcome::KeptNotStrict : Outcome::StrictMesh;
    }

    Rose::Settings defaults()
    {
        return Rose::Settings {};
    }

    // Tableau orthogonal L18 (2^1 x 3^7) : colonne 0 a deux niveaux, colonnes 1 a 7 a trois.
    const int kL18[18][8] = {
        {0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 1, 1, 1, 1, 1, 1}, {0, 0, 2, 2, 2, 2, 2, 2},
        {0, 1, 0, 0, 1, 1, 2, 2}, {0, 1, 1, 1, 2, 2, 0, 0}, {0, 1, 2, 2, 0, 0, 1, 1},
        {0, 2, 0, 1, 0, 2, 1, 2}, {0, 2, 1, 2, 1, 0, 2, 0}, {0, 2, 2, 0, 2, 1, 0, 1},
        {1, 0, 0, 2, 2, 1, 1, 0}, {1, 0, 1, 0, 0, 2, 2, 1}, {1, 0, 2, 1, 1, 0, 0, 2},
        {1, 1, 0, 1, 2, 0, 2, 1}, {1, 1, 1, 2, 0, 1, 0, 2}, {1, 1, 2, 0, 1, 2, 1, 0},
        {1, 2, 0, 2, 1, 2, 0, 1}, {1, 2, 1, 0, 2, 0, 1, 2}, {1, 2, 2, 1, 0, 1, 2, 0},
    };
}

// Reglages par defaut : un maillage strict, sans erreur ni avertissement.
TEST(TEST_cgarchi_gothic_rose_catalog, default_rose_is_a_strict_mesh)
{
    Rose rose;
    std::string why;
    EXPECT_EQ(judge(rose, why), Outcome::StrictMesh) << why;
    EXPECT_TRUE(rose.LastError().empty()) << rose.LastError();
    EXPECT_TRUE(rose.Warnings().empty()) << rose.Warnings();
    EXPECT_EQ(rose.GetName(), "Gothic Rose Window");
    EXPECT_EQ(rose.GetParameters().size(), 7u);
}

namespace
{
    // Derivation qui leve une exception hors GrammarError, choisie par `kind`, tant
    // que `fail` est vrai ; sinon la derivation de la classe de base.
    class ThrowingRose : public Rose
    {
    public:
        enum class Kind { Logic, Length, OutOfRange, BadAlloc };
        Kind kind = Kind::Logic;
        bool fail = true;

    protected:
        shape_grammar::RoseDerivation Derive(const shape_grammar::GrammarParameters &params) const override
        {
            if (!fail)
                return Rose::Derive(params);
            switch (kind)
            {
            case Kind::Logic: throw std::logic_error("puits incoherent");
            case Kind::Length: throw std::length_error("anneau trop long");
            case Kind::OutOfRange: throw std::out_of_range("indice de calque");
            case Kind::BadAlloc: throw std::bad_alloc();
            }
            return Rose::Derive(params);
        }
    };
}

// Une exception de la derivation, hors GrammarError, ne sort pas de Regenerate : maillage
// vide, LastError « construction_failed ... exception : ... », calques et avertissements de
// l'appel precedent effaces.
TEST(TEST_cgarchi_gothic_rose_catalog, an_exception_of_the_derivation_is_a_named_error)
{
    for (ThrowingRose::Kind kind : {ThrowingRose::Kind::Logic, ThrowingRose::Kind::Length,
                                    ThrowingRose::Kind::OutOfRange, ThrowingRose::Kind::BadAlloc})
    {
        SCOPED_TRACE(static_cast<int>(kind));
        ThrowingRose rose;   // le constructeur derive par la classe de base : maillage valide
        Rose::Settings s = defaults();
        s.head = 2;
        s.member = 0.08f;    // tete trilobee abandonnee : un avertissement a effacer
        rose.SetSettings(s);
        rose.fail = false;
        rose.Regenerate();
        ASSERT_TRUE(rose.LastError().empty()) << rose.LastError();
        ASSERT_FALSE(rose.Warnings().empty());
        ASSERT_FALSE(rose.Layers().stone.empty());

        rose.kind = kind;
        rose.fail = true;
        EXPECT_NO_THROW(rose.Regenerate());
        std::string why;
        EXPECT_EQ(judge(rose, why), Outcome::NamedError) << why;
        EXPECT_EQ(rose.LastError().rfind("construction_failed", 0), 0u) << rose.LastError();
        EXPECT_NE(rose.LastError().find("exception : "), std::string::npos) << rose.LastError();
        EXPECT_EQ(rose.Report().Count(GothicBuildError::ConstructionFailed), 1u);
        EXPECT_TRUE(rose.Warnings().empty()) << rose.Warnings();
        EXPECT_TRUE(rose.Layers().stone.empty());
        EXPECT_FALSE(rose.Layers().scale.has_value());
    }
}

namespace
{
    // Derivation sur une variante de rose-roue/v2 ou `membre` descend a 0, avec membre = 0 :
    // plein cintre, garde insuffisante, region invalide extrudee (MeshNotStrict). Aucun
    // reglage plat n'y mene (Member width >= 0,001).
    class MemberZeroRose : public Rose
    {
    protected:
        shape_grammar::RoseDerivation Derive(const shape_grammar::GrammarParameters &params) const override
        {
            const std::string text(shape_grammar::RoseWheelGrammarText());
            const std::string key = "param membre real ";
            const std::size_t at = text.find(key);
            if (at == std::string::npos)
                throw std::runtime_error("parametre membre absent");
            const std::size_t range = at + key.size();
            std::string relaxed = text.substr(0, range) + "0" + text.substr(text.find("..", range));
            const std::string minimum = " ; minimum 0,001 (RC-8)";
            const std::size_t note = relaxed.find(minimum);
            if (note != std::string::npos)
                relaxed.erase(note, minimum.size());
            shape_grammar::GrammarParameters p = params;
            p["membre"] = "0";
            return shape_grammar::DeriveRose(shape_grammar::LoadRoseGrammar(relaxed, "test:membre-0"), p);
        }
    };
}

// MeshNotStrict : le maillage est garde, LastError reste vide, le code est dans Warnings () ;
// judge le classe a part des maillages stricts et des erreurs nommees.
TEST(TEST_cgarchi_gothic_rose_catalog, a_non_strict_mesh_is_kept_and_reported)
{
    MemberZeroRose rose;
    rose.Regenerate();
    std::string why;
    EXPECT_EQ(judge(rose, why), Outcome::KeptNotStrict) << why << " ; LastError : " << rose.LastError();
    EXPECT_EQ(rose.Report().Count(GothicBuildError::MeshNotStrict), 1u);
    EXPECT_TRUE(rose.LastError().empty()) << rose.LastError();
    EXPECT_EQ(rose.Warnings().rfind("mesh_not_strict", 0), 0u) << rose.Warnings();
    EXPECT_GT(rose.GetMesh()->GetNFaces(), 0u);
}

// Une meme instance enchaine une erreur nommee puis un succes : rien de l'erreur ne reste.
TEST(TEST_cgarchi_gothic_rose_catalog, an_error_then_a_success_leaves_no_trace)
{
    Rose rose;
    Rose::Settings s = defaults();
    s.eye = Rose::kEyeMax;
    s.member = Rose::kMemberMax;
    rose.SetSettings(s);
    rose.Regenerate();
    std::string why;
    ASSERT_EQ(judge(rose, why), Outcome::NamedError) << why;

    rose.SetSettings(defaults());
    rose.Regenerate();
    EXPECT_EQ(judge(rose, why), Outcome::StrictMesh) << why;
    EXPECT_TRUE(rose.LastError().empty()) << rose.LastError();
    EXPECT_TRUE(rose.Warnings().empty()) << rose.Warnings();
    EXPECT_FALSE(rose.Report().HasErrors());
}

// K-4 : chaque reel est ecrit au max_digits10 du double qui porte le float, et se relit a
// l'identique ; `sortie` vaut `maillage`.
TEST(TEST_cgarchi_gothic_rose_catalog, parameters_are_written_at_max_digits10)
{
    Rose::Settings s = defaults();
    s.diameter = 9.6f;
    s.eye = 0.1f;
    s.member = 0.019f;
    s.extrusion = 0.3f;
    s.count = 16;
    s.phase = 1;
    s.head = 2;
    const shape_grammar::GrammarParameters p = GothicRoseGrammarParameters(s);
    EXPECT_EQ(p.size(), 8u);
    for (const auto &[key, value] : {std::make_pair("diametre", s.diameter), std::make_pair("oeil", s.eye),
                                     std::make_pair("membre", s.member), std::make_pair("epaisseur", s.extrusion)})
        EXPECT_EQ(std::strtod(p.at(key).c_str(), nullptr), static_cast<double>(value)) << key << " = " << p.at(key);
    EXPECT_EQ(p.at("diametre"), "9.6000003814697266");
    EXPECT_EQ(p.at("n"), "16");
    EXPECT_EQ(p.at("phase"), "rayon_sur_axe");
    EXPECT_EQ(p.at("tete"), "trilobee");
    EXPECT_EQ(p.at("sortie"), "maillage");
}

// Chaque borne d'un reglage, les autres aux defauts, passe le domaine de la grammaire : aucune
// erreur InvalidParameter.
TEST(TEST_cgarchi_gothic_rose_catalog, every_bound_is_inside_the_grammar_domain)
{
    struct Bound { const char *name; float Rose::Settings::*field; float lo, hi; };
    for (const Bound b : {Bound{"Diameter", &Rose::Settings::diameter, Rose::kDiameterMin, Rose::kDiameterMax},
                          Bound{"Eye ratio", &Rose::Settings::eye, Rose::kEyeMin, Rose::kEyeMax},
                          Bound{"Member width", &Rose::Settings::member, Rose::kMemberMin, Rose::kMemberMax},
                          Bound{"Extrusion", &Rose::Settings::extrusion, Rose::kExtrusionMin, Rose::kExtrusionMax}})
        for (float v : {b.lo, b.hi})
        {
            Rose rose;
            Rose::Settings s = defaults();
            s.*b.field = v;
            rose.SetSettings(s);
            rose.Regenerate();
            EXPECT_EQ(rose.Report().Count(GothicBuildError::InvalidParameter), 0u) << b.name << " = " << v << " : " << rose.LastError();
        }
    for (int n : {Rose::kCountMin, Rose::kCountMax})
    {
        Rose rose;
        Rose::Settings s = defaults();
        s.count = n;
        rose.SetSettings(s);
        rose.Regenerate();
        EXPECT_EQ(rose.Report().Count(GothicBuildError::InvalidParameter), 0u) << "Count = " << n << " : " << rose.LastError();
    }
}

// R2 (b) : matrice par paires (L18) sur les 7 reglages, aux bornes et aux defauts. Chaque
// combinaison donne un maillage strict ou une erreur nommee, jamais un maillage faux.
TEST(TEST_cgarchi_gothic_rose_catalog, pairwise_matrix_gives_a_strict_mesh_or_a_named_error)
{
    // Couverture par paires du tableau : chaque couple de niveaux de chaque couple de colonnes.
    for (int a = 0; a < 8; ++a)
        for (int b = a + 1; b < 8; ++b)
        {
            std::set<std::pair<int, int>> seen;
            for (const auto &row : kL18)
                seen.insert({row[a], row[b]});
            EXPECT_EQ(seen.size(), static_cast<std::size_t>((a == 0 ? 2 : 3) * 3)) << a << ", " << b;
        }

    const float diameters[] = {Rose::kDiameterMin, 9.6f, Rose::kDiameterMax};
    const int counts[] = {Rose::kCountMin, 12, Rose::kCountMax};
    const float eyes[] = {Rose::kEyeMin, 0.1f, Rose::kEyeMax};
    const float members[] = {Rose::kMemberMin, 0.019f, Rose::kMemberMax};
    const float extrusions[] = {Rose::kExtrusionMin, 0.3f, Rose::kExtrusionMax};
    int strict = 0, kept = 0, named = 0;
    for (const auto &row : kL18)
    {
        Rose::Settings s;
        s.phase = row[0];
        s.diameter = diameters[row[1]];
        s.count = counts[row[2]];
        s.head = row[3];
        s.eye = eyes[row[4]];
        s.member = members[row[5]];
        s.extrusion = extrusions[row[6]];
        Rose rose;
        rose.SetSettings(s);
        rose.Regenerate();
        std::string why;
        const Outcome o = judge(rose, why);
        EXPECT_NE(o, Outcome::Wrong) << describe(s) << " : " << why;
        strict += o == Outcome::StrictMesh;
        kept += o == Outcome::KeptNotStrict;
        named += o == Outcome::NamedError;
        std::printf("[ mesure  ] %s -> %s\n", describe(s).c_str(),
                    o == Outcome::StrictMesh      ? "maillage strict"
                    : o == Outcome::KeptNotStrict ? rose.Warnings().c_str()
                    : o == Outcome::NamedError    ? rose.LastError().c_str()
                                                  : why.c_str());
    }
    std::printf("[ mesure  ] (b) 18 combinaisons : %d maillages stricts, %d gardes malgre MeshNotStrict, %d erreurs nommees\n",
                strict, kept, named);
    EXPECT_GT(strict, 0);
    EXPECT_GT(named, 0);
}

// R2 (c) : covariance. Les regions accrochees se forment dans le repere canonique (RC-3) : a
// Diameter 200 et 9,6, pierre x echelle coincide a 1e-9 pres en relatif, sommet par sommet.
// Les maillages, ramenes a la meme echelle en XY (z ne depend que d'Extrusion), ont les memes
// faces, et leurs sommets coincident a l'epsilon du float pres, relatif au rayon : le maillage
// est en float (RC-3), un seuil de 1e-9 n'y est pas atteignable.
TEST(TEST_cgarchi_gothic_rose_catalog, stone_regions_are_covariant_in_the_diameter)
{
    for (int head : {0, 1, 2})
    {
        Rose big, small;
        Rose::Settings s = defaults();
        s.head = head;
        s.diameter = 200.f;
        big.SetSettings(s);
        big.Regenerate();
        s.diameter = 9.6f;
        small.SetSettings(s);
        small.Regenerate();
        ASSERT_TRUE(big.LastError().empty()) << big.LastError();
        ASSERT_TRUE(small.LastError().empty()) << small.LastError();
        const std::vector<GothicRing> &a = big.Layers().stone, &b = small.Layers().stone;
        ASSERT_EQ(a.size(), b.size()) << head;
        const double sa = *big.Layers().scale, sb = *small.Layers().scale;
        double worst = 0.0;
        for (std::size_t r = 0; r < a.size(); ++r)
        {
            ASSERT_EQ(a[r].size(), b[r].size()) << head << ", anneau " << r;
            for (std::size_t i = 0; i < a[r].size(); ++i)
            {
                const double ax = a[r][i].x * sa * (static_cast<double>(9.6f) / 200.0), ay = a[r][i].y * sa * (static_cast<double>(9.6f) / 200.0);
                const double bx = b[r][i].x * sb, by = b[r][i].y * sb;
                worst = std::fmax(worst, std::hypot(ax - bx, ay - by) / (static_cast<double>(9.6f) / 2.0));
            }
        }
        EXPECT_LE(worst, 1e-9) << head;
        std::printf("[ mesure  ] (c) tete %d : plus grand ecart relatif des regions a Diameter 200 et 9,6 : %.3e\n", head, worst);

        const Mesh &ma = *big.GetMesh(), &mb = *small.GetMesh();
        ASSERT_EQ(ma.GetNVertices(), mb.GetNVertices()) << head;
        ASSERT_EQ(ma.GetNFaces(), mb.GetNFaces()) << head;
        for (unsigned f = 0; f < ma.GetNFaces(); ++f)
        {
            ASSERT_EQ(ma.FaceAt(f)->GetNVertices(), mb.FaceAt(f)->GetNVertices()) << head << ", face " << f;
            for (unsigned k = 0; k < ma.FaceAt(f)->GetNVertices(); ++k)
                ASSERT_EQ(ma.FaceAt(f)->GetVertex(k), mb.FaceAt(f)->GetVertex(k)) << head << ", face " << f;
        }
        const double ratio = static_cast<double>(9.6f) / 200.0;
        double meshWorst = 0.0, zWorst = 0.0;
        for (unsigned v = 0; v < ma.GetNVertices(); ++v)
        {
            const float *pa = &ma.GetVertices()[3 * v], *pb = &mb.GetVertices()[3 * v];
            meshWorst = std::fmax(meshWorst, std::hypot(pa[0] * ratio - pb[0], pa[1] * ratio - pb[1]) / (static_cast<double>(9.6f) / 2.0));
            zWorst = std::fmax(zWorst, std::fabs(static_cast<double>(pa[2]) - pb[2]));
        }
        EXPECT_LE(meshWorst, static_cast<double>(std::numeric_limits<float>::epsilon())) << head;
        EXPECT_EQ(zWorst, 0.0) << head;
        std::printf("[ mesure  ] (c) tete %d : plus grand ecart relatif des maillages : %.3e\n", head, meshWorst);
    }
}

// R2 (d) : temps de Regenerate a n = 12 (defauts), contre 50 ms, et part de la grammaire :
// DeriveRose (sortie maillage) moins la meme construction appelee sans grammaire. Lance a la
// demande.
TEST(TEST_cgarchi_gothic_rose_catalog, DISABLED_time_regenerate_at_n12)
{
    using clock = std::chrono::steady_clock;
    const int runs = 100;
    Rose rose;
    for (int i = 0; i < 5; ++i)
        rose.Regenerate();
    const auto t0 = clock::now();
    for (int i = 0; i < runs; ++i)
        rose.Regenerate();
    const auto t1 = clock::now();
    const shape_grammar::GrammarParameters p = GothicRoseGrammarParameters(rose.GetSettings());
    std::size_t sink = 0;
    for (int i = 0; i < runs; ++i)
        sink += shape_grammar::DeriveRose(p).mesh->GetNFaces();
    const auto t2 = clock::now();
    const double scale = static_cast<double>(9.6f) / rose::kCanonicalDiameter;
    for (int i = 0; i < runs; ++i)
    {
        GothicStoneInput input;
        input.frame = rose::circleRing(100.0, 12, 90.0).points;
        input.voids.push_back(rose::circleRing(200.0 * static_cast<double>(0.1f), 12, 90.0).points);
        const double member = 200.0 * static_cast<double>(0.019f);
        const rose::RoseRing sector =
            rose::compartment(rose::Head::Round, 12, 200.0 * static_cast<double>(0.1f) + member, 100.0 - member, member);
        for (int k = 0; k < 12; ++k)
            input.voids.push_back(rose::posed(sector, 90.0 + 360.0 * k / 12).points);
        std::vector<GothicRing> stone = buildGothicStoneRegion(input);
        sink += ValidateContours(gothicRegionToContours(stone)).IsValid();
        Clipper2Lib::PathsD solid;
        for (const GothicRing &r : stone)
        {
            Clipper2Lib::PathD path;
            for (const Vector2d &v : r)
                path.emplace_back(v.x, v.y);
            solid.push_back(path);
        }
        Clipper2Lib::PathD frame;
        for (const Vector2d &v : input.frame)
            frame.emplace_back(v.x, v.y);
        sink += Clipper2Lib::Difference(Clipper2Lib::PathsD{frame}, solid, Clipper2Lib::FillRule::NonZero, kGothicClipperPrecision).size();
        for (GothicRing &r : stone)
            for (Vector2d &v : r)
                v = Vector2d(v.x * scale, v.y * scale);
        Polygon2 polygon = gothicRegionToPolygon2(stone);
        Mesh mesh;
        extrudeToMesh(polygon, mesh, 0.0, static_cast<double>(0.3f));
        sink += mesh.GetNFaces();
    }
    const auto t3 = clock::now();
    const auto ms = [runs](clock::duration d) { return std::chrono::duration<double, std::milli>(d).count() / runs; };
    const double regenerate = ms(t1 - t0), derive = ms(t2 - t1), direct = ms(t3 - t2);
    std::printf("[ mesure  ] (d) n = 12 : Regenerate %.3f ms ; DeriveRose %.3f ms ; sans grammaire %.3f ms ; "
                "part de la grammaire %.3f ms ; hors derivation %.3f ms (%zu)\n",
                regenerate, derive, direct, derive - direct, regenerate - derive, sink);
    EXPECT_LT(regenerate, 50.0);
}
