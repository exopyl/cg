#include <gtest/gtest.h>

#include <algorithm>
#include <cfloat>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <limits>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

#include <cgarchi/classical_acanthus.h>
#include <cgarchi/classical_column_detail.h>
#include <cgarchi/classical_entablature.h>
#include <cgarchi/classical_orders.h>
#include <cgarchi/classical_orders_data.h>
#include <cgarchi/classical_profile_detail.h>
#include <cgarchi/parameterized_classical.h>
#include <cgarchi/shape_grammar_column.h>
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/mesh_validation.h"
#include "column_grammar_reference_rows.h"

// ===========================================================================
//  Références de la colonne des cinq ordres, dérivée par la grammaire
//  colonne-cinq-ordres/v2 (src/cgarchi/docs/column_grammar_implementation.md)
// ===========================================================================
//
// Tests permanents : empreintes figées de la matrice Vignole, coordonnées −0,0
// des lignes figées, profils, maillages, conflits de plan, cotes et marques
// contre l'oracle codé à la main (detail::BuildColumnProfileHandCoded),
// constructeurs publics de profil, refus nommés des autres sources.
//
// Instruments à la demande, désactivés, sans valeur attendue figée. Lancement :
//   TU.exe --gtest_also_run_disabled_tests --gtest_filter=*column_grammar_references*DISABLED*

using cgarchi::ClassicalColumnSettings;
namespace cl = cgarchi::classical;
namespace sg = cgarchi::shape_grammar;

namespace
{

// ---------------------------------------------------------------------------
// Oracle codé à la main et comparateurs
// ---------------------------------------------------------------------------

const cl::OrderData &VignoleOrder (int o)
{
	return cl::ClassicalOrders ().Get (static_cast<cl::Order> (o));
}

// Réglages grossiers des tests d'oracle : 8 segments radiaux, 2 de courbe.
ClassicalColumnSettings LightSettings (int order)
{
	ClassicalColumnSettings s;
	s.order = order;
	s.radialSegments = 8;
	s.curveSegments = 2;
	return s;
}

cl::ColumnOptions OptionsOf (const ClassicalColumnSettings &s)
{
	return cl::detail::ColumnOptionsOf (VignoleOrder (s.order), s);
}

cl::ColumnProfile HandCodedProfile (const ClassicalColumnSettings &s)
{
	return cl::detail::BuildColumnProfileHandCoded (VignoleOrder (s.order), OptionsOf (s));
}

// Clôture de l'oracle : tour, coussinets ioniques si les options les ont,
// ornement corinthien si les volutes et un niveau d'ornement sont demandés.
std::unique_ptr<Mesh> HandCodedMesh (const ClassicalColumnSettings &s)
{
	const cl::OrderData &order = VignoleOrder (s.order);
	const cl::ColumnOptions options = OptionsOf (s);
	const cl::ColumnProfile profile = cl::detail::BuildColumnProfileHandCoded (order, options);
	std::unique_ptr<Mesh> mesh = cl::detail::LatheColumn (order, s, profile);
	if (options.ionicVolutes)
		cl::detail::AppendIonicVolutes (*mesh, order, s, profile);
	if (order.order == cl::Order::Corinthian && s.volutes && s.capitalOrnaments != static_cast<int> (cl::OrnamentDetail::None))
		cl::detail::AppendCorinthianOrnament (*mesh, order, s, profile);
	return mesh;
}

// Cotes de l'oracle, lues sur les membres du profil codé à la main ; chaque
// cote est un produit seul.
cgarchi::ClassicalColumnLevels HandCodedLevels (const ClassicalColumnSettings &s)
{
	const cl::OrderData &order = VignoleOrder (s.order);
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

bool SameBits (double a, double b)
{
	return std::memcmp (&a, &b, sizeof a) == 0;
}

void ExpectSameLevelsBits (const cgarchi::ClassicalColumnLevels &a, const cgarchi::ClassicalColumnLevels &b)
{
	EXPECT_TRUE (SameBits (a.foot, b.foot));
	ASSERT_EQ (a.pedestalTop.has_value (), b.pedestalTop.has_value ());
	if (a.pedestalTop)
		EXPECT_TRUE (SameBits (*a.pedestalTop, *b.pedestalTop));
	EXPECT_TRUE (SameBits (a.shaftFoot, b.shaftFoot));
	EXPECT_TRUE (SameBits (a.shaftTop, b.shaftTop));
	EXPECT_TRUE (SameBits (a.capitalBottom, b.capitalBottom));
	EXPECT_TRUE (SameBits (a.capitalTop, b.capitalTop));
	EXPECT_TRUE (SameBits (a.top, b.top));
	ASSERT_EQ (a.entablatureFoot.has_value (), b.entablatureFoot.has_value ());
	if (a.entablatureFoot)
		EXPECT_TRUE (SameBits (*a.entablatureFoot, *b.entablatureFoot));
}

bool SameRingBits (const cl::Ring &a, const cl::Ring &b)
{
	return a.shape == b.shape && SameBits (a.radius, b.radius) && SameBits (a.face, b.face) && a.flutes == b.flutes &&
	       SameBits (a.halfAngle, b.halfAngle) && a.section == b.section && SameBits (a.depthRatio, b.depthRatio) &&
	       SameBits (a.centralRadiusRatio, b.centralRadiusRatio) && SameBits (a.cap, b.cap);
}

// Première différence au bit entre deux profils, vide s'ils sont égaux.
std::string ProfileBitDifference (const cl::ColumnProfile &a, const cl::ColumnProfile &b)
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
		return "zone du fut";
	if (a.flutes.has_value () != b.flutes.has_value ())
		return "grille de cannelures presente d'un seul cote";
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
	return {};
}

// Première différence entre deux maillages, par valeur des float (±0
// confondus) et par indices de faces ; vide s'ils sont égaux.
std::string MeshValueDifference (const Mesh &a, const Mesh &b)
{
	if (a.GetNVertices () != b.GetNVertices () || a.GetNFaces () != b.GetNFaces ())
		return "comptes " + std::to_string (a.GetNVertices ()) + "/" + std::to_string (a.GetNFaces ()) + " contre " +
		       std::to_string (b.GetNVertices ()) + "/" + std::to_string (b.GetNFaces ());
	const std::vector<float> &u = a.GetVertices (), &v = b.GetVertices ();
	for (std::size_t i = 0; i < u.size (); ++i)
		if (!(u[i] == v[i]))
			return "coordonnee " + std::to_string (i);
	for (unsigned f = 0; f < a.GetNFaces (); ++f)
	{
		const int n = a.GetFaceNVertices (f);
		if (n != b.GetFaceNVertices (f))
			return "face " + std::to_string (f);
		for (int k = 0; k < n; ++k)
			if (a.GetFaceVertex (f, static_cast<unsigned> (k)) != b.GetFaceVertex (f, static_cast<unsigned> (k)))
				return "face " + std::to_string (f);
	}
	return {};
}

// ---------------------------------------------------------------------------
// Empreintes
// ---------------------------------------------------------------------------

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

double MaxAbsCoordinate (const Mesh &m)
{
	double l = 0.0;
	for (const float x : m.GetVertices ())
		l = std::max (l, static_cast<double> (std::fabs (x)));
	return l;
}

std::string Describe (const ClassicalColumnSettings &s)
{
	return VignoleOrder (s.order).key + " piedestal=" + std::to_string (s.pedestal) + " entablement=" +
	       std::to_string (s.entablature) + " ornements=" + std::to_string (s.capitalOrnaments) + " corniche=" +
	       std::to_string (s.doricCornice) + " volutes=" + std::to_string (s.volutes) + " module=" + std::to_string (s.module) +
	       " segments=" + std::to_string (s.radialSegments) + "/" + std::to_string (s.curveSegments);
}

bool HasOutsideModule (const cl::OrderData &order)
{
	const cl::Block *base = order.FindBlock ("base");
	return base && std::any_of (base->members.begin (), base->members.end (),
	                            [&] (const cl::Member &m) { return base->IsOutsideModule (m); });
}

std::string ErrorOf (const std::function<void ()> &build)
{
	try
	{
		build ();
	}
	catch (const std::invalid_argument &e)
	{
		return e.what ();
	}
	return {};
}

// Données de `order` privées du bloc `key`.
cl::OrderData Without (const cl::OrderData &order, const std::string &key)
{
	cl::OrderData out = order;
	out.blocks.erase (std::remove_if (out.blocks.begin (), out.blocks.end (), [&] (const cl::Block &b) { return b.key == key; }),
	                  out.blocks.end ());
	EXPECT_EQ (out.blocks.size () + 1, order.blocks.size ()) << order.key << "/" << key;
	return out;
}

// ---------------------------------------------------------------------------
// Instruments
// ---------------------------------------------------------------------------

// Coordonnées de sommets égales à −0,0, par axe (K-8). Le puits du noyau
// calcule float(double(v) + t) même pour une translation nulle, ce qui rend
// +0,0 : chacune de ces coordonnées change d'octets sans changer de valeur.
struct NegativeZeros
{
	std::size_t axis[3] = {0, 0, 0};
	std::size_t Total () const { return axis[0] + axis[1] + axis[2]; }
};

NegativeZeros CountNegativeZeros (const Mesh &mesh)
{
	NegativeZeros result;
	const std::vector<float> &v = mesh.GetVertices ();
	for (std::size_t i = 0; i < v.size (); ++i)
		if (v[i] == 0.f && std::signbit (v[i]))
			++result.axis[i % 3];
	return result;
}

using column_grammar_rows::Configuration;
using column_grammar_rows::Label;
using column_grammar_rows::OtherSourceRows;
using column_grammar_rows::SettingsOf;
using column_grammar_rows::VignoleRows;

// Médiane de `runs`, de taille impaire.
double Median (std::vector<double> runs)
{
	std::sort (runs.begin (), runs.end ());
	return runs[runs.size () / 2];
}

// Temps d'un point d'entrée (K-9) : un appel de chauffe, puis `passes` passes ;
// une passe est la moyenne de `calls` appels, en microsecondes ; médiane.
void Time (const std::string &name, int calls, int passes, const std::function<void ()> &work)
{
	work ();
	std::vector<double> runs;
	for (int p = 0; p < passes; ++p)
	{
		const auto start = std::chrono::steady_clock::now ();
		for (int k = 0; k < calls; ++k)
			work ();
		runs.push_back (std::chrono::duration<double, std::micro> (std::chrono::steady_clock::now () - start).count () / calls);
	}
	std::printf ("temps | %-34s | mediane %10.1f us sur %d passes de %d appels\n", name.c_str (), Median (runs), passes, calls);
}

// Configurations de l'oracle, à (48, 6) : cinq ordres × piédestal ×
// entablement × enveloppe × cannelures × volutes (la bande ionique en dépend),
// plus pour le dorique corniche × section ; 256 configurations.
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

// Toscan seul : piédestal × entablement × module {0,1 ; 1 ; 7,3} × segments
// (radiaux, courbe) ∈ {(8, 2), (48, 6), (256, 32)} ; 36 configurations.
std::vector<ClassicalColumnSettings> TuscanMatrix ()
{
	std::vector<ClassicalColumnSettings> out;
	for (int pedestal = 0; pedestal < 2; ++pedestal)
		for (int entablature = 0; entablature < 2; ++entablature)
			for (const float module : {0.1f, 1.f, 7.3f})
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

} // namespace

// ===========================================================================
//  Références permanentes
// ===========================================================================

// Empreintes de la matrice de référence : cinq ordres × piédestal × entablement
// aux réglages par défaut (module 1, 48/6, volutes cochées, sans ornement), plus
// le corinthien orné Light et Heavy. Comptes, FNV-1a des indices de faces, boîte
// et volume sont portables ; FNV-1a des octets des sommets sous MSVC seulement
// (dernier bit, FMA). Le maillage de BuildClassicalColumnMesh est jugé par la
// table ; celui de l'oracle codé à la main lui est égal par valeur des float
// (±0 confondus : l'ornement de l'oracle a des −0,0 que le puits de la
// grammaire rend +0,0, d'où le vertexBytes des lignes 21 et 22, K-15).
// Références MSVC Release.
TEST (TEST_cgarchi_column_grammar_references, the_fingerprints_of_the_column_matrix_are_frozen)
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
		{3, false, false, 0, 8206, 16408, 0xd0d6f16195fd7f48ull, 0x1aa730d604a3c307ull, {-1.41666663f, -1.41666663f, 0.f, 1.41666663f, 1.41666663f, 20.f}, 65.718263764400689},
		{3, true, false, 0, 11566, 23128, 0x0ae51fb346f644a3ull, 0x23c724e064325806ull, {-1.83333337f, -1.83333337f, 0.f, 1.83333337f, 1.83333337f, 27.f}, 124.01035096519664},
		{3, false, true, 0, 12202, 24400, 0xec3bddfdeb38b4c1ull, 0x3055bff40a0630caull, {-2.94444442f, -2.94444442f, 0.f, 2.94444442f, 2.94444442f, 25.f}, 114.15099195802819},
		{3, true, true, 0, 15562, 31120, 0xf176c6a5f2b9d5eaull, 0xe6be1645c5abf186ull, {-2.94444442f, -2.94444442f, 0.f, 2.94444442f, 2.94444442f, 32.f}, 172.44307686259563},
		{4, false, false, 0, 7162, 14320, 0x619fb20b8c111e2dull, 0x62bfc6bf71f20f63ull, {-1.41421354f, -1.41421354f, 0.f, 1.41421354f, 1.41421354f, 20.f}, 65.916156135073592},
		{4, true, false, 0, 10634, 21264, 0x562beb87bf4faa4dull, 0x56969b02bcf3c4b0ull, {-1.83333337f, -1.83333337f, 0.f, 1.83333337f, 1.83333337f, 27.f}, 124.31164089729847},
		{4, false, true, 0, 11922, 23840, 0xd37a9a0c4a59eaadull, 0xde0c574fe650cb87ull, {-2.83333325f, -2.83333325f, 0.f, 2.83333325f, 2.83333325f, 25.f}, 108.90524209271206},
		{4, true, true, 0, 15394, 30784, 0x1c15b98039721b85ull, 0x333f5086b6f04101ull, {-2.83333325f, -2.83333325f, 0.f, 2.83333325f, 2.83333325f, 32.f}, 167.30072685493809},
		{3, false, false, 1, 49630, 98936, 0x9446e77a64bd9a91ull, 0x984e8e38b80f32f9ull, {-1.46567917f, -1.46567917f, 0.f, 1.46567917f, 1.46567917f, 20.f}, 66.11390051900284},
		{3, false, false, 2, 176590, 352856, 0x72864279e60a6d0dull, 0x366b63ef5e5e8e07ull, {-1.47225797f, -1.47225797f, 0.f, 1.47225797f, 1.47225797f, 20.f}, 66.135362377608004},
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
		const std::unique_ptr<Mesh> mesh = cgarchi::BuildClassicalColumnMesh (s);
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
		EXPECT_EQ (MeshValueDifference (*mesh, *HandCodedMesh (s)), "");
	}
}

