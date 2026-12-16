// Langage .grammar : lexique, syntaxe, verification statique. Contrat :
// shape_grammar_core_language.h ; specification : docs/temple_grammar_language.md.

#include <cgarchi/shape_grammar_core_language.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>

namespace cgarchi::shape_grammar
{

const char *CategoryId (ErrorCategory c)
{
	switch (c)
	{
	case ErrorCategory::Lexique: return "lexique";
	case ErrorCategory::Syntaxe: return "syntaxe";
	case ErrorCategory::EnTete: return "en-tete";
	case ErrorCategory::NomInconnu: return "nom-inconnu";
	case ErrorCategory::NomDuplique: return "nom-duplique";
	case ErrorCategory::Type: return "type";
	case ErrorCategory::Declaration: return "declaration";
	case ErrorCategory::Recursion: return "recursion";
	case ErrorCategory::AncreDupliquee: return "ancre-dupliquee";
	case ErrorCategory::ParametreInconnu: return "parametre-inconnu";
	case ErrorCategory::ParametreType: return "parametre-type";
	case ErrorCategory::ParametreDomaine: return "parametre-domaine";
	case ErrorCategory::Contrainte: return "contrainte";
	case ErrorCategory::Evaluation: return "evaluation";
	case ErrorCategory::AncreAbsente: return "ancre-absente";
	case ErrorCategory::Limite: return "limite";
	case ErrorCategory::Primitive: return "primitive";
	}
	return "?";
}

GrammarError::GrammarError (ErrorCategory category, std::string subject, std::string source, Position at,
                            const std::string &motif)
	: std::invalid_argument (source + ", l. " + std::to_string (at.line) + " : " + motif),
	  m_category (category), m_subject (std::move (subject)), m_source (std::move (source)), m_at (at)
{
}

bool IsBuiltinFunction (const std::string &s)
{
	return CoreFunctionArity (s) != 0;
}

bool IsReservedWord (const std::string &s)
{
	static const std::set<std::string> kWords = {"grammar", "uses", "source", "param", "enum", "int", "real", "require",
	                                             "let", "axiom", "for", "each", "in", "if", "then", "else", "and",
	                                             "or", "not", "num", "str", "frame"};
	return kWords.count (s) != 0 || IsBuiltinFunction (s);
}

namespace
{

// Mots qui ne sont pas des noms dans une expression : les fonctions du noyau
// restent appelables.
bool IsExprReserved (const std::string &s) { return IsReservedWord (s) && !IsBuiltinFunction (s); }

constexpr ExprSyntax kGrammarExpr {&IsExprReserved};

bool AsciiLetter (char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_'; }
bool AsciiDigit (char c) { return c >= '0' && c <= '9'; }

Position PositionOf (const Expr &e) { return {e.line, e.column}; }

} // namespace

// ---------------------------------------------------------------------------
// Lexique
// ---------------------------------------------------------------------------

std::vector<Token> TokenizeGrammar (std::string_view text, const std::string &source)
{
	std::vector<Token> out;
	const std::size_t n = text.size ();
	int line = 1;
	std::size_t lineStart = 0;
	int depth = 0;   // ( et [ ouverts : la fin de ligne y est ignoree
	const auto column = [&] (std::size_t i) { return static_cast<int> (i - lineStart) + 1; };
	const auto push = [&] (Tok kind, std::string word, double number, std::size_t i) {
		out.push_back ({kind, std::move (word), number, line, column (i)});
	};
	const auto fail = [&] (std::size_t i, const std::string &motif) {
		throw GrammarError (ErrorCategory::Lexique, "", source, {line, column (i)}, motif);
	};
	const auto atLineEnd = [&] (std::size_t i) { return text[i] == '\n' || (text[i] == '\r' && i + 1 < n && text[i + 1] == '\n'); };

	std::size_t i = 0;
	if (text.substr (0, 3) == "\xEF\xBB\xBF")
	{
		i = 3;
		lineStart = 3;
	}
	while (i < n)
	{
		const char c = text[i];
		if (atLineEnd (i))
		{
			if (depth == 0)
				push (Tok::Newline, "", 0.0, i);
			i += c == '\r' ? 2 : 1;
			++line;
			lineStart = i;
			continue;
		}
		if (c == ' ' || c == '\t')
		{
			++i;
			continue;
		}
		if (c == '#')
		{
			while (i < n && !atLineEnd (i)) ++i;
			continue;
		}
		if (AsciiLetter (c))
		{
			// IDENT, ou QNOM "x.y" sans blanc autour du point.
			std::size_t j = i;
			while (j < n && (AsciiLetter (text[j]) || AsciiDigit (text[j]))) ++j;
			if (j + 1 < n && text[j] == '.' && AsciiLetter (text[j + 1]))
			{
				++j;
				while (j < n && (AsciiLetter (text[j]) || AsciiDigit (text[j]))) ++j;
			}
			const std::string word (text.substr (i, j - i));
			push (Tok::Ident, word, 0.0, i);
			i = j;
			if (word == "grammar")
			{
				// ID-GRAMMAIRE : caracteres non blancs jusqu'a un blanc, un commentaire ou la fin de ligne.
				while (i < n && (text[i] == ' ' || text[i] == '\t')) ++i;
				std::size_t k = i;
				while (k < n && text[k] != ' ' && text[k] != '\t' && text[k] != '#' && !atLineEnd (k)) ++k;
				if (k > i)
				{
					push (Tok::GrammarId, std::string (text.substr (i, k - i)), 0.0, i);
					i = k;
				}
			}
			continue;
		}
		if (AsciiDigit (c) || (c == '.' && i + 1 < n && AsciiDigit (text[i + 1])))
		{
			std::size_t j = i;
			while (j < n && AsciiDigit (text[j])) ++j;
			// Un '.' n'est decimal que suivi d'un chiffre : "4..12" est 4, "..", 12.
			if (j + 1 < n && text[j] == '.' && AsciiDigit (text[j + 1]))
			{
				++j;
				while (j < n && AsciiDigit (text[j])) ++j;
			}
			if (j < n && (text[j] == 'e' || text[j] == 'E'))
			{
				std::size_t k = j + 1;
				if (k < n && (text[k] == '+' || text[k] == '-')) ++k;
				if (k < n && AsciiDigit (text[k]))
				{
					j = k;
					while (j < n && AsciiDigit (text[j])) ++j;
				}
			}
			const std::string lexeme (text.substr (i, j - i));
			const double value = std::strtod (lexeme.c_str (), nullptr);
			if (!std::isfinite (value))
				fail (i, "nombre non fini '" + lexeme + "'");
			push (Tok::Number, lexeme, value, i);
			i = j;
			continue;
		}
		if (c == '"')
		{
			std::string s;
			std::size_t j = i + 1;
			bool closed = false;
			while (j < n && !atLineEnd (j))
			{
				if (text[j] == '\\' && j + 1 < n && text[j + 1] == '"') { s += '"'; j += 2; continue; }
				if (text[j] == '"') { closed = true; ++j; break; }
				s += text[j++];
			}
			if (!closed)
				fail (i, "chaine non fermee");
			push (Tok::String, s, 0.0, i);
			i = j;
			continue;
		}
		static const char *const kLongOps[] = {"-->", "->", "==", "!=", "<=", ">=", ".."};
		bool matched = false;
		for (const char *op : kLongOps)
		{
			const std::string_view o (op);
			if (text.substr (i, o.size ()) == o)
			{
				push (Tok::Op, std::string (o), 0.0, i);
				i += o.size ();
				matched = true;
				break;
			}
		}
		if (matched)
			continue;
		if (std::string_view ("+-*/%()[],<>={}:@").find (c) != std::string_view::npos)
		{
			push (Tok::Op, std::string (1, c), 0.0, i);
			if (c == '(' || c == '[') ++depth;
			if ((c == ')' || c == ']') && depth > 0) --depth;
			++i;
			continue;
		}
		const unsigned char u = static_cast<unsigned char> (c);
		char shown[16];
		if (u >= 0x20 && u < 0x7f)
			std::snprintf (shown, sizeof shown, "'%c'", c);
		else
			std::snprintf (shown, sizeof shown, "0x%02X", static_cast<unsigned> (u));
		fail (i, std::string ("caractere inattendu ") + shown);
	}
	if (depth == 0 && (out.empty () || out.back ().kind != Tok::Newline))
		push (Tok::Newline, "", 0.0, n);
	push (Tok::End, "", 0.0, n);
	return out;
}

// ---------------------------------------------------------------------------
// Syntaxe
// ---------------------------------------------------------------------------

namespace
{

class Parser
{
public:
	Parser (const std::vector<Token> &tokens, GrammarTree &g, const LibraryRegistry &libraries)
		: m_tokens (tokens), m_c (tokens, 0, tokens.size (), 1), m_g (g), m_libraries (libraries), m_openBefore (tokens.size (), kNone)
	{
		std::vector<std::size_t> open;
		for (std::size_t i = 0; i < tokens.size (); ++i)
		{
			m_openBefore[i] = open.empty () ? kNone : open.back ();
			const Token &t = tokens[i];
			if (t.kind == Tok::Op && (t.text == "(" || t.text == "["))
				open.push_back (i);
			else if (t.kind == Tok::Op && (t.text == ")" || t.text == "]") && !open.empty ())
				open.pop_back ();
		}
	}

