// Noyau des grammaires de formes : instanciation, derivation, puits maillage.
// Contrat : shape_grammar_core.h ; specification : docs/temple_grammar_language.md.

#include <cgarchi/shape_grammar_core.h>

#include <cmath>
#include <cstdint>
#include <functional>
#include <limits>
#include <set>
#include <stdexcept>
#include <utility>
#include <variant>

#include "mesh.h"

namespace cgarchi::shape_grammar
{

namespace
{

// Nombre maximal de sommets ou de faces du puits : indices et plages unsigned.
constexpr std::size_t kMaxIndexCount = std::numeric_limits<unsigned>::max ();

Position PositionOf (const Expr &e) { return {e.line, e.column}; }

// Indice de la premiere face de `piece` qui n'est pas un triangle ; le nombre
// de faces s'il n'y en a pas. Coins lus en bloc quand toutes les faces ont la
// meme arite (Mesh::UniformFaceCorners), face par face sinon.
unsigned FirstNonTriangle (const Mesh &piece)
{
	const unsigned faces = piece.GetNFaces ();
	unsigned arity = 0;
	if (piece.UniformFaceCorners (arity))
		return arity == 3 || faces == 0 ? faces : 0;
	for (unsigned f = 0; f < faces; ++f)
		if (piece.GetFaceNVertices (f) != 3)
			return f;
	return faces;
}

// Indice du premier sommet de `piece` dont une coordonnee double(v) + t sort de
// [-FLT_MAX, FLT_MAX] (NaN compris) ; le nombre de sommets s'il n'y en a pas.
std::size_t FirstVertexBeyondFloat (const Mesh &piece, const Translation &t)
{
	const double limit = std::numeric_limits<float>::max ();
	const auto inside = [limit] (double x) { return std::fabs (x) <= limit; };
	const std::vector<float> &v = piece.GetVertices ();
	const std::size_t count = v.size () / 3;
	for (std::size_t i = 0; i < count; ++i)
		if (!inside (static_cast<double> (v[3 * i]) + t.x) || !inside (static_cast<double> (v[3 * i + 1]) + t.y) ||
		    !inside (static_cast<double> (v[3 * i + 2]) + t.z))
			return i;
	return count;
}

std::string Prefix (const std::string &qualified) { return qualified.substr (0, qualified.find ('.')); }

// Fonctions let : evaluees a chaque appel, leurs parametres lies aux valeurs des
// arguments, evalues de gauche a droite dans la portee de l'appelant. Chaque
// appel est d'abord presente a `count`, qui peut lever la faute de limite
// (specification, paragraphe 7, [A-6]) : le crochet Evaluator::call est le seul
// chemin d'un appel de fonction let, appels imbriques compris, car le corps est
// evalue avec le crochet de l'appelant.
class Functions
{
public:
	using Counter = std::function<void (const Expr &call)>;

	Functions (const GrammarTree &g, Counter count) : m_count (std::move (count))
	{
		for (const HeadDeclaration &h : g.head)
			if (h.kind == HeadDeclaration::Kind::Let && !h.parameters.empty ())
				m_byName[h.name.name] = &h;
	}

	// Donne a `ev` les valeurs globales, les fonctions let et le traitement des
	// noms absents.
	void Equip (Evaluator &ev, const std::map<std::string, Value> *globals, std::function<void (const Expr &)> unbound) const
	{
		ev.globals = globals;
		ev.unbound = std::move (unbound);
		ev.call = [this] (const Expr &e, const Evaluator &caller) { return Call (e, caller); };
	}

private:
	Value Call (const Expr &e, const Evaluator &caller) const
	{
		m_count (e);
		const HeadDeclaration &f = *m_byName.at (e.text);
		Evaluator body;
		body.globals = caller.globals;
		body.call = caller.call;
		body.unbound = caller.unbound;
		for (std::size_t i = 0; i < f.parameters.size (); ++i)
		{
			Value v;
			v.number = caller.Number (*e.args[i]);
			body.env[f.parameters[i].name] = v;
		}
		return body.Eval (*f.expr);
	}

