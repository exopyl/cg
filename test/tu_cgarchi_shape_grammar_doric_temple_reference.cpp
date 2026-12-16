// Reference de la voie .grammar du temple dorique (data/grammar_doric_temple.grammar,
// doric-temple/v2) : table figee des 50 cas de M et des 20 cas des bornes du
// module (C-115, C-116, C-122 a C-124) et proprietes de la grammaire a tolerance
// (C-119, C-125).
//
// Deux suites (C-117) : TEST_cgarchi_shape_grammar_doric_temple_frozen, la table
// et sa sensibilite ; TEST_cgarchi_shape_grammar_doric_temple_properties, les
// proprietes. Registre : src/cgarchi/docs/temple_grammar_implementation.md,
// C-115 a C-125.

#include <gtest/gtest.h>

#include <algorithm>
#include <any>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include <cgarchi/classical_monument.h>
#include <cgarchi/classical_temple.h>
#include <cgarchi/shape_grammar_core.h>
#include <cgarchi/shape_grammar_temple.h>

#include "sha256_test_support.h"
#include "tu_cgarchi_frozen_platform.h"
#include "tu_cgarchi_shape_grammar_doric_temple_frozen_table.h"

using namespace cgarchi::classical;
using namespace cgarchi::shape_grammar;
using doric_temple_frozen::FrozenRow;
using doric_temple_frozen::FrozenRows;
using doric_temple_frozen::kFrozenPlatform;
using doric_temple_frozen::kFrozenSkip;

namespace
{

// ---------------------------------------------------------------------------
// Cas de la table : M, puis les bornes du module
// ---------------------------------------------------------------------------

struct Case
{
	int         columns = 6;
	std::string module = "0.5";
	std::string cella = "in_antis";
};

std::string Text17 (double x)
{
	char buffer[40];
	std::snprintf (buffer, sizeof buffer, "%.17g", x);
	return buffer;
}

std::vector<Case> Cross (const std::vector<std::string> &modules)
{
	std::vector<Case> out;
	for (int c : {4, 6, 8, 10, 12})
		for (const std::string &module : modules)
			for (const char *cella : {"in_antis", "aucune"})
				out.push_back ({c, module, cella});
	return out;
}

// M (50 cas), puis les voisins interieurs des bornes du module (20 cas), au
// texte de la parite ; chacun dans l'ordre colonnes, module, cella (C-124).
std::vector<Case> FrozenCases ()
{
	std::vector<Case> out = Cross ({"0.1", "0.37", "0.5", "1", "3"});
	const std::vector<Case> bounds = Cross ({Text17 (std::nextafter (0.1, 1.0)), Text17 (std::nextafter (3.0, 0.0))});
	out.insert (out.end (), bounds.begin (), bounds.end ());
	return out;
}

std::string NameOf (const Case &c) { return std::to_string (c.columns) + " / " + c.module + " / " + c.cella; }

GrammarParameters ParametersOf (const Case &c)
{
	return {{"ordre", "dorique"}, {"colonnes", std::to_string (c.columns)}, {"module", c.module},
	        {"entrecolonnement", "monotriglyphe"}, {"cella", c.cella}};
}

// ---------------------------------------------------------------------------
// Grammaire chargee, appels des constructeurs releves
// ---------------------------------------------------------------------------

const std::set<std::string> &ConstructorNames ()
{
	static const std::set<std::string> names = {"krepis", "peristyle", "columns", "entablature", "pediment", "cella"};
	return names;
}

struct Grammar
{
	std::shared_ptr<const GrammarTree>         tree;
	std::shared_ptr<std::vector<TerminalCall>> calls;    // appels des constructeurs de la derniere derivation
	std::shared_ptr<std::vector<TerminalCall>> pieces;   // appels de tous les terminaux de pieces, constructeurs compris
};

// Bibliotheque `temple` dont les terminaux de pieces relevent leurs appels dans
// `pieces`, et les constructeurs aussi dans `calls` ; les pieces sont emises
// telles quelles.
Grammar LoadRecording (std::string_view text)
{
	Grammar g;
	g.calls = std::make_shared<std::vector<TerminalCall>> ();
	g.pieces = std::make_shared<std::vector<TerminalCall>> ();
	LibraryDeclaration l = TempleLibrary ();
	for (TerminalDeclaration &t : l.terminals)
		if (t.kind == TerminalDeclaration::Kind::Pieces && t.pieces)
		{
			PiecesFunction f = t.pieces;
			const bool constructor = ConstructorNames ().count (t.name) != 0;
			t.pieces = [f, constructor, calls = g.calls, pieces = g.pieces] (const TerminalCall &call, PieceOutput &out) {
				pieces->push_back (call);
				if (constructor)
					calls->push_back (call);
				f (call, out);
			};
		}
	auto registry = std::make_shared<LibraryRegistry> ();
	registry->Add (std::move (l));
	g.tree = LoadGrammar (text, "embedded:grammar_doric_temple.grammar", registry);
	return g;
}

const std::string &V2Text ()
{
	static const std::string text (DoricTempleGrammarV2Text ());
	return text;
}

const Grammar &V2 ()
{
	static const Grammar g = LoadRecording (V2Text ());
	return g;
}

// Texte de la grammaire embarquee en fins de ligne LF.
std::string LfText ()
{
	std::string text;
	for (std::size_t i = 0; i < V2Text ().size (); ++i)
		if (!(V2Text ()[i] == '\r' && i + 1 < V2Text ().size () && V2Text ()[i + 1] == '\n'))
			text += V2Text ()[i];
	return text;
}

// Texte en fins de ligne LF, dont `from`, present exactement une fois, est
// remplace par `to`.
std::string MutatedOnce (const std::string &from, const std::string &to)
{
	std::string text = LfText ();
	const std::size_t at = text.find (from);
	EXPECT_NE(at, std::string::npos) << "motif de mutation : " << from;
	EXPECT_EQ(text.find (from, at + 1), std::string::npos) << "motif de mutation : " << from;
	if (at != std::string::npos)
		text.replace (at, from.size (), to);
	return text;
}

void DeriveInto (const Grammar &g, const GrammarParameters &p, MeshSink &sink)
{
	g.calls->clear ();
	g.pieces->clear ();
	Derive (Instantiate (g.tree, p), sink);
}

// ---------------------------------------------------------------------------
// Empreintes (C-115)
// ---------------------------------------------------------------------------

class Digest
{
public:
	void U32 (std::uint32_t v)
	{
		unsigned char b[4];
		for (int k = 0; k < 4; ++k)
			b[k] = static_cast<unsigned char> (v >> (8 * k));
		m_h.Update (b, 4);
	}

