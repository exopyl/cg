#include <cgarchi/classical_monument_provenance.h>

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <utility>

namespace cgarchi
{
namespace classical
{

namespace
{
	using Keys = std::vector<std::string>;

	Keys Concat (Keys a, const Keys &b)
	{
		a.insert (a.end (), b.begin (), b.end ());
		return a;
	}

	bool Contains (const Keys &keys, const std::string &key)
	{
		return std::find (keys.begin (), keys.end (), key) != keys.end ();
	}

	// Colonne du peristyle dont une colonne interieure est tiree. Hors du jeu :
	// cornerLowerDiameter (la colonne courante seule sert de modele) et
	// grooveDepth (la rainure est recalculee sur le nouveau fut, GD3d).
	Keys InheritedColumnKeys ()
	{
		return {"columns.lowerDiameter", "columns.upperDiameter", "columns.height", "columns.fluteCount",
		        "columns.fluteDepth", "columns.entasisSagitta", "columns.entasisHeight", "columns.abacusHeight",
		        "columns.abacusHalfWidth", "columns.echinusHeight", "columns.echinusJunctionDepth",
		        "columns.echinusJunctionRetreat", "columns.echinusTopRetreat", "columns.echinusLipRadius",
		        "columns.annuletCount", "columns.annuletsHeight", "columns.annuletsTopRetreat",
		        "columns.annuletsBottomRetreat", "columns.hypotrachelionHeight", "columns.grooveHeight"};
	}

	// Colonne d'un porche ou d'un etage de la colonnade : MonumentProstyleColumn.
	Keys ScaledColumnKeys (const std::string &column)
	{
		return {column + ".lowerDiameter", column + ".upperDiameter", column + ".height",
		        column + ".capitalHeight", column + ".abacus", column + ".fluteCount"};
	}

	// Largeur hors tout de la cella entre les faces exterieures des antes : poutre
	// de facade d'un porche, et la frise et le thranos poses sur elle.
	Keys FacadeLengthKeys ()
	{
		return {"cellaPlan.sideWallSpan", "cellaPlan.sideWallThickness", "cellaPlan.antae.outerProjection"};
	}

	// Largeur d'une ante, d'une face a l'autre : l'ante, les retours, et la frise et
	// le thranos poses sur eux.
	Keys AntaWidthKeys ()
	{
		return {"cellaPlan.antae.innerProjection", "cellaPlan.antae.outerProjection", "cellaPlan.sideWallThickness"};
	}

