#include <cgarchi/classical_grammar_column.h>

#include <cgarchi/classical_profile_detail.h>

#include <algorithm>
#include <functional>
#include <stdexcept>
#include <string>

namespace cgarchi::classical::grammar
{
namespace
{

using Anchors = std::array<std::optional<double>, 6>;

const char *OrnamentLevelName (OrnamentLevel level)
{
	switch (level)
	{
	case OrnamentLevel::None: return "none";
	case OrnamentLevel::Light: return "light";
	case OrnamentLevel::Heavy: return "heavy";
	}
	return "";
}

const CloseParameters &RequireClose (const CloseParameters *close, Param parameter)
{
	if (!close)
		throw std::invalid_argument (std::string ("garde de clôture hors de la phase de clôture : ") +
		                             (parameter == Param::Volutes ? "volutes" : "capitalOrnaments"));
	return *close;
}

// Terminal de profil, appelé par une règle `insert` ou par un enfant `insert` :
// même contrat aux deux places. `profile.shaft` lit l'ancrage shaftFoot ;
// `profile.member` exige le membre courant d'un split_from_data.
void AppendProfileTerminal (Terminal terminal, detail::ProfileAssembler &assembler, ColumnProfile &profile,
	                        const OrderData &order, const ColumnOptions &options, const Anchors &anchors,
	                        const Block *memberBlock, const Member *member)
{
	switch (terminal)
	{
	case Terminal::ProfileShaft:
	{
		const std::optional<double> &foot = anchors[static_cast<std::size_t> (Anchor::ShaftFoot)];
		if (!foot)
			throw std::invalid_argument ("profile.shaft sans ancrage shaftFoot");
		detail::AppendShaft (assembler, profile, order, options, *foot);
		return;
	}
	case Terminal::ProfileMember:
		if (!memberBlock || !member)
			throw std::invalid_argument ("profile.member hors split_from_data");
		assembler.AppendMember (*memberBlock, *member);
		return;
	case Terminal::Lathe:
	case Terminal::IonicVolutes:
	case Terminal::CorinthianOrnament:
		break;
	}
	throw std::invalid_argument ("terminal de clôture dans une règle de profil");
}

} // namespace

unsigned AssignmentOf (const ColumnOptions &options)
{
	unsigned assignment = 0;
	for (std::size_t i = 0; i < kProfileParameters.size (); ++i)
	{
		bool value = false;
		switch (kProfileParameters[i])
		{
		case Param::Pedestal: value = options.pedestal; break;
		case Param::Entablature: value = options.entablature; break;
		case Param::DoricCornice: value = options.doricCornice == DoricCornice::Mutules; break;
		case Param::Envelope: value = options.ornamentEnvelope; break;
		case Param::Flutes: value = options.flutes; break;
		case Param::DoricFlutes: value = options.doricFlutes == FluteSection::Segment60; break;
		default: break;
		}
		if (value)
			assignment |= 1u << i;
	}
	return assignment;
}

bool EvaluateGuard (const Guard &guard, const OrderData &order, const ColumnOptions &options,
	                const CloseParameters *close)
{
	switch (guard.kind)
	{
	case GuardKind::Parameter:
		switch (guard.parameter)
		{
		case Param::Pedestal: return options.pedestal;
		case Param::Entablature: return options.entablature;
		case Param::Envelope: return options.ornamentEnvelope;
		case Param::Flutes: return options.flutes;
		case Param::Volutes: return RequireClose (close, guard.parameter).volutes;
		default: return false;
		}
	case GuardKind::Equal:
		switch (guard.parameter)
		{
		case Param::Order: return guard.value == OrderKey (order.order);
		case Param::DoricCornice: return guard.value == (options.doricCornice == DoricCornice::Mutules ? "mutules" : "dentils");
		case Param::DoricFlutes: return guard.value == (options.doricFlutes == FluteSection::Segment60 ? "segment60" : "semicircle");
		case Param::CapitalOrnaments:
			return guard.value == OrnamentLevelName (RequireClose (close, guard.parameter).capitalOrnaments);
		default: return false;
		}
	case GuardKind::Not: return guard.children.size () == 1 && !EvaluateGuard (guard.children.front (), order, options, close);
	case GuardKind::All:
		return std::all_of (guard.children.begin (), guard.children.end (),
		                    [&] (const Guard &g) { return EvaluateGuard (g, order, options, close); });
	case GuardKind::Any:
		return std::any_of (guard.children.begin (), guard.children.end (),
		                    [&] (const Guard &g) { return EvaluateGuard (g, order, options, close); });
	case GuardKind::HasBlock: return order.FindBlock (guard.key) != nullptr;
	case GuardKind::HasData: return OrderHasData (order, guard.key);
	}
	return false;
}

ColumnProfile DeriveColumnProfile (const Grammar &grammar, const OrderData &order, const ColumnOptions &options,
                                   Derivation *details, std::string_view axiom,
                                   const std::vector<BandOverride> *overrides)
{
	if (std::find (grammar.covers.begin (), grammar.covers.end (), order.order) == grammar.covers.end ())
		throw std::invalid_argument (grammar.name + " : ordre non couvert : " + order.key);
	if (grammar.limits.maxDepth < 1 || grammar.limits.maxDepth > kMaxDepthLimit || grammar.limits.maxShapes < 1 ||
	    grammar.limits.maxShapes > kMaxShapesLimit || grammar.axiom < 0 ||
	    static_cast<std::size_t> (grammar.axiom) >= grammar.rules.size ())
		throw std::invalid_argument (grammar.name + " : grammaire invalide ou limites hors domaine");
	if (details) { details->anchors = {}; details->trace.clear (); }
	ColumnProfile profile;
	detail::ProfileAssembler assembler (profile, options, detail::IonicBandOf (order, options), overrides);
	Anchors anchors {};
	int shapes = 0;
	const int startRule = axiom.empty () ? grammar.axiom : [&] {
		for (std::size_t i = 0; i < grammar.rules.size (); ++i)
			if (grammar.rules[i].lhs == axiom) return static_cast<int> (i);
		return -1;
	} ();
	if (startRule < 0) throw std::invalid_argument (grammar.name + " : axiome inconnu");
	if (order.source != grammar.validatedFor)
		throw std::invalid_argument (grammar.name + " : grammaire validee pour les donnees de " +
		                             OrderSourceKey (grammar.validatedFor) + ", ordre " +
		                             SourceOrderLabel (order.source, order.order));
	{
		// Depuis l'axiome : table du chargement ; depuis un autre axiome, la
		// table ne s'applique pas (elle suit l'axiome) : parcours de l'ordre.
		const OrderAvailability &availability = grammar.availability[static_cast<std::size_t> (order.order)];
		const unsigned assignment = AssignmentOf (options);
		std::string reason;
		if (!axiom.empty ())
			reason = InadmissibleReason (grammar, startRule, order, assignment);
		else if (!availability.present || availability.inadmissible.size () != kAssignmentCount)
			reason = "ordre absent des donnees de validation";
		else
			reason = availability.inadmissible[assignment];
		if (!reason.empty ())
			throw std::invalid_argument (grammar.name + " : " + SourceOrderLabel (order.source, order.order) +
			                             " : configuration indisponible : " + reason);
	}

	// Récursion bornée par limits.maxDepth (au plus kMaxDepthLimit), profondeur comptée selon kAxiomDepth.
	std::function<void (int, const std::string &, const std::string &, int, const Block *, const Member *)> expand;
	expand = [&] (int ruleIndex, const std::string &address, const std::string &blockArg, int depth,
	              const Block *memberBlock, const Member *currentMember) {
		if (ruleIndex < 0 || static_cast<std::size_t> (ruleIndex) >= grammar.rules.size ())
			throw std::invalid_argument ("référence de règle invalide");
		const Rule &rule = grammar.rules[static_cast<std::size_t> (ruleIndex)];
		const std::string loc = grammar.name + "/" + rule.id + " @ " + address + " : ";
		const double ruleY0 = assembler.Y ();
		try
		{
			if (depth > grammar.limits.maxDepth) throw std::invalid_argument ("limite maxDepth atteinte");
			if (++shapes > grammar.limits.maxShapes) throw std::invalid_argument ("limite maxShapes atteinte");
			if (rule.op == Op::StackZ)
			{
				for (std::size_t i = 0; i < rule.children.size (); ++i)
				{
					const Child &child = rule.children[i];
					const std::string childAddress = address + "/" + std::to_string (i);
					if (child.when && !EvaluateGuard (*child.when, order, options)) continue;
					if (child.kind != Child::Kind::Symbol && ++shapes > grammar.limits.maxShapes)
						throw std::invalid_argument ("limite maxShapes atteinte");
					if (child.kind == Child::Kind::Mark)
					{
						anchors[static_cast<std::size_t> (child.anchor)] = assembler.Y ();
						if (details) details->anchors[static_cast<std::size_t> (child.anchor)] = assembler.Y ();
						continue;
					}
					if (child.kind == Child::Kind::Insert)
					{
						AppendProfileTerminal (child.terminal, assembler, profile, order, options, anchors, memberBlock,
						                       currentMember);
						continue;
					}
					if (child.rule < 0) throw std::invalid_argument ("règle enfant non résolue");
					const std::string arg = child.blockFromArgument ? blockArg : child.block;
					expand (child.rule, childAddress, arg, depth + 1, memberBlock, currentMember);
				}
			}
			else if (rule.op == Op::SplitFromData)
			{
				const std::string blockKey = rule.blockFromArgument ? blockArg : rule.block;
				const Block &block = detail::RequireBlock (order, blockKey);
				std::vector<const Member *> members;
				for (const Member &member : block.members)
					if (RetainsMember (rule.members, block, member))
						members.push_back (&member);
				if (rule.reverse) std::reverse (members.begin (), members.end ());
				for (std::size_t i = 0; i < members.size (); ++i)
				{
					const Member &member = *members[i];
					if (rule.childRule < 0) throw std::invalid_argument ("règle membre non résolue");
					expand (rule.childRule, address + "/" + std::to_string (i), block.key, depth + 1, &block, &member);
				}
			}
			else if (rule.op == Op::Select)
			{
				const SelectCase *selected = nullptr;
				for (const SelectCase &choice : rule.cases)
					if (!choice.when || EvaluateGuard (*choice.when, order, options)) { selected = &choice; break; }
				if (!selected) throw std::invalid_argument ("aucun cas select applicable");
				const Child &child = selected->child;
				if (child.rule < 0) throw std::invalid_argument ("règle select non résolue");
				expand (child.rule, address + "/case", child.blockFromArgument ? blockArg : child.block, depth + 1,
				        memberBlock, currentMember);
			}
			else
			{
				AppendProfileTerminal (rule.terminal, assembler, profile, order, options, anchors, memberBlock,
				                       currentMember);
				if (details && rule.terminal == Terminal::ProfileMember)
					details->trace.push_back ({rule.id, address, memberBlock->key, currentMember->name, ruleY0, assembler.Y ()});
			}
			if (details && !(rule.op == Op::Insert && rule.terminal == Terminal::ProfileMember))
				details->trace.push_back ({rule.id, address, blockArg, {}, ruleY0, assembler.Y ()});
		}
		catch (const std::exception &error) { throw std::invalid_argument (loc + error.what ()); }
	};
	const std::string root = std::string (axiom.empty () ? grammar.rules[static_cast<std::size_t> (startRule)].lhs : axiom);
	expand (startRule, root, {}, kAxiomDepth, nullptr, nullptr);
	profile.height = assembler.Y ();
	return profile;
}

} // namespace cgarchi::classical::grammar

namespace cgarchi::classical
{

// Points d'entrée de classical_profile.h dérivés par la grammaire embarquée : ils
// sont définis ici pour que classical_profile.cpp (terminaux) ne dépende pas de
// la grammaire qui les appelle.
ColumnProfile BuildColumnProfile (const OrderData &order, const ColumnOptions &options)
{
	return grammar::DeriveColumnProfile (grammar::ColumnGrammar (order.source), order, options);
}

ColumnProfile BuildEntablatureProfile (const OrderData &order, const ColumnOptions &options,
                                       const std::vector<BandOverride> &overrides)
{
	for (const BandOverride &o : overrides)
	{
		const Block *b = order.FindBlock (o.block);
		if (!b || std::none_of (b->members.begin (), b->members.end (), [&] (const Member &m) { return m.name == o.member; }))
			throw std::invalid_argument ("BuildEntablatureProfile : membre inconnu " + o.block + "/" + o.member);
	}
	return grammar::DeriveColumnProfile (grammar::ColumnGrammar (order.source), order, options, nullptr, "Entablature",
	                                     &overrides);
}

} // namespace cgarchi::classical
