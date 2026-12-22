// sinaia_thumbnailer MODELE SORTIE TAILLE [REPERTOIRE_OPENSCAD]
//
// Rend la vignette d'un modèle dans SORTIE : TAILLE * TAILLE pixels RGBA8 bruts,
// ligne du haut d'abord. Code de sortie 0 si le fichier est complet.
//
// Processus séparé de sinaia, lancé par ThumbnailService : un importeur qui plante
// sur un fichier corrompu n'emporte pas l'application, un import trop long se tue,
// et l'état global de certains importeurs (3DS) n'est pas partagé avec une
// ouverture en cours.

// Avant les en-têtes de cgmesh, dont le `using namespace std` rendrait `byte` ambigu.
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

#include "../../src/cgmesh/import_scad.h"
#include "../../src/cgmesh/thumbnail_raster.h"
#include "../../src/cgmesh/vmeshes.h"
#include "../../src/cgmesh/vmeshes_io.h"
#include "../FormatCatalog.h"

#include <clocale>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace {

bool Load(VMeshes& meshes, const std::string& path, const std::string& openScadDirectory)
{
    const std::string ext = std::filesystem::u8path(path).extension().u8string();
    if (!sinaia::IsScadExtension(ext.empty() ? ext : ext.substr(1)))
        return VMeshesIO::load(meshes, path.c_str());

    cgmesh::scad::ImportOptions options;
    options.search.configured = cgmesh::scad::OpenScadInDirectory(std::filesystem::u8path(openScadDirectory));
    if (options.search.configured.empty())
        return false;
    return cgmesh::scad::ImportScad(meshes, std::filesystem::u8path(path), options).ok();
}

int Run(const std::vector<std::string>& args)
{
    if (args.size() < 3)
    {
        std::fprintf(stderr, "usage: sinaia_thumbnailer MODEL OUTPUT SIZE [OPENSCAD_DIRECTORY]\n");
        return 2;
    }
    VMeshes meshes;
    if (!Load(meshes, args[0], args.size() > 3 ? args[3] : std::string()))
        return 3;
    ThumbnailImage image;
    if (!RenderThumbnail(meshes.GetMeshes(), std::atoi(args[2].c_str()), image))
        return 4;
    std::ofstream out(std::filesystem::u8path(args[1]), std::ios::binary);
    out.write(reinterpret_cast<const char*>(image.rgba.data()), static_cast<std::streamsize>(image.rgba.size()));
    out.close();
    return out ? 0 : 5;
}

int RunGuarded(const std::vector<std::string>& args)
{
    try
    {
        return Run(args);
    }
    catch (const std::exception& e)
    {
        std::fprintf(stderr, "%s\n", e.what());
        return 6;
    }
}

} // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t** argv)
{
    // Ni fenêtre de plantage, ni gêne pour l'application au premier plan.
    ::SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
    ::SetPriorityClass(::GetCurrentProcess(), BELOW_NORMAL_PRIORITY_CLASS);
    // Les importeurs passent des chemins UTF-8 à fopen. LC_CTYPE seul : le
    // séparateur décimal doit rester le point.
    std::setlocale(LC_CTYPE, ".UTF8");

    std::vector<std::string> args;
    for (int i = 1; i < argc; ++i)
        args.push_back(std::filesystem::path(argv[i]).u8string());
    return RunGuarded(args);
}
#else
int main(int argc, char** argv)
{
    return RunGuarded(std::vector<std::string>(argv + 1, argv + argc));
}
#endif
