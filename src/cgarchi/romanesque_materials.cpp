#include <cgarchi/romanesque_materials.h>

#include <memory>
#include <stdexcept>

#include "material.h"

namespace cgarchi
{
namespace romanesque
{

namespace
{

struct MatterEntry
{
	Matter        matter;
	const char   *name;
	unsigned char r, g, b;   // sRGB
};

constexpr MatterEntry kEntries[] = {
	{Matter::CutStone, "pierre_taillee", 214, 197, 160},
	{Matter::Rubble, "moellon", 166, 148, 124},
	{Matter::Plaster, "enduit", 243, 234, 210},
	{Matter::Tile, "tuile", 178, 94, 64},
	{Matter::Paving, "dallage", 156, 156, 152},
};

} // namespace

const char *MatterName (Matter matter)
{
	for (const MatterEntry &e : kEntries)
		if (e.matter == matter)
			return e.name;
	throw std::invalid_argument ("matiere hors de l'enumeration");
}

std::optional<Matter> MatterNamed (const std::string &name)
{
	for (const MatterEntry &e : kEntries)
		if (name == e.name)
			return e.matter;
	return std::nullopt;
}

classical::MaterialPalette MatterPalette ()
{
	classical::MaterialPalette palette;
	for (const MatterEntry &e : kEntries)
		palette[e.name] = [e] { return std::make_unique<MaterialColor> (e.r, e.g, e.b); };
	return palette;
}

} // namespace romanesque
} // namespace cgarchi
