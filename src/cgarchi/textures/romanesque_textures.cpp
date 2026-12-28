#include <cgarchi/textures/romanesque_textures.h>

namespace cgarchi
{

romanesque::MatterImages RomanesqueTextures ()
{
	using romanesque::Matter;
	using romanesque::MatterName;
	return {{MatterName (Matter::Rubble), RomanesqueRubblePng ()},
	        {MatterName (Matter::CutStone), RomanesqueCutStonePng ()},
	        {MatterName (Matter::Plaster), RomanesquePlasterPng ()},
	        {MatterName (Matter::Tile), RomanesqueTilePng ()},
	        {MatterName (Matter::Paving), RomanesquePavingPng ()},
	        {MatterName (Matter::Timber), RomanesqueTimberPng ()}};
}

void UseRomanesqueTextures ()
{
	romanesque::RegisterMatterImages (RomanesqueTextures ());
}

} // namespace cgarchi
