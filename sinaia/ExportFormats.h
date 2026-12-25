#pragma once

// Formats d'enregistrement de Sinaia (File > Save As, commande `save` de la
// console) et présentation du compte rendu d'un export — sans wxWidgets, pour
// être testés dans TU.

#include <cstddef>
#include <map>
#include <string>
#include <vector>

#include "../src/cgmesh/export_report.h"
#include "FormatCatalog.h"

namespace sinaia {

struct ExportFormat
{
    const char* label;
    const char* ext;     // minuscules, sans point ; reconnue par VMeshesIO::save
};

// L'unique endroit à éditer pour ajouter ou retirer un format. L'ordre est
// celui du filtre du dialogue.
inline const std::vector<ExportFormat>& ExportFormats()
{
    static const std::vector<ExportFormat> formats = {
        { "Wavefront OBJ", "obj" },
        { "Binary STL",    "stl" },
        { "glTF binary",   "glb" },
    };
    return formats;
}

// Insensible à la casse.
inline bool IsExportExtension(const std::string& ext)
{
    const std::string lower = ToLowerAscii(ext);
    for (const ExportFormat& f : ExportFormats())
        if (lower == f.ext)
            return true;
    return false;
}

// Filtre du wxFileDialog d'enregistrement.
inline std::string BuildSaveWildcardText()
{
    std::string wildcard;
    for (const ExportFormat& f : ExportFormats())
    {
        const std::string mask = std::string("*.") + f.ext;
        if (!wildcard.empty())
            wildcard += '|';
        wildcard += std::string(f.label) + " (" + mask + ")|" + mask;
    }
    return wildcard;
}

// Extension de l'entrée choisie dans le filtre ; vide hors bornes.
inline std::string ExportExtensionOfFilter(int filterIndex)
{
    const std::vector<ExportFormat>& formats = ExportFormats();
    return filterIndex >= 0 && static_cast<std::size_t>(filterIndex) < formats.size()
        ? formats[static_cast<std::size_t>(filterIndex)].ext : "";
}

// Refus d'une extension : « unsupported format ".xyz": use .obj, .stl or .glb ».
inline std::string UnsupportedExportText(const std::string& ext)
{
    std::string list;
    const std::vector<ExportFormat>& formats = ExportFormats();
    for (std::size_t i = 0; i < formats.size(); ++i)
        list += std::string(i == 0 ? "" : i + 1 == formats.size() ? " or " : ", ") + "." + formats[i].ext;
    return (ext.empty() ? std::string("missing file extension") : "unsupported format \"." + ext + "\"")
        + ": use " + list;
}

// Question à poser avant un enregistrement. Une seule au plus : celle du fichier
// lui-même, que le dialogue a déjà posée quand il connaissait le nom complet, ou, si
// ce fichier est nouveau, celle du .mtl d'un OBJ, qui serait remplacé sans être nommé.
enum class OverwriteQuestion { None, Target, Companion };

inline OverwriteQuestion OverwriteToConfirm(bool targetExists, bool askedByDialog,
                                            bool writesCompanion, bool companionExists)
{
    if (targetExists)
        return askedByDialog ? OverwriteQuestion::None : OverwriteQuestion::Target;
    return writesCompanion && companionExists ? OverwriteQuestion::Companion : OverwriteQuestion::None;
}

// Une ligne par perte. Au-delà de `maxPerKind` pertes de même nature, les
// suivantes se résument en une ligne qui les compte.
inline std::vector<std::string> ExportLossLines(const ExportReport& report, std::size_t maxPerKind = 5)
{
    std::map<ExportIssue::Kind, std::size_t> total, shown;
    for (const ExportIssue& issue : report.issues)
        ++total[issue.kind];

    std::vector<std::string> lines;
    for (const ExportIssue& issue : report.issues)
    {
        const std::size_t rank = ++shown[issue.kind];
        // Une perte seule en trop s'écrit : la résumer prendrait autant de place.
        if (rank <= maxPerKind || total[issue.kind] == maxPerKind + 1)
            lines.push_back(issue.message);
        else if (rank == maxPerKind + 1)
            lines.push_back("... " + std::to_string(total[issue.kind] - maxPerKind) + " more ("
                            + exportIssueKindName(issue.kind) + ")");
    }
    return lines;
}

} // namespace sinaia