	// Une faute du noyau des expressions devient une GrammarError : syntaxe, ou
	// limite pour une expression trop profonde.
	void Run ()
	{
		try
		{
			File ();
		}
		catch (const ExprFault &f)
		{
			if (f.GetKind () == ExprFault::Kind::Limit)
				throw GrammarError (ErrorCategory::Limite, "", m_g.source, {f.Line (), f.Column ()}, f.Motif ());
			throw GrammarError (ErrorCategory::Syntaxe, "", m_g.source, {f.Line (), f.Column ()}, f.Motif () + OpenedBefore ());
		}
	}

private:
	static constexpr std::size_t kNone = static_cast<std::size_t> (-1);

	// Les fins de ligne sont ignorees entre ( ) et entre [ ] : une faute de
	// syntaxe lue sur une ligne posterieure a une '(' ou un '[' encore ouvert cite
	// la ligne de cette ouverture, sans quoi la faute semble sans cause.
	std::string OpenedBefore () const
	{
		const std::size_t i = std::min (m_c.Index (), m_tokens.size () - 1);
		const std::size_t open = m_openBefore[i];
		if (open == kNone || m_tokens[open].line >= m_tokens[i].line)
			return "";
		const bool parenthesis = m_tokens[open].text == "(";
		return std::string (parenthesis ? " ('(' ouverte" : " ('[' ouvert") + " l. " + std::to_string (m_tokens[open].line) + ")";
	}

	void File ()
	{
		SkipNewlines ();
		if (!IsWord ("grammar"))
			Fail (ErrorCategory::EnTete, "'grammar' absent : premiere instruction attendue" + m_c.Near ());
		m_c.Next ();
		m_g.id = Peek ().kind == Tok::GrammarId ? Peek ().text : std::string ();
		m_g.idAt = At ();
		const std::size_t slash = m_g.id.rfind ('/');
		if (slash == std::string::npos || slash == 0 || m_g.id.substr (slash + 1) != kLanguageVersion)
			Fail (ErrorCategory::EnTete, "grammaire '" + m_g.id + "' : identifiant <nom>/" + kLanguageVersion + " attendu");
		m_c.Next ();
		ExpectNewline ();
		SkipNewlines ();
		if (!IsWord ("uses"))
			Fail (ErrorCategory::EnTete, "'uses' attendu apres 'grammar' : aucune bibliotheque declaree");
		for (;;)
		{
			SkipNewlines ();
			if (!IsWord ("uses"))
				break;
			m_c.Next ();
			const Located library = ExpectName ("nom de bibliotheque");
			if (!m_libraries.Find (library.name))
				throw GrammarError (ErrorCategory::EnTete, "", m_g.source, library.at,
				                    "bibliotheque '" + library.name + "' inconnue : absente du registre");
			m_g.uses.push_back (library);
			m_g.lines.push_back ({Line::Kind::Uses, m_g.uses.size () - 1});
			ExpectNewline ();
		}
		while (Peek ().kind != Tok::End)
		{
			if (Peek ().kind == Tok::Newline)
			{
				m_c.Next ();
				continue;
			}
			Statement ();
			ExpectNewline ();
		}
	}

private:
	const Token &Peek () const { return m_c.Peek (); }
	Position     At () const { return {Peek ().line, Peek ().column}; }
	bool         IsWord (const char *w) const { return m_c.IsWord (w); }
	bool         IsOp (const char *op) const { return m_c.IsOp (op); }

	[[noreturn]] void Fail (ErrorCategory c, const std::string &motif) const
	{
		throw GrammarError (c, "", m_g.source, At (), c == ErrorCategory::Syntaxe ? motif + OpenedBefore () : motif);
	}
	[[noreturn]] void Syntax (const std::string &motif) const { Fail (ErrorCategory::Syntaxe, motif); }

	void SkipNewlines ()
	{
		while (Peek ().kind == Tok::Newline) m_c.Next ();
	}
	void ExpectNewline ()
	{
		if (Peek ().kind != Tok::Newline)
			Syntax ("fin de ligne attendue" + m_c.Near ());
		m_c.Next ();
	}
	void ExpectOp (const char *op)
	{
		if (!IsOp (op))
			Syntax (std::string ("'") + op + "' attendu" + m_c.Near ());
		m_c.Next ();
	}
	void ExpectWord (const char *w)
	{
		if (!IsWord (w))
			Syntax (std::string ("'") + w + "' attendu" + m_c.Near ());
		m_c.Next ();
	}
	// IDENT : sans point, hors des mots reserves.
	Located ExpectName (const char *what)
	{
		const Token &t = Peek ();
		if (t.kind != Tok::Ident || t.text.find ('.') != std::string::npos || IsReservedWord (t.text))
			Syntax (std::string (what) + " attendu" + m_c.Near ());
		m_c.Next ();
		return {t.text, {t.line, t.column}};
	}
	Located ExpectQualifiedName (const char *what)
	{
		const Token &t = Peek ();
		if (t.kind != Tok::Ident || t.text.find ('.') == std::string::npos)
			Syntax (std::string (what) + " attendu (bibliotheque.terminal)" + m_c.Near ());
		m_c.Next ();
		return {t.text, {t.line, t.column}};
	}
	ExprPtr Expression () { return ExprParser (m_c, kGrammarExpr).Parse (); }

	// nombre-signe ; rend la valeur et le texte.
	double SignedNumber (std::string *textOut)
	{
		const bool negative = IsOp ("-");
		if (negative) m_c.Next ();
		if (Peek ().kind != Tok::Number)
			Syntax ("nombre attendu" + m_c.Near ());
		const Token &t = m_c.Next ();
		if (textOut) *textOut = (negative ? "-" : "") + t.text;
		return negative ? -t.number : t.number;
	}
	bool AtUnit () const
	{
		const Token &t = Peek ();
		return (t.kind == Tok::Ident && (t.text == "m" || t.text == "ratio" || t.text == "deg")) ||
		       (t.kind == Tok::Number && t.text == "1");
	}
	Located ExpectUnit ()
	{
		if (!AtUnit ())
			Syntax ("unite attendue (m, 1, ratio, deg)" + m_c.Near ());
		const Token &t = m_c.Next ();
		return {t.text, {t.line, t.column}};
	}

	void Statement ()
	{
		const Token &t = Peek ();
		if (t.kind != Tok::Ident)
			Syntax ("instruction attendue" + m_c.Near ());
		if (t.text == "grammar")
			Fail (ErrorCategory::EnTete, "'grammar' repete");
		if (t.text == "uses")
			Syntax ("'uses' hors de l'en-tete : il suit 'grammar' et precede toute autre instruction");
		if (t.text == "source")
			return Source ();
		if (t.text == "param")
			return Parameter ();
		if (t.text == "require")
			return Require ();
		if (t.text == "let")
			return Let ();
		if (t.text == "axiom")
		{
			m_c.Next ();
			m_g.axioms.push_back (ExpectName ("symbole"));
			m_g.lines.push_back ({Line::Kind::Axiom, m_g.axioms.size () - 1});
			return;
		}
		if (t.text.find ('.') != std::string::npos || IsReservedWord (t.text))
			Syntax ("instruction attendue" + m_c.Near ());
		RuleLine ();
	}

	void Source ()
	{
		m_c.Next ();
		SourceDeclaration s;
		s.id = ExpectName ("identifiant de source");
		if (Peek ().kind != Tok::String)
			Syntax ("libelle de la source attendu (chaine entre guillemets)" + m_c.Near ());
		s.label = m_c.Next ().text;
		m_g.sources.push_back (std::move (s));
		m_g.lines.push_back ({Line::Kind::Source, m_g.sources.size () - 1});
	}

