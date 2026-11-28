#include <gtest/gtest.h>

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include <cgarchi/classical_entablature.h>
#include "classical_column_test_support.h"
#include "classical_grammar_test_support.h"
#include "../src/cgmesh/mesh_validation.h"

// Interprète et clôture de la grammaire de la colonne (plan_implementation_orders.md,
// G1c à G5). L'oracle est la séquence codée à la main (BuildColumnProfileHandCoded et
// la clôture d'avant la bascule, HandCodedMesh). Comparaisons du §6.1 : niveau 1
// (portable, à tolérance) et niveau 2 (au bit) ; chaque identité est accompagnée d'une
// grammaire mutée que le niveau 1 voit (§6.3).

using namespace grammar_test;
using cgarchi::ClassicalColumnSettings;

namespace
{

std::string Describe (const ClassicalColumnSettings &s)
{
	return OrderOf (s.order).key + " pedestal=" + std::to_string (s.pedestal) + " entablature=" + std::to_string (s.entablature) +
	       " envelope=" + std::to_string (s.envelope) + " flutes=" + std::to_string (s.flutes) + " volutes=" +
	       std::to_string (s.volutes) + " capitalOrnaments=" + std::to_string (s.capitalOrnaments) + " doricCornice=" +
	       std::to_string (s.doricCornice) + " doricFlutes=" + std::to_string (s.doricFlutes) + " module=" +
	       std::to_string (s.module) + " segments=" + std::to_string (s.radialSegments) + "/" + std::to_string (s.curveSegments);
}

// G1c : pédestal {0,1} × entablement {0,1} × module {0,1 ; 1 ; 7,3} × (radial, courbe)
// ∈ {(8,2), (48,6), (256,32)}, toscan seul : 36 configurations.
std::vector<ClassicalColumnSettings> TuscanMatrix ()
{
	std::vector<ClassicalColumnSettings> out;
	for (int pedestal = 0; pedestal < 2; ++pedestal)
		for (int entablature = 0; entablature < 2; ++entablature)
			for (float module : {0.1f, 1.f, 7.3f})
				for (const auto &segments : {std::make_pair (8, 2), std::make_pair (48, 6), std::make_pair (256, 32)})
				{
					ClassicalColumnSettings s;
					s.order = 0;
					s.pedestal = pedestal != 0;
					s.entablature = entablature != 0;
					s.module = module;
					s.radialSegments = segments.first;
					s.curveSegments = segments.second;
					out.push_back (s);
				}
	return out;
}

// G2 : cinq ordres × pédestal × entablement × enveloppe × cannelures × volutes (la bande
// ionique en dépend), plus pour le dorique corniche × section, à (48, 6).
std::vector<ClassicalColumnSettings> ProfileMatrix ()
{
	std::vector<ClassicalColumnSettings> out;
	for (int o = 0; o < cl::kOrderCount; ++o)
		for (int bits = 0; bits < 32; ++bits)
			for (int cornice = 0; cornice < (o == 1 ? 2 : 1); ++cornice)
				for (int section = 0; section < (o == 1 ? 2 : 1); ++section)
				{
					ClassicalColumnSettings s;
					s.order = o;
					s.pedestal = (bits & 1) != 0;
					s.entablature = (bits & 2) != 0;
					s.envelope = (bits & 4) != 0;
					s.flutes = (bits & 8) != 0;
					s.volutes = (bits & 16) != 0;
					s.doricCornice = cornice;
					s.doricFlutes = section;
					out.push_back (s);
				}
	return out;
}

std::unique_ptr<Mesh> GrammarMesh (const g::Grammar &grammar, const ClassicalColumnSettings &s, cl::ColumnProfile *profile = nullptr)
{
	return cgarchi::BuildClassicalColumnMeshFromGrammar (grammar, s, profile);
}

cl::ColumnProfile GrammarProfile (const g::Grammar &grammar, const ClassicalColumnSettings &s, g::Derivation *details = nullptr)
{
	return g::DeriveColumnProfile (grammar, OrderOf (s.order), OptionsOf (s), details);
}

// Cotes de l'oracle : l'expression de ComputeClassicalColumnLevels d'avant la bascule,
// lue sur les membres du profil codé à la main ; chaque cote est un produit seul.
cgarchi::ClassicalColumnLevels HandCodedLevels (const ClassicalColumnSettings &s)
{
	const cl::OrderData &order = OrderOf (s.order);
	const cl::ColumnProfile profile = HandCodedProfile (s);
	const double scale = cl::detail::LatheScale (order, s);
	const cl::ProfileMember *baseFirst = nullptr, *capitalFirst = nullptr, *capitalLast = nullptr, *architrave = nullptr;
	for (const cl::ProfileMember &member : profile.members)
	{
		if (member.block == "base" && !baseFirst)
			baseFirst = &member;
		else if (member.block == "chapiteau")
		{
			if (!capitalFirst)
				capitalFirst = &member;
			capitalLast = &member;
		}
		else if (member.block == "architrave" && !architrave)
			architrave = &member;
	}
	if (!baseFirst || !capitalFirst || (s.entablature && !architrave))
		throw std::runtime_error ("HandCodedLevels : profil incomplet");
	cgarchi::ClassicalColumnLevels levels;
	levels.foot = profile.vertices.front ().y * scale;
	if (s.pedestal)
		levels.pedestalTop = baseFirst->y0 * scale;
	levels.shaftFoot = profile.shaft.foot * scale;
	levels.shaftTop = profile.shaft.top * scale;
	levels.capitalBottom = capitalFirst->y0 * scale;
	levels.capitalTop = capitalLast->y1 * scale;
	levels.top = profile.height * scale;
	if (s.entablature)
		levels.entablatureFoot = architrave->y0 * scale;
	return levels;
}

void ExpectSameLevelsBits (const cgarchi::ClassicalColumnLevels &a, const cgarchi::ClassicalColumnLevels &b)
{
	EXPECT_TRUE (SameBits (a.foot, b.foot));
	ASSERT_EQ (a.pedestalTop.has_value (), b.pedestalTop.has_value ());
	if (a.pedestalTop) EXPECT_TRUE (SameBits (*a.pedestalTop, *b.pedestalTop));
	EXPECT_TRUE (SameBits (a.shaftFoot, b.shaftFoot));
	EXPECT_TRUE (SameBits (a.shaftTop, b.shaftTop));
	EXPECT_TRUE (SameBits (a.capitalBottom, b.capitalBottom));
	EXPECT_TRUE (SameBits (a.capitalTop, b.capitalTop));
	EXPECT_TRUE (SameBits (a.top, b.top));
	ASSERT_EQ (a.entablatureFoot.has_value (), b.entablatureFoot.has_value ());
	if (a.entablatureFoot) EXPECT_TRUE (SameBits (*a.entablatureFoot, *b.entablatureFoot));
}

std::size_t CountMembers (const cl::OrderData &order, std::initializer_list<const char *> blocks)
{
	std::size_t count = 0;
	for (const char *key : blocks)
	{
		const cl::Block *block = order.FindBlock (key);
		if (!block) throw std::invalid_argument (std::string ("bloc absent : ") + key);
		count += block->members.size ();
	}
	return count;
}

bool HasOutsideModule (const cl::OrderData &order)
{
	const cl::Block *base = order.FindBlock ("base");
	return base && std::any_of (base->members.begin (), base->members.end (),
	                            [&] (const cl::Member &m) { return base->IsOutsideModule (m); });
}

std::uint64_t Fnv1a (const void *data, std::size_t size, std::uint64_t hash = 14695981039346656037ull)
{
	const unsigned char *bytes = static_cast<const unsigned char *> (data);
	for (std::size_t i = 0; i < size; ++i)
	{
		hash ^= bytes[i];
		hash *= 1099511628211ull;
	}
	return hash;
}

struct Fingerprint
{
	unsigned vertices = 0, faces = 0;
	std::uint64_t faceIndices = 0;    // FNV-1a des indices de faces (entiers 32 bits, petit-boutiste)
	std::uint64_t vertexBytes = 0;    // FNV-1a des octets des sommets (float)
	float box[6] = {};                // min x, y, z puis max x, y, z
	double volume = 0.0;
};

Fingerprint FingerprintOf (const Mesh &m)
{
	Fingerprint f;
	f.vertices = m.GetNVertices ();
	f.faces = m.GetNFaces ();
	f.faceIndices = 14695981039346656037ull;
	for (unsigned i = 0; i < f.faces; ++i)
		for (int k = 0; k < m.GetFaceNVertices (i); ++k)
		{
			const std::uint32_t index = static_cast<std::uint32_t> (m.GetFaceVertex (i, static_cast<unsigned> (k)));
			const unsigned char le[4] = {static_cast<unsigned char> (index), static_cast<unsigned char> (index >> 8),
			                             static_cast<unsigned char> (index >> 16), static_cast<unsigned char> (index >> 24)};
			f.faceIndices = Fnv1a (le, 4, f.faceIndices);
		}
	f.vertexBytes = 14695981039346656037ull;
	for (int k = 0; k < 3; ++k)
	{
		f.box[k] = FLT_MAX;
		f.box[k + 3] = -FLT_MAX;
	}
	for (unsigned v = 0; v < f.vertices; ++v)
	{
		float p[3];
		m.GetVertex (v, p);
		f.vertexBytes = Fnv1a (p, sizeof p, f.vertexBytes);
		for (int k = 0; k < 3; ++k)
		{
			f.box[k] = std::min (f.box[k], p[k]);
			f.box[k + 3] = std::max (f.box[k + 3], p[k]);
		}
	}
	f.volume = ValidateMesh (m).signedVolume;
	return f;
}

} // namespace

