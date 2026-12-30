#include <cgarchi/romanesque_stones.h>

#include <stdexcept>
#include <string>

#include <nlohmann/json.hpp>

namespace cgarchi
{
namespace romanesque
{

StoneBond ParseStoneBond (std::string_view text, const char *name)
{
	const auto refuse = [name] (const std::string &motif) { throw std::invalid_argument (std::string ("Table des pierres, ") + name + " : " + motif); };
	StoneBond bond;
	try
	{
		const nlohmann::json root = nlohmann::json::parse (text);
		if (root.at ("format") != "romanesque-stones/v1")
			refuse ("format inconnu");
		const nlohmann::json &source = root.at (name);
		bond.meters = source.at ("meters").get<double> ();
		bond.joint = source.at ("joint").get<double> () / 1e4;
		for (const nlohmann::json &row : source.at ("stones"))
		{
			if (row.size () != 7)
				refuse ("sept valeurs par pierre attendues");
			const auto length = [&row] (std::size_t i) { return row.at (i).get<double> () / 1e4; };
			bond.stones.push_back ({length (0), length (1), length (2), length (3), length (4), row.at (5).get<double> () / 1e3, row.at (6).get<int> ()});
		}
	}
	catch (const nlohmann::json::exception &e) { refuse (e.what ()); }
	const int count = static_cast<int> (bond.stones.size ());
	if (!(bond.meters > 0.0) || !(bond.joint > 0.0) || count == 0)
		refuse ("carreau, joint ou pierres manquants");
	for (int i = 0; i < count; ++i)
	{
		const Stone &s = bond.stones[static_cast<std::size_t> (i)];
		if (!(s.x1 - s.x0 > bond.joint) || !(s.y1 - s.y0 > bond.joint))
			refuse ("pierre plus petite que son joint");
		if (s.pair >= count || s.pair == i || (s.pair >= 0 && bond.stones[static_cast<std::size_t> (s.pair)].pair != i))
			refuse ("paire non reciproque");
	}
	return bond;
}

const StoneBond &BondOf (Matter matter)
{
	static const StoneBond rubble = ParseStoneBond (RomanesqueStonesJson (), "moellon"), cut = ParseStoneBond (RomanesqueStonesJson (), "pierre_taillee");
	if (matter != Matter::Rubble && matter != Matter::CutStone)
		throw std::invalid_argument ("Table des pierres : matiere sans appareil");
	return matter == Matter::Rubble ? rubble : cut;
}

} // namespace romanesque
} // namespace cgarchi
