// Tholos, jalon H0 : mesures des reserves R-T1, R-T2 et R-T3
// (src/cgarchi/docs/tholos_grammar_feasibility.md, paragraphes 5 et 8).
//
//   R-T1 : colonne ionique de Vignole a l'elancement 55/49 (float), d = 1 :
//          haut a 10 d et chapiteau de d/3, a 1e-6 d pres ; ecart signe imprime.
//   R-T2 : entablement ionique de Vitruve (BuildEntablatureProfile) : hauteurs
//          de l'architrave, de la frise et de la corniche, brutes et x 13/17
//          (1/2, 3/8, 13/42 ; total 199/168 d, a 1e-9 pres).
//   R-T3 : BuildClassicalColumnMesh appele depuis un terminal d'une autre
//          derivation en cours (bibliotheque de test `h0`) : maillage egal en
//          valeur a un appel isole (-0 et +0 confondus), limites de la
//          derivation englobante non consommees par la derivation imbriquee et
//          toujours appliquees a ses propres executions et faces, contexte
//          englobant intact.
//
// Les valeurs mesurees sont imprimees (std::cout) et enregistrees
// (RecordProperty), a 17 chiffres significatifs.

#include <gtest/gtest.h>

#include <algorithm>
#include <any>
#include <cstddef>
#include <cstdio>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include <cgarchi/classical_acanthus.h>
#include <cgarchi/classical_column_detail.h>
#include <cgarchi/classical_orders.h>
#include <cgarchi/classical_profile.h>
#include <cgarchi/parameterized_classical.h>
#include <cgarchi/shape_grammar_core.h>
#include <cgarchi/shape_grammar_core_language.h>
#include <cgarchi/shape_grammar_core_library.h>
#include "../src/cgmesh/mesh.h"

using cgarchi::ClassicalColumnSettings;
namespace cl = cgarchi::classical;
namespace sg = cgarchi::shape_grammar;

