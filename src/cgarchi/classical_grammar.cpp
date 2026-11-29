#include <cgarchi/classical_grammar.h>

#include <cgarchi/architecture_gothic.h>
#include <cgarchi/classical_acanthus.h>
#include <cgarchi/classical_grammar_data.h>
#include <cgarchi/classical_orders_data.h>
#include <cgarchi/json_reader.h>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <bitset>
#include <functional>
#include <initializer_list>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace cgarchi::classical::grammar
{
namespace
{
using json = nlohmann::json;
using json_reader::JsonFault;

constexpr std::array<const char *, 5> kOrderNames {{"toscan", "dorique", "ionique", "corinthien", "composite"}};
constexpr std::array<const char *, 9> kParamNames {{"order", "pedestal", "entablature", "doricCornice", "envelope",
	                                               "flutes", "doricFlutes", "volutes", "capitalOrnaments"}};
constexpr std::array<const char *, 6> kAnchorNames {{"pedestalTop", "shaftFoot", "shaftTop", "capitalBottom",
	                                                 "capitalTop", "entablatureFoot"}};

struct Stop {};

GothicBuildError ErrorCode (JsonFault fault)
{
	switch (fault)
	{
	case JsonFault::Type: return GothicBuildError::JsonType;
	case JsonFault::Value: return GothicBuildError::JsonValue;
	case JsonFault::Missing: return GothicBuildError::JsonMissing;
	case JsonFault::Schema: return GothicBuildError::JsonSchema;
	}
	return GothicBuildError::JsonSchema;
}

class Reader final : public json_reader::StrictReader
{
public:
	explicit Reader (GothicBuildReport &report) : StrictReader (6), m_report (report) {}
	bool HasErrors () const { return m_report.HasErrors (); }
	// Faux en grammar/v1 : `has_data: "acanthus"` y est une cle inconnue.
	bool acceptsAcanthus = true;
	void Error (GothicBuildError code, const std::string &path, const std::string &message)
	{
		m_report.Record (code, path, message);
	}

private:
	void OnFault (JsonFault fault, const std::string &path, const std::string &message) override
	{
		Error (ErrorCode (fault), path, message);
	}
	GothicBuildReport &m_report;
};

[[noreturn]] void Reject (Reader &reader, GothicBuildError code, const std::string &path, const std::string &message)
{
	reader.Error (code, path, message);
	throw Stop {};
}

void CheckObject (Reader &reader, const json &value, const std::string &path,
	              std::initializer_list<const char *> fields,
	              std::initializer_list<const char *> required = {})
{
	if (!value.is_object ())
		Reject (reader, GothicBuildError::JsonType, path, "expected object");
	reader.Known (value, path, fields);
	reader.Require (value, path, required);
	if (!reader.HasErrors ())
		return;
	throw Stop {};
}

std::string ReadString (Reader &reader, const json &obj, const std::string &path, const char *key)
{
	std::string value;
	if (!reader.String (obj, path, key, value))
		throw Stop {};
	if (value.empty ())
		Reject (reader, GothicBuildError::JsonValue, json_reader::Join (path, key), "must not be empty");
	return value;
}

std::string ReadStringValue (Reader &reader, const json &value, const std::string &path)
{
	if (!value.is_string ())
		Reject (reader, GothicBuildError::JsonType, path, "expected string");
	const std::string text = value.get<std::string> ();
	if (text.empty ())
		Reject (reader, GothicBuildError::JsonValue, path, "must not be empty");
	return text;
}

std::optional<Guard> ReadGuard (Reader &reader, const json &value, const std::string &path, int depth = 0);

Param ReadParam (Reader &reader, const std::string &name, const std::string &path)
{
	for (std::size_t i = 0; i < kParamNames.size (); ++i)
		if (name == kParamNames[i])
			return static_cast<Param> (i);
	Reject (reader, GothicBuildError::JsonValue, path, "unknown parameter '" + name + "'");
}

Terminal ReadTerminal (Reader &reader, const std::string &value, const std::string &path, bool close)
{
	if (close)
	{
		if (value == "lathe") return Terminal::Lathe;
		if (value == "ionic.volutes") return Terminal::IonicVolutes;
		if (value == "corinthian.ornament") return Terminal::CorinthianOrnament;
	}
	else
	{
		if (value == "profile.member") return Terminal::ProfileMember;
		if (value == "profile.shaft") return Terminal::ProfileShaft;
	}
	Reject (reader, GothicBuildError::JsonValue, path, "unknown terminal '" + value + "'");
}

std::optional<Guard> ReadGuard (Reader &reader, const json &value, const std::string &path, int depth)
{
	if (depth > 64)
		Reject (reader, GothicBuildError::JsonValue, path, "guard nesting exceeds 64");
	if (!value.is_object ())
		Reject (reader, GothicBuildError::JsonType, path, "expected guard object");
	if (value.size () != 1)
		Reject (reader, GothicBuildError::JsonValue, path, "guard must contain exactly one operator");
	reader.Known (value, path, {"param", "eq", "not", "all", "any", "has_block", "has_data"});
	if (reader.HasErrors ())
		throw Stop {};
	Guard result;
	if (value.contains ("param"))
	{
		result.kind = GuardKind::Parameter;
		const std::string key = ReadStringValue (reader, value.at ("param"), json_reader::Join (path, "param"));
		result.parameter = ReadParam (reader, key, json_reader::Join (path, "param"));
		if (result.parameter != Param::Pedestal && result.parameter != Param::Entablature &&
		    result.parameter != Param::Envelope && result.parameter != Param::Flutes && result.parameter != Param::Volutes)
			Reject (reader, GothicBuildError::JsonValue, json_reader::Join (path, "param"), "parameter is not boolean");
		return result;
	}
	if (value.contains ("eq"))
	{
		result.kind = GuardKind::Equal;
		const json &items = value.at ("eq");
		if (!items.is_array ())
			Reject (reader, GothicBuildError::JsonType, json_reader::Join (path, "eq"), "expected two-element array");
		if (items.size () != 2)
			Reject (reader, GothicBuildError::JsonValue, json_reader::Join (path, "eq"), "expected two elements");
		const std::string paramName = ReadStringValue (reader, items[0], json_reader::Indexed (json_reader::Join (path, "eq"), 0));
		result.parameter = ReadParam (reader, paramName, json_reader::Indexed (json_reader::Join (path, "eq"), 0));
		result.value = ReadStringValue (reader, items[1], json_reader::Indexed (json_reader::Join (path, "eq"), 1));
		bool valid = false;
		switch (result.parameter)
		{
		case Param::Order:
			valid = std::find_if (kOrderNames.begin (), kOrderNames.end (), [&] (const char *s) { return result.value == s; }) !=
			        kOrderNames.end ();
			break;
		case Param::DoricCornice: valid = result.value == "dentils" || result.value == "mutules"; break;
		case Param::DoricFlutes: valid = result.value == "segment60" || result.value == "semicircle"; break;
		case Param::CapitalOrnaments: valid = result.value == "none" || result.value == "light" || result.value == "heavy"; break;
		default: break;
		}
		if (!valid)
			Reject (reader, GothicBuildError::JsonValue, json_reader::Indexed (json_reader::Join (path, "eq"), 1),
			        "value is outside the parameter domain");
		return result;
	}
	if (value.contains ("not"))
	{
		result.kind = GuardKind::Not;
		const auto child = ReadGuard (reader, value.at ("not"), json_reader::Join (path, "not"), depth + 1);
		result.children.push_back (*child);
		return result;
	}
	if (value.contains ("all") || value.contains ("any"))
	{
		const bool all = value.contains ("all");
		const char *key = all ? "all" : "any";
		result.kind = all ? GuardKind::All : GuardKind::Any;
		const json &items = value.at (key);
		if (!items.is_array ())
			Reject (reader, GothicBuildError::JsonType, json_reader::Join (path, key), "expected non-empty array");
		if (items.empty ())
			Reject (reader, GothicBuildError::JsonValue, json_reader::Join (path, key), "must not be empty");
		for (std::size_t i = 0; i < items.size (); ++i)
			result.children.push_back (*ReadGuard (reader, items[i], json_reader::Indexed (json_reader::Join (path, key), i), depth + 1));
		return result;
	}
	if (value.contains ("has_block"))
	{
		result.kind = GuardKind::HasBlock;
		result.key = ReadStringValue (reader, value.at ("has_block"), json_reader::Join (path, "has_block"));
		return result;
	}
	result.kind = GuardKind::HasData;
	result.key = ReadStringValue (reader, value.at ("has_data"), json_reader::Join (path, "has_data"));
	if (result.key != "volute" && result.key != "flutes" && !(result.key == "acanthus" && reader.acceptsAcanthus))
		Reject (reader, GothicBuildError::JsonValue, json_reader::Join (path, "has_data"), "unknown data key");
	return result;
}

Anchor ReadAnchor (Reader &reader, const std::string &name, const std::string &path)
{
	for (std::size_t i = 0; i < kAnchorNames.size (); ++i)
		if (name == kAnchorNames[i])
			return static_cast<Anchor> (i);
	Reject (reader, GothicBuildError::JsonValue, path, "unknown anchor '" + name + "'");
}

Child ReadChild (Reader &reader, const json &value, const std::string &path)
{
	if (!value.is_object ())
		Reject (reader, GothicBuildError::JsonType, path, "expected child object");
	const int alternatives = static_cast<int> (value.contains ("symbol")) + static_cast<int> (value.contains ("mark")) +
	                         static_cast<int> (value.contains ("insert"));
	if (alternatives != 1)
		Reject (reader, GothicBuildError::JsonValue, path, "child must define exactly one of symbol, mark, insert");
	Child child;
	if (value.contains ("symbol"))
	{
		CheckObject (reader, value, path, {"symbol", "args", "when"}, {"symbol"});
		child.kind = Child::Kind::Symbol;
		child.symbol = ReadString (reader, value, path, "symbol");
		if (value.contains ("args"))
		{
			const json &args = value.at ("args");
			CheckObject (reader, args, json_reader::Join (path, "args"), {"block"}, {});
			if (args.contains ("block"))
			{
				const json &block = args.at ("block");
				if (block.is_string ()) child.block = ReadStringValue (reader, block, json_reader::Join (json_reader::Join (path, "args"), "block"));
				else if (block.is_object ())
				{
					CheckObject (reader, block, json_reader::Join (json_reader::Join (path, "args"), "block"), {"arg"}, {"arg"});
					if (ReadString (reader, block, json_reader::Join (json_reader::Join (path, "args"), "block"), "arg") != "block")
						Reject (reader, GothicBuildError::JsonValue, json_reader::Join (path, "args.block.arg"), "only the block argument is supported");
					child.blockFromArgument = true;
				}
				else Reject (reader, GothicBuildError::JsonType, json_reader::Join (path, "args.block"), "expected string or argument reference");
			}
		}
		if (value.contains ("when"))
			child.when = ReadGuard (reader, value.at ("when"), json_reader::Join (path, "when"));
		return child;
	}
	if (value.contains ("mark"))
	{
		CheckObject (reader, value, path, {"mark", "when"}, {"mark"});
		child.kind = Child::Kind::Mark;
		child.anchor = ReadAnchor (reader, ReadString (reader, value, path, "mark"), json_reader::Join (path, "mark"));
		if (value.contains ("when"))
			child.when = ReadGuard (reader, value.at ("when"), json_reader::Join (path, "when"));
		return child;
	}
	CheckObject (reader, value, path, {"insert"}, {"insert"});
	child.kind = Child::Kind::Insert;
	child.terminal = ReadTerminal (reader, ReadString (reader, value, path, "insert"), json_reader::Join (path, "insert"), false);
	return child;
}

std::string ReadRuleOp (Reader &reader, const json &obj, const std::string &path)
{
	return ReadString (reader, obj, path, "op");
}

Rule ReadRule (Reader &reader, const json &value, const std::string &path)
{
	if (!value.is_object ())
		Reject (reader, GothicBuildError::JsonType, path, "expected rule object");
	CheckObject (reader, value, path,
	             {"id", "lhs", "op", "children", "block", "members", "order", "child", "cases", "terminal"},
	             {"id", "lhs", "op"});
	Rule rule;
	rule.id = ReadString (reader, value, path, "id");
	rule.lhs = ReadString (reader, value, path, "lhs");
	const std::string op = ReadRuleOp (reader, value, path);
	if (op == "stack_z")
	{
		reader.Known (value, path, {"id", "lhs", "op", "children"});
		if (reader.HasErrors ()) throw Stop {};
		rule.op = Op::StackZ;
		if (!value.contains ("children"))
			Reject (reader, GothicBuildError::JsonMissing, json_reader::Join (path, "children"), "required field is missing");
		if (!value.at ("children").is_array ())
			Reject (reader, GothicBuildError::JsonType, json_reader::Join (path, "children"), "expected array");
		const json &children = value.at ("children");
		for (std::size_t i = 0; i < children.size (); ++i)
			rule.children.push_back (ReadChild (reader, children[i], json_reader::Indexed (json_reader::Join (path, "children"), i)));
	}
	else if (op == "split_from_data")
	{
		reader.Known (value, path, {"id", "lhs", "op", "block", "members", "order", "child"});
		if (reader.HasErrors ()) throw Stop {};
		rule.op = Op::SplitFromData;
		if (!value.contains ("block")) Reject (reader, GothicBuildError::JsonMissing, json_reader::Join (path, "block"), "required field is missing");
		const json &block = value.at ("block");
		if (block.is_string ()) rule.block = ReadStringValue (reader, block, json_reader::Join (path, "block"));
		else if (block.is_object ())
		{
			CheckObject (reader, block, json_reader::Join (path, "block"), {"arg"}, {"arg"});
			if (ReadString (reader, block, json_reader::Join (path, "block"), "arg") != "block")
				Reject (reader, GothicBuildError::JsonValue, json_reader::Join (path, "block.arg"), "only the block argument is supported");
			rule.blockFromArgument = true;
		}
		else Reject (reader, GothicBuildError::JsonType, json_reader::Join (path, "block"), "expected string or argument reference");
		if (!value.contains ("members")) Reject (reader, GothicBuildError::JsonMissing, json_reader::Join (path, "members"), "required field is missing");
		const std::string members = ReadString (reader, value, path, "members");
		if (members == "all") rule.members = MemberFilter::All;
		else if (members == "in_module") rule.members = MemberFilter::InModule;
		else if (members == "outside_module") rule.members = MemberFilter::OutsideModule;
		else Reject (reader, GothicBuildError::JsonValue, json_reader::Join (path, "members"), "unknown member filter");
		if (!value.contains ("order")) Reject (reader, GothicBuildError::JsonMissing, json_reader::Join (path, "order"), "required field is missing");
		if (ReadString (reader, value, path, "order") != "reverse")
			Reject (reader, GothicBuildError::JsonValue, json_reader::Join (path, "order"), "only reverse order is supported");
		if (!value.contains ("child")) Reject (reader, GothicBuildError::JsonMissing, json_reader::Join (path, "child"), "required field is missing");
		rule.childSymbol = ReadString (reader, value, path, "child");
	}
	else if (op == "select")
	{
		reader.Known (value, path, {"id", "lhs", "op", "cases"});
		if (reader.HasErrors ()) throw Stop {};
		rule.op = Op::Select;
		if (!value.contains ("cases")) Reject (reader, GothicBuildError::JsonMissing, json_reader::Join (path, "cases"), "required field is missing");
		const json &cases = value.at ("cases");
		if (!cases.is_array ()) Reject (reader, GothicBuildError::JsonType, json_reader::Join (path, "cases"), "expected array");
		for (std::size_t i = 0; i < cases.size (); ++i)
		{
			const std::string casePath = json_reader::Indexed (json_reader::Join (path, "cases"), i);
			if (!cases[i].is_object ()) Reject (reader, GothicBuildError::JsonType, casePath, "expected case object");
			CheckObject (reader, cases[i], casePath, {"when", "symbol", "args"}, {"symbol"});
			SelectCase item;
			item.child.kind = Child::Kind::Symbol;
			item.child.symbol = ReadString (reader, cases[i], casePath, "symbol");
			if (cases[i].contains ("args"))
			{
				const json &args = cases[i].at ("args");
				CheckObject (reader, args, json_reader::Join (casePath, "args"), {"block"}, {});
				if (args.contains ("block"))
				{
					const json &block = args.at ("block");
					if (block.is_string ()) item.child.block = ReadStringValue (reader, block, json_reader::Join (json_reader::Join (casePath, "args"), "block"));
					else if (block.is_object ())
					{
						const std::string blockPath = json_reader::Join (json_reader::Join (casePath, "args"), "block");
						CheckObject (reader, block, blockPath, {"arg"}, {"arg"});
						if (ReadString (reader, block, blockPath, "arg") != "block")
							Reject (reader, GothicBuildError::JsonValue, blockPath + ".arg", "only the block argument is supported");
						item.child.blockFromArgument = true;
					}
					else Reject (reader, GothicBuildError::JsonType, json_reader::Join (json_reader::Join (casePath, "args"), "block"), "expected string or argument reference");
				}
			}
			if (cases[i].contains ("when")) item.when = ReadGuard (reader, cases[i].at ("when"), json_reader::Join (casePath, "when"));
			rule.cases.push_back (std::move (item));
		}
		if (rule.cases.empty () || rule.cases.back ().when)
			Reject (reader, GothicBuildError::JsonValue, json_reader::Join (path, "cases"), "select requires a final unguarded case");
	}
	else if (op == "insert")
	{
		reader.Known (value, path, {"id", "lhs", "op", "terminal"});
		if (reader.HasErrors ()) throw Stop {};
		rule.op = Op::Insert;
		if (!value.contains ("terminal")) Reject (reader, GothicBuildError::JsonMissing, json_reader::Join (path, "terminal"), "required field is missing");
		rule.terminal = ReadTerminal (reader, ReadString (reader, value, path, "terminal"), json_reader::Join (path, "terminal"), false);
	}
	else Reject (reader, GothicBuildError::JsonValue, json_reader::Join (path, "op"), "unknown operator '" + op + "'");
	return rule;
}

} // namespace

} // namespace cgarchi::classical::grammar

