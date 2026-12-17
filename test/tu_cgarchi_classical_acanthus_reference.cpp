#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <cgarchi/classical_acanthus.h>
#include <cgarchi/classical_acanthus_detail.h>
#include <cgarchi/classical_orders.h>
#include <cgarchi/classical_profile.h>
#include <cgarchi/parameterized_classical.h>
#include "../src/cgmesh/mesh.h"

using namespace cgarchi;   // fichier de test de cgarchi seul
using namespace cgarchi::classical;

// Reference de l'ornement corinthien de la colonne par defaut (cgarchi-cli defaults --order corinthien, module 1,
// 48 segments radiaux), niveaux Light, Heavy et Sculpted (F, E, C, D et G de Heavy ; V et H plus fines, AC-102) : comptes par type de
// piece (CapitalPieceKind), et leur somme rapportee a la colonne construite par la grammaire. Toute modification de
// forme de l'ornement qui change un compte doit regenerer ces valeurs en le disant (acanthus_improvements.md, § 9).

namespace
{

constexpr int kKinds = 7;   // CapitalPieceKind, de LowerLeaf a Fleuron

struct KindCounts
{
	unsigned pieces = 0, faces = 0, vertices = 0;
	bool operator== (const KindCounts &o) const { return pieces == o.pieces && faces == o.faces && vertices == o.vertices; }
};

using CountsByKind = std::array<KindCounts, kKinds>;

const char *const kKindNames[kKinds] = {"F (LowerLeaf)", "E (MiddleLeaf)", "D (MinorLeaf)", "C (Cauliculus)",
                                        "V (Volute)",    "H (Helix)",      "G (Fleuron)"};

const OrderData &Corinthian ()
{
	return ClassicalOrders ().Get (Order::Corinthian);
}

ColumnProfile CorinthianProfile ()
{
	ColumnOptions options;
	options.order = Order::Corinthian;
	return BuildColumnProfile (Corinthian (), options);
}

CapitalOrnament MakeOrnament (OrnamentDetail level)
{
	AcanthusOptions options;
	options.detail = level;
	return BuildCorinthianOrnament (Corinthian (), CorinthianProfile (), options);
}

CountsByKind CountByKind (const CapitalOrnament &ornament)
{
	CountsByKind counts {};
	for (const CapitalPiece &p : ornament.pieces)
	{
		KindCounts &c = counts[static_cast<std::size_t> (p.kind)];
		++c.pieces;
		c.faces += p.faceEnd - p.faceBegin;
		c.vertices += p.vertexEnd - p.vertexBegin;
	}
	return counts;
}

KindCounts Total (const CountsByKind &counts)
{
	KindCounts t;
	for (const KindCounts &c : counts)
	{
		t.pieces += c.pieces;
		t.faces += c.faces;
		t.vertices += c.vertices;
	}
	return t;
}

const char *LevelName (OrnamentDetail level)
{
	switch (level)
	{
	case OrnamentDetail::None:
		return "None";
	case OrnamentDetail::Light:
		return "Light";
	case OrnamentDetail::Heavy:
		return "Heavy";
	case OrnamentDetail::Sculpted:
		return "Sculpted";
	}
	return "?";
}

// Premiere difference de valeur entre deux pieces (sommets float compares par ==, puis faces coin par coin, indices
// relatifs au premier sommet de la piece) ; vide si elles sont egales.
std::string PieceDifference (const Mesh &a, const CapitalPiece &p, const Mesh &b, const CapitalPiece &q)
{
	if (p.kind != q.kind || p.vertexEnd - p.vertexBegin != q.vertexEnd - q.vertexBegin || p.faceEnd - p.faceBegin != q.faceEnd - q.faceBegin)
		return "type ou comptes";
	const std::vector<float> &va = a.GetVertices (), &vb = b.GetVertices ();
	for (unsigned i = 0; i < 3 * (p.vertexEnd - p.vertexBegin); ++i)
		if (!(va[3 * p.vertexBegin + i] == vb[3 * q.vertexBegin + i]))
			return "coordonnee " + std::to_string (i);
	for (unsigned f = 0; f < p.faceEnd - p.faceBegin; ++f)
	{
		if (a.GetFaceNVertices (p.faceBegin + f) != b.GetFaceNVertices (q.faceBegin + f))
			return "arite de la face " + std::to_string (f);
		for (int k = 0; k < a.GetFaceNVertices (p.faceBegin + f); ++k)
			if (a.GetFaceVertex (p.faceBegin + f, static_cast<unsigned> (k)) - p.vertexBegin !=
			    b.GetFaceVertex (q.faceBegin + f, static_cast<unsigned> (k)) - q.vertexBegin)
				return "face " + std::to_string (f);
	}
	return {};
}

ClassicalColumnSettings ColumnSettings (OrnamentDetail level)
{
	ClassicalColumnSettings s;
	s.order = static_cast<int> (Order::Corinthian);
	s.capitalOrnaments = static_cast<int> (level);
	return s;
}

//                                       F                       E                       D
const CountsByKind kLight = {{{8, 14368, 7200}, {8, 15008, 7520}, {16, 20736, 10400},
                              //  C                  V                 H                 G
                              {8, 6912, 3472}, {8, 8768, 4416}, {8, 8592, 4328}, {4, 8144, 4088}}};
const CountsByKind kHeavy = {{{8, 82368, 41200}, {8, 87360, 43696}, {16, 48000, 24032},
                              {8, 29184, 14608}, {8, 32512, 16288}, {8, 31696, 15880}, {4, 25328, 12680}}};
const CountsByKind kSculpted = {{{8, 164768, 82400}, {8, 172064, 86048}, {16, 48000, 24032},
                                 {8, 29184, 14608}, {8, 59264, 29664}, {8, 57920, 28992}, {4, 25328, 12680}}};
// Colonne entiere (BuildClassicalColumnMesh, voie de la grammaire, celle de cgarchi-cli column) : faces, sommets.
constexpr unsigned kColumnNone[2] = {16408, 8206};

struct Statistics
{
	double min = 0.0, q1 = 0.0, median = 0.0, q3 = 0.0, max = 0.0;
};

// Duree (ms) de `runs` appels apres un appel de chauffe : quartiles par rang (q1 au rang runs / 4).
Statistics Time (const std::function<void ()> &f, int runs)
{
	f ();
	std::vector<double> ms;
	ms.reserve (static_cast<std::size_t> (runs));
	for (int i = 0; i < runs; ++i)
	{
		const auto t0 = std::chrono::steady_clock::now ();
		f ();
		ms.push_back (std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now () - t0).count ());
	}
	std::sort (ms.begin (), ms.end ());
	const std::size_t n = ms.size ();
	return {ms.front (), ms[n / 4], ms[n / 2], ms[(3 * n) / 4], ms.back ()};
}

} // namespace

