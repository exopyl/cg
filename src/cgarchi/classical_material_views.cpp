#include <cgarchi/classical_material_views.h>

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <memory>
#include <set>
#include <stdexcept>

#include <cgarchi/classical_monument_provenance.h>

#include "material.h"

namespace cgarchi
{
namespace classical
{

namespace
{
	// Rangs, dans leur axe, des valeurs d'une classe.
	using Ranks = std::set<std::size_t>;

	// Prefixe des cles d'un axe et noms de ses valeurs, par rang.
	struct Axis
	{
		std::string              prefix;
		std::vector<std::string> names;
	};

	// Derniere valeur de l'axe des sources : une cle consideree n'a aucune source.
	constexpr const char *kNoSourceName = "sans-source";

	// MT-1, du plus sur au moins sur.
	constexpr MonumentStatus kStatusOrder[] = {MonumentStatus::Measured,    MonumentStatus::Read,
	                                           MonumentStatus::Deduced,     MonumentStatus::Restitution,
	                                           MonumentStatus::Convention,  MonumentStatus::Missing};
	constexpr const char *kStatusNames[] = {"mesure", "lu", "deduit", "restitution", "convention", "manquant"};
	static_assert (std::size (kStatusOrder) == std::size (kStatusNames), "un nom par statut, dans l'ordre");

	Axis SourceAxis (const std::map<std::string, std::string> &sources)
	{
		Axis axis {"source:", {}};
		for (const auto &source : sources)
			axis.names.push_back (source.first);
		axis.names.emplace_back (kNoSourceName);
		return axis;
	}

	Axis StatusAxis ()
	{
		return {"statut:", {std::begin (kStatusNames), std::end (kStatusNames)}};
	}

	std::string ClassKey (const Axis &axis, const Ranks &ranks)
	{
		std::string key = axis.prefix;
		for (const std::size_t rank : ranks)
			key += (rank == *ranks.begin () ? "" : "+") + axis.names[rank];
		return key;
	}

	void AddSources (Ranks &ranks, const Axis &sources, const MonumentOrigin &origin)
	{
		const std::size_t noSource = sources.names.size () - 1;
		if (origin.sources.empty ())
			ranks.insert (noSource);
		const auto end = sources.names.begin () + static_cast<std::ptrdiff_t> (noSource);
		for (const std::string &source : origin.sources)
		{
			const auto name = std::find (sources.names.begin (), end, source);
			if (name == end)
				throw std::invalid_argument ("Provenance : source '" + source + "' absente de la table des sources");
			ranks.insert (static_cast<std::size_t> (std::distance (sources.names.begin (), name)));
		}
	}

	void AddStatus (Ranks &ranks, const MonumentOrigin &origin)
	{
		const auto status = std::find (std::begin (kStatusOrder), std::end (kStatusOrder), origin.status);
		if (status == std::end (kStatusOrder))
			throw std::invalid_argument ("Provenance : statut hors de l'enumeration");
		ranks.insert (static_cast<std::size_t> (std::distance (std::begin (kStatusOrder), status)));
	}

	// Par nombre de valeurs, puis dans l'ordre de l'axe.
	struct LegendOrder
	{
		bool operator() (const Ranks &a, const Ranks &b) const
		{
			return a.size () != b.size () ? a.size () < b.size () : a < b;
		}
	};

	struct Rgb
	{
		unsigned char r = 0, g = 0, b = 0;
	};

