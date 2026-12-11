// Grammaire du temple : analyse, derivation, document "monument/v25".
// Contrat et langage : classical_temple_grammar.h.

#include <cgarchi/classical_temple_grammar.h>

#include <array>
#include <cctype>
#include <cerrno>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <set>
#include <sstream>

#include <nlohmann/json.hpp>

namespace cgarchi::classical
{

TempleGrammarError::TempleGrammarError (int line, const std::string &what)
	: std::invalid_argument ("grammaire, l. " + std::to_string (line) + " : " + what), m_line (line)
{
}

namespace
{

using nlohmann::ordered_json;

constexpr const char *kDerivedBy = "src/cgarchi/classical_temple_grammar.cpp";
constexpr const char *kMonumentSchemaName = "monument/v25";
// Mots du lecteur du monument (classical_monument.cpp, kStatusNames, kUnitNames), en octets UTF-8.
constexpr const char *kStatusDeduced = "d\303\251duit";
constexpr const char *kStatusConvention = "convention";
constexpr const char *kStatusMissing = "manquant";
constexpr const char *kUnitDegree = "\302\260";

[[noreturn]] void Fail (int line, const std::string &what)
{
	throw TempleGrammarError (line, what);
}

// ---------------------------------------------------------------------------
// Lexique
// ---------------------------------------------------------------------------

enum class Tok { Ident, Number, String, Op };

struct Token
{
	Tok         kind = Tok::Op;
	std::string text;          // identifiant, operateur, chaine decodee, lexeme du nombre
	double      number = 0.0;
};

bool IsIdentStart (char c) { return std::isalpha (static_cast<unsigned char> (c)) || c == '_'; }
bool IsIdentChar (char c) { return std::isalnum (static_cast<unsigned char> (c)) || c == '_'; }
bool IsDigit (char c) { return std::isdigit (static_cast<unsigned char> (c)) != 0; }

// Ligne sans son commentaire ('#' hors chaine).
std::string_view StripComment (std::string_view line)
{
	bool inString = false;
	for (std::size_t i = 0; i < line.size (); ++i)
	{
		if (line[i] == '"')
			inString = !inString;
		else if (line[i] == '#' && !inString)
			return line.substr (0, i);
	}
	return line;
}

std::string Trim (std::string_view s)
{
	std::size_t b = 0, e = s.size ();
	while (b < e && std::isspace (static_cast<unsigned char> (s[b]))) ++b;
	while (e > b && std::isspace (static_cast<unsigned char> (s[e - 1]))) --e;
	return std::string (s.substr (b, e - b));
}

std::vector<Token> Lex (std::string_view line, int lineNo)
{
	static const std::array<const char *, 7> kLongOps = {"-->", "=>", "==", "!=", "<=", ">=", ".."};
	std::vector<Token> out;
	std::size_t i = 0;
	while (i < line.size ())
	{
		const char c = line[i];
		if (std::isspace (static_cast<unsigned char> (c))) { ++i; continue; }
		if (IsIdentStart (c))
		{
			// Identifiant, segments joints par '.' : "columns.height".
			std::size_t j = i;
			for (;;)
			{
				while (j < line.size () && IsIdentChar (line[j])) ++j;
				if (j + 1 < line.size () && line[j] == '.' && IsIdentStart (line[j + 1])) { ++j; continue; }
				break;
			}
			out.push_back ({Tok::Ident, std::string (line.substr (i, j - i)), 0.0});
			i = j;
			continue;
		}
		if (IsDigit (c) || (c == '.' && i + 1 < line.size () && IsDigit (line[i + 1])))
		{
			std::size_t j = i;
			while (j < line.size () && IsDigit (line[j])) ++j;
			// Un '.' n'est decimal que suivi d'un chiffre : "4..12" est 4, "..", 12.
			if (j + 1 < line.size () && line[j] == '.' && IsDigit (line[j + 1]))
			{
				++j;
				while (j < line.size () && IsDigit (line[j])) ++j;
			}
			if (j < line.size () && (line[j] == 'e' || line[j] == 'E'))
			{
				std::size_t k = j + 1;
				if (k < line.size () && (line[k] == '+' || line[k] == '-')) ++k;
				if (k < line.size () && IsDigit (line[k]))
				{
					j = k;
					while (j < line.size () && IsDigit (line[j])) ++j;
				}
			}
			const std::string lexeme (line.substr (i, j - i));
			out.push_back ({Tok::Number, lexeme, std::strtod (lexeme.c_str (), nullptr)});
			i = j;
			continue;
		}
		if (c == '"')
		{
			std::string s;
			std::size_t j = i + 1;
			bool closed = false;
			while (j < line.size ())
			{
				if (line[j] == '\\' && j + 1 < line.size () && line[j + 1] == '"') { s += '"'; j += 2; continue; }
				if (line[j] == '"') { closed = true; ++j; break; }
				s += line[j++];
			}
			if (!closed)
				Fail (lineNo, "chaine non fermee");
			out.push_back ({Tok::String, s, 0.0});
			i = j;
			continue;
		}
		bool matched = false;
		for (const char *op : kLongOps)
		{
			const std::string_view o (op);
			if (line.substr (i, o.size ()) == o)
			{
				out.push_back ({Tok::Op, std::string (o), 0.0});
				i += o.size ();
				matched = true;
				break;
			}
		}
		if (matched)
			continue;
		if (std::string_view ("+-*/%()[],<>={}:@").find (c) != std::string_view::npos)
		{
			out.push_back ({Tok::Op, std::string (1, c), 0.0});
			++i;
			continue;
		}
		Fail (lineNo, std::string ("caractere inattendu '") + c + "'");
	}
	return out;
}

// ---------------------------------------------------------------------------
// Expressions
// ---------------------------------------------------------------------------

struct Expr
{
	enum class Kind { Number, String, Name, Neg, Not, Binary, If, Call, Each };   // Each : element de liste seulement
	Kind                               kind = Kind::Number;
	double                             number = 0.0;
	std::string                        text;   // chaine, nom, operateur, fonction
	std::vector<std::shared_ptr<Expr>> args;
	int                                line = 0;
};
using ExprPtr = std::shared_ptr<Expr>;

struct Value
{
	bool        isString = false;
	double      number = 0.0;
	std::string string;
};

class TokenCursor
{
public:
	TokenCursor (const std::vector<Token> &tokens, std::size_t begin, std::size_t end, int line)
		: m_t (tokens), m_i (begin), m_end (end), m_line (line) {}

