// cgmesh-cli : conversion de modeles 3D et inventaire d'un fichier, par cgmesh.
//
//   cgmesh-cli convert [--scale S] [--overwrite] [--] <entree> <sortie.glb|.obj|.stl>
//   cgmesh-cli info    [--] <entree>
//   cgmesh-cli formats
//
// Toute sortie est UN objet JSON sur stdout : {"ok": true, ...} ou
// {"ok": false, "reason": ..., "error": ...}, `reason` etant l'identifiant stable du
// refus et `error` sa phrase. Code de retour 0 en succes, 1 sur refus ou
// echec, 2 sur ligne de commande invalide. Rien d'autre n'est ecrit sur stdout ni
// stderr : ce que les importeurs y ecrivent est capture et rendu sous `warnings`.
//
// Une option inconnue ou donnee deux fois est refusee. `--` termine les options : un
// nom de fichier qui commence par `-` se donne apres lui.
//
// `--scale` est le facteur d'echelle du noeud GLB (VMeshesIO::export_glb) : la
// geometrie n'est pas touchee. L'OBJ et le STL n'en ont pas l'equivalent : un facteur
// autre que 1 y est refuse.
//
// Une sortie existante est refusee sans `--overwrite`, .mtl d'un OBJ compris ; une
// sortie qui designe le fichier d'entree, ou le .mtl que l'OBJ d'entree cite, l'est
// toujours. Un chemin a `:` hors lettre de lecteur (flux NTFS) ou trop long pour Windows
// est refuse.
//
// Les formats viennent des catalogues de sinaia (sinaia/FormatCatalog.h,
// sinaia/ExportFormats.h), completes de ceux que VMeshesIO::load lit en plus.
//
// Les arguments sont lus en UTF-8 : sous Windows, depuis la ligne de commande UTF-16.
// Les fichiers sont ouverts par des chemins etroits, que le manifeste de l'executable
// fait lire en UTF-8 ; la ou il est sans effet (Windows anterieur a 10 1903), un chemin
// non ASCII est refuse.

#include "export_report.h"
#include "io_path_guard.h"
#include "material.h"
#include "material_pbr.h"
#include "mesh.h"
#include "mesh_io.h"
#include "vmeshes.h"
#include "vmeshes_io.h"

#include "../src/cgimg/cgimg.h"
#include "../sinaia/ExportFormats.h"
#include "../sinaia/FormatCatalog.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include <new>
#include <optional>
#include <set>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <shellapi.h>
#else
#include <unistd.h>
#endif

using json = nlohmann::ordered_json;   // cles dans l'ordre d'ecriture
namespace fs = std::filesystem;

namespace
{

constexpr const char *kUsage =
	"cgmesh-cli convert [--scale S] [--overwrite] [--] <entree> <sortie.glb|.obj|.stl> ; "
	"cgmesh-cli info [--] <entree> ; "
	"cgmesh-cli formats";

// 1 unite de cgmesh = 1 mm ; le GLB est en metres.
constexpr double kMetresPerUnit = 0.001;

struct CliError
{
	int code;
	const char *reason;
	std::string message;
	json warnings = json::array ();
	json losses = json::array ();
};

// Un octet non UTF-8 d'une chaine devient U+FFFD : la sortie reste du JSON valide.
int Emit (const json &j, int code)
{
	const std::string text = j.dump (2, ' ', false, json::error_handler_t::replace) + "\n";
	const bool written = std::fwrite (text.data (), 1, text.size (), stdout) == text.size ()
	                     && std::fflush (stdout) == 0;
	return written || code != 0 ? code : 1;
}

int Fail (const CliError &e)
{
	json j = {{"ok", false}, {"reason", e.reason}, {"error", e.message}};
	if (!e.warnings.empty ())
		j["warnings"] = e.warnings;
	if (!e.losses.empty ())
		j["losses"] = e.losses;
	if (e.code == 2)
		j["usage"] = kUsage;
	return Emit (j, e.code);
}

// --------------------------------------------------------------- messages captures

#ifdef _WIN32
int  FdDup (int fd) { return _dup (fd); }
int  FdDup2 (int from, int to) { return _dup2 (from, to); }
void FdClose (int fd) { _close (fd); }
int  FdRead (int fd, char *buffer, unsigned int size) { return _read (fd, buffer, size); }
bool FdPipe (int fds[2]) { return _pipe (fds, 1 << 16, _O_BINARY | _O_NOINHERIT) == 0; }
#else
int  FdDup (int fd) { return dup (fd); }
int  FdDup2 (int from, int to) { return dup2 (from, to); }
void FdClose (int fd) { close (fd); }
int  FdRead (int fd, char *buffer, unsigned int size) { return (int) read (fd, buffer, size); }
bool FdPipe (int fds[2]) { return pipe (fds) == 0; }
#endif

// Detourne les descripteurs 1 et 2 du processus vers un tube, de la construction a
// Finish : tout ce qu'une bibliotheque ecrit par printf, std::cerr ou directement
// arrive ici. Un fil vide le tube, qui ne peut donc pas bloquer l'ecrivain ; au-dela de
// kMaxBytes, le texte est lu et oublie.
class OutputCapture
{
public:
	OutputCapture ()
	{
		Flush ();
		int fds[2];
		if (!FdPipe (fds))
			return;
		m_savedOut = FdDup (1);
		m_savedErr = FdDup (2);
		try
		{
			m_reader = std::thread ([this, fd = fds[0]] { Read (fd); });
		}
		catch (const std::exception &)
		{
			FdClose (fds[0]);
			FdClose (fds[1]);
			CloseSaved ();
			return;
		}
		FdDup2 (fds[1], 1);
		FdDup2 (fds[1], 2);
		FdClose (fds[1]);
	}
	~OutputCapture () { Finish (); }
	OutputCapture (const OutputCapture &) = delete;
	OutputCapture &operator= (const OutputCapture &) = delete;