	void Parameter ()
	{
		ParameterDeclaration p;
		p.at = At ();
		m_c.Next ();
		const Located name = ExpectName ("nom du parametre");
		p.domain.name = name.name;
		p.nameAt = name.at;
		if (IsWord ("enum"))
		{
			m_c.Next ();
			p.domain.kind = ParameterDomain::Kind::Enum;
			ExpectOp ("{");
			if (!IsOp ("}"))
			{
				p.domain.choices.push_back (ExpectName ("valeur de l'enumeration").name);
				while (IsOp (","))
				{
					m_c.Next ();
					p.domain.choices.push_back (ExpectName ("valeur de l'enumeration").name);
				}
			}
			ExpectOp ("}");
		}
		else if (IsWord ("int") || IsWord ("real"))
		{
			p.domain.kind = IsWord ("int") ? ParameterDomain::Kind::Int : ParameterDomain::Kind::Real;
			m_c.Next ();
			p.domain.min = SignedNumber (nullptr);
			ExpectOp ("..");
			p.domain.max = SignedNumber (nullptr);
		}
		else
			Syntax ("domaine attendu (enum, int, real)" + m_c.Near ());
		if (!IsOp ("="))
		{
			const Located unit = ExpectUnit ();
			p.unit = unit.name;
			p.unitAt = unit.at;
		}
		ExpectOp ("=");
		p.defaultAt = At ();
		if (Peek ().kind == Tok::Ident)
			p.defaultText = ExpectName ("valeur par defaut").name;
		else if (IsOp ("-") || Peek ().kind == Tok::Number)
			SignedNumber (&p.defaultText);
		else
			Syntax ("valeur par defaut attendue" + m_c.Near ());
		if (Peek ().kind == Tok::String)
			p.description = m_c.Next ().text;
		m_g.parameters.push_back (std::move (p));
		m_g.lines.push_back ({Line::Kind::Parameter, m_g.parameters.size () - 1});
	}

	void Require ()
	{
		HeadDeclaration r;
		r.kind = HeadDeclaration::Kind::Require;
		r.at = At ();
		m_c.Next ();
		r.expr = Expression ();
		ExpectOp (":");
		r.subject = ExpectName ("parametre cite");
		if (Peek ().kind == Tok::String)
			r.message = m_c.Next ().text;
		m_g.head.push_back (std::move (r));
		m_g.lines.push_back ({Line::Kind::Head, m_g.head.size () - 1});
	}

	void Let ()
	{
		HeadDeclaration l;
		l.kind = HeadDeclaration::Kind::Let;
		l.at = At ();
		m_c.Next ();
		l.name = ExpectName ("nom");
		if (IsOp ("("))
		{
			m_c.Next ();
			l.parameters.push_back (ExpectName ("parametre"));
			while (IsOp (","))
			{
				m_c.Next ();
				l.parameters.push_back (ExpectName ("parametre"));
			}
			ExpectOp (")");
		}
		ExpectOp ("=");
		l.expr = Expression ();
		m_g.head.push_back (std::move (l));
		m_g.lines.push_back ({Line::Kind::Head, m_g.head.size () - 1});
	}

	void RuleLine ()
	{
		Rule r;
		r.symbol = ExpectName ("symbole");
		if (IsOp ("("))
		{
			m_c.Next ();
			for (;;)
			{
				Formal f;
				f.name = ExpectName ("parametre formel");
				ExpectOp (":");
				if (IsWord ("num")) f.genre = Genre::Num;
				else if (IsWord ("str")) f.genre = Genre::Str;
				else if (IsWord ("frame")) f.genre = Genre::Frame;
				else Syntax ("genre attendu (num, str, frame)" + m_c.Near ());
				m_c.Next ();
				r.formals.push_back (std::move (f));
				if (!IsOp (","))
					break;
				m_c.Next ();
			}
			ExpectOp (")");
		}
		if (IsOp (":"))
		{
			m_c.Next ();
			r.guard = Expression ();
		}
		ExpectOp ("-->");
		r.body = IsOp ("{") ? Block () : Sequence ();
		m_g.rules.push_back (std::move (r));
		m_g.lines.push_back ({Line::Kind::Rule, m_g.rules.size () - 1});
	}

	// bloc = "{" NL { [ sequence ] NL } "}" ; kMaxDepth blocs imbriques au plus.
	std::vector<Step> Block ()
	{
		if (m_blocks >= kMaxDepth)
			Fail (ErrorCategory::Limite, "blocs trop imbriques : plus de " + std::to_string (kMaxDepth) + " niveaux");
		ExpectOp ("{");
		++m_blocks;
		ExpectNewline ();
		std::vector<Step> out;
		for (;;)
		{
			if (IsOp ("}"))
			{
				m_c.Next ();
				--m_blocks;
				return out;
			}
			if (Peek ().kind == Tok::Newline)
			{
				m_c.Next ();
				continue;
			}
			if (Peek ().kind == Tok::End)
				Syntax ("'}' attendu : bloc non ferme");
			std::vector<Step> line = Sequence ();
			for (Step &s : line)
				out.push_back (std::move (s));
			ExpectNewline ();
		}
	}

	bool AtStep () const
	{
		const Token &t = Peek ();
		return t.kind == Tok::Ident && (t.text == "for" || t.text == "each" || !IsReservedWord (t.text));
	}

	std::vector<Step> Sequence ()
	{
		std::vector<Step> out;
		if (!AtStep ())
			Syntax ("etape attendue (symbole, terminal, for, each)" + m_c.Near ());
		while (AtStep ())
		{
			if (IsWord ("for"))
				out.push_back (For ());
			else if (IsWord ("each"))
				out.push_back (Each ());
			else
				out.push_back (Call ());
		}
		return out;
	}

	std::vector<Step> LoopBody ()
	{
		if (IsOp ("{"))
			return Block ();
		std::vector<Step> out;
		out.push_back (Call ());
		return out;
	}

	Step For ()
	{
		Step s;
		s.kind = Step::Kind::For;
		s.at = At ();
		m_c.Next ();
		s.variable = ExpectName ("variable");
		ExpectWord ("in");
		s.from = Expression ();
		ExpectOp ("..");
		s.to = Expression ();
		ExpectOp (":");
		s.body = LoopBody ();
		return s;
	}

	Step Each ()
	{
		Step s;
		s.kind = Step::Kind::Each;
		s.at = At ();
		m_c.Next ();
		s.variable = ExpectName ("variable");
		ExpectWord ("in");
		s.name = ExpectQualifiedName ("terminal de suite");
		ExpectOp ("(");
		s.hasArguments = true;
		if (!IsOp (")"))
		{
			s.arguments.push_back (Expression ());
			while (IsOp (","))
			{
				m_c.Next ();
				s.arguments.push_back (Expression ());
			}
		}
		ExpectOp (")");
		ExpectOp (":");
		s.body = LoopBody ();
		return s;
	}

	Step Call ()
	{
		const Token &t = Peek ();
		if (t.kind != Tok::Ident || IsReservedWord (t.text))
			Syntax ("appel attendu (symbole ou terminal)" + m_c.Near ());
		Step s;
		s.at = {t.line, t.column};
		s.name = {t.text, {t.line, t.column}};
		const bool terminal = t.text.find ('.') != std::string::npos;
		s.kind = terminal ? Step::Kind::Terminal : Step::Kind::Symbol;
		m_c.Next ();
		if (IsOp ("("))
		{
			m_c.Next ();
			s.hasArguments = true;
			if (!IsOp (")"))
			{
				s.arguments.push_back (Expression ());
				while (IsOp (","))
				{
					m_c.Next ();
					s.arguments.push_back (Expression ());
				}
			}
			ExpectOp (")");
		}
		if (terminal && IsOp ("{"))
		{
			s.hasNamedArguments = true;
			s.namedArguments = Arguments ();
		}
		if (IsOp ("@"))
			s.placement = PlacementOf ();
		if (terminal && IsOp ("->"))
		{
			s.bindAt = At ();
			m_c.Next ();
			s.anchor = ExpectName ("nom d'ancre");
		}
		return s;
	}

	Placement PlacementOf ()
	{
		Placement p;
		p.at = At ();
		m_c.Next ();
		if (IsOp ("("))
		{
			m_c.Next ();
			p.kind = Placement::Kind::Translation;
			p.translation[0] = Expression ();
			ExpectOp (",");
			p.translation[1] = Expression ();
			ExpectOp (",");
			p.translation[2] = Expression ();
			ExpectOp (")");
		}
		else
		{
			p.kind = Placement::Kind::Frame;
			p.frame = ExpectName ("repere (variable de genre frame)");
		}
		return p;
	}