	bool AtEnd () const { return m_i >= m_end; }
	std::size_t Index () const { return m_i; }
	int Line () const { return m_line; }
	const Token &Peek () const
	{
		if (AtEnd ()) Fail (m_line, "fin de ligne inattendue");
		return m_t[m_i];
	}
	bool IsOp (const char *op) const { return !AtEnd () && m_t[m_i].kind == Tok::Op && m_t[m_i].text == op; }
	bool IsWord (const char *w) const { return !AtEnd () && m_t[m_i].kind == Tok::Ident && m_t[m_i].text == w; }
	const Token &Next () { const Token &t = Peek (); ++m_i; return t; }
	void ExpectOp (const char *op)
	{
		if (!IsOp (op))
			Fail (m_line, std::string ("'") + op + "' attendu" + Near ());
		++m_i;
	}
	std::string ExpectIdent (const char *what)
	{
		if (AtEnd () || m_t[m_i].kind != Tok::Ident)
			Fail (m_line, std::string (what) + " attendu" + Near ());
		return m_t[m_i++].text;
	}
	std::string ExpectString (const char *what)
	{
		if (AtEnd () || m_t[m_i].kind != Tok::String)
			Fail (m_line, std::string (what) + " attendu (chaine entre guillemets)" + Near ());
		return m_t[m_i++].text;
	}
	void ExpectEnd ()
	{
		if (!AtEnd ())
			Fail (m_line, "texte en trop" + Near ());
	}
	std::string Near () const { return AtEnd () ? " en fin de ligne" : " pres de '" + m_t[m_i].text + "'"; }

private:
	const std::vector<Token> &m_t;
	std::size_t m_i, m_end;
	int m_line;
};

bool IsKeyword (const std::string &s)
{
	return s == "if" || s == "then" || s == "else" || s == "and" || s == "or" || s == "not" || s == "each" || s == "in";
}

class ExprParser
{
public:
	explicit ExprParser (TokenCursor &c) : m_c (c) {}

	ExprPtr Parse ()
	{
		if (m_c.IsWord ("if"))
		{
			m_c.Next ();
			ExprPtr e = Make (Expr::Kind::If);
			e->args.push_back (Parse ());
			if (!m_c.IsWord ("then")) Fail (m_c.Line (), "'then' attendu" + m_c.Near ());
			m_c.Next ();
			e->args.push_back (Parse ());
			if (!m_c.IsWord ("else")) Fail (m_c.Line (), "'else' attendu" + m_c.Near ());
			m_c.Next ();
			e->args.push_back (Parse ());
			return e;
		}
		return Or ();
	}

private:
	ExprPtr Make (Expr::Kind k) const
	{
		ExprPtr e = std::make_shared<Expr> ();
		e->kind = k;
		e->line = m_c.Line ();
		return e;
	}
	ExprPtr Binary (const std::string &op, ExprPtr a, ExprPtr b) const
	{
		ExprPtr e = Make (Expr::Kind::Binary);
		e->text = op;
		e->args = {std::move (a), std::move (b)};
		return e;
	}
	ExprPtr Or ()
	{
		ExprPtr e = And ();
		while (m_c.IsWord ("or")) { m_c.Next (); e = Binary ("or", e, And ()); }
		return e;
	}
	ExprPtr And ()
	{
		ExprPtr e = Not ();
		while (m_c.IsWord ("and")) { m_c.Next (); e = Binary ("and", e, Not ()); }
		return e;
	}
	ExprPtr Not ()
	{
		if (m_c.IsWord ("not"))
		{
			m_c.Next ();
			ExprPtr e = Make (Expr::Kind::Not);
			e->args.push_back (Not ());
			return e;
		}
		return Compare ();
	}
	ExprPtr Compare ()
	{
		ExprPtr e = Additive ();
		for (const char *op : {"==", "!=", "<=", ">=", "<", ">"})
			if (m_c.IsOp (op))
			{
				m_c.Next ();
				return Binary (op, e, Additive ());
			}
		return e;
	}
	ExprPtr Additive ()
	{
		ExprPtr e = Multiplicative ();
		while (m_c.IsOp ("+") || m_c.IsOp ("-"))
		{
			const std::string op = m_c.Next ().text;
			e = Binary (op, e, Multiplicative ());
		}
		return e;
	}
	ExprPtr Multiplicative ()
	{
		ExprPtr e = Unary ();
		while (m_c.IsOp ("*") || m_c.IsOp ("/") || m_c.IsOp ("%"))
		{
			const std::string op = m_c.Next ().text;
			e = Binary (op, e, Unary ());
		}
		return e;
	}
	ExprPtr Unary ()
	{
		if (m_c.IsOp ("-"))
		{
			m_c.Next ();
			ExprPtr e = Make (Expr::Kind::Neg);
			e->args.push_back (Unary ());
			return e;
		}
		return Primary ();
	}
	ExprPtr Primary ()
	{
		const Token &t = m_c.Peek ();
		if (t.kind == Tok::Number)
		{
			m_c.Next ();
			ExprPtr e = Make (Expr::Kind::Number);
			e->number = t.number;
			return e;
		}
		if (t.kind == Tok::String)
		{
			m_c.Next ();
			ExprPtr e = Make (Expr::Kind::String);
			e->text = t.text;
			return e;
		}
		if (t.kind == Tok::Op && t.text == "(")
		{
			m_c.Next ();
			ExprPtr e = Parse ();
			m_c.ExpectOp (")");
			return e;
		}
		if (t.kind == Tok::Ident && !IsKeyword (t.text))
		{
			m_c.Next ();
			if (m_c.IsOp ("("))
			{
				m_c.Next ();
				ExprPtr e = Make (Expr::Kind::Call);
				e->text = t.text;
				if (!m_c.IsOp (")"))
				{
					e->args.push_back (Parse ());
					while (m_c.IsOp (",")) { m_c.Next (); e->args.push_back (Parse ()); }
				}
				m_c.ExpectOp (")");
				static const std::map<std::string, std::size_t> kArity = {
					{"min", 2}, {"max", 2}, {"floor", 1}, {"round", 1}, {"sqrt", 1}};
				const auto it = kArity.find (e->text);
				if (it == kArity.end ())
					Fail (m_c.Line (), "fonction inconnue '" + e->text + "' (min, max, floor, round, sqrt)");
				if (it->second != e->args.size ())
					Fail (m_c.Line (), "'" + e->text + "' attend " + std::to_string (it->second) + " argument(s)");
				return e;
			}
			ExprPtr e = Make (Expr::Kind::Name);
			e->text = t.text;
			return e;
		}
		Fail (m_c.Line (), "expression attendue" + m_c.Near ());
	}

