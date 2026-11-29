#pragma once

#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <cgarchi/classical_grammar.h>
#include <cgarchi/classical_profile.h>

namespace cgarchi::classical::grammar
{

struct DerivationStep
{
	std::string rule, address, block, member;
	double y0 = 0.0, y1 = 0.0;
};

struct Derivation
{
	std::array<std::optional<double>, 6> anchors;
	std::vector<DerivationStep> trace;
};

// Niveau de `capitalOrnaments` (domaine de classical-column/v1 : none, light, heavy).
enum class OrnamentLevel { None, Light, Heavy };

// Paramètres de la phase de clôture (D-G4), fournis par l'appelant. La grammaire
// ne connaît pas les réglages qui les portent.
struct CloseParameters
{
	bool volutes = false;
	OrnamentLevel capitalOrnaments = OrnamentLevel::None;
};

// Valeur de `guard` pour l'ordre et les options de profil. `close` nul : phase de
// profil ; une garde sur `volutes` ou `capitalOrnaments` lève alors
// std::invalid_argument (le chargement refuse ces gardes dans les règles de profil).
bool EvaluateGuard (const Guard &guard, const OrderData &order, const ColumnOptions &options,
	                const CloseParameters *close = nullptr);

// Assignation des paramètres de profil (kProfileParameters) que fixent `options`.
unsigned AssignmentOf (const ColumnOptions &options);

// Profil dérivé de `grammar` depuis son axiome, ou depuis la règle de `axiom` s'il
// est non vide. Lève std::invalid_argument : ordre hors de grammar.covers, axiome
// inconnu, ordre d'une autre source que grammar.validatedFor, assignation
// inadmissible (« <grammaire> : <source> <ordre> : configuration indisponible :
// bloc <clé> : <raison> (<chemin JSON>) » ; depuis l'axiome, raison de
// Grammar::availability, sinon parcours de `order` depuis `axiom`), borne
// atteinte, ou terminal en échec (message « <grammaire>/<règle> @ <adresse> : » +
// message d'origine). Les contrôles du chargement (classical_grammar.h) portent
// sur la dérivation depuis l'axiome de la grammaire ; depuis un autre axiome, un
// terminal hors contexte lève ici.
ColumnProfile DeriveColumnProfile (const Grammar &grammar, const OrderData &order, const ColumnOptions &options,
	                               Derivation *details = nullptr, std::string_view axiom = {},
	                               const std::vector<BandOverride> *overrides = nullptr);

} // namespace cgarchi::classical::grammar