namespace cgarchi::classical::grammar
{
namespace
{

constexpr const char *ParamName (Param p)
{
	return kParamNames[static_cast<std::size_t> (p)];
}

const char *AnchorName (Anchor a)
{
	return kAnchorNames[static_cast<std::size_t> (a)];
}

const char *TerminalName (Terminal t)
{
	switch (t)
	{
	case Terminal::ProfileMember: return "profile.member";
	case Terminal::ProfileShaft: return "profile.shaft";
	case Terminal::Lathe: return "lathe";
	case Terminal::IonicVolutes: return "ionic.volutes";
	case Terminal::CorinthianOrnament: return "corinthian.ornament";
	}
	return "";
}

// Évaluation statique d'une garde pour un ordre couvert : l'ordre et ses données
// sont connus ; `capitalOrnaments` l'est s'il est fixé, les autres paramètres non.
struct OrderContext
{
	Order order;
	const OrderData &data;
	const char *capitalOrnaments = nullptr;
};

enum class Truth { False, True, Unknown };

Truth Evaluate (const Guard &guard, const OrderContext &context)
{
	switch (guard.kind)
	{
	case GuardKind::Parameter: return Truth::Unknown;
	case GuardKind::Equal:
		if (guard.parameter == Param::Order)
			return guard.value == OrderKey (context.order) ? Truth::True : Truth::False;
		if (guard.parameter == Param::CapitalOrnaments && context.capitalOrnaments)
			return guard.value == context.capitalOrnaments ? Truth::True : Truth::False;
		return Truth::Unknown;
	case GuardKind::HasBlock:
		if (context.data.FindBlock (guard.key)) return Truth::True;
		return context.data.FindGap (guard.key) ? Truth::Unknown : Truth::False;
	case GuardKind::HasData: return OrderHasData (context.data, guard.key) ? Truth::True : Truth::False;
	case GuardKind::Not:
	{
		const Truth child = Evaluate (guard.children.front (), context);
		return child == Truth::True ? Truth::False : child == Truth::False ? Truth::True : Truth::Unknown;
	}
	case GuardKind::All:
	{
		bool unknown = false;
		for (const Guard &child : guard.children)
		{
			const Truth result = Evaluate (child, context);
			if (result == Truth::False) return Truth::False;
			unknown |= result == Truth::Unknown;
		}
		return unknown ? Truth::Unknown : Truth::True;
	}
	case GuardKind::Any:
	{
		bool unknown = false;
		for (const Guard &child : guard.children)
		{
			const Truth result = Evaluate (child, context);
			if (result == Truth::True) return Truth::True;
			unknown |= result == Truth::Unknown;
		}
		return unknown ? Truth::Unknown : Truth::False;
	}
	}
	return Truth::Unknown;
}

std::string RulePath (std::size_t index)
{
	return "rules[" + std::to_string (index) + "]";
}

// Ordre postfixe des règles (chaque règle après celles qu'elle cite) ; refuse un
// cycle. Parcours en profondeur à pile explicite : aucune récursion.
std::vector<int> PostOrderRefusingCycles (Reader &reader, const Grammar &grammar)
{
	const std::size_t n = grammar.rules.size ();
	std::vector<std::vector<int>> next (n);
	for (std::size_t i = 0; i < n; ++i)
	{
		const Rule &rule = grammar.rules[i];
		if (rule.op == Op::StackZ)
			for (const Child &child : rule.children)
				if (child.kind == Child::Kind::Symbol) next[i].push_back (child.rule);
		if (rule.op == Op::SplitFromData) next[i].push_back (rule.childRule);
		if (rule.op == Op::Select)
			for (const SelectCase &item : rule.cases) next[i].push_back (item.child.rule);
	}
	enum : unsigned char { kWhite, kGrey, kBlack };
	std::vector<unsigned char> state (n, kWhite);
	std::vector<int> order;
	order.reserve (n);
	std::vector<std::pair<int, std::size_t>> stack;
	for (std::size_t root = 0; root < n; ++root)
	{
		if (state[root] != kWhite) continue;
		state[root] = kGrey;
		stack.emplace_back (static_cast<int> (root), 0);
		while (!stack.empty ())
		{
			const int node = stack.back ().first;
			const std::vector<int> &successors = next[static_cast<std::size_t> (node)];
			if (stack.back ().second < successors.size ())
			{
				const int child = successors[stack.back ().second++];
				if (state[static_cast<std::size_t> (child)] == kGrey)
					Reject (reader, GothicBuildError::JsonValue, RulePath (static_cast<std::size_t> (child)), "cycle in symbol graph");
				if (state[static_cast<std::size_t> (child)] == kWhite)
				{
					state[static_cast<std::size_t> (child)] = kGrey;
					stack.emplace_back (child, 0);
				}
			}
			else
			{
				state[static_cast<std::size_t> (node)] = kBlack;
				order.push_back (node);
				stack.pop_back ();
			}
		}
	}
	return order;
}

// `profile.shaft` lit l'ancrage shaftFoot : un `mark shaftFoot` non gardé doit le
// précéder dans l'ordre de dérivation. Le fût s'arrête sous fut_haut : un second
// `profile.shaft` sur le même shaftFoot a une hauteur nulle ou négative, donc un
// `mark shaftFoot` non gardé doit aussi séparer deux `profile.shaft`
// successifs. Une règle se résume, indépendamment de son contexte, par les
// ancrages qu'elle pose à coup sûr (`gives`), par le premier `profile.shaft`
// qu'elle atteint avant d'avoir posé shaftFoot (`needs`, chemin du site, vide
// sinon), par l'état du fût à sa sortie (`spends`) et par le premier
// `profile.shaft` qu'elle atteint derrière un fût déjà posé sur le même
// shaftFoot (`repeats`). Une garde est supposée vraie pour ce qui mène à un
// échec (`needs`, `repeats`, fût posé) et fausse pour ce qui l'empêche (`gives`,
// shaftFoot reposé) ; un `select` retient le pire de ses cas ; un
// `split_from_data` peut développer zéro, un ou plusieurs membres. Calcul en
// ordre postfixe : une fois par règle.
void ValidateAnchorOrder (Reader &reader, const Grammar &grammar, const std::vector<int> &postOrder)
{
	using Anchors = std::bitset<kAnchorNames.size ()>;
	// État du fût à la sortie d'une règle, du plus favorable au pire : shaftFoot
	// reposé sans fût depuis, état d'entrée conservé, fût posé sur le shaftFoot
	// courant.
	enum class Spend : unsigned char { Fresh, Unchanged, Spent };
	const auto worst = [] (Spend a, Spend b) { return std::max (a, b); };
	const std::size_t foot = static_cast<std::size_t> (Anchor::ShaftFoot);
	const std::size_t n = grammar.rules.size ();
	std::vector<Anchors> gives (n);
	std::vector<std::string> needs (n);
	std::vector<Spend> spends (n, Spend::Unchanged);
	std::vector<std::string> repeats (n);
	for (const int index : postOrder)
	{
		const std::size_t i = static_cast<std::size_t> (index);
		const Rule &rule = grammar.rules[i];
		Anchors given;
		std::string need;
		Spend spend = Spend::Unchanged;
		std::string repeat;
		if (rule.op == Op::StackZ)
		{
			for (std::size_t k = 0; k < rule.children.size (); ++k)
			{
				const Child &child = rule.children[k];
				if (child.kind == Child::Kind::Mark)
				{
					if (child.when) continue;
					given.set (static_cast<std::size_t> (child.anchor));
					if (child.anchor == Anchor::ShaftFoot) spend = Spend::Fresh;
					continue;
				}
				if (child.kind == Child::Kind::Insert)
				{
					if (child.terminal != Terminal::ProfileShaft) continue;
					const std::string site = RulePath (i) + ".children[" + std::to_string (k) + "].insert";
					if (need.empty () && !given.test (foot)) need = site;
					if (repeat.empty () && spend == Spend::Spent) repeat = site;
					spend = Spend::Spent;
					continue;
				}
				const std::size_t sub = static_cast<std::size_t> (child.rule);
				if (need.empty () && !needs[sub].empty () && !given.test (foot))
					need = needs[sub];
				if (repeat.empty ()) repeat = repeats[sub];
				if (repeat.empty () && spend == Spend::Spent) repeat = needs[sub];
				if (child.when)
					spend = worst (spend, spends[sub] == Spend::Spent ? Spend::Spent : Spend::Fresh);
				else
				{
					given |= gives[sub];
					if (spends[sub] != Spend::Unchanged) spend = spends[sub];
				}
			}
		}
		else if (rule.op == Op::Select)
		{
			given.set ();
			spend = Spend::Fresh;
			for (const SelectCase &item : rule.cases)
			{
				const std::size_t sub = static_cast<std::size_t> (item.child.rule);
				given &= gives[sub];
				if (need.empty ()) need = needs[sub];
				if (repeat.empty ()) repeat = repeats[sub];
				spend = worst (spend, spends[sub]);
			}
		}
		else if (rule.op == Op::SplitFromData)
		{
			const std::size_t sub = static_cast<std::size_t> (rule.childRule);
			need = needs[sub];
			repeat = repeats[sub];
			if (repeat.empty () && spends[sub] == Spend::Spent) repeat = needs[sub];
			spend = worst (spends[sub], Spend::Unchanged);
		}
		else if (rule.terminal == Terminal::ProfileShaft)
		{
			need = RulePath (i) + ".terminal";
			spend = Spend::Spent;
		}
		gives[i] = given;
		needs[i] = std::move (need);
		spends[i] = spend;
		repeats[i] = std::move (repeat);
	}
	const std::size_t axiom = static_cast<std::size_t> (grammar.axiom);
	if (!needs[axiom].empty ())
		Reject (reader, GothicBuildError::JsonValue, needs[axiom], "profile.shaft requires an earlier unguarded mark shaftFoot");
	if (!repeats[axiom].empty ())
		Reject (reader, GothicBuildError::JsonValue, repeats[axiom],
		        "profile.shaft follows a profile.shaft without an intervening unguarded mark shaftFoot");
}

// `profile.member` lit le membre courant d'un `split_from_data` : il ne doit être
// atteignable depuis l'axiome que sous un tel opérateur. Les gardes sont supposées
// vraies.
void ValidateMemberContext (Reader &reader, const Grammar &grammar)
{
	std::vector<unsigned char> seen (grammar.rules.size (), 0);
	std::vector<int> stack {grammar.axiom};
	seen[static_cast<std::size_t> (grammar.axiom)] = 1;
	const char *message = "profile.member requires an enclosing split_from_data";
	auto push = [&] (int index) {
		if (seen[static_cast<std::size_t> (index)]) return;
		seen[static_cast<std::size_t> (index)] = 1;
		stack.push_back (index);
	};
	while (!stack.empty ())
	{
		const std::size_t i = static_cast<std::size_t> (stack.back ());
		stack.pop_back ();
		const Rule &rule = grammar.rules[i];
		if (rule.op == Op::StackZ)
			for (std::size_t k = 0; k < rule.children.size (); ++k)
			{
				const Child &child = rule.children[k];
				if (child.kind == Child::Kind::Insert && child.terminal == Terminal::ProfileMember)
					Reject (reader, GothicBuildError::JsonValue, RulePath (i) + ".children[" + std::to_string (k) + "].insert", message);
				if (child.kind == Child::Kind::Symbol) push (child.rule);
			}
		else if (rule.op == Op::Select)
			for (const SelectCase &item : rule.cases) push (item.child.rule);
		else if (rule.op == Op::Insert && rule.terminal == Terminal::ProfileMember)
			Reject (reader, GothicBuildError::JsonValue, RulePath (i) + ".terminal", message);
	}
}

// Les terminaux de clôture exigent leurs données : `ionic.volutes` une volute,
// `corinthian.ornament` le corinthien et un capitalOrnaments autre que none. Pour
// chaque ordre couvert qui ne les fournit pas, la garde de l'étape doit être
// fausse statiquement.
void ValidateCloseData (Reader &reader, const Grammar &grammar, const OrdersData &data)
{
	for (std::size_t i = 0; i < grammar.close.size (); ++i)
	{
		const CloseStep &step = grammar.close[i];
		const std::string path = json_reader::Indexed ("close", i);
		const auto reachable = [&] (const OrderContext &context) {
			return !step.when || Evaluate (*step.when, context) != Truth::False;
		};
		for (Order order : grammar.covers)
		{
			if (!data.Find (order))
				continue;
			const OrderData &orderData = data.Get (order);
			if (step.terminal == Terminal::IonicVolutes && !orderData.volute && reachable ({order, orderData}))
				Reject (reader, GothicBuildError::JsonValue, path,
				        "ionic.volutes is reachable for covered order '" + orderData.key + "' without volute data");
			if (step.terminal != Terminal::CorinthianOrnament)
				continue;
			if (order != Order::Corinthian && reachable ({order, orderData}))
				Reject (reader, GothicBuildError::JsonValue, path,
				        "corinthian.ornament is reachable for covered order '" + orderData.key + "'");
			if (order == Order::Corinthian && reachable ({order, orderData, "none"}))
				Reject (reader, GothicBuildError::JsonValue, path, "corinthian.ornament is reachable with capitalOrnaments none");
		}
	}
}

// Chemins atteignables pour chaque ordre couvert présent dans les données,
// profondeur comptée selon kAxiomDepth : refuse une règle atteinte au-delà de
// limits.maxDepth et un bloc lié absent. Un split_from_data dont le bloc ne
// retient aucun membre ne développe pas sa règle membre ; un bloc en lacune est
// réputé présent, de membres inconnus : sa règle membre est développée. Une
// règle n'est revisitée pour un même argument que si elle est atteinte plus
// profond : au plus maxDepth visites par (ordre, règle, argument), récursion
// bornée par maxDepth.
void ValidateReachablePaths (Reader &reader, const Grammar &grammar, const OrdersData &data)
{
	std::map<std::tuple<int, int, std::string>, int> deepest;
	for (Order order : grammar.covers)
	{
		if (!data.Find (order))
			continue;
		const OrderContext context {order, data.Get (order)};
		std::function<void (int, const std::string &, int)> walk;
		const auto walkChild = [&] (const Child &child, const std::string &inheritedArgument, int depth) {
			if (child.kind != Child::Kind::Symbol) return;
			if (child.when && Evaluate (*child.when, context) == Truth::False) return;
			walk (child.rule, child.blockFromArgument ? inheritedArgument : child.block, depth);
		};
		walk = [&] (int index, const std::string &argument, int depth) {
			const std::string path = RulePath (static_cast<std::size_t> (index));
			if (depth > grammar.limits.maxDepth)
				Reject (reader, GothicBuildError::JsonValue, path, "rule is reachable at depth " + std::to_string (depth) +
				        ", beyond limits.maxDepth " + std::to_string (grammar.limits.maxDepth));
			const auto inserted = deepest.emplace (std::make_tuple (static_cast<int> (order), index, argument), depth);
			if (!inserted.second)
			{
				if (inserted.first->second >= depth) return;
				inserted.first->second = depth;
			}
			const Rule &rule = grammar.rules[static_cast<std::size_t> (index)];
			if (rule.op == Op::SplitFromData)
			{
				const std::string block = rule.blockFromArgument ? argument : rule.block;
				if (block.empty ())
					Reject (reader, GothicBuildError::JsonValue, path + ".block", "block argument is not bound");
				const Block *found = context.data.FindBlock (block);
				if (!found && context.data.FindGap (block))
					walk (rule.childRule, block, depth + 1);
				else if (!found)
					Reject (reader, GothicBuildError::JsonValue, path + ".block", "block '" + block + "' is absent from covered order '" +
					        context.data.key + "'");
				else if (std::any_of (found->members.begin (), found->members.end (),
				                      [&] (const Member &member) { return RetainsMember (rule.members, *found, member); }))
					walk (rule.childRule, block, depth + 1);
			}
			else if (rule.op == Op::StackZ)
				for (const Child &child : rule.children) walkChild (child, argument, depth + 1);
			else if (rule.op == Op::Select)
			{
				bool previousAlways = false;
				for (const SelectCase &item : rule.cases)
				{
					if (previousAlways) break;
					const Truth result = item.when ? Evaluate (*item.when, context) : Truth::True;
					if (result != Truth::False)
						walkChild (item.child, argument, depth + 1);
					if (result == Truth::True) previousAlways = true;
				}
			}
		};
		walk (grammar.axiom, {}, kAxiomDepth);
	}
}

void ValidateGrammar (Reader &reader, Grammar &grammar, const std::string &axiom, const OrdersData &data)
{
	std::map<std::string, int> symbols;
	for (std::size_t i = 0; i < grammar.rules.size (); ++i)
	{
		Rule &rule = grammar.rules[i];
		if (!symbols.emplace (rule.lhs, static_cast<int> (i)).second)
			Reject (reader, GothicBuildError::JsonValue, "rules[" + std::to_string (i) + "].lhs", "duplicate rule for symbol '" + rule.lhs + "'");
	}
	const auto root = symbols.find (axiom);
	if (root == symbols.end ()) Reject (reader, GothicBuildError::JsonValue, "axiom", "symbol has no rule: '" + axiom + "'");
	grammar.axiom = root->second;
	std::set<std::string> ids;
	for (std::size_t i = 0; i < grammar.rules.size (); ++i)
	{
		Rule &rule = grammar.rules[i];
		const std::string path = "rules[" + std::to_string (i) + "]";
		if (!ids.insert (rule.id).second)
			Reject (reader, GothicBuildError::JsonValue, path + ".id", "duplicate rule id");
		auto resolve = [&] (const std::string &symbol, const std::string &where) {
			const auto found = symbols.find (symbol);
			if (found == symbols.end ()) Reject (reader, GothicBuildError::JsonValue, where, "symbol has no rule: '" + symbol + "'");
			return found->second;
		};
		if (rule.op == Op::StackZ)
			for (std::size_t k = 0; k < rule.children.size (); ++k)
				if (rule.children[k].kind == Child::Kind::Symbol)
					rule.children[k].rule = resolve (rule.children[k].symbol, path + ".children[" + std::to_string (k) + "].symbol");
		if (rule.op == Op::SplitFromData) rule.childRule = resolve (rule.childSymbol, path + ".child");
		if (rule.op == Op::Select)
			for (std::size_t k = 0; k < rule.cases.size (); ++k)
				rule.cases[k].child.rule = resolve (rule.cases[k].child.symbol, path + ".cases[" + std::to_string (k) + "].symbol");
	}
	std::function<bool (const Guard &)> usesCloseParameter = [&] (const Guard &guard) {
		if ((guard.kind == GuardKind::Parameter && guard.parameter == Param::Volutes) ||
		    (guard.kind == GuardKind::Equal && guard.parameter == Param::CapitalOrnaments))
			return true;
		return std::any_of (guard.children.begin (), guard.children.end (), usesCloseParameter);
	};
	for (std::size_t i = 0; i < grammar.rules.size (); ++i)
	{
		const Rule &rule = grammar.rules[i];
		if (rule.op == Op::StackZ)
			for (std::size_t k = 0; k < rule.children.size (); ++k)
				if (rule.children[k].when && usesCloseParameter (*rule.children[k].when))
					Reject (reader, GothicBuildError::JsonValue,
					        "rules[" + std::to_string (i) + "].children[" + std::to_string (k) + "].when",
					        "profile rules cannot depend on close-phase parameters");
		if (rule.op == Op::Select)
			for (std::size_t k = 0; k < rule.cases.size (); ++k)
				if (rule.cases[k].when && usesCloseParameter (*rule.cases[k].when))
					Reject (reader, GothicBuildError::JsonValue,
					        "rules[" + std::to_string (i) + "].cases[" + std::to_string (k) + "].when",
					        "profile rules cannot depend on close-phase parameters");
	}

	const std::vector<int> postOrder = PostOrderRefusingCycles (reader, grammar);
	ValidateAnchorOrder (reader, grammar, postOrder);
	ValidateMemberContext (reader, grammar);
	ValidateReachablePaths (reader, grammar, data);
	ValidateCloseData (reader, grammar, data);
}

// Derivation d'une assignation, sans profil : suit les chemins que prendrait
// DeriveColumnProfile et s'arrete a la premiere lacune atteinte (bloc d'un
// split_from_data, fut d'un profile.shaft, bloc d'un has_block). Un (regle,
// argument) deja parcouru sans lacune n'en donne pas au second passage : il
// n'est parcouru qu'une fois, ce qui borne le cout par le nombre de regles et
// d'arguments.
class AvailabilityWalk
{
public:
	AvailabilityWalk (const Grammar &grammar, const OrderData &order, unsigned assignment)
		: m_grammar (grammar), m_order (order), m_assignment (assignment)
	{
	}