	std::vector<ElementProvenance> ExteriorProvenances ()
	{
		using E = TempleElement;
		using P = MonumentPart;
		return {
			{E::KrepisStep, P::Krepis, {}, "krepis.stylobateHeight",
			 {"krepis.stylobateWidth", "krepis.stylobateLength", "krepis.stylobateHeight", "krepis.secondStepHeight",
			  "krepis.thirdStepHeight", "krepis.secondStepTread", "krepis.thirdStepTread", "krepis.euthynteriaHeight",
			  "krepis.euthynteriaTread"}},
			{E::Column, P::Columns, {}, "columns.lowerDiameter",
			 Concat (InheritedColumnKeys (), {"columns.cornerLowerDiameter"}), {"columns.grooveDepth"}, {}},
			// Face interieure : innerFace, ou, sans elle, le nu du pied de l'architrave (EN1).
			{E::Entablature, P::Entablature, {}, "entablature.friezeHeight",
			 {"entablature.taeniaHeight", "entablature.regulaHeight", "entablature.guttaeHeight",
			  "entablature.architraveFaceHeight", "entablature.friezeHeight", "entablature.triglyphCapitalHeight",
			  "entablature.mutulePlateHeight", "entablature.dripHeight", "entablature.coronaHeight",
			  "entablature.filletHeight", "entablature.crownHeight", "entablature.architraveTopProjection",
			  "entablature.architraveFootProjection", "entablature.taeniaProjection",
			  "entablature.triglyphCapitalBandProjection", "entablature.triglyphCapitalListelProjection",
			  "entablature.triglyphCapitalListelHeight", "entablature.triglyphCapitalBandHeight",
			  "entablature.metopeFace", "entablature.mutulePlateProjection", "entablature.dripProjection",
			  "entablature.coronaProjection", "entablature.filletProjection", "entablature.crownProjection",
			  "entablature.mutuleDepth", "entablature.soffitSlope"}, {"entablature.innerFace"}, {}},
			// Hauteur : la frise moins le chapiteau, que porte l'anneau (EN8) ; dos au nu des metopes.
			{E::Triglyph, P::Entablature, {}, "entablature.triglyphWidth",
			 {"entablature.friezeHeight", "entablature.triglyphCapitalHeight", "entablature.triglyphFace",
			  "entablature.metopeFace", "entablature.triglyphWidth", "entablature.triglyphDivisions"}},
			// Regula et ses gouttes ; dos au nu du haut de l'architrave. Bras d'une regula d'angle (EN18) :
			// triglyphWidth + regulaProjection - triglyphFace.
			{E::Regula, P::Entablature, {}, "entablature.regulaHeight",
			 {"entablature.regulaHeight", "entablature.guttaeHeight", "entablature.architraveTopProjection",
			  "entablature.triglyphFace", "entablature.triglyphWidth", "entablature.regulaProjection",
			  "entablature.regulaGuttaCount",
			  "entablature.regulaGuttaDiameter", "entablature.regulaGuttaGap", "entablature.regulaGuttaTopProjection",
			  "entablature.regulaGuttaFootProjection"}},
			// Mutule et ses gouttes. mutulePlateProjection place un mutule courant, dont la profondeur est
			// mutuleDepth ; elle n'agit, avec triglyphFace, que sur la largeur des mutules extremes (EN21).
			{E::Mutule, P::Entablature, {}, "entablature.mutuleWidth",
			 {"entablature.mutulePlateHeight", "entablature.mutuleWidth", "entablature.mutuleDepth",
			  "entablature.soffitSlope", "entablature.mutuleGuttaFrontDiameter",
			  "entablature.mutuleGuttaMiddleDiameter", "entablature.mutuleGuttaRearDiameter",
			  "entablature.mutuleGuttaFrontGap", "entablature.mutuleGuttaRearGap", "entablature.mutuleGuttaHeight",
			  "entablature.mutuleGuttaEdgeAxis", "entablature.mutuleGuttaPerRow", "entablature.mutuleGuttaFootFlare"}},
			{E::RakingCornice, P::Pediment, {}, "pediment.rakingSection",
			 {"pediment.apexRise", "pediment.rakingRun", "pediment.rakingSection"}},
			{E::Roof, P::Pediment, {}, "pediment.apexRise", {"pediment.apexRise", "pediment.rakingRun"}},
			{E::Sima, P::Roof, {P::Pediment}, "roof.sima.section",
			 {"roof.sima.section", "roof.sima.projection", "pediment.apexRise", "pediment.rakingRun"}},
			{E::RoofLayer, P::Roof, {P::Pediment}, "roof.tiles.tileThickness",
			 {"roof.tiles.tileThickness", "pediment.rakingRun"}},
			{E::CoverTile, P::Roof, {P::Pediment}, "roof.tiles.coverWidth",
			 {"roof.tiles.coverWidth", "roof.tiles.coverHeight", "roof.tiles.wideCoverWidth",
			  "roof.tiles.wideCoverHeight", "pediment.rakingRun"}},
			{E::EavesBand, P::Roof, {P::Pediment}, "roof.eaves.face",
			 {"roof.eaves.face", "roof.eaves.back", "pediment.rakingRun"}},
			// Dessous sur la pente de la bande d'egout.
			{E::Antefix, P::Roof, {P::Pediment}, "roof.eaves.antefixHeight",
			 {"roof.eaves.antefixHeight", "roof.eaves.antefixPlinthWidth", "roof.eaves.antefixDepth",
			  "pediment.rakingRun"}},
		};
	}