// Comptes par type de piece, Light, Heavy et Sculpted, figes ; leur somme est l'ecart entre la colonne ornee et la
// colonne sans ornement de la grammaire (98 936, 352 856 et 572 936 faces). Controle negatif de l'instrument : les
// comptes Light ne sont ceux de Heavy pour aucun type de piece. Sculpted a les comptes de Heavy hors de F, E, V et H
// (registres AC-84, AC-102 et AC-120).
TEST (TEST_cgarchi_classical_acanthus_reference, the_counts_by_piece_kind_of_the_reference_ornament_are_frozen)
{
	const std::unique_ptr<Mesh> bare = BuildClassicalColumnMesh (ColumnSettings (OrnamentDetail::None));
	ASSERT_EQ (bare->GetNFaces (), kColumnNone[0]);
	ASSERT_EQ (bare->GetNVertices (), kColumnNone[1]);

	struct Case
	{
		OrnamentDetail level;
		const CountsByKind *expected;
		const CountsByKind *other;
		unsigned columnFaces, columnVertices;
	};
	const Case cases[] = {{OrnamentDetail::Light, &kLight, &kHeavy, 98936, 49630},
	                      {OrnamentDetail::Heavy, &kHeavy, &kLight, 352856, 176590},
	                      {OrnamentDetail::Sculpted, &kSculpted, &kLight, 572936, 286630}};
	for (const Case &c : cases)
	{
		SCOPED_TRACE (LevelName (c.level));
		const CapitalOrnament ornament = MakeOrnament (c.level);
		const CountsByKind counts = CountByKind (ornament);
		for (int k = 0; k < kKinds; ++k)
		{
			const KindCounts &got = counts[static_cast<std::size_t> (k)], &want = (*c.expected)[static_cast<std::size_t> (k)];
			EXPECT_EQ (got.pieces, want.pieces) << kKindNames[k];
			EXPECT_EQ (got.faces, want.faces) << kKindNames[k];
			EXPECT_EQ (got.vertices, want.vertices) << kKindNames[k];
			EXPECT_FALSE (got == (*c.other)[static_cast<std::size_t> (k)]) << kKindNames[k];
		}
		const KindCounts total = Total (counts);
		EXPECT_EQ (total.faces, ornament.mesh->GetNFaces ());
		EXPECT_EQ (total.vertices, ornament.mesh->GetNVertices ());

		const std::unique_ptr<Mesh> column = BuildClassicalColumnMesh (ColumnSettings (c.level));
		EXPECT_EQ (column->GetNFaces (), c.columnFaces);
		EXPECT_EQ (column->GetNVertices (), c.columnVertices);
		EXPECT_EQ (column->GetNFaces (), kColumnNone[0] + total.faces);
		EXPECT_EQ (column->GetNVertices (), kColumnNone[1] + total.vertices);
	}
}

