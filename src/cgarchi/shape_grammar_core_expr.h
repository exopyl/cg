#pragma once

// ============================================================================
//  Noyau des grammaires de formes : jetons, expressions, evaluateur, valeurs de
//  parametres
// ============================================================================
//
// Utilise par le chargeur du langage .grammar (shape_grammar_core_language.h).
// Le noyau n'inclut aucun en-tete de domaine (classical_*, gothic_*).
//
// Une faute levee ici est une ExprFault, sans nom de document : le chargeur la
// convertit en GrammarError.
//
// Expressions :
//
//   expr          = "if" expr "then" expr "else" expr | ou
//   ou            = et { "or" et }
//   et            = non { "and" non }
//   non           = "not" non | comparaison
//   comparaison   = additif [ ( "==" | "!=" | "<" | "<=" | ">" | ">=" ) additif ]
//   additif       = multiplicatif { ( "+" | "-" ) multiplicatif }
//   multiplicatif = unaire { ( "*" | "/" | "%" ) unaire }
//   unaire        = "-" unaire | primaire
//   primaire      = NOMBRE | CHAINE | "(" expr ")" | NOM [ "(" expr { "," expr } ")" ]
//
// Element de liste : expr, ou "each <i> in <a> .. <b> : <expr>".
//
// Profondeur d'une expression : nombre de constructions imbriquees sur le plus
// long chemin de la racine a une feuille. Chaque operateur (binaire, "-" unaire,
// "not", "if"), chaque appel, chaque paire de parentheses et chaque element
// "each" compte un niveau ; un nombre, une chaine, un nom n'en comptent aucun.
// Au-dela de kMaxDepth, l'analyse leve ExprFault Limit : les parcours recursifs
// de l'arbre (verification, evaluation, destruction) restent ainsi bornes.
//
// ============================================================================

