#include <cgarchi/textures/stone_textures.h>

#include <cgarchi/classical_matter_view.h>

namespace cgarchi
{

std::map<std::string, std::string_view> StoneTextures ()
{
	return {{classical::kPentelicMarble, PentelicMarblePng ()},
	        {classical::kParianMarble, ParianMarblePng ()},
	        {classical::kPiraeusStone, PiraeusStonePng ()}};
}

} // namespace cgarchi