	std::map<std::string, const HeadDeclaration *> m_byName;
	Counter                                        m_count;
};

} // namespace

// ---------------------------------------------------------------------------
// Instanciation
// ---------------------------------------------------------------------------

Instance Instantiate (std::shared_ptr<const GrammarTree> grammar, const GrammarParameters &given, const InstantiationLimits &limits)
{
	if (!grammar)
		throw std::invalid_argument ("Instantiate : grammaire absente");
	const GrammarTree &g = *grammar;
	Instance out;
	out.grammar = grammar;

	for (const auto &entry : given)
	{
		bool declared = false;
		std::string list;
		for (const ParameterDeclaration &p : g.parameters)
		{
			declared = declared || p.domain.name == entry.first;
			list += (list.empty () ? "" : ", ") + p.domain.name;
		}
		if (!declared)
			throw GrammarError (ErrorCategory::ParametreInconnu, entry.first, g.source, {},
			                    "parametre inconnu '" + entry.first + "' (attendus : " + list + ")");
	}
	for (const ParameterDeclaration &p : g.parameters)
	{
		const auto it = given.find (p.domain.name);
		const std::string &text = it != given.end () ? it->second : p.defaultText;
		try
		{
			out.globals[p.domain.name] = ParameterValue (p.domain, text, p.at.line);
		}
		catch (const ExprFault &f)
		{
			const ErrorCategory c = f.GetKind () == ExprFault::Kind::ParameterType ? ErrorCategory::ParametreType
			                                                                        : ErrorCategory::ParametreDomaine;
			throw GrammarError (c, p.domain.name, g.source, p.at, f.Motif ());
		}
		out.parameters[p.domain.name] = text;
	}

	std::size_t calls = 0;
	const Functions functions (g, [&] (const Expr &call) {
		if (calls == limits.functionCalls)
			throw GrammarError (ErrorCategory::Limite, "", g.source, PositionOf (call),
			                    "plus de " + std::to_string (limits.functionCalls) + " appels de fonctions let");
		++calls;
	});
	Evaluator ev;
	functions.Equip (ev, &out.globals, nullptr);
	for (const Line &l : g.lines)
	{
		if (l.kind != Line::Kind::Head)
			continue;
		const HeadDeclaration &h = g.head[l.index];
		try
		{
			if (h.kind == HeadDeclaration::Kind::Let)
			{
				if (h.parameters.empty ())
					out.globals[h.name.name] = ev.Eval (*h.expr);
			}
			else if (!ev.Truth (*h.expr))
				throw GrammarError (ErrorCategory::Contrainte, h.subject.name, g.source, h.at,
				                    h.message.empty () ? "require faux (" + h.subject.name + ")" : h.message);
		}
		catch (const ExprFault &f)
		{
			throw GrammarError (ErrorCategory::Evaluation, "", g.source, {f.Line (), f.Column ()}, f.Motif ());
		}
	}
	return out;
}

// ---------------------------------------------------------------------------
// Puits maillage
// ---------------------------------------------------------------------------

void MeshSink::Append (const Mesh &piece, const Translation &t, std::string terminal, std::any tag)
{
	const unsigned faces = piece.GetNFaces ();
	if (FirstNonTriangle (piece) < faces)
		throw std::logic_error ("puits maillage : piece de '" + terminal + "' non triangulee");
	const std::size_t vertices = piece.GetVertices ().size () / 3;
	if (vertices > kMaxIndexCount - VertexCount () || faces > kMaxIndexCount - FaceCount ())
		throw std::length_error ("puits maillage : piece de '" + terminal + "' au-dela de 2^32 - 1 sommets ou faces");
	if (FirstVertexBeyondFloat (piece, t) < vertices)
		throw std::out_of_range ("puits maillage : piece de '" + terminal + "', sommet hors de la plage float");
	MeshPart part;
	part.terminal = std::move (terminal);
	part.tag = std::move (tag);
	part.firstVertex = static_cast<unsigned> (m_vertices.size () / 3);
	part.firstFace = static_cast<unsigned> (m_faces.size () / 3);
	const std::vector<float> &v = piece.GetVertices ();
	const std::size_t vertexBase = m_vertices.size (), faceBase = m_faces.size ();
	m_vertices.resize (vertexBase + 3 * vertices);
	m_faces.resize (faceBase + 3 * std::size_t (faces));
	float *outVertex = m_vertices.data () + vertexBase;
	for (std::size_t i = 0; i < vertices; ++i)
	{
		outVertex[3 * i] = static_cast<float> (static_cast<double> (v[3 * i]) + t.x);
		outVertex[3 * i + 1] = static_cast<float> (static_cast<double> (v[3 * i + 1]) + t.y);
		outVertex[3 * i + 2] = static_cast<float> (static_cast<double> (v[3 * i + 2]) + t.z);
	}
	unsigned *outFace = m_faces.data () + faceBase;
	unsigned arity = 0;
	if (const unsigned *corners = piece.UniformFaceCorners (arity))
		for (std::size_t c = 0; c < 3 * std::size_t (faces); ++c)
			outFace[c] = part.firstVertex + corners[c];
	else
		for (unsigned f = 0; f < faces; ++f)
			for (unsigned k = 0; k < 3; ++k)
				outFace[3 * std::size_t (f) + k] = part.firstVertex + static_cast<unsigned> (piece.GetFaceVertex (f, k));
	part.vertexCount = static_cast<unsigned> (m_vertices.size () / 3) - part.firstVertex;
	part.faceCount = static_cast<unsigned> (m_faces.size () / 3) - part.firstFace;
	m_parts.push_back (std::move (part));
}

void MeshSink::MoveInto (Mesh &mesh)
{
	if (mesh.GetNVertices () != 0 || mesh.GetNFaces () != 0)
		throw std::logic_error ("puits maillage : MoveInto exige un maillage sans sommet ni face");
	// Tailles multiples de 3 par construction : Mesh les accepte toujours.
	if (mesh.SetVertices (std::move (m_vertices)) < 0 || mesh.SetTriangleFaces (std::move (m_faces)) < 0)
		throw std::logic_error ("puits maillage : tableaux refuses par le maillage");
	m_vertices.clear ();
	m_faces.clear ();
	m_parts.clear ();
}

// ---------------------------------------------------------------------------
// Derivation
// ---------------------------------------------------------------------------

namespace
{

class Deriver
{
public:
	Deriver (const Instance &instance, MeshSink &sink, std::any &context, const DerivationLimits &limits)
		: m_g (*instance.grammar), m_registry (*m_g.libraries), m_sink (sink), m_context (context), m_limits (limits),
		  m_globals (instance.globals), m_functions (m_g, [this] (const Expr &call) { CountDevelopments (PositionOf (call)); }),
		  m_firstFace (sink.FaceCount ()), m_firstVertex (sink.VertexCount ())
	{
		for (const Rule &r : m_g.rules)
			m_alternatives[r.symbol.name].push_back (&r);
	}

