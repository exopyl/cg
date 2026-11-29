#pragma once

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <cgarchi/classical_orders.h>

namespace cgarchi
{
struct GothicBuildReport;
}

namespace cgarchi::classical::grammar
{

// Schema ecrit par ExportGrammarJson ; kGrammarSchemaV1 reste lu
// (LoadGrammarFromJson).
constexpr const char *kGrammarSchema = "grammar/v2";
constexpr const char *kGrammarSchemaV1 = "grammar/v1";

// Marqueur `data` de grammar/v1 : alias de [embedded:vignole_cinq_ordres].
constexpr const char *kGrammarDataV1 = "embedded:cinq_ordres";

// Marqueur `data` de grammar/v2 de la source : « embedded:<cle>_cinq_ordres »
// (OrderSourceKey), nom du fichier de donnees embarque.
std::string GrammarDataMarker (OrderSource source);

// Bornes de `limits` (plan §4.5) et nombre maximal de règles d'une grammaire.
constexpr int kMaxDepthLimit = 64;
constexpr int kMaxShapesLimit = 100000;
constexpr std::size_t kMaxRules = 1024;

enum class Op { StackZ, SplitFromData, Select, Insert };
enum class Terminal { ProfileMember, ProfileShaft, Lathe, IonicVolutes, CorinthianOrnament };
enum class MemberFilter { All, InModule, OutsideModule };
enum class Param { Order, Pedestal, Entablature, DoricCornice, Envelope, Flutes, DoricFlutes, Volutes, CapitalOrnaments };
enum class Anchor { PedestalTop, ShaftFoot, ShaftTop, CapitalBottom, CapitalTop, EntablatureFoot };
enum class GuardKind { Parameter, Equal, Not, All, Any, HasBlock, HasData };

struct Guard
{
	GuardKind kind = GuardKind::Parameter;
	Param parameter = Param::Pedestal;
	std::string value;
	std::string key;
	std::vector<Guard> children;
};

struct Child
{
	enum class Kind { Symbol, Mark, Insert };
	Kind kind = Kind::Symbol;
	std::string symbol;
	int rule = -1;
	std::string block;
	bool blockFromArgument = false;
	std::optional<Guard> when;
	Anchor anchor = Anchor::ShaftFoot;
	Terminal terminal = Terminal::ProfileMember;
};

struct SelectCase
{
	std::optional<Guard> when;
	Child child;
};

struct Rule
{
	std::string id;
	std::string lhs;
	Op op = Op::StackZ;
	std::vector<Child> children;
	std::string block;
	bool blockFromArgument = false;
	MemberFilter members = MemberFilter::All;
	bool reverse = true;
	std::string childSymbol;
	int childRule = -1;
	std::vector<SelectCase> cases;
	Terminal terminal = Terminal::ProfileMember;
};

// Filtre `members` d'un split_from_data : vrai si `member` de `block` est développé.
bool RetainsMember (MemberFilter filter, const Block &block, const Member &member);

struct CloseStep
{
	std::string id;
	Terminal terminal = Terminal::Lathe;
	std::optional<Guard> when;
};

// Profondeur d'une expansion de règle, commune à l'interprète et au chargement :
// kAxiomDepth pour l'axiome, +1 pour chaque règle développée par une autre
// (enfant symbole d'un stack_z, cas retenu d'un select, membre d'un
// split_from_data). Une règle de profondeur supérieure à limits.maxDepth n'est
// pas développée : la dérivation échoue, le chargement refuse si elle est
// atteignable.
constexpr int kAxiomDepth = 1;

struct Limits
{
	int maxDepth = 16;
	int maxShapes = 4096;
};

// Parametres de profil que lisent les gardes des regles de profil. Une
// assignation les fixe tous : le bit i de l'entier porte kProfileParameters[i]
// (doricCornice : vrai = mutules ; doricFlutes : vrai = segment60).
constexpr std::array<Param, 6> kProfileParameters {{Param::Pedestal, Param::Entablature, Param::DoricCornice,
	                                                Param::Envelope, Param::Flutes, Param::DoricFlutes}};
constexpr unsigned kAssignmentCount = 1u << kProfileParameters.size ();

// Disponibilite d'un ordre dans les donnees du chargement (passe de
// disponibilite) : une assignation est inadmissible si sa derivation depuis
// l'axiome atteint un bloc en lacune (OrderData::gaps, fut compris).
struct OrderAvailability
{
	bool present = false;                     // ordre present dans les donnees
	std::vector<std::string> inadmissible;    // kAssignmentCount raisons si present ; vide : admissible