	void I32 (std::int32_t v) { U32 (static_cast<std::uint32_t> (v)); }

	void U8 (bool v)
	{
		const unsigned char b = v ? 1 : 0;
		m_h.Update (&b, 1);
	}

	void F64 (double v)
	{
		std::uint64_t bits = 0;
		std::memcpy (&bits, &v, sizeof bits);
		unsigned char b[8];
		for (int k = 0; k < 8; ++k)
			b[k] = static_cast<unsigned char> (bits >> (8 * k));
		m_h.Update (b, 8);
	}

	void F32s (const std::vector<float> &values)
	{
		std::vector<unsigned char> b (4 * values.size ());
		for (std::size_t i = 0; i < values.size (); ++i)
		{
			std::uint32_t bits = 0;
			std::memcpy (&bits, &values[i], sizeof bits);
			for (int k = 0; k < 4; ++k)
				b[4 * i + k] = static_cast<unsigned char> (bits >> (8 * k));
		}
		m_h.Update (b.data (), b.size ());
	}

	void U32s (const std::vector<unsigned> &values)
	{
		std::vector<unsigned char> b (4 * values.size ());
		for (std::size_t i = 0; i < values.size (); ++i)
			for (int k = 0; k < 4; ++k)
				b[4 * i + k] = static_cast<unsigned char> (static_cast<std::uint32_t> (values[i]) >> (8 * k));
		m_h.Update (b.data (), b.size ());
	}

	void Str (const std::string &s)
	{
		m_h.Update (s);
		m_h.Update ("\0", 1);
	}