	void Run ()
	{
		try
		{
			const Located &axiom = m_g.axioms.front ();
			Volume root;   // repere identite
			CountDevelopments (axiom.at);
			Expand (axiom.name, {}, root);
			Loop ();
		}
		catch (const ExprFault &f)
		{
			throw GrammarError (ErrorCategory::Evaluation, "", m_g.source, {f.Line (), f.Column ()}, f.Motif ());
		}
	}

private:
	// Valeurs locales d'un corps : nombres et chaines dans l'evaluateur, reperes a part.
	struct Scope
	{
		Evaluator                    ev;
		std::map<std::string, Frame> frames;
	};
	using ScopePtr = std::shared_ptr<Scope>;

	struct Body
	{
		const std::vector<Step> *steps = nullptr;
		std::size_t              next = 0;
		ScopePtr                 scope;
		Shape                    shape;
	};
	struct ForLoop
	{
		const Step  *step = nullptr;
		std::int64_t current = 0, last = 0;   // bornes exactes, |x| <= 2^53
		ScopePtr    scope;
		Shape       shape;
	};
	struct EachLoop
	{
		const Step                  *step = nullptr;
		std::vector<SequenceElement> elements;
		std::size_t                  next = 0;
		ScopePtr                     scope;
		Shape                        shape;
	};
	using Item = std::variant<Body, ForLoop, EachLoop>;