	std::vector<ElementProvenance> CellaPlanProvenances ()
	{
		using E = TempleElement;
		using P = MonumentPart;
		// Cotes des plafonds (TempleAddressOf (PteronCeilingPiece)).
		const std::vector<PeristyleSide> eastWest = {PeristyleSide::Front, PeristyleSide::Back};
		const std::vector<PeristyleSide> flanks = {PeristyleSide::Left, PeristyleSide::Right};
		const Keys crossWallThicknesses = {"cellaPlan.crossWalls[0].thickness", "cellaPlan.crossWalls[1].thickness",
		                                   "cellaPlan.crossWalls[2].thickness"};
		// Facades et retours a l'empreinte de l'architrave, flancs a celle des murs.
		const Keys courseFootprint = Concat ({"prostylePorches.architraveDepth"}, FacadeLengthKeys ());
		std::vector<ElementProvenance> table = ExteriorProvenances ();
		const std::vector<ElementProvenance> cella = {
			{E::CellaStep, P::Cella, {}, "cellaPlan.stepHeights[0]",
			 {"cellaPlan.stepHeights[0]", "cellaPlan.stepHeights[1]", "cellaPlan.treads[0].east",
			  "cellaPlan.treads[0].west", "cellaPlan.treads[0].flank", "cellaPlan.wallRetreat",
			  "cellaPlan.sideWallThickness", "cellaPlan.sideWallSpan"}},
			{E::LongWall, P::Cella, {}, "cellaPlan.sideWallThickness",
			 {"cellaPlan.sideWallThickness", "cellaPlan.wallTop"}},
			{E::CrossWall, P::Cella, {}, "cellaPlan.crossWalls[0].thickness",
			 Concat (crossWallThicknesses,
			         {"cellaPlan.sideWallSpan", "cellaPlan.wallTop", "cellaPlan.crossWalls[0].door.width",
			          "cellaPlan.crossWalls[0].door.lintelHeight", "cellaPlan.crossWalls[2].door.width",
			          "cellaPlan.crossWalls[2].door.lintelHeight"})},
			{E::Anta, P::Cella, {}, "cellaPlan.antae.headLength",
			 Concat ({"cellaPlan.antae.headLength", "cellaPlan.wallTop"}, AntaWidthKeys ())},

			{E::PorchArchitrave, P::Porches, {P::Cella}, "prostylePorches.architraveHeight",
			 Concat ({"prostylePorches.architraveHeight", "prostylePorches.architraveDepth"}, FacadeLengthKeys ())},
			{E::PorchArchitraveReturn, P::Porches, {P::Cella}, "prostylePorches.architraveHeight",
			 Concat ({"prostylePorches.architraveHeight"}, AntaWidthKeys ())},
			{E::PorchColumn, P::Porches, {P::Columns}, "prostylePorches.east.column.lowerDiameter",
			 Concat (Concat (ScaledColumnKeys ("prostylePorches.east.column"),
			                 ScaledColumnKeys ("prostylePorches.west.column")),
			         InheritedColumnKeys ())},
			// Du dessus des murs a celui de l'architrave des porches (PA-31), que wallArchitraveHeight doit atteindre.
			{E::CellaWallArchitrave, P::Porches, {P::Cella}, "prostylePorches.frieze.wallArchitraveHeight",
			 {"prostylePorches.frieze.wallArchitraveHeight", "prostylePorches.architraveHeight",
			  "cellaPlan.sideWallThickness"}},
			{E::CellaFrieze, P::Porches, {P::Cella}, "prostylePorches.frieze.friezeHeight",
			 Concat ({"prostylePorches.frieze.friezeHeight"}, courseFootprint)},
			{E::CellaFriezeReturn, P::Porches, {P::Cella}, "prostylePorches.frieze.friezeHeight",
			 Concat ({"prostylePorches.frieze.friezeHeight"}, AntaWidthKeys ())},
			{E::CellaThranos, P::Porches, {P::Cella}, "prostylePorches.frieze.thranosHeight",
			 Concat ({"prostylePorches.frieze.thranosHeight"}, courseFootprint)},
			{E::CellaThranosReturn, P::Porches, {P::Cella}, "prostylePorches.frieze.thranosHeight",
			 Concat ({"prostylePorches.frieze.thranosHeight"}, AntaWidthKeys ())},
			// Du dessus des murs a celui du thranos (PA-42) : la hauteur des trois assises.
			{E::CellaRaisedCrossWall, P::Porches, {P::Cella}, "cellaPlan.crossWalls[0].thickness",
			 Concat ({"prostylePorches.architraveHeight", "prostylePorches.frieze.friezeHeight",
			          "prostylePorches.frieze.thranosHeight", "cellaPlan.sideWallSpan"},
			         crossWallThicknesses)},

			{E::ColonnadeLowerArchitrave, P::Interior, {}, "naosColonnade.lowerArchitraveHeight",
			 {"naosColonnade.lowerArchitraveHeight", "naosColonnade.lowerArchitraveSoffit"}},
			{E::ColonnadeUpperArchitrave, P::Interior, {}, "naosColonnade.upperArchitraveHeight",
			 {"naosColonnade.upperArchitraveHeight", "naosColonnade.upperArchitraveSoffit"}},
			{E::ColonnadeThranos, P::Interior, {}, "naosColonnade.thranos.height",
			 {"naosColonnade.thranos.height", "naosColonnade.upperArchitraveSoffit"}},
			{E::ColonnadeLowerColumn, P::Interior, {P::Columns}, "naosColonnade.lowerColumn.lowerDiameter",
			 Concat (ScaledColumnKeys ("naosColonnade.lowerColumn"), InheritedColumnKeys ())},
			{E::ColonnadeUpperColumn, P::Interior, {P::Columns}, "naosColonnade.upperColumn.lowerDiameter",
			 Concat (ScaledColumnKeys ("naosColonnade.upperColumn"), InheritedColumnKeys ())},

			{E::CeilingBeam, P::Ceilings, {}, "ceilings.pteronEastWest.beamWidth",
			 {"ceilings.pteronEastWest.beamWidth", "ceilings.pteronEastWest.beamHeight",
			  "ceilings.pteronEastWest.beamLength"}},
			{E::CeilingBlock, P::Ceilings, {}, "ceilings.pteronEastWest.blockWidth",
			 {"ceilings.pteronEastWest.blockWidth", "ceilings.pteronEastWest.blockHeight"}, {}, eastWest},
			{E::CeilingBlock, P::Ceilings, {}, "ceilings.pteronFlanks.blockWidth",
			 {"ceilings.pteronFlanks.blockWidth", "ceilings.pteronFlanks.blockHeight"}, {}, flanks},
			{E::CeilingSlab, P::Ceilings, {}, "ceilings.pteronEastWest.slabThickness",
			 {"ceilings.pteronEastWest.slabLength", "ceilings.pteronEastWest.slabOuterWidth",
			  "ceilings.pteronEastWest.slabMiddleWidth", "ceilings.pteronEastWest.slabInnerWidth",
			  "ceilings.pteronEastWest.eastInnerSlabWidth", "ceilings.pteronEastWest.slabThickness",
			  "ceilings.pteronEastWest.cofferOpening", "ceilings.pteronEastWest.cofferFloor",
			  "ceilings.pteronEastWest.cofferMargin", "ceilings.pteronEastWest.cofferDepth",
			  "ceilings.pteronEastWest.cofferRows", "ceilings.pteronEastWest.cofferColumns"}, {}, eastWest},
			{E::CeilingSlab, P::Ceilings, {}, "ceilings.pteronFlanks.slabThickness",
			 {"ceilings.pteronFlanks.slabPitch", "ceilings.pteronFlanks.slabThickness",
			  "ceilings.pteronFlanks.cofferOpening", "ceilings.pteronFlanks.cofferFloor",
			  "ceilings.pteronFlanks.cofferDepth", "ceilings.pteronFlanks.cofferRows"}, {}, flanks},
			{E::PorchCeilingBeam, P::Ceilings, {}, "ceilings.porches.beamWidth",
			 {"ceilings.porches.beamWidth", "ceilings.porches.beamHeight"}},
			{E::PorchCeilingHalfBeam, P::Ceilings, {}, "ceilings.porches.halfBeamWidth",
			 {"ceilings.porches.halfBeamWidth", "ceilings.porches.beamHeight"}},
			{E::PorchCeilingSlab, P::Ceilings, {}, "ceilings.porches.slabThickness",
			 {"ceilings.porches.slabThickness", "ceilings.porches.cofferOpening", "ceilings.porches.cofferFloor",
			  "ceilings.porches.cofferDepth", "ceilings.porches.cofferRows", "ceilings.porches.cofferColumns"}},
		};
		table.insert (table.end (), cella.begin (), cella.end ());
		return table;
	}