	// Lignes capturees, chacune une fois, suivie de son nombre d'occurrences.
	json Finish ()
	{
		if (m_reader.joinable ())
		{
			Flush ();
			Restore (m_savedOut, 1);
			Restore (m_savedErr, 2);
			CloseSaved ();
			m_reader.join ();
		}
		return Lines ();
	}

private:
	static constexpr std::size_t kMaxBytes = 1u << 20;
	static constexpr std::size_t kMaxLines = 200;
	static constexpr std::size_t kMaxLineBytes = 1000;

	static void Flush ()
	{
		std::cout.flush ();
		std::cerr.flush ();
		std::fflush (stdout);
		std::fflush (stderr);
	}

	// Un descripteur qui n'etait pas ouvert le redevient : le tube se ferme dans tous
	// les cas, sans quoi le fil lecteur n'en verrait pas la fin.
	static void Restore (int saved, int fd)
	{
		if (saved >= 0)
			FdDup2 (saved, fd);
		else
			FdClose (fd);
	}

	void CloseSaved ()
	{
		for (int *fd : {&m_savedOut, &m_savedErr})
		{
			if (*fd >= 0)
				FdClose (*fd);
			*fd = -1;
		}
	}

	void Read (int fd)
	{
		static char buffer[1 << 14];
		for (int n = 0; (n = FdRead (fd, buffer, sizeof buffer)) > 0;)
		{
			const std::size_t room = m_used < kMaxBytes ? kMaxBytes - m_used : 0;
			const std::size_t kept = std::min (room, (std::size_t) n);
			std::copy (buffer, buffer + kept, m_text.get () + m_used);
			m_used += kept;
			m_truncated = m_truncated || kept < (std::size_t) n;
		}
		FdClose (fd);
	}

	json Lines () const
	{
		const std::string text (m_text.get (), m_used);
		std::vector<std::string> order;
		std::map<std::string, std::size_t> counts;
		std::size_t omitted = 0;
		for (std::size_t at = 0; at < text.size ();)
		{
			const std::size_t end = std::min (text.find_first_of ("\r\n", at), text.size ());
			std::string line = text.substr (at, end - at);
			at = end + 1;
			const std::size_t first = line.find_first_not_of (" \t");
			if (first == std::string::npos)
				continue;
			line = line.substr (first, line.find_last_not_of (" \t") - first + 1);
			if (line.size () > kMaxLineBytes)
			{
				std::size_t cut = kMaxLineBytes;
				while (cut > kMaxLineBytes - 4 && ((unsigned char) line[cut] & 0xC0) == 0x80)
					--cut;
				line = line.substr (0, cut) + "...";
			}
			line = io_guard::utf8Text (line);
			const auto known = counts.find (line);
			if (known != counts.end ())
				++known->second;
			else if (order.size () < kMaxLines)
			{
				counts.emplace (line, 1);
				order.push_back (std::move (line));
			}
			else
				++omitted;
		}
		json lines = json::array ();
		for (const std::string &line : order)
			lines.push_back (counts[line] == 1 ? line : line + " (" + std::to_string (counts[line]) + " fois)");
		if (omitted > 0)
			lines.push_back ("... " + std::to_string (omitted) + " autres lignes omises");
		if (m_truncated)
			lines.push_back ("... messages tronques");
		return lines;
	}