	// Sortie d'un terminal de pieces : les pieces vont au puits, translatees du
	// repere du terminal ; les champs d'ancre sont retenus pour la liaison.
	class Output : public PieceOutput
	{
	public:
		Output (Deriver &d, const Step &s, const TerminalDeclaration &t, const Translation &at) : m_d (d), m_s (s), m_t (t), m_at (at) {}

		void Piece (const Mesh &piece, std::any tag) override { m_d.Emit (m_s, piece, m_at, std::move (tag)); }
		void Anchor (const std::string &field, double value) override
		{
			if (!m_t.HasAnchorField (field))
				throw std::logic_error ("terminal '" + m_s.name.name + "' : champ d'ancre non declare '" + field + "'");
			m_fields[field] = value;
		}
		void Object (std::any object) override
		{
			if (m_t.object.empty ())
				throw std::logic_error ("terminal '" + m_s.name.name + "' : objet rendu sans type d'objet declare");
			if (m_object.has_value ())
				throw std::logic_error ("terminal '" + m_s.name.name + "' : objet rendu deux fois");
			// Un objet vide laisse l'objet non rendu : refuse apres l'execution.
			m_object = std::move (object);
		}
		const std::map<std::string, double> &Fields () const { return m_fields; }
		std::any                            &TakenObject () { return m_object; }

	private:
		Deriver                      &m_d;
		const Step                   &m_s;
		const TerminalDeclaration    &m_t;
		Translation                   m_at;
		std::map<std::string, double> m_fields;
		std::any                      m_object;
	};

	[[noreturn]] void Fail (ErrorCategory c, const std::string &subject, Position at, const std::string &motif) const
	{
		throw GrammarError (c, subject, m_g.source, at, motif);
	}

	ScopePtr NewScope ()
	{
		auto scope = std::make_shared<Scope> ();
		m_functions.Equip (scope->ev, &m_globals, [this] (const Expr &e) {
			// Apres la resolution du chargement, seul un champ d'ancre peut manquer.
			if (e.text.find ('.') != std::string::npos)
				Fail (ErrorCategory::AncreAbsente, Prefix (e.text), PositionOf (e),
				      "ancre '" + Prefix (e.text) + "' lue avant sa liaison");
		});
		return scope;
	}

	const Frame &FrameOf (const Shape &shape) const { return std::get<Volume> (shape).frame; }

	// Un repere : nom de genre frame, ou conditionnelle entre reperes.
	Frame EvalFrame (const Expr &e, Scope &scope) const
	{
		if (e.kind == Expr::Kind::Name)
			return scope.frames.at (e.text);
		if (e.kind == Expr::Kind::If)
			return scope.ev.Truth (*e.args[0]) ? EvalFrame (*e.args[1], scope) : EvalFrame (*e.args[2], scope);
		throw std::logic_error ("repere : expression de genre frame inattendue");
	}

	PositionalValue Argument (const Expr &e, Genre genre, Scope &scope) const
	{
		PositionalValue v;
		v.genre = genre;
		if (genre == Genre::Frame)
			v.frame = EvalFrame (e, scope);
		else if (genre == Genre::Num)
			v.number = scope.ev.Number (e);
		else if (genre == Genre::Object)
		{
			// Nom d'ancre nu, verifie au chargement.
			const auto it = m_objects.find (e.text);
			if (it == m_objects.end ())
				Fail (ErrorCategory::AncreAbsente, e.text, PositionOf (e), "ancre '" + e.text + "' lue avant sa liaison");
			v.object = it->second;
		}
		else
			v.string = scope.ev.Eval (e).string;
		return v;
	}

