// Coordonnees de texture et images de l'architecture romane (romanesque_uv.h,
// romanesque_materials.h, textures/romanesque_textures.h), sur l'eglise, la
// basilique, l'eglise voutee et celle de Provence :
//   une coordonnee finie par coin, aucune en Yes et No, meme geometrie qu'en Yes ;
//   echelle et orientation, mesurees sur chaque triangle ;
//   assises : V = -z et U continue d'une piece a l'autre ; cintres sans rupture ;
//   bois : U suit la longueur de chaque piece, inclinee ou non ;
//   tuiles : V descend la pente de chaque type de toit, raccord du demi-cone ;
//   GLB : TEXCOORD_0, et une image par matiere qui en a une ;
//   images absentes, refusees ou ramenees a une couleur unie.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <functional>
#include <map>
#include <random>
#include <set>
#include <stdexcept>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include <cgarchi/parameterized_romanesque_basilica.h>
#include <cgarchi/parameterized_romanesque_church.h>
#include <cgarchi/parameterized_romanesque_provence.h>
#include <cgarchi/parameterized_romanesque_vaulted.h>
#include <cgarchi/romanesque_materials.h>
#include <cgarchi/romanesque_uv.h>
#include <cgarchi/textures/romanesque_textures.h>

#include "../src/cgmesh/material.h"
#include "../src/cgmesh/material_pbr.h"
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/mesh_crease_normals.h"
#include "../src/cgmesh/mesh_io.h"
#include "romanesque_church_forms.h"
#include "romanesque_decor_checks.h"
#include "romanesque_fitting_checks.h"
#include "romanesque_matter_checks.h"
#include "romanesque_timber_checks.h"