#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace cgarchi::shape_grammar
{

// Profondeur maximale d'une expression (voir l'en-tete), d'une imbrication de
// blocs et d'une chaine d'appels de symboles (.grammar).
constexpr int kMaxDepth = 64;

// Plus grande valeur absolue d'une borne de boucle (for, element each de liste) :
// 2^53, jusqu'ou tout entier est un double exact. Une borne au-dela est une faute
// d'evaluation ; en deca, les iterations se comptent en entier 64 bits, et la
// variable prend chaque valeur entiere exactement.
constexpr double kMaxLoopBound = 9007199254740992.0;

// ---------------------------------------------------------------------------
// Fautes
// ---------------------------------------------------------------------------

class ExprFault : public std::invalid_argument
{
public:
	enum class Kind { Syntax, Limit, Evaluation, ParameterType, ParameterDomain };

	ExprFault (Kind kind, int line, int column, const std::string &motif);

	Kind               GetKind () const { return m_kind; }
	int                Line () const { return m_line; }
	int                Column () const { return m_column; }
	const std::string &Motif () const { return m_motif; }

private:
	Kind        m_kind = Kind::Syntax;
	int         m_line = 0;
	int         m_column = 0;
	std::string m_motif;
};

// ---------------------------------------------------------------------------
// Jetons
// ---------------------------------------------------------------------------

// Newline, GrammarId et End ne sont produits que par le lexique du .grammar.
enum class Tok { Ident, Number, String, Op, Newline, GrammarId, End };

struct Token
{
	Tok         kind = Tok::Op;
	std::string text;          // identifiant, operateur, chaine decodee, lexeme du nombre
	double      number = 0.0;
	int         line = 0;      // depuis 1
	int         column = 0;    // depuis 1 ; 0 : inconnue
};

bool IsIdentStart (char c);
bool IsIdentChar (char c);
bool IsDigit (char c);

// Curseur sur [begin, end) d'une suite de jetons. La position d'une faute est
// celle du jeton courant ; en fin de plage, celle du dernier jeton de la plage ;
// sur une plage vide, `line`.
class TokenCursor
{
public:
	TokenCursor (const std::vector<Token> &tokens, std::size_t begin, std::size_t end, int line)
		: m_t (tokens), m_begin (begin), m_i (begin), m_end (end), m_line (line) {}

	bool               AtEnd () const { return m_i >= m_end; }
	std::size_t        Index () const { return m_i; }
	void               Seek (std::size_t i) { m_i = i; }
	int                Line () const;
	int                Column () const;
	const Token       &Peek () const;
	bool               IsOp (const char *op) const;
	bool               IsWord (const char *w) const;
	const Token       &Next ();
	void               ExpectOp (const char *op);
	std::string        ExpectIdent (const char *what);
	std::string        ExpectString (const char *what);
	void               ExpectEnd ();
	std::string        Near () const;
	[[noreturn]] void  Fail (const std::string &motif) const;

private:
	const Token *Positioned () const;

	const std::vector<Token> &m_t;
	std::size_t               m_begin, m_i, m_end;
	int                       m_line;
};

// ---------------------------------------------------------------------------
// Expressions
// ---------------------------------------------------------------------------

struct Expr
{
	enum class Kind { Number, String, Name, Neg, Not, Binary, If, Call, Each };   // Each : element de liste seulement
	Kind                               kind = Kind::Number;
	double                             number = 0.0;
	std::string                        text;   // chaine, nom, operateur, fonction ; Each : variable
	std::vector<std::shared_ptr<Expr>> args;
	int                                line = 0;
	int                                column = 0;
	int                                depth = 0;   // 0 pour une feuille ; voir l'en-tete
};
using ExprPtr = std::shared_ptr<Expr>;

struct Value
{
	bool        isString = false;
	double      number = 0.0;
	std::string string;
};

// Fonctions du noyau et leur arite : seule liste des fonctions que l'evaluateur
// calcule lui-meme. Chacune a sa branche dans Evaluator::Eval.
struct CoreFunction
{
	const char *name;
	std::size_t arity;
};
inline constexpr CoreFunction kCoreFunctions[] = {
	{"min", 2}, {"max", 2}, {"floor", 1}, {"round", 1}, {"sqrt", 1},
};

// Arite de `name` dans kCoreFunctions ; 0 pour un nom hors du noyau.
std::size_t CoreFunctionArity (const std::string &name);

// Syntaxe des expressions, toujours fournie par l'appelant : le noyau n'en a pas
// par defaut. IsReserved designe les mots qui ne sont ni des noms ni des
// variables ; sa fonction est non nulle et fixee a la construction. Un appel vise
// un nom sans point et a au moins un argument ; l'analyse ne le resout pas (voir
// Evaluator::Eval).
class ExprSyntax
{
public:
	using Reserved = bool (*) (const std::string &);

	// Leve std::invalid_argument si `reservedWords` est nul. Constante avec un
	// argument non nul : une syntaxe peut etre constexpr.
	explicit constexpr ExprSyntax (Reserved reservedWords) : m_reserved (reservedWords)
	{
		if (!m_reserved)
			throw std::invalid_argument ("ExprSyntax : fonction des mots reserves nulle");
	}

	bool IsReserved (const std::string &word) const { return m_reserved (word); }

private:
	Reserved m_reserved;
};

class ExprParser
{
public:
	ExprParser (TokenCursor &c, const ExprSyntax &syntax) : m_c (c), m_syntax (syntax) {}

	ExprPtr Parse ();

private:
	// Ouvre un niveau d'imbrication pendant sa duree de vie ; leve ExprFault Limit
	// a la position de `at` si kMaxDepth niveaux sont deja ouverts.
	class Level
	{
	public:
		Level (ExprParser &p, const Token &at);
		~Level () { --m_p.m_nesting; }
		Level (const Level &) = delete;
		Level &operator= (const Level &) = delete;

	private:
		ExprParser &m_p;
	};

	ExprPtr Make (Expr::Kind k, const Token &at) const;
	ExprPtr Binary (const Token &op, ExprPtr a, ExprPtr b) const;
	ExprPtr Or ();
	ExprPtr And ();
	ExprPtr Not ();
	ExprPtr Compare ();
	ExprPtr Additive ();
	ExprPtr Multiplicative ();
	ExprPtr Unary ();
	ExprPtr Primary ();

	TokenCursor &m_c;
	ExprSyntax   m_syntax;
	int          m_nesting = 0;
};

ExprPtr              ParseListElement (TokenCursor &c, const ExprSyntax &syntax);
std::vector<ExprPtr> ParseExprList (TokenCursor &c, const ExprSyntax &syntax);

// Evaluation sur un environnement de noms : parametres, let, cles derivees.
// Les trois membres qui suivent `env` sont facultatifs ; le .grammar les fixe.
class Evaluator
{
public:
	std::map<std::string, Value> env;
	// Noms lus quand `env` ne les a pas.
	const std::map<std::string, Value> *globals = nullptr;
	// Appel d'une fonction hors de kCoreFunctions : rend sa valeur, ses arguments
	// etant evalues par `caller`. Sans resolveur, un tel appel est une faute
	// d'evaluation.
	std::function<Value (const Expr &call, const Evaluator &caller)> call;
	// Nom absent de `env` et de `globals`, appele avant la faute d'evaluation : il
	// peut lever sa propre faute.
	std::function<void (const Expr &name)> unbound;

	// Une fonction du noyau appelee avec une autre arite que celle de
	// kCoreFunctions est une faute d'evaluation, avant toute lecture d'argument.
	Value  Eval (const Expr &e) const;
	double Number (const Expr &e) const;
	bool   Truth (const Expr &e) const { return Number (e) != 0.0; }

	// Liste de nombres, elements "each" developpes ; la variable de boucle est
	// liee le temps de son corps et ne masque aucun nom. Bornes d'un element each,
	// dans cet ordre : entieres, de valeur absolue au plus kMaxLoopBound, au plus
	// 100 001 valeurs ; ExprFault Evaluation sinon.
	std::vector<double> Numbers (const std::vector<ExprPtr> &list);

private:
	static Value Num (double x, int line);
	Value        EvalBinary (const Expr &e) const;
};

// ---------------------------------------------------------------------------
// Valeurs de parametres, en texte
// ---------------------------------------------------------------------------

struct ParameterDomain
{
	enum class Kind { Enum, Int, Real };

	std::string              name;
	Kind                     kind = Kind::Real;
	std::vector<std::string> choices;   // Enum
	double                   min = 0.0;  // Int, Real : bornes comprises
	double                   max = 0.0;
};

// Signe facultatif puis chiffres seulement, puis strtod, fini.
bool ParseInteger (const std::string &s, double &out);
// strtod sur tout le texte, sans errno, fini.
bool ParseReal (const std::string &s, double &out);

// Valide `text` contre le domaine ; rend la valeur d'expression. Leve ExprFault
// ParameterType (entier ou nombre attendu) ou ParameterDomain (hors bornes, hors
// enumeration), a la ligne `line`.
Value ParameterValue (const ParameterDomain &p, const std::string &text, int line);

} // namespace cgarchi::shape_grammar