	Shape Place (const Placement &p, Scope &scope, const Shape &current) const
	{
		if (p.kind == Placement::Kind::None)
			return current;
		Translation t;
		if (p.kind == Placement::Kind::Translation)
		{
			t.x = scope.ev.Number (*p.translation[0]);
			t.y = scope.ev.Number (*p.translation[1]);
			t.z = scope.ev.Number (*p.translation[2]);
		}
		else
			t = scope.frames.at (p.frame.name).t;
		Volume v;
		v.frame = Compose (FrameOf (current), t);
		const Translation &c = v.frame.t;
		if (!std::isfinite (c.x) || !std::isfinite (c.y) || !std::isfinite (c.z))
			Fail (ErrorCategory::Evaluation, "", p.at, "placement : translation composee non finie");
		return v;
	}

	// Developpe `symbol`, ses arguments deja evalues : premiere alternative dont la
	// garde est vraie, dans l'ordre du texte.
	void Expand (const std::string &symbol, const std::vector<PositionalValue> &arguments, const Shape &shape)
	{
		for (const Rule *r : m_alternatives.at (symbol))
		{
			ScopePtr scope = NewScope ();
			for (std::size_t i = 0; i < r->formals.size (); ++i)
			{
				const std::string &name = r->formals[i].name.name;
				const PositionalValue &a = arguments[i];
				if (a.genre == Genre::Frame)
					scope->frames[name] = a.frame;
				else
				{
					Value v;
					v.isString = a.genre == Genre::Str;
					v.number = a.number;
					v.string = a.string;
					scope->ev.env[name] = v;
				}
			}
			if (!r->guard || scope->ev.Truth (*r->guard))
			{
				Body b;
				b.steps = &r->body;
				b.scope = std::move (scope);
				b.shape = shape;
				m_stack.push_back (std::move (b));
				return;
			}
		}
	}

	void CountRun (const Step &s)
	{
		if (++m_runs > m_limits.terminalRuns)
			Fail (ErrorCategory::Limite, "", s.name.at,
			      "plus de " + std::to_string (m_limits.terminalRuns) + " executions de terminaux");
	}

	// `count` developpements de plus (DerivationLimits), avant le travail qu'ils
	// comptent ; le total ne depasse jamais la limite.
	void CountDevelopments (Position at, std::size_t count = 1)
	{
		if (count > m_limits.developments - m_developments)
			Fail (ErrorCategory::Limite, "", at, "plus de " + std::to_string (m_limits.developments) + " developpements");
		m_developments += count;
	}

	TerminalCall MakeCall (const Step &s, const TerminalDeclaration &t, Scope &scope, const Shape &shape) const
	{
		TerminalCall call;
		call.terminal = s.name.name;
		call.line = s.name.at.line;
		call.column = s.name.at.column;
		call.shape = shape;
		call.context = &m_context;
		for (std::size_t i = 0; i < t.positional.size (); ++i)
			call.positional.push_back (Argument (*s.arguments[i], t.positional[i].genre, scope));
		return call;
	}