	std::unique_ptr<char[]> m_text = std::make_unique<char[]> (kMaxBytes);
	std::size_t m_used = 0;
	bool m_truncated = false;
	int m_savedOut = -1, m_savedErr = -1;
	std::thread m_reader;
};

// ----------------------------------------------------------------- ligne de commande

struct CommandLine
{
	std::map<std::string, std::string> options;   // "--scale" -> valeur ; drapeau -> ""
	std::vector<std::string> files;
};

[[noreturn]] void BadUsage (const std::string &message) { throw CliError {2, "usage", message}; }

CommandLine Parse (const std::vector<std::string> &args, const std::set<std::string> &valued,
                   const std::set<std::string> &flags, std::size_t nFiles)
{
	CommandLine line;
	bool optionsEnded = false;
	for (std::size_t i = 2; i < args.size (); ++i)
	{
		const std::string &a = args[i];
		if (optionsEnded || a.empty () || a[0] != '-')
		{
			line.files.push_back (a);
			continue;
		}
		if (a == "--")
		{
			optionsEnded = true;
			continue;
		}
		const bool takesValue = valued.count (a) != 0;
		if (!takesValue && flags.count (a) == 0)
			BadUsage ("option inconnue : " + a + " (un nom de fichier qui commence par - se donne apres --)");
		if (line.options.count (a) != 0)
			BadUsage ("option donnee deux fois : " + a);
		if (takesValue && i + 1 >= args.size ())
			BadUsage ("valeur manquante apres " + a);
		line.options[a] = takesValue ? args[++i] : std::string ();
	}
	if (line.files.size () != nFiles)
		BadUsage (std::to_string (nFiles) + " fichier(s) attendu(s), " + std::to_string (line.files.size ()) + " donne(s)");
	return line;
}

double ParseScale (const std::string &text)
{
	const bool numeric = !text.empty () && text.find_first_not_of ("0123456789.eE+-") == std::string::npos;
	char *end = nullptr;
	const double value = numeric ? std::strtod (text.c_str (), &end) : 0.0;
	if (!numeric || *end != '\0' || !std::isfinite (value) || value <= 0.0)
		BadUsage ("--scale : nombre fini et strictement positif attendu, point decimal, recu : " + text);
	// L'echelle du noeud GLB est un float chez ses lecteurs.
	const double node = value * kMetresPerUnit;
	if (node < (std::numeric_limits<float>::min) () || node > (std::numeric_limits<float>::max) ())
		BadUsage ("--scale : hors de la plage d'un float : " + text);
	return value;
}

// ------------------------------------------------------------------ chemins et formats

struct ReadFormat
{
	std::string label;
	std::vector<std::string> exts;
};

// Ce que VMeshesIO::load lit dans cette construction. Le format OpenSCAD du catalogue
// n'en est pas : son import lance un autre programme.
const std::vector<ReadFormat> &ReadFormats ()
{
	static const std::vector<ReadFormat> formats = [] {
		std::vector<ReadFormat> list;
		for (const sinaia::FormatSpec &f : sinaia::OfferedFormats (false))
			list.push_back ({f.label, {f.exts.begin (), f.exts.end ()}});
		// Lus par VMeshesIO::load, absents du catalogue de sinaia.
		for (const ReadFormat &f : {ReadFormat {"3ds Max", {"max"}}, ReadFormat {"PGM height map", {"pgm"}}})
			if (sinaia::FindFormat (f.exts[0]) == nullptr)
				list.push_back (f);
		return list;
	}();
	return formats;
}

const ReadFormat *FindReadFormat (const std::string &ext)
{
	for (const ReadFormat &f : ReadFormats ())
		if (std::find (f.exts.begin (), f.exts.end (), ext) != f.exts.end ())
			return &f;
	return nullptr;
}

fs::path PathOf (const std::string &utf8) { return fs::u8path (utf8); }

// Minuscules, sans point.
std::string ExtensionOf (const std::string &file)
{
	const std::string ext = sinaia::ToLowerAscii (PathOf (file).extension ().u8string ());
	return ext.empty () ? ext : ext.substr (1);
}

// Refuse un chemin que les ouvertures de cgmesh ne liraient pas tel quel. `suffix` :
// longueur que cgmesh ajoute au nom.
void CheckPath (const std::string &file, std::size_t suffix = 0)
{
#ifdef _WIN32
	// `nom:flux` designe un flux NTFS du fichier `nom`, que l'existence, l'ecrasement et
	// l'extension controles ici ne voient pas.
	const std::string prefix = "\\\\?\\";
	const std::size_t start = file.compare (0, prefix.size (), prefix) == 0 ? prefix.size () : 0;
	const bool drive = file.size () > start + 1 && file[start + 1] == ':' && ((file[start] | 0x20) >= 'a' && (file[start] | 0x20) <= 'z');
	if (file.find (':', drive ? start + 2 : start) != std::string::npos)
		throw CliError {1, "path", "deux-points admis apres une lettre de lecteur seulement : " + file};

	std::error_code ec;
	const std::size_t length = fs::absolute (PathOf (file), ec).native ().size () + suffix;
	if (start == 0 && !ec && length >= MAX_PATH)
		throw CliError {1, "path-too-long", "chemin de " + std::to_string (length) + " caracteres"
		                                    + (suffix > 0 ? " (nom temporaire compris)" : "") + ", Windows en admet "
		                                    + std::to_string (MAX_PATH - 1) + " : " + file};

	const bool ascii = std::all_of (file.begin (), file.end (), [] (char c) { return (unsigned char) c < 0x80; });
	if (!ascii && GetACP () != CP_UTF8)
		throw CliError {1, "path", "chemin non ASCII refuse, la page de code du processus n'est pas UTF-8 : " + file};
#else
	(void) file;
	(void) suffix;
#endif
}

void CheckInput (const std::string &file)
{
	CheckPath (file);
	std::error_code ec;
	const fs::file_status status = fs::status (PathOf (file), ec);
	if (!fs::exists (status))
		throw CliError {1, "input-not-found", "fichier d'entree introuvable : " + file};
	if (fs::is_directory (status))
		throw CliError {1, "input-not-a-file", "l'entree est un repertoire, un fichier est attendu : " + file};
	if (!fs::is_regular_file (status))
		throw CliError {1, "input-not-a-file", "l'entree n'est pas un fichier ordinaire : " + file};

	const std::string ext = ExtensionOf (file);
	if (FindReadFormat (ext) != nullptr)
		return;
	std::string known;
	for (const ReadFormat &f : ReadFormats ())
		for (const std::string &e : f.exts)
			known += (known.empty () ? "." : ", .") + e;
	throw CliError {1, "input-format", (ext.empty () ? "fichier d'entree sans extension" : "format non lu par cette construction : ." + ext)
	                                   + " ; formats lus : " + known};
}

bool SameFile (const std::string &a, const std::string &b)
{
	std::error_code ec;
	return fs::equivalent (PathOf (a), PathOf (b), ec) && !ec;
}

// Vrai si l'OBJ `input` cite `target` par `mtllib`. Seul compagnon qu'une sortie puisse
// remplacer : les autres sont des images ou des .bin.
bool CitesAsMaterials (const std::string &input, const std::string &target)
{
	if (ExtensionOf (input) != "obj")
		return false;
	const fs::path dir = PathOf (input).parent_path ();
	std::ifstream file (PathOf (input), std::ios::binary);
	for (std::string line; std::getline (file, line);)
	{
		const std::string blanks = " \t\r";
		const std::string keyword = "mtllib";
		const std::size_t at = line.find_first_not_of (blanks);
		if (at == std::string::npos || line.compare (at, keyword.size (), keyword) != 0)
			continue;
		const std::size_t first = line.find_first_not_of (blanks, at + keyword.size ());
		if (first == std::string::npos || first == at + keyword.size ())
			continue;
		const std::string name = line.substr (first, line.find_last_not_of (blanks) - first + 1);
		if (io_guard::isContainedRelativePath (name) && SameFile ((dir / PathOf (io_guard::utf8Text (name))).u8string (), target))
			return true;
	}
	return false;
}

void CheckOutput (const std::string &input, const std::string &output, bool overwrite)
{
	CheckPath (output, std::string (".0.part").size ());
	std::vector<std::string> targets = {output};
	if (ExtensionOf (output) == "obj")
		targets.push_back (MeshIO::mtlFilename (output));

	std::error_code ec;
	const fs::path parent = PathOf (output).parent_path ();
	if (!parent.empty () && !fs::is_directory (parent, ec))
		throw CliError {1, "output-directory", "le repertoire de sortie n'existe pas : " + parent.u8string ()};
	for (const std::string &target : targets)
	{
		const fs::file_status status = fs::symlink_status (PathOf (target), ec);
		if (!fs::exists (status))
			continue;
		if (SameFile (input, target))
			throw CliError {1, "same-file", "la sortie est le fichier d'entree : " + target};
		if (fs::is_directory (PathOf (target), ec))
			throw CliError {1, "output-not-a-file", "la sortie est un repertoire : " + target};
		if (target != output && CitesAsMaterials (input, target))
			throw CliError {1, "input-companion", "la sortie remplacerait le .mtl que l'entree utilise : " + target};
		if (!overwrite)
			throw CliError {1, "output-exists", "le fichier existe, --overwrite le remplace : " + target};
	}
}

// ------------------------------------------------------------------------- modele

// Importe `file`. `warnings` recoit ce que l'importeur a ecrit.
void Load (VMeshes &scene, const std::string &file, json &warnings)
{
	bool loaded = false;
	try
	{
		OutputCapture capture;
		try
		{
			loaded = VMeshesIO::load (scene, file.c_str ());
		}
		catch (...)
		{
			warnings = capture.Finish ();
			throw;
		}
		warnings = capture.Finish ();
	}
	catch (const std::bad_alloc &)
	{
		throw CliError {1, "memory", "memoire insuffisante a la lecture de " + file, warnings};
	}
	catch (const std::exception &e)
	{
		throw CliError {1, "read", "lecture impossible : " + file + " : " + io_guard::logText (e.what ()), warnings};
	}
	if (!loaded)
		throw CliError {1, "read", "lecture impossible, contenu illisible ou invalide : " + file, warnings};
	if (scene.GetNVertices () == 0)
		throw CliError {1, "empty", "aucune geometrie lue : " + file, warnings};
}

json Size (double x, double y, double z, const char *unit)
{
	return {{"x", x}, {"y", y}, {"z", z}, {"unit", unit}};
}

// Compteurs et dimensions, communs a `info` et `convert`. Les dimensions sont celles de
// tous les sommets, employes ou non par une face.
struct Totals
{
	std::uint64_t vertices = 0, faces = 0, triangles = 0, segments = 0, points = 0;
	double lo[3], hi[3];
	std::uint64_t nonFinite = 0;

