// Bibliotheque de grammaire `colonne`. Contrat : shape_grammar_column.h.

#include <cgarchi/shape_grammar_column.h>

#include <algorithm>
#include <any>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <cgarchi/classical_acanthus.h>
#include <cgarchi/classical_column_detail.h>
#include <cgarchi/classical_orders.h>
#include <cgarchi/classical_profile_detail.h>
#include "mesh.h"

namespace cgarchi::shape_grammar
{

namespace
{

using namespace classical;

// Parametre de grammaire et argument nomme de colonne.acanthe qui portent
// ClassicalColumnSettings::beakOverhang (registre AC-97).
constexpr const char *kBeakOverhangParameter = "debord_becs";
// Parametre de grammaire et argument nomme de colonne.acanthe qui portent
// ClassicalColumnSettings::cornerTendrils (registre AC-110).
constexpr const char *kCornerTendrilsParameter = "vrilles";
// Parametre de grammaire et argument nomme de colonne.acanthe qui portent
// ClassicalColumnSettings::jointHelices (registre AC-111).
constexpr const char *kJointHelicesParameter = "helices_jointives";

// Filtre `filtre` de colonne.bloc : tous les membres du bloc, ceux du module
// (InModule) ou ceux hors module (OutsideModule, Block::IsOutsideModule).
enum class MemberFilter { All, InModule, OutsideModule };

bool RetainsMember (MemberFilter filter, const Block &block, const Member &member)
{
	return filter == MemberFilter::All || block.IsOutsideModule (member) == (filter == MemberFilter::OutsideModule);
}

// ---------------------------------------------------------------------------
// Objets (immuables, partages par shared_ptr)
// ---------------------------------------------------------------------------

struct OrderObject
{
	const OrderData *order = nullptr;   // donnees embarquees (duree du programme) ou du contexte
};

// Reglages communs a tous les profils d'une derivation.
struct StartObject
{
	std::shared_ptr<const OrderObject> order;
	ColumnOptions                      options;
	std::optional<double>              ionicBand;   // IonicBandOf
};

struct ProfileObject
{
	std::shared_ptr<const StartObject> start;
	ColumnProfile                      profile;
	double                             y = 0.0;   // cote courante du ProfileAssembler
};

[[noreturn]] void Refuse (const TerminalCall &call, const std::string &motif)
{
	throw std::invalid_argument (call.terminal + " : " + motif);
}

template <typename T>
std::shared_ptr<const T> ObjectOf (const TerminalCall &call, std::size_t i)
{
	const auto *object = std::any_cast<std::shared_ptr<const T>> (&call.positional.at (i).object);
	if (!object || !*object)
		throw std::logic_error (call.terminal + " : objet de type inattendu");
	return *object;
}

ColumnDerivationContext *ContextOf (const TerminalCall &call)
{
	if (!call.context || !call.context->has_value ())
		return nullptr;
	ColumnDerivationContext *const *context = std::any_cast<ColumnDerivationContext *> (call.context);
	if (!context || !*context)
		throw std::logic_error (call.terminal + " : contexte autre que ColumnDerivationContext *");
	return *context;
}

bool Flag (const TerminalCall &call, const char *key)
{
	const double x = call.named.at (key).values.at (0);
	if (x != 0.0 && x != 1.0)
		Refuse (call, std::string ("'") + key + "' : 0 ou 1 attendu");
	return x == 1.0;
}

int Integer (const TerminalCall &call, const char *key)
{
	const double x = call.named.at (key).values.at (0);
	if (!(x >= std::numeric_limits<int>::min () && x <= std::numeric_limits<int>::max ()))
		Refuse (call, std::string ("'") + key + "' : entier de int attendu");
	return static_cast<int> (x);
}

[[noreturn]] void RefuseGap (const TerminalCall &call, const OrderData &order, const BlockGap &gap)
{
	Refuse (call, SourceOrderLabel (order.source, order.order) + " : configuration indisponible : bloc " + gap.block + " : " +
	                  gap.reason + " (" + gap.path + ")");
}

std::shared_ptr<ProfileObject> Continue (const ProfileObject &from)
{
	auto o = std::make_shared<ProfileObject> ();
	o->start = from.start;
	o->profile = from.profile;
	o->y = from.y;
	return o;
}

void Give (PieceOutput &out, std::shared_ptr<const ProfileObject> o)
{
	out.Anchor ("haut", o->y);
	out.Object (std::move (o));
}

// ---------------------------------------------------------------------------
// Terminaux
// ---------------------------------------------------------------------------

void DoOrder (const TerminalCall &call, PieceOutput &out)
{
	const std::string &sourceKey = call.positional.at (0).string;
	const std::string &orderKey = call.positional.at (1).string;
	const std::optional<OrderSource> source = OrderSourceFromKey (sourceKey);
	if (!source)
		Refuse (call, "auteur \"" + sourceKey + "\" inconnu");
	int index = -1;
	for (int i = 0; i < kOrderCount; ++i)
		if (orderKey == OrderKey (static_cast<Order> (i)))
			index = i;
	if (index < 0)
		Refuse (call, "ordre \"" + orderKey + "\" inconnu");
	const Order order = static_cast<Order> (index);

	auto o = std::make_shared<OrderObject> ();
	if (const ColumnDerivationContext *context = ContextOf (call); context && context->order)
	{
		if (context->order->source != *source || context->order->order != order)
			Refuse (call, "donnees du contexte " + SourceOrderLabel (context->order->source, context->order->order) +
			                  " pour les parametres " + SourceOrderLabel (*source, order));
		o->order = context->order;
	}
	else
	{
		o->order = ClassicalOrders (*source).Find (order);
		if (!o->order)
			Refuse (call, SourceOrderLabel (*source, order) + " : ordre absent de la source");
	}
	const OrderData &d = *o->order;
	out.Anchor ("mutules", d.FindBlock ("corniche_mutules") ? 1.0 : 0.0);
	out.Anchor ("denticules", d.FindBlock ("corniche_denticules") ? 1.0 : 0.0);
	out.Anchor ("volute", d.volute ? 1.0 : 0.0);
	out.Anchor ("acanthe", HasAcanthusData (d) ? 1.0 : 0.0);
	out.Object (std::shared_ptr<const OrderObject> (std::move (o)));
}

void DoStart (const TerminalCall &call, PieceOutput &out)
{
	auto start = std::make_shared<StartObject> ();
	start->order = ObjectOf<OrderObject> (call, 0);
	const OrderData &order = *start->order->order;
	ColumnOptions &o = start->options;
	o.order = order.order;

	const std::string &cornice = call.positional.at (1).string;
	if (cornice == "denticules")
		o.doricCornice = DoricCornice::Dentils;
	else if (cornice == "mutules")
		o.doricCornice = DoricCornice::Mutules;
	else
		Refuse (call, "corniche \"" + cornice + "\" : denticules ou mutules attendu");
	const std::string &flutes = call.positional.at (2).string;
	if (flutes == "segment60")
		o.doricFlutes = FluteSection::Segment60;
	else if (flutes == "demi_cercle")
		o.doricFlutes = FluteSection::Semicircle;
	else
		Refuse (call, "cannelures \"" + flutes + "\" : segment60 ou demi_cercle attendu");

	o.pedestal = Flag (call, "piedestal");
	o.entablature = Flag (call, "entablement");
	o.ornamentEnvelope = Flag (call, "enveloppe");
	o.curveSegments = Integer (call, "segments_courbe");
	o.shaftSegments = Integer (call, "segments_fut");
	o.ionicVolutes = Flag (call, "volutes_ioniques");
	o.shaftFillets = Flag (call, "conges");
	o.shaftHeightFactor = call.named.at ("elancement").values.at (0);
	o.shaftEntasis = Flag (call, "entasis");
	o.flutes = Flag (call, "cannelures");
	o.fluteSamples = Integer (call, "echantillons_cannelure");
	o.fluteHeadRings = Integer (call, "anneaux_tete");
	start->ionicBand = detail::IonicBandOf (order, o);

	auto p = std::make_shared<ProfileObject> ();
	p->start = std::move (start);
	Give (out, std::move (p));
}

void DoBlock (const TerminalCall &call, PieceOutput &out)
{
	const std::shared_ptr<const ProfileObject> from = ObjectOf<ProfileObject> (call, 0);
	const std::string &key = call.positional.at (1).string;
	const std::string &filterWord = call.positional.at (2).string;
	MemberFilter filter = MemberFilter::All;
	if (filterWord == "module")
		filter = MemberFilter::InModule;
	else if (filterWord == "hors_module")
		filter = MemberFilter::OutsideModule;
	else if (filterWord != "tous")
		Refuse (call, "filtre \"" + filterWord + "\" : tous, module ou hors_module attendu");

	const StartObject &start = *from->start;
	const OrderData &order = *start.order->order;
	const Block *found = order.FindBlock (key);
	if (!found)
		if (const BlockGap *gap = order.FindGap (key))
			RefuseGap (call, order, *gap);
	const Block &block = found ? *found : detail::RequireBlock (order, key);
	std::shared_ptr<ProfileObject> to = Continue (*from);
	detail::ProfileAssembler assembler (to->profile, start.options, start.ionicBand);
	assembler.SetY (to->y);
	// Le JSON donne les membres de haut en bas.
	for (auto it = block.members.rbegin (); it != block.members.rend (); ++it)
		if (RetainsMember (filter, block, *it))
			assembler.AppendMember (block, *it);
	to->y = assembler.Y ();
	Give (out, std::move (to));
}

void DoShaft (const TerminalCall &call, PieceOutput &out)
{
	const std::shared_ptr<const ProfileObject> from = ObjectOf<ProfileObject> (call, 0);
	const double foot = call.positional.at (1).number;
	const StartObject &start = *from->start;
	const OrderData &order = *start.order->order;
	// Le fut lit ses donnees generales puis le bloc fut_haut : leurs lacunes,
	// dans cet ordre, avant tout calcul.
	if (const BlockGap *gap = order.FindGap (kShaftGapBlock))
		RefuseGap (call, order, *gap);
	if (!order.FindBlock ("fut_haut"))
		if (const BlockGap *gap = order.FindGap ("fut_haut"))
			RefuseGap (call, order, *gap);
	std::shared_ptr<ProfileObject> to = Continue (*from);
	detail::ProfileAssembler assembler (to->profile, start.options, start.ionicBand);
	assembler.SetY (to->y);
	detail::AppendShaft (assembler, to->profile, order, start.options, foot);
	to->y = assembler.Y ();
	Give (out, std::move (to));
}

void DoPass (const TerminalCall &call, PieceOutput &out)
{
	Give (out, ObjectOf<ProfileObject> (call, 0));
}

void DoMark (const TerminalCall &call, PieceOutput &)
{
	const std::string &name = call.positional.at (0).string;
	std::size_t index = kColumnMarkCount;
	for (std::size_t i = 0; i < kColumnMarkCount; ++i)
		if (name == ColumnMarkName (static_cast<ColumnMark> (i)))
			index = i;
	if (index == kColumnMarkCount)
		Refuse (call, "marque \"" + name + "\" inconnue");
	ColumnDerivationContext *context = ContextOf (call);
	if (!context)
		return;
	if (context->marks[index])
		Refuse (call, "marque \"" + name + "\" donnee deux fois");
	context->marks[index] = call.positional.at (1).number;
}

void DoResult (const TerminalCall &call, PieceOutput &)
{
	const std::shared_ptr<const ProfileObject> from = ObjectOf<ProfileObject> (call, 0);
	ColumnDerivationContext *context = ContextOf (call);
	if (!context)
		return;
	if (context->profile)
		Refuse (call, "profil rendu deux fois");
	context->profile = from->profile;
	context->profile->height = from->y;
}

// Profil que rend colonne.resultat : celui de l'objet, de hauteur `haut`.
ColumnProfile FinalProfile (const ProfileObject &p)
{
	ColumnProfile profile = p.profile;
	profile.height = p.y;
	return profile;
}

// Reglages que lisent LatheColumn, AppendIonicVolutes et
// AppendCorinthianOrnament : module, segments radiaux (si l'appel en donne),
// segments de courbe de `depart`.
ClassicalColumnSettings CloseSettings (const TerminalCall &call, const StartObject &start)
{
	ClassicalColumnSettings s;
	const double module = call.named.at ("module").values.at (0);
	if (!(module >= -FLT_MAX && module <= FLT_MAX))
		Refuse (call, "'module' : valeur finie d'un float attendue");
	s.module = static_cast<float> (module);
	s.curveSegments = start.options.curveSegments;
	if (call.named.count ("segments_radiaux"))
		s.radialSegments = Integer (call, "segments_radiaux");
	return s;
}

void DoLathe (const TerminalCall &call, PieceOutput &out)
{
	const std::shared_ptr<const ProfileObject> from = ObjectOf<ProfileObject> (call, 0);
	const StartObject &start = *from->start;
	const std::unique_ptr<Mesh> mesh =
	    detail::LatheColumn (*start.order->order, CloseSettings (call, start), FinalProfile (*from));
	out.Piece (*mesh, {});
}

void DoVolutes (const TerminalCall &call, PieceOutput &out)
{
	const std::shared_ptr<const ProfileObject> from = ObjectOf<ProfileObject> (call, 0);
	const StartObject &start = *from->start;
	Mesh mesh;
	detail::AppendIonicVolutes (mesh, *start.order->order, CloseSettings (call, start), FinalProfile (*from));
	out.Piece (mesh, {});
}

void DoAcanthus (const TerminalCall &call, PieceOutput &out)
{
	const std::shared_ptr<const ProfileObject> from = ObjectOf<ProfileObject> (call, 0);
	const StartObject &start = *from->start;
	const std::string &word = call.positional.at (1).string;
	OrnamentDetail level = OrnamentDetail::None;
	if (word == "leger")
		level = OrnamentDetail::Light;
	else if (word == "lourd")
		level = OrnamentDetail::Heavy;
	else if (word == "sculpte")
		level = OrnamentDetail::Sculpted;
	else if (word != "aucun")
		Refuse (call, "ornements \"" + word + "\" : aucun, leger, lourd ou sculpte attendu");
	ClassicalColumnSettings s = CloseSettings (call, start);
	s.capitalOrnaments = static_cast<int> (level);
	if (call.named.count (kBeakOverhangParameter))
	{
		const double x = call.named.at (kBeakOverhangParameter).values.at (0);
		if (!(x >= kClassicalBeakOverhangMin && x <= kClassicalBeakOverhangMax))
			Refuse (call, std::string ("'") + kBeakOverhangParameter + "' : reel de [0, 1] attendu");
		s.beakOverhang = static_cast<float> (x);
	}
	if (call.named.count (kCornerTendrilsParameter))
	{
		const double x = call.named.at (kCornerTendrilsParameter).values.at (0);
		if (x != 0.0 && x != 1.0)
			Refuse (call, std::string ("'") + kCornerTendrilsParameter + "' : 0 ou 1 attendu");
		s.cornerTendrils = x == 1.0;
	}
	if (call.named.count (kJointHelicesParameter))
	{
		const double x = call.named.at (kJointHelicesParameter).values.at (0);
		if (x != 0.0 && x != 1.0)
			Refuse (call, std::string ("'") + kJointHelicesParameter + "' : 0 ou 1 attendu");
		s.jointHelices = x == 1.0;
	}
	if (ColumnDerivationContext *context = ContextOf (call); context && level != OrnamentDetail::None)
	{
		context->beakOverhangs.push_back (s.beakOverhang);
		context->cornerTendrils.push_back (s.cornerTendrils);
		context->jointHelices.push_back (s.jointHelices);
	}
	Mesh mesh;
	detail::AppendCorinthianOrnament (mesh, *start.order->order, s, FinalProfile (*from));
	out.Piece (mesh, {});
}

TerminalDeclaration Terminal (const char *name, std::vector<PositionalParameter> positional, PiecesFunction f)
{
	TerminalDeclaration t;
	t.name = name;
	t.positional = std::move (positional);
	t.pieces = std::move (f);
	return t;
}

TerminalDeclaration Constructor (const char *name, const char *object, std::vector<PositionalParameter> positional,
                                 std::vector<std::string> anchors, PiecesFunction f)
{
	TerminalDeclaration t = Terminal (name, std::move (positional), std::move (f));
	t.anchorFields = std::move (anchors);
	t.object = object;
	return t;
}

std::string Real (double x)
{
	char buffer[64];
	std::snprintf (buffer, sizeof buffer, "%.*g", std::numeric_limits<double>::max_digits10, x);
	return buffer;
}

} // namespace

const char *ColumnMarkName (ColumnMark mark)
{
	switch (mark)
	{
	case ColumnMark::PedestalTop: return "pedestalTop";
	case ColumnMark::ShaftFoot: return "shaftFoot";
	case ColumnMark::ShaftTop: return "shaftTop";
	case ColumnMark::CapitalBottom: return "capitalBottom";
	case ColumnMark::CapitalTop: return "capitalTop";
	case ColumnMark::EntablatureFoot: return "entablatureFoot";
	}
	return "";
}

LibraryDeclaration ColumnLibrary ()
{
	LibraryDeclaration l;
	l.name = "colonne";
	const PositionalParameter num (Genre::Num), str (Genre::Str);
	const PositionalParameter profile = ObjectParameter ("profil");

	l.terminals.push_back (Constructor ("ordre", "ordre", {str, str}, {"mutules", "denticules", "volute", "acanthe"}, DoOrder));
	TerminalDeclaration start = Constructor ("depart", "profil", {ObjectParameter ("ordre"), str, str}, {"haut"}, DoStart);
	for (const char *key : {"piedestal", "entablement", "enveloppe", "segments_courbe", "segments_fut", "volutes_ioniques",
	                        "conges", "entasis", "cannelures", "echantillons_cannelure", "anneaux_tete"})
		start.named.push_back ({key, "1", true, {ArgumentForm::Expr}});
	start.named.push_back ({"elancement", "ratio", true, {ArgumentForm::Expr}});
	l.terminals.push_back (std::move (start));
	l.terminals.push_back (Constructor ("bloc", "profil", {profile, str, str}, {"haut"}, DoBlock));
	l.terminals.push_back (Constructor ("fut", "profil", {profile, num}, {"haut"}, DoShaft));
	l.terminals.push_back (Constructor ("passe", "profil", {profile}, {"haut"}, DoPass));
	l.terminals.push_back (Terminal ("marque", {str, num}, DoMark));
	l.terminals.push_back (Terminal ("resultat", {profile}, DoResult));
	const NamedParameter module {"module", "m", true, {ArgumentForm::Expr}};
	const NamedParameter radial {"segments_radiaux", "1", true, {ArgumentForm::Expr}};
	TerminalDeclaration lathe = Terminal ("tour", {profile}, DoLathe);
	lathe.named = {module, radial};
	l.terminals.push_back (std::move (lathe));
	TerminalDeclaration volutes = Terminal ("volutes", {profile}, DoVolutes);
	volutes.named = {module};
	l.terminals.push_back (std::move (volutes));
	TerminalDeclaration acanthus = Terminal ("acanthe", {profile, str}, DoAcanthus);
	acanthus.named = {module, radial, {kBeakOverhangParameter, "ratio", false, {ArgumentForm::Expr}},
	                  {kCornerTendrilsParameter, "1", false, {ArgumentForm::Expr}},
	                  {kJointHelicesParameter, "1", false, {ArgumentForm::Expr}}};
	l.terminals.push_back (std::move (acanthus));
	return l;
}

std::shared_ptr<const GrammarTree> LoadColumnGrammar (std::string_view text, const std::string &source)
{
	auto registry = std::make_shared<LibraryRegistry> ();
	registry->Add (ColumnLibrary ());
	return LoadGrammar (text, source, registry);
}

std::shared_ptr<const GrammarTree> ColumnOrdersGrammar ()
{
	static const std::shared_ptr<const GrammarTree> grammar =
	    LoadColumnGrammar (ColumnOrdersGrammarText (), "embedded:grammar_column_orders.grammar");
	return grammar;
}

GrammarParameters ColumnProfileParameters (const OrderData &order, const ColumnOptions &options)
{
	const auto flag = [] (bool b) { return std::string (b ? "1" : "0"); };
	GrammarParameters p;
	p["auteur"] = OrderSourceKey (order.source);
	p["ordre"] = OrderKey (order.order);
	p["piedestal"] = flag (options.pedestal);
	p["entablement"] = flag (options.entablature);
	p["corniche"] = options.doricCornice == DoricCornice::Mutules ? "mutules" : "denticules";
	p["enveloppe"] = flag (options.ornamentEnvelope);
	p["segments_courbe"] = std::to_string (options.curveSegments);
	p["segments_fut"] = std::to_string (options.shaftSegments);
	p["volutes_ioniques"] = flag (options.ionicVolutes);
	p["conges"] = flag (options.shaftFillets);
	p["elancement"] = Real (options.shaftHeightFactor);
	p["entasis"] = flag (options.shaftEntasis);
	p["cannelures"] = flag (options.flutes);
	p["cannelures_doriques"] = options.doricFlutes == FluteSection::Semicircle ? "demi_cercle" : "segment60";
	p["echantillons_cannelure"] = std::to_string (options.fluteSamples);
	p["anneaux_tete"] = std::to_string (options.fluteHeadRings);
	p["sortie"] = "profil";
	return p;
}

ColumnGrammarProfile DeriveColumnGrammarProfile (const std::shared_ptr<const GrammarTree> &grammar,
                                                 const GrammarParameters &parameters, const OrderData *order)
{
	ColumnDerivationContext context;
	context.order = order;
	std::any any (&context);
	MeshSink sink;
	Derive (Instantiate (grammar, parameters), sink, any);
	if (!context.profile)
		throw std::logic_error ("DeriveColumnGrammarProfile : derivation sans profil (sortie = profil attendue)");
	return {std::move (*context.profile), context.marks};
}

ColumnGrammarProfile DeriveColumnGrammarProfile (const GrammarParameters &parameters, const OrderData *order)
{
	return DeriveColumnGrammarProfile (ColumnOrdersGrammar (), parameters, order);
}

ColumnGrammarProfile DeriveColumnGrammarProfile (const OrderData &order, const ColumnOptions &options)
{
	return DeriveColumnGrammarProfile (ColumnProfileParameters (order, options), &order);
}

GrammarParameters ColumnMeshParameters (const OrderData &order, const ClassicalColumnSettings &settings)
{
	static const char *const kOrnaments[] = {"aucun", "leger", "lourd", "sculpte"};
	static_assert (std::size (kOrnaments) == kCapitalOrnamentsCount, "un mot de la grammaire par choix de capitalOrnaments");
	if (settings.capitalOrnaments < 0 || settings.capitalOrnaments >= kCapitalOrnamentsCount)
		throw std::invalid_argument ("ColumnMeshParameters : capitalOrnaments " + std::to_string (settings.capitalOrnaments) +
		                             " hors de [0, " + std::to_string (kCapitalOrnamentsCount) + ")");
	if (!(settings.beakOverhang >= kClassicalBeakOverhangMin && settings.beakOverhang <= kClassicalBeakOverhangMax))
		throw std::invalid_argument ("ColumnMeshParameters : beakOverhang " + Real (settings.beakOverhang) + " hors de [0, 1]");
	GrammarParameters p = ColumnProfileParameters (order, detail::ColumnOptionsOf (order, settings));
	p["sortie"] = "maillage";
	p["module"] = Real (settings.module);
	p["segments_radiaux"] = std::to_string (settings.radialSegments);
	p["volutes"] = settings.volutes ? "1" : "0";
	p["ornements"] = kOrnaments[settings.capitalOrnaments];
	if (settings.beakOverhang != 0.f)
		p[kBeakOverhangParameter] = Real (settings.beakOverhang);
	if (settings.cornerTendrils)
		p[kCornerTendrilsParameter] = "1";
	if (settings.jointHelices)
		p[kJointHelicesParameter] = "1";
	return p;
}

std::unique_ptr<Mesh> BuildColumnGrammarMesh (const std::shared_ptr<const GrammarTree> &grammar,
                                              const ClassicalColumnSettings &settings, ColumnProfile *profileOut,
                                              std::vector<PlanConflict> *conflictsOut, ColumnMarks *marksOut)
{
	const char *const caller = "BuildClassicalColumnMesh";
	const OrderData &order = detail::CheckedOrder (settings, caller);
	const GrammarParameters parameters = ColumnMeshParameters (order, settings);
	if (grammar && parameters.count (kBeakOverhangParameter))
	{
		const std::vector<ParameterDeclaration> &declared = grammar->parameters;
		if (std::none_of (declared.begin (), declared.end (),
		                  [] (const ParameterDeclaration &p) { return p.domain.name == kBeakOverhangParameter; }))
			throw std::invalid_argument (std::string (caller) + " : " + grammar->source + " : Leaf tip overhang (beakOverhang " +
			                             parameters.at (kBeakOverhangParameter) + ") demande, mais la grammaire ne declare pas le "
			                             "parametre '" + kBeakOverhangParameter + "' : le declarer (param " +
			                             kBeakOverhangParameter + " real 0..1 = 0) et le passer a colonne.acanthe, ou laisser "
			                             "beakOverhang a 0");
	}
	if (grammar && parameters.count (kCornerTendrilsParameter))
	{
		const std::vector<ParameterDeclaration> &declared = grammar->parameters;
		if (std::none_of (declared.begin (), declared.end (),
		                  [] (const ParameterDeclaration &p) { return p.domain.name == kCornerTendrilsParameter; }))
			throw std::invalid_argument (std::string (caller) + " : " + grammar->source + " : Corner tendrils (cornerTendrils) "
			                             "demande, mais la grammaire ne declare pas le parametre '" + kCornerTendrilsParameter +
			                             "' : le declarer (param " + kCornerTendrilsParameter + " int 0..1 = 0) et le passer a "
			                             "colonne.acanthe, ou laisser cornerTendrils a false");
	}
	if (grammar && parameters.count (kJointHelicesParameter))
	{
		const std::vector<ParameterDeclaration> &declared = grammar->parameters;
		if (std::none_of (declared.begin (), declared.end (),
		                  [] (const ParameterDeclaration &p) { return p.domain.name == kJointHelicesParameter; }))
			throw std::invalid_argument (std::string (caller) + " : " + grammar->source + " : Joint helices (jointHelices) "
			                             "demande, mais la grammaire ne declare pas le parametre '" + kJointHelicesParameter +
			                             "' : le declarer (param " + kJointHelicesParameter + " int 0..1 = 0) et le passer a "
			                             "colonne.acanthe, ou laisser jointHelices a false");
	}
	ColumnDerivationContext context;
	context.order = &order;
	std::any any (&context);
	MeshSink sink;
	Derive (Instantiate (grammar, parameters), sink, any);
	detail::CheckSourceOrnaments (order, settings, caller);
	if (!context.profile)
		throw std::logic_error (std::string (caller) + " : derivation sans profil");
	if (grammar && settings.beakOverhang != 0.f)
	{
		const auto other = std::find_if (context.beakOverhangs.begin (), context.beakOverhangs.end (),
		                                 [&] (float x) { return x != settings.beakOverhang; });
		if (other != context.beakOverhangs.end ())
			throw std::invalid_argument (std::string (caller) + " : " + grammar->source + " : Leaf tip overhang (beakOverhang " +
			                             parameters.at (kBeakOverhangParameter) + ") demande, mais colonne.acanthe recoit " +
			                             kBeakOverhangParameter + " " + Real (*other) + " : lui passer " +
			                             kBeakOverhangParameter + " = " + kBeakOverhangParameter +
			                             " ratio, ou laisser beakOverhang a 0");
	}
	if (grammar && settings.cornerTendrils &&
	    std::find (context.cornerTendrils.begin (), context.cornerTendrils.end (), false) != context.cornerTendrils.end ())
		throw std::invalid_argument (std::string (caller) + " : " + grammar->source + " : Corner tendrils (cornerTendrils) "
		                             "demande, mais colonne.acanthe recoit " + kCornerTendrilsParameter + " 0 : lui passer " +
		                             kCornerTendrilsParameter + " = " + kCornerTendrilsParameter +
		                             " 1, ou laisser cornerTendrils a false");
	if (grammar && settings.jointHelices &&
	    std::find (context.jointHelices.begin (), context.jointHelices.end (), false) != context.jointHelices.end ())
		throw std::invalid_argument (std::string (caller) + " : " + grammar->source + " : Joint helices (jointHelices) "
		                             "demande, mais colonne.acanthe recoit " + kJointHelicesParameter + " 0 : lui passer " +
		                             kJointHelicesParameter + " = " + kJointHelicesParameter +
		                             " 1, ou laisser jointHelices a false");
	auto mesh = std::make_unique<Mesh> ();
	sink.MoveInto (*mesh);
	if (conflictsOut)
		*conflictsOut = FindPlanConflicts (*context.profile);
	if (marksOut)
		*marksOut = context.marks;
	if (profileOut)
		*profileOut = std::move (*context.profile);
	return mesh;
}

std::unique_ptr<Mesh> BuildColumnGrammarMesh (const ClassicalColumnSettings &settings, ColumnProfile *profileOut,
                                              std::vector<PlanConflict> *conflictsOut, ColumnMarks *marksOut)
{
	return BuildColumnGrammarMesh (ColumnOrdersGrammar (), settings, profileOut, conflictsOut, marksOut);
}

ClassicalColumnLevels ComputeColumnGrammarLevels (const std::shared_ptr<const GrammarTree> &grammar,
                                                  const ClassicalColumnSettings &settings)
{
	const char *const caller = "ComputeClassicalColumnLevels";
	const OrderData &order = detail::CheckedOrder (settings, caller);
	const ColumnGrammarProfile derived = DeriveColumnGrammarProfile (
	    grammar, ColumnProfileParameters (order, detail::ColumnOptionsOf (order, settings)), &order);
	detail::CheckSourceOrnaments (order, settings, caller);
	const ColumnProfile &profile = derived.profile;
	const double scale = detail::LatheScale (order, settings);
	if (profile.vertices.empty ())
		throw std::runtime_error (std::string (caller) + " : profil sans sommet : " + order.key);
	const auto mark = [&] (ColumnMark name) {
		const std::optional<double> &value = derived.marks[static_cast<std::size_t> (name)];
		if (!value)
			throw std::runtime_error (std::string (caller) + " : marque " + ColumnMarkName (name) + " absente : " +
			                          order.key);
		return *value * scale;
	};
	if (!(profile.shaft.top > profile.shaft.foot))
		throw std::runtime_error (std::string (caller) + " : profil sans fut : " + order.key);

	ClassicalColumnLevels levels;
	levels.foot = profile.vertices.front ().y * scale;
	if (settings.pedestal)
		levels.pedestalTop = mark (ColumnMark::PedestalTop);
	levels.shaftFoot = profile.shaft.foot * scale;
	levels.shaftTop = mark (ColumnMark::ShaftTop);
	levels.capitalBottom = mark (ColumnMark::CapitalBottom);
	levels.capitalTop = mark (ColumnMark::CapitalTop);
	levels.top = profile.height * scale;
	if (settings.entablature)
		levels.entablatureFoot = mark (ColumnMark::EntablatureFoot);
	return levels;
}

} // namespace cgarchi::shape_grammar

namespace cgarchi::classical
{

ColumnProfile BuildColumnProfile (const OrderData &order, const ColumnOptions &options)
{
	return shape_grammar::DeriveColumnGrammarProfile (order, options).profile;
}

} // namespace cgarchi::classical
