// Noyau des grammaires de formes : jetons, expressions, evaluateur, valeurs de
// parametres. Contrat : shape_grammar_core_expr.h.

#include <cgarchi/shape_grammar_core_expr.h>

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <sstream>

namespace cgarchi::shape_grammar
{

ExprFault::ExprFault (Kind kind, int line, int column, const std::string &motif)
	: std::invalid_argument (motif), m_kind (kind), m_line (line), m_column (column), m_motif (motif)
{
}

namespace
{

[[noreturn]] void FailEval (const Expr &e, const std::string &motif)
{
	throw ExprFault (ExprFault::Kind::Evaluation, e.line, e.column, motif);
}

[[noreturn]] void FailEval (int line, const std::string &motif)
{
	throw ExprFault (ExprFault::Kind::Evaluation, line, 0, motif);
}

} // namespace

bool IsIdentStart (char c) { return std::isalpha (static_cast<unsigned char> (c)) || c == '_'; }
bool IsIdentChar (char c) { return std::isalnum (static_cast<unsigned char> (c)) || c == '_'; }
bool IsDigit (char c) { return std::isdigit (static_cast<unsigned char> (c)) != 0; }

// ---------------------------------------------------------------------------
// Curseur
// ---------------------------------------------------------------------------

const Token *TokenCursor::Positioned () const
{
	if (m_i < m_end)
		return &m_t[m_i];
	if (m_end > m_begin)
		return &m_t[m_end - 1];
	return nullptr;
}

int TokenCursor::Line () const
{
	const Token *t = Positioned ();
	return t ? t->line : m_line;
}

int TokenCursor::Column () const
{
	const Token *t = Positioned ();
	return t ? t->column : 0;
}

void TokenCursor::Fail (const std::string &motif) const
{
	throw ExprFault (ExprFault::Kind::Syntax, Line (), Column (), motif);
}

const Token &TokenCursor::Peek () const
{
	if (AtEnd ()) Fail ("fin de ligne inattendue");
	return m_t[m_i];
}

bool TokenCursor::IsOp (const char *op) const { return !AtEnd () && m_t[m_i].kind == Tok::Op && m_t[m_i].text == op; }
bool TokenCursor::IsWord (const char *w) const { return !AtEnd () && m_t[m_i].kind == Tok::Ident && m_t[m_i].text == w; }

const Token &TokenCursor::Next ()
{
	const Token &t = Peek ();
	++m_i;
	return t;
}

void TokenCursor::ExpectOp (const char *op)
{
	if (!IsOp (op))
		Fail (std::string ("'") + op + "' attendu" + Near ());
	++m_i;
}

std::string TokenCursor::ExpectIdent (const char *what)
{
	if (AtEnd () || m_t[m_i].kind != Tok::Ident)
		Fail (std::string (what) + " attendu" + Near ());
	return m_t[m_i++].text;
}

std::string TokenCursor::ExpectString (const char *what)
{
	if (AtEnd () || m_t[m_i].kind != Tok::String)
		Fail (std::string (what) + " attendu (chaine entre guillemets)" + Near ());
	return m_t[m_i++].text;
}

void TokenCursor::ExpectEnd ()
{
	if (!AtEnd ())
		Fail ("texte en trop" + Near ());
}

std::string TokenCursor::Near () const
{
	if (AtEnd () || m_t[m_i].kind == Tok::Newline)
		return " en fin de ligne";
	if (m_t[m_i].kind == Tok::End)
		return " en fin de texte";
	return " pres de '" + m_t[m_i].text + "'";
}

// ---------------------------------------------------------------------------
// Expressions
// ---------------------------------------------------------------------------

std::size_t CoreFunctionArity (const std::string &name)
{
	for (const CoreFunction &f : kCoreFunctions)
		if (name == f.name)
			return f.arity;
	return 0;
}

namespace
{

[[noreturn]] void FailDepth (int line, int column)
{
	throw ExprFault (ExprFault::Kind::Limit, line, column,
	                 "expression trop profonde : plus de " + std::to_string (kMaxDepth) + " niveaux imbriques");
}

// Fixe e.depth a 1 + la plus grande profondeur de ses enfants ; leve ExprFault
// Limit a (line, column) au-dela de kMaxDepth.
void SetDepth (Expr &e, int line, int column)
{
	int deepest = 0;
	for (const ExprPtr &a : e.args)
		deepest = std::max (deepest, a->depth);
	e.depth = deepest + 1;
	if (e.depth > kMaxDepth)
		FailDepth (line, column);
}

} // namespace

ExprParser::Level::Level (ExprParser &p, const Token &at) : m_p (p)
{
	if (m_p.m_nesting >= kMaxDepth)
		FailDepth (at.line, at.column);
	++m_p.m_nesting;
}

ExprPtr ExprParser::Parse ()
{
	if (m_c.IsWord ("if"))
	{
		const Token &at = m_c.Peek ();
		const Level level (*this, at);
		ExprPtr e = Make (Expr::Kind::If, m_c.Next ());
		e->args.push_back (Parse ());
		if (!m_c.IsWord ("then")) m_c.Fail ("'then' attendu" + m_c.Near ());
		m_c.Next ();
		e->args.push_back (Parse ());
		if (!m_c.IsWord ("else")) m_c.Fail ("'else' attendu" + m_c.Near ());
		m_c.Next ();
		e->args.push_back (Parse ());
		SetDepth (*e, at.line, at.column);
		return e;
	}
	return Or ();
}

ExprPtr ExprParser::Make (Expr::Kind k, const Token &at) const
{
	ExprPtr e = std::make_shared<Expr> ();
	e->kind = k;
	e->line = at.line;
	e->column = at.column;
	return e;
}

// Une chaine d'operateurs binaires se construit par iteration, sans recursion :
// sa profondeur est bornee ici, a la position de l'operateur qui la depasse.
ExprPtr ExprParser::Binary (const Token &op, ExprPtr a, ExprPtr b) const
{
	ExprPtr e = std::make_shared<Expr> ();
	e->kind = Expr::Kind::Binary;
	e->line = a->line;
	e->column = a->column;
	e->text = op.text;
	e->args = {std::move (a), std::move (b)};
	SetDepth (*e, op.line, op.column);
	return e;
}

ExprPtr ExprParser::Or ()
{
	ExprPtr e = And ();
	while (m_c.IsWord ("or"))
	{
		const Token &op = m_c.Next ();
		e = Binary (op, e, And ());
	}
	return e;
}

ExprPtr ExprParser::And ()
{
	ExprPtr e = Not ();
	while (m_c.IsWord ("and"))
	{
		const Token &op = m_c.Next ();
		e = Binary (op, e, Not ());
	}
	return e;
}

ExprPtr ExprParser::Not ()
{
	if (m_c.IsWord ("not"))
	{
		const Token &at = m_c.Peek ();
		const Level level (*this, at);
		ExprPtr e = Make (Expr::Kind::Not, m_c.Next ());
		e->args.push_back (Not ());
		SetDepth (*e, at.line, at.column);
		return e;
	}
	return Compare ();
}

ExprPtr ExprParser::Compare ()
{
	ExprPtr e = Additive ();
	for (const char *op : {"==", "!=", "<=", ">=", "<", ">"})
		if (m_c.IsOp (op))
		{
			const Token &t = m_c.Next ();
			return Binary (t, e, Additive ());
		}
	return e;
}

ExprPtr ExprParser::Additive ()
{
	ExprPtr e = Multiplicative ();
	while (m_c.IsOp ("+") || m_c.IsOp ("-"))
	{
		const Token &op = m_c.Next ();
		e = Binary (op, e, Multiplicative ());
	}
	return e;
}

ExprPtr ExprParser::Multiplicative ()
{
	ExprPtr e = Unary ();
	while (m_c.IsOp ("*") || m_c.IsOp ("/") || m_c.IsOp ("%"))
	{
		const Token &op = m_c.Next ();
		e = Binary (op, e, Unary ());
	}
	return e;
}

ExprPtr ExprParser::Unary ()
{
	if (m_c.IsOp ("-"))
	{
		const Token &at = m_c.Peek ();
		const Level level (*this, at);
		ExprPtr e = Make (Expr::Kind::Neg, m_c.Next ());
		e->args.push_back (Unary ());
		SetDepth (*e, at.line, at.column);
		return e;
	}
	return Primary ();
}

ExprPtr ExprParser::Primary ()
{
	const Token &t = m_c.Peek ();
	if (t.kind == Tok::Number)
	{
		m_c.Next ();
		ExprPtr e = Make (Expr::Kind::Number, t);
		e->number = t.number;
		return e;
	}
	if (t.kind == Tok::String)
	{
		m_c.Next ();
		ExprPtr e = Make (Expr::Kind::String, t);
		e->text = t.text;
		return e;
	}
	if (t.kind == Tok::Op && t.text == "(")
	{
		// La parenthese compte un niveau, et le noeud rendu prend la position de
		// '(' : premier jeton de la construction.
		const Level level (*this, t);
		m_c.Next ();
		ExprPtr e = Parse ();
		m_c.ExpectOp (")");
		e->line = t.line;
		e->column = t.column;
		e->depth += 1;
		if (e->depth > kMaxDepth)
			FailDepth (t.line, t.column);
		return e;
	}
	if (t.kind == Tok::Ident && !m_syntax.IsReserved (t.text))
	{
		m_c.Next ();
		if (t.text.find ('.') == std::string::npos && m_c.IsOp ("("))
		{
			const Level level (*this, t);
			m_c.Next ();
			ExprPtr e = Make (Expr::Kind::Call, t);
			e->text = t.text;
			// Au moins une expression.
			e->args.push_back (Parse ());
			while (m_c.IsOp (",")) { m_c.Next (); e->args.push_back (Parse ()); }
			m_c.ExpectOp (")");
			SetDepth (*e, t.line, t.column);
			return e;
		}
		ExprPtr e = Make (Expr::Kind::Name, t);
		e->text = t.text;
		return e;
	}
	m_c.Fail ("expression attendue" + m_c.Near ());
}

ExprPtr ParseListElement (TokenCursor &c, const ExprSyntax &syntax)
{
	if (!c.IsWord ("each"))
		return ExprParser (c, syntax).Parse ();
	const Token &each = c.Next ();
	auto e = std::make_shared<Expr> ();
	e->kind = Expr::Kind::Each;
	e->line = each.line;
	e->column = each.column;
	e->text = c.ExpectIdent ("variable");
	if (e->text.find ('.') != std::string::npos || syntax.IsReserved (e->text))
		c.Fail ("variable invalide '" + e->text + "'");
	if (!c.IsWord ("in")) c.Fail ("'in' attendu" + c.Near ());
	c.Next ();
	e->args.push_back (ExprParser (c, syntax).Parse ());
	c.ExpectOp ("..");
	e->args.push_back (ExprParser (c, syntax).Parse ());
	c.ExpectOp (":");
	e->args.push_back (ExprParser (c, syntax).Parse ());
	SetDepth (*e, e->line, e->column);
	return e;
}

std::vector<ExprPtr> ParseExprList (TokenCursor &c, const ExprSyntax &syntax)
{
	std::vector<ExprPtr> out;
	c.ExpectOp ("[");
	if (!c.IsOp ("]"))
	{
		out.push_back (ParseListElement (c, syntax));
		while (c.IsOp (",")) { c.Next (); out.push_back (ParseListElement (c, syntax)); }
	}
	c.ExpectOp ("]");
	return out;
}

// ---------------------------------------------------------------------------
// Evaluation
// ---------------------------------------------------------------------------

Value Evaluator::Eval (const Expr &e) const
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
		if (it != env.end ())
			return it->second;
		if (globals)
		{
			const auto g = globals->find (e.text);
			if (g != globals->end ())
				return g->second;
		}
		if (unbound)
			unbound (e);
		FailEval (e, "nom inconnu '" + e.text + "'" +
		                 (e.text.find ('.') != std::string::npos ? " (cle pas encore derivee ?)" : ""));
	}
	case Expr::Kind::Neg:
		return Num (-Number (*e.args[0]), e.line);
	case Expr::Kind::Not:
		return Num (Truth (*e.args[0]) ? 0.0 : 1.0, e.line);
	case Expr::Kind::If:
		return Truth (*e.args[0]) ? Eval (*e.args[1]) : Eval (*e.args[2]);
	case Expr::Kind::Call:
	{
		const std::size_t arity = CoreFunctionArity (e.text);
		if (arity == 0)
		{
			if (!call)
				FailEval (e, "fonction inconnue '" + e.text + "'");
			return call (e, *this);
		}
		if (e.args.size () != arity)
			FailEval (e, "'" + e.text + "' attend " + std::to_string (arity) + " argument(s), " +
			                 std::to_string (e.args.size ()) + " donne(s)");
		const double a = Number (*e.args[0]);
		if (e.text == "floor") return Num (std::floor (a), e.line);
		if (e.text == "round") return Num (std::round (a), e.line);
		if (e.text == "sqrt")
		{
			if (a < 0.0) FailEval (e, "sqrt d'un nombre negatif");
			return Num (std::sqrt (a), e.line);
		}
		if (e.text == "min") return Num (std::min (a, Number (*e.args[1])), e.line);
		if (e.text == "max") return Num (std::max (a, Number (*e.args[1])), e.line);
		FailEval (e, "fonction du noyau sans evaluation '" + e.text + "'");
	}
	case Expr::Kind::Binary:
		return EvalBinary (e);
	case Expr::Kind::Each:
		FailEval (e, "'each' hors d'une liste");
	}
	FailEval (e, "expression invalide");
}