// Un module non fini (NaN, ±infini) est refusé par BuildClassicalColumnMesh à
// l'instanciation de la grammaire : std::invalid_argument « <document>, l. <n> :
// parametre 'module' : nombre attendu, lu '<texte>' », sans écrire le profil ;
// un module fini est admis.
TEST (TEST_cgarchi_column_grammar_references, a_non_finite_module_is_refused_by_the_column_mesh)
{
	const std::string document = "embedded:grammar_column_orders.grammar, l. ";
	const std::string motif = " : parametre 'module' : nombre attendu, lu '";
	for (const float module : {std::numeric_limits<float>::quiet_NaN (), std::numeric_limits<float>::infinity (),
	                           -std::numeric_limits<float>::infinity ()})
	{
		ClassicalColumnSettings s = LightSettings (0);
		s.module = module;
		SCOPED_TRACE (std::to_string (module));
		cl::ColumnProfile profile;
		const std::string error = ErrorOf ([&] { cgarchi::BuildClassicalColumnMesh (s, &profile); });
		EXPECT_EQ (error.rfind (document, 0), 0u) << error;
		EXPECT_NE (error.find (motif), std::string::npos) << error;
		EXPECT_TRUE (profile.vertices.empty ());
	}
	ClassicalColumnSettings finite = LightSettings (0);
	finite.module = 7.3f;
	EXPECT_EQ (ErrorOf ([&] { cgarchi::BuildClassicalColumnMesh (finite); }), "");
}