	// arguments = "{" NL { [ argument ] NL } "}"
	std::vector<NamedArgument> Arguments ()
	{
		ExpectOp ("{");
		ExpectNewline ();
		std::vector<NamedArgument> out;
		for (;;)
		{
			if (IsOp ("}"))
			{
				m_c.Next ();
				return out;
			}
			if (Peek ().kind == Tok::Newline)
			{
				m_c.Next ();
				continue;
			}
			if (Peek ().kind == Tok::End)
				Syntax ("'}' attendu : bloc d'arguments non ferme");
			out.push_back (Argument ());
			ExpectNewline ();
		}
	}

	NamedArgument Argument ()
	{
		NamedArgument a;
		a.key = ExpectName ("cle");
		ExpectOp ("=");
		if (IsWord ("manquant"))
		{
			m_c.Next ();
			a.form = NamedArgument::Form::Missing;
		}
		else if (IsWord ("serie"))
		{
			m_c.Next ();
			a.form = NamedArgument::Form::Series;
			a.values = ParseExprList (m_c, kGrammarExpr);
			ExpectWord ("kinds");
			ExpectOp ("[");
			for (;;)
			{
				if (Peek ().kind != Tok::String)
					Syntax ("mot attendu (chaine entre guillemets)" + m_c.Near ());
				a.kinds.push_back (m_c.Next ().text);
				if (!IsOp (","))
					break;
				m_c.Next ();
			}
			ExpectOp ("]");
		}
		else if (IsWord ("polygone"))
		{
			m_c.Next ();
			a.form = NamedArgument::Form::Polygon;
			ExpectWord ("u");
			a.values = ParseExprList (m_c, kGrammarExpr);
			ExpectWord ("h");
			a.h = ParseExprList (m_c, kGrammarExpr);
		}
		else
			a.values.push_back (Expression ());
		a.unit = ExpectUnit ();
		if (IsWord ("convention"))
		{
			m_c.Next ();
			a.convention = true;
		}
		if (IsOp ("@"))
		{
			m_c.Next ();
			a.sources.push_back (ExpectName ("source"));
			while (IsOp (","))
			{
				m_c.Next ();
				a.sources.push_back (ExpectName ("source"));
			}
		}
		return a;
	}

	const std::vector<Token> &m_tokens;
	TokenCursor               m_c;
	GrammarTree              &m_g;
	const LibraryRegistry    &m_libraries;
	std::vector<std::size_t>  m_openBefore;   // par jeton : '(' ou '[' ouvert le plus interne, ou kNone
	int                       m_blocks = 0;   // blocs d'etapes ouverts
};

// ---------------------------------------------------------------------------
// Verification statique
// ---------------------------------------------------------------------------

const char *GenreName (Genre g)
{
	switch (g)
	{
	case Genre::Num: return "num";
	case Genre::Str: return "str";
	case Genre::Frame: return "frame";
	case Genre::Object: return "objet";
	}
	return "?";
}

std::string Prefix (const std::string &qualified) { return qualified.substr (0, qualified.find ('.')); }

class Checker
{
public:
	explicit Checker (const GrammarTree &g) : m_g (g), m_registry (*g.libraries) {}

	void Run ()
	{
		Collect ();
		Names ();
		Genres ();
		Graph ();
	}

private:
	struct Global
	{
		bool        parameter = false;
		std::size_t index = 0;   // parametre ou declaration de tete
		std::size_t order = 0;   // rang de la ligne dans le texte
	};

	struct Local
	{
		std::string name;
		Genre       genre = Genre::Num;
	};

	// Portee d'une expression. `head` : un let ou un require, qui ne voit que les
	// parametres et let ecrits avant lui (rang < order).
	struct Scope
	{
		bool               head = false;
		std::size_t        order = 0;
		std::vector<Local> locals;

		const Local *Find (const std::string &name) const
		{
			for (auto it = locals.rbegin (); it != locals.rend (); ++it)
				if (it->name == name) return &*it;
			return nullptr;
		}
	};

	struct CallSite
	{
		std::string symbol;
		Position    at;
		bool        inLoop = false;
	};

	[[noreturn]] void Fail (ErrorCategory c, const std::string &subject, Position at, const std::string &motif) const
	{
		throw GrammarError (c, subject, m_g.source, at, motif);
	}

	// ----- Collecte (sans faute) -----

	void Collect ()
	{
		for (const Located &u : m_g.uses)
			m_libraries.insert (u.name);
		for (const SourceDeclaration &s : m_g.sources)
			m_sources.insert (s.id.name);
		for (std::size_t order = 0; order < m_g.lines.size (); ++order)
		{
			const Line &l = m_g.lines[order];
			if (l.kind == Line::Kind::Parameter)
				m_globals.insert ({m_g.parameters[l.index].domain.name, {true, l.index, order}});
			else if (l.kind == Line::Kind::Head && m_g.head[l.index].kind == HeadDeclaration::Kind::Let)
				m_globals.insert ({m_g.head[l.index].name.name, {false, l.index, order}});
			else if (l.kind == Line::Kind::Rule)
			{
				const Rule &r = m_g.rules[l.index];
				std::vector<std::size_t> &alternatives = m_symbols[r.symbol.name];
				if (alternatives.empty ())
					m_symbolOrder.push_back (r.symbol.name);
				alternatives.push_back (l.index);
				CollectAnchors (r.body);
			}
		}
	}

	void CollectAnchors (const std::vector<Step> &steps)
	{
		for (const Step &s : steps)
		{
			if (s.kind == Step::Kind::Terminal && !s.anchor.name.empty ())
			{
				m_anchors.insert (s.anchor.name);
				m_anchorTerminals[s.anchor.name].push_back (s.name.name);
			}
			CollectAnchors (s.body);
		}
	}

	// ----- Phase 3 : declarations et noms -----

	void Names ()
	{
		std::set<std::string> uses, sources, globals;
		const Located *axiom = nullptr;
		for (std::size_t order = 0; order < m_g.lines.size (); ++order)
		{
			const Line &l = m_g.lines[order];
			switch (l.kind)
			{
			case Line::Kind::Uses:
			{
				const Located &u = m_g.uses[l.index];
				if (!uses.insert (u.name).second)
					Fail (ErrorCategory::NomDuplique, u.name, u.at, "bibliotheque '" + u.name + "' deja declaree");
				break;
			}
			case Line::Kind::Source:
			{
				const Located &s = m_g.sources[l.index].id;
				if (!sources.insert (s.name).second)
					Fail (ErrorCategory::NomDuplique, s.name, s.at, "source '" + s.name + "' deja declaree");
				break;
			}
			case Line::Kind::Parameter:
			{
				const ParameterDeclaration &p = m_g.parameters[l.index];
				if (!globals.insert (p.domain.name).second)
					Fail (ErrorCategory::NomDuplique, p.domain.name, p.nameAt, "nom '" + p.domain.name + "' deja declare");
				CheckDomain (p);
				break;
			}
			case Line::Kind::Head:
			{
				const HeadDeclaration &h = m_g.head[l.index];
				Scope scope;
				scope.head = true;
				scope.order = order;
				if (h.kind == HeadDeclaration::Kind::Let)
				{
					if (!globals.insert (h.name.name).second)
						Fail (ErrorCategory::NomDuplique, h.name.name, h.name.at, "nom '" + h.name.name + "' deja declare");
					for (const Located &p : h.parameters)
					{
						CheckNotShadowing (p, scope);
						scope.locals.push_back ({p.name, Genre::Num});
					}
					ExprNames (*h.expr, scope);
				}
				else
				{
					ExprNames (*h.expr, scope);
					const auto it = m_globals.find (h.subject.name);
					if (it == m_globals.end () || !it->second.parameter || it->second.order > order)
						Fail (ErrorCategory::NomInconnu, h.subject.name, h.subject.at,
						      "require : '" + h.subject.name + "' n'est pas un parametre declare avant lui");
				}
				break;
			}
			case Line::Kind::Axiom:
			{
				const Located &a = m_g.axioms[l.index];
				if (axiom)
					Fail (ErrorCategory::NomDuplique, a.name, a.at, "'axiom' deja donne l. " + std::to_string (axiom->at.line));
				axiom = &a;
				const auto it = m_symbols.find (a.name);
				if (it == m_symbols.end ())
					Fail (ErrorCategory::Declaration, a.name, a.at, "axiome '" + a.name + "' sans regle");
				if (!m_g.rules[it->second.front ()].formals.empty ())
					Fail (ErrorCategory::Declaration, a.name, a.at, "axiome '" + a.name + "' a parametres formels");
				break;
			}
			case Line::Kind::Rule:
				RuleNames (l.index);
				break;
			}
		}
		if (!axiom)
			Fail (ErrorCategory::Declaration, "", {}, "'axiom' absent");
	}