namespace
{

std::string Real (double x)
{
	char buffer[64];
	std::snprintf (buffer, sizeof buffer, "%.*g", std::numeric_limits<double>::max_digits10, x);
	return buffer;
}

// Imprime et enregistre une mesure nommee.
void Report (const std::string &name, double value)
{
	std::cout << "[ H0 ] " << name << " = " << Real (value) << "\n";
	::testing::Test::RecordProperty (name, Real (value));
}

void Report (const std::string &name, const std::string &value)
{
	std::cout << "[ H0 ] " << name << " = " << value << "\n";
	::testing::Test::RecordProperty (name, value);
}

// Colonne ionique de Vignole, d = 1 (module 0,5), elancement 55/49 lu en float
// comme ClassicalColumnSettings le porte.
ClassicalColumnSettings TholosIonicColumn ()
{
	ClassicalColumnSettings s;
	s.source = static_cast<int> (cl::OrderSource::Vignole);
	s.order = static_cast<int> (cl::Order::Ionic);
	s.module = 0.5f;
	s.slenderness = static_cast<float> (55.0 / 49.0);
	return s;
}

// Colonne corinthienne de Vignole a ornement Light : passe par le cache des
// poses de l'acanthe (classical_acanthus.cpp).
ClassicalColumnSettings CorinthianLightColumn ()
{
	ClassicalColumnSettings c;
	c.order = static_cast<int> (cl::Order::Corinthian);
	c.capitalOrnaments = static_cast<int> (cl::OrnamentDetail::Light);
	return c;
}

// Libelle lisible d'une colonne des tests R-T3.
std::string ColumnLabel (const ClassicalColumnSettings &s)
{
	return s.order == static_cast<int> (cl::Order::Corinthian) ? "corinthien Light" : "ionique Vignole";
}

// Cle de RecordProperty (attribut XML) : `label`, espaces remplaces par '_'.
std::string PropertyKey (std::string label)
{
	std::replace (label.begin (), label.end (), ' ', '_');
	return label;
}

// Premiere difference entre deux maillages (comptes, sommets egaux en valeur,
// -0 et +0 confondus, indices des faces), vide s'ils sont egaux.
std::string MeshDifference (const Mesh &a, const Mesh &b)
{
	if (a.GetNVertices () != b.GetNVertices ())
		return "sommets " + std::to_string (a.GetNVertices ()) + " / " + std::to_string (b.GetNVertices ());
	if (a.GetNFaces () != b.GetNFaces ())
		return "faces " + std::to_string (a.GetNFaces ()) + " / " + std::to_string (b.GetNFaces ());
	for (unsigned v = 0; v < a.GetNVertices (); ++v)
	{
		float p[3], q[3];
		a.GetVertex (v, p);
		b.GetVertex (v, q);
		for (int k = 0; k < 3; ++k)
			if (p[k] != q[k])
				return "sommet " + std::to_string (v) + " composante " + std::to_string (k);
	}
	for (unsigned f = 0; f < a.GetNFaces (); ++f)
	{
		if (a.GetFaceNVertices (f) != b.GetFaceNVertices (f))
			return "arite de la face " + std::to_string (f);
		for (int k = 0; k < a.GetFaceNVertices (f); ++k)
			if (a.GetFaceVertex (f, k) != b.GetFaceVertex (f, k))
				return "face " + std::to_string (f) + " indice " + std::to_string (k);
	}
	return "";
}

// Piece `part` du puits comparee en valeur a `reference`, -0 et +0 confondus :
// posee a la translation nulle, chaque coordonnee vaut float(double(v) + 0),
// egale a v en valeur (-0f devient +0f).
std::string PartDifference (const sg::MeshSink &sink, std::size_t part, const Mesh &reference)
{
	const sg::MeshPart &p = sink.Parts ().at (part);
	if (p.vertexCount != reference.GetNVertices ())
		return "sommets " + std::to_string (p.vertexCount) + " / " + std::to_string (reference.GetNVertices ());
	if (p.faceCount != reference.GetNFaces ())
		return "faces " + std::to_string (p.faceCount) + " / " + std::to_string (reference.GetNFaces ());
	for (unsigned v = 0; v < p.vertexCount; ++v)
	{
		float q[3];
		reference.GetVertex (v, q);
		for (int k = 0; k < 3; ++k)
			if (sink.Vertices ()[3 * (p.firstVertex + v) + k] != q[k])
				return "sommet " + std::to_string (v) + " composante " + std::to_string (k);
	}
	for (unsigned f = 0; f < p.faceCount; ++f)
		for (unsigned k = 0; k < 3; ++k)
			if (sink.Faces ()[3 * (p.firstFace + f) + k] != p.firstVertex + static_cast<unsigned> (reference.GetFaceVertex (f, k)))
				return "face " + std::to_string (f) + " indice " + std::to_string (k);
	return "";
}

// Contexte de la derivation englobante : compte des executions du terminal.
struct OuterContext
{
	int runs = 0;
};

// Bibliotheque `h0` : un terminal de pieces sans argument, `h0.colonne`, qui
// construit `settings` par BuildClassicalColumnMesh (derivation imbriquee de la
// grammaire colonne-cinq-ordres/v2) et emet le maillage comme une piece.
std::shared_ptr<const sg::LibraryRegistry> NestingLibrary (const ClassicalColumnSettings &settings)
{
	sg::TerminalDeclaration column;
	column.name = "colonne";
	column.pieces = [settings] (const sg::TerminalCall &call, sg::PieceOutput &out) {
		if (OuterContext **outer = std::any_cast<OuterContext *> (call.context))
			++(*outer)->runs;
		const std::unique_ptr<Mesh> mesh = cgarchi::BuildClassicalColumnMesh (settings);
		out.Piece (*mesh, {});
	};
	sg::LibraryDeclaration library;
	library.name = "h0";
	library.terminals.push_back (std::move (column));
	auto registry = std::make_shared<sg::LibraryRegistry> ();
	registry->Add (std::move (library));
	return registry;
}

// Trois colonnes, chacune derivee dans un terminal, toutes a la translation nulle.
const char *const kNestingGrammar = "grammar h0-imbrication/v2\n"
                                    "uses h0\n"
                                    "axiom A\n"
                                    "A --> {\n"
                                    "    for i in 0 .. 2 : h0.colonne\n"
                                    "}\n";

// Derive kNestingGrammar sur NestingLibrary (settings) avec `limits` et le
// contexte englobant `outer`. Rend "" sans faute, "<categorie>|<what>" pour une
// GrammarError, "exception|<what>" pour toute autre exception. Verifie qu'apres
// la derivation, faute ou non, le contexte pointe toujours vers `outer`.
std::string DeriveNested (const ClassicalColumnSettings &settings, const sg::DerivationLimits &limits, OuterContext &outer,
                          sg::MeshSink &sink)
{
	const auto grammar = sg::LoadGrammar (kNestingGrammar, "essai:h0-imbrication.grammar", NestingLibrary (settings));
	std::any context (&outer);
	std::string fault;
	try
	{
		sg::Derive (sg::Instantiate (grammar, {}), sink, context, limits);
	}
	catch (const sg::GrammarError &e)
	{
		fault = std::string (sg::CategoryId (e.Category ())) + "|" + e.what ();
	}
	catch (const std::exception &e)
	{
		fault = std::string ("exception|") + e.what ();
	}
	OuterContext *const *after = std::any_cast<OuterContext *> (&context);
	EXPECT_NE (after, nullptr);
	if (after)
		EXPECT_EQ (*after, &outer);
	return fault;
}

} // namespace