	TokenCursor &m_c;
};

// ---------------------------------------------------------------------------
// Grammaire analysee
// ---------------------------------------------------------------------------

struct Assignment
{
	enum class Form { Scalar, Series, Polygon, Missing, Control };   // Control : {values, readme}, bloc controls
	int                      line = 0;
	std::string              key;
	Form                     form = Form::Scalar;
	std::vector<ExprPtr>     values;   // Scalar : 1 ; Series : la suite ; Polygon : u
	std::vector<ExprPtr>     h;        // Polygon
	std::vector<std::string> kinds;    // Series
	std::string              unit;     // mot du document : "m", "1", "ratio", "°"
	bool                     convention = false;
	std::vector<std::string> sources;
};

struct Rule
{
	int                     line = 0;
	std::string             symbol;
	ExprPtr                 guard;   // nul : toujours vraie
	bool                    terminal = false;
	std::vector<std::string> rhs;     // production
	std::string             block;   // terminale
	std::vector<Assignment> assignments;
};

// Instruction evaluee avant la derivation, dans l'ordre du fichier.
struct TopLevel
{
	enum class Kind { Let, Require };
	Kind        kind = Kind::Let;
	int         line = 0;
	std::string name;      // Let
	std::string message;   // Require
	ExprPtr     expr;
};

} // namespace

struct TempleGrammar::Impl
{
	std::string                                 id, monument, documentName, sha256;
	std::uint64_t                               bytes = 0;
	std::vector<std::pair<std::string, std::string>> sources;
	std::vector<TempleGrammarParameter>         parameters;
	std::vector<TopLevel>                       topLevel;
	std::string                                 axiom;
	int                                         axiomLine = 0;
	std::map<std::string, std::vector<Rule>>    rules;
};

namespace
{

const char *UnitWord (const std::string &u, int line)
{
	if (u == "m") return "m";
	if (u == "1") return "1";
	if (u == "ratio") return "ratio";
	if (u == "deg") return kUnitDegree;
	Fail (line, "unite inconnue '" + u + "' (m, 1, ratio, deg)");
}

bool ParseInteger (const std::string &s, double &out)
{
	if (s.empty ()) return false;
	std::size_t i = (s[0] == '-' || s[0] == '+') ? 1 : 0;
	if (i == s.size ()) return false;
	for (std::size_t k = i; k < s.size (); ++k)
		if (!IsDigit (s[k])) return false;
	out = std::strtod (s.c_str (), nullptr);
	return std::isfinite (out);
}

bool ParseReal (const std::string &s, double &out)
{
	if (s.empty ()) return false;
	char *end = nullptr;
	errno = 0;
	out = std::strtod (s.c_str (), &end);
	return end == s.c_str () + s.size () && errno == 0 && std::isfinite (out);
}

// Valide `text` contre le domaine du parametre ; rend la valeur d'expression.
Value ParameterValue (const TempleGrammarParameter &p, const std::string &text, int line)
{
	Value v;
	switch (p.kind)
	{
	case TempleGrammarParameter::Kind::Enum:
	{
		bool ok = false;
		std::string list;
		for (const std::string &c : p.choices)
		{
			ok = ok || c == text;
			list += (list.empty () ? "" : ", ") + c;
		}
		if (!ok)
			Fail (line, "parametre '" + p.name + "' : '" + text + "' hors de {" + list + "}");
		v.isString = true;
		v.string = text;
		return v;
	}
	case TempleGrammarParameter::Kind::Int:
		if (!ParseInteger (text, v.number))
			Fail (line, "parametre '" + p.name + "' : entier attendu, lu '" + text + "'");
		break;
	case TempleGrammarParameter::Kind::Real:
		if (!ParseReal (text, v.number))
			Fail (line, "parametre '" + p.name + "' : nombre attendu, lu '" + text + "'");
		break;
	}
	if (v.number < p.min || v.number > p.max)
	{
		std::ostringstream os;
		os << "parametre '" << p.name << "' : " << text << " hors de [" << p.min << ", " << p.max << "]";
		Fail (line, os.str ());
	}
	return v;
}

// Element de liste : <expr>, ou "each <i> in <a>..<b> : <expr>", une valeur
// par entier i de a a b compris (aucune si b < a).
ExprPtr ParseListElement (TokenCursor &c)
{
	if (!c.IsWord ("each"))
		return ExprParser (c).Parse ();
	c.Next ();
	auto e = std::make_shared<Expr> ();
	e->kind = Expr::Kind::Each;
	e->line = c.Line ();
	e->text = c.ExpectIdent ("variable");
	if (e->text.find ('.') != std::string::npos || IsKeyword (e->text))
		Fail (c.Line (), "variable invalide '" + e->text + "'");
	if (!c.IsWord ("in")) Fail (c.Line (), "'in' attendu" + c.Near ());
	c.Next ();
	e->args.push_back (ExprParser (c).Parse ());
	c.ExpectOp ("..");
	e->args.push_back (ExprParser (c).Parse ());
	c.ExpectOp (":");
	e->args.push_back (ExprParser (c).Parse ());
	return e;
}

std::vector<ExprPtr> ParseExprList (TokenCursor &c)
{
	std::vector<ExprPtr> out;
	c.ExpectOp ("[");
	if (!c.IsOp ("]"))
	{
		out.push_back (ParseListElement (c));
		while (c.IsOp (",")) { c.Next (); out.push_back (ParseListElement (c)); }
	}
	c.ExpectOp ("]");
	return out;
}

Assignment ParseAssignment (const std::vector<Token> &t, int line)
{
	TokenCursor c (t, 0, t.size (), line);
	Assignment a;
	a.line = line;
	a.key = c.ExpectIdent ("cle");
	if (a.key.find ('.') != std::string::npos)
		Fail (line, "cle '" + a.key + "' : nom simple attendu, le bloc est celui de la regle");
	c.ExpectOp ("=");
	if (c.IsWord ("manquant"))
	{
		c.Next ();
		a.form = Assignment::Form::Missing;
	}
	else if (c.IsWord ("controle"))
	{
		// Valeur de controle : liste sans unite, ni statut, ni source.
		c.Next ();
		a.form = Assignment::Form::Control;
		a.values = ParseExprList (c);
		c.ExpectEnd ();
		if (a.values.empty ())
			Fail (line, "controle : liste vide");
		return a;
	}
	else if (c.IsWord ("serie"))
	{
		c.Next ();
		a.form = Assignment::Form::Series;
		a.values = ParseExprList (c);
		if (!c.IsWord ("kinds")) Fail (line, "'kinds' attendu apres la suite" + c.Near ());
		c.Next ();
		c.ExpectOp ("[");
		a.kinds.push_back (c.ExpectString ("mot"));
		while (c.IsOp (",")) { c.Next (); a.kinds.push_back (c.ExpectString ("mot")); }
		c.ExpectOp ("]");
	}
	else if (c.IsWord ("polygone"))
	{
		c.Next ();
		a.form = Assignment::Form::Polygon;
		if (!c.IsWord ("u")) Fail (line, "'u' attendu" + c.Near ());
		c.Next ();
		a.values = ParseExprList (c);
		if (!c.IsWord ("h")) Fail (line, "'h' attendu" + c.Near ());
		c.Next ();
		a.h = ParseExprList (c);
	}
	else
	{
		a.values.push_back (ExprParser (c).Parse ());
	}
	// Unite : un mot, ou le nombre 1.
	if (c.AtEnd ())
		Fail (line, "unite attendue (m, 1, ratio, deg)");
	const Token &u = c.Next ();
	if (u.kind == Tok::Number && u.text == "1")
		a.unit = "1";
	else if (u.kind == Tok::Ident)
		a.unit = UnitWord (u.text, line);
	else
		Fail (line, "unite attendue (m, 1, ratio, deg), lu '" + u.text + "'");
	if (c.IsWord ("convention"))
	{
		c.Next ();
		a.convention = true;
	}
	if (c.IsOp ("@"))
	{
		c.Next ();
		a.sources.push_back (c.ExpectIdent ("source"));
		while (c.IsOp (",")) { c.Next (); a.sources.push_back (c.ExpectIdent ("source")); }
	}
	c.ExpectEnd ();
	if (a.form == Assignment::Form::Missing && (a.convention || !a.sources.empty ()))
		Fail (line, "une valeur manquante n'a ni statut convention ni source");
	if (a.unit == "1" && a.form != Assignment::Form::Scalar && a.form != Assignment::Form::Missing)
		Fail (line, "l'unite 1 (compte) ne vaut que pour une valeur simple");
	return a;
}

// Noms cites par une expression : "bloc.cle" exigent un bloc derive plus tot,
// les autres un parametre ou un let. Verifie a l'evaluation, pas ici.

} // namespace

// ---------------------------------------------------------------------------
// Analyse
// ---------------------------------------------------------------------------

TempleGrammar TempleGrammar::Parse (std::string_view text, std::string documentName)
{
	auto impl = std::make_shared<Impl> ();
	impl->documentName = std::move (documentName);
	impl->sha256 = TempleGrammarSha256 (text);
	impl->bytes = text.size ();

	std::set<std::string> names;   // parametres et let
	std::set<std::string> sourceIds;
	Rule *openBlock = nullptr;
	std::set<std::string> openKeys;
	int grammarLine = 0, monumentLine = 0;

	int lineNo = 0;
	std::size_t pos = 0;
	while (pos <= text.size ())
	{
		const std::size_t eol = text.find ('\n', pos);
		std::string_view raw = text.substr (pos, eol == std::string_view::npos ? std::string_view::npos : eol - pos);
		pos = (eol == std::string_view::npos) ? text.size () + 1 : eol + 1;
		++lineNo;
		if (!raw.empty () && raw.back () == '\r') raw.remove_suffix (1);
		const std::string line = Trim (StripComment (raw));
		if (line.empty ())
			continue;

		if (openBlock)
		{
			if (line == "}")
			{
				openBlock = nullptr;
				openKeys.clear ();
				continue;
			}
			Assignment a = ParseAssignment (Lex (line, lineNo), lineNo);
			if (!openKeys.insert (a.key).second)
				Fail (lineNo, "cle '" + a.key + "' deja donnee dans le bloc '" + openBlock->block + "'");
			openBlock->assignments.push_back (std::move (a));
			continue;
		}

		// "grammar" : identifiant brut, il contient '-' et '/'.
		if (line.rfind ("grammar ", 0) == 0)
		{
			if (grammarLine) Fail (lineNo, "'grammar' deja donne l. " + std::to_string (grammarLine));
			impl->id = Trim (std::string_view (line).substr (8));
			if (impl->id != kTempleGrammarSchema)
				Fail (lineNo, "grammaire '" + impl->id + "' inconnue (attendu " + kTempleGrammarSchema + ")");
			grammarLine = lineNo;
			continue;
		}

		const std::vector<Token> t = Lex (line, lineNo);
		TokenCursor c (t, 0, t.size (), lineNo);
		const Token &first = c.Peek ();
		if (first.kind != Tok::Ident)
			Fail (lineNo, "instruction attendue" + c.Near ());

		if (first.text == "monument")
		{
			c.Next ();
			if (monumentLine) Fail (lineNo, "'monument' deja donne l. " + std::to_string (monumentLine));
			impl->monument = c.ExpectString ("nom du monument");
			c.ExpectEnd ();
			monumentLine = lineNo;
		}
		else if (first.text == "source")
		{
			c.Next ();
			const std::string id = c.ExpectIdent ("identifiant de source");
			const std::string label = c.ExpectString ("libelle de la source");
			c.ExpectEnd ();
			if (!sourceIds.insert (id).second)
				Fail (lineNo, "source '" + id + "' deja declaree");
			impl->sources.emplace_back (id, label);
		}
		else if (first.text == "param")
		{
			c.Next ();
			TempleGrammarParameter p;
			p.line = lineNo;
			p.name = c.ExpectIdent ("nom du parametre");
			if (p.name.find ('.') != std::string::npos || IsKeyword (p.name))
				Fail (lineNo, "nom de parametre invalide '" + p.name + "'");
			c.ExpectOp (":");
			const std::string kind = c.ExpectIdent ("type (enum, int, real)");
			if (kind == "enum")
			{
				p.kind = TempleGrammarParameter::Kind::Enum;
				while (!c.IsOp ("="))
					p.choices.push_back (c.ExpectIdent ("valeur de l'enum"));
				if (p.choices.empty ())
					Fail (lineNo, "enum sans valeur");
			}
			else if (kind == "int" || kind == "real")
			{
				p.kind = kind == "int" ? TempleGrammarParameter::Kind::Int : TempleGrammarParameter::Kind::Real;
				if (c.AtEnd () || c.Peek ().kind != Tok::Number) Fail (lineNo, "borne basse attendue" + c.Near ());
				p.min = c.Next ().number;
				c.ExpectOp ("..");
				if (c.AtEnd () || c.Peek ().kind != Tok::Number) Fail (lineNo, "borne haute attendue" + c.Near ());
				p.max = c.Next ().number;
				if (!(p.min <= p.max))
					Fail (lineNo, "bornes inversees");
			}
			else
				Fail (lineNo, "type '" + kind + "' inconnu (enum, int, real)");
			c.ExpectOp ("=");
			const Token &d = c.Next ();
			if (d.kind != Tok::Ident && d.kind != Tok::Number)
				Fail (lineNo, "valeur par defaut attendue");
			p.defaultValue = d.text;
			p.description = c.ExpectString ("description");
			c.ExpectEnd ();
			ParameterValue (p, p.defaultValue, lineNo);   // le defaut est dans le domaine
			if (!names.insert (p.name).second)
				Fail (lineNo, "nom '" + p.name + "' deja defini");
			impl->parameters.push_back (std::move (p));
		}
		else if (first.text == "require")
		{
			// La chaine finale est le message ; l'expression la precede.
			if (t.size () < 3 || t.back ().kind != Tok::String)
				Fail (lineNo, "require <expr> \"<message>\" attendu");
			TokenCursor e (t, 1, t.size () - 1, lineNo);
			TopLevel r;
			r.kind = TopLevel::Kind::Require;
			r.line = lineNo;
			r.expr = ExprParser (e).Parse ();
			e.ExpectEnd ();
			r.message = t.back ().text;
			impl->topLevel.push_back (std::move (r));
		}
		else if (first.text == "let")
		{
			c.Next ();
			TopLevel l;
			l.kind = TopLevel::Kind::Let;
			l.line = lineNo;
			l.name = c.ExpectIdent ("nom");
			if (l.name.find ('.') != std::string::npos || IsKeyword (l.name))
				Fail (lineNo, "nom invalide '" + l.name + "'");
			c.ExpectOp ("=");
			l.expr = ExprParser (c).Parse ();
			c.ExpectEnd ();
			if (!names.insert (l.name).second)
				Fail (lineNo, "nom '" + l.name + "' deja defini");
			impl->topLevel.push_back (std::move (l));
		}
		else if (first.text == "axiom")
		{
			c.Next ();
			if (impl->axiomLine) Fail (lineNo, "'axiom' deja donne l. " + std::to_string (impl->axiomLine));
			impl->axiom = c.ExpectIdent ("symbole");
			c.ExpectEnd ();
			impl->axiomLine = lineNo;
		}
		else
		{
			// Regle : <Symbole> [: <garde>] --> ... | => <bloc> {
			Rule r;
			r.line = lineNo;
			r.symbol = c.ExpectIdent ("symbole");
			std::size_t arrow = t.size ();
			for (std::size_t k = c.Index (); k < t.size (); ++k)
				if (t[k].kind == Tok::Op && (t[k].text == "-->" || t[k].text == "=>")) { arrow = k; break; }
			if (arrow == t.size ())
				Fail (lineNo, "instruction inconnue '" + r.symbol + "' (ni mot-cle, ni regle '-->' ou '=>')");
			if (c.IsOp (":"))
			{
				c.Next ();
				TokenCursor g (t, c.Index (), arrow, lineNo);
				r.guard = ExprParser (g).Parse ();
				g.ExpectEnd ();
			}
			else if (c.Index () != arrow)
				Fail (lineNo, "':' <garde> ou fleche attendu" + c.Near ());
			TokenCursor rest (t, arrow, t.size (), lineNo);
			if (rest.Next ().text == "-->")
			{
				while (!rest.AtEnd ())
					r.rhs.push_back (rest.ExpectIdent ("symbole"));
				if (r.rhs.empty ())
					Fail (lineNo, "production vide");
			}
			else
			{
				r.terminal = true;
				r.block = rest.ExpectIdent ("bloc du document");
				rest.ExpectOp ("{");
				rest.ExpectEnd ();
			}
			std::vector<Rule> &alternatives = impl->rules[r.symbol];
			alternatives.push_back (std::move (r));
			if (alternatives.back ().terminal)
				openBlock = &alternatives.back ();
		}
	}
	if (openBlock)
		Fail (openBlock->line, "bloc '" + openBlock->block + "' non ferme");
	if (!grammarLine) Fail (0, "'grammar' absent");
	if (!monumentLine) Fail (0, "'monument' absent");
	if (!impl->axiomLine) Fail (0, "'axiom' absent");
	if (!impl->rules.count (impl->axiom))
		Fail (impl->axiomLine, "axiome '" + impl->axiom + "' sans regle");
	for (const auto &[symbol, alternatives] : impl->rules)
		for (const Rule &r : alternatives)
		{
			for (const std::string &s : r.rhs)
				if (!impl->rules.count (s))
					Fail (r.line, "symbole '" + s + "' sans regle");
			for (const Assignment &a : r.assignments)
				for (const std::string &s : a.sources)
					if (!sourceIds.count (s))
						Fail (a.line, "source '" + s + "' non declaree");
		}
	return TempleGrammar (std::move (impl));
}

const std::string &TempleGrammar::Id () const { return m_impl->id; }
const std::string &TempleGrammar::Monument () const { return m_impl->monument; }
const std::vector<TempleGrammarParameter> &TempleGrammar::Parameters () const { return m_impl->parameters; }

TempleGrammarParameters TempleGrammar::Defaults () const
{
	TempleGrammarParameters out;
	for (const TempleGrammarParameter &p : m_impl->parameters)
		out[p.name] = p.defaultValue;
	return out;
}

// ---------------------------------------------------------------------------
// Derivation
// ---------------------------------------------------------------------------

namespace
{

class Evaluator
{
public:
	std::map<std::string, Value> env;