	void CheckDomain (const ParameterDeclaration &p) const
	{
		const ParameterDomain &d = p.domain;
		if (d.kind == ParameterDomain::Kind::Enum)
		{
			if (d.choices.empty ())
				Fail (ErrorCategory::Declaration, d.name, p.at, "parametre '" + d.name + "' : enumeration vide");
			std::set<std::string> seen;
			for (const std::string &c : d.choices)
				if (!seen.insert (c).second)
					Fail (ErrorCategory::Declaration, d.name, p.at, "parametre '" + d.name + "' : valeur '" + c + "' repetee");
		}
		else if (!(d.min <= d.max))
			Fail (ErrorCategory::Declaration, d.name, p.at, "parametre '" + d.name + "' : bornes inversees");
		if (!p.unit.empty ())
		{
			if (d.kind != ParameterDomain::Kind::Real)
				Fail (ErrorCategory::Declaration, d.name, p.unitAt, "parametre '" + d.name + "' : unite sur un parametre non reel");
			if (p.unit != "m")
				Fail (ErrorCategory::Declaration, d.name, p.unitAt,
				      "parametre '" + d.name + "' : unite '" + p.unit + "', seule 'm' est admise");
		}
		try
		{
			ParameterValue (d, p.defaultText, p.at.line);
		}
		catch (const ExprFault &f)
		{
			Fail (ErrorCategory::Declaration, d.name, p.defaultAt, "defaut hors du domaine : " + f.Motif ());
		}
	}

	// Masquage interdit : valeur globale, bibliotheque, ancre ou nom local visible.
	void CheckNotShadowing (const Located &name, const Scope &scope) const
	{
		if (m_globals.count (name.name) || m_libraries.count (name.name) || m_anchors.count (name.name) || scope.Find (name.name))
			Fail (ErrorCategory::NomDuplique, name.name, name.at,
			      "'" + name.name + "' masquerait un nom (valeur globale, bibliotheque, ancre ou nom local)");
	}

	bool GlobalVisible (const std::string &name, const Scope &scope) const
	{
		const auto it = m_globals.find (name);
		return it != m_globals.end () && (!scope.head || it->second.order < scope.order);
	}

	void ExprNames (const Expr &e, Scope &scope) const
	{
		switch (e.kind)
		{
		case Expr::Kind::Number:
		case Expr::Kind::String:
			return;
		case Expr::Kind::Name:
		{
			if (e.text.find ('.') != std::string::npos)
			{
				const std::string prefix = Prefix (e.text);
				if (m_libraries.count (prefix))
					return;   // terminal lu comme une valeur : phase des genres
				if (scope.head)
					Fail (ErrorCategory::NomInconnu, e.text, PositionOf (e),
					      "'" + e.text + "' : un let ou un require ne lit que les parametres et let ecrits avant lui");
				if (!m_anchors.count (prefix))
					Fail (ErrorCategory::NomInconnu, prefix, PositionOf (e), "ancre '" + prefix + "' sans liaison (-> " + prefix + ")");
				// Le champ est declare par le terminal de chaque site de liaison. Un
				// terminal inconnu est refuse a son site.
				const std::string field = e.text.substr (e.text.find ('.') + 1);
				for (const std::string &terminal : m_anchorTerminals.at (prefix))
				{
					const TerminalDeclaration *t = m_registry.FindTerminal (terminal);
					if (t && !t->HasAnchorField (field))
						Fail (ErrorCategory::NomInconnu, e.text, PositionOf (e),
						      "champ '" + field + "' absent des ancres de '" + terminal + "', qui lie '" + prefix + "'");
				}
				return;
			}
			if (scope.Find (e.text) || GlobalVisible (e.text, scope) || IsBuiltinFunction (e.text))
				return;
			if (scope.head && m_globals.count (e.text))
				Fail (ErrorCategory::NomInconnu, e.text, PositionOf (e), "nom '" + e.text + "' ecrit apres ce let ou ce require");
			if (!scope.head && m_anchors.count (e.text))
			{
				// Nom d'ancre nu : son objet.
				if (ObjectTypeOfAnchor (e.text).empty ())
					Fail (ErrorCategory::NomInconnu, e.text, PositionOf (e),
					      "ancre '" + e.text + "' lue comme un objet : son terminal n'en rend pas");
				return;
			}
			Fail (ErrorCategory::NomInconnu, e.text, PositionOf (e), "nom inconnu '" + e.text + "'");
		}
		case Expr::Kind::Call:
		{
			if (!IsBuiltinFunction (e.text) && !scope.Find (e.text) && !GlobalVisible (e.text, scope))
			{
				if (scope.head && m_globals.count (e.text))
					Fail (ErrorCategory::NomInconnu, e.text, PositionOf (e), "fonction '" + e.text + "' ecrite apres ce let ou ce require");
				Fail (ErrorCategory::NomInconnu, e.text, PositionOf (e), "fonction inconnue '" + e.text + "'");
			}
			for (const ExprPtr &a : e.args)
				ExprNames (*a, scope);
			return;
		}
		case Expr::Kind::Each:
		{
			// kGrammarExpr laisse les fonctions du noyau hors des mots reserves
			// pour qu'ils restent appelables ; comme variable, le .grammar les refuse
			// (specification, paragraphe 2).
			if (IsReservedWord (e.text))
				Fail (ErrorCategory::Syntaxe, "", PositionOf (e), "variable invalide '" + e.text + "' : mot reserve");
			ExprNames (*e.args[0], scope);
			ExprNames (*e.args[1], scope);
			CheckNotShadowing ({e.text, PositionOf (e)}, scope);
			scope.locals.push_back ({e.text, Genre::Num});
			ExprNames (*e.args[2], scope);
			scope.locals.pop_back ();
			return;
		}
		case Expr::Kind::Neg:
		case Expr::Kind::Not:
		case Expr::Kind::Binary:
		case Expr::Kind::If:
			for (const ExprPtr &a : e.args)
				ExprNames (*a, scope);
			return;
		}
	}

	void ListNames (const std::vector<ExprPtr> &list, Scope &scope) const
	{
		for (const ExprPtr &e : list)
			ExprNames (*e, scope);
	}

	void RuleNames (std::size_t index) const
	{
		const Rule &r = m_g.rules[index];
		const std::vector<std::size_t> &alternatives = m_symbols.at (r.symbol.name);
		if (alternatives.front () != index)
		{
			const Rule &first = m_g.rules[alternatives.front ()];
			bool same = first.formals.size () == r.formals.size ();
			for (std::size_t i = 0; same && i < r.formals.size (); ++i)
				same = first.formals[i].genre == r.formals[i].genre;
			if (!same)
				Fail (ErrorCategory::Declaration, r.symbol.name, r.symbol.at,
				      "alternative de '" + r.symbol.name + "' : parametres formels differents de ceux de l. " +
				          std::to_string (first.symbol.at.line));
		}
		Scope scope;
		for (const Formal &f : r.formals)
		{
			CheckNotShadowing (f.name, scope);
			scope.locals.push_back ({f.name.name, f.genre});
		}
		if (r.guard)
			ExprNames (*r.guard, scope);
		StepsNames (r.body, scope);
	}

	void StepsNames (const std::vector<Step> &steps, Scope &scope) const
	{
		for (const Step &s : steps)
			StepNames (s, scope);
	}

	// Un repere nomme est une variable locale, une valeur globale visible ou
	// une ancre porteuse d'objet ; les deux derniers sont refuses en `type` a
	// la phase des genres.
	void PlacementNames (const Placement &p, Scope &scope) const
	{
		if (p.kind == Placement::Kind::Translation)
			for (const ExprPtr &e : p.translation)
				ExprNames (*e, scope);
		else if (p.kind == Placement::Kind::Frame && !scope.Find (p.frame.name) && !GlobalVisible (p.frame.name, scope) &&
		         !IsObjectAnchor (p.frame.name))
			Fail (ErrorCategory::NomInconnu, p.frame.name, p.frame.at, "repere inconnu '" + p.frame.name + "'");
	}

	// Nom d'ancre, hors des valeurs globales, dont les sites rendent un objet.
	bool IsObjectAnchor (const std::string &name) const
	{
		return !m_globals.count (name) && m_anchors.count (name) && !ObjectTypeOfAnchor (name).empty ();
	}

	// Type d'objet qualifie ("bibliotheque.type") que rend un terminal connu, vide sinon.
	std::string ObjectTypeOfTerminal (const std::string &terminal) const
	{
		const TerminalDeclaration *t = m_registry.FindTerminal (terminal);
		return t && !t->object.empty () ? Prefix (terminal) + "." + t->object : std::string ();
	}