// Cas négatif de MeshValueDifference : une copie est égale ; un sommet décalé
// d'un ulp, une face aux coins permutés (même triangle, autre ordre) sont vus ;
// un 0 rendu −0,0 ne l'est pas (±0 confondus, K-5).
TEST (TEST_cgarchi_column_grammar_references, the_mesh_comparator_sees_a_one_ulp_shift_and_a_permuted_face)
{
	const std::unique_ptr<Mesh> mesh = cgarchi::BuildClassicalColumnMesh (LightSettings (0));
	std::vector<unsigned> faces;
	for (unsigned f = 0; f < mesh->GetNFaces (); ++f)
		for (unsigned k = 0; k < 3; ++k)
			faces.push_back (static_cast<unsigned> (mesh->GetFaceVertex (f, k)));
	const auto copy = [&] (const std::vector<float> &vertices, const std::vector<unsigned> &corners) {
		Mesh m;
		EXPECT_EQ (m.SetVertices (vertices), 0);
		EXPECT_GE (m.SetTriangleFaces (corners), 0);
		return m;
	};
	ASSERT_EQ (faces.size (), 3u * mesh->GetNFaces ());
	EXPECT_EQ (MeshValueDifference (*mesh, copy (mesh->GetVertices (), faces)), "");

	std::vector<float> shifted = mesh->GetVertices ();
	const std::size_t coordinate = shifted.size () / 2;
	ASSERT_NE (shifted[coordinate], 0.f);
	shifted[coordinate] = std::nextafter (shifted[coordinate], FLT_MAX);
	EXPECT_EQ (MeshValueDifference (*mesh, copy (shifted, faces)), "coordonnee " + std::to_string (coordinate));

	std::vector<unsigned> permuted = faces;
	const std::size_t face = mesh->GetNFaces () / 2;
	std::rotate (permuted.begin () + 3 * face, permuted.begin () + 3 * face + 1, permuted.begin () + 3 * face + 3);
	ASSERT_NE (permuted, faces);
	EXPECT_EQ (MeshValueDifference (*mesh, copy (mesh->GetVertices (), permuted)), "face " + std::to_string (face));

	std::vector<float> signedZero = mesh->GetVertices ();
	const auto zero = std::find (signedZero.begin (), signedZero.end (), 0.f);
	ASSERT_NE (zero, signedZero.end ());
	ASSERT_FALSE (std::signbit (*zero));
	*zero = -0.f;
	EXPECT_EQ (MeshValueDifference (*mesh, copy (signedZero, faces)), "");
}

// Cotes et marques. ComputeClassicalColumnLevels égale au bit les cotes de
// l'oracle ; chaque marque de la dérivation sauf shaftFoot, fois LatheScale,
// est la cote homonyme (un produit seul) ; la cote publique shaftFoot est
// ShaftZone::foot fois l'échelle, et la marque shaftFoot la cote d'assemblage,
// sous les membres hors module de la base.
TEST (TEST_cgarchi_column_grammar_references, the_column_levels_are_the_marks_of_the_derivation)
{
	const auto markOf = [] (const sg::ColumnMarks &marks, sg::ColumnMark m) { return marks[static_cast<std::size_t> (m)]; };
	for (int o = 0; o < cl::kOrderCount; ++o)
		for (int bits = 0; bits < 4; ++bits)
			for (const float module : {1.f, 7.3f})
			{
				const cl::OrderData &order = VignoleOrder (o);
				ClassicalColumnSettings s = LightSettings (o);
				s.pedestal = (bits & 1) != 0;
				s.entablature = (bits & 2) != 0;
				s.module = module;
				SCOPED_TRACE (Describe (s));
				const cgarchi::ClassicalColumnLevels oracle = HandCodedLevels (s);
				const cgarchi::ClassicalColumnLevels levels = cgarchi::ComputeClassicalColumnLevels (s);
				ExpectSameLevelsBits (levels, oracle);

				sg::ColumnMarks marks;
				cl::ColumnProfile profile;
				ASSERT_TRUE (sg::BuildColumnGrammarMesh (s, &profile, nullptr, &marks));
				const double scale = cl::detail::LatheScale (order, s);
				ASSERT_EQ (markOf (marks, sg::ColumnMark::PedestalTop).has_value (), s.pedestal);
				if (s.pedestal)
					EXPECT_TRUE (SameBits (*markOf (marks, sg::ColumnMark::PedestalTop) * scale, *oracle.pedestalTop));
				ASSERT_TRUE (markOf (marks, sg::ColumnMark::ShaftTop) && markOf (marks, sg::ColumnMark::CapitalBottom) &&
				             markOf (marks, sg::ColumnMark::CapitalTop));
				EXPECT_TRUE (SameBits (*markOf (marks, sg::ColumnMark::ShaftTop) * scale, oracle.shaftTop));
				EXPECT_TRUE (SameBits (*markOf (marks, sg::ColumnMark::CapitalBottom) * scale, oracle.capitalBottom));
				EXPECT_TRUE (SameBits (*markOf (marks, sg::ColumnMark::CapitalTop) * scale, oracle.capitalTop));
				ASSERT_EQ (markOf (marks, sg::ColumnMark::EntablatureFoot).has_value (), s.entablature);
				if (s.entablature)
					EXPECT_TRUE (SameBits (*markOf (marks, sg::ColumnMark::EntablatureFoot) * scale, *oracle.entablatureFoot));

				EXPECT_TRUE (SameBits (levels.shaftFoot, profile.shaft.foot * scale));
				EXPECT_TRUE (SameBits (levels.foot, profile.vertices.front ().y * scale));
				ASSERT_TRUE (markOf (marks, sg::ColumnMark::ShaftFoot).has_value ());
				const double assemblyFoot = *markOf (marks, sg::ColumnMark::ShaftFoot) * scale;
				if (HasOutsideModule (order))
					EXPECT_LT (assemblyFoot, levels.shaftFoot);
				else
					EXPECT_TRUE (SameBits (assemblyFoot, levels.shaftFoot));
			}

	// Cas négatif : capitalTop marqué au sommet du haut du fût (p5) au lieu du
	// chapiteau (p6). La cote diffère de celle de l'oracle sur chaque ordre.
	std::string text (sg::ColumnOrdersGrammarText ());
	const std::string mark = "colonne.marque(\"capitalTop\", p6.haut)";
	const std::size_t at = text.find (mark);
	ASSERT_NE (at, std::string::npos);
	ASSERT_EQ (text.find (mark, at + 1), std::string::npos);
	text.replace (at, mark.size (), "colonne.marque(\"capitalTop\", p5.haut)");
	const std::shared_ptr<const sg::GrammarTree> moved = sg::LoadColumnGrammar (text, "marque_deplacee.grammar");
	for (int o = 0; o < cl::kOrderCount; ++o)
	{
		const ClassicalColumnSettings s = LightSettings (o);
		SCOPED_TRACE (Describe (s));
		EXPECT_LT (sg::ComputeColumnGrammarLevels (moved, s).capitalTop, HandCodedLevels (s).capitalTop);
	}
}

// La cote publique shaftFoot est le pied du fût écrit par colonne.fut
// (ShaftZone::foot), au-dessus des membres hors module de la base. La marque
// shaftFoot est la cote d'assemblage, sous ces membres : égale à la cote
// publique sans membre hors module (toscan, dorique), en dessous sinon (trois
// ordres de Vignole).
TEST (TEST_cgarchi_column_grammar_references, the_public_shaft_foot_is_the_shaft_zone_foot_not_the_assembly_mark)
{
	int ordersWithOutside = 0;
	for (int o = 0; o < cl::kOrderCount; ++o)
	{
		const cl::OrderData &order = VignoleOrder (o);
		SCOPED_TRACE (order.key);
		const ClassicalColumnSettings s = LightSettings (o);
		cl::ColumnProfile profile;
		sg::ColumnMarks marks;
		ASSERT_TRUE (sg::BuildColumnGrammarMesh (s, &profile, nullptr, &marks));
		const cgarchi::ClassicalColumnLevels levels = cgarchi::ComputeClassicalColumnLevels (s);
		const double scale = cl::detail::LatheScale (order, s);
		EXPECT_EQ (levels.shaftFoot, profile.shaft.foot * scale);

		const std::optional<double> &mark = marks[static_cast<std::size_t> (sg::ColumnMark::ShaftFoot)];
		ASSERT_TRUE (mark.has_value ());
		const double assemblyFoot = *mark * scale;
		if (HasOutsideModule (order))
		{
			EXPECT_LT (assemblyFoot, levels.shaftFoot);
			++ordersWithOutside;
		}
		else
			EXPECT_EQ (assemblyFoot, levels.shaftFoot);
	}
	EXPECT_EQ (ordersWithOutside, 3);
}

