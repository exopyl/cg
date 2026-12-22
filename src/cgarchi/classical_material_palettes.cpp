#include <cgarchi/classical_material_palettes.h>

#include <algorithm>
#include <stdexcept>
#include <utility>
#include <vector>

#include "mesh.h"

namespace cgarchi
{
namespace classical
{

namespace
{

[[noreturn]] void Fail (const std::string &message)
{
	throw std::invalid_argument ("Materiaux : " + message);
}

std::string RangeText (const ClassifiedRange &range)
{
	return "la plage de la classe '" + range.key + "' (premiere face " + std::to_string (range.firstFace) + ", " +
	       std::to_string (range.faceCount) + " faces)";
}

// `ranges` : plages non vides, contenues dans le maillage.
void RequireDisjoint (std::vector<const ClassifiedRange *> ranges)
{
	std::sort (ranges.begin (), ranges.end (),
	           [] (const ClassifiedRange *a, const ClassifiedRange *b) { return a->firstFace < b->firstFace; });
	for (std::size_t i = 1; i < ranges.size (); ++i)
		if (ranges[i]->firstFace - ranges[i - 1]->firstFace < ranges[i - 1]->faceCount)
			Fail (RangeText (*ranges[i]) + " recouvre " + RangeText (*ranges[i - 1]));
}

std::unique_ptr<Material> MakeClassMaterial (const std::string &key, const MaterialFactory &factory)
{
	std::unique_ptr<Material> material = factory ? factory () : nullptr;
	if (!material)
		Fail ("la palette ne fabrique aucun materiau pour la classe '" + key + "'");
	material->SetName (key);
	return material;
}

} // namespace

void ApplyClassMaterials (Mesh &mesh, const ClassifiedRange *ranges, std::size_t count, const MaterialPalette &palette)
{
	const unsigned faceCount = mesh.GetNFaces ();
	const unsigned firstId = mesh.GetNMaterials ();

	// Controles et fabriques d'abord : le maillage n'est pas touche avant les
	// boucles d'ecriture, ou seul le premier SetMaterial peut encore lever.
	std::vector<const ClassifiedRange *> filled;      // plages non vides, dans l'ordre recu
	std::vector<unsigned>                filledIds;   // id de materiau de chacune
	std::map<std::string, unsigned>      idOfClass;
	std::vector<std::unique_ptr<Material>> materials;
	for (std::size_t i = 0; i < count; ++i)
	{
		const ClassifiedRange &range = ranges[i];
		if (range.firstFace > faceCount || range.faceCount > faceCount - range.firstFace)
			Fail (RangeText (range) + " sort du maillage, de " + std::to_string (faceCount) + " faces");
		const auto entry = palette.find (range.key);
		if (entry == palette.end ())
			Fail ("la classe '" + range.key + "' est absente de la palette");
		if (range.faceCount == 0)
			continue;
		const auto [known, isNew] = idOfClass.try_emplace (range.key, firstId + static_cast<unsigned> (materials.size ()));
		if (isNew)
		{
			if (mesh.GetMaterialId (range.key) >= 0)
				Fail ("le maillage a deja un materiau nomme '" + range.key + "'");
			materials.push_back (MakeClassMaterial (range.key, entry->second));
		}
		filled.push_back (&range);
		filledIds.push_back (known->second);
	}
	RequireDisjoint (filled);

	// Du dernier id au premier : seul le premier SetMaterial agrandit le tableau
	// des materiaux. S'il leve, le maillage est inchange ; les suivants n'allouent
	// pas. La possession n'est cedee qu'une fois le materiau range.
	for (std::size_t m = materials.size (); m-- > 0;)
	{
		mesh.SetMaterial (firstId + static_cast<unsigned> (m), materials[m].get ());
		static_cast<void> (materials[m].release ());
	}
	for (std::size_t i = 0; i < filled.size (); ++i)
		for (unsigned f = 0; f < filled[i]->faceCount; ++f)
			mesh.SetFaceMaterialId (filled[i]->firstFace + f, filledIds[i]);
}

} // namespace classical
} // namespace cgarchi