	NamedValue Named (const NamedArgument &a, Scope &scope)
	{
		NamedValue v;
		v.form = a.form;
		v.unit = a.unit.name;
		v.convention = a.convention;
		v.line = a.key.at.line;
		for (const Located &s : a.sources)
			v.sources.push_back (s.name);
		switch (a.form)
		{
		case ArgumentForm::Expr:
		{
			double x = scope.ev.Number (*a.values[0]);
			if (v.unit == "1")
			{
				// Compte : entier le plus proche, a 1e-9 pres.
				const double r = std::round (x);
				if (std::fabs (x - r) > 1e-9)
					Fail (ErrorCategory::Evaluation, "", PositionOf (*a.values[0]), "compte non entier : " + std::to_string (x));
				x = r;
			}
			v.values.push_back (x);
			break;
		}
		case ArgumentForm::Missing:
			break;
		case ArgumentForm::Series:
			v.values = scope.ev.Numbers (a.values);
			CountDevelopments (a.key.at, v.values.size ());
			v.kinds = a.kinds;
			if (v.values.size () != v.kinds.size ())
				Fail (ErrorCategory::Evaluation, "", a.key.at,
				      "serie : " + std::to_string (v.values.size ()) + " valeurs pour " + std::to_string (v.kinds.size ()) + " mots");
			break;
		case ArgumentForm::Polygon:
			v.values = scope.ev.Numbers (a.values);
			v.h = scope.ev.Numbers (a.h);
			CountDevelopments (a.key.at, v.values.size () + v.h.size ());
			if (v.values.size () != v.h.size () || v.values.empty ())
				Fail (ErrorCategory::Evaluation, "", a.key.at, "polygone : listes u et h vides ou de tailles differentes");
			break;
		}
		return v;
	}

	// Ajout d'une piece, refus avant tout ajout : triangles seulement ; faces et
	// sommets ajoutes par cette derivation dans les limites (le total ajoute ne
	// les depasse jamais) ; total du puits indexable en 32 bits ; sommets dans la
	// plage float.
	void Emit (const Step &s, const Mesh &piece, const Translation &at, std::any tag)
	{
		const unsigned faces = piece.GetNFaces ();
		if (const unsigned f = FirstNonTriangle (piece); f < faces)
			Fail (ErrorCategory::Primitive, s.name.name, s.name.at,
			      "terminal '" + s.name.name + "' : piece non triangulee (face " + std::to_string (f) + ", " +
			          std::to_string (piece.GetFaceNVertices (f)) + " sommets)");
		const std::size_t vertices = piece.GetVertices ().size () / 3;
		if (faces > m_limits.faces - (m_sink.FaceCount () - m_firstFace))
			Fail (ErrorCategory::Limite, "", s.name.at, "plus de " + std::to_string (m_limits.faces) + " faces");
		if (vertices > 3 * m_limits.faces - (m_sink.VertexCount () - m_firstVertex))
			Fail (ErrorCategory::Limite, "", s.name.at, "plus de " + std::to_string (3 * m_limits.faces) + " sommets");
		if (vertices > kMaxIndexCount - m_sink.VertexCount () || faces > kMaxIndexCount - m_sink.FaceCount ())
			Fail (ErrorCategory::Limite, "", s.name.at, "puits au-dela de 2^32 - 1 sommets ou faces");
		const std::size_t beyond = FirstVertexBeyondFloat (piece, at);
		if (beyond < vertices)
			Fail (ErrorCategory::Evaluation, "", s.name.at,
			      "terminal '" + s.name.name + "' : sommet " + std::to_string (beyond) + " hors de la plage float");
		m_sink.Append (piece, at, s.name.name, std::move (tag));
	}