	// Couleurs sRGB : celles d'une meme vue sont distinctes deux a deux et du gris moyen (128, 128, 128) que
	// l'export GLB donne aux faces sans materiau.
	constexpr Rgb kSourceHues[] = {{126, 0, 0},    {241, 133, 0}, {20, 160, 140},  {255, 84, 153},
	                               {223, 20, 252}, {8, 179, 43},  {254, 61, 3},    {151, 159, 2},
	                               {20, 151, 235}, {132, 114, 253}, {70, 2, 82},   {23, 72, 0}};
	static_assert (std::size (kSourceHues) == kSourceHueCount, "une teinte par rang de source");
	constexpr Rgb kMultiSourceColor = {53, 58, 219};   // au niveau de la porteuse seulement
	constexpr Rgb kSourceSetColors[] = {{248, 208, 16}, {8, 72, 160},   {248, 48, 80},  {112, 255, 56},
	                                    {104, 16, 240}, {136, 0, 152},  {72, 48, 0},    {240, 16, 184},
	                                    {144, 104, 0},  {208, 255, 8},  {24, 88, 128},  {144, 16, 80},
	                                    {184, 255, 120}, {16, 32, 176}, {32, 40, 40},   {56, 0, 8}};
	static_assert (std::size (kSourceSetColors) == kSourceSetColorCount, "une couleur par rang d'ensemble");
	constexpr Rgb kNoSourceColor = {208, 208, 208};
	constexpr Rgb kStatusColors[] = {{0, 90, 50},    {80, 180, 60},  {50, 100, 210},
	                                 {150, 40, 170}, {245, 130, 30}, {200, 20, 30}};
	static_assert (std::size (kStatusColors) == std::size (kStatusOrder), "une couleur par statut, dans l'ordre");
	constexpr Rgb kStatusSetColors[] = {{248, 200, 9},   {86, 179, 252}, {251, 129, 132}, {88, 47, 0},
	                                    {202, 146, 225}, {84, 242, 246}, {137, 123, 0},   {7, 31, 81},
	                                    {85, 0, 37},     {227, 255, 197}, {255, 235, 247}, {9, 19, 7}};
	static_assert (std::size (kStatusSetColors) == kStatusSetColorCount, "une couleur par rang d'ensemble");

	MaterialFactory PlainColor (const Rgb &color)
	{
		return [color] { return std::make_unique<MaterialColor> (color.r, color.g, color.b); };
	}

	Rgb Lightened (const Rgb &color)
	{
		const auto half = [] (unsigned char c) { return static_cast<unsigned char> ((c + 255) / 2); };
		return {half (color.r), half (color.g), half (color.b)};
	}

