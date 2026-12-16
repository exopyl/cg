// Bibliothèque `colonne` et grammaire colonne-cinq-ordres/v2
// (src/cgarchi/shape_grammar_column.h) : liaison d'une ancre dans plusieurs
// alternatives, aller-retour des réels en texte, et empreintes figées de la
// dérivation sur tout le domaine discret des données embarquées (profils,
// marques et refus, K-11) et de l'entablement seul sur les cinq sources
// (K-24). Les empreintes figées sont décrites par K-25.
// Registre : src/cgarchi/docs/column_grammar_implementation.md.

#include <gtest/gtest.h>

#include <any>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include <cgarchi/classical_column_detail.h>
#include <cgarchi/classical_entablature.h>
#include <cgarchi/classical_orders.h>
#include <cgarchi/parameterized_classical.h>
#include <cgarchi/shape_grammar_column.h>
#include <cgarchi/shape_grammar_core.h>

using namespace cgarchi::shape_grammar;
namespace cl = cgarchi::classical;

namespace
{

// ---------------------------------------------------------------------------
// Domaine : sources x ordres x assignations, et variantes des réglages continus
// ---------------------------------------------------------------------------

// Bit i de l'assignation : piédestal, entablement, corniche dorique à mutules,
// enveloppe, cannelures, section dorique segment60.
constexpr unsigned kAssignments = 64;

struct Variant
{
	const char *name;
	int         curveSegments, radialSegments;
	float       slenderness;
	bool        entasis, volutes;
	bool        optionsOnly;   // réglages hors de ClassicalColumnSettings
};

const std::vector<Variant> &Variants ()
{
	static const std::vector<Variant> v = {
		{"defaut", 6, 48, 1.f, true, true, false},
		{"grossier", 2, 8, 0.85f, true, true, false},
		{"fin", 32, 256, 1.2f, false, true, false},
		{"elance", 6, 48, 1.1f, true, false, false},
		{"options", 6, 48, 1.f, true, true, true},
	};
	return v;
}

cgarchi::ClassicalColumnSettings SettingsOf (cl::OrderSource source, cl::Order order, unsigned assignment, const Variant &v)
{
	cgarchi::ClassicalColumnSettings s;
	s.source = static_cast<int> (source);
	s.order = static_cast<int> (order);
	s.pedestal = assignment & 1u;
	s.entablature = assignment & 2u;
	s.doricCornice = (assignment & 4u) ? 1 : 0;
	s.envelope = assignment & 8u;
	s.flutes = assignment & 16u;
	s.doricFlutes = (assignment & 32u) ? 0 : 1;
	s.curveSegments = v.curveSegments;
	s.radialSegments = v.radialSegments;
	s.slenderness = v.slenderness;
	s.entasis = v.entasis;
	s.volutes = v.volutes;
	return s;
}

cl::ColumnOptions OptionsOf (const cl::OrderData &order, unsigned assignment, const Variant &v)
{
	cl::ColumnOptions o = cl::detail::ColumnOptionsOf (order, SettingsOf (order.source, order.order, assignment, v));
	if (v.optionsOnly)
	{
		o.shaftFillets = false;
		o.shaftSegments = 7;
		o.fluteSamples = 1;
		o.fluteHeadRings = 3;
	}
	return o;
}

using Marks = std::array<std::optional<double>, kColumnMarkCount>;

// Issue d'un cas : refus et son message, ou profil et marques.
struct Outcome
{
	bool              refused = false;
	std::string       message;
	cl::ColumnProfile profile;
	Marks             marks;
};

// Dérivation d'un cas ; `data` nul : ordre absent de la source.
using Deriver = std::function<Outcome (cl::OrderSource, cl::Order, const cl::OrderData *, const cl::ColumnOptions &)>;

Outcome Capture (const std::function<ColumnGrammarProfile ()> &derive)
{
	Outcome out;
	try
	{
		ColumnGrammarProfile p = derive ();
		out.profile = std::move (p.profile);
		out.marks = p.marks;
	}
	catch (const std::exception &e)
	{
		out.refused = true;
		out.message = e.what ();
	}
	return out;
}

ColumnGrammarProfile DeriveWith (const std::shared_ptr<const GrammarTree> &grammar, const GrammarParameters &p,
                                 const cl::OrderData *order)
{
	ColumnDerivationContext context;
	context.order = order;
	std::any any (&context);
	MeshSink sink;
	Derive (Instantiate (grammar, p), sink, any);
	if (!context.profile)
		throw std::logic_error ("derivation sans profil");
	return {std::move (*context.profile), context.marks};
}

// Dérivation par `grammar` (nulle : grammaire embarquée) ; un ordre absent
// n'a que les paramètres de l'auteur et de l'ordre.
Deriver GrammarDeriver (const std::shared_ptr<const GrammarTree> &grammar)
{
	return [grammar] (cl::OrderSource source, cl::Order order, const cl::OrderData *data, const cl::ColumnOptions &options) {
		GrammarParameters p;
		if (data)
			p = ColumnProfileParameters (*data, options);
		else
		{
			p["auteur"] = cl::OrderSourceKey (source);
			p["ordre"] = cl::OrderKey (order);
		}
		return Capture ([&] { return grammar ? DeriveWith (grammar, p, data) : DeriveColumnGrammarProfile (p, data); });
	};
}

std::string Replace (std::string text, const std::string &from, const std::string &to)
{
	const std::size_t at = text.find (from);
	if (at == std::string::npos)
		throw std::logic_error ("motif absent : " + from);
	return text.replace (at, from.size (), to);
}

// ---------------------------------------------------------------------------
// Empreintes (K-25)
// ---------------------------------------------------------------------------

// FNV-1a 64 bits.
class Fnv
{
public:
	void Bytes (const void *data, std::size_t size)
	{
		const unsigned char *bytes = static_cast<const unsigned char *> (data);
		for (std::size_t i = 0; i < size; ++i)
		{
			hash ^= bytes[i];
			hash *= 1099511628211ull;
		}
	}
	template <class T>
	void Value (T v)
	{
		static_assert (std::is_arithmetic<T>::value, "valeur arithmetique");
		Bytes (&v, sizeof v);
	}
	void Text (const std::string &s)
	{
		Bytes (s.data (), s.size ());
		Value<std::uint8_t> (0);
	}

