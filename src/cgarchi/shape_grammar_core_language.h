#pragma once

// ============================================================================
//  Langage .grammar (version 2) : lexique, syntaxe, verification statique
// ============================================================================
//
// Specification : src/cgarchi/docs/temple_grammar_language.md. Ce module fait le
// CHARGEMENT (specification, paragraphe 1) : il lit un texte et le verifie, puis
// rend un arbre immuable. L'instanciation et la derivation n'y sont pas.
//
// Verifications du chargement, dans cet ordre de phases, et dans l'ordre du texte
// au sein d'une phase (premiere faute seulement) :
//
//   1. lexique ;
//   2. syntaxe, en-tete compris (grammar, puis au moins un uses, chaque
//      bibliotheque citee etant enregistree) ;
//   3. declarations et noms : doublons, masquage, domaines et defauts des
//      parametres, noms inconnus, portee des let et require (noms ecrits avant
//      eux), terminaux presents dans leur bibliotheque, champs d'ancre declares
//      par le terminal de chaque site de liaison, axiome ;
//   4. genres et arites : les let et require dans l'ordre du texte, puis les
//      regles dans l'ordre du texte ; pour un terminal, sa sorte (pieces pour une
//      etape, suite pour un each), le nombre et les genres de ses arguments
//      positionnels, ses arguments nommes (cle declaree, unite attendue, requis
//      presents) ;
//   5. graphe d'appel : profondeur d'evaluation des expressions (fonctions let
//      developpees), recursion et longueur des chaines d'appels de symboles, puis
//      multiplicite des liaisons d'ancre.
//
// Limites (categorie limite, au chargement) : kMaxDepth niveaux au plus pour une
// expression (shape_grammar_core_expr.h), pour l'imbrication des blocs d'etapes,
// pour une chaine d'appels de symboles et pour la profondeur d'evaluation d'une
// expression, ou l'appel d'une fonction let compte un niveau au-dessus de ses
// arguments et de son corps. Elles bornent la pile des parcours recursifs du
// chargeur et de l'evaluation ; la derivation n'est pas recursive.
//
// Les bibliotheques sont celles du registre donne au chargement
// (shape_grammar_core_library.h) ; l'arbre le garde pour la derivation.
//
// Le noyau n'inclut aucun en-tete de domaine (classical_*, gothic_*).
//
// ============================================================================

#include <array>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <cgarchi/shape_grammar_core_expr.h>
#include <cgarchi/shape_grammar_core_library.h>

namespace cgarchi::shape_grammar
{

// Version du langage lue par ce chargeur : l'identifiant d'une grammaire est
// "<nom>/v2".
constexpr const char *kLanguageVersion = "v2";

// ---------------------------------------------------------------------------
// Erreurs (specification, paragraphe 9)
// ---------------------------------------------------------------------------

enum class ErrorCategory
{
	Lexique, Syntaxe, EnTete, NomInconnu, NomDuplique, Type, Declaration, Recursion, AncreDupliquee,
	ParametreInconnu, ParametreType, ParametreDomaine, Contrainte, Evaluation, AncreAbsente, Limite, Primitive
};

// Identifiant stable : "lexique", "syntaxe", "en-tete", "nom-inconnu", ...
const char *CategoryId (ErrorCategory c);

struct Position
{
	int line = 0;     // depuis 1 ; 0 : sans position (construction absente)
	int column = 0;   // depuis 1, en octets
};

// what () : "<source>, l. <ligne> : <motif>".
class GrammarError : public std::invalid_argument
{
public:
	GrammarError (ErrorCategory category, std::string subject, std::string source, Position at, const std::string &motif);

