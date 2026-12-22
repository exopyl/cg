#include <cgarchi/classical_matter_view.h>

#include <memory>
#include <stdexcept>
#include <utility>

#include "material_pbr.h"

namespace cgarchi
{
namespace classical
{

namespace
{
	// Rugosite : convention, sans source. Marbres dresses, calcaire coquillier brut.
	struct Stone
	{
		const char *key;
		float       roughness;
	};
	constexpr Stone kStones[] = {{kPentelicMarble, 0.6f}, {kParianMarble, 0.6f}, {kPiraeusStone, 0.9f}};

	[[noreturn]] void Refuse (const std::string &reason) { throw std::invalid_argument ("Matiere : " + reason); }

	// Sans le prefixe "matiere:".
	std::string ImageName (const std::string &key) { return key.substr (key.find (':') + 1); }
} // namespace

MatterView::MatterView (const MonumentData &data)
{
	if (data.monument != "temple-parthenon")
		Refuse ("aucune matiere sourcee pour '" + data.monument + "'");
	// Rang 0 pour le stylobate, puis un rang par degre de haut en bas, comme les
	// adresses KrepisStep : le dernier est l'euthynteria.
	m_euthynteria = static_cast<int> (MonumentKrepisSettings (data).lowerSteps.size ());
}

std::string MatterView::ClassOf (const TempleAddress &address) const
{
	using E = TempleElement;
	// Sans `default` : le compilateur signale un element ajoute a l'enumeration.
	switch (address.element)
	{
	case E::KrepisStep:
		return address.index == m_euthynteria ? kPiraeusStone : kPentelicMarble;

	case E::RoofLayer:
	case E::CoverTile:
		return kParianMarble;

	case E::Column:
	case E::Entablature:
	case E::Triglyph:
	case E::Regula:
	case E::Mutule:
	case E::RakingCornice:
	case E::Roof:
	case E::LongWall:
	case E::CrossWall:
	case E::Anta:
	case E::PorchArchitrave:
	case E::PorchColumn:
	case E::CeilingBeam:
	case E::CeilingSlab:
	case E::CellaStep:
	case E::PorchArchitraveReturn:
	case E::CellaWallArchitrave:
	case E::CellaFrieze:
	case E::CellaFriezeReturn:
	case E::CellaThranos:
	case E::CellaThranosReturn:
	case E::ColonnadeLowerArchitrave:
	case E::ColonnadeUpperArchitrave:
	case E::ColonnadeThranos:
	case E::ColonnadeLowerColumn:
	case E::ColonnadeUpperColumn:
	case E::CellaRaisedCrossWall:
	case E::CeilingBlock:
	case E::PorchCeilingBeam:
	case E::PorchCeilingHalfBeam:
	case E::PorchCeilingSlab:
	case E::Sima:
	case E::EavesBand:
	case E::Antefix:
		return kPentelicMarble;

	// Pieces de l'Hephaisteion.
	case E::Toichobate:
	case E::NaosFloor:
	case E::Threshold:
	case E::PorchFrieze:
	case E::InteriorCourse:
	case E::InteriorLowerEpistyle:
	case E::InteriorUpperEpistyle:
	case E::InteriorCornice:
	case E::InteriorLowerColumn:
	case E::InteriorUpperColumn:
	case E::EpicranitisCourse:
	case E::EpicranitisPorchCourse:
	case E::EpicranitisCrossCourse:
	case E::PorchCrown:
	case E::CrownMoulding:
	case E::ExtensionArchitrave:
	case E::ExtensionFrieze:
	case E::ExtensionCrown:
	case E::ExtensionMoulding:
	case E::PorchCornice:
	case E::PorchBand:
		break;
	}
	Refuse ("element " + std::to_string (static_cast<int> (address.element)) + " sans matiere au Parthenon");
}

std::vector<std::string> MatterView::Classes () const
{
	std::vector<std::string> classes;
	for (const Stone &stone : kStones)
		classes.emplace_back (stone.key);
	return classes;
}

MaterialPalette MatterPalette (const std::map<std::string, std::string_view> &images)
{
	MaterialPalette palette;
	for (const Stone &stone : kStones)
	{
		const auto image = images.find (stone.key);
		if (image == images.end ())
			Refuse ("classe '" + std::string (stone.key) + "' sans image");
		const std::string_view bytes = image->second;
		if (cgpbr::encodedImageMimeType (std::string (bytes.substr (0, 64))) == nullptr)
			Refuse ("image de '" + std::string (stone.key) + "' ni PNG ni JPEG");
		palette[stone.key] = [stone, bytes] {
			cgpbr::TextureRef map;
			map.name = ImageName (stone.key);
			map.colorSpace = cgpbr::ColorSpace::srgb;
			map.encoded = std::make_shared<const std::string> (bytes);
			auto material = std::make_unique<MaterialPbr> ();
			material->EditFactors ().metallic = 0.0f;
			material->EditFactors ().roughness = stone.roughness;
			material->SetDoubleSided (true);
			material->SetMap (cgpbr::MapSlot::base_color, std::move (map));
			return material;
		};
	}
	return palette;
}

} // namespace classical
} // namespace cgarchi