	std::uint64_t hash = 14695981039346656037ull;
};

void AddRing (Fnv &f, const cl::Ring &r)
{
	f.Value (static_cast<std::int32_t> (r.shape));
	f.Value (r.radius);
	f.Value (r.face);
	f.Value (static_cast<std::int32_t> (r.flutes));
	f.Value (r.halfAngle);
	f.Value (static_cast<std::int32_t> (r.section));
	f.Value (r.depthRatio);
	f.Value (r.centralRadiusRatio);
	f.Value (r.cap);
}

// Octets de chaque champ du profil, dans l'ordre de la structure.
void AddProfile (Fnv &f, const cl::ColumnProfile &p)
{
	f.Value (static_cast<std::uint32_t> (p.vertices.size ()));
	for (const cl::ProfileVertex &v : p.vertices)
	{
		f.Value (v.y);
		AddRing (f, v.ring);
		f.Value (static_cast<std::int32_t> (v.member));
	}
	f.Value (static_cast<std::uint32_t> (p.members.size ()));
	for (const cl::ProfileMember &m : p.members)
	{
		f.Text (m.block);
		f.Text (m.name);
		f.Value (m.y0);
		f.Value (m.y1);
		f.Value (static_cast<std::int32_t> (m.plan));
	}
	f.Value (p.height);
	for (const double x : {p.shaft.foot, p.shaft.vifBottom, p.shaft.vifTop, p.shaft.top, p.shaft.footFillet, p.shaft.topFillet})
		f.Value (x);
	f.Value (static_cast<std::uint8_t> (p.flutes.has_value ()));
	if (p.flutes)
	{
		const cl::FluteGrid &g = *p.flutes;
		f.Value (static_cast<std::int32_t> (g.count));
		f.Value (g.halfAngle);
		f.Value (static_cast<std::int32_t> (g.samples));
		f.Value (static_cast<std::int32_t> (g.section));
		f.Value (g.headBottom);
		f.Value (static_cast<std::uint32_t> (g.offsets.size ()));
		for (const double x : g.offsets)
			f.Value (x);
		f.Value (static_cast<std::uint32_t> (g.headHalfAngles.size ()));
		for (const double x : g.headHalfAngles)
			f.Value (x);
	}
}

const std::string kUnavailable = "configuration indisponible : ";

// Empreinte d'un ensemble de cas. `refusals` (portable) : indice, drapeau de
// refus et, pour un refus, texte « <source> <ordre> : configuration
// indisponible : … » jusqu'à la fin du message, ou « ordre absent », ou le
// message entier. `values` (octets des double, jugée sous MSVC seulement) :
// indice, profil et marques de chaque cas admis. `perCase` : empreinte de
// chaque cas, refus ou valeurs.
struct Print
{
	std::size_t cases = 0, admitted = 0, unavailable = 0, absent = 0, other = 0;
	Fnv refusals, values;
	std::vector<std::uint64_t> perCase;
};

void AddCase (Print &print, cl::OrderSource source, cl::Order order, bool orderAbsent, const Outcome &o)
{
	const std::uint32_t index = static_cast<std::uint32_t> (print.cases++);
	Fnv one;
	print.refusals.Value (index);
	print.refusals.Value (static_cast<std::uint8_t> (o.refused));
	if (o.refused)
	{
		const std::size_t at = o.message.find (cl::SourceOrderLabel (source, order) + " : " + kUnavailable);
		std::string text;
		if (orderAbsent && o.message.find ("ordre absent de la source") != std::string::npos)
		{
			text = "ordre absent";
			++print.absent;
		}
		else if (at != std::string::npos)
		{
			text = o.message.substr (at);
			++print.unavailable;
		}
		else
		{
			text = o.message;
			++print.other;
		}
		print.refusals.Text (text);
		one.Text (text);
	}
	else
	{
		++print.admitted;
		print.values.Value (index);
		for (Fnv *f : {&print.values, &one})
		{
			AddProfile (*f, o.profile);
			for (const std::optional<double> &m : o.marks)
			{
				f->Value (static_cast<std::uint8_t> (m.has_value ()));
				if (m)
					f->Value (*m);
			}
		}
	}
	print.perCase.push_back (one.hash);
}

// Domaine : sources x ordres x 64 assignations pour chaque variante de
// `variants` (indices dans Variants ()).
Print DomainPrint (const Deriver &derive, const std::vector<std::size_t> &variants)
{
	Print print;
	for (int s = 0; s < cl::kOrderSourceCount; ++s)
		for (int i = 0; i < cl::kOrderCount; ++i)
		{
			const cl::OrderSource source = static_cast<cl::OrderSource> (s);
			const cl::Order order = static_cast<cl::Order> (i);
			const cl::OrderData *data = cl::ClassicalOrders (source).Find (order);
			for (const std::size_t k : variants)
				for (unsigned a = 0; a < kAssignments; ++a)
				{
					const cl::ColumnOptions options = data ? OptionsOf (*data, a, Variants ()[k]) : cl::ColumnOptions {};
					AddCase (print, source, order, data == nullptr, derive (source, order, data, options));
				}
		}
	return print;
}

// Entablement seul : ordres présents des cinq sources × corniche dorique ×
// enveloppe × volutes ioniques × segments de courbe (2, 6) × surcharges de
// saillie (aucune, OrnamentBackOverrides), domaine de K-24.
using EntablatureBuilder =
    std::function<cl::ColumnProfile (const cl::OrderData &, const cl::ColumnOptions &, const std::vector<cl::BandOverride> &)>;

Print EntablaturePrint (const EntablatureBuilder &build)
{
	Print print;
	for (int si = 0; si < cl::kOrderSourceCount; ++si)
		for (int oi = 0; oi < cl::kOrderCount; ++oi)
		{
			const cl::OrderSource source = static_cast<cl::OrderSource> (si);
			const cl::Order order = static_cast<cl::Order> (oi);
			const cl::OrderData *data = cl::ClassicalOrders (source).Find (order);
			if (!data)
				continue;
			const std::vector<cl::BandOverride> back = cl::OrnamentBackOverrides (*data);
			for (unsigned bits = 0; bits < 32; ++bits)
			{
				cl::ColumnOptions options;
				options.order = order;
				options.entablature = true;
				options.doricCornice = (bits & 1u) ? cl::DoricCornice::Mutules : cl::DoricCornice::Dentils;
				options.ornamentEnvelope = (bits & 2u) != 0;
				options.ionicVolutes = (bits & 4u) != 0;
				options.curveSegments = (bits & 8u) ? 2 : 6;
				const std::vector<cl::BandOverride> &overrides = (bits & 16u) ? back : std::vector<cl::BandOverride> {};
				Outcome o;
				try
				{
					o.profile = build (*data, options, overrides);
				}
				catch (const std::exception &e)
				{
					o.refused = true;
					o.message = e.what ();
				}
				AddCase (print, source, order, false, o);
			}
		}
	return print;
}

void PrintCounts (const char *name, const Print &p)
{
	std::printf ("%s : %zu cas, %zu admis, %zu indisponibles, %zu ordres absents, %zu autres refus, refus 0x%016llx, "
	             "valeurs 0x%016llx\n",
	             name, p.cases, p.admitted, p.unavailable, p.absent, p.other, static_cast<unsigned long long> (p.refusals.hash),
	             static_cast<unsigned long long> (p.values.hash));
}

// Valeurs figées d'une empreinte ; `values` sous MSVC seulement (FMA).
struct FrozenPrint
{
	std::size_t   cases, admitted, unavailable, absent;
	std::uint64_t refusals, values;
};

void ExpectFrozen (const Print &p, const FrozenPrint &frozen)
{
	EXPECT_EQ (p.cases, frozen.cases);
	EXPECT_EQ (p.admitted, frozen.admitted);
	EXPECT_EQ (p.unavailable, frozen.unavailable);
	EXPECT_EQ (p.absent, frozen.absent);
	EXPECT_EQ (p.other, 0u);
	EXPECT_EQ (p.refusals.hash, frozen.refusals);
#if defined (_MSC_VER)
	EXPECT_EQ (p.values.hash, frozen.values);
#endif
}

} // namespace