	void RunTerminal (const Step &s, Scope &scope, const Shape &shape)
	{
		CountRun (s);
		const TerminalDeclaration &t = *m_registry.FindTerminal (s.name.name);
		TerminalCall call = MakeCall (s, t, scope, shape);
		for (const NamedArgument &a : s.namedArguments)
			call.named[a.key.name] = Named (a, scope);
		call.shape = Place (s.placement, scope, shape);
		if (!s.anchor.name.empty () && m_bound.count (s.anchor.name))
			Fail (ErrorCategory::AncreDupliquee, s.anchor.name, s.bindAt, "ancre '" + s.anchor.name + "' deja liee");
		if (!t.pieces)
			throw std::logic_error ("terminal '" + s.name.name + "' sans implementation");
		Output out (*this, s, t, FrameOf (call.shape).t);
		try
		{
			t.pieces (call, out);
		}
		catch (const GrammarError &)
		{
			throw;
		}
		catch (const std::invalid_argument &e)
		{
			Fail (ErrorCategory::Primitive, s.name.name, s.name.at, e.what ());
		}
		if (!t.object.empty () && !out.TakenObject ().has_value ())
			throw std::logic_error ("terminal '" + s.name.name + "' : objet declare non rendu");
		if (s.anchor.name.empty ())
			return;
		for (const std::string &field : t.anchorFields)
		{
			const auto it = out.Fields ().find (field);
			if (it == out.Fields ().end ())
				throw std::logic_error ("terminal '" + s.name.name + "' : champ d'ancre '" + field + "' non donne");
			Value v;
			v.number = it->second;
			m_globals[s.anchor.name + "." + field] = v;
		}
		if (!t.object.empty ())
			m_objects[s.anchor.name] = std::move (out.TakenObject ());
		m_bound.insert (s.anchor.name);
	}

	void RunEach (const Step &s, const ScopePtr &scope, const Shape &shape)
	{
		CountRun (s);
		const TerminalDeclaration &t = *m_registry.FindTerminal (s.name.name);
		const TerminalCall call = MakeCall (s, t, *scope, shape);
		if (!t.sequence)
			throw std::logic_error ("terminal '" + s.name.name + "' sans implementation");
		EachLoop loop;
		try
		{
			loop.elements = t.sequence (call);
		}
		catch (const GrammarError &)
		{
			throw;
		}
		catch (const std::invalid_argument &e)
		{
			Fail (ErrorCategory::Primitive, s.name.name, s.name.at, e.what ());
		}
		if (loop.elements.size () > m_limits.iterations)
			Fail (ErrorCategory::Limite, "", s.at, "each : plus de " + std::to_string (m_limits.iterations) + " iterations");
		if (loop.elements.empty ())
			return;
		loop.step = &s;
		loop.scope = scope;
		loop.shape = shape;
		m_stack.push_back (std::move (loop));
	}

	void RunFor (const Step &s, const ScopePtr &scope, const Shape &shape)
	{
		const double from = scope->ev.Number (*s.from);
		const double to = scope->ev.Number (*s.to);
		if (from != std::floor (from))
			Fail (ErrorCategory::Evaluation, "", PositionOf (*s.from), "for : bornes entieres attendues");
		if (to != std::floor (to))
			Fail (ErrorCategory::Evaluation, "", PositionOf (*s.to), "for : bornes entieres attendues");
		if (std::fabs (from) > kMaxLoopBound)
			Fail (ErrorCategory::Evaluation, "", PositionOf (*s.from), "for : borne hors de [-2^53, 2^53]");
		if (std::fabs (to) > kMaxLoopBound)
			Fail (ErrorCategory::Evaluation, "", PositionOf (*s.to), "for : borne hors de [-2^53, 2^53]");
		const std::int64_t first = static_cast<std::int64_t> (from), last = static_cast<std::int64_t> (to);
		if (last < first)
			return;
		if (static_cast<std::uint64_t> (last - first) >= m_limits.iterations)
			Fail (ErrorCategory::Limite, "", s.at, "for : plus de " + std::to_string (m_limits.iterations) + " iterations");
		ForLoop loop;
		loop.step = &s;
		loop.current = first;
		loop.last = last;
		loop.scope = scope;
		loop.shape = shape;
		m_stack.push_back (std::move (loop));
	}

	void Execute (const Step &s, const ScopePtr &scope, const Shape &shape)
	{
		switch (s.kind)
		{
		case Step::Kind::Symbol:
		{
			CountDevelopments (s.at);
			const std::vector<Formal> &formals = m_alternatives.at (s.name.name).front ()->formals;
			std::vector<PositionalValue> arguments;
			for (std::size_t i = 0; i < formals.size (); ++i)
				arguments.push_back (Argument (*s.arguments[i], formals[i].genre, *scope));
			const Shape callee = Place (s.placement, *scope, shape);
			Expand (s.name.name, arguments, callee);
			return;
		}
		case Step::Kind::Terminal:
			RunTerminal (s, *scope, shape);
			return;
		case Step::Kind::For:
			RunFor (s, scope, shape);
			return;
		case Step::Kind::Each:
			RunEach (s, scope, shape);
			return;
		}
	}