	std::string Hex () { return m_h.Hex (); }

private:
	test_sha256::Sha256 m_h;
};

struct Fingerprint
{
	unsigned    vertices = 0, faces = 0, parts = 0;
	std::string structure, faceDigest, vertexDigest, valueDigest;
};

std::string StructureDigest (const MeshSink &sink)
{
	Digest d;
	for (const MeshPart &p : sink.Parts ())
	{
		const TempleAddress *a = std::any_cast<TempleAddress> (&p.tag);
		EXPECT_NE(a, nullptr) << "partie sans TempleAddress : " << p.terminal;
		d.Str (p.terminal);
		d.I32 (a ? static_cast<std::int32_t> (a->element) : -1);
		d.I32 (a ? static_cast<std::int32_t> (a->side) : -1);
		d.I32 (a ? static_cast<std::int32_t> (a->index) : -1);
		d.U32 (p.firstVertex);
		d.U32 (p.vertexCount);
		d.U32 (p.firstFace);
		d.U32 (p.faceCount);
	}
	return d.Hex ();
}

// Appels des terminaux de pieces, dans l'ordre d'emission ; lignes et colonnes
// exclues (C-123).
std::string ValueDigest (const std::vector<TerminalCall> &pieces)
{
	Digest d;
	for (const TerminalCall &call : pieces)
	{
		d.Str (call.terminal);
		const Translation t = std::get<Volume> (call.shape).frame.t;
		d.F64 (t.x);
		d.F64 (t.y);
		d.F64 (t.z);
		std::vector<double> numbers;
		for (const PositionalValue &p : call.positional)
			if (p.genre == Genre::Num)
				numbers.push_back (p.number);
		d.U32 (static_cast<std::uint32_t> (numbers.size ()));
		for (double x : numbers)
			d.F64 (x);
		for (const auto &[key, v] : call.named)
		{
			d.Str (key);
			d.I32 (static_cast<std::int32_t> (v.form));
			d.Str (v.unit);
			d.U32 (static_cast<std::uint32_t> (v.values.size ()));
			for (double x : v.values)
				d.F64 (x);
			d.U32 (static_cast<std::uint32_t> (v.h.size ()));
			for (double x : v.h)
				d.F64 (x);
			d.U32 (static_cast<std::uint32_t> (v.kinds.size ()));
			for (const std::string &k : v.kinds)
				d.Str (k);
			d.U8 (v.convention);
			d.U32 (static_cast<std::uint32_t> (v.sources.size ()));
			for (const std::string &s : v.sources)
				d.Str (s);
		}
	}
	return d.Hex ();
}

// Faces et sommets ne sont haches que si `bits` : ils ne sont compares que sur
// la plateforme de la table (C-122, C-124).
Fingerprint FingerprintOf (const MeshSink &sink, const std::vector<TerminalCall> &pieces, bool bits)
{
	Fingerprint f;
	f.vertices = static_cast<unsigned> (sink.VertexCount ());
	f.faces = static_cast<unsigned> (sink.FaceCount ());
	f.parts = static_cast<unsigned> (sink.Parts ().size ());
	f.structure = StructureDigest (sink);
	if (bits)
	{
		Digest faces, vertices;
		faces.U32s (sink.Faces ());
		vertices.F32s (sink.Vertices ());
		f.faceDigest = faces.Hex ();
		f.vertexDigest = vertices.Hex ();
	}
	f.valueDigest = ValueDigest (pieces);
	return f;
}

Fingerprint Fingerprinted (const Grammar &g, const Case &c, bool bits = kFrozenPlatform)
{
	MeshSink sink;
	DeriveInto (g, ParametersOf (c), sink);
	return FingerprintOf (sink, *g.pieces, bits);
}

// Empreintes des cas de la table par la grammaire embarquee, calculees une fois
// par processus.
const std::vector<Fingerprint> &FrozenCaseFingerprints ()
{
	static const std::vector<Fingerprint> all = [] {
		std::vector<Fingerprint> out;
		for (const Case &c : FrozenCases ())
			out.push_back (Fingerprinted (V2 (), c));
		return out;
	}();
	return all;
}

bool SameCase (const FrozenRow &row, const Case &c)
{
	return row.columns == c.columns && row.module == c.module && row.cella == c.cella;
}

const FrozenRow *RowOf (const Case &c)
{
	for (const FrozenRow &row : FrozenRows ())
		if (SameCase (row, c))
			return &row;
	return nullptr;
}

// Premiere difference entre une ligne et des empreintes, "" si egales ; `bits`
// compare aussi faces, sommets et valeurs.
std::string RowDifference (const FrozenRow &row, const Fingerprint &f, bool bits)
{
	std::ostringstream out;
	if (row.vertices != f.vertices || row.faces != f.faces || row.parts != f.parts)
		out << "comptes " << f.vertices << " / " << f.faces << " / " << f.parts << " au lieu de " << row.vertices << " / " << row.faces
		    << " / " << row.parts;
	else if (f.structure != row.structure)
		out << "structure " << f.structure;
	else if (bits && f.faceDigest != row.faceDigest)
		out << "faces " << f.faceDigest;
	else if (bits && f.vertexDigest != row.vertexDigest)
		out << "sommets " << f.vertexDigest;
	else if (bits && f.valueDigest != row.valueDigest)
		out << "valeurs " << f.valueDigest;
	return out.str ();
}

// Ligne figee du cas, ou, hors de la plateforme de la table, les empreintes de
// la grammaire embarquee : reference des tests de sensibilite.
FrozenRow ReferenceRow (const Case &c, std::vector<std::string> &keep)
{
	if (kFrozenPlatform)
	{
		const FrozenRow *row = RowOf (c);
		if (row)
			return *row;
		ADD_FAILURE () << "cas absent de la table : " << NameOf (c);
	}
	const Fingerprint f = Fingerprinted (V2 (), c);
	keep = {f.structure, f.faceDigest, f.vertexDigest, f.valueDigest};
	return {c.columns, nullptr, nullptr, f.vertices, f.faces, f.parts, keep[0].c_str (), keep[1].c_str (), keep[2].c_str (), keep[3].c_str ()};
}

// ---------------------------------------------------------------------------
// Proprietes
// ---------------------------------------------------------------------------

struct Box
{
	double lo[3] = {INFINITY, INFINITY, INFINITY};
	double hi[3] = {-INFINITY, -INFINITY, -INFINITY};