namespace
{

namespace rc = romanesque_checks;
namespace rq = cgarchi::romanesque;
using Church = cgarchi::ParameterizedRomanesqueChurch;
using Basilica = cgarchi::ParameterizedRomanesqueBasilica;
using Provence = cgarchi::ParameterizedRomanesqueProvence;
using Vaulted = cgarchi::ParameterizedRomanesqueVaulted;
using rc::V3;
using rq::Matter;
using P2 = std::array<double, 2>;

constexpr double kPi = 3.14159265358979323846;
constexpr int kYes = 0, kNo = 1, kTextured = 2;

// Images enregistrees pendant la vie de l'objet.
struct ScopedImages
{
	ScopedImages () { cgarchi::UseRomanesqueTextures (); }
	~ScopedImages () { rq::RegisterMatterImages ({}); }
	ScopedImages (const ScopedImages &) = delete;
	ScopedImages &operator= (const ScopedImages &) = delete;
};

struct Case
{
	std::string          name;
	rc::Model            model;
	Mesh                 mesh;
	std::vector<std::array<P2, 3>> uv;   // en metres
};

template <class Shape>
Mesh MeshOf (typename Shape::Settings s, int materials)
{
	Shape shape;
	s.materials = materials;
	shape.SetSettings (s);
	shape.Regenerate ();
	EXPECT_EQ (shape.LastError (), "");
	return *shape.GetMesh ();
}

void ReadUv (Case &c)
{
	ASSERT_EQ (c.mesh.GetNFaces (), c.model.facets.size ()) << c.name;
	for (unsigned f = 0; f < c.mesh.GetNFaces (); ++f)
	{
		const auto face = c.mesh.FaceAt (f);
		ASSERT_TRUE (face->UsesTextureCoordinates ()) << c.name << ", face " << f;
		const double tile = rq::MatterTileMeters (c.model.facets[f].matter);
		std::array<P2, 3> uv {};
		for (unsigned k = 0; k < 3; ++k)
		{
			const int i = face->GetTexCoordIndex (k);
			ASSERT_GE (i, 0) << c.name;
			ASSERT_LT (static_cast<unsigned> (i), c.mesh.GetNTextureCoordinates ()) << c.name;
			for (unsigned a = 0; a < 2; ++a)
			{
				const float x = c.mesh.GetTextureCoordinates ()[2 * static_cast<std::size_t> (i) + a];
				ASSERT_TRUE (std::isfinite (x)) << c.name << ", face " << f;
				uv[k][a] = x * tile;
			}
		}
		c.uv.push_back (uv);
	}
}

std::vector<std::pair<std::string, Church::Settings>> Churches ()
{
	std::vector<std::pair<std::string, Church::Settings>> all;
	for (int belfry = 0; belfry < 3; ++belfry)
	{
		Church::Settings s;
		s.belfry = belfry;
		all.emplace_back ("eglise, clocher " + std::to_string (belfry), s);
	}
	Church::Settings s;
	s.segments = 32;
	all.emplace_back ("eglise, 32 segments", s);
	s = {};
	s.roofSlope = 1.2f;
	all.emplace_back ("eglise, pente 1,2", s);
	s = {};
	s.portalWidth = 2.f;
	all.emplace_back ("eglise, portail de 2 m", s);
	for (auto &[name, settings] : all)
		settings = rc::RoundSettings (settings);
	all.emplace_back ("eglise, sanctuaire carre", Church::Settings ());
	s = {};
	s.belfry = 1;
	all.emplace_back ("eglise, sanctuaire carre et fleche de pierre", s);
	s.spire = 2;
	s.gabledPortal = 0;
	all.emplace_back ("eglise, sanctuaire carre, batiere et portail a pignon", s);
	return all;
}

std::vector<std::pair<std::string, Basilica::Settings>> Basilicas ()
{
	std::vector<std::pair<std::string, Basilica::Settings>> all = {{"basilique", {}}};
	Basilica::Settings s;
	s.bays = 3;
	s.segments = 40;
	s.apseDiameter = 6.f;
	s.apseWindows = 1;
	s.roofSlope = 0.3f;
	s.windowSplay = 2.2f;
	s.portalOrders = 3;
	all.emplace_back ("basilique, 3 travees", s);
	s = {};
	s.pilasterProjection = s.impostProjection = s.buttressProjection = 0.f;
	s.windowSplay = 1.f;
	s.portalOrders = 0;
	all.emplace_back ("basilique sans saillie", s);
	s = {};
	s.cornices = s.stringCourses = s.openingSurrounds = s.quoins = s.doorLeaves = s.glazing = 0;
	all.emplace_back ("basilique, decor de pierre, vantaux et vitrages", s);
	return all;
}

std::vector<std::pair<std::string, Vaulted::Settings>> VaultedChurches ()
{
	std::vector<std::pair<std::string, Vaulted::Settings>> all = {{"voutee", {}}};
	Vaulted::Settings s;
	s.vaultPointedness = 0.5f;
	s.bays = 3;
	s.segments = 40;
	s.apseWindows = 1;
	s.impostProjection = s.buttressProjection = 0.f;
	s.windowSplay = 1.f;
	s.portalOrders = 0;
	all.emplace_back ("voutee, plein cintre, sans saillie", s);
	s = {};
	s.bays = 2;
	s.belfry = 1;
	all.emplace_back ("voutee, tour a cone", s);
	s.spire = 1;
	s.segments = 40;
	all.emplace_back ("voutee, tour a pavillon", s);
	s = {};
	s.bays = 3;
	s.windowPointedness = s.portalPointedness = s.arcadePointedness = 0.71f;
	all.emplace_back ("voutee, baies brisees", s);
	s.windowPointedness = s.portalPointedness = s.arcadePointedness = 1.f;
	s.arcadeSpringing = 9.4f;
	s.belfry = 1;
	all.emplace_back ("voutee, baies en tiers-point, tour", s);
	s = {};
	s.bays = 2;
	s.facade = 1;
	all.emplace_back ("voutee, facade poitevine", s);
	s.windowPointedness = s.portalPointedness = s.arcadePointedness = 0.71f;
	s.belfry = s.spire = 1;
	all.emplace_back ("voutee, facade poitevine brisee, tour a pavillon", s);
	s = {};
	s.bays = 2;
	s.aisleApses = 0;
	all.emplace_back ("voutee, absidioles", s);
	s.segments = 40;
	s.windowPointedness = s.portalPointedness = s.arcadePointedness = 0.71f;
	s.aisleWidth = 4.f;
	s.aisleApseDiameter = 3.2f;
	s.vaultSpringing = 14.f;
	s.outerWallHeight = 13.f;
	all.emplace_back ("voutee, grandes absidioles a baies brisees", s);
	s = {};
	s.bays = 2;
	s.aisleVaults = 1;
	all.emplace_back ("voutee, voutes d'aretes", s);
	s.aisleVaults = 2;
	s.segments = 48;
	s.facade = s.belfry = 1;
	s.aisleApses = 0;
	all.emplace_back ("voutee, voutes d'aretes a doubleaux, facade, tour et absidioles", s);
	return all;
}

std::vector<std::pair<std::string, Provence::Settings>> ProvencalChurches ()
{
	std::vector<std::pair<std::string, Provence::Settings>> all = {{"provence", {}}};
	Provence::Settings s;
	s.bays = 2;
	s.facade = 1;
	s.glazing = 0;
	s.nicheDepth = 0.f;
	s.pilasterProjection = 0.3f;
	s.segments = 64;
	all.emplace_back ("provence, facade nue, murs lisses, vitrages", s);
	return all;
}

bool IsProvencal (const Case &c) { return c.name.rfind ("provence", 0) == 0; }

// Eglise de voutes : sans charpente ; ses seuls bois sont ceux des vantaux et du beffroi.
bool IsVaulted (const Case &c) { return c.name.rfind ("voutee", 0) == 0 || IsProvencal (c); }

const std::vector<Case> &Cases ()
{
	static const std::vector<Case> cases = [] {
		std::vector<Case> all;
		for (auto &[name, s] : Churches ())
		{
			s.materials = kTextured;
			all.push_back ({name, rc::ModelOf (cgarchi::shape_grammar::RomanesqueChurchGrammar (), cgarchi::RomanesqueChurchGrammarParameters (s)), MeshOf<Church> (s, kTextured), {}});
		}
		for (auto &[name, s] : Basilicas ())
		{
			s.materials = kTextured;
			all.push_back ({name, rc::ModelOf (cgarchi::shape_grammar::RomanesqueBasilicaGrammar (), cgarchi::RomanesqueBasilicaGrammarParameters (s)), MeshOf<Basilica> (s, kTextured), {}});
		}
		for (auto &[name, s] : VaultedChurches ())
		{
			s.materials = kTextured;
			all.push_back ({name, rc::ModelOf (cgarchi::shape_grammar::RomanesqueVaultedGrammar (), cgarchi::RomanesqueVaultedGrammarParameters (s)), MeshOf<Vaulted> (s, kTextured), {}});
		}
		for (auto &[name, s] : ProvencalChurches ())
		{
			s.materials = kTextured;
			all.push_back ({name, rc::ModelOf (cgarchi::shape_grammar::RomanesqueProvenceGrammar (), cgarchi::RomanesqueProvenceGrammarParameters (s)), MeshOf<Provence> (s, kTextured), {}});
		}
		for (Case &c : all)
			ReadUv (c);
		return all;
	}();
	return cases;
}

// Derivee de (U, V) dans le plan du triangle : gradients, en metres d'image par metre.
struct Jacobian
{
	V3 du, dv;
};

Jacobian GradientOf (const rc::Facet &f, const std::array<P2, 3> &uv)
{
	const V3 a = rc::Sub (f.p[1], f.p[0]), b = rc::Sub (f.p[2], f.p[0]);
	const double twice = 2.0 * f.area;
	const V3 na = rc::Cross (f.n, a), nb = rc::Cross (f.n, b);
	Jacobian j {};
	for (std::size_t k = 0; k < 3; ++k)
	{
		j.du[k] = ((uv[2][0] - uv[0][0]) * na[k] - (uv[1][0] - uv[0][0]) * nb[k]) / twice;
		j.dv[k] = ((uv[2][1] - uv[0][1]) * na[k] - (uv[1][1] - uv[0][1]) * nb[k]) / twice;
	}
	return j;
}

// Plus petit et plus grand etirement : valeurs singulieres.
std::array<double, 2> Stretch (const Jacobian &j)
{
	const double e = rc::Dot (j.du, j.du), g = rc::Dot (j.dv, j.dv), f = rc::Dot (j.du, j.dv);
	const double mean = (e + g) / 2.0, r = std::hypot ((e - g) / 2.0, f);
	return {std::sqrt (std::max (0.0, mean - r)), std::sqrt (mean + r)};
}

enum class Kind { Flat, Bay, Crown, Dome, Ring, Roll, Round, Basket, Plain };

// Regle de la face, d'apres sa piece, sa matiere et sa forme, jamais d'apres ses UV :
// seuls les appuis et cintres des baies, le demi-cone, les faces en pente des moulures de
// l'abside et le cul-de-four ne sont pas exacts. Verticales, les faces d'une baie sont des
// jambages, ou l'anneau d'un ressaut. Celui-ci est parallele au mur ; au-dessus de la
// naissance, aucun de ses triangles n'a a la fois un bord vertical et un horizontal.
Kind KindOf (const rc::Facet &f)
{
	if (f.terminal == "roman.couronnement")
		return f.matter == Matter::Plaster ? Kind::Dome : f.matter == Matter::Tile ? Kind::Crown : Kind::Flat;
	if (f.terminal == "roman.anneau")
		return std::fabs (f.n[2]) > 1e-6 && std::fabs (f.n[2]) < 1.0 - 1e-6 ? Kind::Ring : Kind::Flat;
	if (f.terminal == "roman.archivolte")
		return f.n[2] > -1.0 + 1e-6 ? Kind::Roll : Kind::Flat;
	// Cloches, battants et yeux des pentures, sans image : seul le sens du repere compte.
	if (f.terminal == "roman.tournee" && !rq::MatterHasImage (f.matter))
		return Kind::Plain;
	if (f.terminal == "roman.tournee" || f.terminal == "roman.chapiteau")
		return std::fabs (f.n[2]) > 1.0 - 1e-6 ? Kind::Flat : f.terminal == "roman.chapiteau" ? Kind::Basket : Kind::Round;
	if (!f.bay)
		return Kind::Flat;
	if (std::fabs (f.n[2]) > 1e-6)
		return Kind::Bay;
	if (f.terminal == "roman.abside" || std::max (std::fabs (f.n[0]), std::fabs (f.n[1])) < 1.0 - 1e-6)
		return Kind::Flat;
	bool upright = false, level = false;
	for (std::size_t k = 0; k < 3; ++k)
	{
		const V3 e = rc::Sub (f.p[(k + 1) % 3], f.p[k]);
		upright = upright || std::hypot (e[0], e[1]) < 1e-5;
		level = level || std::fabs (e[2]) < 1e-5;
	}
	return upright && level ? Kind::Flat : Kind::Bay;
}

std::string GlbJson (const Mesh &mesh)
{
	const std::string bytes = MeshIO::export_glb_bytes (mesh);
	EXPECT_GT (bytes.size (), 20u);
	std::uint32_t length = 0;
	for (int k = 3; k >= 0; --k)
		length = length << 8 | static_cast<unsigned char> (bytes.at (12 + static_cast<std::size_t> (k)));
	return bytes.substr (20, length);
}

std::size_t Count (const std::string &text, const std::string &what)
{
	std::size_t n = 0;
	for (std::size_t at = text.find (what); at != std::string::npos; at = text.find (what, at + 1))
		++n;
	return n;
}

} // namespace