	Value Eval (const Expr &e) const
	{
		switch (e.kind)
		{
		case Expr::Kind::Number:
		{
			Value v;
			v.number = e.number;
			return v;
		}
		case Expr::Kind::String:
		{
			Value v;
			v.isString = true;
			v.string = e.text;
			return v;
		}
		case Expr::Kind::Name:
		{
			const auto it = env.find (e.text);
			if (it == env.end ())
				Fail (e.line, "nom inconnu '" + e.text + "'" +
				              (e.text.find ('.') != std::string::npos ? " (cle pas encore derivee ?)" : ""));
			return it->second;
		}
		case Expr::Kind::Neg:
			return Num (-Number (*e.args[0]), e.line);
		case Expr::Kind::Not:
			return Num (Truth (*e.args[0]) ? 0.0 : 1.0, e.line);
		case Expr::Kind::If:
			return Truth (*e.args[0]) ? Eval (*e.args[1]) : Eval (*e.args[2]);
		case Expr::Kind::Call:
		{
			const double a = Number (*e.args[0]);
			if (e.text == "floor") return Num (std::floor (a), e.line);
			if (e.text == "round") return Num (std::round (a), e.line);
			if (e.text == "sqrt")
			{
				if (a < 0.0) Fail (e.line, "sqrt d'un nombre negatif");
				return Num (std::sqrt (a), e.line);
			}
			const double b = Number (*e.args[1]);
			return Num (e.text == "min" ? std::min (a, b) : std::max (a, b), e.line);
		}
		case Expr::Kind::Binary:
			return EvalBinary (e);
		case Expr::Kind::Each:
			Fail (e.line, "'each' hors d'une liste");
		}
		Fail (e.line, "expression invalide");
	}