// Registres AC-84, AC-102 et AC-120 : Sculpted rend les pieces D, C et G de Heavy, egales par valeur (sommets et faces,
// indices relatifs a la piece), dans le meme ordre ; F et E (gabarit olive complet, AC-120), V et H y sont plus fines
// (plus de faces que Heavy). Controle negatif du comparateur : les pieces affinees different de celles de Heavy.
TEST (TEST_cgarchi_classical_acanthus_reference, the_sculpted_level_keeps_the_d_c_g_pieces_and_refines_f_e_and_the_volutes)
{
	const CapitalOrnament a = MakeOrnament (OrnamentDetail::Sculpted);
	const CapitalOrnament b = MakeOrnament (OrnamentDetail::Heavy);
	ASSERT_EQ (a.pieces.size (), b.pieces.size ());
	int refined = 0;
	for (std::size_t i = 0; i < a.pieces.size (); ++i)
	{
		const CapitalPiece &p = a.pieces[i], &q = b.pieces[i];
		ASSERT_EQ (p.kind, q.kind) << i;
		if (p.kind == CapitalPieceKind::Volute || p.kind == CapitalPieceKind::Helix || p.kind == CapitalPieceKind::LowerLeaf ||
		    p.kind == CapitalPieceKind::MiddleLeaf)
		{
			EXPECT_GT (p.faceEnd - p.faceBegin, q.faceEnd - q.faceBegin) << i;
			EXPECT_NE (PieceDifference (*a.mesh, p, *b.mesh, q), "") << i;
			++refined;
		}
		else
			EXPECT_EQ (PieceDifference (*a.mesh, p, *b.mesh, q), "") << i;
	}
	EXPECT_EQ (refined, 32);
}

// Instrument, hors suite (--gtest_also_run_disabled_tests) : duree de BuildCorinthianOrnamentGeometry (l'appel de
// AppendCorinthianOrnament, sans la conversion en Mesh) et de la colonne entiere (BuildClassicalColumnMesh),
// Light, Heavy et Sculpted, 31 appels apres chauffe : minimum, quartiles, maximum en ms ; puis les memes avec
// cornerTendrils (« vrilles ») et avec jointHelices (« jointives »). Le bruit entre processus se lit en relancant ce
// test seul plusieurs fois.
TEST (TEST_cgarchi_classical_acanthus_reference, DISABLED_build_time_distribution)
{
	constexpr int kRuns = 31;
	const ColumnProfile profile = CorinthianProfile ();
	for (const OrnamentDetail level : {OrnamentDetail::Light, OrnamentDetail::Heavy, OrnamentDetail::Sculpted})
		for (const int variant : {0, 1, 2})
		{
			const bool tendrils = variant == 1, joint = variant == 2;
			const std::string name = std::string (LevelName (level)) + (tendrils ? " vrilles" : joint ? " jointives" : "");
			AcanthusOptions options;
			options.detail = level;
			options.cornerTendrils = tendrils;
			options.jointHelices = joint;
			const Statistics geometry = Time ([&] { detail::BuildCorinthianOrnamentGeometry (Corinthian (), profile, options); }, kRuns);
			ClassicalColumnSettings settings = ColumnSettings (level);
			settings.cornerTendrils = tendrils;
			settings.jointHelices = joint;
			const Statistics column = Time ([&] { BuildClassicalColumnMesh (settings); }, kRuns);
			for (const auto &[label, s] : {std::pair<const char *, Statistics> {"geometrie", geometry}, {"colonne", column}})
				std::printf ("TEMPS %s %s : min %.3f q1 %.3f med %.3f q3 %.3f max %.3f ms\n", name.c_str (), label, s.min, s.q1,
				             s.median, s.q3, s.max);
		}
}
