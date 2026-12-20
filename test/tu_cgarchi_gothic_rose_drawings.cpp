#include <gtest/gtest.h>

#include <array>
#include <charconv>
#include <chrono>
#include <clocale>
#include <cmath>
#include <limits>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

#include "clipper2/clipper.h"

#include <cgarchi/architecture_gothic_region.h>
#include <cgarchi/gothic_rose.h>
#include <cgarchi/gothic_rose_drawings.h>
#include <cgarchi/gothic_rose_roughness.h>
#include <cgarchi/shape_grammar_rose.h>

using namespace cgarchi;                  // fichier de test de cgarchi seul
using namespace cgarchi::shape_grammar;
namespace rg = cgarchi::roughness;

// ===========================================================================
//  Rose : rugosite et SVG des trois dessins (R3)
// ===========================================================================
//
// Criteres R3 de l'etude (gothic_rose_windows_feasibility.md, par. 5.3) :
//   (a) vecteur de SH (Troyes) -> Ps = 1,3324, Pr = 1,5442 a 1e-4 ;
//   (b) detecteur valide : carre plein -> Ps dans [1,9 ; 2,05], segment d'un
//       pixel -> Ps dans [0,95 ; 1,1] ;
//   (c) SVG : trois calques non vides ; aire pierre + aire verre = aire du cadre
//       tessele et accroche (contrat, par. 9), a 1e-6 relatif, mesure sur les
//       sommets relus dans le SVG ;
//   (d) rose par defaut : Ps des parties pleines et vitrees mesure et publie.

namespace
{
    const int kCounts[] = {6, 8, 12, 16, 24};
    const char *const kPhases[] = {"vide_sur_axe", "rayon_sur_axe"};
    const char *const kHeads[] = {"plein_cintre", "brisee", "trilobee"};

    GrammarParameters params(int n, const char *phase, const char *head)
    {
        return {{"n", std::to_string(n)}, {"phase", phase}, {"tete", head}};
    }

    std::string label(int n, const char *phase, const char *head)
    {
        return "n = " + std::to_string(n) + ", " + phase + ", " + head;
    }

    std::size_t errorCount(const GothicBuildReport &r)
    {
        std::size_t n = 0;
        for (std::size_t c : r.errorCounts)
            n += c;
        return n;
    }

    // Calque `id` d'un SVG de RoseLayersToSvg : anneaux relus du <path> du groupe, Y retabli,
    // nombres relus par std::from_chars (independant de la locale).
    // Leve std::runtime_error si le groupe ou son chemin manquent, ou si le chemin n'est pas
    // une suite de sous-chemins "M x y (L x y)* Z".
    std::vector<GothicRing> layerOf(const std::string &svg, const std::string &id)
    {
        const std::size_t group = svg.find("<g id=\"" + id + "\"");
        if (group == std::string::npos)
            throw std::runtime_error("calque absent : " + id);
        const std::size_t open = svg.find(" d=\"", group);
        const std::size_t close = svg.find('"', open + 4);
        if (open == std::string::npos || close == std::string::npos || svg.find("</g>", group) < open)
            throw std::runtime_error("chemin absent : " + id);
        const std::string d = svg.substr(open + 4, close - open - 4);
        std::vector<GothicRing> rings;
        const char *p = d.c_str();
        while (*p)
        {
            while (*p == ' ')
                ++p;
            if (!*p)
                break;
            const char command = *p++;
            if (command == 'Z')
                continue;
            if (command != 'M' && command != 'L')
                throw std::runtime_error(std::string("commande inattendue : ") + command);
            const char *const last = d.c_str() + d.size();
            double x = 0.0, y = 0.0;
            const std::from_chars_result rx = std::from_chars(p, last, x);
            if (rx.ec != std::errc() || rx.ptr == last || *rx.ptr != ' ')
                throw std::runtime_error("abscisse illisible");
            const std::from_chars_result ry = std::from_chars(rx.ptr + 1, last, y);
            if (ry.ec != std::errc())
                throw std::runtime_error("ordonnee illisible");
            p = ry.ptr;
            if (command == 'M')
                rings.emplace_back();
            if (rings.empty())
                throw std::runtime_error("L sans M");
            rings.back().push_back(Vector2d(x, -y));
        }
        return rings;
    }

    std::size_t occurrences(const std::string &text, const std::string &what)
    {
        std::size_t n = 0;
        for (std::size_t at = text.find(what); at != std::string::npos; at = text.find(what, at + 1))
            ++n;
        return n;
    }

