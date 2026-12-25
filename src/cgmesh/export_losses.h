#pragma once
#include <string>
#include <vector>

#include "material_pbr.h"
#include "mesh.h"

// Ce qu'un maillage porte et qu'un format simple (OBJ, STL) n'ecrit pas. Interne a
// cgmesh ; le compte rendu lui-meme est dans export_report.h.
namespace export_losses {

// Materiaux qu'au moins une face emploie : les autres ne changent rien a l'image, leurs
// pertes ne se signalent pas.
inline std::vector<bool> usedMaterials (const Mesh& mesh)
{
	std::vector<bool> used (mesh.GetNMaterials(), false);
	for (unsigned int i = 0; i < mesh.GetNFaces(); ++i) {
		const auto face = mesh.FaceAt (i);
		const unsigned int id = face ? (unsigned int)face->GetMaterialId() : MATERIAL_NONE;
		if (id < used.size())
			used[id] = true;
	}
	return used;
}

// "#NoName#" : nom que Mesh::Init donne a un maillage jamais nomme.
inline bool hasOwnName (const Mesh& mesh)
{
	return !mesh.GetName().empty() && mesh.GetName() != "#NoName#";
}

// Mesh::InitVertices donne a tout maillage le gris 0,5 : seul un ecart est une peinture.
inline bool isPainted (const Mesh& mesh)
{
	for (const float c : mesh.GetVertexColors())
		if (c != 0.5f)
			return true;
	return false;
}

inline bool hasAnyMap (const Material* material)
{
	if (const MaterialPbr* pbr = dynamic_cast<const MaterialPbr*> (material)) {
		for (unsigned int i = 0; i < (unsigned int)cgpbr::MapSlot::count; ++i) {
			const cgpbr::TextureRef& map = pbr->GetMap ((cgpbr::MapSlot)i);
			if (map.image || map.encoded)
				return true;
		}
		return false;
	}
	const MaterialTexture* texture = dynamic_cast<const MaterialTexture*> (material);
	return texture != nullptr
		&& (texture->GetImage() != nullptr || !texture->GetFilename().empty() || texture->HasReflectionMap());
}

} // namespace export_losses