// Les constructeurs publics de profil égalent au bit l'oracle codé à la main :
// la colonne (BuildColumnProfile, par la grammaire) et l'entablement filé
// (BuildEntablatureProfile, séquence C++), avec et sans surcharges de saillie.
TEST (TEST_cgarchi_column_grammar_references, the_public_profile_builders_equal_the_hand_coded_oracle)
{
	for (int o = 0; o < cl::kOrderCount; ++o)
		for (int bits = 0; bits < 16; ++bits)
		{
			const cl::OrderData &order = VignoleOrder (o);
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

// L'entablement seul (BuildEntablatureProfile, séquence C++) égale au bit
// l'oracle codé à la main (AppendEntablature) sur les cinq sources, sur chaque
// cas que les deux admettent : ordres présents × corniche dorique × enveloppe ×
// volutes ioniques × segments de courbe (2, 6) × surcharges de saillie (aucune,
// OrnamentBackOverrides). L'oracle ne connaît que les corniches de Vignole : au
// dorique, il exige la corniche à mutules ou à denticules, là où la séquence
// prend la corniche commune quand la source n'a ni l'une ni l'autre (K-20).
// Une lacune refusée par la séquence l'est aussi par l'oracle (bloc absent).
TEST (TEST_cgarchi_column_grammar_references, the_entablature_sequence_equals_the_hand_coded_oracle_for_the_five_sources)
{
	std::size_t cases = 0, equal = 0, sequenceRefusals = 0, oracleOnlyRefusals = 0;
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
				SCOPED_TRACE (cl::SourceOrderLabel (source, order) + " b" + std::to_string (bits));
				++cases;

				cl::ColumnProfile sequence, oracle;
				const std::string sequenceError = ErrorOf ([&] { sequence = cl::BuildEntablatureProfile (*data, options, overrides); });
				const std::string oracleError = ErrorOf ([&] {
					cl::detail::ProfileAssembler assembler (oracle, options, cl::detail::IonicBandOf (*data, options), &overrides);
					cl::detail::AppendEntablature (assembler, *data, options);
					oracle.height = assembler.Y ();
				});
				if (!sequenceError.empty ())
				{
					++sequenceRefusals;
					EXPECT_NE (oracleError, "") << sequenceError;
					continue;
				}
				if (!oracleError.empty ())
				{
					++oracleOnlyRefusals;
					EXPECT_EQ (order, cl::Order::Doric) << oracleError;
					EXPECT_EQ (sequence.members.back ().block, "corniche") << oracleError;
					continue;
				}
				++equal;
				EXPECT_EQ (ProfileBitDifference (sequence, oracle), "");
			}
		}
	std::printf ("entablement seul contre l'oracle : %zu cas, %zu egaux, %zu refus de la sequence, %zu refus de l'oracle seul\n",
	             cases, equal, sequenceRefusals, oracleOnlyRefusals);
	EXPECT_EQ (cases, 768u);
	EXPECT_EQ (equal, 448u);
	EXPECT_EQ (sequenceRefusals, 256u);
	EXPECT_EQ (oracleOnlyRefusals, 64u);
}

// BuildColumnProfile passe par la grammaire : sur des données privées du
// chapiteau, son refus porte le document et la ligne de la grammaire
// embarquée, que la séquence codée à la main n'écrit pas. BuildEntablatureProfile
// passe par sa séquence C++ : son refus porte son nom. Privé de sa corniche à
// mutules, le dorique à mutules prend la corniche à denticules dans les deux,
// là où l'oracle codé à la main lève. Une lacune est refusée par l'entablement
// seul avec le message de la colonne.
TEST (TEST_cgarchi_column_grammar_references, the_public_profile_builders_run_the_grammar_and_the_entablature_sequence)
{
	const std::string document = "embedded:grammar_column_orders.grammar, l. ";
	for (int o = 0; o < cl::kOrderCount; ++o)
	{
		ClassicalColumnSettings s = LightSettings (o);
		s.entablature = true;
		SCOPED_TRACE (Describe (s));
		const cl::ColumnOptions options = OptionsOf (s);

		const cl::OrderData noCapital = Without (VignoleOrder (o), "chapiteau");
		const std::string capitalError = ErrorOf ([&] { cl::BuildColumnProfile (noCapital, options); });
		const std::string absent = "bloc absent : " + noCapital.key + "/chapiteau";
		EXPECT_EQ (capitalError.rfind (document, 0), 0u) << capitalError;
		ASSERT_GE (capitalError.size (), absent.size ()) << capitalError;
		EXPECT_EQ (capitalError.substr (capitalError.size () - absent.size ()), absent) << capitalError;
		EXPECT_EQ (ErrorOf ([&] { cl::detail::BuildColumnProfileHandCoded (noCapital, options); }), absent);

		const cl::OrderData noFrieze = Without (VignoleOrder (o), "frise");
		EXPECT_EQ (ErrorOf ([&] { cl::BuildEntablatureProfile (noFrieze, options); }),
		           "BuildEntablatureProfile : bloc absent : " + noFrieze.key + "/frise");
	}

	ClassicalColumnSettings mutules = LightSettings (1);
	mutules.entablature = true;
	mutules.doricCornice = 1;
	ClassicalColumnSettings dentils = mutules;
	dentils.doricCornice = 0;
	const cl::OrderData noMutules = Without (VignoleOrder (1), "corniche_mutules");
	ASSERT_EQ (OptionsOf (mutules).doricCornice, cl::DoricCornice::Mutules);
	EXPECT_NE (ErrorOf ([&] { cl::detail::BuildColumnProfileHandCoded (noMutules, OptionsOf (mutules)); }), "");

	ASSERT_EQ (ErrorOf ([&] { cl::BuildColumnProfile (noMutules, OptionsOf (mutules)); }), "");
	EXPECT_EQ (ProfileBitDifference (cl::BuildColumnProfile (noMutules, OptionsOf (mutules)),
	                                 cl::BuildColumnProfile (VignoleOrder (1), OptionsOf (dentils))),
	           "");
	ASSERT_EQ (ErrorOf ([&] { cl::BuildEntablatureProfile (noMutules, OptionsOf (mutules)); }), "");
	EXPECT_EQ (ProfileBitDifference (cl::BuildEntablatureProfile (noMutules, OptionsOf (mutules)),
	                                 cl::BuildEntablatureProfile (VignoleOrder (1), OptionsOf (dentils))),
	           "");

	// Palladio toscan : frise en lacune.
	const cl::OrderData &palladio = cl::ClassicalOrders (cl::OrderSource::Palladio).Get (cl::Order::Tuscan);
	cl::ColumnOptions withEntablature;
	withEntablature.entablature = true;
	const std::string unavailable =
	    "palladio toscan : configuration indisponible : bloc frise : membres vides (/ordres/toscan/blocs/frise/membres)";
	EXPECT_EQ (ErrorOf ([&] { cl::BuildEntablatureProfile (palladio, withEntablature); }),
	           "BuildEntablatureProfile : " + unavailable);
	const std::string columnError = ErrorOf ([&] { cl::BuildColumnProfile (palladio, withEntablature); });
	ASSERT_GE (columnError.size (), unavailable.size ()) << columnError;
	EXPECT_EQ (columnError.substr (columnError.size () - unavailable.size ()), unavailable) << columnError;
}

// Coordonnées −0,0 (K-8) des maillages des 56 lignes des deux tables figées,
// au compte de sommets figé : aucune dans le maillage public, que le puits
// rend +0,0 ; dans le maillage de l'oracle codé à la main, 34 sur la ligne 21
// et 72 sur la ligne 22 de la table Vignole (ornement corinthien Light et
// Heavy, axe y), aucune sur les 20 autres. Ce compte justifie les vertexBytes
// des lignes 21 et 22 (K-15) ; l'oracle ne connaît que Vignole.
TEST (TEST_cgarchi_column_grammar_references, the_negative_zeros_of_the_frozen_rows_are_counted)
{
	std::size_t rows = 0;
	for (const bool vignole : {true, false})
	{
		const std::vector<Configuration> &table = vignole ? VignoleRows () : OtherSourceRows ();
		for (std::size_t i = 0; i < table.size (); ++i)
		{
			const Configuration &c = table[i];
			SCOPED_TRACE (Label (c));
			const ClassicalColumnSettings s = SettingsOf (c);
			const std::unique_ptr<Mesh> mesh = cgarchi::BuildClassicalColumnMesh (s);
			ASSERT_TRUE (mesh);
			EXPECT_EQ (mesh->GetNVertices (), c.frozenVertices);
			EXPECT_EQ (CountNegativeZeros (*mesh).Total (), 0u);
			++rows;
			if (!vignole)
				continue;
			const std::size_t expected = i + 1 == 21 ? 34u : i + 1 == 22 ? 72u : 0u;
			const NegativeZeros oracle = CountNegativeZeros (*HandCodedMesh (s));
			EXPECT_EQ (oracle.Total (), expected);
			EXPECT_EQ (oracle.axis[1], expected);
		}
	}
	EXPECT_EQ (rows, 56u);
}