// UV de chaque face, dans le maillage et dans sa copie aux aretes vives, dont les UV
// sont paralleles aux sommets.
TEST (TEST_cgarchi_romanesque_uv, every_corner_has_a_finite_coordinate)
{
	for (const Case &c : Cases ())
	{
		ASSERT_EQ (c.uv.size (), c.model.facets.size ()) << c.name;
		Mesh creased = BuildCreaseSplitMesh (c.mesh, 22.f);
		ASSERT_EQ (creased.GetNFaces (), c.mesh.GetNFaces ());
		ASSERT_EQ (creased.GetTextureCoordinates ().size (), 2 * static_cast<std::size_t> (creased.GetNVertices ())) << c.name;
		double worst = 0.0;
		for (unsigned f = 0; f < creased.GetNFaces (); ++f)
			for (unsigned k = 0; k < 3; ++k)
				for (std::size_t a = 0; a < 2; ++a)
					worst = std::max (worst, std::fabs (creased.GetTextureCoordinates ()[2 * static_cast<std::size_t> (creased.GetFaceVertex (f, k)) + a] *
					                                    rq::MatterTileMeters (c.model.facets[f].matter) - c.uv[f][k][a]));
		EXPECT_LT (worst, 1e-9) << c.name;
	}
}

// Textured : positions, faces et noms de Yes ; ni Yes ni No n'ont d'UV.
TEST (TEST_cgarchi_romanesque_uv, only_the_textured_model_has_coordinates_on_the_same_geometry)
{
	const auto check = [] (const std::string &name, const Mesh &yes, const Mesh &no, const Mesh &textured) {
		for (const Mesh *plain : {&yes, &no})
		{
			EXPECT_EQ (plain->GetNTextureCoordinates (), 0u) << name;
			std::size_t flagged = 0;
			for (unsigned f = 0; f < plain->GetNFaces (); ++f)
				flagged += plain->FaceAt (f)->UsesTextureCoordinates () ? 1 : 0;
			EXPECT_EQ (flagged, 0u) << name;
		}
		EXPECT_EQ (no.GetNMaterials (), 0u);
		EXPECT_EQ (yes.GetVertices (), textured.GetVertices ()) << name;
		ASSERT_EQ (yes.GetNFaces (), textured.GetNFaces ()) << name;
		std::size_t changed = 0;
		for (unsigned f = 0; f < yes.GetNFaces (); ++f)
		{
			for (unsigned k = 0; k < 3; ++k)
				changed += yes.GetFaceVertex (f, k) == textured.GetFaceVertex (f, k) ? 0 : 1;
			changed += yes.GetMaterial (static_cast<unsigned> (yes.GetFaceMaterialId (f)))->GetName () ==
			                   textured.GetMaterial (static_cast<unsigned> (textured.GetFaceMaterialId (f)))->GetName () ? 0 : 1;
		}
		EXPECT_EQ (changed, 0u) << name;
	};
	for (const auto &[name, s] : Churches ())
		check (name, MeshOf<Church> (s, kYes), MeshOf<Church> (s, kNo), MeshOf<Church> (s, kTextured));
	for (const auto &[name, s] : Basilicas ())
		check (name, MeshOf<Basilica> (s, kYes), MeshOf<Basilica> (s, kNo), MeshOf<Basilica> (s, kTextured));
	for (const auto &[name, s] : VaultedChurches ())
		check (name, MeshOf<Vaulted> (s, kYes), MeshOf<Vaulted> (s, kNo), MeshOf<Vaulted> (s, kTextured));
	for (const auto &[name, s] : ProvencalChurches ())
		check (name, MeshOf<Provence> (s, kYes), MeshOf<Provence> (s, kNo), MeshOf<Provence> (s, kTextured));
}

// Le nom et l'ordre des choix : Textured vient en dernier, Yes reste le defaut.
TEST (TEST_cgarchi_romanesque_uv, textured_is_the_last_choice_and_yes_the_default)
{
	EXPECT_EQ (Church::Settings ().materials, kYes);
	EXPECT_EQ (Basilica::Settings ().materials, kYes);
	EXPECT_EQ (Vaulted::Settings ().materials, kYes);
	for (const auto &[index, value] : std::map<int, std::string> {{kYes, "oui"}, {kNo, "non"}, {kTextured, "textures"}})
	{
		Church::Settings church;
		church.materials = index;
		EXPECT_EQ (cgarchi::RomanesqueChurchGrammarParameters (church).at ("materiaux"), value);
		Basilica::Settings basilica;
		basilica.materials = index;
		EXPECT_EQ (cgarchi::RomanesqueBasilicaGrammarParameters (basilica).at ("materiaux"), value);
		Vaulted::Settings vaulted;
		vaulted.materials = index;
		EXPECT_EQ (cgarchi::RomanesqueVaultedGrammarParameters (vaulted).at ("materiaux"), value);
	}
}

