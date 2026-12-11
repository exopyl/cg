#pragma once

// ============================================================================
//  Grammaire du temple : quelques parametres -> document "monument/v25"
// ============================================================================
//
// Une grammaire de temple (data/grammar_doric_temple.txt, embarquee) engendre,
// a partir de quelques parametres, un document de monument au schema de
// temple_hephaistos.json. Le document est lu par le lecteur STRICT du monument
// (ParseMonument) et construit par BuildMonumentMesh : la grammaire ne produit
// aucune geometrie, elle produit les cotes, et toute la validation de cgarchi
// s'y applique. Le document derive peut etre ecrit pour inspection.
//
// Provenance : le "document source" du monument derive est la grammaire
// (source.document, source.sha256 et source.bytes de son texte) ; chaque valeur
// cite sa regle dans `readme` : "grammaire, l. 142 (Colonnes)". Statut
// "deduit" par defaut, "convention" ou "manquant" sur demande de la regle.
//
// Langage (une instruction par ligne ; '#' commente jusqu'a la fin de la ligne,
// hors chaine) :
//
//   grammar <id>                         une fois : "doric-temple/v1"
//   monument "<nom>"                     une fois : nom du monument derive
//   source <ID> "<libelle>"              identifiant cite par @ID
//   param <nom> : enum <v1> <v2> ... = <defaut> "<description>"
//   param <nom> : int <min>..<max> = <defaut> "<description>"
//   param <nom> : real <min>..<max> = <defaut> "<description>"
//   require <expr> "<message>"           contrainte sur les parametres
//   let <nom> = <expr>                   attribut derive (parametres et let
//                                        anterieurs seulement)
//   axiom <Symbole>
//   <Symbole> [: <garde>] --> <Symbole> ...       production
//   <Symbole> [: <garde>] => <bloc> {             production terminale : un
//       <cle> = <valeur> <unite> [convention] [@ID[,ID]]   bloc du document
//   }
//
// Derivation : depuis l'axiome, chaque symbole prend la PREMIERE de ses regles
// (ordre du fichier) dont la garde est vraie ; si aucune ne l'est, il ne
// produit rien (partie absente du monument). Les productions sont developpees
// de gauche a droite ; un symbole recursif, un symbole sans regle, un bloc
// produit deux fois sont des erreurs.
//
// Valeurs : <expr> ; "serie [<expr>, ...] kinds ["mot", ...]" (suite, comme
// entablature.triglyphDivisions) ; "polygone u [<expr>, ...] h [<expr>, ...]"
// (comme pediment.rakingSection) ; "manquant" (valeur absente, statut
// manquant) ; "controle [<expr>, ...]" (valeur de controle, sans unite ni
// statut ni source, comme controls.frontAxesY). Unites : m (metres), 1
// (compte, valeur entiere), ratio, deg.
//
// Listes : un element est une expression, ou "each <i> in <a>..<b> : <expr>",
// une valeur par entier i de a a b compris ; la variable ne masque aucun nom.
//
// Expressions : nombres, chaines "..." (comparaisons d'enum), + - * / %,
// moins unaire, parentheses, == != < <= > >=, and, or, not,
// "if <c> then <a> else <b>", min(a, b), max(a, b), floor(a), round(a),
// sqrt(a). Un nom est un parametre, un let, ou une cle deja derivee
// "bloc.cle" (ordre de derivation).
//
// Erreurs : TempleGrammarError, message "grammaire, l. <n> : <motif>" (l. 0 :
// erreur sans ligne, parametre inconnu par exemple).
//
// ============================================================================

#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include <cgarchi/classical_monument.h>

namespace cgarchi::classical
{

constexpr const char *kTempleGrammarSchema = "doric-temple/v1";

class TempleGrammarError : public std::invalid_argument
{
public:
	TempleGrammarError (int line, const std::string &what);
	int Line () const { return m_line; }

private:
	int m_line = 0;
};

struct TempleGrammarParameter
{
	enum class Kind { Enum, Int, Real };

	std::string              name;
	Kind                     kind = Kind::Real;
	std::vector<std::string> choices;        // Enum
	double                   min = 0.0;      // Int, Real : bornes comprises
	double                   max = 0.0;
	std::string              defaultValue;   // texte, valide par l'analyse
	std::string              description;
	int                      line = 0;
};

// Valeurs des parametres, en texte : "6", "0.5", "ditriglyphe". Un parametre
// absent prend sa valeur par defaut.
using TempleGrammarParameters = std::map<std::string, std::string>;

struct TempleDerivation
{
	std::string              documentJson;   // "monument/v25", indente
	std::vector<std::string> symbols;        // symboles developpes, ordre de la derivation
	std::vector<std::string> blocks;         // blocs du document, ordre d'emission
	TempleGrammarParameters  parameters;     // valeurs effectives, defauts compris
};

class TempleGrammar
{
public:
	// `documentName` : nom du document source ecrit dans source.document du
	// monument derive ("embedded:grammar_doric_temple", ou un chemin).
	static TempleGrammar Parse (std::string_view text, std::string documentName);

	const std::string &Id () const;
	const std::string &Monument () const;
	const std::vector<TempleGrammarParameter> &Parameters () const;
	TempleGrammarParameters Defaults () const;

	// Leve TempleGrammarError : parametre inconnu, hors domaine, contrainte
	// `require` fausse, erreur d'evaluation (division par zero, nom inconnu, ...).
	TempleDerivation Derive (const TempleGrammarParameters &parameters) const;

	struct Impl;

private:
	explicit TempleGrammar (std::shared_ptr<const Impl> impl) : m_impl (std::move (impl)) {}
	std::shared_ptr<const Impl> m_impl;
};

// Texte de data/grammar_doric_temple.txt, embarque a la construction.
std::string_view DoricTempleGrammarText ();

// Grammaire embarquee, analysee une fois.
const TempleGrammar &DoricTempleGrammar ();

// Derivation puis lecture stricte : Derive, puis ParseMonument sur le document.
MonumentData DeriveTempleMonument (const TempleGrammar &grammar, const TempleGrammarParameters &parameters);

// Empreinte SHA-256 en 64 chiffres hexadecimaux minuscules (source.sha256).
std::string TempleGrammarSha256 (std::string_view bytes);

} // namespace cgarchi::classical
