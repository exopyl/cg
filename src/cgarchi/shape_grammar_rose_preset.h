#pragma once

// ============================================================================
//  Prereglages de rose (`.params`) : parametres nommes d'une grammaire de rose
// ============================================================================
//
// Contrat : src/cgarchi/docs/rose_zones_contract.md, par. 6 (format, refus) et
// par. 8 (CLI). Prereglage embarque : data/rose_preset_paris_ouest.params
// (`paris-ouest`, rose-zones/v2, restitution approchee).
//
// Format : texte UTF-8, une entree `nom = valeur` par ligne ; blancs retires
// autour du nom et de la valeur ; une ligne vide, ou dont le premier caractere
// non blanc est `#`, est ignoree. Pas de commentaire en fin de ligne (D-10) :
// une source peut contenir `#`, une valeur de parametre non (D-20).
// Cles de description : `nom`, `grammaire`, `restitution` (requises, une fois),
// `source` (au moins une, repetable). Toute autre cle est un parametre de la
// grammaire, donne une fois, passe en texte comme `--param` : son nom et sa
// valeur sont valides par l'instanciation (parametre-inconnu, parametre-type,
// parametre-domaine), pas par le chargeur.
//
// ============================================================================

#include <string>
#include <string_view>
#include <vector>

#include <cgarchi/shape_grammar_core.h>   // GrammarParameters

namespace cgarchi::shape_grammar
{

struct RosePreset
{
	std::string              name;          // `nom`
	std::string              grammar;       // `grammaire`, identifiant
	std::string              restitution;   // `restitution` : "approchee"
	std::vector<std::string> sources;       // `source`, dans l'ordre du fichier
	GrammarParameters        parameters;    // toutes les autres cles
};

// Prereglage du texte `text` ; `source` nomme le document dans les refus.
// Leve std::invalid_argument « <source>, l. <n> : motif » sur une ligne, meme
// de commentaire, qui n'est pas de l'UTF-8 valide (RFC 3629) ou qui contient un
// caractere de controle C0 autre que la tabulation et CR ; sur une ligne sans
// `=`, un nom vide ou qui n'est pas un identifiant ([A-Za-z_][A-Za-z0-9_]*),
// une valeur vide, une cle repetee (hors `source`), un `#` dans la valeur d'un
// parametre, une `restitution` autre que `approchee` ; « <source> : motif »
// pour une cle de description absente ou sans `source`.
RosePreset LoadRosePreset (std::string_view text, const std::string &source);

// Texte de data/rose_preset_paris_ouest.params, embarque a la construction.
std::string_view RoseParisWestPresetText ();

// Prereglage `paris-ouest`, charge une fois.
const RosePreset &RoseParisWestPreset ();

// Prereglage embarque de nom `name` (`paris-ouest`) ; nul pour un autre nom.
const RosePreset *EmbeddedRosePreset (std::string_view name);

// Parametres du prereglage, puis `overrides` par-dessus (ordre D-9). Si
// `replaced` est donne, y range, dans l'ordre alphabetique, les noms de
// `overrides` que le prereglage fixait deja.
GrammarParameters ApplyRosePreset (const RosePreset &preset, const GrammarParameters &overrides,
                                   std::vector<std::string> *replaced = nullptr);

// Mention de la restitution, en clair : "restitution approchée" (UTF-8).
std::string RosePresetMention (const RosePreset &preset);

} // namespace cgarchi::shape_grammar