// Etirement de l'image sur chaque triangle : 1 sur les plans et les cylindres,
// borne ailleurs. Repere (U, V) indirect vu de dehors sur toutes les faces : V vers
// le bas, jamais de miroir.
TEST (TEST_cgarchi_romanesque_uv, the_scale_is_real_and_never_mirrored)
{
	for (const Case &c : Cases ())
	{
		std::map<Kind, std::array<double, 3>> range;   // moindre, plus grand, aire
		double total = 0.0, exact = 0.0;
		std::size_t mirrored = 0;
		for (std::size_t f = 0; f < c.uv.size (); ++f)
		{
			const rc::Facet &facet = c.model.facets[f];
			const Jacobian j = GradientOf (facet, c.uv[f]);
			mirrored += rc::Dot (rc::Cross (j.du, j.dv), facet.n) < 0.0 ? 0 : 1;
			const std::array<double, 2> s = Stretch (j);
			auto &r = range.try_emplace (KindOf (facet), std::array<double, 3> {1e9, 0.0, 0.0}).first->second;
			r = {std::min (r[0], s[0]), std::max (r[1], s[1]), r[2] + facet.area};
			total += facet.area;
			exact += s[0] > 0.99 && s[1] < 1.01 ? facet.area : 0.0;
		}
		EXPECT_EQ (mirrored, 0u) << c.name;
		// Moindre et plus grand etirement admis. Plans : au plus fort sur les joues des
		// baies de l'abside, coupees par un cylindre a facettes. Cintres : ceux d'un
		// ebrasement, au plus ouvert. Demi-cone : chaque groupe de secteurs porte un nombre entier de canaux, dont
		// l'arrondi etire l'image selon `segments` : 0,849 a 48 secteurs, 1,061 a 20. Corbeille d'un chapiteau : ses triangles
		// plans, sous le milieu de chaque cote, sont les plus inclines ; 1,453 aux colonnettes de l'eglise, 0,520 a 2,036 aux
		// colonnes de la voutee, plus minces pour leur tailloir.
		const std::map<Kind, std::array<double, 2>> limits = {
			{Kind::Flat, {0.999, 1.09}}, {Kind::Bay, {0.69, 1.65}}, {Kind::Crown, IsVaulted (c) ? std::array<double, 2> {0.84, 1.07} : std::array<double, 2> {0.87, 1.02}}, {Kind::Dome, {0.69, 1.40}}, {Kind::Ring, {0.95, 1.11}},
			{Kind::Roll, {0.79, 1.24}}, {Kind::Round, {0.66, 1.40}}, {Kind::Basket, IsVaulted (c) ? std::array<double, 2> {0.51, 2.04} : std::array<double, 2> {0.66, 1.46}}, {Kind::Plain, {0.3, 3.0}}};
		for (const auto &[kind, limit] : limits)
		{
			if ((kind == Kind::Crown || kind == Kind::Dome) && std::none_of (c.model.pieces.begin (), c.model.pieces.end (), [] (const rc::Piece &p) { return p.terminal == "roman.couronnement"; }))
				continue;
			if (kind == Kind::Ring && std::none_of (c.model.pieces.begin (), c.model.pieces.end (), [] (const rc::Piece &p) { return p.terminal == "roman.anneau"; }))
				continue;
			if ((kind == Kind::Roll || kind == Kind::Round) && std::none_of (c.model.pieces.begin (), c.model.pieces.end (), [] (const rc::Piece &p) { return p.terminal == "roman.archivolte"; }))
				continue;
			if (kind == Kind::Basket && std::none_of (c.model.pieces.begin (), c.model.pieces.end (), [] (const rc::Piece &p) { return p.terminal == "roman.chapiteau"; }))
				continue;
			if (kind == Kind::Plain && std::none_of (c.model.facets.begin (), c.model.facets.end (), [] (const rc::Facet &f) { return f.matter == Matter::Iron; }))
				continue;
			ASSERT_EQ (range.count (kind), 1u) << c.name << ", surface " << static_cast<int> (kind);
			EXPECT_GT (range[kind][0], limit[0]) << c.name << ", surface " << static_cast<int> (kind);
			EXPECT_LT (range[kind][1], limit[1]) << c.name << ", surface " << static_cast<int> (kind);
		}
		EXPECT_GT (exact / total, 0.89) << c.name;   // aire a moins de 1 % de l'echelle reelle
	}
}

// Cones : a la pointe, sur l'axe, chaque face tient son angle du milieu de son bord bas ; l'image ne vrille pas et reste a
// l'echelle, d'une bande a l'autre, au quart pres.
TEST (TEST_cgarchi_romanesque_uv, the_image_does_not_twist_at_the_tip_of_a_cone)
{
	std::size_t spires = 0;
	for (const Case &c : Cases ())
	{
		if (IsProvencal (c))
			continue;   // sans tour
		std::size_t first = 0;
		for (const rc::Piece &piece : c.model.pieces)
		{
			const std::size_t from = first;
			first += piece.f.size ();
			if (piece.terminal != "roman.tournee" || c.model.facets[from].matter != Matter::CutStone || rc::BoundsOf (piece).hi[2] < rc::FloorOf (c.model) + 1.0)
				continue;
			++spires;
			const rc::Bounds b = rc::BoundsOf (piece);
			const double x = (b.lo[0] + b.hi[0]) / 2.0, y = (b.lo[1] + b.hi[1]) / 2.0;
			std::size_t tips = 0;
			double twist = 0.0, least = 1e9, most = 0.0;
			for (std::size_t f = from; f < first; ++f)
			{
				const rc::Facet &facet = c.model.facets[f];
				if (std::fabs (facet.n[2]) > 1.0 - 1e-6)
					continue;
				const std::array<double, 2> s = Stretch (GradientOf (facet, c.uv[f]));
				least = std::min (least, s[0]);
				most = std::max (most, s[1]);
				for (std::size_t k = 0; k < 3; ++k)
					if (std::hypot (facet.p[k][0] - x, facet.p[k][1] - y) < 1e-3)
					{
						++tips;
						twist = std::max (twist, std::fabs (c.uv[f][k][0] - (c.uv[f][(k + 1) % 3][0] + c.uv[f][(k + 2) % 3][0]) / 2.0));
					}
			}
			EXPECT_GE (tips, 32u) << c.name;
			EXPECT_LT (twist, 1e-4) << c.name;
			EXPECT_GT (least, 0.95) << c.name;
			EXPECT_LT (most, 1.26) << c.name;
		}
	}
	EXPECT_EQ (spires, 3u * 5u);   // un cone, quatre pinacles
}

