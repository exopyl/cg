#pragma once

// Documents figes de la voie .grammar du temple dorique : les documents
// monument/v25 des 140 cas admis, entrees des tests (C-121). Le repertoire est
// relatif a la racine du depot, d'ou TU est lance. Registre :
// src/cgarchi/docs/temple_grammar_implementation.md, C-121, C-129.

#include <cstddef>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

namespace doric_temple_documents
{

inline constexpr const char *kDirectory = "./test/data/cgarchi_doric_temple_documents";

// Nom du document du cas admis de rang `rank` (M puis K, C-121) :
// <M|K>_<rang sur trois chiffres>_<colonnes>_<module>_<cella>.json.
inline std::string FileName (std::size_t rank, int columns, const std::string &module, const std::string &cella)
{
	char name[160];
	std::snprintf (name, sizeof name, "%s_%03u_%d_%s_%s.json", rank < 50 ? "M" : "K", static_cast<unsigned> (rank), columns,
	               module.c_str (), cella.c_str ());
	return name;
}

// Nom du document du cas `c`, d'apres son rang dans `admitted`, le corpus admis
// dans son ordre (M puis K, C-121). `Case` porte `columns`, `module` (texte exact
// du parametre) et `cella`. std::logic_error si le cas n'y figure pas.
template <typename Case>
std::string FileNameOf (const std::vector<Case> &admitted, const Case &c)
{
	for (std::size_t rank = 0; rank < admitted.size (); ++rank)
	{
		const Case &a = admitted[rank];
		if (a.columns == c.columns && a.module == c.module && a.cella == c.cella)
			return FileName (rank, c.columns, c.module, c.cella);
	}
	throw std::logic_error ("cas hors du corpus admis : " + std::to_string (c.columns) + " / " + c.module + " / " +
	                        c.cella);
}

// Octets du document `fileName` du repertoire ; std::runtime_error s'il ne
// s'ouvre pas.
inline std::string Read (const std::string &fileName)
{
	const std::string path = std::string (kDirectory) + "/" + fileName;
	std::ifstream in (path, std::ios::binary);
	if (!in)
		throw std::runtime_error ("document fige illisible : " + path);
	return std::string ((std::istreambuf_iterator<char> (in)), std::istreambuf_iterator<char> ());
}

} // namespace doric_temple_documents
