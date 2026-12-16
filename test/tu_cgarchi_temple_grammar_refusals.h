#pragma once

// Corpus R du plan (src/cgarchi/docs/temple_grammar_plan.md, section 9) et noms
// des categories structurees de P5 (temple_grammar_language.md, section 9).
// Utilise par la voie .grammar (tu_cgarchi_shape_grammar_doric_temple.cpp,
// C-108).

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace temple_refusals
{

enum class Category { UnknownParameter, ParameterType, ParameterDomain, Requirement, Other };

// Noms des categories, ceux de CategoryId du noyau des grammaires.
inline const char *CategoryName (Category c)
{
	switch (c)
	{
	case Category::UnknownParameter: return "parametre-inconnu";
	case Category::ParameterType: return "parametre-type";
	case Category::ParameterDomain: return "parametre-domaine";
	case Category::Requirement: return "contrainte";
	default: return "autre";
	}
}

struct RefusedCase
{
	std::string parameter, value;
	Category    category;
	std::string subject;
};

// Texte %.17g de `x`, relu exactement.
inline std::string NeighbourText (double x)
{
	char buffer[40];
	std::snprintf (buffer, sizeof buffer, "%.17g", x);
	return buffer;
}

// R (plan, section 9) : 17 cas, chacun sur les defauts des autres parametres.
inline std::vector<RefusedCase> RefusedCorpus ()
{
	const auto D = Category::ParameterDomain, T = Category::ParameterType, Q = Category::Requirement;
	return {
		{"colonnes", "2", D, "colonnes"}, {"colonnes", "3", D, "colonnes"}, {"colonnes", "5", Q, "colonnes"},
		{"colonnes", "7", Q, "colonnes"}, {"colonnes", "9", Q, "colonnes"}, {"colonnes", "11", Q, "colonnes"},
		{"colonnes", "14", D, "colonnes"}, {"colonnes", "6.5", T, "colonnes"},
		{"module", NeighbourText (std::nextafter (0.1, 0.0)), D, "module"},
		{"module", NeighbourText (std::nextafter (3.0, 4.0)), D, "module"},
		{"module", "0", D, "module"}, {"module", "nan", T, "module"},
		{"entrecolonnement", "ditriglyphe", Q, "entrecolonnement"}, {"entrecolonnement", "autre", D, "entrecolonnement"},
		{"ordre", "ionique", D, "ordre"}, {"cella", "prostyle", D, "cella"},
		{"foo", "1", Category::UnknownParameter, "foo"},
	};
}

} // namespace temple_refusals