	std::string Run (int startRule)
	{
		Walk (startRule, {}, kAxiomDepth);
		return m_reason;
	}

private:
	bool Bit (Param parameter) const
	{
		for (std::size_t i = 0; i < kProfileParameters.size (); ++i)
			if (kProfileParameters[i] == parameter)
				return (m_assignment >> i) & 1u;
		return false;
	}

	void Fail (const BlockGap &gap)
	{
		if (m_reason.empty ())
			m_reason = "bloc " + gap.block + " : " + gap.reason + " (" + gap.path + ")";
	}

	bool Holds (const Guard &guard)
	{
		switch (guard.kind)
		{
		case GuardKind::Parameter: return Bit (guard.parameter);
		case GuardKind::Equal:
			if (guard.parameter == Param::Order) return guard.value == OrderKey (m_order.order);
			if (guard.parameter == Param::DoricCornice) return guard.value == (Bit (Param::DoricCornice) ? "mutules" : "dentils");
			if (guard.parameter == Param::DoricFlutes) return guard.value == (Bit (Param::DoricFlutes) ? "segment60" : "semicircle");
			return false;
		case GuardKind::Not: return !Holds (guard.children.front ());
		case GuardKind::All:
			for (const Guard &child : guard.children)
				if (!Holds (child)) return false;
			return true;
		case GuardKind::Any:
			for (const Guard &child : guard.children)
				if (Holds (child)) return true;
			return false;
		case GuardKind::HasBlock:
			if (m_order.FindBlock (guard.key)) return true;
			if (const BlockGap *gap = m_order.FindGap (guard.key)) Fail (*gap);
			return false;
		case GuardKind::HasData: return OrderHasData (m_order, guard.key);
		}
		return false;
	}

