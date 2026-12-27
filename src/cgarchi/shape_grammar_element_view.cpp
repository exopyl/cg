#include <cgarchi/shape_grammar_element_view.h>

#include <any>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <utility>

#include <cgarchi/classical_element_view.h>
#include <cgarchi/classical_temple.h>

#include "material.h"

namespace cgarchi::shape_grammar
{

namespace
{

// Terminal a une seule classe. Couleurs sRGB, distinctes deux a deux, de celles
// des groupes du temple et du gris moyen de l'export GLB.
struct TerminalClass
{
	const char   *terminal;
	const char   *key;
	unsigned char r, g, b;
};
constexpr TerminalClass kColumnClasses[] = {
	{"colonne.tour", "element:corps-tourne", 248, 136, 128},
	{"colonne.volutes", "element:volutes", 248, 0, 128},
	{"colonne.acanthe", "element:acanthe", 0, 136, 112},
};
constexpr TerminalClass kRoseClasses[] = {
	{"rose.extrusion", "element:pierre", 248, 224, 168},
};
constexpr const char *kTemplePrefix = "temple.";

const TerminalClass *FindTerminalClass (const std::string &terminal)
{
	for (const TerminalClass &c : kColumnClasses)
		if (terminal == c.terminal)
			return &c;
	for (const TerminalClass &c : kRoseClasses)
		if (terminal == c.terminal)
			return &c;
	return nullptr;
}

[[noreturn]] void Refuse (const MeshPart &part, std::size_t rank, const char *reason)
{
	throw std::invalid_argument ("piece " + std::to_string (rank) + " de '" + part.terminal + "' : " + reason);
}

std::string ClassOf (const MeshPart &part, std::size_t rank)
{
	if (part.terminal.rfind (kTemplePrefix, 0) == 0)
	{
		const auto *address = std::any_cast<classical::TempleAddress> (&part.tag);
		if (address == nullptr)
			Refuse (part, rank, "etiquette autre qu'une adresse du temple");
		return classical::ElementView ().ClassOf (*address);
	}
	const TerminalClass *known = FindTerminalClass (part.terminal);
	if (known == nullptr)
		Refuse (part, rank, "terminal sans classe d'element");
	if (part.tag.has_value ())
		Refuse (part, rank, "etiquette inattendue");
	return known->key;
}

template <std::size_t N>
classical::MaterialPalette PaletteOf (const TerminalClass (&classes)[N])
{
	classical::MaterialPalette palette;
	for (const TerminalClass &c : classes)
		palette[c.key] = [c] { return std::make_unique<MaterialColor> (c.r, c.g, c.b); };
	return palette;
}

} // namespace

std::vector<std::string> GrammarElementClasses ()
{
	std::vector<std::string> classes = classical::ElementView ().Classes ();
	for (const TerminalClass &c : kColumnClasses)
		classes.emplace_back (c.key);
	for (const TerminalClass &c : kRoseClasses)
		classes.emplace_back (c.key);
	return classes;
}

std::vector<classical::ClassifiedRange> GrammarElementRanges (const std::vector<MeshPart> &parts)
{
	std::vector<classical::ClassifiedRange> ranges;
	ranges.reserve (parts.size ());
	for (std::size_t i = 0; i < parts.size (); ++i)
	{
		std::string key = ClassOf (parts[i], i);
		if (parts[i].faceCount > 0)
			ranges.push_back ({parts[i].firstFace, parts[i].faceCount, std::move (key)});
	}
	return ranges;
}

classical::MaterialPalette ColumnElementPalette ()
{
	return PaletteOf (kColumnClasses);
}

classical::MaterialPalette RoseElementPalette ()
{
	return PaletteOf (kRoseClasses);
}

classical::MaterialPalette GrammarElementPalette ()
{
	classical::MaterialPalette palette = classical::ElementPalette ();
	palette.merge (ColumnElementPalette ());
	palette.merge (RoseElementPalette ());
	return palette;
}

} // namespace cgarchi::shape_grammar