// R-K2 : la même ancre p9 est liée dans les trois alternatives de Corniche et
// dans la seconde d'Entablement ; la grammaire se charge, et chaque site se
// dérive avec la corniche attendue.
TEST (TEST_cgarchi_shape_grammar_column, one_anchor_bound_in_several_alternatives_loads_and_derives)
{
	ASSERT_NE (ColumnOrdersGrammar (), nullptr);
	EXPECT_EQ (ColumnOrdersGrammar ()->id, "colonne-cinq-ordres/v2");
	const auto topBlock = [] (cl::OrderSource source, cl::Order order, bool entablature, cl::DoricCornice cornice) {
		const cl::OrderData &data = cl::ClassicalOrders (source).Get (order);
		cl::ColumnOptions options;
		options.entablature = entablature;
		options.doricCornice = cornice;
		return DeriveColumnGrammarProfile (data, options).profile.members.back ().block;
	};
	EXPECT_EQ (topBlock (cl::OrderSource::Vignole, cl::Order::Doric, true, cl::DoricCornice::Mutules), "corniche_mutules");
	EXPECT_EQ (topBlock (cl::OrderSource::Vignole, cl::Order::Doric, true, cl::DoricCornice::Dentils), "corniche_denticules");
	EXPECT_EQ (topBlock (cl::OrderSource::Vignole, cl::Order::Tuscan, true, cl::DoricCornice::Mutules), "corniche");
	EXPECT_EQ (topBlock (cl::OrderSource::Vignole, cl::Order::Doric, false, cl::DoricCornice::Mutules), "chapiteau");
}