	void Shaft ()
	{
		if (const BlockGap *gap = m_order.FindGap (kShaftGapBlock))
			Fail (*gap);
	}

	void Walk (int index, const std::string &argument, int depth)
	{
		if (!m_reason.empty () || index < 0 || static_cast<std::size_t> (index) >= m_grammar.rules.size () ||
		    depth > m_grammar.limits.maxDepth || !m_visited.emplace (index, argument).second)
			return;
		const Rule &rule = m_grammar.rules[static_cast<std::size_t> (index)];
		switch (rule.op)
		{
		case Op::SplitFromData:
		{
			const std::string key = rule.blockFromArgument ? argument : rule.block;
			if (const Block *block = m_order.FindBlock (key))
			{
				if (std::any_of (block->members.begin (), block->members.end (),
				                 [&] (const Member &member) { return RetainsMember (rule.members, *block, member); }))
					Walk (rule.childRule, key, depth + 1);
			}
			else if (const BlockGap *gap = m_order.FindGap (key))
				Fail (*gap);
			return;
		}
		case Op::StackZ:
			for (const Child &child : rule.children)
			{
				const bool taken = !child.when || Holds (*child.when);
				if (!m_reason.empty ()) return;
				if (!taken || child.kind == Child::Kind::Mark) continue;
				if (child.kind == Child::Kind::Insert)
				{
					if (child.terminal == Terminal::ProfileShaft) Shaft ();
					continue;
				}
				Walk (child.rule, child.blockFromArgument ? argument : child.block, depth + 1);
			}
			return;
		case Op::Select:
			for (const SelectCase &item : rule.cases)
			{
				const bool taken = !item.when || Holds (*item.when);
				if (!m_reason.empty ()) return;
				if (!taken) continue;
				Walk (item.child.rule, item.child.blockFromArgument ? argument : item.child.block, depth + 1);
				return;
			}
			return;
		case Op::Insert:
			if (rule.terminal == Terminal::ProfileShaft) Shaft ();
			return;
		}
	}