	// Forme du plan que decrivent les cles indicees de CellaPlanProvenances.
	void RequireDescribedCellaPlan (const MonumentCellaPlan &plan)
	{
		constexpr std::size_t kSteps = 2, kCrossWalls = 3;
		if (plan.stepHeights.size () != kSteps)
			throw std::invalid_argument ("Provenance : 'cellaPlan.stepHeights' a " +
			                             std::to_string (plan.stepHeights.size ()) + " degres, la table en decrit " +
			                             std::to_string (kSteps));
		if (plan.crossWalls.size () != kCrossWalls)
			throw std::invalid_argument ("Provenance : 'cellaPlan.crossWalls' a " +
			                             std::to_string (plan.crossWalls.size ()) + " murs, la table en decrit " +
			                             std::to_string (kCrossWalls));
		for (std::size_t i = 0; i < kCrossWalls; ++i)
		{
			const bool described = i == 0 || i + 1 == kCrossWalls;
			if (plan.crossWalls[i].door.has_value () != described)
				throw std::invalid_argument ("Provenance : 'cellaPlan.crossWalls[" + std::to_string (i) + "].door' " +
				                             (described ? "absente" : "presente") +
				                             ", la table decrit une porte au premier et au dernier mur seulement");
		}
	}
} // namespace

MonumentVariant MonumentVariantOf (const MonumentData &data)
{
	if (data.present.cella)
		return MonumentVariant::Cella;
	return data.present.cellaPlan ? MonumentVariant::CellaPlan : MonumentVariant::NoCella;
}

const char *MonumentVariantName (MonumentVariant variant)
{
	switch (variant)
	{
	case MonumentVariant::NoCella:   return "sans cella";
	case MonumentVariant::CellaPlan: return "cellaPlan";
	case MonumentVariant::Cella:     return "cella";
	}
	throw std::invalid_argument ("Provenance : variante hors de l'enumeration");
}

const std::vector<ElementProvenance> &ElementProvenances (MonumentVariant variant)
{
	static const std::vector<ElementProvenance> exterior = ExteriorProvenances ();
	static const std::vector<ElementProvenance> cellaPlan = CellaPlanProvenances ();
	switch (variant)
	{
	case MonumentVariant::NoCella:   return exterior;
	case MonumentVariant::CellaPlan: return cellaPlan;
	case MonumentVariant::Cella:     break;
	}
	throw std::invalid_argument (std::string ("Provenance : variante '") + MonumentVariantName (variant) +
	                             "' du document sans table des cles d'appui");
}

std::vector<std::string> UnconsumedKeys (const MonumentData &data, const ElementProvenance &provenance)
{
	Keys consumed = ConsumedMonumentKeys (data, provenance.part);
	for (const MonumentPart part : provenance.inherited)
		consumed = Concat (std::move (consumed), ConsumedMonumentKeys (data, part));
	Keys unconsumed;
	if (!Contains (provenance.keys, provenance.carrier) && !Contains (consumed, provenance.carrier))
		unconsumed.push_back (provenance.carrier);
	for (const std::string &key : provenance.keys)
		if (!Contains (consumed, key))
			unconsumed.push_back (key);
	return unconsumed;
}

ElementProvenance ElementProvenanceOf (const MonumentData &data, const TempleAddress &address)
{
	const MonumentVariant variant = MonumentVariantOf (data);
	const std::vector<ElementProvenance> &table = ElementProvenances (variant);
	if (variant == MonumentVariant::CellaPlan)
		RequireDescribedCellaPlan (data.cellaPlan);
	const auto entry = std::find_if (table.begin (), table.end (), [&address] (const ElementProvenance &e) {
		return e.element == address.element &&
		       (e.sides.empty () || std::find (e.sides.begin (), e.sides.end (), address.side) != e.sides.end ());
	});
	if (entry == table.end ())
		throw std::invalid_argument ("Provenance : element " + std::to_string (static_cast<int> (address.element)) +
		                             " sans entree dans la variante '" + MonumentVariantName (variant) + "'");
	const Keys unconsumed = UnconsumedKeys (data, *entry);
	if (!unconsumed.empty ())
		throw std::invalid_argument ("Provenance : '" + unconsumed.front () + "' n'est pas consommee par le document '" +
		                             data.monument + "'");
	ElementProvenance provenance = *entry;
	const Keys consumed = ConsumedMonumentKeys (data, entry->part);
	for (const std::string &key : entry->optionalKeys)
		if (Contains (consumed, key))
			provenance.keys.push_back (key);
	provenance.optionalKeys.clear ();
	return provenance;
}

} // namespace classical
} // namespace cgarchi