// ===========================================================================
//  G1c — Interprète et clôture lathe, toscan
// ===========================================================================

TEST (TEST_cgarchi_classical_grammar_column, the_tuscan_grammar_builds_the_profile_of_the_hand_coded_builder)
{
	const std::vector<ClassicalColumnSettings> matrix = TuscanMatrix ();
	ASSERT_EQ (matrix.size (), 36u);
	for (const ClassicalColumnSettings &s : matrix)
	{
		SCOPED_TRACE (Describe (s));
		const cl::ColumnProfile expected = HandCodedProfile (s);
		const cl::ColumnProfile actual = GrammarProfile (g::VignoleColumnGrammar (), s);
		EXPECT_EQ (ProfileToleranceDifference (actual, expected), "");
		EXPECT_EQ (ProfileBitDifference (actual, expected), "");
	}
}

TEST (TEST_cgarchi_classical_grammar_column, the_tuscan_grammar_builds_the_mesh_of_the_hand_coded_builder)
{
	for (const ClassicalColumnSettings &s : TuscanMatrix ())
	{
		SCOPED_TRACE (Describe (s));
		cl::ColumnProfile profile;
		const std::unique_ptr<Mesh> actual = GrammarMesh (g::VignoleColumnGrammar (), s, &profile);
		const std::unique_ptr<Mesh> expected = HandCodedMesh (s);
		ASSERT_TRUE (actual && expected);
		EXPECT_EQ (MeshToleranceDifference (*actual, *expected), "");
		std::string why;
		EXPECT_TRUE (SameMesh (*actual, *expected, why)) << why;
		EXPECT_EQ (ProfileBitDifference (profile, HandCodedProfile (s)), "");
	}
}

TEST (TEST_cgarchi_classical_grammar_column, the_tuscan_reference_counts_hold_through_the_grammar)
{
	ClassicalColumnSettings s;
	s.order = 0;
	const std::unique_ptr<Mesh> m = GrammarMesh (g::VignoleColumnGrammar (), s);
	ASSERT_TRUE (m);
	EXPECT_EQ (m->GetNVertices (), 3358u);
	EXPECT_EQ (m->GetNFaces (), 6712u);
	const MeshValidationReport r = ValidateMesh (*m);
	EXPECT_TRUE (r.IsValid ());
	EXPECT_NEAR (r.signedVolume, 44.244948832821507, 1e-6 * 44.244948832821507);
}

// L'ordre hors de `covers` est refusé avant tout calcul : les détails passés ne sont pas
// touchés, ni le profil de sortie.
TEST (TEST_cgarchi_classical_grammar_column, an_order_not_covered_by_the_grammar_is_refused_before_building)
{
	json document = EmbeddedGrammar ();
	document["covers"] = json::array ({"toscan"});
	const g::Grammar tuscanOnly = MustLoad (document);
	for (int o = 0; o < cl::kOrderCount; ++o)
	{
		const cl::OrderData &order = OrderOf (o);
		SCOPED_TRACE (order.key);
		ClassicalColumnSettings s = LightSettings (o);
		g::Derivation details;
		details.trace.push_back ({"sentinelle", "", "", "", 0.0, 0.0});
		details.anchors[0] = 42.0;
		if (o == 0)
		{
			EXPECT_EQ (ProfileBitDifference (g::DeriveColumnProfile (tuscanOnly, order, OptionsOf (s), &details), HandCodedProfile (s)), "");
			EXPECT_GT (details.trace.size (), 1u);
			continue;
		}
		try
		{
			g::DeriveColumnProfile (tuscanOnly, order, OptionsOf (s), &details);
			ADD_FAILURE () << "ordre non couvert accepté";
		}
		catch (const std::invalid_argument &e)
		{
			EXPECT_EQ (std::string (e.what ()), "vignole-column : ordre non couvert : " + order.key);
		}
		ASSERT_EQ (details.trace.size (), 1u);
		EXPECT_EQ (details.trace.front ().rule, "sentinelle");
		EXPECT_TRUE (details.anchors[0] && *details.anchors[0] == 42.0);

		cl::ColumnProfile profile;
		profile.height = -1.0;
		EXPECT_THROW (cgarchi::BuildClassicalColumnMeshFromGrammar (tuscanOnly, s, &profile), std::invalid_argument);
		EXPECT_EQ (profile.height, -1.0);
		EXPECT_THROW (cgarchi::ComputeClassicalColumnLevelsFromGrammar (tuscanOnly, s), std::invalid_argument);
	}
}

TEST (TEST_cgarchi_classical_grammar_column, the_derivation_trace_names_each_rule_and_member)
{
	const cl::OrderData &order = OrderOf (0);
	ClassicalColumnSettings s = LightSettings (0);
	s.pedestal = true;
	s.entablature = true;
	g::Derivation details;
	const cl::ColumnProfile profile = GrammarProfile (g::VignoleColumnGrammar (), s, &details);
	EXPECT_EQ (ProfileBitDifference (profile, GrammarProfile (g::VignoleColumnGrammar (), s)), "");

	std::vector<const g::DerivationStep *> members;
	std::set<std::string> rules;
	for (const g::DerivationStep &step : details.trace)
	{
		rules.insert (step.rule);
		if (step.rule == "MEM-1") members.push_back (&step);
	}
	EXPECT_EQ (rules, (std::set<std::string> {"COL-1", "BASE-1", "SHAFT-1", "BASE-2", "BLOCK-1", "ENT-1", "COR-1", "MEM-1"}));
	const std::size_t expected = CountMembers (order, {"piedestal", "base", "fut_haut", "chapiteau", "architrave", "frise", "corniche"});
	ASSERT_EQ (members.size (), expected);
	ASSERT_EQ (profile.members.size (), expected);
	for (std::size_t i = 0; i < members.size (); ++i)
	{
		SCOPED_TRACE (i);
		EXPECT_EQ (members[i]->block, profile.members[i].block);
		EXPECT_EQ (members[i]->member, profile.members[i].name);
		EXPECT_TRUE (SameBits (members[i]->y0, profile.members[i].y0));
		EXPECT_TRUE (SameBits (members[i]->y1, profile.members[i].y1));
	}
	// Adresse : chemin des indices d'enfants depuis l'axiome. Le premier membre est le
	// premier enfant (piédestal) de COL-1, premier membre du split.
	EXPECT_EQ (members.front ()->address, "Column/0/0");
	const g::DerivationStep &last = details.trace.back ();
	EXPECT_EQ (last.rule, "COL-1");
	EXPECT_EQ (last.address, "Column");
	EXPECT_EQ (last.y0, 0.0);
	EXPECT_TRUE (SameBits (last.y1, profile.height));
}