double Evaluator::Number (const Expr &e) const
{
	const Value v = Eval (e);
	if (v.isString)
		FailEval (e, "nombre attendu, chaine \"" + v.string + "\"");
	return v.number;
}

std::vector<double> Evaluator::Numbers (const std::vector<ExprPtr> &list)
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
			FailEval (*e, "each : bornes entieres attendues");
		if (std::fabs (from) > kMaxLoopBound || std::fabs (to) > kMaxLoopBound)
			FailEval (*e, "each : borne hors de [-2^53, 2^53]");
		const std::int64_t first = static_cast<std::int64_t> (from), last = static_cast<std::int64_t> (to);
		if (last - first > 100000)
			FailEval (*e, "each : plus de 100 000 valeurs");
		if (env.count (e->text))
			FailEval (*e, "each : la variable '" + e->text + "' masquerait un nom");
		for (std::int64_t i = first; i <= last; ++i)
		{
			Value v;
			v.number = static_cast<double> (i);
			env[e->text] = v;
			out.push_back (Number (*e->args[2]));
		}
		env.erase (e->text);
	}
	return out;
}

Value Evaluator::Num (double x, int line)
{
	if (!std::isfinite (x))
		FailEval (line, "resultat non fini");
	Value v;
	v.number = x;
	return v;
}