// Bois : sur chaque face qui longe la piece, U croit le long de sa plus grande arete, a
// l'echelle, et V en travers. Les arbaletriers et les chevrons sont inclines, le poincon
// vertical. Sur un bout, d'aplomb ou en biais, U est horizontal. Deux chevrons voisins, ou deux
// pannes paralleles, ne montrent pas la meme image.
TEST (TEST_cgarchi_romanesque_uv, the_grain_follows_every_timber)
{
	for (const Case &c : Cases ())
	{
		std::size_t first = 0, along = 0, ends = 0, inclined = 0, upright = 0, level = 0;
		std::set<std::array<long, 2>> rafters;
		std::size_t rafterCount = 0;
		std::vector<std::vector<P2>> beams;   // faitage, pannes, murailleres : UV du premier coin de chaque face
		std::size_t boards = 0;
		for (const rc::Piece &piece : c.model.pieces)
		{
			const bool board = piece.terminal == "roman.panneau" && c.model.facets[first].matter == Matter::Timber;   // planche ou traverse d'un vantail
			boards += board ? 1 : 0;
			if (piece.terminal == rc::kTimber || board)
			{
				// Une chantignole, plus courte que haute, a le fil de l'arbaletrier : selon la pente.
				const double slope = c.model.values.at ("pente"), secant = std::sqrt (1.0 + slope * slope);
				const bool cleat = !board && std::fabs (piece.v.back ()[0] - piece.v.front ()[0] - 0.14) < 1e-4;
				const V3 down {0.0, std::copysign (1.0 / secant, piece.v.front ()[1]), -slope / secant};
				const V3 axis = cleat ? down : rc::LongestEdge (piece);
				const bool slanted = std::fabs (axis[2]) > 0.1 && std::fabs (axis[1]) > 0.1;
				inclined += slanted ? 1 : 0;
				upright += std::fabs (axis[2]) > 0.999 ? 1 : 0;
				level += std::fabs (axis[2]) < 1e-6 ? 1 : 0;
				for (std::size_t f = first; f < first + piece.f.size (); ++f)
				{
					const rc::Facet &facet = c.model.facets[f];
					const Jacobian j = GradientOf (facet, c.uv[f]);
					ASSERT_NEAR (rc::Length (j.du), 1.0, 2e-2) << c.name;
					ASSERT_NEAR (rc::Length (j.dv), 1.0, 2e-2) << c.name;
					if (std::fabs (rc::Dot (facet.n, axis)) > 0.02)   // seuil d'un bout dans romanesque_uv.cpp
					{
						++ends;
						ASSERT_LT (std::fabs (j.du[2]), 1e-3) << c.name << ", bout, face " << f;
						continue;
					}
					++along;
					ASSERT_GT (std::fabs (rc::Dot (j.du, axis)), 0.98) << c.name << ", face " << f;
					ASSERT_LT (std::fabs (rc::Dot (j.dv, axis)), 0.02) << c.name << ", face " << f;
				}
				if (std::fabs (axis[0]) > 0.999 && !board)
				{
					beams.emplace_back ();
					for (std::size_t f = first; f < first + piece.f.size (); ++f)
						beams.back ().push_back (c.uv[f][0]);
				}
				double width = piece.v.back ()[0] - piece.v.front ()[0];
				if (slanted && std::fabs (width - 0.12) < 1e-4 && piece.v.front ()[1] >= 0.0 && piece.v[1][1] > 0.0)
				{
					++rafterCount;
					const P2 &uv = c.uv[first][0];
					const double tile = rq::MatterTileMeters (Matter::Timber);
					rafters.insert ({std::lround ((uv[0] / tile - std::floor (uv[0] / tile)) * 1e3), std::lround ((uv[1] / tile - std::floor (uv[1] / tile)) * 1e3)});
				}
			}
			first += piece.f.size ();
		}
		EXPECT_EQ (boards > 0, c.name.find ("eglise") == 0 || IsVaulted (c) || c.name.find ("vantaux") != std::string::npos) << c.name;
		if (IsVaulted (c))
		{
			EXPECT_GT (std::min (along, ends), IsProvencal (c) ? 50u : 100u) << c.name;
			continue;
		}
		EXPECT_GT (along, 500u) << c.name;
		EXPECT_GT (ends, 100u) << c.name;
		EXPECT_GT (inclined, 60u) << c.name;
		EXPECT_GT (upright, 1u) << c.name;
		EXPECT_GT (level, 5u) << c.name;
		EXPECT_GT (rafterCount, 20u) << c.name;
		EXPECT_GT (rafters.size (), rafterCount * 9 / 10) << c.name;
		ASSERT_GE (beams.size (), 5u) << c.name;
		const auto apart = [] (double a, double b) { return std::fabs (std::remainder (a - b, rq::MatterTileMeters (Matter::Timber))) > 1e-3; };
		for (std::size_t a = 0; a < beams.size (); ++a)
			for (std::size_t b = a + 1; b < beams.size (); ++b)
				for (std::size_t f = 0; f < beams[a].size (); ++f)
					EXPECT_TRUE (apart (beams[a][f][0], beams[b][f][0]) || apart (beams[a][f][1], beams[b][f][1])) << c.name << ", pieces longues " << a << " et " << b << ", face " << f;
	}
}

// Toute face verticale de maconnerie hors cintre et hors colonne a V = -z, et U la distance horizontale dans le
// repere de l'edifice : meme assise, et image continue, d'une piece a l'autre.
TEST (TEST_cgarchi_romanesque_uv, courses_are_level_and_shared_by_all_the_walls)
{
	for (const Case &c : Cases ())
	{
		double wrongV = 0.0, wrongU = 0.0, level = 0.0, wall = 0.0;
		std::set<std::string> terminals;
		for (std::size_t f = 0; f < c.uv.size (); ++f)
		{
			const rc::Facet &facet = c.model.facets[f];
			if (std::fabs (facet.n[2]) > 1e-6 || facet.matter == Matter::Timber)
				continue;
			// Flancs des voutes, dont le berceau du sanctuaire carre, et des arcs : leur image suit le contour (the_image_runs_unbroken_along_every_vault_and_arch).
			if ((IsVaulted (c) || facet.matter == Matter::Plaster) && facet.terminal == "roman.prisme" && facet.matter != Matter::Tile && std::fabs (facet.n[0]) < 0.5)
				continue;
			if (facet.terminal == "roman.tournee" || facet.terminal == "roman.chapiteau")
				continue;
			wall += facet.area;
			if (KindOf (facet) != Kind::Flat && KindOf (facet) != Kind::Crown)
				continue;
			level += facet.area;
			terminals.insert (facet.terminal);
			// Les murs droits portent leurs parements dans un plan x ou y constant.
			const bool parement = facet.terminal != "roman.couronnement" && facet.terminal != "roman.abside" && facet.terminal != "roman.sol" &&
			                      facet.matter != Matter::CutStone && std::max (std::fabs (facet.n[0]), std::fabs (facet.n[1])) > 1.0 - 1e-9;
			for (std::size_t k = 0; k < 3; ++k)
			{
				wrongV = std::max (wrongV, std::fabs (c.uv[f][k][1] + facet.p[k][2]));
				if (parement)
					wrongU = std::max (wrongU, std::fabs (c.uv[f][k][0] - (facet.n[0] * facet.p[k][1] - facet.n[1] * facet.p[k][0])));
			}
		}
		EXPECT_LT (wrongV, 1e-4) << c.name;
		EXPECT_LT (wrongU, 1e-4) << c.name;
		EXPECT_GT (level / wall, 0.95) << c.name;
		EXPECT_GE (terminals.size (), 4u) << c.name;
	}
}