    double area(const std::vector<GothicRing> &rings)
    {
        Clipper2Lib::PathsD paths;
        for (const GothicRing &r : rings)
        {
            Clipper2Lib::PathD path;
            for (const Vector2d &v : r)
                path.emplace_back(v.x, v.y);
            paths.push_back(path);
        }
        return Clipper2Lib::Area(paths);
    }

    // Rectangle [x0, x1] x [y0, y1] de l'image (pixels, Y vers le bas) en anneau du plan de la
    // fenetre [0, 1024] x [0, 1024].
    GothicRing pixelRect(double x0, double y0, double x1, double y1)
    {
        return {Vector2d(x0, 1024.0 - y0), Vector2d(x1, 1024.0 - y0), Vector2d(x1, 1024.0 - y1), Vector2d(x0, 1024.0 - y1)};
    }

    const rg::Window kPixelWindow {0.0, 0.0, 1024.0, 1024.0};
}

// R3 (a) : vecteur de SH, Troyes (fig. 4).
TEST(TEST_cgarchi_gothic_rose_drawings, sh_vector_gives_the_published_roughness)
{
    const rg::Roughness r = rg::FromCounts({984.0, 3182.0, 9259.0, 24426.0});
    EXPECT_NEAR(r.ps, 1.3324, 1e-4);
    EXPECT_NEAR(r.pr, 1.5442, 1e-4);
    std::printf("[ mesure  ] (a) Troyes : Ps = %.6f, Pr = %.6f\n", r.ps, r.pr);
    EXPECT_THROW(rg::FromCounts({0.0, 1.0, 2.0, 3.0}), std::invalid_argument);
}

// R3 (b) : detecteur valide sur un carre plein, et sur des segments d'un pixel (horizontal,
// vertical, diagonal), dessines au trait.
TEST(TEST_cgarchi_gothic_rose_drawings, detector_gives_two_for_a_square_and_one_for_a_segment)
{
    for (const double side : {1024.0, 700.0, 333.3})
    {
        const double x0 = 37.25, y0 = 101.5;
        const rg::Roughness r = rg::Measure(rg::FilledBitmap({pixelRect(x0, y0, x0 + side, y0 + side)}, kPixelWindow));
        EXPECT_GE(r.ps, 1.9) << side;
        EXPECT_LE(r.ps, 2.05) << side;
        std::printf("[ mesure  ] (b) carre de %g px : Ps = %.4f, Pr = %.4f\n", side, r.ps, r.pr);
    }
    struct Segment { const char *name; double x0, y0, x1, y1; };
    for (const Segment s : {Segment{"horizontal", 0.5, 300.5, 1023.5, 300.5}, Segment{"vertical", 600.5, 0.5, 600.5, 1023.5},
                            Segment{"diagonal", 3.2, 5.7, 1019.9, 1013.1}, Segment{"oblique", 10.0, 700.0, 1000.0, 260.0}})
    {
        const GothicRing ring = {Vector2d(s.x0, 1024.0 - s.y0), Vector2d(s.x1, 1024.0 - s.y1)};
        const rg::Bitmap image = rg::LineBitmap({ring}, kPixelWindow);
        const rg::Roughness r = rg::Measure(image);
        EXPECT_GE(r.ps, 0.95) << s.name;
        EXPECT_LE(r.ps, 1.1) << s.name;
        std::printf("[ mesure  ] (b) segment %s : %zu pixels, Ps = %.4f, Pr = %.4f\n", s.name, image.Black(), r.ps, r.pr);
    }
    EXPECT_THROW(rg::Measure(rg::EmptyBitmap(kPixelWindow)), std::invalid_argument);
}