// ---------------------------------------------------------------------------
// R-T1
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_h0, rt1_vignole_ionic_column_at_slenderness_55_49_tops_at_ten_diameters)
{
	const ClassicalColumnSettings s = TholosIonicColumn ();
	const double d = 2.0 * static_cast<double> (s.module);
	ASSERT_EQ (d, 1.0);

	// Deux arrondis : l'echelle effective du tour (detail::LatheScale) face a
	// module / parties par module en double, et l'elancement en float
	// (ClassicalColumnSettings::slenderness).
	const cl::OrderData *order = cl::ClassicalOrders ().Find (cl::Order::Ionic);
	ASSERT_NE (order, nullptr);
	const double scaleFloat = cl::detail::LatheScale (*order, s);
	const double scaleExact = static_cast<double> (s.module) / order->partsPerModule;
	const double scaleRelativeError = scaleFloat / scaleExact - 1.0;
	Report ("rt1.parts_per_module", static_cast<double> (order->partsPerModule));
	Report ("rt1.scale_float", scaleFloat);
	Report ("rt1.scale_relative_error", scaleRelativeError);

	// Colonne de la source (elancement 1) : 9 d, fut de 49/6 d, a l'echelle float.
	ClassicalColumnSettings source = s;
	source.slenderness = 1.f;
	const cgarchi::ClassicalColumnLevels l1 = cgarchi::ComputeClassicalColumnLevels (source);
	Report ("rt1.source.top", l1.top);
	Report ("rt1.source.top_minus_9d", l1.top - 9.0 * d);
	Report ("rt1.source.capitalBottom", l1.capitalBottom);
	EXPECT_NEAR (l1.top, 9.0 * d * (1.0 + scaleRelativeError), 1e-12);
	EXPECT_NEAR (l1.capitalBottom, (0.5 + 49.0 / 6.0) * d * (1.0 + scaleRelativeError), 1e-12);

	const double slenderness = static_cast<double> (s.slenderness);
	const double slendernessError = slenderness - 55.0 / 49.0;
	// Seul le fut s'allonge (49/6 d a elancement 1).
	const double predictedFromSlenderness = slendernessError * 49.0 / 6.0 * d;
	const double predictedFromScale = 10.0 * d * scaleRelativeError;
	const double predicted = (10.0 * d + predictedFromSlenderness) * (1.0 + scaleRelativeError) - 10.0 * d;
	Report ("rt1.slenderness_float", slenderness);
	Report ("rt1.slenderness_float_minus_55_49", slendernessError);
	Report ("rt1.predicted_top_error_from_slenderness", predictedFromSlenderness);
	Report ("rt1.predicted_top_error_from_scale", predictedFromScale);
	Report ("rt1.predicted_top_error", predicted);

	const cgarchi::ClassicalColumnLevels l = cgarchi::ComputeClassicalColumnLevels (s);
	const double topError = l.top - 10.0 * d;
	const double capital = l.capitalTop - l.capitalBottom;
	const double capitalError = capital - d / 3.0;
	Report ("rt1.foot", l.foot);
	Report ("rt1.shaftFoot", l.shaftFoot);
	Report ("rt1.shaftTop", l.shaftTop);
	Report ("rt1.capitalBottom", l.capitalBottom);
	Report ("rt1.capitalTop", l.capitalTop);
	Report ("rt1.top", l.top);
	Report ("rt1.top_minus_10d", topError);
	Report ("rt1.capital_height", capital);
	Report ("rt1.capital_minus_d_over_3", capitalError);
	Report ("rt1.top_error_sign", topError < 0.0 ? "negatif" : topError > 0.0 ? "positif" : "nul");

	EXPECT_NEAR (l.top, 10.0 * d, 1e-6 * d);
	EXPECT_NEAR (capital, d / 3.0, 1e-6 * d);
	// L'ecart vient des deux arrondis float, et d'eux seuls.
	EXPECT_NEAR (topError, predicted, 1e-12);
	EXPECT_NEAR (capitalError, d / 3.0 * scaleRelativeError, 1e-12);
	EXPECT_EQ (l.capitalTop, l.top);   // sans entablement
}