	Totals ()
	{
		std::fill (lo, lo + 3, std::numeric_limits<double>::infinity ());
		std::fill (hi, hi + 3, -std::numeric_limits<double>::infinity ());
	}

	void Add (const Mesh &mesh)
	{
		vertices += mesh.GetNVertices ();
		faces += mesh.GetNFaces ();
		triangles += Triangles (mesh);
		segments += mesh.GetLines ().size () / 2;
		points += mesh.GetPoints ().size ();
		const std::vector<float> &v = mesh.GetVertices ();
		for (std::size_t i = 0; i + 2 < v.size (); i += 3)
		{
			if (!std::isfinite (v[i]) || !std::isfinite (v[i + 1]) || !std::isfinite (v[i + 2]))
			{
				++nonFinite;
				continue;
			}
			for (int k = 0; k < 3; ++k)
			{
				lo[k] = std::min (lo[k], (double) v[i + k]);
				hi[k] = std::max (hi[k], (double) v[i + k]);
			}
		}
	}

	// Une face de n sommets en donne n - 2.
	static std::uint64_t Triangles (const Mesh &mesh)
	{
		std::uint64_t n = 0;
		for (unsigned int i = 0; i < mesh.GetNFaces (); ++i)
			n += (std::uint64_t) std::max (0, mesh.GetFaceNVertices (i) - 2);
		return n;
	}