	double Number (const Expr &e) const
	{
		const Value v = Eval (e);
		if (v.isString)
			Fail (e.line, "nombre attendu, chaine \"" + v.string + "\"");
		return v.number;
	}

	bool Truth (const Expr &e) const { return Number (e) != 0.0; }

	// Liste de nombres, elements "each" developpes ; la variable de boucle est
	// liee le temps de son corps et ne masque aucun nom.
	std::vector<double> Numbers (const std::vector<ExprPtr> &list)
	{
		std::vector<double> out;
		for (const ExprPtr &e : list)
		{
			if (e->kind != Expr::Kind::Each)
			{
				out.push_back (Number (*e));
				continue;
			}
			const double from = Number (*e->args[0]), to = Number (*e->args[1]);
			if (from != std::floor (from) || to != std::floor (to))
				Fail (e->line, "each : bornes entieres attendues");
			if (to - from > 100000.0)
				Fail (e->line, "each : plus de 100 000 valeurs");
			if (env.count (e->text))
				Fail (e->line, "each : la variable '" + e->text + "' masquerait un nom");
			for (double i = from; i <= to; i += 1.0)
			{
				Value v;
				v.number = i;
				env[e->text] = v;
				out.push_back (Number (*e->args[2]));
			}
			env.erase (e->text);
		}
		return out;
	}

private:
	static Value Num (double x, int line)
	{
		if (!std::isfinite (x))
			Fail (line, "resultat non fini");
		Value v;
		v.number = x;
		return v;
	}