	const Grammar &m_grammar;
	const OrderData &m_order;
	unsigned m_assignment;
	std::string m_reason;
	std::set<std::pair<int, std::string>> m_visited;
};

void ComputeAvailability (Grammar &grammar, const OrdersData &data)
{
	grammar.validatedFor = data.source;
	for (int i = 0; i < kOrderCount; ++i)
	{
		OrderAvailability &availability = grammar.availability[static_cast<std::size_t> (i)];
		availability = {};
		const OrderData *order = data.Find (static_cast<Order> (i));
		if (!order)
			continue;
		availability.present = true;
		availability.inadmissible.resize (kAssignmentCount);
		for (unsigned assignment = 0; assignment < kAssignmentCount; ++assignment)
			availability.inadmissible[assignment] = InadmissibleReason (grammar, grammar.axiom, *order, assignment);
	}
}

json WriteGuard (const Guard &guard)
{
	switch (guard.kind)
	{
	case GuardKind::Parameter: return json {{"param", ParamName (guard.parameter)}};
	case GuardKind::Equal: return json {{"eq", json::array ({ParamName (guard.parameter), guard.value})}};
	case GuardKind::Not: return json {{"not", WriteGuard (guard.children.front ())}};
	case GuardKind::All:
	case GuardKind::Any:
	{
		json children = json::array ();
		for (const Guard &child : guard.children) children.push_back (WriteGuard (child));
		return json {{guard.kind == GuardKind::All ? "all" : "any", std::move (children)}};
	}
	case GuardKind::HasBlock: return json {{"has_block", guard.key}};
	case GuardKind::HasData: return json {{"has_data", guard.key}};
	}
	return json::object ();
}

json WriteChild (const Child &child)
{
	json out;
	if (child.kind == Child::Kind::Symbol)
	{
		out["symbol"] = child.symbol;
		if (!child.block.empty () || child.blockFromArgument)
			out["args"] = {{"block", child.blockFromArgument ? json {{"arg", "block"}} : json (child.block)}};
		if (child.when) out["when"] = WriteGuard (*child.when);
	}
	else if (child.kind == Child::Kind::Mark)
	{
		out["mark"] = AnchorName (child.anchor);
		if (child.when) out["when"] = WriteGuard (*child.when);
	}
	else out["insert"] = TerminalName (child.terminal);
	return out;
}

} // namespace

std::string GrammarDataMarker (OrderSource source)
{
	return std::string ("embedded:") + OrderSourceKey (source) + "_cinq_ordres";
}

bool OrderHasData (const OrderData &order, std::string_view key)
{
	if (key == "volute") return order.volute.has_value ();
	if (key == "flutes") return order.flutes.has_value ();
	if (key == "acanthus") return HasAcanthusData (order);
	return false;
}

bool RetainsMember (MemberFilter filter, const Block &block, const Member &member)
{
	return filter == MemberFilter::All || block.IsOutsideModule (member) == (filter == MemberFilter::OutsideModule);
}

bool OrderAvailability::AnyAdmissible () const
{
	return present && std::any_of (inadmissible.begin (), inadmissible.end (),
	                               [] (const std::string &reason) { return reason.empty (); });
}

bool Grammar::EffectivelyCovers (Order order) const
{
	return std::find (covers.begin (), covers.end (), order) != covers.end () &&
	       availability[static_cast<std::size_t> (order)].AnyAdmissible ();
}

std::string InadmissibleReason (const Grammar &grammar, int startRule, const OrderData &order, unsigned assignment)
{
	return AvailabilityWalk (grammar, order, assignment).Run (startRule);
}

std::optional<Grammar> LoadGrammarFromJson (const std::string &jsonText, const OrdersData &data,
	                                        GothicBuildReport *report)
{
	GothicBuildReport local;
	Reader reader (local);
	Grammar grammar;
	std::string axiom;
	try
	{
		const json document = reader.ParseRejectingDuplicateKeys (jsonText);
		if (!document.is_object ()) Reject (reader, GothicBuildError::JsonType, {}, "document root must be an object");
		const auto schemaField = document.find ("schema");
		const bool v1 = schemaField != document.end () && schemaField->is_string () &&
		                schemaField->get<std::string> () == kGrammarSchemaV1;
		const std::string version = v1 ? kGrammarSchemaV1 : kGrammarSchema;
		if (!v1)
		{
			const json_reader::SchemaRead schema = json_reader::ReadSchema (reader, document, kGrammarSchema);
			if (schema.status == json_reader::SchemaStatus::Absent)
			{
				reader.Require (document, {}, {"schema"});
				throw Stop {};
			}
			if (schema.status != json_reader::SchemaStatus::Expected) throw Stop {};
		}
		reader.acceptsAcanthus = !v1;
		CheckObject (reader, document, {}, {"schema", "name", "units", "data", "parameters", "covers", "axiom", "rules", "close", "limits"},
		             {"name", "units", "data", "parameters", "covers", "axiom", "rules", "close", "limits"});
		grammar.name = ReadString (reader, document, {}, "name");
		if (ReadString (reader, document, {}, "units") != "module-parts")
			Reject (reader, GothicBuildError::JsonValue, "units", version + " only supports module-parts");
		if (v1)
		{
			if (ReadString (reader, document, {}, "data") != kGrammarDataV1)
				Reject (reader, GothicBuildError::JsonValue, "data", std::string ("grammar/v1 only supports ") + kGrammarDataV1);
			grammar.sources = {OrderSource::Vignole};
		}
		else
		{
			const json &sources = document.at ("data");
			if (!sources.is_array ()) Reject (reader, GothicBuildError::JsonType, "data", "expected array");
			if (sources.empty ()) Reject (reader, GothicBuildError::JsonValue, "data", "must list at least one source");
			for (std::size_t i = 0; i < sources.size (); ++i)
			{
				const std::string path = json_reader::Indexed ("data", i);
				const std::string marker = ReadStringValue (reader, sources[i], path);
				std::optional<OrderSource> source;
				for (int s = 0; s < kOrderSourceCount && !source; ++s)
					if (marker == GrammarDataMarker (static_cast<OrderSource> (s))) source = static_cast<OrderSource> (s);
				if (!source) Reject (reader, GothicBuildError::JsonValue, path, "unknown data '" + marker + "'");
				if (std::find (grammar.sources.begin (), grammar.sources.end (), *source) != grammar.sources.end ())
					Reject (reader, GothicBuildError::JsonValue, path, "duplicate data source");
				grammar.sources.push_back (*source);
			}
		}
		if (std::find (grammar.sources.begin (), grammar.sources.end (), data.source) == grammar.sources.end ())
			Reject (reader, GothicBuildError::JsonValue, "data",
			        "the grammar does not declare " + GrammarDataMarker (data.source) + ", the data it is loaded against");
		if (ReadString (reader, document, {}, "parameters") != "classical-column/v1")
			Reject (reader, GothicBuildError::JsonValue, "parameters", version + " only supports classical-column/v1");
		const json &covers = document.at ("covers");
		if (!covers.is_array ()) Reject (reader, GothicBuildError::JsonType, "covers", "expected array");
		if (covers.empty ()) Reject (reader, GothicBuildError::JsonValue, "covers", "must cover at least one order");
		std::set<int> seenOrders;
		for (std::size_t i = 0; i < covers.size (); ++i)
		{
			const std::string path = json_reader::Indexed ("covers", i);
			const std::string name = ReadStringValue (reader, covers[i], path);
			auto found = std::find_if (kOrderNames.begin (), kOrderNames.end (), [&] (const char *s) { return name == s; });
			if (found == kOrderNames.end ()) Reject (reader, GothicBuildError::JsonValue, path, "unknown order '" + name + "'");
			const int index = static_cast<int> (found - kOrderNames.begin ());
			if (!seenOrders.insert (index).second) Reject (reader, GothicBuildError::JsonValue, path, "duplicate covered order");
			grammar.covers.push_back (static_cast<Order> (index));
		}
		axiom = ReadString (reader, document, {}, "axiom");
		const json &rules = document.at ("rules");
		if (!rules.is_array ()) Reject (reader, GothicBuildError::JsonType, "rules", "expected array");
		if (rules.empty ()) Reject (reader, GothicBuildError::JsonValue, "rules", "must not be empty");
		if (rules.size () > kMaxRules)
			Reject (reader, GothicBuildError::JsonValue, "rules", "more than " + std::to_string (kMaxRules) + " rules");
		grammar.rules.reserve (rules.size ());
		for (std::size_t i = 0; i < rules.size (); ++i)
			grammar.rules.push_back (ReadRule (reader, rules[i], json_reader::Indexed ("rules", i)));
		const json &close = document.at ("close");
		if (!close.is_array ()) Reject (reader, GothicBuildError::JsonType, "close", "expected array");
		std::set<std::string> closeIds;
		for (std::size_t i = 0; i < close.size (); ++i)
		{
			const std::string path = json_reader::Indexed ("close", i);
			const json &value = close[i];
			CheckObject (reader, value, path, {"id", "terminal", "when"}, {"id", "terminal"});
			CloseStep step;
			step.id = ReadString (reader, value, path, "id");
			if (!closeIds.insert (step.id).second) Reject (reader, GothicBuildError::JsonValue, path + ".id", "duplicate close id");
			step.terminal = ReadTerminal (reader, ReadString (reader, value, path, "terminal"), path + ".terminal", true);
			if (value.contains ("when")) step.when = ReadGuard (reader, value.at ("when"), path + ".when");
			grammar.close.push_back (std::move (step));
		}
		if (grammar.close.empty () || grammar.close.front ().terminal != Terminal::Lathe ||
		    std::count_if (grammar.close.begin (), grammar.close.end (), [] (const CloseStep &step) {
			    return step.terminal == Terminal::Lathe;
		    }) != 1)
			Reject (reader, GothicBuildError::JsonValue, "close", "lathe must be the first and only lathe close step");
		if (grammar.close.front ().when)
			Reject (reader, GothicBuildError::JsonValue, "close[0].when", "the lathe close step must not be guarded");
		const json &limits = document.at ("limits");
		CheckObject (reader, limits, "limits", {"maxDepth", "maxShapes"}, {"maxDepth", "maxShapes"});
		if (!reader.Integer (limits, "limits", "maxDepth", 1, kMaxDepthLimit, grammar.limits.maxDepth) ||
		    !reader.Integer (limits, "limits", "maxShapes", 1, kMaxShapesLimit, grammar.limits.maxShapes))
			throw Stop {};
		ValidateGrammar (reader, grammar, axiom, data);
		ComputeAvailability (grammar, data);
	}
	catch (const Stop &)
	{
	}
	catch (const json::parse_error &error)
	{
		reader.Error (GothicBuildError::JsonParse, {}, error.what ());
	}
	catch (const json::exception &error)
	{
		reader.Error (GothicBuildError::JsonValue, {}, error.what ());
	}
	if (report) report->Merge (local);
	if (local.HasErrors ()) return std::nullopt;
	return grammar;
}

std::string ExportGrammarJson (const Grammar &grammar)
{
	if (grammar.sources.empty ())
		throw std::invalid_argument ("ExportGrammarJson : " + grammar.name + " : aucune source declaree (data vide)");
	for (std::size_t i = 0; i < grammar.sources.size (); ++i)
		if (std::find (grammar.sources.begin (), grammar.sources.begin () + i, grammar.sources[i]) !=
		    grammar.sources.begin () + i)
			throw std::invalid_argument ("ExportGrammarJson : " + grammar.name + " : source declaree deux fois : " +
			                             OrderSourceKey (grammar.sources[i]));
	json out;
	out["schema"] = kGrammarSchema;
	out["name"] = grammar.name;
	out["units"] = "module-parts";
	out["data"] = json::array ();
	for (OrderSource source : grammar.sources) out["data"].push_back (GrammarDataMarker (source));
	out["parameters"] = "classical-column/v1";
	out["covers"] = json::array ();
	for (Order order : grammar.covers) out["covers"].push_back (OrderKey (order));
	out["axiom"] = grammar.axiom >= 0 && static_cast<std::size_t> (grammar.axiom) < grammar.rules.size ()
	                   ? grammar.rules[static_cast<std::size_t> (grammar.axiom)].lhs : "";
	out["rules"] = json::array ();
	for (const Rule &rule : grammar.rules)
	{
		json item {{"id", rule.id}, {"lhs", rule.lhs}};
		if (rule.op == Op::StackZ)
		{
			item["op"] = "stack_z";
			item["children"] = json::array ();
			for (const Child &child : rule.children) item["children"].push_back (WriteChild (child));
		}
		else if (rule.op == Op::SplitFromData)
		{
			item["op"] = "split_from_data";
			item["block"] = rule.blockFromArgument ? json {{"arg", "block"}} : json (rule.block);
			item["members"] = rule.members == MemberFilter::All ? "all" :
			                   rule.members == MemberFilter::InModule ? "in_module" : "outside_module";
			item["order"] = rule.reverse ? "reverse" : "";
			item["child"] = rule.childSymbol;
		}
		else if (rule.op == Op::Select)
		{
			item["op"] = "select";
			item["cases"] = json::array ();
			for (const SelectCase &choice : rule.cases)
			{
				json child = WriteChild (choice.child);
				if (choice.when) child["when"] = WriteGuard (*choice.when);
				item["cases"].push_back (std::move (child));
			}
		}
		else
		{
			item["op"] = "insert";
			item["terminal"] = TerminalName (rule.terminal);
		}
		out["rules"].push_back (std::move (item));
	}
	out["close"] = json::array ();
	for (const CloseStep &step : grammar.close)
	{
		json item {{"id", step.id}, {"terminal", TerminalName (step.terminal)}};
		if (step.when) item["when"] = WriteGuard (*step.when);
		out["close"].push_back (std::move (item));
	}
	out["limits"] = {{"maxDepth", grammar.limits.maxDepth}, {"maxShapes", grammar.limits.maxShapes}};
	return out.dump (2);
}

namespace
{

Grammar LoadEmbeddedGrammar (OrderSource source)
{
	GothicBuildReport report;
	const std::string text (VignoleColumnGrammarJson ());
	auto loaded = LoadGrammarFromJson (text, ClassicalOrders (source), &report);
	if (!loaded)
	{
		const std::string message = report.entries.empty () ? "embedded grammar was rejected"
		                                                    : report.entries.front ().parameter + " : " + report.entries.front ().message;
		throw std::runtime_error (std::string ("ColumnGrammar (") + OrderSourceKey (source) + "): " + message);
	}
	return std::move (*loaded);
}

} // namespace

const Grammar &ColumnGrammar (OrderSource source)
{
	// Une statique par source : un chargement en echec ne touche pas les autres.
	switch (source)
	{
	case OrderSource::Vignole:
	{
		static const Grammar grammar = LoadEmbeddedGrammar (source);
		return grammar;
	}
	case OrderSource::Vitruve:
	{
		static const Grammar grammar = LoadEmbeddedGrammar (source);
		return grammar;
	}
	case OrderSource::Serlio:
	{
		static const Grammar grammar = LoadEmbeddedGrammar (source);
		return grammar;
	}
	case OrderSource::Palladio:
	{
		static const Grammar grammar = LoadEmbeddedGrammar (source);
		return grammar;
	}
	case OrderSource::Scamozzi:
	{
		static const Grammar grammar = LoadEmbeddedGrammar (source);
		return grammar;
	}
	}
	throw std::invalid_argument ("ColumnGrammar : source hors enumeration");
}

const Grammar &VignoleColumnGrammar ()
{
	return ColumnGrammar (OrderSource::Vignole);
}

} // namespace cgarchi::classical::grammar