// ---------------------------------------------------------------------------
// R-T2
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_h0, rt2_vitruve_ionic_entablature_scaled_13_17_is_199_168_d)
{
	const cl::OrderData *order = cl::ClassicalOrders (cl::OrderSource::Vitruve).Find (cl::Order::Ionic);
	ASSERT_NE (order, nullptr);
	const double partsPerD = 2.0 * order->partsPerModule;
	Report ("rt2.parts_per_D", partsPerD);

	cl::ColumnOptions options;
	options.order = cl::Order::Ionic;
	cl::ColumnProfile profile;
	std::string refusal;
	try
	{
		profile = cl::BuildEntablatureProfile (*order, options);
	}
	catch (const std::exception &e)
	{
		refusal = e.what ();
	}
	Report ("rt2.refusal", refusal.empty () ? "aucun" : refusal);
	ASSERT_EQ (refusal, "") << "BuildEntablatureProfile refuse Vitruve ionique";

	const auto blockHeight = [&] (const std::string &block) {
		double y0 = std::numeric_limits<double>::infinity (), y1 = -y0;
		for (const cl::ProfileMember &m : profile.members)
			if (m.block == block)
			{
				y0 = std::min (y0, m.y0);
				y1 = std::max (y1, m.y1);
			}
		return y1 - y0;
	};
	std::vector<std::string> blocks;
	for (const cl::ProfileMember &m : profile.members)
		if (blocks.empty () || blocks.back () != m.block)
			blocks.push_back (m.block);
	std::string sequence;
	for (const std::string &b : blocks)
		sequence += (sequence.empty () ? "" : " ") + b;
	Report ("rt2.blocks", sequence);
	ASSERT_EQ (sequence, "architrave frise corniche");

	const double scale = 13.0 / 17.0;
	struct Expected
	{
		const char *block;
		double      raw_D;      // hauteur brute en D
		double      scaled_d;   // x 13/17, en d
	};
	const Expected expected[] = {
		{"architrave", 17.0 / 26.0, 1.0 / 2.0},
		{"frise", 51.0 / 104.0, 3.0 / 8.0},
		{"corniche", 17.0 / 42.0, 13.0 / 42.0},
	};
	double sum = 0.0;
	for (const Expected &e : expected)
	{
		const double parts = blockHeight (e.block);
		const double raw = parts / partsPerD;
		sum += parts;
		Report (std::string ("rt2.") + e.block + ".parts", parts);
		Report (std::string ("rt2.") + e.block + ".raw_D", raw);
		Report (std::string ("rt2.") + e.block + ".scaled_d", raw * scale);
		Report (std::string ("rt2.") + e.block + ".scaled_minus_expected", raw * scale - e.scaled_d);
		EXPECT_NEAR (raw, e.raw_D, 1e-12) << e.block;
		EXPECT_NEAR (raw * scale, e.scaled_d, 1e-9) << e.block;
	}
	const double total = profile.height / partsPerD * scale;
	Report ("rt2.height_parts", profile.height);
	Report ("rt2.total_scaled_d", total);
	Report ("rt2.total_minus_199_168", total - 199.0 / 168.0);
	EXPECT_NEAR (profile.height, sum, 1e-9);
	EXPECT_NEAR (total, 199.0 / 168.0, 1e-9);
}

// ---------------------------------------------------------------------------
// R-T3
// ---------------------------------------------------------------------------

TEST (TEST_cgarchi_tholos_h0, rt3_successive_column_builds_are_equal)
{
	for (const ClassicalColumnSettings &s : {TholosIonicColumn (), CorinthianLightColumn ()})
	{
		SCOPED_TRACE (ColumnLabel (s));
		const std::unique_ptr<Mesh> a = cgarchi::BuildClassicalColumnMesh (s);
		const std::unique_ptr<Mesh> b = cgarchi::BuildClassicalColumnMesh (s);
		ASSERT_GT (a->GetNFaces (), 0u);
		EXPECT_EQ (MeshDifference (*a, *b), "");
	}
}