	double Center (int k) const { return 0.5 * (lo[k] + hi[k]); }
	double Extent (int k) const { return hi[k] - lo[k]; }
};

Box BoxOf (const std::vector<float> &v, std::size_t first, std::size_t count)
{
	Box b;
	for (std::size_t i = first; i < first + count; ++i)
		for (int k = 0; k < 3; ++k)
		{
			b.lo[k] = std::min (b.lo[k], double (v[3 * i + k]));
			b.hi[k] = std::max (b.hi[k], double (v[3 * i + k]));
		}
	return b;
}

std::map<TempleElement, int> PartsByElement (const MeshSink &sink)
{
	std::map<TempleElement, int> out;
	for (const MeshPart &p : sink.Parts ())
		if (const TempleAddress *a = std::any_cast<TempleAddress> (&p.tag))
			++out[a->element];
	return out;
}

const std::set<TempleElement> &CellaElements ()
{
	static const std::set<TempleElement> e = {TempleElement::Toichobate, TempleElement::NaosFloor,       TempleElement::LongWall,
	                                          TempleElement::CrossWall,  TempleElement::Threshold,       TempleElement::Anta,
	                                          TempleElement::PorchArchitrave, TempleElement::PorchFrieze};
	return e;
}

int CountOf (const std::map<TempleElement, int> &counts, const std::set<TempleElement> &elements)
{
	int n = 0;
	for (const auto &[e, k] : counts)
		n += elements.count (e) ? k : 0;
	return n;
}

int CountOf (const std::map<TempleElement, int> &counts, TempleElement e)
{
	const auto it = counts.find (e);
	return it == counts.end () ? 0 : it->second;
}

const TerminalCall *CallOf (const std::vector<TerminalCall> &calls, const std::string &terminal)
{
	for (const TerminalCall &c : calls)
		if (c.terminal == terminal)
			return &c;
	return nullptr;
}

double NamedNumber (const TerminalCall &call, const std::string &key)
{
	const auto it = call.named.find (key);
	if (it == call.named.end () || it->second.values.empty ())
	{
		ADD_FAILURE () << call.terminal << " : " << key << " absente";
		return NAN;
	}
	return it->second.values.front ();
}

// Valeurs distinctes de `values`, triees, a `tolerance` pres.
std::vector<double> Distinct (std::vector<double> values, double tolerance)
{
	std::sort (values.begin (), values.end ());
	std::vector<double> out;
	for (double v : values)
		if (out.empty () || v - out.back () > tolerance)
			out.push_back (v);
	return out;
}

std::vector<std::string> LinesOf (const std::string &text)
{
	std::vector<std::string> out;
	std::string line;
	std::istringstream in (text);
	while (std::getline (in, line))
	{
		if (!line.empty () && line.back () == '\r')
			line.pop_back ();
		out.push_back (line);
	}
	return out;
}

} // namespace

// ---------------------------------------------------------------------------
// Table figee (C-115, C-116, C-122 a C-124)
// ---------------------------------------------------------------------------

TEST(TEST_cgarchi_shape_grammar_doric_temple_frozen, the_table_covers_m_and_the_bounds_of_the_module_in_order)
{
	const std::vector<Case> cases = FrozenCases ();
	ASSERT_EQ(FrozenRows ().size (), cases.size ());
	ASSERT_EQ(cases.size (), 70u);
	EXPECT_EQ(cases[50].module, "0.10000000000000002");
	EXPECT_EQ(cases[52].module, "2.9999999999999996");
	for (std::size_t i = 0; i < cases.size (); ++i)
		EXPECT_TRUE(SameCase (FrozenRows ()[i], cases[i])) << "ligne " << i << " : " << NameOf (cases[i]) << " attendu";
}

TEST(TEST_cgarchi_shape_grammar_doric_temple_frozen, the_counts_and_structure_of_every_case_match_the_table)
{
	const std::vector<Case> cases = FrozenCases ();
	ASSERT_EQ(FrozenRows ().size (), cases.size ());
	int red = 0;
	for (std::size_t i = 0; i < cases.size (); ++i)
	{
		const std::string d = RowDifference (FrozenRows ()[i], FrozenCaseFingerprints ()[i], false);
		if (!d.empty ())
		{
			++red;
			ADD_FAILURE () << NameOf (cases[i]) << " : " << d;
		}
	}
	EXPECT_EQ(red, 0);
}