// Cintres : aucune rupture entre deux faces qui partagent une arete, d'une naissance a
// l'autre, intrados et anneaux des ressauts ; le cintre continue l'un des deux
// jambages, et la rupture est a la naissance de l'autre. Seule exception, d'un centimetre
// au plus : dans le mur courbe de l'abside, l'arete vive entre deux bandes d'ebrasement
// different n'est pas a une profondeur constante. Arc brise : chaque branche continue son
// jambage, et la rupture est a la clef, ou V a la meme valeur des deux cotes.
TEST (TEST_cgarchi_romanesque_uv, an_arch_is_unrolled_from_one_springing_to_the_other)
{
	enum class Part { None, Jamb, Intrados, Ring };
	const auto partOf = [] (const rc::Facet &f) {
		if (!f.bay || f.n[2] > 1e-6)
			return Part::None;   // les appuis regardent vers le haut
		if (f.n[2] < -1e-6)
			return Part::Intrados;
		return KindOf (f) == Kind::Flat ? Part::Jamb : Part::Ring;
	};
	for (const Case &c : Cases ())
	{
		using Key = std::array<long, 3>;
		struct Side
		{
			std::size_t       face;
			Part              part;
			std::array<P2, 2> uv;   // aux deux sommets de l'arete, dans l'ordre des cles
		};
		std::map<std::array<Key, 2>, std::vector<Side>> edges;
		for (std::size_t f = 0; f < c.uv.size (); ++f)
		{
			const rc::Facet &facet = c.model.facets[f];
			const Part part = partOf (facet);
			if (part == Part::None)
				continue;
			std::array<Key, 3> key;
			for (std::size_t k = 0; k < 3; ++k)
				key[k] = {std::lround (facet.p[k][0] * 1e4), std::lround (facet.p[k][1] * 1e4), std::lround (facet.p[k][2] * 1e4)};
			for (std::size_t k = 0; k < 3; ++k)
			{
				const std::size_t next = (k + 1) % 3;
				if (key[k] < key[next])
					edges[{key[k], key[next]}].push_back ({f, part, {c.uv[f][k], c.uv[f][next]}});
				else
					edges[{key[next], key[k]}].push_back ({f, part, {c.uv[f][next], c.uv[f][k]}});
			}
		}
		std::ostringstream where;
		std::size_t within = 0, broken = 0, joined = 0, apart = 0, crowns = 0, held = 0, torn = 0;   // joined, apart : plein cintre ; held, torn : arc brise
		const bool pointed = c.model.values.count ("brisureFenetres") != 0 && c.model.values.at ("brisureFenetres") > 0.5;
		// Saint-Gabriel : arcs ronds, sauf l'arc haut de la facade, dont la naissance est a 9,2 m, au-dessus des autres.
		const auto front = c.model.choices.find ("facade");
		const bool upper = front != c.model.choices.end () && front->second == "saintGabriel";
		const auto bent = [&] (double z) { return pointed || (upper && z > 9.1); };
		// Arcs du chevet et baies de cloches : ronds.
		const double east = pointed ? rc::ApseRoof (c.model).centre - c.model.values.at ("epaisseur") - 1e-3 : 0.0;
		const auto chapels = c.model.choices.find ("absidioles");
		const double reach = chapels != c.model.choices.end () && chapels->second == "oui" ? 1e9 : c.model.values.at ("abside") / 2.0;
		for (const auto &[at, sides] : edges)
		{
			if (sides.size () != 2)
				continue;
			const Part a = sides[0].part, b = sides[1].part;
			double gap = 0.0;
			for (std::size_t k = 0; k < 2; ++k)
				gap = std::max (gap, std::hypot (sides[0].uv[k][0] - sides[1].uv[k][0], sides[0].uv[k][1] - sides[1].uv[k][1]));
			if (a == b && a != Part::Jamb)
			{
				++within;
				const rc::Facet &one = c.model.facets[sides[0].face], &two = c.model.facets[sides[1].face];
				const bool ridge = one.terminal == "roman.abside" && rc::Dot (one.n, two.n) < 0.99;
				// Clef d'un arc brise : pli de l'intrados, ou arete verticale d'un ressaut.
				const bool crown = bent (at[0][2] * 1e-4) && (a == Part::Ring ? at[0][0] == at[1][0] && at[0][1] == at[1][1] : rc::Dot (one.n, two.n) < 0.95);
				if (crown && std::fabs (sides[0].uv[0][1] - sides[1].uv[0][1]) < 1e-4 && std::fabs (sides[0].uv[1][1] - sides[1].uv[1][1]) < 1e-4)
				{
					++crowns;
					continue;
				}
				const bool follows = gap < (ridge ? 0.01 : 1e-4);
				broken += follows ? 0 : 1;
				if (!follows)
					where << (a == Part::Ring ? "\nanneau" : "\nintrados") << " (1e-4 m) " << at[0][0] << ' ' << at[0][1] << ' ' << at[0][2]
					      << " / " << at[1][0] << ' ' << at[1][1] << ' ' << at[1][2] << " : " << gap << " m";
			}
			// Jambage et intrados : l'arete horizontale de la naissance.
			else if ((a == Part::Jamb && b == Part::Intrados) || (a == Part::Intrados && b == Part::Jamb))
			{
				const V3 foot = {at[0][0] * 1e-4, at[0][1] * 1e-4, at[0][2] * 1e-4};
				if (!bent (foot[2]) || foot[2] > rc::BellsAbove (c.model) || (foot[0] > east && c.model.facets[sides[0].face].terminal == "roman.mur" && std::fabs (foot[1]) < reach))
					++(gap < 1e-4 ? joined : apart);
				else
				{
					++(gap < 1e-4 ? held : torn);
					if (gap >= 1e-4)
						where << "\nnaissance " << c.model.facets[sides[0].face].terminal << ' ' << foot[0] << ' ' << foot[1] << ' ' << foot[2] << " : " << gap << " m";
				}
			}
		}
		EXPECT_GT (within, 300u) << c.name;
		EXPECT_EQ (broken, 0u) << c.name << ", sur " << within << " aretes" << where.str ();
		EXPECT_GT (joined, 0u) << c.name;
		EXPECT_EQ (joined, apart) << c.name;
		EXPECT_EQ (torn, 0u) << c.name << where.str ();
		EXPECT_EQ (held > 0, pointed || upper) << c.name;
		EXPECT_EQ (crowns > 0, pointed || upper) << c.name;
	}
}

// Sur chaque type de toit, V croit dans le sens de la plus grande pente, et U est
// horizontal sur les pans plans.
TEST (TEST_cgarchi_romanesque_uv, tile_channels_run_down_every_roof)
{
	std::map<std::string, std::size_t> roofs;
	for (const Case &c : Cases ())
		for (std::size_t f = 0; f < c.uv.size (); ++f)
		{
			const rc::Facet &facet = c.model.facets[f];
			// Faitieres et aretiers : the_ridge_tiles_carry_the_image_along_the_ridge. Dessus du chapeau de la tour, plat.
			if (facet.matter != Matter::Tile || facet.n[2] < 0.05 || facet.terminal == "roman.faitiere" || (facet.terminal == "roman.tournee" && facet.n[2] > 0.999))
				continue;
			const Jacobian j = GradientOf (facet, c.uv[f]);
			const double run = std::hypot (facet.n[0], facet.n[1]);
			ASSERT_GT (run, 0.05) << c.name;
			const V3 down = {facet.n[0] / run * facet.n[2], facet.n[1] / run * facet.n[2], -run};
			ASSERT_NEAR (rc::Dot (j.dv, down) / rc::Length (j.dv), 1.0, 1e-3) << c.name << ", " << facet.terminal;
			ASSERT_NEAR (rc::Length (j.dv), 1.0, facet.terminal == "roman.tournee" ? 2e-2 : 1e-2) << c.name << ", " << facet.terminal;   // chapeau a seize facettes
			const bool aisle = c.name.rfind ("basilique", 0) == 0 && facet.terminal == "roman.prisme" && std::fabs (facet.p[0][1]) > 5.6;
			++roofs[facet.terminal + (aisle ? ", appentis" : "")];
			if (facet.terminal != "roman.couronnement" && facet.terminal != "roman.tournee")
				ASSERT_NEAR (j.du[2], 0.0, 1e-3) << c.name << ", " << facet.terminal;
		}
	for (const char *roof : {"roman.prisme", "roman.prisme, appentis", "roman.pyramide", "roman.couronnement"})
		EXPECT_GT (roofs[roof], 0u) << roof;
}

// Tuiles faitieres et d'aretier : les canaux de l'image suivent l'axe de la tuile, vers le bas sur un aretier, a
// l'echelle ; l'axe d'un couvrant est sur la crete.
TEST (TEST_cgarchi_romanesque_uv, the_ridge_tiles_carry_the_image_along_the_ridge)
{
	std::size_t level = 0, slanted = 0;
	for (const Case &c : Cases ())
	{
		std::size_t first = 0;
		for (const rc::Piece &piece : c.model.pieces)
		{
			const std::size_t from = first;
			first += piece.f.size ();
			if (piece.terminal != "roman.faitiere")
				continue;
			V3 axis = rc::Sub (piece.v[piece.v.size () - 8], piece.v[0]);
			const double length = rc::Length (axis);
			for (double &x : axis)
				x /= length;
			ASSERT_LT (axis[2], 1e-6) << c.name;
			++(axis[2] < -1e-3 ? slanted : level);
			for (std::size_t f = from; f < first; ++f)
			{
				const rc::Facet &facet = c.model.facets[f];
				if (facet.n[2] < 0.05 || std::fabs (rc::Dot (facet.n, axis)) > 0.5)
					continue;
				const Jacobian j = GradientOf (facet, c.uv[f]);
				ASSERT_NEAR (rc::Length (j.du), 1.0, 1e-2) << c.name;
				ASSERT_NEAR (rc::Length (j.dv), 1.0, 1e-2) << c.name;
				ASSERT_GT (rc::Dot (j.dv, axis), 0.85) << c.name;
				// Sommet 4 de chaque coupe : la crete.
				for (std::size_t k = 0; k < 3; ++k)
					for (std::size_t s = 4; s < piece.v.size (); s += 8)
						if (facet.p[k] == piece.v[s])
							ASSERT_NEAR (c.uv[f][k][0], cgarchi::romanesque::kTileChannelMeters / 2.0, 6e-3) << c.name;
			}
		}
	}
	EXPECT_GT (level, 60u);
	EXPECT_GT (slanted, 30u);
}

