#pragma once

// Pierres que dessinent les images `moellon` et `pierre_taillee` de l'architecture romane, pour
// leur donner une geometrie (romanesque_stone_relief.h). La table et les images sortent du meme
// script, tools/make_romanesque_textures.py, qui controle leur calage.

#include <string_view>
#include <vector>

#include <cgarchi/romanesque_materials.h>   // Matter

namespace cgarchi
{
namespace romanesque
{

// Case d'une pierre dans le carreau, joints compris, en metres : x vers la droite de l'image, y vers le bas.
struct Stone
{
	double x0 = 0.0, x1 = 0.0, y0 = 0.0, y1 = 0.0;   // x1 peut depasser le carreau
	double radius = 0.0;                             // des angles
	double draw = 0.0;                               // tirage de sa teinte, dans [-0.5, 0.5]
	int    pair = -1;                                // rang de l'autre moitie d'un moellon refendu, ou -1
};

// Appareil : ses pierres pavent un carreau de cote `meters`, qui se repete.
struct StoneBond
{
	double             meters = 0.0;
	double             joint = 0.0;   // largeur dans l'image
	std::vector<Stone> stones;
};

// Appareil de Matter::Rubble ou de Matter::CutStone ; std::invalid_argument pour une autre matiere.
const StoneBond &BondOf (Matter matter);

// Texte de data/romanesque_stones.json, embarque a la construction.
std::string_view RomanesqueStonesJson ();

// Appareil nomme `name` d'un document "romanesque-stones/v1". Leve std::invalid_argument s'il est mal forme.
StoneBond ParseStoneBond (std::string_view json, const char *name);

} // namespace romanesque
} // namespace cgarchi