// Chaîne synthétique de 20 symboles : S0 … S18 (stack_z), S19 (split_from_data de la
// base), puis Member. L'axiome est à la profondeur 1 : Member est à la profondeur 21.
TEST (TEST_cgarchi_classical_grammar_column, the_derivation_stops_at_its_depth_and_shape_limits)
{
	const cl::OrderData &tuscan = OrderOf (0);
	const cl::ColumnOptions options;
	// Le chargement refuse une chaîne plus profonde que maxDepth : elle est chargée
	// sous la limite de Synthetic (64), puis la limite de l'interprète est abaissée.
	const auto chain = [] (int maxDepth) {
		json rules = json::array ();
		for (int k = 0; k < 19; ++k)
			rules.push_back (StackZ ("S" + std::to_string (k), json::array ({Symbol ("S" + std::to_string (k + 1))})));
		rules.push_back (SplitBase ("S19"));
		rules.push_back (MemberRule ());
		g::Grammar grammar = MustLoad (Synthetic (std::move (rules), "S0"));
		grammar.limits.maxDepth = maxDepth;
		return grammar;
	};
	const auto refusal = [&] (const g::Grammar &grammar) {
		try
		{
			g::DeriveColumnProfile (grammar, tuscan, options);
		}
		catch (const std::invalid_argument &e)
		{
			return std::string (e.what ());
		}
		return std::string ();
	};
	const std::size_t baseMembers = CountMembers (tuscan, {"base"});
	EXPECT_EQ (refusal (chain (21)), "");
	EXPECT_EQ (g::DeriveColumnProfile (chain (21), tuscan, options).members.size (), baseMembers);
	EXPECT_NE (refusal (chain (20)).find ("limite maxDepth atteinte"), std::string::npos) << refusal (chain (20));
	const std::string depth8 = refusal (chain (8));
	EXPECT_NE (depth8.find ("limite maxDepth atteinte"), std::string::npos) << depth8;
	EXPECT_EQ (depth8.rfind ("synthetic/R-S", 0), 0u) << depth8;

	// Formes : la règle de split, puis une par membre.
	const auto split = [] (int maxShapes) {
		json document = Synthetic (json::array ({SplitBase ("S"), MemberRule ()}), "S");
		document["limits"]["maxShapes"] = maxShapes;
		return MustLoad (document);
	};
	EXPECT_EQ (refusal (split (static_cast<int> (baseMembers) + 1)), "");
	const std::string shapes = refusal (split (static_cast<int> (baseMembers)));
	EXPECT_NE (shapes.find ("limite maxShapes atteinte"), std::string::npos) << shapes;
}

// L'instrument du niveau 1 voit un écart d'un dix-millième d'unité, et laisse passer un
// écart d'un ulp que seul le niveau 2 voit.
TEST (TEST_cgarchi_classical_grammar_column, the_tolerance_comparison_sees_a_one_ten_thousandth_shift)
{
	ClassicalColumnSettings s;
	s.order = 0;
	const std::unique_ptr<Mesh> reference = HandCodedMesh (s);
	const unsigned v = reference->GetNVertices () / 2;
	float p[3];
	reference->GetVertex (v, p);
	std::string why;

	Mesh same = *reference;
	EXPECT_EQ (MeshToleranceDifference (same, *reference), "");
	EXPECT_TRUE (SameMesh (same, *reference, why));

	Mesh shifted = *reference;
	shifted.SetVertex (v, p[0], p[1], p[2] + 1e-4f);
	EXPECT_EQ (MeshToleranceDifference (shifted, *reference), "sommet " + std::to_string (v));
	EXPECT_FALSE (SameMesh (shifted, *reference, why));

	Mesh ulp = *reference;
	ulp.SetVertex (v, p[0], p[1], std::nextafter (p[2], FLT_MAX));
	EXPECT_EQ (MeshToleranceDifference (ulp, *reference), "");
	EXPECT_FALSE (SameMesh (ulp, *reference, why));

	const cl::ColumnProfile profile = HandCodedProfile (s);
	cl::ColumnProfile moved = profile;
	moved.vertices[moved.vertices.size () / 2].y += 1e-4;
	EXPECT_NE (ProfileToleranceDifference (moved, profile), "");
	cl::ColumnProfile nudged = profile;
	double &y = nudged.vertices[nudged.vertices.size () / 2].y;
	y = std::nextafter (y, DBL_MAX);
	EXPECT_EQ (ProfileToleranceDifference (nudged, profile), "");
	EXPECT_NE (ProfileBitDifference (nudged, profile), "");
}

// Cas négatifs de G1c : chaque grammaire mutée est refusée au chargement ou construit
// une colonne que le niveau 1 distingue de l'oracle.
TEST (TEST_cgarchi_classical_grammar_column, a_mutated_grammar_builds_a_different_column)
{
	const json embedded = EmbeddedGrammar ();
	ClassicalColumnSettings s = LightSettings (0);
	s.entablature = true;
	EXPECT_EQ (ProfileToleranceDifference (GrammarProfile (MustLoad (embedded), s), HandCodedProfile (s)), "");

	// 1. BLOCK-1 sans reverse : refus ; variante : chapiteau cité deux fois.
	json forward = embedded;
	forward["rules"][4]["order"] = "forward";
	ExpectRefused (forward, "rules[4].order", "only reverse order is supported");
	json capitalTwice = embedded;
	capitalTwice["rules"][0]["children"].insert (capitalTwice["rules"][0]["children"].begin () + 9,
	                                             json {{"symbol", "Block"}, {"args", {{"block", "chapiteau"}}}});
	const std::string twice = ProfileToleranceDifference (GrammarProfile (MustLoad (capitalTwice), s), HandCodedProfile (s));
	EXPECT_NE (twice, "");

	// 2. Garde du piédestal inversée : comptes différents.
	json inverted = embedded;
	inverted["rules"][0]["children"][0]["when"] = json {{"not", json {{"param", "pedestal"}}}};
	const std::string counts = MeshToleranceDifference (*GrammarMesh (MustLoad (inverted), s), *HandCodedMesh (s));
	EXPECT_EQ (counts.rfind ("comptes", 0), 0u) << counts;

	// 3. mark shaftFoot après ShaftZone : refus.
	json moved = embedded;
	json &children = moved["rules"][0]["children"];
	const json foot = children[3];
	children.erase (3);
	children.insert (children.begin () + 4, foot);
	ExpectRefused (moved, "rules[2].children[1].insert", "profile.shaft requires an earlier unguarded mark shaftFoot");

	// 4. Block fut_haut retiré : hauteur différente.
	json withoutTop = embedded;
	ASSERT_EQ (withoutTop["rules"][0]["children"][6]["args"]["block"], "fut_haut");
	withoutTop["rules"][0]["children"].erase (6);
	const cl::ColumnProfile shorter = GrammarProfile (MustLoad (withoutTop), s);
	EXPECT_LT (shorter.height, HandCodedProfile (s).height);
	EXPECT_NE (ProfileToleranceDifference (shorter, HandCodedProfile (s)), "");
}

// ===========================================================================
//  G2 — Les cinq profils
// ===========================================================================

// La grammaire embarquée et son export relu dérivent les profils de l'oracle.
TEST (TEST_cgarchi_classical_grammar_column, the_five_orders_build_the_profiles_of_the_hand_coded_builder)
{
	const g::Grammar reread = MustLoad (json::parse (g::ExportGrammarJson (g::VignoleColumnGrammar ())));
	const std::vector<ClassicalColumnSettings> matrix = ProfileMatrix ();
	ASSERT_EQ (matrix.size (), 4u * 32u + 4u * 32u);
	for (const ClassicalColumnSettings &s : matrix)
	{
		SCOPED_TRACE (Describe (s));
		const cl::ColumnProfile expected = HandCodedProfile (s);
		for (const g::Grammar *grammar : {&g::VignoleColumnGrammar (), &reread})
		{
			const cl::ColumnProfile actual = GrammarProfile (*grammar, s);
			EXPECT_EQ (ProfileToleranceDifference (actual, expected), "");
			EXPECT_EQ (ProfileBitDifference (actual, expected), "");
		}
	}
}

