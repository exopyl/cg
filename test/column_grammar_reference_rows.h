#pragma once

// Configurations des deux tables d'empreintes figées de la colonne, avec leur
// compte de sommets figé : les 22 lignes de
// the_fingerprints_of_the_column_matrix_are_frozen
// (tu_cgarchi_column_grammar_references.cpp) et les 34 lignes de
// the_fingerprints_of_the_configurations_of_the_other_sources_are_frozen
// (tu_cgarchi_classical_column_sources.cpp). Registre :
// src/cgarchi/docs/column_grammar_implementation.md, K-8 et K-15.

#include <string>
#include <vector>

#include <cgarchi/classical_orders.h>
#include <cgarchi/parameterized_classical.h>

namespace column_grammar_rows
{

struct Configuration
{
	cgarchi::classical::OrderSource source;
	int order;
	bool pedestal, entablature, envelope;
	int capitalOrnaments;
	unsigned frozenVertices;
};

inline cgarchi::ClassicalColumnSettings SettingsOf (const Configuration &c)
{
	cgarchi::ClassicalColumnSettings s;
	s.source = static_cast<int> (c.source);
	s.order = c.order;
	s.pedestal = c.pedestal;
	s.entablature = c.entablature;
	s.envelope = c.envelope;
	s.capitalOrnaments = c.capitalOrnaments;
	return s;
}

inline std::string Label (const Configuration &c)
{
	static const char *const kSources[] = {"Vignole", "Vitruve", "Serlio", "Palladio", "Scamozzi"};
	return std::string (kSources[static_cast<int> (c.source)]) + " ordre=" + std::to_string (c.order) +
	       " piedestal=" + std::to_string (c.pedestal) + " entablement=" + std::to_string (c.entablature) +
	       " enveloppe=" + std::to_string (c.envelope) + " ornements=" + std::to_string (c.capitalOrnaments);
}

// Les 22 lignes Vignole, dans l'ordre de la table figée (lignes 1 à 22).
inline const std::vector<Configuration> &VignoleRows ()
{
	using S = cgarchi::classical::OrderSource;
	static const std::vector<Configuration> rows = {
		{S::Vignole, 0, false, false, false, 0, 3358},  {S::Vignole, 0, true, false, false, 0, 4030},
		{S::Vignole, 0, false, true, false, 0, 4846},   {S::Vignole, 0, true, true, false, 0, 5518},
		{S::Vignole, 1, false, false, false, 0, 4034},  {S::Vignole, 1, true, false, false, 0, 5954},
		{S::Vignole, 1, false, true, false, 0, 5858},   {S::Vignole, 1, true, true, false, 0, 7778},
		{S::Vignole, 2, false, false, false, 0, 8546},  {S::Vignole, 2, true, false, false, 0, 10898},
		{S::Vignole, 2, false, true, false, 0, 11514},  {S::Vignole, 2, true, true, false, 0, 13866},
		{S::Vignole, 3, false, false, false, 0, 6826},  {S::Vignole, 3, true, false, false, 0, 10186},
		{S::Vignole, 3, false, true, false, 0, 11194},  {S::Vignole, 3, true, true, false, 0, 14554},
		{S::Vignole, 4, false, false, false, 0, 7162},  {S::Vignole, 4, true, false, false, 0, 10634},
		{S::Vignole, 4, false, true, false, 0, 11922},  {S::Vignole, 4, true, true, false, 0, 15394},
		{S::Vignole, 3, false, false, false, 1, 46602}, {S::Vignole, 3, false, false, false, 2, 171898},
	};
	return rows;
}

// Les 34 lignes des autres sources, dans l'ordre de leur table figée.
inline const std::vector<Configuration> &OtherSourceRows ()
{
	using S = cgarchi::classical::OrderSource;
	static const std::vector<Configuration> rows = {
		{S::Palladio, 0, false, false, false, 0, 3166},  {S::Palladio, 0, true, false, false, 0, 3262},
		{S::Serlio, 0, false, false, false, 0, 3166},    {S::Serlio, 0, false, true, false, 0, 3934},
		{S::Serlio, 1, false, false, false, 0, 4658},    {S::Serlio, 1, false, true, false, 0, 6098},
		{S::Scamozzi, 0, false, false, false, 0, 3650},  {S::Scamozzi, 0, true, false, false, 0, 4370},
		{S::Scamozzi, 0, false, true, false, 0, 5954},   {S::Scamozzi, 0, true, true, false, 0, 6674},
		{S::Scamozzi, 1, false, false, false, 0, 4658},  {S::Scamozzi, 1, false, true, false, 0, 7202},
		{S::Scamozzi, 1, true, false, false, 0, 6818},   {S::Scamozzi, 1, true, true, false, 0, 9362},
		{S::Scamozzi, 2, false, false, false, 0, 5538},  {S::Scamozzi, 2, false, true, false, 0, 9234},
		{S::Scamozzi, 2, true, false, false, 0, 9234},   {S::Scamozzi, 2, true, true, false, 0, 12930},
		{S::Scamozzi, 3, false, false, false, 0, 4894},  {S::Scamozzi, 3, false, false, true, 0, 4898},
		{S::Scamozzi, 3, false, true, false, 0, 8734},   {S::Scamozzi, 3, false, true, true, 0, 8738},
		{S::Scamozzi, 3, true, false, false, 0, 8254},   {S::Scamozzi, 3, true, false, true, 0, 8258},
		{S::Scamozzi, 3, true, true, false, 0, 12094},   {S::Scamozzi, 3, true, true, true, 0, 12098},
		{S::Scamozzi, 4, false, false, false, 0, 4126},  {S::Scamozzi, 4, false, false, true, 0, 4130},
		{S::Scamozzi, 4, false, true, false, 0, 8158},   {S::Scamozzi, 4, false, true, true, 0, 8162},
		{S::Scamozzi, 4, true, false, false, 0, 7246},   {S::Scamozzi, 4, true, false, true, 0, 7250},
		{S::Scamozzi, 4, true, true, false, 0, 11278},   {S::Scamozzi, 4, true, true, true, 0, 11282},
	};
	return rows;
}

} // namespace column_grammar_rows