	bool AnyAdmissible () const;
};

struct Grammar
{
	std::string name;
	std::vector<OrderSource> sources;         // `data` declare, dans l'ordre du texte (v1 : Vignole)
	std::vector<Order> covers;                // ordres declares (exportes tels quels)
	int axiom = -1;
	std::vector<Rule> rules;
	std::vector<CloseStep> close;
	Limits limits;

	// Source des donnees contre lesquelles la grammaire a ete chargee, et
	// disponibilite de chaque ordre (indice Order) dans ces donnees.
	OrderSource validatedFor = OrderSource::Vignole;
	std::array<OrderAvailability, kOrderCount> availability;

	// Ordre declare dans covers, present dans les donnees, avec au moins une
	// assignation admissible.
	bool EffectivelyCovers (Order order) const;
};

// Valeur de la garde `has_data` de cle `key` pour `order` : "volute" et
// "flutes", donnees lues (OrderData::volute, OrderData::flutes) ; "acanthus",
// HasAcanthusData (classical_acanthus.h). Faux pour toute autre cle.
bool OrderHasData (const OrderData &order, std::string_view key);

// Raison pour laquelle l'assignation `assignment` est inadmissible pour
// `order` en derivant depuis la regle `startRule` (« bloc <cle> : <raison>
// (<chemin JSON>) »), vide si elle est admissible. Les gardes sont evaluees sous
// l'assignation ; un `has_block` sur un bloc en lacune rend l'assignation
// inadmissible. Chaque (regle, argument) n'est parcouru qu'une fois.
std::string InadmissibleReason (const Grammar &grammar, int startRule, const OrderData &order, unsigned assignment);

// Lit une grammaire `grammar/v2` ou `grammar/v1` depuis son texte. Rend
// std::nullopt et consigne les diagnostics dans `report` (s'il est fourni) au
// premier refus.
//
// `data` : en v2, liste non vide, sans doublon, de marqueurs GrammarDataMarker ;
// en v1, kGrammarDataV1, lu comme [vignole]. Le chargement est refuse si la
// source de `data` (OrdersData::source) n'y figure pas. `has_data` accepte
// "volute" et "flutes" ; v2 y ajoute "acanthus" (HasAcanthusData,
// classical_acanthus.h : capacite calculee sur les donnees chargees, et non
// champ du JSON), refuse en v1 comme cle inconnue.
//
// Le chargement
// refuse, en plus des contrôles de forme, une grammaire dont la dérivation
// depuis son axiome échouerait par construction pour un ordre couvert, pour
// l'une des causes suivantes : `profile.member` hors d'un split_from_data,
// `profile.shaft` sans `mark shaftFoot` non gardé avant lui ou derrière un autre
// `profile.shaft` sans `mark shaftFoot` non gardé entre eux, règle atteignable
// au-delà de limits.maxDepth, bloc absent sur un chemin atteignable, `lathe`
// gardé, `ionic.volutes` atteignable sans données de volute,
// `corinthian.ornament` atteignable hors du corinthien ou avec capitalOrnaments
// none. Les gardes de profil et `volutes` sont supposées vraies et fausses.
// limits.maxShapes et les cotes du fût (hauteur, congés, cannelures) ne sont
// vérifiés qu'à la dérivation. Coût linéaire en taille de grammaire (au plus
// kMaxRules règles), multiplié par le nombre d'ordres couverts et par
// limits.maxDepth pour les chemins.
//
// Données d'une autre source que Vignole : un ordre absent des données est
// ignoré par ces contrôles ; un bloc en lacune (OrderData::gaps) y est réputé
// présent, et un `has_block` sur lui est d'une valeur inconnue. Après ces
// contrôles, la passe de disponibilité remplit Grammar::availability pour
// chaque ordre présent et chacune des kAssignmentCount assignations (coût
// multiplié par kAssignmentCount) ; elle ne refuse rien. Grammar::validatedFor
// reçoit data.source.
std::optional<Grammar> LoadGrammarFromJson (const std::string &jsonText, const OrdersData &data,
	                                        GothicBuildReport *report = nullptr);
// Texte canonique `grammar/v2` de `grammar` : `data` = marqueurs de
// Grammar::sources, dans leur ordre. Une grammaire lue en v1 s'ecrit en v2 avec
// [embedded:vignole_cinq_ordres]. Leve std::invalid_argument si Grammar::sources
// est vide ou contient un doublon : le texte serait refuse au chargement.
std::string ExportGrammarJson (const Grammar &grammar);

// La grammaire embarquée, chargée une fois par source contre
// ClassicalOrders (source). Lève std::runtime_error à chaque appel si le
// chargement échoue, sans effet sur les autres sources. Référence vers une
// statique locale : valide pour la durée du programme.
const Grammar &ColumnGrammar (OrderSource source);

// ColumnGrammar (OrderSource::Vignole).
const Grammar &VignoleColumnGrammar ();

} // namespace cgarchi::classical::grammar