TEST (TEST_cgarchi_classical_grammar_column, the_doric_cornice_follows_the_select_rule)
{
	const auto blocks = [] (const cl::ColumnProfile &profile) {
		std::set<std::string> out;
		for (const cl::ProfileMember &m : profile.members) out.insert (m.block);
		return out;
	};
	for (int o = 0; o < cl::kOrderCount; ++o)
		for (int cornice = 0; cornice < 2; ++cornice)
		{
			ClassicalColumnSettings s = LightSettings (o);
			s.entablature = true;
			s.doricCornice = cornice;
			SCOPED_TRACE (Describe (s));
			g::Derivation details;
			const std::set<std::string> used = blocks (GrammarProfile (g::VignoleColumnGrammar (), s, &details));
			const std::string expected = o != 1 ? "corniche" : cornice ? "corniche_mutules" : "corniche_denticules";
			EXPECT_EQ (used.count (expected), 1u);
			for (const char *other : {"corniche", "corniche_mutules", "corniche_denticules"})
				if (expected != other) EXPECT_EQ (used.count (other), 0u) << other;
			EXPECT_TRUE (std::any_of (details.trace.begin (), details.trace.end (),
			                          [] (const g::DerivationStep &step) { return step.rule == "COR-1"; }));
		}

	// Cas permutés : la corniche à denticules passe devant ; seule la configuration
	// dorique à mutules diverge de l'oracle.
	json permuted = EmbeddedGrammar ();
	std::swap (permuted["rules"][6]["cases"][0], permuted["rules"][6]["cases"][1]);
	const g::Grammar grammar = MustLoad (permuted);
	for (int cornice = 0; cornice < 2; ++cornice)
	{
		ClassicalColumnSettings s = LightSettings (1);
		s.entablature = true;
		s.doricCornice = cornice;
		SCOPED_TRACE (cornice);
		const std::string difference = ProfileToleranceDifference (GrammarProfile (grammar, s), HandCodedProfile (s));
		if (cornice) EXPECT_NE (difference, "");
		else EXPECT_EQ (difference, "");
	}
}

// Les membres hors module de la base suivent ses membres du module, au-dessus de
// l'ancrage shaftFoot, et ouvrent la zone du fût (BASE-2 dans SHAFT-1).
TEST (TEST_cgarchi_classical_grammar_column, the_members_outside_the_module_open_the_shaft_zone)
{
	int ordersWithOutside = 0;
	for (int o = 0; o < cl::kOrderCount; ++o)
	{
		const cl::OrderData &order = OrderOf (o);
		SCOPED_TRACE (order.key);
		const ClassicalColumnSettings s = LightSettings (o);
		g::Derivation details;
		const cl::ColumnProfile profile = GrammarProfile (g::VignoleColumnGrammar (), s, &details);
		const cl::Block &base = *order.FindBlock ("base");
		std::vector<std::string> inside, outside;
		for (auto it = base.members.rbegin (); it != base.members.rend (); ++it)
			(base.IsOutsideModule (*it) ? outside : inside).push_back (it->name);
		std::vector<std::string> expected = inside;
		expected.insert (expected.end (), outside.begin (), outside.end ());
		std::vector<const cl::ProfileMember *> derived;
		for (const cl::ProfileMember &m : profile.members)
			if (m.block == "base") derived.push_back (&m);
		ASSERT_EQ (derived.size (), expected.size ());
		for (std::size_t i = 0; i < expected.size (); ++i) EXPECT_EQ (derived[i]->name, expected[i]) << i;

		const std::optional<double> &anchor = details.anchors[static_cast<std::size_t> (g::Anchor::ShaftFoot)];
		ASSERT_TRUE (anchor.has_value ());
		const std::size_t steps = static_cast<std::size_t> (std::count_if (details.trace.begin (), details.trace.end (), [] (const g::DerivationStep &step) {
			return step.rule == "MEM-1" && step.address.rfind ("Column/4/0/", 0) == 0;
		}));
		EXPECT_EQ (steps, outside.size ());
		if (outside.empty ())
		{
			EXPECT_TRUE (SameBits (derived.back ()->y1, *anchor));
			continue;
		}
		++ordersWithOutside;
		const cl::ProfileMember &first = *derived[inside.size ()];
		EXPECT_TRUE (SameBits (first.y0, *anchor));
		EXPECT_NEAR (derived.back ()->y1, profile.shaft.foot, 1e-12 * profile.height);
		EXPECT_LT (*anchor, profile.shaft.foot);
	}
	EXPECT_EQ (ordersWithOutside, 3);

	// Discrimination par ordre. BASE-1 en "all" : les membres hors module passent sous
	// l'ancrage ; identique sans hors module (toscan, dorique), différent sinon. BASE-2 en
	// "all" double la base de tous les ordres.
	json base1All = EmbeddedGrammar ();
	base1All["rules"][1]["members"] = "all";
	json base2All = EmbeddedGrammar ();
	base2All["rules"][3]["members"] = "all";
	const g::Grammar grammar1 = MustLoad (base1All), grammar2 = MustLoad (base2All);
	for (int o = 0; o < cl::kOrderCount; ++o)
	{
		SCOPED_TRACE (OrderOf (o).key);
		const ClassicalColumnSettings s = LightSettings (o);
		const std::string d1 = ProfileToleranceDifference (GrammarProfile (grammar1, s), HandCodedProfile (s));
		const std::string d2 = ProfileToleranceDifference (GrammarProfile (grammar2, s), HandCodedProfile (s));
		if (HasOutsideModule (OrderOf (o))) EXPECT_NE (d1, "");
		else EXPECT_EQ (d1, "");
		EXPECT_NE (d2, "");
	}
}

TEST (TEST_cgarchi_classical_grammar_column, the_plan_conflicts_of_the_grammar_are_those_of_the_hand_coded_builder)
{
	std::set<std::string> junctions;
	std::size_t total = 0;
	for (int o = 0; o < cl::kOrderCount; ++o)
		for (int bits = 0; bits < 8; ++bits)
			for (int cornice = 0; cornice < (o == 1 ? 2 : 1); ++cornice)
			{
				ClassicalColumnSettings s;
				s.order = o;
				s.pedestal = (bits & 1) != 0;
				s.entablature = (bits & 2) != 0;
				s.envelope = (bits & 4) != 0;
				s.doricCornice = cornice;
				SCOPED_TRACE (Describe (s));
				const std::vector<cl::PlanConflict> expected = cl::FindPlanConflicts (HandCodedProfile (s));
				std::vector<cl::PlanConflict> actual;
				cgarchi::BuildClassicalColumnMeshFromGrammar (g::VignoleColumnGrammar (), s, nullptr, &actual);
				ASSERT_EQ (actual.size (), expected.size ());
				for (std::size_t i = 0; i < actual.size (); ++i)
				{
					EXPECT_EQ (actual[i].vertex, expected[i].vertex);
					EXPECT_EQ (actual[i].lower, expected[i].lower);
					EXPECT_EQ (actual[i].upper, expected[i].upper);
					EXPECT_TRUE (SameBits (actual[i].y, expected[i].y));
					ASSERT_EQ (actual[i].angles.size (), expected[i].angles.size ());
					for (std::size_t k = 0; k < actual[i].angles.size (); ++k)
						EXPECT_TRUE (SameBits (actual[i].angles[k], expected[i].angles[k]));
					junctions.insert (OrderOf (o).key + " : " + actual[i].lower + " | " + actual[i].upper);
				}
				total += actual.size ();
			}
	// Les trois jonctions croisées connues (classical_orders_implementation.md, E4).
	EXPECT_EQ (junctions.size (), 3u) << [&] {
		std::string all;
		for (const std::string &j : junctions) all += j + "\n";
		return all;
	} ();
	EXPECT_GT (total, 0u);
}