	ErrorCategory      Category () const { return m_category; }
	const std::string &Subject () const { return m_subject; }
	const std::string &Source () const { return m_source; }
	int                Line () const { return m_at.line; }
	int                Column () const { return m_at.column; }

private:
	ErrorCategory m_category;
	std::string   m_subject;
	std::string   m_source;
	Position      m_at;
};

// ---------------------------------------------------------------------------
// Lexique (specification, paragraphe 2)
// ---------------------------------------------------------------------------

// Jetons du texte, chacun avec sa ligne et sa colonne. Une marque d'ordre UTF-8
// (EF BB BF) en tete du texte est ignoree, et les colonnes de la ligne 1 se
// comptent apres elle ; ailleurs, elle est un caractere inattendu. Une fin de
// ligne est un jeton Newline, sauf entre ( ) et entre [ ] ; la fin du texte vaut
// une fin de ligne ; le dernier jeton est End. Un QNOM "x.y" est un jeton Ident
// dont le texte contient le point. Un NOMBRE dont la valeur n'est pas finie
// (1e999) est refuse. Leve GrammarError (lexique).
std::vector<Token> TokenizeGrammar (std::string_view text, const std::string &source);

// Mots reserves : ni noms declares, ni noms lus.
bool IsReservedWord (const std::string &s);
// Fonctions du noyau (kCoreFunctions) : reservees, appelables.
bool IsBuiltinFunction (const std::string &s);

// ---------------------------------------------------------------------------
// Arbre d'une grammaire chargee
// ---------------------------------------------------------------------------

struct Located
{
	std::string name;
	Position    at;
};

struct ParameterDeclaration
{
	ParameterDomain domain;
	Position        at;            // mot "param"
	Position        nameAt;
	std::string     unit;          // vide si aucune
	Position        unitAt;
	std::string     defaultText;   // texte du defaut, tel que lu par ParameterValue
	Position        defaultAt;
	std::string     description;
};

struct HeadDeclaration
{
	enum class Kind { Let, Require };
	Kind                 kind = Kind::Let;
	Position             at;          // mot "let" ou "require"
	Located              name;        // Let
	std::vector<Located> parameters;  // Let : fonction si non vide
	ExprPtr              expr;
	Located              subject;     // Require : parametre cite
	std::string          message;     // Require
};

struct Formal
{
	Located name;
	Genre   genre = Genre::Num;
};

struct Placement
{
	enum class Kind { None, Translation, Frame };
	Kind                   kind = Kind::None;
	Position               at;            // "@"
	std::array<ExprPtr, 3> translation;
	Located                frame;
};

struct NamedArgument
{
	using Form = ArgumentForm;
	Located                  key;
	Form                     form = Form::Expr;
	std::vector<ExprPtr>     values;      // Expr : 1 ; Series : la suite ; Polygon : u
	std::vector<ExprPtr>     h;           // Polygon
	std::vector<std::string> kinds;       // Series
	Located                  unit;        // "m", "1", "ratio", "deg"
	bool                     convention = false;
	std::vector<Located>     sources;
};

struct Step
{
	enum class Kind { Symbol, Terminal, For, Each };
	Kind                       kind = Kind::Symbol;
	Position                   at;              // premier jeton : nom appele, "for" ou "each"
	Located                    name;            // symbole, terminal "x.y", ou terminal de suite (Each)
	bool                       hasArguments = false;
	std::vector<ExprPtr>       arguments;       // positionnels
	bool                       hasNamedArguments = false;
	std::vector<NamedArgument> namedArguments;  // Terminal
	Placement                  placement;       // Symbol, Terminal
	Position                   bindAt;          // "->" ; Terminal
	Located                    anchor;          // Terminal : vide sans liaison
	Located                    variable;        // For, Each
	ExprPtr                    from, to;        // For
	std::vector<Step>          body;            // For, Each
};

struct Rule
{
	Located             symbol;
	std::vector<Formal> formals;
	ExprPtr             guard;   // nul : toujours vrai
	std::vector<Step>   body;
};

struct SourceDeclaration
{
	Located     id;
	std::string label;
};

// Une ligne du fichier, dans l'ordre du texte : indice dans le tableau de son espece.
struct Line
{
	enum class Kind { Uses, Source, Parameter, Head, Axiom, Rule };
	Kind        kind = Kind::Rule;
	std::size_t index = 0;
};

struct GrammarTree
{
	std::string                       source;
	std::string                       id;         // "<nom>/v2"
	Position                          idAt;
	std::vector<Located>              uses;
	std::vector<SourceDeclaration>    sources;
	std::vector<ParameterDeclaration> parameters;
	std::vector<HeadDeclaration>      head;       // let et require, ordre du texte
	std::vector<Located>              axioms;     // une seule admise
	std::vector<Rule>                 rules;      // alternatives comprises, ordre du texte
	std::vector<Line>                 lines;      // ordre du texte
	std::shared_ptr<const LibraryRegistry> libraries;   // registre de la verification
};

// Lit et verifie `text` contre les bibliotheques de `libraries`. `source` nomme
// le document dans les erreurs (chemin, ou "embedded:..."). Leve GrammarError a
// la premiere faute ; std::invalid_argument si `libraries` est nul.
std::shared_ptr<const GrammarTree> LoadGrammar (std::string_view text, std::string source,
                                                std::shared_ptr<const LibraryRegistry> libraries);

} // namespace cgarchi::shape_grammar
