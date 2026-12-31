#include <cgarchi/romanesque_materials.h>

#include <memory>
#include <stdexcept>
#include <utility>

#include "material.h"
#include "material_pbr.h"
#include "mesh.h"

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
	double        tile;      // m
	float         roughness;
	bool          image;
	unsigned char opacity = 255;   // alpha de la couleur unie
	const char   *label = nullptr;
};

constexpr MatterEntry kEntries[] = {
	{Matter::CutStone, "pierre_taillee", 214, 197, 160, 2.4, 0.85f, true, 255, "Pierre taill\xC3\xA9" "e"},
	{Matter::Rubble, "moellon", 166, 148, 124, 3.0, 0.95f, true, 255, "Moellon"},
	{Matter::Plaster, "enduit", 243, 234, 210, 2.4, 0.9f, true, 255, "Enduit"},
	{Matter::Tile, "tuile", 178, 94, 64, 2.0, 0.85f, true, 255, "Tuile"},
	{Matter::Paving, "dallage", 156, 156, 152, 3.0, 0.8f, true, 255, "Dallage"},
	{Matter::Timber, "bois", 140, 104, 68, 1.6, 0.85f, true, 255, "Bois"},
	{Matter::Glass, "verre", 186, 205, 196, 1.0, 0.2f, false, 102, "Verre"},
	{Matter::Iron, "fer", 62, 60, 60, 1.0, 0.6f, false, 255, "Fer"},
	{Matter::Bronze, "bronze", 134, 108, 58, 1.0, 0.45f, false, 255, "Bronze"},
	{Matter::Slate, "ardoise", 88, 98, 112, 1.0, 0.7f, false, 255, "Ardoise"},
};

using EncodedImages = std::map<std::string, std::shared_ptr<const std::string>>;

// Materiau a image encodee qui porte le nom d'une matiere.
bool IsTexturedMatter (const Material *material)
{
	const auto *pbr = dynamic_cast<const MaterialPbr *> (material);
	if (pbr == nullptr || !pbr->GetMap (cgpbr::MapSlot::base_color).encoded)
		return false;
	for (const MatterEntry &e : kEntries)
		if (pbr->GetName () == e.name)
			return true;
	return false;
}

EncodedImages &RegisteredImages ()
{
	static EncodedImages images;
	return images;
}

} // namespace

const char *MatterName (Matter matter)
{
	for (const MatterEntry &e : kEntries)
		if (e.matter == matter)
			return e.name;
	throw std::invalid_argument ("matiere hors de l'enumeration");
}

const char *MatterLabel (Matter matter)
{
	for (const MatterEntry &e : kEntries)
		if (e.matter == matter)
			return e.label;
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
		palette[e.name] = [e] { return std::make_unique<MaterialColor> (e.r, e.g, e.b, e.opacity); };
	return palette;
}

bool MatterHasImage (Matter matter)
{
	for (const MatterEntry &e : kEntries)
		if (e.matter == matter)
			return e.image;
	throw std::invalid_argument ("matiere hors de l'enumeration");
}

double MatterTileMeters (Matter matter)
{
	for (const MatterEntry &e : kEntries)
		if (e.matter == matter)
			return e.tile;
	throw std::invalid_argument ("matiere hors de l'enumeration");
}

void RegisterMatterImages (const MatterImages &images)
{
	EncodedImages encoded;
	if (!images.empty ())
		for (const MatterEntry &e : kEntries)
		{
			if (!e.image)
				continue;
			const auto image = images.find (e.name);
			if (image == images.end ())
				throw std::invalid_argument (std::string ("Matieres : '") + e.name + "' sans image");
			auto bytes = std::make_shared<const std::string> (image->second);
			if (cgpbr::encodedImageMimeType (*bytes) == nullptr)
				throw std::invalid_argument (std::string ("Matieres : image de '") + e.name + "' ni PNG ni JPEG");
			encoded[e.name] = std::move (bytes);
		}
	RegisteredImages () = std::move (encoded);
}

bool HasMatterImages ()
{
	return !RegisteredImages ().empty ();
}

classical::MaterialPalette TexturedMatterPalette ()
{
	if (!HasMatterImages ())
		return MatterPalette ();
	classical::MaterialPalette palette = MatterPalette ();
	for (const MatterEntry &e : kEntries)
	{
		if (!e.image)
			continue;
		palette[e.name] = [e, bytes = RegisteredImages ().at (e.name)] {
			cgpbr::TextureRef map;
			map.name = e.name;
			map.colorSpace = cgpbr::ColorSpace::srgb;
			map.encoded = bytes;
			auto material = std::make_unique<MaterialPbr> ();
			material->EditFactors ().metallic = 0.0f;
			material->EditFactors ().roughness = e.roughness;
			material->SetDoubleSided (true);
			material->SetMap (cgpbr::MapSlot::base_color, std::move (map));
			return material;
		};
	}
	return palette;
}

bool HasTexturedMatters (const Mesh &mesh)
{
	for (unsigned id = 0; id < mesh.GetNMaterials (); ++id)
		if (IsTexturedMatter (mesh.GetMaterial (id)))
			return true;
	return false;
}

unsigned FlattenTexturedMatters (Mesh &mesh)
{
	unsigned count = 0;
	const classical::MaterialPalette plain = MatterPalette ();
	for (unsigned id = 0; id < mesh.GetNMaterials (); ++id)
	{
		if (!IsTexturedMatter (mesh.GetMaterial (id)))
			continue;
		const std::string name = mesh.GetMaterial (id)->GetName ();
		std::unique_ptr<Material> material = plain.at (name) ();
		material->SetName (name);
		mesh.SetMaterial (id, material.release ());
		++count;
	}
	return count;
}

} // namespace romanesque
} // namespace cgarchi