	// Pile explicite : le dernier element est le corps ou la boucle en cours.
	void Loop ()
	{
		while (!m_stack.empty ())
		{
			Item &top = m_stack.back ();
			if (Body *b = std::get_if<Body> (&top))
			{
				if (b->next == b->steps->size ())
				{
					m_stack.pop_back ();
					continue;
				}
				const Step &s = (*b->steps)[b->next++];
				const ScopePtr scope = b->scope;
				const Shape shape = b->shape;
				Execute (s, scope, shape);
			}
			else if (ForLoop *f = std::get_if<ForLoop> (&top))
			{
				if (f->current > f->last)
				{
					m_stack.pop_back ();
					continue;
				}
				CountDevelopments (f->step->at);
				auto child = std::make_shared<Scope> (*f->scope);
				Value v;
				v.number = static_cast<double> (f->current);
				child->ev.env[f->step->variable.name] = v;
				++f->current;
				Body inner;
				inner.steps = &f->step->body;
				inner.scope = std::move (child);
				inner.shape = f->shape;
				m_stack.push_back (std::move (inner));
			}
			else
			{
				EachLoop &e = std::get<EachLoop> (top);
				if (e.next == e.elements.size ())
				{
					m_stack.pop_back ();
					continue;
				}
				CountDevelopments (e.step->at);
				auto child = std::make_shared<Scope> (*e.scope);
				SequenceElement &element = e.elements[e.next++];
				Frame frame;
				frame.t = element.t;
				frame.identity = false;
				frame.payload = std::move (element.payload);
				child->frames[e.step->variable.name] = std::move (frame);
				Body inner;
				inner.steps = &e.step->body;
				inner.scope = std::move (child);
				inner.shape = e.shape;
				m_stack.push_back (std::move (inner));
			}
		}
	}

	const GrammarTree                                   &m_g;
	const LibraryRegistry                               &m_registry;
	MeshSink                                            &m_sink;
	std::any                                            &m_context;   // [A-10], opaque
	DerivationLimits                                    m_limits;
	std::map<std::string, Value>                         m_globals;   // parametres, let, puis champs d'ancre "a.f"
	Functions                                            m_functions;
	std::map<std::string, std::vector<const Rule *>>     m_alternatives;
	std::set<std::string>                                m_bound;     // ancres liees
	std::map<std::string, std::any>                      m_objects;   // objets des ancres liees [A-8]
	std::vector<Item>                                    m_stack;
	std::size_t                                          m_runs = 0;
	std::size_t                                          m_developments = 0;
	std::size_t                                          m_firstFace;     // faces du puits avant la derivation
	std::size_t                                          m_firstVertex;   // sommets du puits avant la derivation
};

} // namespace

void Derive (const Instance &instance, MeshSink &sink, const DerivationLimits &limits)
{
	std::any context;
	Derive (instance, sink, context, limits);
}

void Derive (const Instance &instance, MeshSink &sink, std::any &context, const DerivationLimits &limits)
{
	if (!instance.grammar)
		throw std::invalid_argument ("Derive : instance sans grammaire");
	if (!instance.grammar->libraries)
		throw std::invalid_argument ("Derive : grammaire sans registre des bibliotheques");
	if (limits.faces > kMaxIndexCount / 3)
		throw std::invalid_argument ("Derive : limite de " + std::to_string (limits.faces) +
		                             " faces au-dela de (2^32 - 1) / 3, sommets non indexables en 32 bits");
	Deriver (instance, sink, context, limits).Run ();
}

} // namespace cgarchi::shape_grammar
