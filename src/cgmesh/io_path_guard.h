#pragma once
#include <cstdio>
#include <filesystem>
#include <string>
#include <system_error>

// ===========================================================================
//  Gardes sur les chaines lues DANS un fichier de donnees
// ===========================================================================
//
// Un fichier de modele peut nommer d'autres fichiers : `mtllib` dans un OBJ,
// `map_Kd` dans un MTL, le nom de la carte dans un 3DS. Ces noms sont des DONNEES
// NON FIABLES -- ils viennent du fichier, pas de l'appelant -- et ils finissent
// dans deux sinks distincts, souvent confondus :
//
//   - une ouverture de fichier, d'ou la traversee de repertoire ;
//   - un diagnostic, d'ou la forge de lignes de log.
//
// Les deux gardes ci-dessous couvrent chacun un de ces sinks.

namespace io_guard {

// Nombre d'octets du caractere UTF-8 qui commence en `i`, ou 0 s'il n'est pas valide
// (sequence tronquee ou surlongue, substitut UTF-16, valeur au-dela de U+10FFFF).
inline size_t utf8Length (const std::string& s, size_t i)
{
	const auto at = [&s] (size_t k) { return k < s.size() ? (unsigned char)s[k] : 0u; };
	const auto next = [&at] (size_t k) { return (at (k) & 0xC0u) == 0x80u; };
	const unsigned int c = at (i), d = at (i + 1);
	if (c < 0x80)
		return 1;
	if (c >= 0xC2 && c <= 0xDF)
		return next (i + 1) ? 2 : 0;
	if (c >= 0xE0 && c <= 0xEF)
		return next (i + 1) && next (i + 2) && (c != 0xE0 || d >= 0xA0) && (c != 0xED || d < 0xA0) ? 3 : 0;
	if (c >= 0xF0 && c <= 0xF4)
		return next (i + 1) && next (i + 2) && next (i + 3) && (c != 0xF0 || d >= 0x90) && (c != 0xF4 || d < 0x90) ? 4 : 0;
	return 0;
}

inline bool isUtf8 (const std::string& s)
{
	for (size_t i = 0; i < s.size();) {
		const size_t n = utf8Length (s, i);
		if (n == 0)
			return false;
		i += n;
	}
	return true;
}

// Windows-1252 -> UTF-8. Les cinq octets sans caractere (81, 8D, 8F, 90, 9D) gardent
// leur valeur, comme sous Windows.
inline std::string utf8FromCp1252 (const std::string& s)
{
	static const unsigned short high[32] = {
		0x20AC, 0x0081, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021,
		0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0x008D, 0x017D, 0x008F,
		0x0090, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014,
		0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0x009D, 0x017E, 0x0178 };
	std::string out;
	for (const char c : s)
	{
		const unsigned int byte = (unsigned char)c;
		const unsigned int u = byte >= 0x80 && byte < 0xA0 ? high[byte - 0x80] : byte;
		if (u < 0x80)
			out += (char)u;
		else if (u < 0x800)
		{
			out += (char)(0xC0 | (u >> 6));
			out += (char)(0x80 | (u & 0x3F));
		}
		else
		{
			out += (char)(0xE0 | (u >> 12));
			out += (char)(0x80 | ((u >> 6) & 0x3F));
			out += (char)(0x80 | (u & 0x3F));
		}
	}
	return out;
}

// `s` en UTF-8. Un texte qui n'en est pas vient d'un fichier ancien : il est lu en
// Windows-1252.
inline std::string utf8Text (const std::string& s)
{
	return isUtf8 (s) ? s : utf8FromCp1252 (s);
}

// `name` sous une forme que std::filesystem::path accepte. Sous Windows, quand la page
// de code des noms etroits est UTF-8, un nom d'un fichier ancien, en Windows-1252, fait
// lever la conversion : il est alors rendu en UTF-8. Tout autre nom est rendu tel quel.
inline std::string pathName (const std::string& name)
{
	try {
		(void)std::filesystem::path (name);
		return name;
	}
	catch (const std::system_error&) {
		return utf8FromCp1252 (name);
	}
}

// Vrai si `name` ne peut designer qu'un fichier CONTENU dans le repertoire de
// reference : chemin relatif, sans composant de remontee.
//
// On autorise les sous-repertoires -- `map_Kd textures/wood.png` est courant et
// legitime -- et on refuse ce qui sort : tout `..`, toute racine, et les formes
// absolues propres a Windows (lettre de lecteur `C:`, chemin UNC `\\serveur`),
// que is_absolute() seul ne rejette pas de facon portable.
inline bool isContainedRelativePath (const std::string& name)
{
	if (name.empty())
		return false;

	const std::filesystem::path p (pathName (name));
	if (p.is_absolute() || p.has_root_name() || p.has_root_directory())
		return false;

	for (const auto& part : p)
		if (part == "..")
			return false;

	return true;
}

// Neutralise les caracteres de controle avant journalisation, et borne la
// longueur. Sans cela, un nom contenant un retour a la ligne fait passer la suite
// pour un message distinct emis par le programme.
//
// Volontairement sans <cctype> : isprint() depend de la locale et son argument
// doit etre promu en unsigned char, deux pieges pour un test qui se dit en une
// comparaison.
inline std::string forLog (const char *s)
{
	if (s == nullptr)
		return std::string("(null)");

	const size_t kMax = 260;   // ordre de grandeur de MAX_PATH
	std::string out;
	for (const char *p = s; *p != '\0' && out.size() < kMax; ++p)
	{
		const unsigned char c = (unsigned char)*p;
		out += (c < 0x20 || c == 0x7f) ? '?' : (char)c;
	}
	if (out.size() == kMax)
	{
		// La coupe ne laisse pas un debut de caractere UTF-8 : le texte entier en
		// deviendrait invalide.
		for (size_t back = 1; back <= 3; ++back)
		{
			const unsigned char c = (unsigned char)out[kMax - back];
			if ((c & 0xC0) == 0x80)
				continue;
			if (c >= 0xC0 && utf8Length (out, kMax - back) == 0)
				out.resize (kMax - back);
			break;
		}
		out += "...";
	}
	return out;
}

inline std::string forLog (const std::string& s)
{
	return forLog (s.c_str());
}

// Vrai si `file` est dans `dir` (vide : le repertoire courant) ou au-dessous, une fois
// les `..` et les liens resolus.
inline bool isInsideDirectory (const std::filesystem::path& file, const std::filesystem::path& dir)
{
	std::error_code fileError, dirError;
	const auto resolvedFile = std::filesystem::weakly_canonical (file, fileError);
	const auto resolvedDir = std::filesystem::weakly_canonical (dir.empty() ? std::filesystem::path (".") : dir, dirError);
	if (fileError || dirError)
		return false;
	const auto relative = resolvedFile.lexically_relative (resolvedDir);
	return !relative.empty() && *relative.begin() != "..";
}

// Signale sur stderr un fichier qu'un modele a nomme et fait lire hors de son repertoire.
inline void reportOutsideFile (const char *caller, const std::string& file, const std::string& modelDir)
{
	if (!isInsideDirectory (pathName (file), pathName (modelDir)))
		fprintf (stderr, "%s: fichier lu hors du dossier du modele : %s\n", caller, forLog (file).c_str());
}

// `s` pour un message en UTF-8 : sans caractere de controle, borne, et valide.
inline std::string logText (const std::string& s)
{
	return utf8Text (forLog (s));
}

} // namespace io_guard