// Toscan à trois modules et trois finesses (TuscanMatrix) : profil public égal
// au bit à l'oracle, maillage public égal par valeur des float (±0 confondus).
TEST (TEST_cgarchi_column_grammar_references, the_tuscan_matrix_equals_the_hand_coded_oracle)
{
	const std::vector<ClassicalColumnSettings> matrix = TuscanMatrix ();
	ASSERT_EQ (matrix.size (), 36u);
	for (const ClassicalColumnSettings &s : matrix)
	{
		SCOPED_TRACE (Describe (s));
		cl::ColumnProfile profile;
		const std::unique_ptr<Mesh> mesh = cgarchi::BuildClassicalColumnMesh (s, &profile);
		ASSERT_TRUE (mesh);
		EXPECT_EQ (ProfileBitDifference (profile, HandCodedProfile (s)), "");
		EXPECT_EQ (ProfileBitDifference (cl::BuildColumnProfile (VignoleOrder (s.order), OptionsOf (s)), HandCodedProfile (s)), "");
		EXPECT_EQ (MeshValueDifference (*mesh, *HandCodedMesh (s)), "");
	}
}

// Profils publics égaux au bit à l'oracle sur ProfileMatrix (256
// configurations, enveloppe, cannelures et section dorique comprises).
TEST (TEST_cgarchi_column_grammar_references, the_profile_matrix_equals_the_hand_coded_oracle)
{
	const std::vector<ClassicalColumnSettings> matrix = ProfileMatrix ();
	ASSERT_EQ (matrix.size (), 256u);
	for (const ClassicalColumnSettings &s : matrix)
	{
		SCOPED_TRACE (Describe (s));
		EXPECT_EQ (ProfileBitDifference (cl::BuildColumnProfile (VignoleOrder (s.order), OptionsOf (s)), HandCodedProfile (s)), "");
	}
}

// Maillages publics égaux par valeur des float à l'oracle sur ProfileMatrix ×
// capitalOrnaments {none, light, heavy, sculpted} : 1 024 maillages.
TEST (TEST_cgarchi_column_grammar_references, the_meshes_of_the_profile_matrix_and_ornaments_equal_the_hand_coded_oracle)
{
	std::size_t meshes = 0;
	for (ClassicalColumnSettings s : ProfileMatrix ())
		for (int ornaments = 0; ornaments < cgarchi::kCapitalOrnamentsCount; ++ornaments)
		{
			s.capitalOrnaments = ornaments;
			SCOPED_TRACE (Describe (s));
			const std::unique_ptr<Mesh> mesh = cgarchi::BuildClassicalColumnMesh (s);
			ASSERT_TRUE (mesh);
			EXPECT_EQ (MeshValueDifference (*mesh, *HandCodedMesh (s)), "");
			++meshes;
		}
	EXPECT_EQ (meshes, 1024u);
}

// Conflits de plan du maillage public égaux, champ par champ et au bit, à ceux
// du profil de l'oracle (FindPlanConflicts) ; les trois jonctions croisées
// connues de Vignole.
TEST (TEST_cgarchi_column_grammar_references, the_plan_conflicts_are_those_of_the_hand_coded_oracle)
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
				ASSERT_TRUE (cgarchi::BuildClassicalColumnMesh (s, nullptr, &actual));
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
					junctions.insert (VignoleOrder (o).key + " : " + actual[i].lower + " | " + actual[i].upper);
				}
				total += actual.size ();
			}
	EXPECT_EQ (junctions.size (), 3u) << [&] {
		std::string all;
		for (const std::string &j : junctions)
			all += j + "\n";
		return all;
	} ();
	EXPECT_GT (total, 0u);
}

// L'ornement corinthien n'est construit qu'au corinthien, volutes cochées et
// niveau d'ornement non nul, et il croît strictement de None à Light puis à
// Heavy, puis a Sculpted (F, E, C, D et G de Heavy ; V et H plus fines,
// registre AC-102) ; ailleurs le compte de faces ne
// dépend pas du niveau.
TEST (TEST_cgarchi_column_grammar_references, the_corinthian_ornament_is_built_only_when_volutes_and_detail_allow)
{
	const auto faces = [] (const ClassicalColumnSettings &s) { return cgarchi::BuildClassicalColumnMesh (s)->GetNFaces (); };
	for (int o = 0; o < cl::kOrderCount; ++o)
	{
		SCOPED_TRACE (VignoleOrder (o).key);
		ClassicalColumnSettings s = LightSettings (o);
		s.volutes = true;
		s.capitalOrnaments = 0;
		const unsigned withoutOrnament = faces (s);
		unsigned previous = withoutOrnament;
		for (int ornaments = 1; ornaments < cgarchi::kCapitalOrnamentsCount; ++ornaments)
		{
			s.capitalOrnaments = ornaments;
			const unsigned count = faces (s);
			if (o == static_cast<int> (cl::Order::Corinthian))
			{
				EXPECT_GT (count, previous) << ornaments;
				previous = count;
			}
			else
				EXPECT_EQ (count, withoutOrnament) << ornaments;
		}
	}
	ClassicalColumnSettings c = LightSettings (static_cast<int> (cl::Order::Corinthian));
	c.volutes = false;
	c.capitalOrnaments = 0;
	const unsigned bare = faces (c);
	for (int ornaments = 1; ornaments < cgarchi::kCapitalOrnamentsCount; ++ornaments)
	{
		c.capitalOrnaments = ornaments;
		EXPECT_EQ (faces (c), bare) << ornaments;
	}
}

// Mot `ornements` de colonne.acanthe (registres AC-84 et AC-102) : Sculpted
// s'écrit `sculpte` et rend son propre maillage, plus fin que celui de
// `lourd` sur les feuilles F et E, les volutes et les hélices (220 080 faces de plus) ; un mot hors de la liste du
// terminal est refusé par le terminal, liste attendue comprise ; une grammaire
// externe dont l'énumération n'a pas `sculpte` refuse Sculpted à
// l'instanciation du paramètre (Dt-55) et accepte toujours Heavy.
TEST (TEST_cgarchi_column_grammar_references, the_acanthus_terminal_reads_sculpte_and_refuses_an_unknown_word)
{
	ClassicalColumnSettings heavy = LightSettings (static_cast<int> (cl::Order::Corinthian));
	heavy.capitalOrnaments = static_cast<int> (cl::OrnamentDetail::Heavy);
	ClassicalColumnSettings sculpted = heavy;
	sculpted.capitalOrnaments = static_cast<int> (cl::OrnamentDetail::Sculpted);
	EXPECT_EQ (sg::ColumnMeshParameters (VignoleOrder (sculpted.order), sculpted).at ("ornements"), "sculpte");
	EXPECT_EQ (sg::ColumnMeshParameters (VignoleOrder (heavy.order), heavy).at ("ornements"), "lourd");
	const std::unique_ptr<Mesh> heavyMesh = sg::BuildColumnGrammarMesh (heavy);
	const std::unique_ptr<Mesh> sculptedMesh = sg::BuildColumnGrammarMesh (sculpted);
	ASSERT_TRUE (heavyMesh && sculptedMesh);
	EXPECT_NE (MeshValueDifference (*sculptedMesh, *heavyMesh), "");
	EXPECT_EQ (sculptedMesh->GetNFaces () - heavyMesh->GetNFaces (), 220080);

	const auto replaced = [] (const std::string &from, const std::string &to) {
		std::string text (sg::ColumnOrdersGrammarText ());
		const std::size_t at = text.find (from);
		EXPECT_NE (at, std::string::npos) << from;
		EXPECT_EQ (text.find (from, at + 1), std::string::npos) << from;
		return at == std::string::npos ? text : text.replace (at, from.size (), to);
	};
	const std::shared_ptr<const sg::GrammarTree> unknownWord =
	    sg::LoadColumnGrammar (replaced ("colonne.acanthe(p9, ornements)", "colonne.acanthe(p9, \"moyen\")"), "mot_inconnu.grammar");
	const std::string refused = ErrorOf ([&] { sg::BuildColumnGrammarMesh (unknownWord, heavy); });
	EXPECT_EQ (refused.rfind ("mot_inconnu.grammar, l. ", 0), 0u) << refused;
	EXPECT_NE (refused.find ("ornements \"moyen\" : aucun, leger, lourd ou sculpte attendu"), std::string::npos) << refused;

	const std::shared_ptr<const sg::GrammarTree> threeWords = sg::LoadColumnGrammar (
	    replaced ("enum { aucun, leger, lourd, sculpte }", "enum { aucun, leger, lourd }"), "trois_niveaux.grammar");
	const std::string withoutSculpte = ErrorOf ([&] { sg::BuildColumnGrammarMesh (threeWords, sculpted); });
	EXPECT_EQ (withoutSculpte.rfind ("trois_niveaux.grammar, l. ", 0), 0u) << withoutSculpte;
	EXPECT_NE (withoutSculpte.find ("'ornements'"), std::string::npos) << withoutSculpte;
	EXPECT_NE (withoutSculpte.find ("sculpte"), std::string::npos) << withoutSculpte;
	EXPECT_EQ (ErrorOf ([&] { sg::BuildColumnGrammarMesh (threeWords, heavy); }), "");
}

