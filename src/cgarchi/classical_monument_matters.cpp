#include <cgarchi/classical_monument_matters.h>

#include <stdexcept>

namespace cgarchi
{
namespace classical
{

namespace
{
	[[noreturn]] void Refuse (const std::string &reason) { throw std::invalid_argument ("Matiere : " + reason); }

	[[noreturn]] void RefuseElement (TempleElement element, const char *monument)
	{
		Refuse ("element " + std::to_string (static_cast<int> (element)) + " sans matiere " + monument);
	}

	PlainMatter ParthenonMatter (const std::string &key)
	{
		if (key == kPentelicMarble)
			return PlainMatter::PentelicMarble;
		if (key == kParianMarble)
			return PlainMatter::ParianMarble;
		if (key == kPiraeusStone)
			return PlainMatter::PiraeusStone;
		throw std::logic_error ("classe de MatterView sans couleur unie : " + key);
	}

	// Degres exclus : leur matiere depend du rang.
	PlainMatter HephaisteionMatter (TempleElement element)
	{
		using E = TempleElement;
		// Sans `default` : le compilateur signale un element ajoute a l'enumeration.
		switch (element)
		{
		case E::PorchFrieze:
		case E::ExtensionFrieze:
			return PlainMatter::ParianMarble;

		case E::KrepisStep:
		case E::Column:
		case E::Entablature:
		case E::Triglyph:
		case E::Regula:
		case E::Mutule:
		case E::RakingCornice:
		case E::Roof:
		case E::Toichobate:
		case E::NaosFloor:
		case E::LongWall:
		case E::CrossWall:
		case E::Threshold:
		case E::Anta:
		case E::PorchArchitrave:
		case E::PorchColumn:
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
		case E::ExtensionCrown:
		case E::ExtensionMoulding:
		case E::CeilingBeam:
		case E::PorchCornice:
		case E::PorchBand:
		case E::CeilingSlab:
			return PlainMatter::PentelicMarble;

		// Pieces du Parthenon.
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
		case E::RoofLayer:
		case E::CoverTile:
		case E::EavesBand:
		case E::Antefix:
			break;
		}
		RefuseElement (element, "a l'Hephaisteion");
	}
} // namespace

MonumentMatterView::MonumentMatterView (const MonumentData &data)
{
	if (data.monument == "temple-parthenon")
	{
		m_monument = Monument::Parthenon;
		m_parthenon.emplace (data);
	}
	else if (data.monument == "temple-hephaistos")
		m_monument = Monument::Hephaisteion;
	else if (data.monument == "temple-ares")
		m_monument = Monument::Ares;
	else
		Refuse ("aucune matiere pour '" + data.monument + "'");
	// Rang 0 pour le stylobate, puis un rang par degre de haut en bas.
	m_euthynteria = static_cast<int> (MonumentKrepisSettings (data).lowerSteps.size ());
}

PlainMatter MonumentMatterView::MatterOf (const TempleAddress &address) const
{
	const bool step = address.element == TempleElement::KrepisStep;
	switch (m_monument)
	{
	case Monument::Parthenon:
		return ParthenonMatter (m_parthenon->ClassOf (address));
	case Monument::Hephaisteion:
		return step && address.index >= m_euthynteria - 1 ? PlainMatter::Poros : HephaisteionMatter (address.element);
	case Monument::Ares:
		if (!step)
			RefuseElement (address.element, "au temple d'Ares");
		return PlainMatter::PentelicMarble;
	}
	throw std::logic_error ("monument hors de l'enumeration");
}

std::string MonumentMatterView::ClassOf (const TempleAddress &address) const
{
	return PlainMatterName (MatterOf (address));
}

std::vector<std::string> MonumentMatterView::Classes () const
{
	std::vector<PlainMatter> matters = {PlainMatter::PentelicMarble};
	if (m_monument != Monument::Ares)
		matters.push_back (PlainMatter::ParianMarble);
	if (m_monument == Monument::Parthenon)
		matters.push_back (PlainMatter::PiraeusStone);
	if (m_monument == Monument::Hephaisteion)
		matters.push_back (PlainMatter::Poros);
	std::vector<std::string> names;
	for (const PlainMatter matter : matters)
		names.emplace_back (PlainMatterName (matter));
	return names;
}

} // namespace classical
} // namespace cgarchi