Value Evaluator::EvalBinary (const Expr &e) const
{
	const std::string &op = e.text;
	if (op == "and") return Num (Truth (*e.args[0]) && Truth (*e.args[1]) ? 1.0 : 0.0, e.line);
	if (op == "or") return Num (Truth (*e.args[0]) || Truth (*e.args[1]) ? 1.0 : 0.0, e.line);
	const Value a = Eval (*e.args[0]);
	const Value b = Eval (*e.args[1]);
	if (op == "==" || op == "!=")
	{
		if (a.isString != b.isString)
			FailEval (e, "comparaison d'une chaine et d'un nombre");
		const bool eq = a.isString ? a.string == b.string : a.number == b.number;
		return Num ((op == "==") == eq ? 1.0 : 0.0, e.line);
	}
	if (a.isString || b.isString)
		FailEval (e, "operateur '" + op + "' sur une chaine");
	const double x = a.number, y = b.number;
	if (op == "+") return Num (x + y, e.line);
	if (op == "-") return Num (x - y, e.line);
	if (op == "*") return Num (x * y, e.line);
	if (op == "/" || op == "%")
	{
		if (y == 0.0) FailEval (e, "division par zero");
		return Num (op == "/" ? x / y : std::fmod (x, y), e.line);
	}
	if (op == "<") return Num (x < y ? 1.0 : 0.0, e.line);
	if (op == "<=") return Num (x <= y ? 1.0 : 0.0, e.line);
	if (op == ">") return Num (x > y ? 1.0 : 0.0, e.line);
	if (op == ">=") return Num (x >= y ? 1.0 : 0.0, e.line);
	FailEval (e, "operateur inconnu '" + op + "'");
}