// Parametre `debord_becs` (lot P, registre AC-97) : ColumnMeshParameters ne le
// transmet que hors de 0 ; une grammaire externe qui ne le declare pas rend au
// defaut le maillage de la grammaire embarquee, et refuse un debord par un
// message qui nomme le reglage et le parametre a declarer ; le terminal refuse
// un debord hors de [0, 1] ; un reglage hors de [0, 1] ou NaN est refuse avant
// la derivation ; une grammaire qui le declare sans le passer a
// colonne.acanthe, ou lui passe une autre valeur, est refusee apres la
// derivation si l'ornement est construit ; la chaine transmise porte le float
// au bit pres (0,1).
TEST (TEST_cgarchi_column_grammar_references, the_beak_overhang_reaches_the_grammar_only_when_requested)
{
	ClassicalColumnSettings light = LightSettings (static_cast<int> (cl::Order::Corinthian));
	light.capitalOrnaments = static_cast<int> (cl::OrnamentDetail::Light);
	ClassicalColumnSettings overhang = light;
	overhang.beakOverhang = 0.5f;
	const cl::OrderData &order = VignoleOrder (light.order);
	EXPECT_EQ (sg::ColumnMeshParameters (order, light).count ("debord_becs"), 0u);
	ASSERT_EQ (sg::ColumnMeshParameters (order, overhang).count ("debord_becs"), 1u);
	EXPECT_EQ (sg::ColumnMeshParameters (order, overhang).at ("debord_becs"), "0.5");
	for (const float bad : {-0.25f, 1.5f, std::numeric_limits<float>::quiet_NaN ()})
	{
		ClassicalColumnSettings s = light;
		s.beakOverhang = bad;
		SCOPED_TRACE (std::to_string (bad));
		const std::string error = ErrorOf ([&] { sg::ColumnMeshParameters (order, s); });
		EXPECT_EQ (error.rfind ("ColumnMeshParameters : beakOverhang ", 0), 0u) << error;
		EXPECT_NE (error.find (" hors de [0, 1]"), std::string::npos) << error;
	}

	const auto replaced = [] (std::string text, const std::string &from, const std::string &to) {
		const std::size_t at = text.find (from);
		EXPECT_NE (at, std::string::npos) << from;
		EXPECT_EQ (text.find (from, at + 1), std::string::npos) << from;
		return at == std::string::npos ? text : text.replace (at, from.size (), to);
	};
	const std::string declaration =
	    "param debord_becs real 0..1 = 0 \"debord des becs des feuilles F et E : 0, saillie de Vignole ; 1, plans des cornes "
	    "de l'abaque (cloture)\"\n";
	const std::string argument = "    debord_becs = debord_becs ratio\n";
	std::string text (sg::ColumnOrdersGrammarText ());
	text.erase (std::remove (text.begin (), text.end (), '\r'), text.end ());
	const std::string without = replaced (replaced (text, declaration, ""), argument, "");
	const std::shared_ptr<const sg::GrammarTree> older = sg::LoadColumnGrammar (without, "sans_debord.grammar");

	const std::unique_ptr<Mesh> embedded = sg::BuildColumnGrammarMesh (light);
	const std::unique_ptr<Mesh> external = sg::BuildColumnGrammarMesh (older, light);
	ASSERT_TRUE (embedded && external);
	EXPECT_EQ (MeshValueDifference (*external, *embedded), "");
	const std::unique_ptr<Mesh> moved = sg::BuildColumnGrammarMesh (overhang);
	ASSERT_TRUE (moved);
	EXPECT_NE (MeshValueDifference (*moved, *embedded), "");

	const std::string refused = ErrorOf ([&] { sg::BuildColumnGrammarMesh (older, overhang); });
	EXPECT_EQ (refused,
	           "BuildClassicalColumnMesh : sans_debord.grammar : Leaf tip overhang (beakOverhang 0.5) demande, mais la grammaire "
	           "ne declare pas le parametre 'debord_becs' : le declarer (param debord_becs real 0..1 = 0) et le passer a "
	           "colonne.acanthe, ou laisser beakOverhang a 0");

	// Declare sans etre passe a colonne.acanthe : refuse apres la derivation, le debord n'ayant pas d'effet.
	const std::shared_ptr<const sg::GrammarTree> unused =
	    sg::LoadColumnGrammar (replaced (text, argument, ""), "debord_non_passe.grammar");
	const std::unique_ptr<Mesh> unusedDefault = sg::BuildColumnGrammarMesh (unused, light);
	ASSERT_TRUE (unusedDefault);
	EXPECT_EQ (MeshValueDifference (*unusedDefault, *embedded), "");
	EXPECT_EQ (ErrorOf ([&] { sg::BuildColumnGrammarMesh (unused, overhang); }),
	           "BuildClassicalColumnMesh : debord_non_passe.grammar : Leaf tip overhang (beakOverhang 0.5) demande, mais "
	           "colonne.acanthe recoit debord_becs 0 : lui passer debord_becs = debord_becs ratio, ou laisser beakOverhang a 0");
	const std::shared_ptr<const sg::GrammarTree> fixed =
	    sg::LoadColumnGrammar (replaced (text, argument, "    debord_becs = 0.25 ratio\n"), "debord_fixe.grammar");
	EXPECT_EQ (ErrorOf ([&] { sg::BuildColumnGrammarMesh (fixed, overhang); }),
	           "BuildClassicalColumnMesh : debord_fixe.grammar : Leaf tip overhang (beakOverhang 0.5) demande, mais "
	           "colonne.acanthe recoit debord_becs 0.25 : lui passer debord_becs = debord_becs ratio, ou laisser beakOverhang a 0");
	// Hors du corinthien, aucun appel de colonne.acanthe ne construit d'ornement : rien a verifier.
	ClassicalColumnSettings ionic = LightSettings (static_cast<int> (cl::Order::Ionic));
	ionic.beakOverhang = 0.5f;
	EXPECT_EQ (ErrorOf ([&] { sg::BuildColumnGrammarMesh (unused, ionic); }), "");

	// Valeur non dyadique : la chaine porte le float au bit pres (max_digits10 du double), et la derivation la
	// transmet telle quelle (le controle apres derivation compare au bit pres).
	ClassicalColumnSettings tenth = light;
	tenth.beakOverhang = 0.1f;
	const std::string carried = sg::ColumnMeshParameters (order, tenth).at ("debord_becs");
	EXPECT_EQ (carried, "0.10000000149011612");
	const double reread = std::strtod (carried.c_str (), nullptr);
	const double expected = static_cast<double> (0.1f);
	EXPECT_EQ (std::memcmp (&reread, &expected, sizeof reread), 0) << carried;
	EXPECT_EQ (ErrorOf ([&] { sg::BuildColumnGrammarMesh (tenth); }), "");

	const std::shared_ptr<const sg::GrammarTree> tooFar =
	    sg::LoadColumnGrammar (replaced (text, argument, "    debord_becs = 2 ratio\n"), "debord_2.grammar");
	const std::string terminal = ErrorOf ([&] { sg::BuildColumnGrammarMesh (tooFar, light); });
	EXPECT_EQ (terminal.rfind ("debord_2.grammar, l. ", 0), 0u) << terminal;
	EXPECT_NE (terminal.find ("'debord_becs' : reel de [0, 1] attendu"), std::string::npos) << terminal;
}

