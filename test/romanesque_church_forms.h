// Les deux formes de la petite eglise rurale que jugent les suites romanes.

#pragma once

#include <string>

#include <cgarchi/shape_grammar_core.h>

namespace romanesque_checks
{

// `params` pour l'eglise a abside ronde, a modillons et a pavillon, sans detail du Beauvaisis ; des reglages qui nomment le chevet
// sont laisses tels quels, et valent pour l'eglise des defauts. `oui` y designe les modillons et le tympan sans corbeaux.
inline cgarchi::shape_grammar::GrammarParameters RoundChurch (cgarchi::shape_grammar::GrammarParameters params)
{
	if (params.count ("chevet") != 0)
		return params;
	for (const auto &[name, value] : cgarchi::shape_grammar::GrammarParameters {{"corniche", "modillons"}, {"tympan", "nu"}})
		if (params.emplace (name, value).first->second == "oui")
			params[name] = value;
	params.insert ({{"chevet", "rond"}, {"fleche", "pavillon"}, {"contrefortsAngle", "non"}, {"marches", "0"}});
	return params;
}

// Reglages de l'enveloppe qui rendent la meme eglise.
template <class Settings>
Settings RoundSettings (Settings s)
{
	s.sanctuary = s.spire = s.cornerButtresses = 1;
	s.sanctuarySteps = 0;
	s.cornices = s.cornices == 0 ? 2 : s.cornices;
	s.tympanum = s.tympanum == 0 ? 2 : s.tympanum;
	return s;
}

} // namespace romanesque_checks
