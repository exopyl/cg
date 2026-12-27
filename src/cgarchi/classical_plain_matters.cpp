#include <cgarchi/classical_plain_matters.h>

#include <iterator>
#include <memory>
#include <stdexcept>

#include "material.h"

namespace cgarchi
{
namespace classical
{

namespace
{

struct MatterEntry
{
	PlainMatter   matter;
	const char   *name;
	unsigned char r, g, b;   // sRGB
};

// pierre_taillee, enduit, tuile et dallage : teintes de romanesque_materials.cpp.
constexpr MatterEntry kEntries[] = {
	{PlainMatter::PentelicMarble, "marbre_pentelique", 236, 227, 205},
	{PlainMatter::ParianMarble, "marbre_paros", 188, 202, 214},
	{PlainMatter::PiraeusStone, "pierre_piree", 190, 152, 96},
	{PlainMatter::Poros, "poros", 146, 126, 104},
	{PlainMatter::Marble, "marbre", 226, 231, 236},
	{PlainMatter::CutStone, "pierre_taillee", 214, 197, 160},
	{PlainMatter::Plaster, "enduit", 243, 234, 210},
	{PlainMatter::Tile, "tuile", 178, 94, 64},
	{PlainMatter::Paving, "dallage", 156, 156, 152},
};
static_assert (std::size (kEntries) == kPlainMatters.size (), "une entree par matiere");

} // namespace

const char *PlainMatterName (PlainMatter matter)
{
	for (const MatterEntry &e : kEntries)
		if (e.matter == matter)
			return e.name;
	throw std::invalid_argument ("matiere hors de l'enumeration");
}

MaterialPalette PlainMatterPalette ()
{
	MaterialPalette palette;
	for (const MatterEntry &e : kEntries)
		palette[e.name] = [e] { return std::make_unique<MaterialColor> (e.r, e.g, e.b); };
	return palette;
}

} // namespace classical
} // namespace cgarchi