// Parametre `vrilles` (lots 7 et P, registre AC-110), sur le modele de
// debord_becs : ColumnMeshParameters ne le transmet que si cornerTendrils ; une
// grammaire externe qui ne le declare pas rend au defaut le maillage de la
// grammaire embarquee, et refuse les vrilles par un message qui nomme le
// reglage et le parametre a declarer ; le terminal refuse une valeur autre que
// 0 ou 1 ; une grammaire qui le declare sans le passer a colonne.acanthe est
// refusee apres la derivation si l'ornement est construit ; la grammaire
// embarquee construit les vrilles demandees.
TEST (TEST_cgarchi_column_grammar_references, the_corner_tendrils_reach_the_grammar_only_when_requested)
{
	ClassicalColumnSettings light = LightSettings (static_cast<int> (cl::Order::Corinthian));
	light.capitalOrnaments = static_cast<int> (cl::OrnamentDetail::Light);
	ClassicalColumnSettings tendrils = light;
	tendrils.cornerTendrils = true;
	const cl::OrderData &order = VignoleOrder (light.order);
	EXPECT_EQ (sg::ColumnMeshParameters (order, light).count ("vrilles"), 0u);
	ASSERT_EQ (sg::ColumnMeshParameters (order, tendrils).count ("vrilles"), 1u);
	EXPECT_EQ (sg::ColumnMeshParameters (order, tendrils).at ("vrilles"), "1");

	const auto replaced = [] (std::string text, const std::string &from, const std::string &to) {
		const std::size_t at = text.find (from);
		EXPECT_NE (at, std::string::npos) << from;
		EXPECT_EQ (text.find (from, at + 1), std::string::npos) << from;
		return at == std::string::npos ? text : text.replace (at, from.size (), to);
	};
	const std::string declaration =
	    "param vrilles int 0..1 = 0 \"vrille sous chaque corne de l'abaque du corinthien : 0, aucune (Vignole) ; 1, une par "
	    "corne (cloture)\"\n";
	const std::string argument = "    vrilles = vrilles 1\n";
	std::string text (sg::ColumnOrdersGrammarText ());
	text.erase (std::remove (text.begin (), text.end (), '\r'), text.end ());
	const std::shared_ptr<const sg::GrammarTree> older =
	    sg::LoadColumnGrammar (replaced (replaced (text, declaration, ""), argument, ""), "sans_vrilles.grammar");

	const std::unique_ptr<Mesh> embedded = sg::BuildColumnGrammarMesh (light);
	const std::unique_ptr<Mesh> external = sg::BuildColumnGrammarMesh (older, light);
	ASSERT_TRUE (embedded && external);
	EXPECT_EQ (MeshValueDifference (*external, *embedded), "");
	const std::unique_ptr<Mesh> grown = sg::BuildColumnGrammarMesh (tendrils);
	ASSERT_TRUE (grown);
	EXPECT_GT (grown->GetNFaces (), embedded->GetNFaces ());

	EXPECT_EQ (ErrorOf ([&] { sg::BuildColumnGrammarMesh (older, tendrils); }),
	           "BuildClassicalColumnMesh : sans_vrilles.grammar : Corner tendrils (cornerTendrils) demande, mais la grammaire "
	           "ne declare pas le parametre 'vrilles' : le declarer (param vrilles int 0..1 = 0) et le passer a "
	           "colonne.acanthe, ou laisser cornerTendrils a false");

	const std::shared_ptr<const sg::GrammarTree> unused =
	    sg::LoadColumnGrammar (replaced (text, argument, ""), "vrilles_non_passees.grammar");
	const std::unique_ptr<Mesh> unusedDefault = sg::BuildColumnGrammarMesh (unused, light);
	ASSERT_TRUE (unusedDefault);
	EXPECT_EQ (MeshValueDifference (*unusedDefault, *embedded), "");
	EXPECT_EQ (ErrorOf ([&] { sg::BuildColumnGrammarMesh (unused, tendrils); }),
	           "BuildClassicalColumnMesh : vrilles_non_passees.grammar : Corner tendrils (cornerTendrils) demande, mais "
	           "colonne.acanthe recoit vrilles 0 : lui passer vrilles = vrilles 1, ou laisser cornerTendrils a false");
	ClassicalColumnSettings ionic = LightSettings (static_cast<int> (cl::Order::Ionic));
	ionic.cornerTendrils = true;
	EXPECT_EQ (ErrorOf ([&] { sg::BuildColumnGrammarMesh (unused, ionic); }), "");

	const std::shared_ptr<const sg::GrammarTree> two =
	    sg::LoadColumnGrammar (replaced (text, argument, "    vrilles = 2 1\n"), "vrilles_2.grammar");
	const std::string terminal = ErrorOf ([&] { sg::BuildColumnGrammarMesh (two, light); });
	EXPECT_EQ (terminal.rfind ("vrilles_2.grammar, l. ", 0), 0u) << terminal;
	EXPECT_NE (terminal.find ("'vrilles' : 0 ou 1 attendu"), std::string::npos) << terminal;
}

// Parametre `helices_jointives` (registre AC-111), sur le modele de vrilles :
// ColumnMeshParameters ne le transmet que si jointHelices ; une grammaire
// externe qui ne le declare pas rend au defaut le maillage de la grammaire
// embarquee, et refuse les helices jointives par un message qui nomme le reglage
// et le parametre a declarer ; le terminal refuse une valeur autre que 0 ou 1 ;
// une grammaire qui le declare sans le passer a colonne.acanthe est refusee apres
// la derivation si l'ornement est construit ; la grammaire embarquee construit les
// helices jointives demandees (maillage different, meme nombre de faces).
TEST (TEST_cgarchi_column_grammar_references, the_joint_helices_reach_the_grammar_only_when_requested)
{
	ClassicalColumnSettings light = LightSettings (static_cast<int> (cl::Order::Corinthian));
	light.capitalOrnaments = static_cast<int> (cl::OrnamentDetail::Light);
	ClassicalColumnSettings joint = light;
	joint.jointHelices = true;
	const cl::OrderData &order = VignoleOrder (light.order);
	EXPECT_EQ (sg::ColumnMeshParameters (order, light).count ("helices_jointives"), 0u);
	ASSERT_EQ (sg::ColumnMeshParameters (order, joint).count ("helices_jointives"), 1u);
	EXPECT_EQ (sg::ColumnMeshParameters (order, joint).at ("helices_jointives"), "1");

	const auto replaced = [] (std::string text, const std::string &from, const std::string &to) {
		const std::size_t at = text.find (from);
		EXPECT_NE (at, std::string::npos) << from;
		EXPECT_EQ (text.find (from, at + 1), std::string::npos) << from;
		return at == std::string::npos ? text : text.replace (at, from.size (), to);
	};
	const std::string declaration =
	    "param helices_jointives int 0..1 = 0 \"helices du corinthien : 0, jour de la paire de la pl. XXVI (Vignole) ; 1, "
	    "jointives, jour c / 2 (cloture)\"\n";
	const std::string argument = "    helices_jointives = helices_jointives 1\n";
	std::string text (sg::ColumnOrdersGrammarText ());
	text.erase (std::remove (text.begin (), text.end (), '\r'), text.end ());
	const std::shared_ptr<const sg::GrammarTree> older =
	    sg::LoadColumnGrammar (replaced (replaced (text, declaration, ""), argument, ""), "sans_jointives.grammar");

	const std::unique_ptr<Mesh> embedded = sg::BuildColumnGrammarMesh (light);
	const std::unique_ptr<Mesh> external = sg::BuildColumnGrammarMesh (older, light);
	ASSERT_TRUE (embedded && external);
	EXPECT_EQ (MeshValueDifference (*external, *embedded), "");
	const std::unique_ptr<Mesh> joined = sg::BuildColumnGrammarMesh (joint);
	ASSERT_TRUE (joined);
	EXPECT_NE (MeshValueDifference (*joined, *embedded), "");

	EXPECT_EQ (ErrorOf ([&] { sg::BuildColumnGrammarMesh (older, joint); }),
	           "BuildClassicalColumnMesh : sans_jointives.grammar : Joint helices (jointHelices) demande, mais la grammaire "
	           "ne declare pas le parametre 'helices_jointives' : le declarer (param helices_jointives int 0..1 = 0) et le "
	           "passer a colonne.acanthe, ou laisser jointHelices a false");

	const std::shared_ptr<const sg::GrammarTree> unused =
	    sg::LoadColumnGrammar (replaced (text, argument, ""), "jointives_non_passees.grammar");
	const std::unique_ptr<Mesh> unusedDefault = sg::BuildColumnGrammarMesh (unused, light);
	ASSERT_TRUE (unusedDefault);
	EXPECT_EQ (MeshValueDifference (*unusedDefault, *embedded), "");
	EXPECT_EQ (ErrorOf ([&] { sg::BuildColumnGrammarMesh (unused, joint); }),
	           "BuildClassicalColumnMesh : jointives_non_passees.grammar : Joint helices (jointHelices) demande, mais "
	           "colonne.acanthe recoit helices_jointives 0 : lui passer helices_jointives = helices_jointives 1, ou laisser "
	           "jointHelices a false");
	ClassicalColumnSettings ionic = LightSettings (static_cast<int> (cl::Order::Ionic));
	ionic.jointHelices = true;
	EXPECT_EQ (ErrorOf ([&] { sg::BuildColumnGrammarMesh (unused, ionic); }), "");

	const std::shared_ptr<const sg::GrammarTree> two =
	    sg::LoadColumnGrammar (replaced (text, argument, "    helices_jointives = 2 1\n"), "jointives_2.grammar");
	const std::string terminal = ErrorOf ([&] { sg::BuildColumnGrammarMesh (two, light); });
	EXPECT_EQ (terminal.rfind ("jointives_2.grammar, l. ", 0), 0u) << terminal;
	EXPECT_NE (terminal.find ("'helices_jointives' : 0 ou 1 attendu"), std::string::npos) << terminal;
}