// Rasterisation pleine : le nombre de pixels noirs de la pierre est son aire en pixels, a la
// longueur du contour pres ; chaque trou est blanc en son centre (regle pair-impair).
TEST(TEST_cgarchi_gothic_rose_drawings, filled_raster_matches_the_stone_area)
{
    for (const char *head : kHeads)
    {
        const RoseDerivation d = DeriveRose(params(12, "vide_sur_axe", head));
        ASSERT_EQ(errorCount(d.layers.report), 0u) << head;
        const rg::Bitmap image = rg::FilledBitmap(d.layers.stone, RoseDiskWindow());
        const double pixel = rose::kCanonicalDiameter / 1024.0;
        double perimeter = 0.0;
        for (const GothicRing &r : d.layers.stone)
            for (std::size_t i = 0; i < r.size(); ++i)
                perimeter += std::hypot(r[(i + 1) % r.size()].x - r[i].x, r[(i + 1) % r.size()].y - r[i].y);
        const double expected = area(d.layers.stone) / (pixel * pixel);
        const double tolerance = perimeter / pixel;   // au plus un pixel par pixel de contour
        EXPECT_NEAR(double(image.Black()), expected, tolerance) << head;
        std::printf("[ mesure  ] pierre, %s : %zu pixels noirs contre %.1f (tolerance %.0f)\n", head, image.Black(), expected,
                    tolerance);
        // Centre de l'oeil (0, 0) : pixel blanc, dans le trou de l'oeil.
        EXPECT_FALSE(image.At(512, 512)) << head;
        // Pixel du cadre, pres du bord exterieur sur l'axe horizontal : noir.
        EXPECT_TRUE(image.At(3, 512)) << head;
    }
}

// R3 (c) : SVG des trois calques. En-tete XML, viewBox du disque canonique, taille en mm,
// trois calques non vides, pierre en 1 + n + 1 sous-chemins, verre en n + 1, lignes egales a
// la pierre ; aires relues dans le SVG : |A(pierre) + A(verre) - A(cadre accroche)| <= 1e-6
// x A(cadre).
TEST(TEST_cgarchi_gothic_rose_drawings, svg_layers_partition_the_snapped_frame)
{
    double worst = 0.0;
    for (int n : kCounts)
        for (const char *phase : kPhases)
            for (const char *head : kHeads)
            {
                const std::string where = label(n, phase, head);
                const RoseDerivation d = DeriveRose(params(n, phase, head));
                ASSERT_EQ(errorCount(d.layers.report), 0u) << where;
                const std::string svg = RoseLayersToSvg(d.layers);
                EXPECT_EQ(svg.rfind("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n", 0), 0u) << where;
                EXPECT_NE(svg.find("viewBox=\"-100.1 -100.1 200.2 200.2\""), std::string::npos) << where;
                const std::size_t w = svg.find(" width=\"");
                ASSERT_NE(w, std::string::npos) << where;
                double widthMm = 0.0;
                std::from_chars(svg.data() + w + 8, svg.data() + svg.size(), widthMm);
                EXPECT_NEAR(widthMm, 9600.0 * 200.2 / 200.0, 1e-9 * 9600.0) << where;
                EXPECT_NE(svg.find("width=\"" + svg.substr(w + 8, svg.find('"', w + 8) - w - 8) + "\" height=\""),
                          std::string::npos) << where;
                EXPECT_EQ(occurrences(svg, "<path "), 3u) << where;
                EXPECT_EQ(occurrences(svg, "fill-rule=\"evenodd\""), 2u) << where;
                EXPECT_EQ(svg.substr(svg.size() - 7), "</svg>\n") << where;

                std::map<std::string, std::vector<GothicRing>> layers;
                for (const char *id : {"pierre", "verre", "lignes"})
                {
                    layers[id] = layerOf(svg, id);
                    EXPECT_FALSE(layers[id].empty()) << where << ", " << id;
                }
                EXPECT_EQ(layers["pierre"].size(), std::size_t(n + 2)) << where;
                EXPECT_EQ(layers["verre"].size(), std::size_t(n + 1)) << where;
                ASSERT_EQ(layers["lignes"].size(), layers["pierre"].size()) << where;
                for (std::size_t r = 0; r < layers["pierre"].size(); ++r)
                    EXPECT_EQ(layers["lignes"][r], layers["pierre"][r]) << where << ", anneau " << r;
                ASSERT_EQ(layers["pierre"], d.layers.stone) << where << " : sommets relus differents";

                const RoseLayerAreas a = MeasureRoseAreas(d.layers);
                const double gap = std::fabs(area(layers["pierre"]) + area(layers["verre"]) - a.frame);
                EXPECT_LE(gap, 1e-6 * a.frame) << where;
                EXPECT_LE(a.gap, 1e-6 * a.frame) << where;
                worst = std::fmax(worst, gap / a.frame);
            }
    std::printf("[ mesure  ] (c) 30 cas : plus grand |A(pierre) + A(verre) - A(cadre)| / A(cadre), relu dans le SVG : %.3e\n",
                worst);
}