// Demi-cone : de part et d'autre d'une arete, l'image est continue, ou se reflete
// autour de l'axe d'un canal, autour duquel le dessin des tuiles est symetrique.
TEST (TEST_cgarchi_romanesque_uv, the_half_cone_has_no_seam_across_a_channel)
{
	for (const Case &c : Cases ())
	{
		if (std::none_of (c.model.pieces.begin (), c.model.pieces.end (), [] (const rc::Piece &p) { return p.terminal == "roman.couronnement"; }))
			continue;
		using Key = std::array<long, 3>;
		const auto keyOf = [] (const V3 &p) { return Key {std::lround (p[0] * 1e4), std::lround (p[1] * 1e4), std::lround (p[2] * 1e4)}; };
		// Par arete montante, U a l'egout et au sommet, dans chacun des deux secteurs.
		std::map<Key, std::vector<P2>> edges;
		for (std::size_t f = 0; f < c.uv.size (); ++f)
		{
			const rc::Facet &facet = c.model.facets[f];
			if (facet.terminal != "roman.couronnement" || facet.matter != Matter::Tile || facet.n[2] < 0.05)
				continue;
			std::size_t apex = 0;
			for (std::size_t k = 1; k < 3; ++k)
				apex = facet.p[k][2] > facet.p[apex][2] ? k : apex;
			for (std::size_t k = 0; k < 3; ++k)
				if (k != apex)
					edges[keyOf (facet.p[k])].push_back ({c.uv[f][k][0], c.uv[f][apex][0]});
		}
		std::size_t joined = 0, folded = 0;
		for (const auto &[at, u] : edges)
		{
			if (u.size () != 2)
				continue;   // bord du toit, contre le pignon
			ASSERT_NEAR (u[0][0], u[1][0], 1e-4) << c.name;
			if (std::fabs (u[0][1] - u[1][1]) < 1e-4)
			{
				++joined;
				continue;
			}
			++folded;
			EXPECT_NEAR (u[0][1] + u[1][1], 2.0 * u[0][0], 1e-3) << c.name;
			const double halves = 2.0 * u[0][0] / rq::kTileChannelMeters;
			EXPECT_NEAR (halves, std::round (halves), 5e-3) << c.name;
		}
		EXPECT_GT (joined + folded, 10u) << c.name;
		EXPECT_GT (folded, 0u) << c.name;
	}
	// Un carreau de tuiles porte un nombre entier de canaux.
	const double channels = rq::MatterTileMeters (Matter::Tile) / rq::kTileChannelMeters;
	EXPECT_NEAR (channels, std::round (channels), 1e-9);
}

// Groupes de canaux : diviseur des secteurs, pas a moins d'une racine de 2 de 0,20 m.
TEST (TEST_cgarchi_romanesque_uv, cone_channels_stay_near_their_pitch)
{
	for (const int sectors : {8, 16, 20, 48, 64, 128, 256})
		for (double eaves = 1.0; eaves < 7.0; eaves += 0.13)
		{
			const rq::ConeUv cone = rq::TiledCone (0.0, eaves, 0.5, sectors, 1);
			ASSERT_EQ (sectors % cone.groupSectors, 0);
			const double pitch = kPi * eaves * cone.groupSectors / sectors / cone.groupChannels;
			EXPECT_LT (std::fabs (std::log (pitch / rq::kTileChannelMeters)), std::log (2.0) / 2.0 + 0.03) << sectors << " secteurs, rayon " << eaves;
		}
}

// Un GLB porte les UV de chaque primitive et les PNG de ses matieres qui ont une image, tels quels : six, ou cinq en Provence, sans moellon.
TEST (TEST_cgarchi_romanesque_uv, a_glb_embeds_the_images_of_its_matters)
{
	const ScopedImages images;
	// Le verre, le fer et le bronze gardent leur couleur unie, dans le meme fichier.
	for (const auto &[mesh, matters, rubble] : {std::tuple {MeshOf<Church> ({}, kTextured), std::size_t {9}, true}, {MeshOf<Basilica> ({}, kTextured), std::size_t {6}, true}, {MeshOf<Vaulted> ({}, kTextured), std::size_t {8}, true}, {MeshOf<Provence> ({}, kTextured), std::size_t {6}, false}})
	{
		const std::string bytes = MeshIO::export_glb_bytes (BuildCreaseSplitMesh (mesh, 22.f));
		for (const auto &[name, png] : cgarchi::RomanesqueTextures ())
			EXPECT_EQ (bytes.find (std::string (png)) != std::string::npos, rubble || name != "moellon") << name;
		const std::string json = GlbJson (BuildCreaseSplitMesh (mesh, 22.f));
		EXPECT_EQ (Count (json, "\"TEXCOORD_0\""), matters);
		EXPECT_EQ (mesh.GetNMaterials (), matters);
		EXPECT_EQ (Count (json, "\"image/png\""), rubble ? 6u : 5u);
		EXPECT_EQ (Count (json, "\"baseColorTexture\""), rubble ? 6u : 5u);
	}
	const std::string yes = GlbJson (MeshOf<Church> ({}, kYes));
	EXPECT_EQ (Count (yes, "TEXCOORD_0") + Count (yes, "image/png"), 0u);
}

// Verre seul en BLEND, des deux facons de donner les matieres ; modele uni opaque.
TEST (TEST_cgarchi_romanesque_uv, only_the_glass_is_translucent_in_a_glb)
{
	const ScopedImages images;
	Basilica::Settings glazed;
	glazed.glazing = 0;
	for (const int setting : {kYes, kTextured, kNo})
		for (const Mesh &mesh : {MeshOf<Church> ({}, setting), MeshOf<Basilica> (glazed, setting)})
		{
			unsigned glasses = 0;
			const nlohmann::json glb = nlohmann::json::parse (GlbJson (mesh));
			for (const nlohmann::json &material : glb.at ("materials"))
			{
				const bool glass = material.value ("name", "") == "verre";
				glasses += glass;
				EXPECT_EQ (material.value ("alphaMode", "OPAQUE"), glass ? "BLEND" : "OPAQUE") << material;
				const nlohmann::json factor = material.at ("pbrMetallicRoughness").value ("baseColorFactor", nlohmann::json {1, 1, 1, 1});
				EXPECT_NEAR (factor.at (3).get<double> (), glass ? 0.4 : 1.0, 1e-6) << material;
			}
			EXPECT_EQ (glasses, setting == kNo ? 0u : 1u);
		}
}