	bool FitsInFloat (double factor) const
	{
		for (int k = 0; k < 3; ++k)
			if (lo[k] <= hi[k] && std::max (std::abs (lo[k]), std::abs (hi[k])) * factor > (std::numeric_limits<float>::max) ())
				return false;
		return true;
	}

	json Dimensions (double factor, const char *unit) const
	{
		if (!(lo[0] <= hi[0]))
			return nullptr;
		return Size ((hi[0] - lo[0]) * factor, (hi[1] - lo[1]) * factor, (hi[2] - lo[2]) * factor, unit);
	}

	void Write (json &j) const
	{
		j["vertices"] = vertices;
		j["faces"] = faces;
		j["triangles"] = triangles;
		if (segments > 0)
			j["segments"] = segments;
		if (points > 0)
			j["points"] = points;
		if (nonFinite > 0)
			j["non_finite_vertices"] = nonFinite;
		j["dimensions"] = Dimensions (1.0, "mm");
	}
};

Totals Measure (VMeshes &scene)
{
	Totals totals;
	for (const Mesh *mesh : scene.GetMeshes ())
		if (mesh != nullptr)
			totals.Add (*mesh);
	return totals;
}

// Provenance d'une image, telle qu'elle se deduit du format et du nom que l'importeur a
// retenu :
//   missing    nommee par le materiau, non chargee
//   embedded   contenue dans le modele (.glb, .3mf)
//   file       fichier de ce nom a cote du modele (ou dans maps/ pour un .max)
//   generated  calculee par l'importeur : couches cuites, relief en carte de normales (.max)
//   loaded     chargee, sans que l'importeur dise d'ou (.fbx, .3dm, .gltf)
const char *TextureOrigin (const std::string &name, bool loaded, const std::string &model, const std::string &ext)
{
	if (!loaded)
		return "missing";
	if (ext == "glb" || ext == "3mf")
		return "embedded";
	// Le nom vient du modele : seul un chemin contenu dans son repertoire est consulte.
	if (io_guard::isContainedRelativePath (name))
	{
		const fs::path dir = PathOf (model).parent_path ();
		const fs::path file = PathOf (io_guard::utf8Text (name));
		std::error_code ec;
		if (fs::is_regular_file (dir / file, ec) || (ext == "max" && fs::is_regular_file (dir / "maps" / file, ec)))
			return "file";
	}
	return ext == "max" ? "generated" : "loaded";
}

struct TextureUse
{
	std::string name;
	const Img *image;
	const char *slot;
};

std::vector<TextureUse> TexturesOf (const Material &material)
{
	std::vector<TextureUse> uses;
	if (const auto *pbr = dynamic_cast<const MaterialPbr *> (&material))
	{
		constexpr const char *kSlots[] = {"base_color", "normal", "metallic_roughness", "occlusion", "emissive"};
		static_assert (std::size (kSlots) == (std::size_t) cgpbr::MapSlot::count);
		for (std::size_t s = 0; s < std::size (kSlots); ++s)
		{
			const cgpbr::TextureRef &map = pbr->GetMap ((cgpbr::MapSlot) s);
			if (map.image)
				uses.push_back ({map.name, map.image.get (), kSlots[s]});
		}
	}
	else if (const auto *texture = dynamic_cast<const MaterialTexture *> (&material))
	{
		if (texture->GetImage () != nullptr || !texture->GetFilename ().empty ())
			uses.push_back ({texture->GetFilename (), texture->GetImage (), "diffuse"});
		if (texture->HasReflectionMap ())
			uses.push_back ({texture->GetReflectionFilename (), texture->GetReflectionImage (), "reflection"});
	}
	return uses;
}

const char *MaterialKind (const Material &material)
{
	switch (material.GetType ())
	{
	case MATERIAL_COLOR:     return "color";
	case MATERIAL_COLOR_ADV: return "phong";
	case MATERIAL_TEXTURE:   return "texture";
	case MATERIAL_PBR:       return "pbr";
	default:                 return "unknown";
	}
}

// Triangles du fichier ecrit, lus dans ses en-tetes : la triangulation d'une face peut en
// donner moins que n - 2, et l'ecrivain peut en omettre. Nul pour l'OBJ, qui garde les faces.
json WrittenTriangles (const std::string &file, const std::string &ext)
try
{
	const auto u32 = [] (const std::string &b, std::size_t at) {
		std::uint32_t v = 0;
		for (int k = 3; k >= 0; --k)
			v = v << 8 | (unsigned char) b[at + k];
		return v;
	};
	std::ifstream in (PathOf (file), std::ios::binary);
	std::string head (ext == "stl" ? 84 : 20, '\0');
	if (ext == "obj" || !in.read (head.data (), (std::streamsize) head.size ()))
		return nullptr;
	if (ext == "stl")
		return u32 (head, 80);

	std::string text (u32 (head, 12), '\0');
	if (!in.read (text.data (), (std::streamsize) text.size ()))
		return nullptr;
	const json doc = json::parse (text);
	std::uint64_t indices = 0;
	for (const json &mesh : doc.at ("meshes"))
		for (const json &primitive : mesh.at ("primitives"))
		{
			const json &accessor = primitive.contains ("indices") ? primitive["indices"] : primitive.at ("attributes").at ("POSITION");
			indices += doc.at ("accessors").at (accessor.get<std::size_t> ()).at ("count").get<std::uint64_t> ();
		}
	return indices / 3;
}
catch (const std::exception &)
{
	return nullptr;   // le fichier est ecrit : un compte illisible n'en fait pas un echec
}

json LossesOf (const ExportReport &report)
{
	json losses = json::array ();
	for (const ExportIssue &issue : report.issues)
	{
		json loss = {{"kind", exportIssueKindName (issue.kind)}, {"message", io_guard::utf8Text (issue.message)}};
		if (!issue.object.empty ())
			loss["object"] = io_guard::utf8Text (issue.object);
		if (!issue.material.empty ())
			loss["material"] = io_guard::utf8Text (issue.material);
		losses.push_back (std::move (loss));
	}
	return losses;
}

// ---------------------------------------------------------------------- commandes

int CmdInfo (const std::vector<std::string> &args)
{
	const std::string file = Parse (args, {}, {}, 1).files[0];
	CheckInput (file);
	const std::string ext = ExtensionOf (file);

	VMeshes scene;
	json warnings = json::array ();
	Load (scene, file, warnings);

	// Chaque maillage porte ses propres copies des materiaux : ceux que rien ne
	// distingue ne sont cites qu'une fois.
	json meshes = json::array (), materials = json::array (), textures = json::array ();
	std::set<std::string> seenMaterials, seenTextures;
	std::size_t reliefMaterials = 0;
	Totals totals;
	for (const Mesh *mesh : scene.GetMeshes ())
	{
		if (mesh == nullptr)
			continue;
		totals.Add (*mesh);
		meshes.push_back ({{"name", io_guard::utf8Text (mesh->GetName ())}, {"vertices", mesh->GetNVertices ()},
		                   {"faces", mesh->GetNFaces ()}, {"triangles", Totals::Triangles (*mesh)}});
		for (unsigned int i = 0; i < mesh->GetNMaterials (); ++i)
		{
			const Material *material = mesh->GetMaterial (i);
			if (material == nullptr)
				continue;
			json entry = {{"name", io_guard::utf8Text (material->GetName ())}, {"type", MaterialKind (*material)},
			              {"textures", json::object ()}};
			bool relief = false;
			for (const TextureUse &use : TexturesOf (*material))
			{
				const std::string name = io_guard::utf8Text (use.name);
				entry["textures"][use.slot] = name;
				relief = relief || std::string (use.slot) == "normal";
				json texture = {{"name", name}, {"origin", TextureOrigin (use.name, use.image != nullptr, file, ext)}};
				if (use.image != nullptr)
				{
					texture["width"] = use.image->width ();
					texture["height"] = use.image->height ();
				}
				if (seenTextures.insert (texture.dump (-1, ' ', false, json::error_handler_t::replace)).second)
					textures.push_back (std::move (texture));
			}
			if (seenMaterials.insert (entry.dump (-1, ' ', false, json::error_handler_t::replace)).second)
			{
				materials.push_back (std::move (entry));
				reliefMaterials += relief ? 1 : 0;
			}
		}
	}

	std::error_code ec;
	const std::uintmax_t bytes = fs::file_size (PathOf (file), ec);
	json j = {{"ok", true}, {"input", file}, {"format", FindReadFormat (ext)->label},
	          {"bytes", ec ? json (nullptr) : json (bytes)}, {"mesh_count", meshes.size ()}};
	totals.Write (j);
	j["relief"] = {{"present", reliefMaterials > 0}, {"materials", reliefMaterials}};
	j["warnings"] = std::move (warnings);
	j["textures"] = std::move (textures);
	j["materials"] = std::move (materials);
	j["meshes"] = std::move (meshes);
	return Emit (j, 0);
}

int CmdConvert (const std::vector<std::string> &args)
{
	const CommandLine line = Parse (args, {"--scale"}, {"--overwrite"}, 2);
	const std::string &input = line.files[0];
	const std::string &output = line.files[1];
	const auto given = line.options.find ("--scale");
	const double scale = given != line.options.end () ? ParseScale (given->second) : 1.0;
	const bool overwrite = line.options.count ("--overwrite") != 0;

	const std::string ext = ExtensionOf (output);
	if (!sinaia::IsExportExtension (ext))
		throw CliError {1, "output-format", "sortie : " + sinaia::UnsupportedExportText (ext)};
	const bool glb = ext == "glb";
	if (!glb && scale != 1.0)
		throw CliError {1, "scale-unsupported", "--scale n'existe que pour une sortie .glb : le facteur s'ecrit dans le "
		                                        "noeud GLB, qu'un fichier ." + ext + " n'a pas"};
	CheckInput (input);
	CheckOutput (input, output, overwrite);

	VMeshes scene;
	json warnings = json::array ();
	Load (scene, input, warnings);
	const Totals totals = Measure (scene);
	if (glb && !totals.FitsInFloat (kMetresPerUnit * scale))
		throw CliError {1, "scale-range", "--scale : coordonnees hors de la plage d'un float", warnings};

	// La lecture peut durer : la sortie est controlee de nouveau avant d'etre ecrite.
	CheckOutput (input, output, overwrite);
	ExportReport report;
	bool saved = false;
	json messages = json::array ();
	{
		OutputCapture capture;
		try
		{
			saved = glb ? VMeshesIO::export_glb (scene, output.c_str (), scale, &report)
			            : VMeshesIO::save (scene, output.c_str (), &report);
		}
		catch (const std::bad_alloc &)
		{
			report.error = "memoire insuffisante";
		}
		catch (const std::exception &e)
		{
			report.error = io_guard::logText (e.what ());
		}
		messages = capture.Finish ();
	}
	warnings.insert (warnings.end (), messages.begin (), messages.end ());
	if (!saved)
		throw CliError {1, "write", report.error.empty () ? "ecriture impossible : " + output : report.error, warnings, LossesOf (report)};

	json files = json::array ();
	const auto addFile = [&files] (const std::string &file) {
		std::error_code ec;
		const std::uintmax_t bytes = fs::file_size (PathOf (file), ec);
		files.push_back ({{"path", file}, {"bytes", ec ? json (nullptr) : json (bytes)}});
	};
	addFile (output);
	const std::vector<Mesh *> &meshes = scene.GetMeshes ();
	if (ext == "obj" && std::any_of (meshes.begin (), meshes.end (), [] (const Mesh *m) { return m && m->GetNMaterials () > 0; }))
		addFile (MeshIO::mtlFilename (output));

	json j = {{"ok", true}, {"input", input}, {"output", output}, {"files", files}, {"mesh_count", meshes.size ()}};
	totals.Write (j);
	if (ext != "obj")
		j["written_triangles"] = WrittenTriangles (output, ext);
	if (glb)
	{
		j["scale"] = scale;
		j["written_dimensions"] = totals.Dimensions (kMetresPerUnit * scale, "m");
	}
	j["losses"] = LossesOf (report);
	j["warnings"] = std::move (warnings);
	return Emit (j, 0);
}

int CmdFormats (const std::vector<std::string> &args)
{
	Parse (args, {}, {}, 0);
	json read = json::array (), write = json::array ();
	for (const ReadFormat &f : ReadFormats ())
		read.push_back ({{"label", f.label}, {"extensions", f.exts}});
	for (const sinaia::ExportFormat &f : sinaia::ExportFormats ())
		write.push_back ({{"label", f.label}, {"extension", f.ext}, {"scale", std::string (f.ext) == "glb"}});
	return Emit ({{"ok", true}, {"read", read}, {"write", write}}, 0);
}

#ifdef _WIN32
// Arguments du processus en UTF-8, relus de sa ligne de commande UTF-16 ;
// std::nullopt si elle ne peut pas etre decoupee.
std::optional<std::vector<std::string>> Utf8Arguments ()
{
	int count = 0;
	struct LocalDeleter
	{
		void operator() (LPWSTR *p) const { LocalFree (p); }
	};
	const std::unique_ptr<LPWSTR, LocalDeleter> wide (CommandLineToArgvW (GetCommandLineW (), &count));
	if (!wide)
		return std::nullopt;
	std::vector<std::string> args;
	args.reserve (std::size_t (count));
	for (int i = 0; i < count; ++i)
	{
		const wchar_t *w = wide.get ()[i];
		const int size = WideCharToMultiByte (CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr);
		if (size <= 0)
			return std::nullopt;
		std::string a (std::size_t (size), '\0');
		WideCharToMultiByte (CP_UTF8, 0, w, -1, a.data (), size, nullptr, nullptr);
		a.pop_back ();
		args.push_back (std::move (a));
	}
	return args;
}
#endif

int Run (const std::vector<std::string> &args)
{
	const std::string cmd = args.size () < 2 ? std::string () : args[1];
	if (cmd == "convert") return CmdConvert (args);
	if (cmd == "info")    return CmdInfo (args);
	if (cmd == "formats") return CmdFormats (args);
	if (cmd == "--help")  return Emit ({{"ok", true}, {"usage", kUsage}}, 0);
	BadUsage (cmd.empty () ? "commande absente" : "commande inconnue : " + cmd);
}

} // namespace

int main (int argc, char **argv)
{
	try
	{
#ifdef _WIN32
		// Fins de ligne non traduites ; un arret brutal n'ouvre pas de fenetre, qui
		// bloquerait un appelant sans ecran.
		_setmode (_fileno (stdout), _O_BINARY);
		SetErrorMode (SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
		(void) argc;
		(void) argv;
		const std::optional<std::vector<std::string>> utf8 = Utf8Arguments ();
		if (!utf8)
			throw CliError {2, "usage", "ligne de commande illisible (CommandLineToArgvW)"};
		return Run (*utf8);
#else
		return Run (std::vector<std::string> (argv, argv + argc));
#endif
	}
	catch (const CliError &e)
	{
		return Fail (e);
	}
	catch (const std::bad_alloc &)
	{
		return Fail ({1, "memory", "memoire insuffisante"});
	}
	catch (const std::exception &e)
	{
		return Fail ({1, "internal", io_guard::logText (e.what ())});
	}
	catch (...)
	{
		return Fail ({1, "internal", "erreur inconnue"});
	}
}