// Le SVG ne depend pas de la locale du processus : sous une locale a virgule decimale, il est
// identique a l'octet a celui de la locale "C", sans virgule. Saute si aucune locale a
// virgule n'est installee.
TEST(TEST_cgarchi_gothic_rose_drawings, svg_does_not_depend_on_the_process_locale)
{
    const RoseDerivation d = DeriveRose(params(12, "vide_sur_axe", "trilobee"));
    ASSERT_EQ(errorCount(d.layers.report), 0u);
    const std::string reference = RoseLayersToSvg(d.layers);

    const std::string previous = std::setlocale(LC_ALL, nullptr);
    const char *chosen = nullptr;
    for (const char *name : {"fr_FR.UTF-8", "fr_FR.utf8", "French_France.1252", "fr_FR", "de_DE.UTF-8", "German_Germany.1252"})
        if (std::setlocale(LC_ALL, name) && std::string(std::localeconv()->decimal_point) == ",")
        {
            chosen = name;
            break;
        }
    if (!chosen)
    {
        std::setlocale(LC_ALL, previous.c_str());
        GTEST_SKIP() << "aucune locale a virgule decimale installee";
    }
    char probe[32];
    std::snprintf(probe, sizeof probe, "%g", 0.5);   // l'instrument voit bien la virgule
    const std::string svg = RoseLayersToSvg(d.layers);
    std::setlocale(LC_ALL, previous.c_str());

    EXPECT_EQ(std::string(probe), "0,5") << chosen;
    // Nombres : balise <svg> (viewBox, width, height) et attributs d des chemins.
    std::vector<std::string> numeric = {svg.substr(svg.find("<svg "), svg.find('>', svg.find("<svg ")) - svg.find("<svg "))};
    for (std::size_t at = svg.find(" d=\""); at != std::string::npos; at = svg.find(" d=\"", at + 1))
        numeric.push_back(svg.substr(at + 4, svg.find('"', at + 4) - at - 4));
    EXPECT_EQ(numeric.size(), 4u);
    for (const std::string &text : numeric)
        EXPECT_EQ(text.find(','), std::string::npos) << chosen << " : " << text.substr(0, 80);
    EXPECT_EQ(svg, reference) << chosen;
    std::printf("[ mesure  ] locale %s : SVG identique a l'octet a celui de la locale C (%zu octets)\n", chosen, svg.size());
}

// Entrees hors de la plage d'un int, ou non finies : refus nomme ou decoupe a la fenetre, sans
// conversion hors plage ni parcours non borne.
TEST(TEST_cgarchi_gothic_rose_drawings, raster_survives_far_and_non_finite_coordinates)
{
    const double nan = std::numeric_limits<double>::quiet_NaN();
    for (const GothicRing &bad : {GothicRing{Vector2d(nan, 1.0), Vector2d(5.0, 5.0), Vector2d(9.0, 1.0)},
                                  GothicRing{Vector2d(1.0, 1.0), Vector2d(std::numeric_limits<double>::infinity(), 5.0)}})
    {
        EXPECT_THROW(rg::FilledBitmap({bad}, kPixelWindow), std::invalid_argument);
        EXPECT_THROW(rg::LineBitmap({bad}, kPixelWindow), std::invalid_argument);
    }

    const auto start = std::chrono::steady_clock::now();
    // Triangle qui deborde a x = 3e9 : remplissage borne a la fenetre.
    const GothicRing far = {Vector2d(100.0, 100.0), Vector2d(3e9, 512.0), Vector2d(100.0, 900.0)};
    const rg::Bitmap filled = rg::FilledBitmap({far}, kPixelWindow);
    EXPECT_GT(filled.Black(), 0u);
    EXPECT_TRUE(filled.At(1023, 1024 - 512));
    const rg::Bitmap farLines = rg::LineBitmap({far}, kPixelWindow);
    EXPECT_GT(farLines.Black(), 0u);
    // Polygone entierement hors de la fenetre, a 3e9 : rien.
    EXPECT_EQ(rg::FilledBitmap({{Vector2d(3e9, 1.0), Vector2d(3e9 + 5.0, 1.0), Vector2d(3e9, 9.0)}}, kPixelWindow).Black(), 0u);
    EXPECT_EQ(rg::LineBitmap({{Vector2d(3e9, 1.0), Vector2d(3e9 + 5.0, 1.0), Vector2d(3e9, 9.0)}}, kPixelWindow).Black(), 0u);
    // Segments de -1e12 a 1e12 : decoupes, une ligne de 1024 pixels a l'horizontale.
    const rg::Bitmap horizontal = rg::LineBitmap({{Vector2d(-1e12, 511.5), Vector2d(1e12, 511.5)}}, kPixelWindow);
    EXPECT_EQ(horizontal.Black(), 1024u);
    const rg::Bitmap diagonal = rg::LineBitmap({{Vector2d(-1e12, -1e12 + 0.3), Vector2d(1e12, 1e12 + 0.3)}}, kPixelWindow);
    EXPECT_GE(diagonal.Black(), 1024u);
    EXPECT_LE(diagonal.Black(), 2048u);
    const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    EXPECT_LT(seconds, 2.0);
    std::printf("[ mesure  ] entrees lointaines : %zu, %zu, %zu pixels ; %.3f s\n", filled.Black(), horizontal.Black(),
                diagonal.Black(), seconds);
}