// K-4 : les réels des paramètres reviennent au même double après l'écriture en
// texte (strtod). Instrument vu sensible : une écriture en %g perd des bits
// sur les élancements float de la grille.
TEST (TEST_cgarchi_shape_grammar_column, the_real_parameters_survive_the_text_round_trip)
{
	const cl::OrderData &data = cl::ClassicalOrders ().Get (cl::Order::Tuscan);
	std::size_t lossyUnderG = 0;
	for (const Variant &v : Variants ())
	{
		cl::ColumnOptions options;
		options.shaftHeightFactor = v.slenderness;
		const std::string text = ColumnProfileParameters (data, options).at ("elancement");
		EXPECT_EQ (std::strtod (text.c_str (), nullptr), options.shaftHeightFactor) << v.name << " : " << text;
		char g[40];
		std::snprintf (g, sizeof g, "%g", options.shaftHeightFactor);
		if (std::strtod (g, nullptr) != options.shaftHeightFactor)
			++lossyUnderG;
	}
	EXPECT_EQ (lossyUnderG, 3u) << "0.85f, 1.2f et 1.1f ne survivent pas a %g";
}

// Empreintes figées de la dérivation (QC-6, K-11, K-25) sur le domaine
// principal (5 sources × 5 ordres × 64 assignations, réglages par défaut) et
// sur les quatre variantes : comptes, ensemble des refus et texte « <source>
// <ordre> : configuration indisponible : bloc <clé> : <raison> (<pointeur>) »
// de chacun (QC-5), octets des profils et des marques des cas admis (MSVC).
TEST (TEST_cgarchi_shape_grammar_column, the_derivation_over_the_whole_domain_matches_its_frozen_prints)
{
	const Print main = DomainPrint (GrammarDeriver (nullptr), {0});
	PrintCounts ("domaine principal", main);
	ExpectFrozen (main, {1600, 736, 800, 64, 0xd7eb856def2dfbe5ull, 0x0e2ab66df6ea09a9ull});

	const Print grid = DomainPrint (GrammarDeriver (nullptr), {1, 2, 3, 4});
	PrintCounts ("variantes", grid);
	ExpectFrozen (grid, {6400, 2944, 3200, 256, 0x2318db4333a46e25ull, 0xaf6e3156f0319959ull});
}