// ===========================================================================
//  G3 — Clôture complète
// ===========================================================================

// Matrice de G2 × volutes {0,1} × capitalOrnaments {none, light, heavy}, à (48, 6).
TEST (TEST_cgarchi_classical_grammar_column, the_close_terminals_build_the_meshes_of_the_hand_coded_builder)
{
	std::size_t meshes = 0;
	for (ClassicalColumnSettings s : ProfileMatrix ())
		for (int ornaments = 0; ornaments < cgarchi::kCapitalOrnamentsCount; ++ornaments)
		{
			s.capitalOrnaments = ornaments;
			SCOPED_TRACE (Describe (s));
			const std::unique_ptr<Mesh> actual = GrammarMesh (g::VignoleColumnGrammar (), s);
			const std::unique_ptr<Mesh> expected = HandCodedMesh (s);
			ASSERT_TRUE (actual && expected);
			EXPECT_EQ (MeshToleranceDifference (*actual, *expected), "");
			std::string why;
			EXPECT_TRUE (SameMesh (*actual, *expected, why)) << why;
			++meshes;
		}
	EXPECT_EQ (meshes, 256u * 3u);
}

TEST (TEST_cgarchi_classical_grammar_column, the_corinthian_ornament_is_closed_only_when_volutes_and_detail_allow)
{
	for (int o = 0; o < cl::kOrderCount; ++o)
	{
		SCOPED_TRACE (OrderOf (o).key);
		ClassicalColumnSettings s = LightSettings (o);
		s.volutes = true;
		s.capitalOrnaments = 0;
		const unsigned withoutOrnament = GrammarMesh (g::VignoleColumnGrammar (), s)->GetNFaces ();
		unsigned previous = withoutOrnament;
		for (int ornaments = 1; ornaments < cgarchi::kCapitalOrnamentsCount; ++ornaments)
		{
			s.capitalOrnaments = ornaments;
			const unsigned faces = GrammarMesh (g::VignoleColumnGrammar (), s)->GetNFaces ();
			if (o == static_cast<int> (cl::Order::Corinthian))
			{
				EXPECT_GT (faces, previous) << ornaments;
				previous = faces;
			}
			else
				EXPECT_EQ (faces, withoutOrnament) << ornaments;
		}
	}
	// Volutes décochées : le corinthien n'est rendu que par sa corbeille, à tout niveau.
	ClassicalColumnSettings c = LightSettings (static_cast<int> (cl::Order::Corinthian));
	c.volutes = false;
	c.capitalOrnaments = 0;
	const unsigned bare = GrammarMesh (g::VignoleColumnGrammar (), c)->GetNFaces ();
	for (int ornaments = 1; ornaments < cgarchi::kCapitalOrnamentsCount; ++ornaments)
	{
		c.capitalOrnaments = ornaments;
		EXPECT_EQ (GrammarMesh (g::VignoleColumnGrammar (), c)->GetNFaces (), bare) << ornaments;
	}
}

// I2. Les terminaux de clôture n'ont pas de garde silencieuse : appelés sans
// leurs données, ils lèvent ; c'est la grammaire qui décide de les appeler.
TEST (TEST_cgarchi_classical_grammar_column, close_terminals_without_their_data_throw_and_the_grammar_decides)
{
	const g::Grammar &embedded = g::VignoleColumnGrammar ();
	ASSERT_EQ (embedded.close.size (), 3u);
	const auto throwsWith = [] (const g::Grammar &grammar, const ClassicalColumnSettings &s, const std::string &needle) {
		try
		{
			cgarchi::BuildClassicalColumnMeshFromGrammar (grammar, s);
		}
		catch (const std::invalid_argument &e)
		{
			return std::string (e.what ()).find (needle) != std::string::npos;
		}
		return false;
	};

	// Grammaires construites à la main : le chargement refuserait ces gardes.
	g::Grammar volutesUnguarded = embedded;
	volutesUnguarded.close[1].when.reset ();
	ClassicalColumnSettings tuscan = LightSettings (0);
	tuscan.volutes = true;
	EXPECT_TRUE (throwsWith (volutesUnguarded, tuscan, "ionic.volutes : ordre sans donnees de volute"));

	g::Grammar ornamentUnguarded = embedded;
	ornamentUnguarded.close[2].when.reset ();
	EXPECT_TRUE (throwsWith (ornamentUnguarded, tuscan, "corinthian.ornament : ordre corinthien requis"));
	ClassicalColumnSettings corinthian = LightSettings (3);
	corinthian.capitalOrnaments = 0;
	EXPECT_TRUE (throwsWith (ornamentUnguarded, corinthian, "corinthian.ornament : capitalOrnaments none"));

	// Sans `param volutes`, CLO-3 sculpte l'ornement volutes décochées : le
	// maillage change, la garde de la grammaire est donc la seule qui agit.
	g::Grammar withoutVolutes = embedded;
	ASSERT_TRUE (withoutVolutes.close[2].when.has_value ());
	std::vector<g::Guard> &terms = withoutVolutes.close[2].when->children;
	const std::size_t before = terms.size ();
	terms.erase (std::remove_if (terms.begin (), terms.end (), [] (const g::Guard &guard) {
		return guard.kind == g::GuardKind::Parameter && guard.parameter == g::Param::Volutes;
	}), terms.end ());
	ASSERT_EQ (terms.size (), before - 1);
	corinthian.capitalOrnaments = 1;
	corinthian.volutes = false;
	const std::unique_ptr<Mesh> reference = cgarchi::BuildClassicalColumnMeshFromGrammar (embedded, corinthian);
	const std::unique_ptr<Mesh> mutated = cgarchi::BuildClassicalColumnMeshFromGrammar (withoutVolutes, corinthian);
	ASSERT_TRUE (reference && mutated);
	EXPECT_GT (mutated->GetNFaces (), reference->GetNFaces ());

	// Au chargement, ces mêmes gardes retirées du texte sont refusées.
	json document = EmbeddedGrammar ();
	document["close"][1]["when"] = json {{"param", "volutes"}};
	ExpectRefused (document, "close[1]", "ionic.volutes is reachable for covered order 'toscan' without volute data");
	document = EmbeddedGrammar ();
	json &clo3 = document["close"][2]["when"]["all"];
	ASSERT_EQ (clo3.size (), 3u);
	clo3.erase (2);
	ExpectRefused (document, "close[2]", "corinthian.ornament is reachable with capitalOrnaments none");
	document = EmbeddedGrammar ();
	document["close"][2].erase ("when");
	ExpectRefused (document, "close[2]", "corinthian.ornament is reachable for covered order 'toscan'");
	document = EmbeddedGrammar ();
	document["close"][0]["when"] = json {{"param", "pedestal"}};
	ExpectRefused (document, "close[0].when", "the lathe close step must not be guarded");
	ExpectAccepted (EmbeddedGrammar ());
}

