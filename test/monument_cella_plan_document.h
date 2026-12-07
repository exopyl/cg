#pragma once

// Document synthetique "monument/v25" a cella generalisee et porches prostyles,
// ses variantes a frise continue et a colonnade du naos, pour les tests du format,
// du schema et du mode partiel.
//
// Base : le document embarque du temple d'Hephaistos, dont sont retires la
// cella in antis et tout ce qui la demande (controles de la cella, interieur,
// couronnement, prolongement est, plafonds) ; les sources qui ne sont plus
// citees sont retirees. Ajouts, valeurs dyadiques en metres, statut
// « convention », sans source, repere du README (est = avant du temple) :
//   - cellaPlan : degres 0,125 et 0,25 (giron est 0,25, ouest 0,375, flanc
//     0,125) ; pteron est 4,5, ouest 4,25 ; retrait des murs 0,25, murs lateraux
//     de 0,75 a 6 entre nus ; dessus des murs 6,375 ; premier mur a 4,5 de la
//     face est du degre inferieur, dernier a 4 de sa face ouest ; murs
//     transversaux 1 (porte 2,5 / 5), 0,75 plein, 1 (porte 2 / 4,5) ; salle 1
//     de 7,5, salle 2 deduite, naos salle 1 ; antes 0,25 / 0,125 / 1,25 ;
//   - prostylePorches : est, 4 colonnes, bouts 2, milieu 2,5, axes a 1 ;
//     colonne D 0,75, d 0,5625, H 6, chapiteau 0,375, abaque 0,75, 16
//     cannelures ; ouest, 3 colonnes, bouts 2,75, milieu « manquant », axes
//     a 1 ; colonne 0,6875 / 0,5 / 6 / 0,375 / 0,6875 / 16 ; architrave 0,75
//     de haut, 1 de profondeur.
// La colonne des porches monte du sol (0,375 au-dessus du stylobate) au dessus
// des murs (6,375) : hauteur 6, egalite exacte en double comme en float.
// Frise (CellaFriezeDocument, objet prostylePorches.frieze) : assise des murs
// de 0,75 (dessus des murs 6,375 -> dessus de l'architrave des porches 7,125),
// frise de 0,25, thranos de 0,125 (dessus 7,5 au-dessus du stylobate).
// Colonnade (NaosColonnadeDocument, bloc naosColonnade) : voir
// SyntheticNaosColonnadeBlock.

#include <iterator>
#include <set>
#include <string>
#include <string_view>

#include <nlohmann/json.hpp>

#include <cgarchi/classical_monument_data.h>