TEST(TEST_cgarchi_shape_grammar_doric_temple_frozen, the_faces_vertices_and_values_of_every_case_match_the_table)
{
	if (!kFrozenPlatform)
		GTEST_SKIP () << kFrozenSkip;
	const std::vector<Case> cases = FrozenCases ();
	ASSERT_EQ(FrozenRows ().size (), cases.size ());
	int red = 0;
	for (std::size_t i = 0; i < cases.size (); ++i)
	{
		const std::string d = RowDifference (FrozenRows ()[i], FrozenCaseFingerprints ()[i], true);
		if (!d.empty ())
		{
			++red;
			ADD_FAILURE () << NameOf (cases[i]) << " : " << d;
		}
	}
	EXPECT_EQ(red, 0);
}

// `metope` a 1 ulp double : les valeurs changent partout, la structure nulle
// part ; les sommets ne sont exiges que sur la plateforme de la table, ou leur
// changement est mesure (C-116, C-122).
TEST(TEST_cgarchi_shape_grammar_doric_temple_frozen, a_metope_one_double_ulp_away_changes_vertices_and_values)
{
	const Case c;
	std::vector<std::string> keep;
	const FrozenRow row = ReferenceRow (c, keep);
	const Grammar g = LoadRecording (MutatedOnce ("let metope = 1.5 * M\n", "let metope = 1.5 * M * (1 + 1 / 4503599627370496)\n"));
	const Fingerprint f = Fingerprinted (g, c);
	EXPECT_EQ(RowDifference (row, f, false), "");
	if (kFrozenPlatform)
		EXPECT_NE(f.vertexDigest, row.vertexDigest);
	EXPECT_NE(f.valueDigest, row.valueDigest);
}

// `convention` retiree d'une cle : les valeurs seules changent.
TEST(TEST_cgarchi_shape_grammar_doric_temple_frozen, a_value_without_its_convention_changes_the_values_only)
{
	const Case c;
	std::vector<std::string> keep;
	const FrozenRow row = ReferenceRow (c, keep);
	const Grammar g = LoadRecording (MutatedOnce ("    stepCount             = 3                                        1   convention @C\n",
	                                              "    stepCount             = 3                                        1   @C\n"));
	const Fingerprint f = Fingerprinted (g, c);
	EXPECT_EQ(RowDifference (row, f, false), "");
	EXPECT_EQ(f.faceDigest, row.faceDigest);
	EXPECT_EQ(f.vertexDigest, row.vertexDigest);
	EXPECT_NE(f.valueDigest, row.valueDigest);
}

// Pied de la cella a 1 ulp double : il ne sert qu'au controle de la cella sous
// l'anneau, les pieces n'en dependent pas ; seule l'empreinte des valeurs, qui
// releve les arguments positionnels (C-123), change.
TEST(TEST_cgarchi_shape_grammar_doric_temple_frozen, a_cella_foot_one_double_ulp_away_changes_the_values_only)
{
	const Case c;
	std::vector<std::string> keep;
	const FrozenRow row = ReferenceRow (c, keep);
	const Grammar g = LoadRecording (
		MutatedOnce ("temple.cellaPieces(ce, en, co.sommet)", "temple.cellaPieces(ce, en, co.sommet * (1 + 1 / 4503599627370496))"));
	const Fingerprint f = Fingerprinted (g, c);
	EXPECT_EQ(RowDifference (row, f, false), "");
	EXPECT_EQ(f.faceDigest, row.faceDigest);
	EXPECT_EQ(f.vertexDigest, row.vertexDigest);
	EXPECT_NE(f.valueDigest, row.valueDigest);
}

// Une ligne de commentaire en tete de la grammaire decale toutes les lignes :
// comptes et quatre empreintes inchanges, les lignes n'y entrent pas (C-123,
// C-125).
TEST(TEST_cgarchi_shape_grammar_doric_temple_frozen, a_comment_line_at_the_head_of_the_grammar_changes_nothing)
{
	const Case c;
	std::vector<std::string> keep;
	const FrozenRow row = ReferenceRow (c, keep);
	const Grammar g = LoadRecording ("# commentaire\n" + LfText ());
	const Fingerprint f = Fingerprinted (g, c);
	EXPECT_EQ(RowDifference (row, f, true), "");
	EXPECT_EQ(f.faceDigest, row.faceDigest);
	EXPECT_EQ(f.vertexDigest, row.vertexDigest);
	EXPECT_EQ(f.valueDigest, row.valueDigest);
}