// Profils des autres sources par BuildColumnProfile : Palladio toscan à
// piédestal de 480 parties (piédestal 60, base 30, fût 360, chapiteau 30) ;
// refus nommés par leur bloc, leur raison et leur pointeur (piédestal en
// lacune de Serlio, fut_haut retiré du fichier de Palladio : contrôle de
// colonne.fut, K-14) ; l'entablement seul de Serlio ne lit pas le piédestal en
// lacune.
TEST (TEST_cgarchi_column_grammar_references, the_profiles_of_the_other_sources_derive_or_name_their_block)
{
	const auto options = [] (cl::Order order, bool pedestal, bool entablature) {
		cl::ColumnOptions o;
		o.order = order;
		o.pedestal = pedestal;
		o.entablature = entablature;
		return o;
	};
	const auto endsWith = [] (const std::string &error, const std::string &tail) {
		return error.size () >= tail.size () && error.compare (error.size () - tail.size (), tail.size (), tail) == 0;
	};

	const cl::OrderData &palladio = cl::ClassicalOrders (cl::OrderSource::Palladio).Get (cl::Order::Tuscan);
	ASSERT_EQ (ErrorOf ([&] { cl::BuildColumnProfile (palladio, options (cl::Order::Tuscan, false, false)); }), "");
	EXPECT_NEAR (cl::BuildColumnProfile (palladio, options (cl::Order::Tuscan, true, false)).height, 480.0, 1e-9);

	const cl::OrderData &serlio = cl::ClassicalOrders (cl::OrderSource::Serlio).Get (cl::Order::Tuscan);
	EXPECT_EQ (ErrorOf ([&] { cl::BuildColumnProfile (serlio, options (cl::Order::Tuscan, false, true)); }), "");
	const std::string pedestal = ErrorOf ([&] { cl::BuildColumnProfile (serlio, options (cl::Order::Tuscan, true, false)); });
	EXPECT_TRUE (endsWith (pedestal, "serlio toscan : configuration indisponible : bloc piedestal : saillie null "
	                                 "(/ordres/toscan/blocs/piedestal/membres[0]/saillie)"))
	    << pedestal;
	EXPECT_EQ (ErrorOf ([&] { cl::BuildEntablatureProfile (serlio, options (cl::Order::Tuscan, true, true)); }), "");

	nlohmann::json document = nlohmann::json::parse (std::string (cgarchi::ClassicalOrdersJson (cl::OrderSource::Palladio)));
	nlohmann::json &tuscan = document["ordres"]["toscan"];
	tuscan["blocs"].erase ("fut_haut");
	nlohmann::json &sequence = tuscan["ordre_des_blocs_de_haut_en_bas"];
	sequence.erase (std::find (sequence.begin (), sequence.end (), "fut_haut"));
	const cl::OrdersData withoutTop = cl::ParseAuthorOrders (cl::OrderSource::Palladio, document.dump ());
	ASSERT_EQ (withoutTop.Get (cl::Order::Tuscan).FindBlock ("fut_haut"), nullptr);
	const std::string absent =
	    ErrorOf ([&] { cl::BuildColumnProfile (withoutTop.Get (cl::Order::Tuscan), options (cl::Order::Tuscan, false, false)); });
	EXPECT_TRUE (endsWith (absent, "palladio toscan : configuration indisponible : bloc fut_haut : bloc absent du fichier "
	                               "(/ordres/toscan/blocs/fut_haut)"))
	    << absent;
}

// ===========================================================================
//  Instruments à la demande
// ===========================================================================

// Cas négatif de l'instrument R-Z0 : sur un maillage dont les zéros sont tous
// positifs, il compte 0 ; après injection d'un seul −0,0, il compte 1, sur l'axe
// injecté.
TEST (TEST_cgarchi_column_grammar_references, DISABLED_the_negative_zero_counter_sees_one_injected_negative_zero)
{
	const std::unique_ptr<Mesh> mesh = cgarchi::BuildClassicalColumnMesh (ClassicalColumnSettings {});
	std::vector<float> vertices = mesh->GetVertices ();
	for (float &c : vertices)
		if (c == 0.f)
			c = 0.f;
	ASSERT_EQ (mesh->SetVertices (vertices), 0);
	ASSERT_EQ (CountNegativeZeros (*mesh).Total (), 0u);

	const std::size_t injected = 3 * (mesh->GetNVertices () / 2) + 1;
	ASSERT_NE (vertices[injected], 0.f);
	vertices[injected] = -0.f;
	ASSERT_EQ (mesh->SetVertices (vertices), 0);
	const NegativeZeros z = CountNegativeZeros (*mesh);
	std::printf ("R-Z0 cas negatif : composante %zu injectee, compte x %zu y %zu z %zu total %zu\n", injected, z.axis[0],
	             z.axis[1], z.axis[2], z.Total ());
	EXPECT_EQ (z.Total (), 1u);
	EXPECT_EQ (z.axis[1], 1u);
}

// Temps des points d'entrée publics (K-9) : réglages de bench/bench_classical.cpp
// (BM_ClassicalColumn_Levels, BM_ClassicalColumn_Mesh : ordres 0, 2, 4,
// réglages par défaut), le pire cas corinthien Heavy, les profils
// (BuildColumnProfile) et l'entablement filé de la colonnade
// (BuildEntablatureProfile, surcharges de saillie). Neuf passes.
TEST (TEST_cgarchi_column_grammar_references, DISABLED_time_the_column_entry_points)
{
	constexpr int kPasses = 9;
	for (const int order : {0, 2, 4})
	{
		ClassicalColumnSettings s;
		s.order = order;
		const std::string suffix = " ordre " + std::to_string (order);
		Time ("ComputeClassicalColumnLevels" + suffix, 200, kPasses,
		      [&] { EXPECT_GT (cgarchi::ComputeClassicalColumnLevels (s).top, 0.0); });
		Time ("BuildClassicalColumnMesh" + suffix, 50, kPasses,
		      [&] { EXPECT_GT (cgarchi::BuildClassicalColumnMesh (s)->GetNFaces (), 0u); });
		const cl::OrderData &data = VignoleOrder (order);
		const cl::ColumnOptions options = cl::detail::ColumnOptionsOf (data, s);
		Time ("BuildColumnProfile" + suffix, 200, kPasses,
		      [&] { EXPECT_FALSE (cl::BuildColumnProfile (data, options).vertices.empty ()); });
	}

	ClassicalColumnSettings heavy;
	heavy.order = 3;
	heavy.capitalOrnaments = 2;
	Time ("BuildClassicalColumnMesh Heavy", 1, kPasses,
	      [&] { EXPECT_GT (cgarchi::BuildClassicalColumnMesh (heavy)->GetNFaces (), 0u); });

	for (const int order : {1, 3})
	{
		const cl::OrderData &data = VignoleOrder (order);
		cl::ColumnOptions options;
		options.order = data.order;
		const std::vector<cl::BandOverride> overrides = cl::OrnamentBackOverrides (data);
		Time ("BuildEntablatureProfile ordre " + std::to_string (order), 200, kPasses,
		      [&] { EXPECT_FALSE (cl::BuildEntablatureProfile (data, options, overrides).vertices.empty ()); });
	}
}
