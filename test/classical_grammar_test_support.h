#pragma once

// Outils de test de la grammaire de la colonne (plan_implementation_orders.md) partagés
// par tu_cgarchi_classical_grammar_json.cpp et tu_cgarchi_classical_grammar_column.cpp :
// chargement en mémoire et attentes de refus, grammaires synthétiques, oracle codé à la
// main (profil et maillage), comparaisons aux niveaux 1 et 2 du §6.1.

#include <gtest/gtest.h>

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include <cgarchi/architecture_gothic.h>
#include <cgarchi/classical_column_detail.h>
#include <cgarchi/classical_grammar.h>
#include <cgarchi/classical_grammar_column.h>
#include <cgarchi/classical_grammar_data.h>
#include <cgarchi/classical_profile_detail.h>
#include <cgarchi/parameterized_classical.h>
#include "../src/cgmesh/mesh.h"

namespace grammar_test
{

using json = nlohmann::json;
namespace g = cgarchi::classical::grammar;
namespace cl = cgarchi::classical;

inline const cl::OrderData &OrderOf (int o)
{
	return cl::ClassicalOrders ().Get (static_cast<cl::Order> (o));
}

inline json EmbeddedGrammar ()
{
	return json::parse (std::string (cgarchi::VignoleColumnGrammarJson ()));
}

struct Loaded
{
	std::optional<g::Grammar> grammar;
	cgarchi::GothicBuildReport report;
};

inline Loaded LoadText (const std::string &text)
{
	Loaded result;
	result.grammar = g::LoadGrammarFromJson (text, cl::ClassicalOrders (), &result.report);
	return result;
}

inline Loaded Load (const json &document)
{
	return LoadText (document.dump ());
}

inline std::string CodeName (cgarchi::GothicBuildError code)
{
	return cgarchi::GothicBuildErrorName (code);
}

// Le texte est refusé avec ce seul diagnostic : code, chemin et, s'il est non vide, message.
inline void ExpectTextRefused (const std::string &text, cgarchi::GothicBuildError code, const std::string &path,
                               const std::string &message)
{
	SCOPED_TRACE ("refus attendu : " + CodeName (code) + " " + path + " : " + message);
	const Loaded loaded = LoadText (text);
	EXPECT_FALSE (loaded.grammar.has_value ());
	ASSERT_EQ (loaded.report.entries.size (), 1u) << cgarchi::GothicBuildReportToJson (loaded.report);
	const cgarchi::GothicDiagnostic &d = loaded.report.entries.front ();
	EXPECT_TRUE (d.error);
	EXPECT_EQ (CodeName (static_cast<cgarchi::GothicBuildError> (d.code)), CodeName (code));
	EXPECT_EQ (d.parameter, path);
	if (!message.empty ())
		EXPECT_EQ (d.message, message);
}

inline void ExpectRefused (const json &document, cgarchi::GothicBuildError code, const std::string &path,
                           const std::string &message)
{
	ExpectTextRefused (document.dump (), code, path, message);
}

// Refus json_value, le cas de loin le plus courant du §4.5.
inline void ExpectRefused (const json &document, const std::string &path, const std::string &message)
{
	ExpectRefused (document, cgarchi::GothicBuildError::JsonValue, path, message);
}

inline void ExpectTextAccepted (const std::string &text)
{
	const Loaded loaded = LoadText (text);
	EXPECT_TRUE (loaded.grammar.has_value ()) << cgarchi::GothicBuildReportToJson (loaded.report);
	EXPECT_TRUE (loaded.report.entries.empty ()) << cgarchi::GothicBuildReportToJson (loaded.report);
}

inline void ExpectAccepted (const json &document)
{
	ExpectTextAccepted (document.dump ());
}

inline g::Grammar MustLoad (const json &document)
{
	const Loaded loaded = Load (document);
	if (!loaded.grammar)
		throw std::invalid_argument ("grammaire de test refusée : " + cgarchi::GothicBuildReportToJson (loaded.report));
	return *loaded.grammar;
}

// Indice dans `rules` de la règle d'identifiant `id` de la grammaire embarquée.
inline std::size_t RuleIndex (const json &document, const std::string &id)
{
	for (std::size_t i = 0; i < document["rules"].size (); ++i)
		if (document["rules"][i]["id"] == id)
			return i;
	throw std::invalid_argument ("règle absente : " + id);
}

// --- Grammaires synthétiques -------------------------------------------------

// Grammaire synthétique sur le toscan, une seule étape de clôture.
inline json Synthetic (json rules, const std::string &axiom)
{
	json document = json::object ();
	document["schema"] = "grammar/v1";
	document["name"] = "synthetic";
	document["units"] = "module-parts";
	document["data"] = "embedded:cinq_ordres";
	document["parameters"] = "classical-column/v1";
	document["covers"] = json::array ({"toscan"});
	document["axiom"] = axiom;
	document["rules"] = std::move (rules);
	document["close"] = json::array ({json {{"id", "CLO-1"}, {"terminal", "lathe"}}});
	document["limits"] = json {{"maxDepth", 64}, {"maxShapes", 100000}};
	return document;
}

inline json StackZ (const std::string &lhs, json children)
{
	return json {{"id", "R-" + lhs}, {"lhs", lhs}, {"op", "stack_z"}, {"children", std::move (children)}};
}

inline json Symbol (const std::string &name)
{
	return json {{"symbol", name}};
}

inline json SplitBase (const std::string &lhs)
{
	return json {{"id", "R-" + lhs}, {"lhs", lhs}, {"op", "split_from_data"}, {"block", "base"},
	             {"members", "all"}, {"order", "reverse"}, {"child", "Member"}};
}

inline json MemberRule ()
{
	return json {{"id", "R-Member"}, {"lhs", "Member"}, {"op", "insert"}, {"terminal", "profile.member"}};
}

// --- Réglages et oracle -----------------------------------------------------

inline cgarchi::ClassicalColumnSettings LightSettings (int order)
{
	cgarchi::ClassicalColumnSettings s;
	s.order = order;
	s.radialSegments = 8;
	s.curveSegments = 2;
	return s;
}

inline cl::ColumnOptions OptionsOf (const cgarchi::ClassicalColumnSettings &s)
{
	return cl::detail::ColumnOptionsOf (OrderOf (s.order), s);
}

// Profil de l'oracle : la séquence codée à la main.
inline cl::ColumnProfile HandCodedProfile (const cgarchi::ClassicalColumnSettings &s)
{
	return cl::detail::BuildColumnProfileHandCoded (OrderOf (s.order), OptionsOf (s));
}

// Maillage de l'oracle : la clôture de BuildClassicalColumnMesh avant la bascule (plan §2.1),
// conditions écrites en C++ sur les réglages, sur le profil de l'oracle.
inline std::unique_ptr<Mesh> HandCodedMesh (const cgarchi::ClassicalColumnSettings &s)
{
	const cl::OrderData &order = OrderOf (s.order);
	const cl::ColumnOptions options = OptionsOf (s);
	const cl::ColumnProfile profile = cl::detail::BuildColumnProfileHandCoded (order, options);
	std::unique_ptr<Mesh> mesh = cl::detail::LatheColumn (order, s, profile);
	if (options.ionicVolutes)
		cl::detail::AppendIonicVolutes (*mesh, order, s, profile);
	if (order.order == cl::Order::Corinthian && s.volutes && s.capitalOrnaments != static_cast<int> (cl::OrnamentDetail::None))
		cl::detail::AppendCorinthianOrnament (*mesh, order, s, profile);
	return mesh;
}

// --- Niveau 2 (§6.1) : égalité au bit ----------------------------------------

inline bool SameBits (double a, double b)
{
	return std::memcmp (&a, &b, sizeof a) == 0;
}

inline bool SameRingBits (const cl::Ring &a, const cl::Ring &b)
{
	return a.shape == b.shape && SameBits (a.radius, b.radius) && SameBits (a.face, b.face) && a.flutes == b.flutes &&
	       SameBits (a.halfAngle, b.halfAngle) && a.section == b.section && SameBits (a.depthRatio, b.depthRatio) &&
	       SameBits (a.centralRadiusRatio, b.centralRadiusRatio);
}

// Vide si les deux profils sont égaux au bit ; sinon la première différence.
inline std::string ProfileBitDifference (const cl::ColumnProfile &a, const cl::ColumnProfile &b)
{
	if (a.vertices.size () != b.vertices.size ())
		return "sommets " + std::to_string (a.vertices.size ()) + " contre " + std::to_string (b.vertices.size ());
	if (a.members.size () != b.members.size ())
		return "membres " + std::to_string (a.members.size ()) + " contre " + std::to_string (b.members.size ());
	for (std::size_t i = 0; i < a.vertices.size (); ++i)
	{
		const cl::ProfileVertex &u = a.vertices[i], &v = b.vertices[i];
		if (!SameBits (u.y, v.y) || u.member != v.member || !SameRingBits (u.ring, v.ring))
			return "sommet " + std::to_string (i);
	}
	for (std::size_t i = 0; i < a.members.size (); ++i)
	{
		const cl::ProfileMember &u = a.members[i], &v = b.members[i];
		if (u.block != v.block || u.name != v.name || u.plan != v.plan || !SameBits (u.y0, v.y0) || !SameBits (u.y1, v.y1))
			return "membre " + std::to_string (i) + " (" + u.block + "/" + u.name + ")";
	}
	if (!SameBits (a.height, b.height))
		return "hauteur";
	const cl::ShaftZone &s = a.shaft, &t = b.shaft;
	if (!SameBits (s.foot, t.foot) || !SameBits (s.vifBottom, t.vifBottom) || !SameBits (s.vifTop, t.vifTop) ||
	    !SameBits (s.top, t.top) || !SameBits (s.footFillet, t.footFillet) || !SameBits (s.topFillet, t.topFillet))
		return "zone du fût";
	if (a.flutes.has_value () != b.flutes.has_value ())
		return "grille de cannelures présente d'un seul côté";
	if (a.flutes)
	{
		const cl::FluteGrid &f = *a.flutes, &h = *b.flutes;
		bool same = f.count == h.count && SameBits (f.halfAngle, h.halfAngle) && f.samples == h.samples &&
		            f.section == h.section && SameBits (f.headBottom, h.headBottom) && f.offsets.size () == h.offsets.size () &&
		            f.headHalfAngles.size () == h.headHalfAngles.size ();
		for (std::size_t i = 0; same && i < f.offsets.size (); ++i)
			same = SameBits (f.offsets[i], h.offsets[i]);
		for (std::size_t i = 0; same && i < f.headHalfAngles.size (); ++i)
			same = SameBits (f.headHalfAngles[i], h.headHalfAngles[i]);
		if (!same)
			return "grille de cannelures";
	}
	return std::string ();
}

// --- Niveau 1 (§6.1) : portable, à tolérance ---------------------------------

// Vide si les profils sont égaux au niveau 1 : membres (bloc, nom, plan) égaux, y0, y1,
// cotes des sommets et rayons des anneaux à 1e-12 relatif ; sinon la première différence.
inline std::string ProfileToleranceDifference (const cl::ColumnProfile &a, const cl::ColumnProfile &b)
{
	const auto near = [] (double x, double y) { return std::fabs (x - y) <= 1e-12 * std::max (1.0, std::max (std::fabs (x), std::fabs (y))); };
	if (a.vertices.size () != b.vertices.size ())
		return "sommets " + std::to_string (a.vertices.size ()) + " contre " + std::to_string (b.vertices.size ());
	if (a.members.size () != b.members.size ())
		return "membres " + std::to_string (a.members.size ()) + " contre " + std::to_string (b.members.size ());
	for (std::size_t i = 0; i < a.members.size (); ++i)
	{
		const cl::ProfileMember &u = a.members[i], &v = b.members[i];
		if (u.block != v.block || u.name != v.name || u.plan != v.plan || !near (u.y0, v.y0) || !near (u.y1, v.y1))
			return "membre " + std::to_string (i) + " (" + u.block + "/" + u.name + " contre " + v.block + "/" + v.name + ")";
	}
	for (std::size_t i = 0; i < a.vertices.size (); ++i)
	{
		const cl::ProfileVertex &u = a.vertices[i], &v = b.vertices[i];
		if (!near (u.y, v.y) || u.member != v.member || u.ring.shape != v.ring.shape || !near (u.ring.radius, v.ring.radius) ||
		    !near (u.ring.face, v.ring.face))
			return "sommet " + std::to_string (i);
	}
	if (!near (a.height, b.height))
		return "hauteur";
	return std::string ();
}

// Volume signé d'un maillage triangulé fermé (somme des tétraèdres depuis l'origine).
inline double SignedVolume (const Mesh &m)
{
	double volume = 0.0;
	for (unsigned f = 0; f < m.GetNFaces (); ++f)
	{
		const unsigned n = static_cast<unsigned> (m.GetFaceNVertices (f));
		float p0[3];
		m.GetVertex (static_cast<unsigned> (m.GetFaceVertex (f, 0)), p0);
		for (unsigned k = 1; k + 1 < n; ++k)
		{
			float p1[3], p2[3];
			m.GetVertex (static_cast<unsigned> (m.GetFaceVertex (f, k)), p1);
			m.GetVertex (static_cast<unsigned> (m.GetFaceVertex (f, k + 1)), p2);
			const double a[3] = {p0[0], p0[1], p0[2]}, b[3] = {p1[0], p1[1], p1[2]}, c[3] = {p2[0], p2[1], p2[2]};
			volume += a[0] * (b[1] * c[2] - b[2] * c[1]) - a[1] * (b[0] * c[2] - b[2] * c[0]) + a[2] * (b[0] * c[1] - b[1] * c[0]);
		}
	}
	return volume / 6.0;
}

inline double MaxAbsCoordinate (const Mesh &m)
{
	double l = 0.0;
	for (unsigned v = 0; v < m.GetNVertices (); ++v)
	{
		float p[3];
		m.GetVertex (v, p);
		for (float x : p)
			l = std::max (l, static_cast<double> (std::fabs (x)));
	}
	return l;
}

// Vide si `actual` égale `reference` au niveau 1 : comptes et indices de faces égaux,
// chaque coordonnée à 4·FLT_EPSILON·max(1, Lmax) (Lmax : plus grande coordonnée de la
// référence ; la boîte englobante suit, ses bornes étant des coordonnées), volume signé à
// 1e-6 relatif ; sinon la première différence.
inline std::string MeshToleranceDifference (const Mesh &actual, const Mesh &reference)
{
	if (actual.GetNVertices () != reference.GetNVertices () || actual.GetNFaces () != reference.GetNFaces ())
		return "comptes " + std::to_string (actual.GetNVertices ()) + "/" + std::to_string (actual.GetNFaces ()) + " contre " +
		       std::to_string (reference.GetNVertices ()) + "/" + std::to_string (reference.GetNFaces ());
	for (unsigned f = 0; f < reference.GetNFaces (); ++f)
	{
		const int n = reference.GetFaceNVertices (f);
		if (n != actual.GetFaceNVertices (f))
			return "face " + std::to_string (f);
		for (int k = 0; k < n; ++k)
			if (actual.GetFaceVertex (f, k) != reference.GetFaceVertex (f, k))
				return "face " + std::to_string (f);
	}
	const double tolerance = 4.0 * FLT_EPSILON * std::max (1.0, MaxAbsCoordinate (reference));
	for (unsigned v = 0; v < reference.GetNVertices (); ++v)
	{
		float p[3], q[3];
		actual.GetVertex (v, p);
		reference.GetVertex (v, q);
		for (int k = 0; k < 3; ++k)
			if (!(std::fabs (static_cast<double> (p[k]) - q[k]) <= tolerance))
				return "sommet " + std::to_string (v);
	}
	const double va = SignedVolume (actual), vr = SignedVolume (reference);
	if (!(std::fabs (va - vr) <= 1e-6 * std::fabs (vr)))
		return "volume";
	return std::string ();
}

} // namespace grammar_test