// ---------------------------------------------------------------------------
// Valeurs de parametres
// ---------------------------------------------------------------------------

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

Value ParameterValue (const ParameterDomain &p, const std::string &text, int line)
{
	const auto fail = [line] (ExprFault::Kind kind, const std::string &motif) { throw ExprFault (kind, line, 0, motif); };
	Value v;
	switch (p.kind)
	{
	case ParameterDomain::Kind::Enum:
	{
		bool ok = false;
		std::string list;
		for (const std::string &c : p.choices)
		{
			ok = ok || c == text;
			list += (list.empty () ? "" : ", ") + c;
		}
		if (!ok)
			fail (ExprFault::Kind::ParameterDomain, "parametre '" + p.name + "' : '" + text + "' hors de {" + list + "}");
		v.isString = true;
		v.string = text;
		return v;
	}
	case ParameterDomain::Kind::Int:
		if (!ParseInteger (text, v.number))
			fail (ExprFault::Kind::ParameterType, "parametre '" + p.name + "' : entier attendu, lu '" + text + "'");
		break;
	case ParameterDomain::Kind::Real:
		if (!ParseReal (text, v.number))
			fail (ExprFault::Kind::ParameterType, "parametre '" + p.name + "' : nombre attendu, lu '" + text + "'");
		break;
	}
	if (v.number < p.min || v.number > p.max)
	{
		std::ostringstream os;
		os << "parametre '" << p.name << "' : " << text << " hors de [" << p.min << ", " << p.max << "]";
		fail (ExprFault::Kind::ParameterDomain, os.str ());
	}
	return v;
}

} // namespace cgarchi::shape_grammar