	// Type d'objet d'une ancre : celui du premier de ses sites de liaison, dans
	// l'ordre du texte, dont le terminal est connu ; vide sans objet.
	std::string ObjectTypeOfAnchor (const std::string &anchor) const
	{
		for (const std::string &terminal : m_anchorTerminals.at (anchor))
			if (m_registry.FindTerminal (terminal))
				return ObjectTypeOfTerminal (terminal);
		return std::string ();
	}

	void CheckLibrary (const Located &terminal) const
	{
		const std::string prefix = Prefix (terminal.name);
		if (!m_libraries.count (prefix))
			Fail (ErrorCategory::NomInconnu, terminal.name, terminal.at,
			      "terminal '" + terminal.name + "' : bibliotheque '" + prefix + "' non declaree par uses");
		if (!m_registry.FindTerminal (terminal.name))
			Fail (ErrorCategory::NomInconnu, terminal.name, terminal.at,
			      "terminal '" + terminal.name + "' absent de la bibliotheque '" + prefix + "'");
	}

	void StepNames (const Step &s, Scope &scope) const
	{
		switch (s.kind)
		{
		case Step::Kind::Symbol:
			if (!m_symbols.count (s.name.name))
				Fail (ErrorCategory::NomInconnu, s.name.name, s.name.at, "symbole '" + s.name.name + "' sans regle");
			for (const ExprPtr &a : s.arguments)
				ExprNames (*a, scope);
			PlacementNames (s.placement, scope);
			return;
		case Step::Kind::Terminal:
		{
			CheckLibrary (s.name);
			for (const ExprPtr &a : s.arguments)
				ExprNames (*a, scope);
			std::set<std::string> keys;
			for (const NamedArgument &a : s.namedArguments)
			{
				if (!keys.insert (a.key.name).second)
					Fail (ErrorCategory::NomDuplique, a.key.name, a.key.at, "argument '" + a.key.name + "' deja donne");
				ListNames (a.values, scope);
				ListNames (a.h, scope);
				for (const Located &src : a.sources)
					if (!m_sources.count (src.name))
						Fail (ErrorCategory::NomInconnu, src.name, src.at, "source '" + src.name + "' non declaree");
			}
			PlacementNames (s.placement, scope);
			if (!s.anchor.name.empty () && m_libraries.count (s.anchor.name))
				Fail (ErrorCategory::NomDuplique, s.anchor.name, s.anchor.at,
				      "ancre '" + s.anchor.name + "' : nom d'une bibliotheque");
			if (!s.anchor.name.empty ())
			{
				const std::string type = ObjectTypeOfTerminal (s.name.name), first = ObjectTypeOfAnchor (s.anchor.name);
				if (type != first)
					Fail (ErrorCategory::Type, s.anchor.name, s.bindAt,
					      "ancre '" + s.anchor.name + "' liee a un objet '" + type + "' ici, a un objet '" + first +
					          "' par son premier site (vide : sans objet)");
			}
			return;
		}
		case Step::Kind::For:
			ExprNames (*s.from, scope);
			ExprNames (*s.to, scope);
			CheckNotShadowing (s.variable, scope);
			scope.locals.push_back ({s.variable.name, Genre::Num});
			StepsNames (s.body, scope);
			scope.locals.pop_back ();
			return;
		case Step::Kind::Each:
			CheckLibrary (s.name);
			for (const ExprPtr &a : s.arguments)
				ExprNames (*a, scope);
			CheckNotShadowing (s.variable, scope);
			scope.locals.push_back ({s.variable.name, Genre::Frame});
			StepsNames (s.body, scope);
			scope.locals.pop_back ();
			return;
		}
	}

	// ----- Phase 4 : genres et arites -----

	void Genres ()
	{
		for (std::size_t order = 0; order < m_g.lines.size (); ++order)
		{
			const Line &l = m_g.lines[order];
			if (l.kind != Line::Kind::Head)
				continue;
			const HeadDeclaration &h = m_g.head[l.index];
			Scope scope;
			scope.head = true;
			scope.order = order;
			if (h.kind == HeadDeclaration::Kind::Require)
			{
				ExpectGenre (*h.expr, scope, Genre::Num, "", "require : condition de genre num attendue");
				continue;
			}
			for (const Located &p : h.parameters)
				scope.locals.push_back ({p.name, Genre::Num});
			const Genre g = GenreOf (*h.expr, scope);
			if (!h.parameters.empty () && g != Genre::Num)
				Fail (ErrorCategory::Type, h.name.name, PositionOf (*h.expr),
				      "fonction '" + h.name.name + "' : resultat de genre num attendu, lu " + GenreName (g));
			m_letGenres[h.name.name] = g;
		}
		for (const Line &l : m_g.lines)
			if (l.kind == Line::Kind::Rule)
			{
				const Rule &r = m_g.rules[l.index];
				Scope scope;
				for (const Formal &f : r.formals)
					scope.locals.push_back ({f.name.name, f.genre});
				if (r.guard)
					ExpectGenre (*r.guard, scope, Genre::Num, "", "garde de genre num attendue");
				StepsGenres (r.body, scope);
			}
	}

	void ExpectGenre (const Expr &e, Scope &scope, Genre expected, const std::string &subject, const std::string &motif) const
	{
		const Genre g = GenreOf (e, scope);
		if (g != expected)
			Fail (ErrorCategory::Type, subject, PositionOf (e), motif + " (lu " + GenreName (g) + ")");
	}

	Genre GenreOf (const Expr &e, Scope &scope) const
	{
		switch (e.kind)
		{
		case Expr::Kind::Number:
			return Genre::Num;
		case Expr::Kind::String:
			return Genre::Str;
		case Expr::Kind::Name:
		{
			if (e.text.find ('.') != std::string::npos)
			{
				if (m_libraries.count (Prefix (e.text)))
					Fail (ErrorCategory::Type, e.text, PositionOf (e), "terminal '" + e.text + "' lu comme une valeur");
				return Genre::Num;   // champ d'ancre
			}
			if (const Local *local = scope.Find (e.text))
				return local->genre;
			if (!m_globals.count (e.text) && m_anchors.count (e.text))
				return Genre::Object;
			if (IsBuiltinFunction (e.text))
				Fail (ErrorCategory::Type, e.text, PositionOf (e), "fonction '" + e.text + "' lue comme une valeur");
			const Global &g = m_globals.at (e.text);
			if (g.parameter)
				return m_g.parameters[g.index].domain.kind == ParameterDomain::Kind::Enum ? Genre::Str : Genre::Num;
			if (!m_g.head[g.index].parameters.empty ())
				Fail (ErrorCategory::Type, e.text, PositionOf (e), "fonction '" + e.text + "' lue comme une valeur");
			return m_letGenres.at (e.text);
		}
		case Expr::Kind::Neg:
		case Expr::Kind::Not:
			ExpectGenre (*e.args[0], scope, Genre::Num, "", std::string (e.kind == Expr::Kind::Neg ? "'-'" : "'not'") + " : nombre attendu");
			return Genre::Num;
		case Expr::Kind::Binary:
		{
			const Genre a = GenreOf (*e.args[0], scope);
			const Genre b = GenreOf (*e.args[1], scope);
			const bool equality = e.text == "==" || e.text == "!=";
			const bool ok = equality ? (a == b && a != Genre::Frame && a != Genre::Object) : (a == Genre::Num && b == Genre::Num);
			if (!ok)
				Fail (ErrorCategory::Type, "", PositionOf (e),
				      "'" + e.text + "' sur " + GenreName (a) + " et " + GenreName (b) +
				          (equality ? " : deux num ou deux str attendus" : " : deux num attendus"));
			return Genre::Num;
		}
		case Expr::Kind::If:
		{
			ExpectGenre (*e.args[0], scope, Genre::Num, "", "'if' : condition de genre num attendue");
			const Genre a = GenreOf (*e.args[1], scope);
			const Genre b = GenreOf (*e.args[2], scope);
			if (a != b)
				Fail (ErrorCategory::Type, "", PositionOf (e),
				      std::string ("'if' : branches de genres differents (") + GenreName (a) + ", " + GenreName (b) + ")");
			return a;
		}
		case Expr::Kind::Call:
		{
			std::size_t arity = CoreFunctionArity (e.text);
			if (arity == 0)
			{
				const Global *g = scope.Find (e.text) ? nullptr : &m_globals.at (e.text);
				if (!g || g->parameter || m_g.head[g->index].parameters.empty ())
					Fail (ErrorCategory::Type, e.text, PositionOf (e), "'" + e.text + "' n'est pas une fonction");
				arity = m_g.head[g->index].parameters.size ();
			}
			if (e.args.size () != arity)
				Fail (ErrorCategory::Type, e.text, PositionOf (e),
				      "'" + e.text + "' attend " + std::to_string (arity) + " argument(s), " + std::to_string (e.args.size ()) + " donne(s)");
			for (const ExprPtr &a : e.args)
				ExpectGenre (*a, scope, Genre::Num, e.text, "argument de '" + e.text + "' de genre num attendu");
			return Genre::Num;
		}
		case Expr::Kind::Each:
		{
			// Element de liste : une valeur num par entier de la plage.
			ExpectGenre (*e.args[0], scope, Genre::Num, e.text, "borne de 'each' de genre num attendue");
			ExpectGenre (*e.args[1], scope, Genre::Num, e.text, "borne de 'each' de genre num attendue");
			scope.locals.push_back ({e.text, Genre::Num});
			const Genre g = GenreOf (*e.args[2], scope);
			scope.locals.pop_back ();
			return g;
		}
		}
		return Genre::Num;
	}