// I5. Ce que le chargement accepte, l'interprète le dérive : un terminal de profil
// s'appelle à la règle ou en ligne avec le même résultat ; hors de son contexte
// (profile.member sans split_from_data), il est refusé au chargement.
TEST (TEST_cgarchi_classical_grammar_column, profile_terminals_accepted_by_the_reader_are_derived_by_the_interpreter)
{
	const json embedded = EmbeddedGrammar ();
	ASSERT_EQ (embedded["rules"][2]["id"], "SHAFT-1");
	ASSERT_EQ (embedded["rules"][7]["id"], "MEM-1");

	json shaftRule = embedded;
	shaftRule["rules"][2]["children"][1] = Symbol ("Shaft");
	shaftRule["rules"].push_back (json {{"id", "SHAFT-2"}, {"lhs", "Shaft"}, {"op", "insert"}, {"terminal", "profile.shaft"}});
	json inlineMember = embedded;
	inlineMember["rules"][7] = json {{"id", "MEM-1"}, {"lhs", "Member"}, {"op", "stack_z"},
	                                 {"children", json::array ({json {{"insert", "profile.member"}}})}};

	for (const json *variant : {&shaftRule, &inlineMember})
	{
		const Loaded loaded = Load (*variant);
		ASSERT_TRUE (loaded.grammar.has_value ()) << cgarchi::GothicBuildReportToJson (loaded.report);
		for (int o = 0; o < cl::kOrderCount; ++o)
		{
			const cl::OrderData &order = OrderOf (o);
			SCOPED_TRACE (order.key);
			cl::ColumnOptions options;
			options.order = order.order;
			options.entablature = true;
			EXPECT_EQ (ProfileBitDifference (g::DeriveColumnProfile (*loaded.grammar, order, options),
			                                 g::DeriveColumnProfile (g::VignoleColumnGrammar (), order, options)), "");
		}
	}

	json memberOutsideSplit = embedded;
	memberOutsideSplit["rules"][0]["children"].insert (memberOutsideSplit["rules"][0]["children"].begin (),
	                                                   json {{"insert", "profile.member"}});
	ExpectRefused (memberOutsideSplit, "rules[0].children[0].insert", "profile.member requires an enclosing split_from_data");
	json memberRuleOutsideSplit = embedded;
	memberRuleOutsideSplit["rules"][0]["children"].push_back (Symbol ("Member"));
	ExpectRefused (memberRuleOutsideSplit, "rules[7].terminal", "profile.member requires an enclosing split_from_data");
	json shaftWithoutFoot = shaftRule;
	shaftWithoutFoot["rules"][0]["children"].erase (3);
	ASSERT_EQ (embedded["rules"][0]["children"][3]["mark"], "shaftFoot");
	ExpectRefused (shaftWithoutFoot, "rules[8].terminal", "profile.shaft requires an earlier unguarded mark shaftFoot");
}

// ===========================================================================
//  G4 — Ancrages et empreintes gelées
// ===========================================================================

// Chaque ancrage sauf shaftFoot, fois LatheScale, est la cote homonyme de l'oracle, au
// bit (un produit seul) ; la cote publique shaftFoot est ShaftZone::foot fois l'échelle.
TEST (TEST_cgarchi_classical_grammar_column, the_derivation_anchors_are_the_column_levels)
{
	const auto anchorOf = [] (const g::Derivation &d, g::Anchor a) { return d.anchors[static_cast<std::size_t> (a)]; };
	for (int o = 0; o < cl::kOrderCount; ++o)
		for (int bits = 0; bits < 4; ++bits)
			for (float module : {1.f, 7.3f})
			{
				const cl::OrderData &order = OrderOf (o);
				ClassicalColumnSettings s = LightSettings (o);
				s.pedestal = (bits & 1) != 0;
				s.entablature = (bits & 2) != 0;
				s.module = module;
				SCOPED_TRACE (Describe (s));
				const cgarchi::ClassicalColumnLevels oracle = HandCodedLevels (s);
				ExpectSameLevelsBits (cgarchi::ComputeClassicalColumnLevels (s), oracle);

				g::Derivation d;
				const cgarchi::ClassicalColumnLevels levels =
				    cgarchi::ComputeClassicalColumnLevelsFromGrammar (g::VignoleColumnGrammar (), s, &d);
				ExpectSameLevelsBits (levels, oracle);
				const double scale = cl::detail::LatheScale (order, s);
				const cl::ColumnProfile profile = HandCodedProfile (s);

				ASSERT_EQ (anchorOf (d, g::Anchor::PedestalTop).has_value (), s.pedestal);
				if (s.pedestal) EXPECT_TRUE (SameBits (*anchorOf (d, g::Anchor::PedestalTop) * scale, *oracle.pedestalTop));
				ASSERT_TRUE (anchorOf (d, g::Anchor::ShaftTop) && anchorOf (d, g::Anchor::CapitalBottom) && anchorOf (d, g::Anchor::CapitalTop));
				EXPECT_TRUE (SameBits (*anchorOf (d, g::Anchor::ShaftTop) * scale, oracle.shaftTop));
				EXPECT_TRUE (SameBits (*anchorOf (d, g::Anchor::CapitalBottom) * scale, oracle.capitalBottom));
				EXPECT_TRUE (SameBits (*anchorOf (d, g::Anchor::CapitalTop) * scale, oracle.capitalTop));
				ASSERT_EQ (anchorOf (d, g::Anchor::EntablatureFoot).has_value (), s.entablature);
				if (s.entablature) EXPECT_TRUE (SameBits (*anchorOf (d, g::Anchor::EntablatureFoot) * scale, *oracle.entablatureFoot));

				EXPECT_TRUE (SameBits (levels.shaftFoot, profile.shaft.foot * scale));
				EXPECT_TRUE (SameBits (levels.foot, profile.vertices.front ().y * scale));
				ASSERT_TRUE (anchorOf (d, g::Anchor::ShaftFoot).has_value ());
				const double anchorFoot = *anchorOf (d, g::Anchor::ShaftFoot) * scale;
				if (HasOutsideModule (order)) EXPECT_LT (anchorFoot, levels.shaftFoot);
				else EXPECT_TRUE (SameBits (anchorFoot, levels.shaftFoot));
			}

	// Cas négatif : `mark capitalTop` après Entablature. L'ancrage diffère de la cote quand
	// l'entablement est coché, et reste égal sans lui.
	json late = EmbeddedGrammar ();
	json &children = late["rules"][0]["children"];
	ASSERT_EQ (children[9]["mark"], "capitalTop");
	const json mark = children[9];
	children.erase (9);
	children.push_back (mark);
	const g::Grammar grammar = MustLoad (late);
	for (int o = 0; o < cl::kOrderCount; ++o)
		for (int entablature = 0; entablature < 2; ++entablature)
		{
			ClassicalColumnSettings s = LightSettings (o);
			s.entablature = entablature != 0;
			SCOPED_TRACE (Describe (s));
			const double capitalTop = cgarchi::ComputeClassicalColumnLevelsFromGrammar (grammar, s).capitalTop;
			if (entablature) EXPECT_GT (capitalTop, HandCodedLevels (s).capitalTop);
			else EXPECT_TRUE (SameBits (capitalTop, HandCodedLevels (s).capitalTop));
		}
}

// B1. La cote publique shaftFoot est le pied du fût écrit par profile.shaft
// (ShaftZone::foot), au-dessus des membres hors module de la base. L'ancrage
// shaftFoot de la grammaire est la cote d'assemblage, sous ces membres : égale à
// la cote publique sans membre hors module (toscan, dorique), en dessous sinon.
TEST (TEST_cgarchi_classical_grammar_column, the_public_shaft_foot_is_the_shaft_zone_foot_not_the_assembly_anchor)
{
	for (int o = 0; o < cl::kOrderCount; ++o)
	{
		const cl::OrderData &order = OrderOf (o);
		SCOPED_TRACE (order.key);
		const ClassicalColumnSettings s = LightSettings (o);
		cl::ColumnProfile profile;
		ASSERT_TRUE (cgarchi::BuildClassicalColumnMesh (s, &profile));
		g::Derivation derivation;
		const cgarchi::ClassicalColumnLevels levels =
		    cgarchi::ComputeClassicalColumnLevelsFromGrammar (g::VignoleColumnGrammar (), s, &derivation);
		const double scale = cl::detail::LatheScale (order, s);
		const double publicFoot = profile.shaft.foot * scale;
		EXPECT_EQ (levels.shaftFoot, publicFoot);

		const auto &anchor = derivation.anchors[static_cast<std::size_t> (g::Anchor::ShaftFoot)];
		ASSERT_TRUE (anchor.has_value ());
		const double anchorFoot = *anchor * scale;
		if (HasOutsideModule (order))
			EXPECT_LT (anchorFoot, levels.shaftFoot);
		else
			EXPECT_EQ (anchorFoot, levels.shaftFoot);
	}
}