// Derivation de colonne dans un terminal d'une derivation en cours : chaque
// piece egale en valeur l'appel isole ; les limites de la derivation
// englobante (3 executions de terminaux, 4 developpements, faces de trois
// colonnes) ne comptent pas la derivation imbriquee ; le contexte englobant
// n'est vu que par le terminal englobant et reste lie a la derivation.
TEST (TEST_cgarchi_tholos_h0, rt3_a_column_derived_inside_a_terminal_equals_an_isolated_build)
{
	for (const ClassicalColumnSettings &s : {TholosIonicColumn (), CorinthianLightColumn ()})
	{
		SCOPED_TRACE (ColumnLabel (s));
		const std::unique_ptr<Mesh> reference = cgarchi::BuildClassicalColumnMesh (s);
		ASSERT_GT (reference->GetNFaces (), 0u);

		sg::DerivationLimits limits;
		limits.terminalRuns = 3;
		limits.developments = 4;   // axiome et trois iterations
		limits.faces = 3 * static_cast<std::size_t> (reference->GetNFaces ());
		OuterContext outer;
		sg::MeshSink sink;
		const std::string fault = DeriveNested (s, limits, outer, sink);
		Report ("rt3." + PropertyKey (ColumnLabel (s)) + ".fault", fault.empty () ? "aucune" : fault);
		Report ("rt3." + PropertyKey (ColumnLabel (s)) + ".faces_per_column", static_cast<double> (reference->GetNFaces ()));
		ASSERT_EQ (fault, "");
		EXPECT_EQ (outer.runs, 3);
		ASSERT_EQ (sink.Parts ().size (), 3u);
		for (std::size_t i = 0; i < 3; ++i)
			EXPECT_EQ (PartDifference (sink, i, *reference), "") << "piece " << i;

		// Apres la derivation englobante, un appel isole rend encore le meme maillage.
		EXPECT_EQ (MeshDifference (*cgarchi::BuildClassicalColumnMesh (s), *reference), "");
	}
}

// Les limites de la derivation englobante s'appliquent a ses propres
// executions et faces : une execution de moins, ou une face de moins que trois
// colonnes, est une faute de categorie limite ; le puits garde les pieces
// emises avant elle.
TEST (TEST_cgarchi_tholos_h0, rt3_the_outer_limits_still_bind_the_outer_derivation)
{
	const ClassicalColumnSettings s = TholosIonicColumn ();
	const std::unique_ptr<Mesh> reference = cgarchi::BuildClassicalColumnMesh (s);
	ASSERT_GT (reference->GetNFaces (), 0u);
	const std::size_t columnFaces = static_cast<std::size_t> (reference->GetNFaces ());

	{
		SCOPED_TRACE ("terminalRuns = 2");
		sg::DerivationLimits limits;
		limits.terminalRuns = 2;
		OuterContext outer;
		sg::MeshSink sink;
		const std::string fault = DeriveNested (s, limits, outer, sink);
		Report ("rt3.limit_runs.fault", fault.empty () ? "aucune" : fault);
		EXPECT_EQ (fault.rfind ("limite|", 0), 0u) << fault;
		EXPECT_EQ (outer.runs, 2);
		ASSERT_EQ (sink.Parts ().size (), 2u);
		for (std::size_t i = 0; i < 2; ++i)
			EXPECT_EQ (PartDifference (sink, i, *reference), "") << "piece " << i;
	}
	{
		SCOPED_TRACE ("faces = 3 N - 1");
		sg::DerivationLimits limits;
		limits.faces = 3 * columnFaces - 1;
		OuterContext outer;
		sg::MeshSink sink;
		const std::string fault = DeriveNested (s, limits, outer, sink);
		Report ("rt3.limit_faces.fault", fault.empty () ? "aucune" : fault);
		Report ("rt3.limit_faces.runs", static_cast<double> (outer.runs));
		Report ("rt3.limit_faces.parts", static_cast<double> (sink.Parts ().size ()));
		EXPECT_EQ (fault.rfind ("limite|", 0), 0u) << fault;
		EXPECT_EQ (outer.runs, 3);   // la troisieme execution a lieu, sa piece est refusee
		ASSERT_EQ (sink.Parts ().size (), 2u);
		EXPECT_EQ (sink.FaceCount (), 2 * columnFaces);
	}
}