// Cas négatif de l'empreinte du domaine : la grammaire embarquée, fut_haut et
// chapiteau permutés, change l'empreinte de chaque cas admis.
TEST (TEST_cgarchi_shape_grammar_column, the_domain_print_sees_two_permuted_blocks)
{
	std::string text (ColumnOrdersGrammarText ());
	text = Replace (text, "colonne.bloc(p4, \"fut_haut\", \"tous\")", "colonne.bloc(p4, \"@@\", \"tous\")");
	text = Replace (text, "colonne.bloc(p5, \"chapiteau\", \"tous\")", "colonne.bloc(p5, \"fut_haut\", \"tous\")");
	text = Replace (text, "colonne.bloc(p4, \"@@\", \"tous\")", "colonne.bloc(p4, \"chapiteau\", \"tous\")");
	auto registry = std::make_shared<LibraryRegistry> ();
	registry->Add (ColumnLibrary ());
	const std::shared_ptr<const GrammarTree> permuted = LoadGrammar (text, "permutee.grammar", registry);

	const Print embedded = DomainPrint (GrammarDeriver (nullptr), {0});
	const Print mutated = DomainPrint (GrammarDeriver (permuted), {0});
	ASSERT_EQ (embedded.perCase.size (), mutated.perCase.size ());
	std::size_t differences = 0;
	for (std::size_t i = 0; i < embedded.perCase.size (); ++i)
		differences += embedded.perCase[i] != mutated.perCase[i] ? 1 : 0;
	EXPECT_GT (embedded.admitted, 0u);
	EXPECT_GE (differences, embedded.admitted);
	EXPECT_NE (embedded.values.hash, mutated.values.hash);
}

// Empreinte figée de l'entablement seul (QC-7, K-20, K-24, K-25) :
// BuildEntablatureProfile sur les cinq sources, 768 cas ; comptes, refus et
// leur texte « <source> <ordre> : configuration indisponible : … », octets des
// profils admis (MSVC).
TEST (TEST_cgarchi_shape_grammar_column, the_entablature_sequence_matches_its_frozen_print_for_the_five_sources)
{
	const Print print = EntablaturePrint (
	    [] (const cl::OrderData &data, const cl::ColumnOptions &options, const std::vector<cl::BandOverride> &overrides) {
		    return cl::BuildEntablatureProfile (data, options, overrides);
	    });
	PrintCounts ("entablement seul", print);
	ExpectFrozen (print, {768, 512, 256, 0, 0xe684f53074cc6f65ull, 0x335c0642a0e1b13dull});
}