// Empreintes de la matrice de référence (§6.2) : cinq ordres × pédestal × entablement aux
// réglages par défaut (module 1, 48/6, volutes cochées, sans ornement), plus le corinthien
// orné Light et Heavy. Comptes, FNV-1a des indices de faces, boîte et volume sont
// portables ; FNV-1a des octets des sommets sous MSVC seulement (dernier bit, FMA).
// Égales sur la grammaire et sur l'oracle codé à la main. Références MSVC Release.
TEST (TEST_cgarchi_classical_grammar_column, the_fingerprints_of_the_column_matrix_are_frozen)
{
	struct Row
	{
		int order;
		bool pedestal, entablature;
		int capitalOrnaments;
		unsigned vertices, faces;
		std::uint64_t faceIndices, vertexBytes;
		float box[6];
		double volume;
	};
	static const Row kRows[] = {
		{0, false, false, 0, 3358, 6712, 0xc0290794366db1e9ull, 0x7001cbf4bf7d06c4ull, {-1.375f, -1.375f, 0.f, 1.375f, 1.375f, 14.f}, 44.244948832821507},
		{0, true, false, 0, 4030, 8056, 0x5a2f3af9f8253245ull, 0xf42a8a17541a1042ull, {-1.70833337f, -1.70833337f, 0.f, 1.70833337f, 1.70833337f, 18.6666679f}, 83.177073254301689},
		{0, false, true, 0, 4846, 9688, 0x6f794306d6982c01ull, 0x371a2beb94973020ull, {-2.29166675f, -2.29166675f, 0.f, 2.29166675f, 2.29166675f, 17.5f}, 66.887107408897549},
		{0, true, true, 0, 5518, 11032, 0x04af1b2b01f6619dull, 0x89f99e057a109372ull, {-2.29166675f, -2.29166675f, 0.f, 2.29166675f, 2.29166675f, 22.1666679f}, 105.81925742954981},
		{1, false, false, 0, 4034, 8064, 0x92269c04fed204b5ull, 0x55c95ddb69825300ull, {-1.41666675f, -1.41666675f, 0.f, 1.41666675f, 1.41666675f, 16.f}, 51.295813704420709},
		{1, true, false, 0, 5954, 11904, 0x0ca60f9713efc6e5ull, 0x1d7acecf704a06f0ull, {-1.91666675f, -1.91666675f, 0.f, 1.91666675f, 1.91666675f, 21.333334f}, 99.181317011220699},
		{1, false, true, 0, 5858, 11712, 0xafca736353d30245ull, 0x3af0827a7075ba26ull, {-2.83333349f, -2.83333349f, 0.f, 2.83333349f, 2.83333349f, 20.f}, 83.308997172237142},
		{1, true, true, 0, 7778, 15552, 0x2d1d37a7da6ec045ull, 0xfa73171413c0573eull, {-2.83333349f, -2.83333349f, 0.f, 2.83333349f, 2.83333349f, 25.333334f}, 131.19453804672193},
		{2, false, false, 0, 8546, 17080, 0x1f5e1c162b045a9aull, 0x98b35158adf03c8full, {-1.44444442f, -1.38888896f, 0.f, 1.44444442f, 1.38888896f, 18.f}, 62.906927780283361},
		{2, true, false, 0, 10898, 21784, 0x126974a1b4b2f969ull, 0xa4748de702e27c93ull, {-1.94444442f, -1.94444442f, 0.f, 1.94444442f, 1.94444442f, 24.f}, 113.71726220929371},
		{2, false, true, 0, 11514, 23016, 0x913e559ff35d7c56ull, 0x32fb59aa9584067bull, {-2.55555558f, -2.55555558f, 0.f, 2.55555558f, 2.55555558f, 22.5f}, 95.01594493503714},
		{2, true, true, 0, 13866, 27720, 0x20dda0c69fdc3ba4ull, 0x86750147c2b3cc2full, {-2.55555558f, -2.55555558f, 0.f, 2.55555558f, 2.55555558f, 28.5f}, 145.82627936404808},
		{3, false, false, 0, 6826, 13648, 0x6f420ea9442b5aadull, 0xbd00fc9ae9bed1f7ull, {-1.41666663f, -1.41666663f, 0.f, 1.41666663f, 1.41666663f, 20.f}, 65.726641230866946},
		{3, true, false, 0, 10186, 20368, 0x370a617d6dffd731ull, 0x188498022812ec16ull, {-1.83333337f, -1.83333337f, 0.f, 1.83333337f, 1.83333337f, 27.f}, 124.01872843166292},
		{3, false, true, 0, 11194, 22384, 0x627aab65b9b9649dull, 0x167374e1d26a5c32ull, {-2.94444442f, -2.94444442f, 0.f, 2.94444442f, 2.94444442f, 25.f}, 114.15936942449437},
		{3, true, true, 0, 14554, 29104, 0x38739ce8a5c5c631ull, 0x1240fc522747f2ceull, {-2.94444442f, -2.94444442f, 0.f, 2.94444442f, 2.94444442f, 32.f}, 172.45145432906205},
		{4, false, false, 0, 7162, 14320, 0x619fb20b8c111e2dull, 0x62bfc6bf71f20f63ull, {-1.41421354f, -1.41421354f, 0.f, 1.41421354f, 1.41421354f, 20.f}, 65.916156135073592},
		{4, true, false, 0, 10634, 21264, 0x562beb87bf4faa4dull, 0x56969b02bcf3c4b0ull, {-1.83333337f, -1.83333337f, 0.f, 1.83333337f, 1.83333337f, 27.f}, 124.31164089729847},
		{4, false, true, 0, 11922, 23840, 0xd37a9a0c4a59eaadull, 0xde0c574fe650cb87ull, {-2.83333325f, -2.83333325f, 0.f, 2.83333325f, 2.83333325f, 25.f}, 108.90524209271206},
		{4, true, true, 0, 15394, 30784, 0x1c15b98039721b85ull, 0x333f5086b6f04101ull, {-2.83333325f, -2.83333325f, 0.f, 2.83333325f, 2.83333325f, 32.f}, 167.30072685493809},
		{3, false, false, 1, 46602, 92880, 0xe0093ad0c70aab19ull, 0xb99e0f74796135ebull, {-1.49659371f, -1.49659371f, 0.f, 1.49659371f, 1.49659371f, 20.f}, 66.366931700765861},
		{3, false, false, 2, 171898, 343472, 0x70a67066b4f44267ull, 0xef913a01fa55fbbbull, {-1.49978721f, -1.49978721f, 0.f, 1.49978721f, 1.49978721f, 20.f}, 66.366881325534479},
	};
	ASSERT_EQ (sizeof kRows / sizeof kRows[0], 22u);
	for (const Row &row : kRows)
	{
		ClassicalColumnSettings s;
		s.order = row.order;
		s.pedestal = row.pedestal;
		s.entablature = row.entablature;
		s.capitalOrnaments = row.capitalOrnaments;
		SCOPED_TRACE (Describe (s));
		const std::unique_ptr<Mesh> grammarMesh = GrammarMesh (g::VignoleColumnGrammar (), s);
		const std::unique_ptr<Mesh> handMesh = HandCodedMesh (s);
		for (const Mesh *mesh : {grammarMesh.get (), handMesh.get ()})
		{
			SCOPED_TRACE (mesh == grammarMesh.get () ? "grammaire" : "oracle");
			const Fingerprint f = FingerprintOf (*mesh);
			EXPECT_EQ (f.vertices, row.vertices);
			EXPECT_EQ (f.faces, row.faces);
			EXPECT_EQ (f.faceIndices, row.faceIndices);
#if defined (_MSC_VER)
			EXPECT_EQ (f.vertexBytes, row.vertexBytes);
#endif
			const double tolerance = 4.0 * FLT_EPSILON * std::max (1.0, MaxAbsCoordinate (*mesh));
			for (int k = 0; k < 6; ++k)
				EXPECT_NEAR (f.box[k], row.box[k], tolerance) << k;
			EXPECT_NEAR (f.volume, row.volume, 1e-6 * std::fabs (row.volume));
		}
	}
}

// ===========================================================================
//  G5 — Bascule
// ===========================================================================