	void ListGenres (const std::vector<ExprPtr> &list, Scope &scope, const std::string &key) const
	{
		for (const ExprPtr &e : list)
			ExpectGenre (*e, scope, Genre::Num, key, "element de liste de genre num attendu");
	}

	void PlacementGenres (const Placement &p, Scope &scope) const
	{
		if (p.kind == Placement::Kind::Translation)
			for (const ExprPtr &e : p.translation)
				ExpectGenre (*e, scope, Genre::Num, "", "composante de placement de genre num attendue");
		else if (p.kind == Placement::Kind::Frame)
		{
			const Local *local = scope.Find (p.frame.name);
			if (!local && IsObjectAnchor (p.frame.name))
				Fail (ErrorCategory::Type, p.frame.name, p.frame.at, "'@ " + p.frame.name + "' : repere de genre frame attendu (lu objet)");
			if (!local || local->genre != Genre::Frame)
				Fail (ErrorCategory::Type, p.frame.name, p.frame.at, "'@ " + p.frame.name + "' : repere de genre frame attendu");
		}
	}

	void StepsGenres (const std::vector<Step> &steps, Scope &scope) const
	{
		for (const Step &s : steps)
			StepGenres (s, scope);
	}

	void StepGenres (const Step &s, Scope &scope) const
	{
		switch (s.kind)
		{
		case Step::Kind::Symbol:
		{
			const std::vector<Formal> &formals = m_g.rules[m_symbols.at (s.name.name).front ()].formals;
			if (s.arguments.size () != formals.size ())
				Fail (ErrorCategory::Type, s.name.name, s.name.at,
				      "'" + s.name.name + "' attend " + std::to_string (formals.size ()) + " argument(s), " +
				          std::to_string (s.arguments.size ()) + " donne(s)");
			for (std::size_t i = 0; i < formals.size (); ++i)
				ExpectGenre (*s.arguments[i], scope, formals[i].genre, s.name.name,
				             "argument '" + formals[i].name.name + "' de '" + s.name.name + "' de genre " +
				                 GenreName (formals[i].genre) + " attendu");
			PlacementGenres (s.placement, scope);
			return;
		}
		case Step::Kind::Terminal:
		{
			const TerminalDeclaration &t = *m_registry.FindTerminal (s.name.name);
			if (t.kind != TerminalDeclaration::Kind::Pieces)
				Fail (ErrorCategory::Type, s.name.name, s.name.at,
				      "terminal de suite '" + s.name.name + "' appele comme une etape : il se parcourt par each");
			PositionalGenres (s, t, scope);
			for (const NamedArgument &a : s.namedArguments)
			{
				const NamedParameter *declared = t.FindNamed (a.key.name);
				if (!declared)
					Fail (ErrorCategory::Type, a.key.name, a.key.at, "argument '" + a.key.name + "' inconnu de '" + s.name.name + "'");
				if (!declared->Admits (a.form))
					Fail (ErrorCategory::Type, a.key.name, a.key.at,
					      "argument '" + a.key.name + "' : forme non admise par '" + s.name.name + "'");
				if (a.form == NamedArgument::Form::Expr)
					ExpectGenre (*a.values[0], scope, Genre::Num, a.key.name, "argument '" + a.key.name + "' de genre num attendu");
				else
					ListGenres (a.values, scope, a.key.name);
				ListGenres (a.h, scope, a.key.name);
				if (a.unit.name == "1" && a.form != NamedArgument::Form::Expr && a.form != NamedArgument::Form::Missing)
					Fail (ErrorCategory::Type, a.key.name, a.unit.at, "l'unite 1 (compte) ne vaut que pour une valeur simple");
				if (a.form == NamedArgument::Form::Missing && (a.convention || !a.sources.empty ()))
					Fail (ErrorCategory::Type, a.key.name, a.key.at, "une valeur manquante n'a ni statut convention ni source");
				if (a.unit.name != declared->unit)
					Fail (ErrorCategory::Type, a.key.name, a.unit.at,
					      "argument '" + a.key.name + "' : unite '" + a.unit.name + "', unite attendue '" + declared->unit + "'");
			}
			for (const NamedParameter &p : t.named)
			{
				bool given = false;
				for (const NamedArgument &a : s.namedArguments)
					given = given || a.key.name == p.key;
				if (p.required && !given)
					Fail (ErrorCategory::Type, p.key, s.name.at, "argument requis '" + p.key + "' absent de l'appel de '" + s.name.name + "'");
			}
			PlacementGenres (s.placement, scope);
			return;
		}
		case Step::Kind::For:
			ExpectGenre (*s.from, scope, Genre::Num, s.variable.name, "borne de 'for' de genre num attendue");
			ExpectGenre (*s.to, scope, Genre::Num, s.variable.name, "borne de 'for' de genre num attendue");
			scope.locals.push_back ({s.variable.name, Genre::Num});
			StepsGenres (s.body, scope);
			scope.locals.pop_back ();
			return;
		case Step::Kind::Each:
		{
			const TerminalDeclaration &t = *m_registry.FindTerminal (s.name.name);
			if (t.kind != TerminalDeclaration::Kind::Sequence)
				Fail (ErrorCategory::Type, s.name.name, s.name.at,
				      "terminal de pieces '" + s.name.name + "' parcouru par each : terminal de suite attendu");
			PositionalGenres (s, t, scope);
			scope.locals.push_back ({s.variable.name, Genre::Frame});
			StepsGenres (s.body, scope);
			scope.locals.pop_back ();
			return;
		}
		}
	}

	// Nombre et genres des arguments positionnels d'un terminal.
	void PositionalGenres (const Step &s, const TerminalDeclaration &t, Scope &scope) const
	{
		if (s.arguments.size () != t.positional.size ())
			Fail (ErrorCategory::Type, s.name.name, s.name.at,
			      "'" + s.name.name + "' attend " + std::to_string (t.positional.size ()) + " argument(s) positionnel(s), " +
			          std::to_string (s.arguments.size ()) + " donne(s)");
		for (std::size_t i = 0; i < t.positional.size (); ++i)
		{
			const std::string at = "argument " + std::to_string (i + 1) + " de '" + s.name.name + "'";
			if (t.positional[i].genre != Genre::Object)
			{
				ExpectGenre (*s.arguments[i], scope, t.positional[i].genre, s.name.name,
				             at + " de genre " + GenreName (t.positional[i].genre) + " attendu");
				continue;
			}
			// Objet : un nom d'ancre nu, du type declare.
			const Expr &e = *s.arguments[i];
			const std::string expected = Prefix (s.name.name) + "." + t.positional[i].object;
			if (e.kind != Expr::Kind::Name || GenreOf (e, scope) != Genre::Object)
				Fail (ErrorCategory::Type, s.name.name, PositionOf (e), at + " : objet '" + expected + "' attendu (nom d'ancre)");
			const std::string type = ObjectTypeOfAnchor (e.text);
			if (type != expected)
				Fail (ErrorCategory::Type, s.name.name, PositionOf (e),
				      at + " : objet '" + expected + "' attendu, '" + e.text + "' est un objet '" + type + "'");
		}
	}

	// ----- Phase 5 : graphe d'appel -----

	void Sites (const std::vector<Step> &steps, bool inLoop, std::vector<CallSite> &out) const
	{
		for (const Step &s : steps)
		{
			if (s.kind == Step::Kind::Symbol)
				out.push_back ({s.name.name, s.name.at, inLoop});
			Sites (s.body, inLoop || s.kind == Step::Kind::For || s.kind == Step::Kind::Each, out);
		}
	}

