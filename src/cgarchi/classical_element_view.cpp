#include <cgarchi/classical_element_view.h>

#include <cstddef>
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
	// Ordre de la legende.
	enum class Group
	{
		Krepis, Column, Wall, Entablature, Triglyph, RegulaMutule, InnerArchitrave, CellaFrieze, Crown, Ceiling, Pediment,
		Roofing
	};

	// Couleurs sRGB, distinctes deux a deux et du gris moyen (128, 128, 128) que
	// l'export GLB donne aux faces sans materiau.
	struct GroupEntry
	{
		const char   *key;
		unsigned char r, g, b;
	};
	constexpr GroupEntry kGroups[] = {
		{"element:krepis", 168, 112, 16},
		{"element:colonne", 40, 152, 248},
		{"element:murs-antes", 160, 255, 152},
		{"element:entablement", 248, 232, 32},
		{"element:triglyphe", 248, 32, 40},
		{"element:regula-mutule", 8, 240, 255},
		{"element:architraves-interieures", 192, 88, 208},
		{"element:frise-cella", 24, 255, 0},
		{"element:thranos-couronnements", 112, 0, 32},
		{"element:plafonds", 16, 56, 255},
		{"element:fronton", 24, 88, 0},
		{"element:couverture", 24, 8, 72},
	};
	static_assert (std::size (kGroups) == static_cast<std::size_t> (Group::Roofing) + 1, "une entree par groupe, dans l'ordre");

	// Sans `default` : le compilateur signale un element ajoute a l'enumeration.
	Group GroupOf (TempleElement element)
	{
		using E = TempleElement;
		switch (element)
		{
		case E::KrepisStep:
		case E::Toichobate:
		case E::NaosFloor:
		case E::CellaStep:
			return Group::Krepis;

		case E::Column:
		case E::PorchColumn:
		case E::InteriorLowerColumn:
		case E::InteriorUpperColumn:
		case E::ColonnadeLowerColumn:
		case E::ColonnadeUpperColumn:
			return Group::Column;

		case E::LongWall:
		case E::CrossWall:
		case E::Threshold:
		case E::Anta:
		case E::CellaRaisedCrossWall:
			return Group::Wall;

		case E::Entablature:
			return Group::Entablature;

		case E::Triglyph:
			return Group::Triglyph;

		case E::Regula:
		case E::Mutule:
			return Group::RegulaMutule;

		case E::PorchArchitrave:
		case E::PorchArchitraveReturn:
		case E::InteriorLowerEpistyle:
		case E::InteriorUpperEpistyle:
		case E::ExtensionArchitrave:
		case E::CellaWallArchitrave:
		case E::ColonnadeLowerArchitrave:
		case E::ColonnadeUpperArchitrave:
			return Group::InnerArchitrave;

		case E::PorchFrieze:
		case E::ExtensionFrieze:
		case E::CellaFrieze:
		case E::CellaFriezeReturn:
			return Group::CellaFrieze;

		case E::InteriorCourse:
		case E::InteriorCornice:
		case E::EpicranitisCourse:
		case E::EpicranitisPorchCourse:
		case E::EpicranitisCrossCourse:
		case E::PorchCrown:
		case E::CrownMoulding:
		case E::ExtensionCrown:
		case E::ExtensionMoulding:
		case E::PorchCornice:
		case E::PorchBand:
		case E::CellaThranos:
		case E::CellaThranosReturn:
		case E::ColonnadeThranos:
			return Group::Crown;

		case E::CeilingBeam:
		case E::CeilingSlab:
		case E::CeilingBlock:
		case E::PorchCeilingBeam:
		case E::PorchCeilingHalfBeam:
		case E::PorchCeilingSlab:
			return Group::Ceiling;

		case E::RakingCornice:
		case E::Roof:
			return Group::Pediment;

		case E::Sima:
		case E::RoofLayer:
		case E::CoverTile:
		case E::EavesBand:
		case E::Antefix:
			return Group::Roofing;
		}
		throw std::invalid_argument ("Element : element " + std::to_string (static_cast<int> (element)) +
		                             " hors de l'enumeration");
	}
} // namespace

std::string ElementView::ClassOf (const TempleAddress &address) const
{
	return kGroups[static_cast<std::size_t> (GroupOf (address.element))].key;
}

std::vector<std::string> ElementView::Classes () const
{
	std::vector<std::string> classes;
	for (const GroupEntry &group : kGroups)
		classes.emplace_back (group.key);
	return classes;
}

MaterialPalette ElementPalette ()
{
	MaterialPalette palette;
	for (const GroupEntry &group : kGroups)
		palette[group.key] = [group] { return std::make_unique<MaterialColor> (group.r, group.g, group.b); };
	return palette;
}

} // namespace classical
} // namespace cgarchi