	// Rangs de la classe `key`. Leve si ce n'est pas la cle canonique d'une classe de l'axe.
	Ranks RanksOfKey (const Axis &axis, const std::string &key)
	{
		Ranks ranks;
		std::string rest = key.compare (0, axis.prefix.size (), axis.prefix) == 0 ? key.substr (axis.prefix.size ()) : "";
		while (!rest.empty ())
		{
			const std::string name = rest.substr (0, rest.find ('+'));
			const auto found = std::find (axis.names.begin (), axis.names.end (), name);
			if (found != axis.names.end ())
				ranks.insert (static_cast<std::size_t> (std::distance (axis.names.begin (), found)));
			rest.erase (0, name.size () + 1);
		}
		if (ranks.empty () || ClassKey (axis, ranks) != key)
			throw std::invalid_argument ("Palette : '" + key + "' n'est pas une classe '" + axis.prefix + "' du document");
		return ranks;
	}
} // namespace

TempleProvenanceView::TempleProvenanceView (const MonumentData &data, ProvenanceAxis axis, ProvenanceLevel level)
    : m_data (data)
{
	const Axis names = axis == ProvenanceAxis::Source ? SourceAxis (data.sources) : StatusAxis ();
	const std::map<std::string, MonumentOrigin> origins = MonumentOrigins (data);
	std::set<Ranks, LegendOrder> classes;
	for (const ElementProvenance &entry : ElementProvenances (MonumentVariantOf (data)))
	{
		// Piece que le document ne decrit pas : ClassOf la refuse.
		if (!UnconsumedKeys (data, entry).empty ())
			continue;
		const std::vector<PeristyleSide> sides =
		    !entry.sides.empty () ? entry.sides
		                          : std::vector<PeristyleSide> {PeristyleSide::Front, PeristyleSide::Right,
		                                                        PeristyleSide::Back, PeristyleSide::Left};
		const ElementProvenance piece = ElementProvenanceOf (data, {entry.element, sides.front (), 0});
		const std::vector<std::string> keys =
		    level == ProvenanceLevel::Carrier ? std::vector<std::string> {piece.carrier} : piece.keys;
		Ranks ranks;
		for (const std::string &key : keys)
		{
			if (axis == ProvenanceAxis::Source)
				AddSources (ranks, names, origins.at (key));
			else
				AddStatus (ranks, origins.at (key));
		}
		for (const PeristyleSide side : sides)
			m_classOf[{entry.element, side}] = ClassKey (names, ranks);
		classes.insert (ranks);
	}
	for (const Ranks &ranks : classes)
		m_legend.push_back (ClassKey (names, ranks));
	std::stable_partition (m_legend.begin (), m_legend.end (),
	                       [] (const std::string &key) { return key != kNoSourceClass; });
}

std::string TempleProvenanceView::ClassOf (const TempleAddress &address) const
{
	const auto known = m_classOf.find ({address.element, address.side});
	if (known != m_classOf.end ())
		return known->second;
	static_cast<void> (ElementProvenanceOf (m_data, address));   // leve le refus de la piece
	throw std::invalid_argument ("Provenance : cote hors de l'enumeration");
}

std::vector<std::string> TempleProvenanceView::Classes () const
{
	return m_legend;
}

MaterialPalette SourcePalette (const std::map<std::string, std::string> &sources, const std::vector<std::string> &classes,
                               ProvenanceLevel level)
{
	if (sources.size () > kSourceHueCount)
		throw std::invalid_argument ("Palette : " + std::to_string (sources.size ()) + " sources pour " +
		                             std::to_string (kSourceHueCount) + " teintes");
	for (const auto &source : sources)
		if (source.first.empty () || source.first == kNoSourceName || source.first.find ('+') != std::string::npos)
			throw std::invalid_argument ("Palette : identifiant de source '" + source.first + "' refuse");
	const Axis axis = SourceAxis (sources);
	const std::size_t noSource = sources.size ();
	MaterialPalette palette;
	palette[ClassKey (axis, {noSource})] = PlainColor (kNoSourceColor);
	for (std::size_t rank = 0; rank < noSource; ++rank)
		palette[ClassKey (axis, {rank})] = PlainColor (kSourceHues[rank]);
	std::size_t sets = 0;
	for (const std::string &key : classes)
	{
		const Ranks ranks = RanksOfKey (axis, key);
		if (palette.count (key) > 0)
			continue;
		if (ranks.size () == 2 && ranks.count (noSource) > 0)
			palette[key] = PlainColor (Lightened (kSourceHues[*ranks.begin ()]));
		else if (level == ProvenanceLevel::Carrier)
			palette[key] = PlainColor (kMultiSourceColor);
		else if (sets == kSourceSetColorCount)
			throw std::invalid_argument ("Palette : plus de " + std::to_string (kSourceSetColorCount) +
			                             " ensembles de plusieurs sources");
		else
			palette[key] = PlainColor (kSourceSetColors[sets++]);
	}
	return palette;
}

MaterialPalette StatusPalette (const std::vector<std::string> &classes)
{
	const Axis axis = StatusAxis ();
	MaterialPalette palette;
	for (std::size_t rank = 0; rank < axis.names.size (); ++rank)
		palette[ClassKey (axis, {rank})] = PlainColor (kStatusColors[rank]);
	std::size_t sets = 0;
	for (const std::string &key : classes)
	{
		static_cast<void> (RanksOfKey (axis, key));   // refuse une cle etrangere a l'axe
		if (palette.count (key) > 0)
			continue;
		if (sets == kStatusSetColorCount)
			throw std::invalid_argument ("Palette : plus de " + std::to_string (kStatusSetColorCount) +
			                             " ensembles de plusieurs statuts");
		palette[key] = PlainColor (kStatusSetColors[sets++]);
	}
	return palette;
}

} // namespace classical
} // namespace cgarchi