// Les quatre points d'entrée publics égalent, au bit, la dérivation de la grammaire
// embarquée ; une grammaire mutée passée à DeriveColumnProfile en diffère. Cette égalité ne
// distingue pas l'interprète de la séquence codée à la main, égale au bit à la grammaire :
// le passage par l'interprète est vérifié par
// the_public_profile_builders_run_the_embedded_grammar_interpreter pour les deux profils ;
// pour le maillage et les cotes, aucune observation publique ne le distingue
// (debt_cgarchi.md §2.23).
TEST (TEST_cgarchi_classical_grammar_column, the_public_entry_points_equal_the_embedded_grammar_derivation)
{
	const g::Grammar &embedded = g::VignoleColumnGrammar ();
	for (int o = 0; o < cl::kOrderCount; ++o)
		for (int bits = 0; bits < 8; ++bits)
		{
			const cl::OrderData &order = OrderOf (o);
			ClassicalColumnSettings s = LightSettings (o);
			s.pedestal = (bits & 1) != 0;
			s.entablature = (bits & 2) != 0;
			s.doricCornice = (bits & 4) != 0;
			SCOPED_TRACE (Describe (s));
			const cl::ColumnOptions options = OptionsOf (s);
			EXPECT_EQ (ProfileBitDifference (cl::BuildColumnProfile (order, options), g::DeriveColumnProfile (embedded, order, options)), "");
			std::string why;
			EXPECT_TRUE (SameMesh (*cgarchi::BuildClassicalColumnMesh (s), *GrammarMesh (embedded, s), why)) << why;
			ExpectSameLevelsBits (cgarchi::ComputeClassicalColumnLevels (s), cgarchi::ComputeClassicalColumnLevelsFromGrammar (embedded, s));
			const std::vector<cl::BandOverride> overrides = (bits & 1) ? cl::OrnamentBackOverrides (order) : std::vector<cl::BandOverride> {};
			EXPECT_EQ (ProfileBitDifference (cl::BuildEntablatureProfile (order, options, overrides),
			                                 g::DeriveColumnProfile (embedded, order, options, nullptr, "Entablature", &overrides)), "");
		}

	// Corniche dorique inversée : la grammaire mutée ne suit plus le constructeur public.
	json inverted = EmbeddedGrammar ();
	inverted["rules"][6]["cases"][0]["when"]["all"][1] = json {{"eq", json::array ({"doricCornice", "dentils"})}};
	const g::Grammar mutated = MustLoad (inverted);
	for (int cornice = 0; cornice < 2; ++cornice)
	{
		ClassicalColumnSettings s = LightSettings (1);
		s.entablature = true;
		s.doricCornice = cornice;
		SCOPED_TRACE (cornice);
		EXPECT_NE (ProfileToleranceDifference (g::DeriveColumnProfile (mutated, OrderOf (1), OptionsOf (s)),
		                                       cl::BuildColumnProfile (OrderOf (1), OptionsOf (s))), "");
	}
}

// BuildColumnProfile et BuildEntablatureProfile passent par l'interprète. Sur des données
// d'ordre privées d'un bloc, l'erreur porte la localisation « <grammaire>/<règle> @ <adresse> »
// que seul DeriveColumnProfile écrit (la séquence codée à la main lève le seul message de
// RequireBlock). Privé de sa corniche à mutules, le dorique à mutules prend le cas suivant du
// select COR-1, la corniche à denticules, là où la séquence codée à la main lève.
TEST (TEST_cgarchi_classical_grammar_column, the_public_profile_builders_run_the_embedded_grammar_interpreter)
{
	const g::Grammar &embedded = g::VignoleColumnGrammar ();
	const auto without = [] (const cl::OrderData &order, const std::string &key) {
		cl::OrderData out = order;
		out.blocks.erase (std::remove_if (out.blocks.begin (), out.blocks.end (), [&] (const cl::Block &b) { return b.key == key; }),
		                  out.blocks.end ());
		EXPECT_EQ (out.blocks.size () + 1, order.blocks.size ()) << order.key << "/" << key;
		return out;
	};
	const auto errorOf = [] (const auto &build) -> std::string {
		try
		{
			build ();
		}
		catch (const std::invalid_argument &e)
		{
			return e.what ();
		}
		return {};
	};
	const std::string grammarName = embedded.name;

	for (int o = 0; o < cl::kOrderCount; ++o)
	{
		ClassicalColumnSettings s = LightSettings (o);
		s.entablature = true;
		SCOPED_TRACE (Describe (s));
		const cl::ColumnOptions options = OptionsOf (s);

		// COL-1 : le chapiteau est son enfant 8.
		const cl::OrderData noCapital = without (OrderOf (o), "chapiteau");
		EXPECT_EQ (errorOf ([&] { cl::BuildColumnProfile (noCapital, options); }),
		           grammarName + "/COL-1 @ Column : " + grammarName + "/BLOCK-1 @ Column/8 : bloc absent : " + noCapital.key +
		               "/chapiteau");

		// ENT-1 : la frise est son enfant 2.
		const cl::OrderData noFrieze = without (OrderOf (o), "frise");
		EXPECT_EQ (errorOf ([&] { cl::BuildEntablatureProfile (noFrieze, options); }),
		           grammarName + "/ENT-1 @ Entablature : " + grammarName + "/BLOCK-1 @ Entablature/2 : bloc absent : " +
		               noFrieze.key + "/frise");
	}

	ClassicalColumnSettings mutules = LightSettings (1);
	mutules.entablature = true;
	mutules.doricCornice = 1;
	ClassicalColumnSettings dentils = mutules;
	dentils.doricCornice = 0;
	const cl::OrderData noMutules = without (OrderOf (1), "corniche_mutules");
	ASSERT_EQ (OptionsOf (mutules).doricCornice, cl::DoricCornice::Mutules);

	ASSERT_EQ (errorOf ([&] { cl::BuildColumnProfile (noMutules, OptionsOf (mutules)); }), "");
	EXPECT_EQ (ProfileBitDifference (cl::BuildColumnProfile (noMutules, OptionsOf (mutules)),
	                                 cl::BuildColumnProfile (OrderOf (1), OptionsOf (dentils))), "");

	ASSERT_EQ (errorOf ([&] { cl::BuildEntablatureProfile (noMutules, OptionsOf (mutules)); }), "");
	EXPECT_EQ (ProfileBitDifference (cl::BuildEntablatureProfile (noMutules, OptionsOf (mutules)),
	                                 cl::BuildEntablatureProfile (OrderOf (1), OptionsOf (dentils))), "");
}

// Jusqu'au retrait de l'oracle (G7) : la séquence codée à la main égale la grammaire, pour
// la colonne et pour l'entablement filé (assembleur sans bande ionique, surcharges de
// saillie).
TEST (TEST_cgarchi_classical_grammar_column, the_hand_coded_oracle_still_equals_the_grammar)
{
	for (int o = 0; o < cl::kOrderCount; ++o)
		for (int bits = 0; bits < 16; ++bits)
		{
			const cl::OrderData &order = OrderOf (o);
			ClassicalColumnSettings s;
			s.order = o;
			s.pedestal = (bits & 1) != 0;
			s.entablature = (bits & 2) != 0;
			s.doricCornice = (bits & 4) != 0;
			s.volutes = (bits & 8) != 0;
			SCOPED_TRACE (Describe (s));
			const cl::ColumnOptions options = OptionsOf (s);
			EXPECT_EQ (ProfileBitDifference (cl::BuildColumnProfile (order, options), HandCodedProfile (s)), "");

			for (int withOverrides = 0; withOverrides < 2; ++withOverrides)
			{
				SCOPED_TRACE (withOverrides);
				const std::vector<cl::BandOverride> overrides =
				    withOverrides ? cl::OrnamentBackOverrides (order) : std::vector<cl::BandOverride> {};
				cl::ColumnProfile expected;
				cl::detail::ProfileAssembler assembler (expected, options, std::nullopt, &overrides);
				cl::detail::AppendEntablature (assembler, order, options);
				expected.height = assembler.Y ();
				EXPECT_EQ (ProfileBitDifference (cl::BuildEntablatureProfile (order, options, overrides), expected), "");
			}
		}
}