	Value EvalBinary (const Expr &e) const
	{
		const std::string &op = e.text;
		if (op == "and") return Num (Truth (*e.args[0]) && Truth (*e.args[1]) ? 1.0 : 0.0, e.line);
		if (op == "or") return Num (Truth (*e.args[0]) || Truth (*e.args[1]) ? 1.0 : 0.0, e.line);
		const Value a = Eval (*e.args[0]);
		const Value b = Eval (*e.args[1]);
		if (op == "==" || op == "!=")
		{
			if (a.isString != b.isString)
				Fail (e.line, "comparaison d'une chaine et d'un nombre");
			const bool eq = a.isString ? a.string == b.string : a.number == b.number;
			return Num ((op == "==") == eq ? 1.0 : 0.0, e.line);
		}
		if (a.isString || b.isString)
			Fail (e.line, "operateur '" + op + "' sur une chaine");
		const double x = a.number, y = b.number;
		if (op == "+") return Num (x + y, e.line);
		if (op == "-") return Num (x - y, e.line);
		if (op == "*") return Num (x * y, e.line);
		if (op == "/" || op == "%")
		{
			if (y == 0.0) Fail (e.line, "division par zero");
			return Num (op == "/" ? x / y : std::fmod (x, y), e.line);
		}
		if (op == "<") return Num (x < y ? 1.0 : 0.0, e.line);
		if (op == "<=") return Num (x <= y ? 1.0 : 0.0, e.line);
		if (op == ">") return Num (x > y ? 1.0 : 0.0, e.line);
		if (op == ">=") return Num (x >= y ? 1.0 : 0.0, e.line);
		Fail (e.line, "operateur inconnu '" + op + "'");
	}
};

ordered_json JsonNumber (double x, const std::string &unit, int line)
{
	if (unit == "1")
	{
		const double r = std::round (x);
		if (std::fabs (x - r) > 1e-9)
			Fail (line, "compte non entier : " + std::to_string (x));
		return static_cast<std::int64_t> (r);
	}
	return x;
}

} // namespace

TempleDerivation TempleGrammar::Derive (const TempleGrammarParameters &given) const
{
	const Impl &g = *m_impl;
	TempleDerivation out;
	Evaluator ev;

	// Parametres : defauts, puis valeurs donnees, validees contre leur domaine.
	std::map<std::string, const TempleGrammarParameter *> byName;
	for (const TempleGrammarParameter &p : g.parameters)
		byName[p.name] = &p;
	for (const auto &[name, value] : given)
		if (!byName.count (name))
		{
			std::string list;
			for (const TempleGrammarParameter &p : g.parameters)
				list += (list.empty () ? "" : ", ") + p.name;
			Fail (0, "parametre inconnu '" + name + "' (attendus : " + list + ")");
		}
	for (const TempleGrammarParameter &p : g.parameters)
	{
		const auto it = given.find (p.name);
		const std::string &text = it != given.end () ? it->second : p.defaultValue;
		ev.env[p.name] = ParameterValue (p, text, it != given.end () ? 0 : p.line);
		out.parameters[p.name] = text;
	}

	// let et require, dans l'ordre du fichier.
	for (const TopLevel &t : g.topLevel)
	{
		if (t.kind == TopLevel::Kind::Let)
			ev.env[t.name] = ev.Eval (*t.expr);
		else if (!ev.Truth (*t.expr))
			Fail (t.line, t.message);
	}

	ordered_json doc;
	doc["schema"] = kMonumentSchemaName;
	doc["monument"] = g.monument;
	doc["source"] = {{"document", g.documentName}, {"sha256", g.sha256}, {"bytes", g.bytes}, {"derivedBy", kDerivedBy}};
	ordered_json sources = ordered_json::object ();
	for (const auto &[id, label] : g.sources)
		sources[id] = label;
	doc["sources"] = sources;

	std::vector<std::string> stack;
	std::function<void (const std::string &, int)> expand = [&] (const std::string &symbol, int fromLine) {
		for (const std::string &s : stack)
			if (s == symbol)
				Fail (fromLine, "symbole recursif '" + symbol + "'");
		const std::vector<Rule> &alternatives = g.rules.at (symbol);
		const Rule *chosen = nullptr;
		for (const Rule &r : alternatives)
			if (!r.guard || ev.Truth (*r.guard))
			{
				chosen = &r;
				break;
			}
		if (!chosen)
			return;   // aucune garde vraie : le symbole ne produit rien
		stack.push_back (symbol);
		out.symbols.push_back (symbol);
		if (!chosen->terminal)
		{
			for (const std::string &s : chosen->rhs)
				expand (s, chosen->line);
		}
		else
		{
			if (doc.contains (chosen->block))
				Fail (chosen->line, "bloc '" + chosen->block + "' deja produit");
			ordered_json block = ordered_json::object ();
			for (const Assignment &a : chosen->assignments)
			{
				const std::string place = "grammaire, l. " + std::to_string (a.line) + " (" + symbol + ")";
				ordered_json v = ordered_json::object ();
				const std::string fullKey = chosen->block + "." + a.key;
				switch (a.form)
				{
				case Assignment::Form::Scalar:
				{
					const double x = ev.Number (*a.values[0]);
					v["value"] = JsonNumber (x, a.unit, a.line);
					Value stored;
					stored.number = x;
					ev.env[fullKey] = stored;
					break;
				}
				case Assignment::Form::Series:
				{
					const std::vector<double> values = ev.Numbers (a.values);
					if (values.size () != a.kinds.size ())
						Fail (a.line, "serie : " + std::to_string (values.size ()) + " valeurs pour " +
						                  std::to_string (a.kinds.size ()) + " mots");
					v["values"] = values;
					v["kinds"] = a.kinds;
					break;
				}
				case Assignment::Form::Polygon:
				{
					const std::vector<double> u = ev.Numbers (a.values), h = ev.Numbers (a.h);
					if (u.size () != h.size () || u.empty ())
						Fail (a.line, "polygone : listes u et h vides ou de tailles differentes");
					v["u"] = u;
					v["h"] = h;
					break;
				}
				case Assignment::Form::Control:
					v["values"] = ev.Numbers (a.values);
					v["readme"] = place;
					block[a.key] = v;
					continue;
				case Assignment::Form::Missing:
					break;
				}
				v["unit"] = a.unit;
				v["status"] = a.form == Assignment::Form::Missing ? kStatusMissing
				            : a.convention                       ? kStatusConvention
				                                                  : kStatusDeduced;
				v["sources"] = a.sources;
				v["readme"] = place;
				block[a.key] = v;
			}
			doc[chosen->block] = block;
			out.blocks.push_back (chosen->block);
		}
		stack.pop_back ();
	};
	expand (g.axiom, g.axiomLine);

	out.documentJson = doc.dump (2);
	return out;
}

MonumentData DeriveTempleMonument (const TempleGrammar &grammar, const TempleGrammarParameters &parameters)
{
	return ParseMonument (grammar.Derive (parameters).documentJson);
}

const TempleGrammar &DoricTempleGrammar ()
{
	static const TempleGrammar grammar = TempleGrammar::Parse (DoricTempleGrammarText (), "embedded:grammar_doric_temple");
	return grammar;
}

// ---------------------------------------------------------------------------
// SHA-256 (FIPS 180-4)
// ---------------------------------------------------------------------------

std::string TempleGrammarSha256 (std::string_view bytes)
{
	static constexpr std::uint32_t k[64] = {
		0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
		0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
		0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
		0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
		0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
		0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
		0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
		0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
	std::uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
	auto rotr = [] (std::uint32_t x, int n) { return (x >> n) | (x << (32 - n)); };

	std::string msg (bytes);
	const std::uint64_t bitLength = static_cast<std::uint64_t> (bytes.size ()) * 8u;
	msg.push_back (static_cast<char> (0x80));
	while (msg.size () % 64 != 56)
		msg.push_back ('\0');
	for (int i = 7; i >= 0; --i)
		msg.push_back (static_cast<char> ((bitLength >> (8 * i)) & 0xffu));

	for (std::size_t chunk = 0; chunk < msg.size (); chunk += 64)
	{
		std::uint32_t w[64];
		for (int i = 0; i < 16; ++i)
		{
			const auto *p = reinterpret_cast<const unsigned char *> (msg.data () + chunk + 4 * i);
			w[i] = (std::uint32_t (p[0]) << 24) | (std::uint32_t (p[1]) << 16) | (std::uint32_t (p[2]) << 8) | p[3];
		}
		for (int i = 16; i < 64; ++i)
		{
			const std::uint32_t s0 = rotr (w[i - 15], 7) ^ rotr (w[i - 15], 18) ^ (w[i - 15] >> 3);
			const std::uint32_t s1 = rotr (w[i - 2], 17) ^ rotr (w[i - 2], 19) ^ (w[i - 2] >> 10);
			w[i] = w[i - 16] + s0 + w[i - 7] + s1;
		}
		std::uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
		for (int i = 0; i < 64; ++i)
		{
			const std::uint32_t S1 = rotr (e, 6) ^ rotr (e, 11) ^ rotr (e, 25);
			const std::uint32_t ch = (e & f) ^ (~e & g);
			const std::uint32_t t1 = hh + S1 + ch + k[i] + w[i];
			const std::uint32_t S0 = rotr (a, 2) ^ rotr (a, 13) ^ rotr (a, 22);
			const std::uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
			const std::uint32_t t2 = S0 + maj;
			hh = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
		}
		h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
	}
	static const char *kHex = "0123456789abcdef";
	std::string out;
	out.reserve (64);
	for (std::uint32_t v : h)
		for (int i = 7; i >= 0; --i)
			out.push_back (kHex[(v >> (4 * i)) & 0xfu]);
	return out;
}

} // namespace cgarchi::classical