// Instrument : ecrit la table sur la sortie standard, au format de
// tu_cgarchi_shape_grammar_doric_temple_frozen_table.h ; faces et sommets sont
// haches sur toute plateforme (releve ci-linux, Dt-45).
TEST(TEST_cgarchi_shape_grammar_doric_temple_frozen, DISABLED_print_the_frozen_table)
{
	std::printf ("// plateforme de la table : %s\n", kFrozenPlatform ? "MSVC Release x64" : "autre (C-116, C-122)");
	for (const Case &c : FrozenCases ())
	{
		const Fingerprint f = Fingerprinted (V2 (), c, true);
		std::printf ("\t\t{%d, \"%s\", \"%s\", %u, %u, %u,\n\t\t \"%s\",\n\t\t \"%s\",\n\t\t \"%s\",\n\t\t \"%s\"},\n", c.columns,
		             c.module.c_str (), c.cella.c_str (), f.vertices, f.faces, f.parts, f.structure.c_str (), f.faceDigest.c_str (),
		             f.vertexDigest.c_str (), f.valueDigest.c_str ());
	}
}


// ---------------------------------------------------------------------------
// Proprietes de la grammaire (C-119, C-125)
// ---------------------------------------------------------------------------

// FIPS 180-4 : "abc", message vide, 448 bits ; un million de 'a'.
TEST(TEST_cgarchi_shape_grammar_doric_temple_properties, the_sha256_of_the_tests_matches_the_reference_vectors)
{
	using test_sha256::Sha256Hex;
	EXPECT_EQ(Sha256Hex ("abc"), "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
	EXPECT_EQ(Sha256Hex (""), "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
	EXPECT_EQ(Sha256Hex ("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq"),
	          "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
	EXPECT_EQ(Sha256Hex (std::string (1000000, 'a')), "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");
}

TEST(TEST_cgarchi_shape_grammar_doric_temple_properties, the_grammar_declares_the_five_parameters_and_their_defaults)
{
	const GrammarTree &t = *V2 ().tree;
	EXPECT_EQ(t.id, "doric-temple/v2");
	ASSERT_EQ(t.parameters.size (), 5u);
	const std::vector<std::pair<std::string, std::string>> expected = {
		{"ordre", "dorique"}, {"colonnes", "6"}, {"module", "0.5"}, {"entrecolonnement", "monotriglyphe"}, {"cella", "in_antis"}};
	for (std::size_t i = 0; i < expected.size (); ++i)
	{
		EXPECT_EQ(t.parameters[i].domain.name, expected[i].first);
		EXPECT_EQ(t.parameters[i].defaultText, expected[i].second) << expected[i].first;
	}
	using Kind = ParameterDomain::Kind;
	EXPECT_EQ(t.parameters[0].domain.kind, Kind::Enum);
	EXPECT_EQ(t.parameters[0].domain.choices, (std::vector<std::string> {"dorique"}));
	EXPECT_EQ(t.parameters[1].domain.kind, Kind::Int);
	EXPECT_EQ(t.parameters[1].domain.min, 4.0);
	EXPECT_EQ(t.parameters[1].domain.max, 12.0);
	EXPECT_EQ(t.parameters[2].domain.kind, Kind::Real);
	EXPECT_EQ(t.parameters[2].domain.min, 0.1);
	EXPECT_EQ(t.parameters[2].domain.max, 3.0);
	EXPECT_EQ(t.parameters[2].unit, "m");
	EXPECT_EQ(t.parameters[3].domain.choices, (std::vector<std::string> {"monotriglyphe", "ditriglyphe"}));
	EXPECT_EQ(t.parameters[4].domain.choices, (std::vector<std::string> {"in_antis", "aucune"}));

	// Sans parametre donne, l'instance porte les defauts et derive le cas par defaut.
	const Instance i = Instantiate (V2 ().tree, {});
	EXPECT_EQ(i.parameters, ParametersOf (Case ()));
	MeshSink none, explicit_;
	DeriveInto (V2 (), {}, none);
	DeriveInto (V2 (), ParametersOf (Case ()), explicit_);
	EXPECT_EQ(none.Faces (), explicit_.Faces ());
	EXPECT_TRUE(none.Vertices () == explicit_.Vertices ());
}

// Temple par defaut (6 colonnes, cella in antis) : les cinq familles du
// peristyle, la cella et ses porches, et rien d'autre (table de T0).
TEST(TEST_cgarchi_shape_grammar_doric_temple_properties, the_default_temple_is_built_whole)
{
	MeshSink sink;
	DeriveInto (V2 (), {}, sink);
	const std::map<TempleElement, int> n = PartsByElement (sink);
	const int c = 6;
	EXPECT_EQ(CountOf (n, TempleElement::KrepisStep), 4);
	EXPECT_EQ(CountOf (n, TempleElement::Column), 6 * c - 2);
	EXPECT_EQ(CountOf (n, TempleElement::Entablature), 1);
	EXPECT_EQ(CountOf (n, TempleElement::Triglyph), 12 * c - 4);
	EXPECT_EQ(CountOf (n, TempleElement::Regula), 12 * c - 4);
	EXPECT_EQ(CountOf (n, TempleElement::Mutule), 24 * c - 4);
	EXPECT_EQ(CountOf (n, TempleElement::RakingCornice), 2);
	EXPECT_EQ(CountOf (n, TempleElement::Roof), 1);
	EXPECT_EQ(CountOf (n, CellaElements ()), 15);
	EXPECT_EQ(CountOf (n, TempleElement::PorchColumn), 4);
	EXPECT_EQ(sink.Parts ().size (), static_cast<std::size_t> (54 * c + 13)) << "parties hors des familles attendues";
	EXPECT_GT(sink.FaceCount (), 0u);
	ASSERT_EQ(V2 ().calls->size (), 6u);
	for (const char *terminal : {"temple.krepis", "temple.peristyle", "temple.columns", "temple.entablature", "temple.pediment", "temple.cella"})
		EXPECT_NE(CallOf (*V2 ().calls, terminal), nullptr) << terminal;
}

// Vitruve : triglyphe 1 M, metope 1,5 M, entraxe 5 M au monotriglyphe ;
// contraction d'angle = nu de la frise - triglyphe / 2 ; axes symetriques.
TEST(TEST_cgarchi_shape_grammar_doric_temple_properties, the_peristyle_follows_the_triglyph_rhythm)
{
	const double M = 0.4;
	MeshSink sink;
	DeriveInto (V2 (), {{"module", "0.4"}, {"colonnes", "8"}}, sink);
	const TerminalCall *pe = CallOf (*V2 ().calls, "temple.peristyle");
	ASSERT_NE(pe, nullptr);
	const double contraction = 0.956 * M - 0.5 * M;
	EXPECT_EQ(NamedNumber (*pe, "frontColumns"), 8.0);
	EXPECT_EQ(NamedNumber (*pe, "flankColumns"), 17.0);
	EXPECT_NEAR(NamedNumber (*pe, "frontSpacing"), 5.0 * M, 1e-12);
	EXPECT_NEAR(NamedNumber (*pe, "flankSpacing"), 5.0 * M, 1e-12);
	EXPECT_NEAR(NamedNumber (*pe, "frontCornerSpacing"), 5.0 * M - contraction, 1e-12);
	EXPECT_NEAR(NamedNumber (*pe, "flankCornerSpacing"), 5.0 * M - contraction, 1e-12);

	// Axes lus dans le maillage : centre de la boite de chaque colonne.
	std::vector<double> xs, ys;
	for (const MeshPart &p : sink.Parts ())
	{
		const TempleAddress *a = std::any_cast<TempleAddress> (&p.tag);
		if (!a || a->element != TempleElement::Column)
			continue;
		const Box b = BoxOf (sink.Vertices (), p.firstVertex, p.vertexCount);
		xs.push_back (b.Center (0));
		ys.push_back (b.Center (1));
	}
	ASSERT_EQ(xs.size (), static_cast<std::size_t> (6 * 8 - 2));
	const double tolerance = 1e-4;
	std::vector<double> x = Distinct (xs, 0.1 * M), y = Distinct (ys, 0.1 * M);
	const std::vector<double> &front = x.size () == 8 ? x : y;
	const std::vector<double> &flank = x.size () == 8 ? y : x;
	ASSERT_EQ(front.size (), 8u);
	ASSERT_EQ(flank.size (), 17u);
	for (const std::vector<double> *row : {&front, &flank})
	{
		const std::vector<double> &r = *row;
		const std::size_t n = r.size ();
		EXPECT_NEAR(r.front (), -r.back (), tolerance);
		EXPECT_NEAR(r[1] - r[0], 5.0 * M - contraction, tolerance);
		EXPECT_NEAR(r[n - 1] - r[n - 2], 5.0 * M - contraction, tolerance);
		for (std::size_t k = 1; k + 2 < n; ++k)
			EXPECT_NEAR(r[k + 1] - r[k], 5.0 * M, tolerance) << "rangee de " << n << ", travee " << k;
	}
	EXPECT_NEAR(flank[8], 0.0, tolerance);
}

// Le module est une echelle : memes comptes, memes faces et meme structure ;
// chaque sommet au module 0,5 est le double de son homologue au module 0,25, a
// 1e-5 de l'etendue de son axe pres (C-125).
TEST(TEST_cgarchi_shape_grammar_doric_temple_properties, the_module_scales_the_temple)
{
	MeshSink a, b;
	DeriveInto (V2 (), {{"module", "0.25"}}, a);
	DeriveInto (V2 (), {{"module", "0.5"}}, b);
	ASSERT_EQ(a.VertexCount (), b.VertexCount ());
	EXPECT_EQ(a.Faces (), b.Faces ());
	EXPECT_EQ(StructureDigest (a), StructureDigest (b));
	const Box ba = BoxOf (a.Vertices (), 0, a.VertexCount ()), bb = BoxOf (b.Vertices (), 0, b.VertexCount ());
	for (int k = 0; k < 3; ++k)
		EXPECT_NEAR(bb.Extent (k) / ba.Extent (k), 2.0, 1e-5) << "axe " << k;

	std::size_t far = 0, first = 0;
	double worst = 0.0;
	for (std::size_t i = 0; i < a.VertexCount (); ++i)
		for (int k = 0; k < 3; ++k)
		{
			const double gap = std::fabs (double (b.Vertices ()[3 * i + k]) - 2.0 * double (a.Vertices ()[3 * i + k])) / bb.Extent (k);
			if (gap > 1e-5)
			{
				if (far++ == 0)
					first = i;
				worst = std::max (worst, gap);
			}
		}
	EXPECT_EQ(far, 0u) << "premier sommet hors tolerance : " << first << ", ecart relatif maximal " << worst;
}

TEST(TEST_cgarchi_shape_grammar_doric_temple_properties, without_cella_only_the_peristyle_and_its_pediment_are_built)
{
	MeshSink sink;
	DeriveInto (V2 (), {{"cella", "aucune"}}, sink);
	EXPECT_EQ(CallOf (*V2 ().calls, "temple.cella"), nullptr);
	const std::map<TempleElement, int> n = PartsByElement (sink);
	EXPECT_EQ(CountOf (n, CellaElements ()), 0);
	EXPECT_EQ(CountOf (n, TempleElement::PorchColumn), 0);
	EXPECT_EQ(CountOf (n, TempleElement::RakingCornice), 2);
	EXPECT_EQ(CountOf (n, TempleElement::Roof), 1);
	EXPECT_EQ(sink.Parts ().size (), static_cast<std::size_t> (54 * 6 - 6));
}

TEST(TEST_cgarchi_shape_grammar_doric_temple_properties, every_column_count_of_the_domain_builds_its_porches)
{
	for (int c : {4, 6, 8, 10, 12})
	{
		MeshSink sink;
		DeriveInto (V2 (), {{"colonnes", std::to_string (c)}}, sink);
		const std::map<TempleElement, int> n = PartsByElement (sink);
		EXPECT_EQ(CountOf (n, TempleElement::Column), 6 * c - 2) << c;
		EXPECT_EQ(CountOf (n, TempleElement::PorchColumn), 4) << c;
		EXPECT_EQ(CountOf (n, CellaElements ()), 15) << c;
		EXPECT_EQ(sink.Parts ().size (), static_cast<std::size_t> (54 * c + 13)) << c;
	}
}

// Chaque valeur cite la ligne de sa cle ; statuts et sources sont ceux du
// document par l'adaptateur.
TEST(TEST_cgarchi_shape_grammar_doric_temple_properties, every_value_cites_its_line_and_its_provenance)
{
	MeshSink sink;
	DeriveInto (V2 (), {}, sink);
	const std::vector<std::string> lines = LinesOf (V2Text ());
	std::size_t values = 0;
	MonumentData data;
	for (const TerminalCall &call : *V2 ().calls)
	{
		for (const auto &[key, v] : call.named)
		{
			++values;
			ASSERT_GE(v.line, 1) << call.terminal << "." << key;
			ASSERT_LE(static_cast<std::size_t> (v.line), lines.size ()) << call.terminal << "." << key;
			const std::string &line = lines[static_cast<std::size_t> (v.line) - 1];
			const std::size_t at = line.find_first_not_of (' ');
			EXPECT_EQ(line.compare (at == std::string::npos ? 0 : at, key.size () + 1, key + " "), 0)
				<< call.terminal << "." << key << " : l. " << v.line << " « " << line << " »";
		}
		TempleMonumentBlock (call, data);
	}
	EXPECT_EQ(values, 128u);

	const std::string frontSpacingLine = "grammaire, l. " + std::to_string (CallOf (*V2 ().calls, "temple.peristyle")->named.at ("frontSpacing").line);
	EXPECT_EQ(data.peristyle.frontSpacing.status, MonumentStatus::Deduced);
	EXPECT_EQ(data.peristyle.frontSpacing.sources, (std::vector<std::string> {"V"}));
	EXPECT_EQ(data.peristyle.frontSpacing.readme, frontSpacingLine);
	EXPECT_EQ(data.columns.height.status, MonumentStatus::Convention);
	EXPECT_EQ(data.columns.height.sources, (std::vector<std::string> {"C"}));
	EXPECT_EQ(data.pediment.sima.status, MonumentStatus::Missing);
	EXPECT_FALSE(data.pediment.sima.value.has_value ());
}