	// Parcours en profondeur depuis `symbol`, rang `depth` dans la chaine d'appels
	// courante (1 pour le depart du parcours). state : 0 non vu, 1 en cours, 2 fini.
	// height : nombre de symboles de la plus longue chaine qui part d'un symbole
	// fini. Une chaine de plus de kMaxDepth symboles est refusee au site d'appel qui
	// la fait depasser, ce qui borne aussi la pile de ce parcours.
	void Visit (const std::string &symbol, int depth, std::map<std::string, int> &state, std::map<std::string, int> &height) const
	{
		state[symbol] = 1;
		int h = 1;
		for (std::size_t r : m_symbols.at (symbol))
		{
			std::vector<CallSite> sites;
			Sites (m_g.rules[r].body, false, sites);
			for (const CallSite &c : sites)
			{
				const int s = state[c.symbol];
				if (s == 1)
					Fail (ErrorCategory::Recursion, c.symbol, c.at,
					      "recursion : l'appel de '" + c.symbol + "' depuis '" + symbol + "' ferme un cycle");
				if (s == 0 && depth < kMaxDepth)
					Visit (c.symbol, depth + 1, state, height);
				const int below = s == 0 && depth >= kMaxDepth ? 1 : height[c.symbol];
				if (depth + below > kMaxDepth)
					Fail (ErrorCategory::Limite, c.symbol, c.at,
					      "chaine d'appels de symboles de plus de " + std::to_string (kMaxDepth) + " symboles");
				h = std::max (h, below + 1);
			}
		}
		height[symbol] = h;
		state[symbol] = 2;
	}

	// Nombre de developpements d'un symbole, sature a 2 ("plusieurs") ; gardes ignorees.
	int Multiplicity (const std::string &symbol, std::map<std::string, int> &memo) const
	{
		const auto known = memo.find (symbol);
		if (known != memo.end ())
			return known->second;
		int m = symbol == m_g.axioms.front ().name ? 1 : 0;
		for (const Rule &r : m_g.rules)
		{
			std::vector<CallSite> sites;
			Sites (r.body, false, sites);
			for (const CallSite &c : sites)
				if (c.symbol == symbol)
					m += c.inLoop ? 2 : Multiplicity (r.symbol.name, memo);
		}
		m = m > 2 ? 2 : m;
		memo[symbol] = m;
		return m;
	}

	void Bindings (const std::vector<Step> &steps, bool inLoop, const std::string &symbol, std::map<std::string, int> &memo) const
	{
		for (const Step &s : steps)
		{
			if (s.kind == Step::Kind::Terminal && !s.anchor.name.empty ())
			{
				if (inLoop)
					Fail (ErrorCategory::AncreDupliquee, s.anchor.name, s.bindAt,
					      "liaison de l'ancre '" + s.anchor.name + "' dans une boucle");
				if (Multiplicity (symbol, memo) > 1)
					Fail (ErrorCategory::AncreDupliquee, s.anchor.name, s.bindAt,
					      "liaison de l'ancre '" + s.anchor.name + "' dans '" + symbol + "', developpe plusieurs fois");
			}
			Bindings (s.body, inLoop || s.kind == Step::Kind::For || s.kind == Step::Kind::Each, symbol, memo);
		}
	}

	// Profondeur d'evaluation : celle du paragraphe 7 de la specification, ou
	// l'appel d'une fonction let compte un niveau au-dessus du plus profond de ses
	// arguments et de son corps. Avec `check`, leve limite au premier noeud, en
	// ordre postfixe, qui depasse kMaxDepth.
	int EvaluationDepth (const Expr &e, bool check) const
	{
		int deepest = 0, structural = 0;
		for (const ExprPtr &a : e.args)
		{
			deepest = std::max (deepest, EvaluationDepth (*a, check));
			structural = std::max (structural, a->depth);
		}
		const bool leaf = e.args.empty ();
		const int parentheses = leaf ? e.depth : e.depth - (structural + 1);
		int own = leaf ? 0 : 1 + deepest;
		const bool function = e.kind == Expr::Kind::Call && !IsBuiltinFunction (e.text);
		if (function)
			own = std::max (own, 1 + m_functionDepth.at (e.text));
		const int depth = parentheses + own;
		if (check && depth > kMaxDepth)
			Fail (ErrorCategory::Limite, function ? e.text : "", PositionOf (e),
			      "evaluation trop profonde : plus de " + std::to_string (kMaxDepth) + " niveaux, fonctions let developpees");
		return depth;
	}

	void CheckEvaluationDepth (const Expr &e) const { EvaluationDepth (e, true); }
	void CheckEvaluationDepth (const std::vector<ExprPtr> &list) const
	{
		for (const ExprPtr &e : list)
			CheckEvaluationDepth (*e);
	}

	void StepsEvaluationDepth (const std::vector<Step> &steps) const
	{
		for (const Step &s : steps)
		{
			CheckEvaluationDepth (s.arguments);
			for (const NamedArgument &a : s.namedArguments)
			{
				CheckEvaluationDepth (a.values);
				CheckEvaluationDepth (a.h);
			}
			if (s.placement.kind == Placement::Kind::Translation)
				for (const ExprPtr &e : s.placement.translation)
					CheckEvaluationDepth (*e);
			if (s.kind == Step::Kind::For)
			{
				CheckEvaluationDepth (*s.from);
				CheckEvaluationDepth (*s.to);
			}
			StepsEvaluationDepth (s.body);
		}
	}

	// Deux passes. (1) Les fonctions let, dans l'ordre du texte : chacune n'appelle
	// que des fonctions ecrites avant elle, dont la profondeur est deja retenue ;
	// le corps d'une fonction n'est evalue que par ses appels, sa profondeur est
	// verifiee aux sites d'appel. (2) Dans l'ordre du texte, les let sans
	// parametre, les require et les regles, qui peuvent appeler une fonction
	// ecrite apres eux.
	void EvaluationDepths ()
	{
		for (const HeadDeclaration &h : m_g.head)
			if (h.kind == HeadDeclaration::Kind::Let && !h.parameters.empty ())
				m_functionDepth[h.name.name] = EvaluationDepth (*h.expr, false);
		for (const Line &l : m_g.lines)
		{
			if (l.kind == Line::Kind::Head)
			{
				const HeadDeclaration &h = m_g.head[l.index];
				if (h.kind != HeadDeclaration::Kind::Let || h.parameters.empty ())
					CheckEvaluationDepth (*h.expr);
			}
			else if (l.kind == Line::Kind::Rule)
			{
				const Rule &r = m_g.rules[l.index];
				if (r.guard)
					CheckEvaluationDepth (*r.guard);
				StepsEvaluationDepth (r.body);
			}
		}
	}

	void Graph ()
	{
		EvaluationDepths ();
		std::map<std::string, int> state, height;
		Visit (m_g.axioms.front ().name, 1, state, height);
		for (const std::string &symbol : m_symbolOrder)
			if (state[symbol] == 0)
				Visit (symbol, 1, state, height);
		std::map<std::string, int> memo;
		for (const Line &l : m_g.lines)
			if (l.kind == Line::Kind::Rule)
				Bindings (m_g.rules[l.index].body, false, m_g.rules[l.index].symbol.name, memo);
	}

	const GrammarTree                               &m_g;
	const LibraryRegistry                           &m_registry;
	std::set<std::string>                            m_libraries, m_sources, m_anchors;
	std::map<std::string, std::vector<std::string>>  m_anchorTerminals;   // ancre -> terminaux de ses sites de liaison
	std::map<std::string, int>                       m_functionDepth;     // fonction let -> profondeur d'evaluation du corps
	std::map<std::string, Global>                    m_globals;     // premiere declaration
	std::map<std::string, std::vector<std::size_t>>  m_symbols;     // alternatives, ordre du texte
	std::vector<std::string>                         m_symbolOrder; // ordre de premiere regle
	std::map<std::string, Genre>                     m_letGenres;
};

} // namespace

std::shared_ptr<const GrammarTree> LoadGrammar (std::string_view text, std::string source,
                                                std::shared_ptr<const LibraryRegistry> libraries)
{
	if (!libraries)
		throw std::invalid_argument ("LoadGrammar : registre des bibliotheques absent");
	auto g = std::make_shared<GrammarTree> ();
	g->source = std::move (source);
	g->libraries = std::move (libraries);
	const std::vector<Token> tokens = TokenizeGrammar (text, g->source);
	Parser (tokens, *g, *g->libraries).Run ();
	Checker (*g).Run ();
	return g;
}

} // namespace cgarchi::shape_grammar