namespace cgarchi_test {

inline constexpr const char *kSyntheticPlace = "synthetique P6c";

inline nlohmann::json SyntheticLength (double value)
{
	return {{"value", value}, {"unit", "m"}, {"status", "convention"}, {"sources", nlohmann::json::array()},
	        {"readme", kSyntheticPlace}};
}

inline nlohmann::json SyntheticCount (int value)
{
	return {{"value", value}, {"unit", "1"}, {"status", "convention"}, {"sources", nlohmann::json::array()},
	        {"readme", kSyntheticPlace}};
}

inline nlohmann::json SyntheticMissingLength ()
{
	return {{"unit", "m"}, {"status", "manquant"}, {"sources", nlohmann::json::array()}, {"readme", kSyntheticPlace}};
}

inline nlohmann::json SyntheticCellaPlanBlock ()
{
	using nlohmann::json;
	const auto L = SyntheticLength;
	json treads = json::array({json {{"east", L(0.25)}, {"west", L(0.375)}, {"flank", L(0.125)}}});
	json walls = json::array();
	walls.push_back({{"thickness", L(1.0)}, {"door", {{"width", L(2.5)}, {"lintelHeight", L(5.0)}}}});
	walls.push_back({{"thickness", L(0.75)}});
	walls.push_back({{"thickness", L(1.0)}, {"door", {{"width", L(2.0)}, {"lintelHeight", L(4.5)}}}});
	json b = json::object();
	b["stepHeights"] = json::array({L(0.125), L(0.25)});
	b["treads"] = treads;
	b["pteronEast"] = L(4.5);
	b["pteronWest"] = L(4.25);
	b["wallRetreat"] = L(0.25);
	b["sideWallThickness"] = L(0.75);
	b["sideWallSpan"] = L(6.0);
	b["wallTop"] = L(6.375);
	b["eastWallPosition"] = L(4.5);
	b["westWallPosition"] = L(4.0);
	b["crossWalls"] = walls;
	b["roomLengths"] = json::array({L(7.5)});
	b["deducedRoom"] = SyntheticCount(2);
	b["naosRoom"] = SyntheticCount(1);
	b["antae"] = {{"innerProjection", L(0.25)}, {"outerProjection", L(0.125)}, {"headLength", L(1.25)}};
	return b;
}

inline nlohmann::json SyntheticProstylePorchesBlock ()
{
	using nlohmann::json;
	const auto L = SyntheticLength;
	json east = {{"columnCount", SyntheticCount(4)}, {"endSpacing", L(2.0)}, {"meanSpacing", L(2.5)},
	             {"axisPosition", L(1.0)},
	             {"column", {{"lowerDiameter", L(0.75)}, {"upperDiameter", L(0.5625)}, {"height", L(6.0)},
	                         {"capitalHeight", L(0.375)}, {"abacus", L(0.75)}, {"fluteCount", SyntheticCount(16)}}}};
	json west = {{"columnCount", SyntheticCount(3)}, {"endSpacing", L(2.75)}, {"meanSpacing", SyntheticMissingLength()},
	             {"axisPosition", L(1.0)},
	             {"column", {{"lowerDiameter", L(0.6875)}, {"upperDiameter", L(0.5)}, {"height", L(6.0)},
	                         {"capitalHeight", L(0.375)}, {"abacus", L(0.6875)}, {"fluteCount", SyntheticCount(16)}}}};
	return {{"east", east}, {"west", west}, {"architraveHeight", L(0.75)}, {"architraveDepth", L(1.0)}};
}

inline void CollectCitedSources (const nlohmann::json &node, std::set<std::string> &cited)
{
	if (node.is_object())
	{
		if (node.contains("sources") && node["sources"].is_array())
			for (const nlohmann::json &s : node["sources"])
				if (s.is_string())
					cited.insert(s.get<std::string>());
		for (auto it = node.begin(); it != node.end(); ++it)
			if (it.key() != "sources")
				CollectCitedSources(it.value(), cited);
	}
	else if (node.is_array())
		for (const nlohmann::json &item : node)
			CollectCitedSources(item, cited);
}

// Document d'Hephaistos sans la cella in antis ni ce qui la demande, sources non citees retirees.
inline nlohmann::json HephaistosWithoutCellaDocument ()
{
	const std::string_view text = cgarchi::TempleHephaistosJson();
	nlohmann::json doc = nlohmann::json::parse(text.begin(), text.end());
	for (const char *block : {"cella", "cellaControls", "interior", "interiorControls", "epicranitis",
	                          "epicranitisControls", "porchExtension", "porchExtensionControls", "eastCeiling",
	                          "eastCeilingControls", "flankCeilings", "flankCeilingsControls"})
		doc.erase(block);
	std::set<std::string> cited;
	CollectCitedSources(doc, cited);
	for (auto it = doc["sources"].begin(); it != doc["sources"].end();)
		it = cited.count(it.key()) ? std::next(it) : doc["sources"].erase(it);
	return doc;
}

inline nlohmann::json SyntheticCellaFriezeObject ()
{
	const auto L = SyntheticLength;
	return {{"wallArchitraveHeight", L(0.75)}, {"friezeHeight", L(0.25)}, {"thranosHeight", L(0.125)}};
}

// Document synthetique complet : cella generalisee et porches prostyles.
inline nlohmann::json CellaPlanDocument ()
{
	nlohmann::json doc = HephaistosWithoutCellaDocument();
	doc["cellaPlan"] = SyntheticCellaPlanBlock();
	doc["prostylePorches"] = SyntheticProstylePorchesBlock();
	return doc;
}

// Document synthetique complet, porches avec leur frise continue.
inline nlohmann::json CellaFriezeDocument ()
{
	nlohmann::json doc = CellaPlanDocument();
	doc["prostylePorches"]["frieze"] = SyntheticCellaFriezeObject();
	return doc;
}

inline nlohmann::json SyntheticNaosColonnadeColumn (double lowerDiameter, double upperDiameter, double height,
                                                    double capitalHeight, double abacus)
{
	const auto L = SyntheticLength;
	return {{"lowerDiameter", L(lowerDiameter)}, {"upperDiameter", L(upperDiameter)}, {"height", L(height)},
	        {"capitalHeight", L(capitalHeight)}, {"abacus", L(abacus)}, {"fluteCount", SyntheticCount(16)}};
}

// Colonnade du naos (bloc naosColonnade), dans le naos de la salle 1 (7,5 de long, nus interieurs a +-3, sol a 0,375
// au-dessus du stylobate) : flancs de 4 colonnes, premier axe a 1 du nu ouest du mur est, entraxe moyen 1,5, bout
// 1,75 ; fond de 2 colonnes, entraxe 1,5, bouts 1,25 ; axes des flancs a 4 l'un de l'autre ; colonne inferieure
// 0,5 / 0,375 / 3,5 / 0,25 / 0,5 et superieure 0,375 / 0,28125 / 2 / 0,1875 / 0,375, 16 cannelures chacune ;
// architraves 0,375 x 0,5 et 0,25 x 0,375 ; thranos de 0,125 (objet facultatif). Cotes au-dessus du stylobate :
// pied de l'architrave intermediaire 3,875, pied superieur 4,25, architrave superieure 6,25 a 6,5, thranos 6,625.
inline nlohmann::json SyntheticNaosColonnadeBlock ()
{
	const auto L = SyntheticLength;
	return {{"flank", {{"columnCount", SyntheticCount(4)}, {"firstAxis", L(1.0)}, {"meanSpacing", L(1.5)},
	                   {"backSpacing", L(1.75)}}},
	        {"back", {{"columnCount", SyntheticCount(2)}, {"meanSpacing", L(1.5)}}},
	        {"axisSpan", L(4.0)},
	        {"lowerColumn", SyntheticNaosColonnadeColumn(0.5, 0.375, 3.5, 0.25, 0.5)},
	        {"upperColumn", SyntheticNaosColonnadeColumn(0.375, 0.28125, 2.0, 0.1875, 0.375)},
	        {"lowerArchitraveHeight", L(0.375)},
	        {"lowerArchitraveSoffit", L(0.5)},
	        {"upperArchitraveHeight", L(0.25)},
	        {"upperArchitraveSoffit", L(0.375)},
	        {"thranos", {{"height", L(0.125)}}}};
}

// Document synthetique complet, porches a frise et colonnade du naos.
inline nlohmann::json NaosColonnadeDocument ()
{
	nlohmann::json doc = CellaFriezeDocument();
	doc["naosColonnade"] = SyntheticNaosColonnadeBlock();
	return doc;
}

} // namespace cgarchi_test