// Noms des matieres que l'eglise porte aux defauts : toutes, sauf l'ardoise de l'eglise gothique.
std::set<std::string> RomanesqueNames ()
{
	std::set<std::string> names;
	for (const Matter matter : rq::kMatters)
		if (matter != Matter::Slate)
			names.insert (rq::MatterName (matter));
	return names;
}

// Le MTL d'un OBJ ecrit la meme opacite, `d`.
TEST (TEST_cgarchi_romanesque_uv, only_the_glass_is_translucent_in_an_mtl)
{
	const std::string base = testing::TempDir () + "romanesque_glass_" + std::to_string (std::random_device {} ());   // deux processus en meme temps
	ASSERT_EQ (MeshIO::export_obj (MeshOf<Church> ({}, kYes), (base + ".obj").c_str ()), 0);
	std::map<std::string, double> opacity;
	{
		std::ifstream mtl (base + ".mtl");
		std::string key, name;
		while (mtl >> key)
			if (key == "newmtl")
				mtl >> name;
			else if (key == "d")
				mtl >> opacity[name];
	}
	std::remove ((base + ".obj").c_str ());
	std::remove ((base + ".mtl").c_str ());
	std::set<std::string> names;
	for (const auto &[name, d] : opacity)
	{
		names.insert (name);
		EXPECT_NEAR (d, name == "verre" ? 0.4 : 1.0, 1e-6) << name;
	}
	EXPECT_EQ (names, RomanesqueNames ());
}

// Sans image enregistree : UV et couleurs unies de MatterPalette.
TEST (TEST_cgarchi_romanesque_uv, without_images_the_colours_stay_plain)
{
	ASSERT_FALSE (rq::HasMatterImages ());
	const Mesh mesh = MeshOf<Church> ({}, kTextured);
	EXPECT_GT (mesh.GetNTextureCoordinates (), 0u);
	ASSERT_EQ (mesh.GetNMaterials (), RomanesqueNames ().size ());
	std::set<std::string> names;
	for (unsigned id = 0; id < mesh.GetNMaterials (); ++id)
	{
		EXPECT_NE (dynamic_cast<const MaterialColor *> (mesh.GetMaterial (id)), nullptr);
		names.insert (mesh.GetMaterial (id)->GetName ());
	}
	EXPECT_EQ (names, RomanesqueNames ());
}

TEST (TEST_cgarchi_romanesque_uv, a_missing_or_unreadable_image_is_refused)
{
	const ScopedImages images;
	const auto message = [] (const rq::MatterImages &refused) -> std::string {
		try
		{
			rq::RegisterMatterImages (refused);
		}
		catch (const std::invalid_argument &e)
		{
			return e.what ();
		}
		return "";
	};
	rq::MatterImages missing = cgarchi::RomanesqueTextures ();
	missing.erase ("tuile");
	EXPECT_EQ (message (missing), "Matieres : 'tuile' sans image");
	rq::MatterImages unreadable = cgarchi::RomanesqueTextures ();
	unreadable["enduit"] = "GIF89a";
	EXPECT_EQ (message (unreadable), "Matieres : image de 'enduit' ni PNG ni JPEG");
	EXPECT_TRUE (rq::HasMatterImages ());   // les precedentes restent
}

// Pour un format sans image : la couleur unie de chaque matiere, sous son nom.
TEST (TEST_cgarchi_romanesque_uv, textured_matters_flatten_to_their_colour)
{
	const ScopedImages images;
	Mesh mesh = MeshOf<Basilica> ({}, kTextured);
	const Mesh plain = MeshOf<Basilica> ({}, kYes);
	EXPECT_FALSE (rq::HasTexturedMatters (plain));
	EXPECT_TRUE (rq::HasTexturedMatters (mesh));
	EXPECT_EQ (rq::FlattenTexturedMatters (mesh), 6u);   // la basilique n'a par defaut ni verre, ni fer
	EXPECT_FALSE (rq::HasTexturedMatters (mesh));
	ASSERT_EQ (mesh.GetNMaterials (), plain.GetNMaterials ());
	for (unsigned id = 0; id < mesh.GetNMaterials (); ++id)
	{
		const auto *a = dynamic_cast<const MaterialColor *> (mesh.GetMaterial (id));
		const auto *b = dynamic_cast<const MaterialColor *> (plain.GetMaterial (id));
		ASSERT_NE (a, nullptr);
		ASSERT_NE (b, nullptr);
		EXPECT_EQ (a->GetName (), b->GetName ());
	}
	EXPECT_EQ (rq::FlattenTexturedMatters (mesh), 0u);
}

// Cote des carreaux, celui de tools/make_romanesque_textures.py.
TEST (TEST_cgarchi_romanesque_uv, tiles_have_the_side_of_their_image)
{
	EXPECT_EQ (rq::MatterTileMeters (Matter::Rubble), 3.0);
	EXPECT_EQ (rq::MatterTileMeters (Matter::CutStone), 2.4);
	EXPECT_EQ (rq::MatterTileMeters (Matter::Plaster), 2.4);
	EXPECT_EQ (rq::MatterTileMeters (Matter::Tile), 2.0);
	EXPECT_EQ (rq::MatterTileMeters (Matter::Paving), 3.0);
	EXPECT_EQ (rq::MatterTileMeters (Matter::Timber), 1.6);
	for (const Matter matter : rq::kMatters)
	{
		const bool image = cgarchi::RomanesqueTextures ().count (rq::MatterName (matter)) == 1;
		EXPECT_EQ (rq::MatterHasImage (matter), image) << rq::MatterName (matter);
		if (!image)
			EXPECT_EQ (rq::MatterTileMeters (matter), 1.0);
	}
}

// Autant d'UV que de sommets sans leur etre paralleles : un sommet inutilise, un
// autre a deux UV. Le tableau ne doit pas passer pour parallele.
TEST (TEST_cgarchi_romanesque_uv, a_pool_the_size_of_the_vertices_is_not_taken_for_parallel)
{
	Mesh mesh;
	const std::vector<float> positions = {9, 9, 9, 1, 2, 3, 2, 2, 3, 1, 3, 3, 1, 3, 4, 1, 2, 5};
	std::vector<unsigned> faces = {1, 2, 3, 1, 4, 5};
	mesh.SetVertices (6, positions.data ());
	mesh.SetFaces (2, 3, faces.data ());
	rq::UvWriter writer (mesh);
	writer.Add (0, rq::PlaneUv {{0.0, 0.0, 1.0}}, 1.0);
	writer.Add (1, rq::PlaneUv {{1.0, 0.0, 0.0}}, 1.0);
	writer.Write (mesh);
	Mesh split = BuildCreaseSplitMesh (mesh, 22.f);
	ASSERT_EQ (split.GetTextureCoordinates ().size (), 2 * static_cast<std::size_t> (split.GetNVertices ()));
	const std::array<P2, 6> expected = {{{1, -2}, {2, -2}, {1, -3}, {2, -3}, {3, -4}, {2, -5}}};
	for (unsigned k = 0; k < 6; ++k)
		for (std::size_t a = 0; a < 2; ++a)
			EXPECT_EQ (split.GetTextureCoordinates ()[2 * static_cast<std::size_t> (split.GetFaceVertex (k / 3, k % 3)) + a], expected[k][a]) << "coin " << k;
}