// Sans pierre calculee, les dessins sont refuses, nommes.
TEST(TEST_cgarchi_gothic_rose_drawings, drawings_need_the_stone)
{
    RoseDerivationContext empty;
    EXPECT_THROW(RoseLayersToSvg(empty), std::invalid_argument);
    EXPECT_THROW(MeasureRoseAreas(empty), std::invalid_argument);
    EXPECT_THROW(MeasureRoseRoughness(empty), std::invalid_argument);
}

// R3 (d) : rose par defaut (n = 12, vide_sur_axe, plein cintre, oeil 0,1, membre 0,019). Ps
// et Pr des trois dessins mesures et publies ; les bandes m +/- 2 sigma de SH (pleines
// [1,556 ; 1,980], vitrees [1,711 ; 2,019]) sont rapportees, pas exigees (reserve R3).
TEST(TEST_cgarchi_gothic_rose_drawings, default_rose_roughness_is_published)
{
    const RoseDerivation d = DeriveRose({});
    ASSERT_EQ(errorCount(d.layers.report), 0u);
    const RoseRoughness r = MeasureRoseRoughness(d.layers);
    struct Row { const char *name; const rg::Roughness *value; double lo, hi; };
    for (const Row row : {Row{"pleines", &r.stone, 1.556, 1.980}, Row{"vitrees", &r.glass, 1.711, 2.019},
                          Row{"dessin", &r.lines, 0.995, 1.743}})
    {
        EXPECT_GT(row.value->ps, 0.9) << row.name;
        EXPECT_LT(row.value->ps, 2.1) << row.name;
        for (std::size_t k = 1; k < 4; ++k)
            EXPECT_GT(row.value->counts[k], row.value->counts[k - 1]) << row.name;
        std::printf("[ mesure  ] (d) %s : s = (%zu, %zu, %zu, %zu), Ps = %.4f, Pr = %.4f ; bande SH [%.3f ; %.3f] : %s\n",
                    row.name, row.value->counts[0], row.value->counts[1], row.value->counts[2], row.value->counts[3],
                    row.value->ps, row.value->pr, row.lo, row.hi,
                    row.value->ps >= row.lo && row.value->ps <= row.hi ? "dedans" : "dehors");
    }
}

// Mesure, lancee a la demande : Ps d'un segment d'un pixel de 1000 px, de 0 a 90 degres par
// pas de 1 degre, centre hors des noeuds de la grille. Rapporte l'etendue ; sans seuil.
TEST(TEST_cgarchi_gothic_rose_drawings, DISABLED_segment_roughness_over_angles)
{
    double lo = 10.0, hi = 0.0;
    int loAngle = 0, hiAngle = 0;
    for (int k = 0; k <= 90; ++k)
    {
        const double a = k * 3.14159265358979323846 / 180.0, cx = 512.3, cy = 511.7, h = 500.0;
        const GothicRing ring = {Vector2d(cx - h * std::cos(a), 1024.0 - (cy - h * std::sin(a))),
                                 Vector2d(cx + h * std::cos(a), 1024.0 - (cy + h * std::sin(a)))};
        const double ps = rg::Measure(rg::LineBitmap({ring}, kPixelWindow)).ps;
        if (ps < lo) { lo = ps; loAngle = k; }
        if (ps > hi) { hi = ps; hiAngle = k; }
    }
    std::printf("[ mesure  ] segment de 1000 px, 0 a 90 degres : Ps de %.4f (%d deg) a %.4f (%d deg)\n", lo, loAngle, hi, hiAngle);
}
