#include <cgarchi/shape_grammar_rose_preset.h>

#include <cstddef>
#include <functional>
#include <map>
#include <stdexcept>

namespace cgarchi::shape_grammar
{

namespace
{

constexpr std::string_view kApproximate = "approchee";

std::string_view Trim (std::string_view s)
{
	const std::size_t first = s.find_first_not_of (" \t");
	if (first == std::string_view::npos)
		return {};
	const std::size_t last = s.find_last_not_of (" \t");
	return s.substr (first, last - first + 1);
}

bool IsIdentifier (std::string_view s)
{
	const auto letter = [] (char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_'; };
	if (s.empty () || !letter (s.front ()))
		return false;
	for (char c : s)
		if (!letter (c) && !(c >= '0' && c <= '9'))
			return false;
	return true;
}

std::string Hex (unsigned char c)
{
	constexpr char kDigits[] = "0123456789ABCDEF";
	return std::string ("0x") + kDigits[c >> 4] + kDigits[c & 0xF];
}

// Premier defaut d'encodage de `line`, vide s'il n'y en a pas : sequence UTF-8
// mal formee (octet de tete invalide, suite tronquee, forme non minimale,
// substitut U+D800..U+DFFF, au-dela de U+10FFFF) ou caractere de controle C0
// autre que la tabulation et CR. Position : rang de l'octet dans la ligne, a
// partir de 1.
std::string EncodingDefect (std::string_view line)
{
	std::size_t i = 0;
	while (i < line.size ())
	{
		const unsigned char c = static_cast<unsigned char> (line[i]);
		const auto where = [i] { return " (octet " + std::to_string (i + 1) + " de la ligne)"; };
		if (c < 0x80)
		{
			if (c < 0x20 && c != '\t' && c != '\r')
				return "caractere de controle " + Hex (c) + where ();
			++i;
			continue;
		}
		// Longueur de la sequence et bornes de son deuxieme octet (RFC 3629, par. 4).
		std::size_t length = 0;
		unsigned char low = 0x80, high = 0xBF;
		if (c >= 0xC2 && c <= 0xDF)
			length = 2;
		else if (c >= 0xE0 && c <= 0xEF)
		{
			length = 3;
			low = c == 0xE0 ? 0xA0 : 0x80;    // forme non minimale
			high = c == 0xED ? 0x9F : 0xBF;   // substituts
		}
		else if (c >= 0xF0 && c <= 0xF4)
		{
			length = 4;
			low = c == 0xF0 ? 0x90 : 0x80;    // forme non minimale
			high = c == 0xF4 ? 0x8F : 0xBF;   // au-dela de U+10FFFF
		}
		bool valid = length != 0 && i + length <= line.size ();
		for (std::size_t k = 1; valid && k < length; ++k)
		{
			const unsigned char d = static_cast<unsigned char> (line[i + k]);
			valid = d >= (k == 1 ? low : 0x80) && d <= (k == 1 ? high : 0xBF);
		}
		if (!valid)
			return "UTF-8 invalide, octet " + Hex (c) + where ();
		i += length;
	}
	return {};
}

[[noreturn]] void RefuseLine (const std::string &source, std::size_t line, const std::string &motif)
{
	throw std::invalid_argument (source + ", l. " + std::to_string (line) + " : " + motif);
}

[[noreturn]] void RefuseDocument (const std::string &source, const std::string &motif)
{
	throw std::invalid_argument (source + " : " + motif);
}

} // namespace

RosePreset LoadRosePreset (std::string_view text, const std::string &source)
{
	constexpr std::string_view kBom = "\xEF\xBB\xBF";
	if (text.substr (0, kBom.size ()) == kBom)
		text.remove_prefix (kBom.size ());

	RosePreset preset;
	// Ligne de chaque cle donnee une fois, pour nommer la premiere dans un refus.
	std::map<std::string, std::size_t, std::less<>> seen;
	std::size_t lineNumber = 0;
	while (!text.empty ())
	{
		++lineNumber;
		const std::size_t eol = text.find ('\n');
		std::string_view line = text.substr (0, eol);
		text.remove_prefix (eol == std::string_view::npos ? text.size () : eol + 1);
		if (const std::string defect = EncodingDefect (line); !defect.empty ())
			RefuseLine (source, lineNumber, defect);
		if (!line.empty () && line.back () == '\r')
			line.remove_suffix (1);
		line = Trim (line);
		if (line.empty () || line.front () == '#')
			continue;

		const std::size_t eq = line.find ('=');
		if (eq == std::string_view::npos)
			RefuseLine (source, lineNumber, "ligne sans '=' (nom = valeur attendu)");
		const std::string_view name = Trim (line.substr (0, eq));
		const std::string_view value = Trim (line.substr (eq + 1));
		if (name.empty ())
			RefuseLine (source, lineNumber, "nom vide");
		if (!IsIdentifier (name))
			RefuseLine (source, lineNumber, "nom '" + std::string (name) + "' mal forme (identifiant attendu)");
		if (value.empty ())
			RefuseLine (source, lineNumber, "valeur vide pour '" + std::string (name) + "'");

		if (name == "source")
		{
			preset.sources.emplace_back (value);
			continue;
		}
		if (const auto it = seen.find (name); it != seen.end ())
			RefuseLine (source, lineNumber,
			            "cle '" + std::string (name) + "' repetee (deja donnee l. " + std::to_string (it->second) + ")");
		seen.emplace (std::string (name), lineNumber);

		if (name == "nom")
			preset.name = value;
		else if (name == "grammaire")
			preset.grammar = value;
		else if (name == "restitution")
		{
			if (value != kApproximate)
				RefuseLine (source, lineNumber, "restitution '" + std::string (value) + "' inconnue (approchee seule)");
			preset.restitution = value;
		}
		else
		{
			if (value.find ('#') != std::string_view::npos)
				RefuseLine (source, lineNumber,
				            "'#' dans la valeur de '" + std::string (name) + "' : pas de commentaire en fin de ligne");
			preset.parameters.emplace (std::string (name), std::string (value));
		}
	}

	for (const char *key : {"nom", "grammaire", "restitution"})
		if (seen.find (key) == seen.end ())
			RefuseDocument (source, std::string ("cle '") + key + "' absente");
	if (preset.sources.empty ())
		RefuseDocument (source, "aucune source (cle 'source')");
	return preset;
}

const RosePreset &RoseParisWestPreset ()
{
	static const RosePreset preset =
	    LoadRosePreset (RoseParisWestPresetText (), "embedded:rose_preset_paris_ouest.params");
	return preset;
}

const RosePreset *EmbeddedRosePreset (std::string_view name)
{
	const RosePreset &parisWest = RoseParisWestPreset ();
	return name == parisWest.name ? &parisWest : nullptr;
}

GrammarParameters ApplyRosePreset (const RosePreset &preset, const GrammarParameters &overrides,
                                   std::vector<std::string> *replaced)
{
	GrammarParameters parameters = preset.parameters;
	if (replaced)
		replaced->clear ();
	for (const auto &[name, value] : overrides)
	{
		if (replaced && parameters.count (name))
			replaced->push_back (name);
		parameters[name] = value;
	}
	return parameters;
}

std::string RosePresetMention (const RosePreset &preset)
{
	if (preset.restitution != kApproximate)
		throw std::logic_error ("rose : restitution '" + preset.restitution + "' sans mention");
	return "restitution approch\xC3\xA9" "e";
}

} // namespace cgarchi::shape_grammar
