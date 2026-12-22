#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

#include <cgarchi/classical_element_view.h>
#include <cgarchi/classical_monument.h>
#include <cgarchi/classical_temple_uv.h>
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/mesh_crease_normals.h"
#include "../src/cgmesh/mesh_io.h"

// ===========================================================================
//  Coordonnees de texture du temple assemble
// ===========================================================================

using namespace cgarchi::classical;

namespace
{

using Vec3 = std::array<double, 3>;
using Vec2 = std::array<double, 2>;

constexpr double kTile = 0.7;
constexpr double kScaleTolerance = 0.01;

struct Case
{
	const char *name;
	bool        exterior;
	bool        refined;
};
constexpr Case kCases[] = {{"temple-parthenon", false, false},  {"temple-parthenon", true, false},
                           {"temple-parthenon", true, true},    {"temple-hephaistos", false, false},
                           {"temple-hephaistos", true, false},  {"temple-ares", false, false},
                           {"temple-ares", true, false}};

std::string NameOf (const Case &c)
{
	return std::string (c.name) + (c.exterior ? ", exterieur" : "") + (c.refined ? ", raffine" : "");
}

// Le raffinement refuse la cella, la sima et la couverture : temple du document sans elles.
MonumentBuild Build (const Case &c)
{
	const MonumentData &data = EmbeddedMonument (c.name);
	if (!c.refined)
		return BuildMonumentMesh (c.exterior ? MonumentExterior (data) : data);
	TempleSettings settings = MonumentTempleSettings (data);
	settings.refinement = MonumentRefinementSettings (data);
	MonumentBuild build;
	build.mesh = BuildTempleMesh (settings, nullptr, &build.parts);
	return build;
}

TempleUvSettings Settings (TempleColumnUv columns, bool pieceOffset = true)
{
	TempleUvSettings settings;
	settings.tileSize = kTile;
	settings.pieceOffset = pieceOffset;
	settings.columns = columns;
	return settings;
}

// Echelles principales d'une face, UV en longueurs du maillage contre 3D : valeurs singulieres de l'application du plan
// de la face vers les UV.
struct FaceScale
{
	double area = 0.0;
	double least = 1.0, most = 1.0;
	bool   mirrored = false;   // image (U a droite, V en bas) retournee, vue de l'exterieur
	bool   finite = true;
	double extentU = 0.0;      // etendue en U, en longueur
	Vec3   normal {};
	double top = 0.0;          // cote la plus haute
};

FaceScale Measure (const Mesh &mesh, unsigned index)
{
	const std::vector<float> &points = mesh.GetVertices (), &uvs = mesh.GetTextureCoordinates ();
	const auto face = mesh.FaceAt (index);
	Vec3 p[3];
	Vec2 uv[3];
	FaceScale result;
	for (unsigned k = 0; k < 3; ++k)
	{
		const std::size_t v = static_cast<std::size_t> (face->GetVertex (k));
		const std::size_t t = static_cast<std::size_t> (face->GetTexCoordIndex (k));
		for (std::size_t c = 0; c < 3; ++c)
			p[k][c] = points.at (3 * v + c);
		for (std::size_t c = 0; c < 2; ++c)
		{
			uv[k][c] = uvs.at (2 * t + c) * kTile;
			result.finite = result.finite && std::isfinite (uv[k][c]);
		}
	}
	result.extentU = std::max ({uv[0][0], uv[1][0], uv[2][0]}) - std::min ({uv[0][0], uv[1][0], uv[2][0]});
	result.top = std::max ({p[0][2], p[1][2], p[2][2]});
	const Vec3 e {p[1][0] - p[0][0], p[1][1] - p[0][1], p[1][2] - p[0][2]};
	const Vec3 g {p[2][0] - p[0][0], p[2][1] - p[0][1], p[2][2] - p[0][2]};
	const Vec3 n {e[1] * g[2] - e[2] * g[1], e[2] * g[0] - e[0] * g[2], e[0] * g[1] - e[1] * g[0]};
	const double twice = std::sqrt (n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
	result.area = twice / 2.0;
	if (!(twice > 0.0))
		return result;
	result.normal = {n[0] / twice, n[1] / twice, n[2] / twice};
	const double base = std::sqrt (e[0] * e[0] + e[1] * e[1] + e[2] * e[2]);
	const double along = (e[0] * g[0] + e[1] * g[1] + e[2] * g[2]) / base, height = twice / base;
	const Vec2 x {(uv[1][0] - uv[0][0]) / base, (uv[1][1] - uv[0][1]) / base};
	const Vec2 y {(uv[2][0] - uv[0][0] - x[0] * along) / height, (uv[2][1] - uv[0][1] - x[1] * along) / height};
	const double xx = x[0] * x[0] + x[1] * x[1], yy = y[0] * y[0] + y[1] * y[1], xy = x[0] * y[0] + x[1] * y[1];
	const double mean = (xx + yy) / 2.0, spread = std::hypot ((xx - yy) / 2.0, xy);
	result.least = std::sqrt (std::max (0.0, mean - spread));
	result.most = std::sqrt (mean + spread);
	result.mirrored = x[0] * y[1] - x[1] * y[0] >= 0.0;
	return result;
}

bool WithinScale (const FaceScale &scale)
{
	return scale.least >= 1.0 - kScaleTolerance && scale.most <= 1.0 + kScaleTolerance;
}

// UV de chaque coin, dans l'ordre des faces.
std::vector<float> CornerUvs (const Mesh &mesh)
{
	std::vector<float> corners;
	corners.reserve (6 * static_cast<std::size_t> (mesh.GetNFaces ()));
	for (unsigned f = 0; f < mesh.GetNFaces (); ++f)
		for (unsigned k = 0; k < 3; ++k)
		{
			const std::size_t t = static_cast<std::size_t> (mesh.FaceAt (f)->GetTexCoordIndex (k));
			corners.push_back (mesh.GetTextureCoordinates ().at (2 * t));
			corners.push_back (mesh.GetTextureCoordinates ().at (2 * t + 1));
		}
	return corners;
}

std::string RefusalOf (const std::function<void ()> &f)
{
	try
	{
		f ();
	}
	catch (const std::invalid_argument &error)
	{
		return error.what ();
	}
	return "";
}

nlohmann::json GlbHeader (const std::string &glb)
{
	const auto word = [&glb] (std::size_t at) {
		std::uint32_t value = 0;
		for (std::size_t k = 0; k < 4; ++k)
			value |= static_cast<std::uint32_t> (static_cast<unsigned char> (glb.at (at + k))) << (8 * k);
		return value;
	};
	return nlohmann::json::parse (glb.substr (20, word (12)));
}

// Triangles et nom de materiau de chaque primitive ; TEXCOORD_0 sur toutes ou sur aucune.
std::map<std::string, std::size_t> TrianglesByMaterial (const nlohmann::json &gltf, bool textured)
{
	std::map<std::string, std::size_t> triangles;
	for (const auto &primitive : gltf.at ("meshes").at (0).at ("primitives"))
	{
		EXPECT_EQ (primitive.at ("attributes").count ("TEXCOORD_0"), textured ? 1u : 0u);
		const auto &material = gltf.at ("materials").at (primitive.at ("material").get<std::size_t> ());
		triangles[material.at ("name").get<std::string> ()] +=
			gltf.at ("accessors").at (primitive.at ("indices").get<std::size_t> ()).at ("count").get<std::size_t> () / 3;
	}
	return triangles;
}

// Un quadrilatere vertical de deux triangles, une seule piece.
std::unique_ptr<Mesh> Panel ()
{
	auto mesh = std::make_unique<Mesh> (4u, 2u);
	mesh->SetVertex (0, 0.0f, 0.0f, 0.0f);
	mesh->SetVertex (1, 2.0f, 0.0f, 0.0f);
	mesh->SetVertex (2, 2.0f, 0.0f, 1.0f);
	mesh->SetVertex (3, 0.0f, 0.0f, 1.0f);
	mesh->FaceAt (0)->SetTriangle (0, 1, 2);
	mesh->FaceAt (1)->SetTriangle (0, 2, 3);
	return mesh;
}

TempleMeshPart PartOf (TempleElement element, int index, unsigned firstVertex, unsigned vertices, unsigned firstFace,
                       unsigned faces)
{
	TempleMeshPart part;
	part.address = {element, PeristyleSide::Front, index};
	part.firstVertex = firstVertex;
	part.vertexCount = vertices;
	part.firstFace = firstFace;
	part.faceCount = faces;
	return part;
}

} // namespace

// Hors des colonnes, et sur les colonnes developpees, toute face est a l'echelle a 1 % pres dans toute direction. Sur
// un cylindre, plus de la moitie de l'aire des colonnes ne l'est pas : la mesure sait donc echouer.
TEST (TEST_cgarchi_classical_temple_uv, every_face_has_the_scale_of_the_mesh)
{
	for (const Case &c : kCases)
	{
		SCOPED_TRACE (NameOf (c));
		const MonumentBuild build = Build (c);
		for (const TempleColumnUv columns : {TempleColumnUv::Cylinder, TempleColumnUv::Unrolled})
		{
			SCOPED_TRACE (columns == TempleColumnUv::Cylinder ? "cylindre" : "developpement");
			GenerateTempleUv (*build.mesh, build.parts, Settings (columns));
			std::size_t outside = 0, mirrored = 0, infinite = 0;
			double columnArea = 0.0, stretchedArea = 0.0;
			for (const TempleMeshPart &part : build.parts)
			{
				const bool cylinder = columns == TempleColumnUv::Cylinder && IsTempleColumn (part.address.element);
				for (unsigned f = part.firstFace; f < part.firstFace + part.faceCount; ++f)
				{
					const FaceScale scale = Measure (*build.mesh, f);
					infinite += scale.finite ? 0u : 1u;
					mirrored += scale.mirrored ? 1u : 0u;
					if (cylinder)
					{
						columnArea += scale.area;
						stretchedArea += WithinScale (scale) ? 0.0 : scale.area;
					}
					else
						outside += WithinScale (scale) ? 0u : 1u;
				}
			}
			EXPECT_EQ (outside, 0u);
			EXPECT_EQ (mirrored, 0u);
			EXPECT_EQ (infinite, 0u);
			if (columnArea > 0.0)
				EXPECT_GT (stretchedArea, 0.5 * columnArea);
		}
	}
}

// Faces planes d'une colonne sur un cylindre : dessus, dessous et marches horizontales, faces de l'abaque ; colonnes
// inclinees comprises.
TEST (TEST_cgarchi_classical_temple_uv, flat_faces_of_a_column_are_not_wrapped_on_the_cylinder)
{
	for (const Case &c : {kCases[1], kCases[2]})
	{
		SCOPED_TRACE (NameOf (c));
		const MonumentBuild build = Build (c);
		GenerateTempleUv (*build.mesh, build.parts, Settings (TempleColumnUv::Cylinder));
		std::size_t horizontal = 0, abacus = 0, stretched = 0;
		for (const TempleMeshPart &part : build.parts)
		{
			if (part.address.element != TempleElement::Column)
				continue;
			std::vector<FaceScale> scales;
			double top = std::numeric_limits<double>::lowest ();
			for (unsigned f = part.firstFace; f < part.firstFace + part.faceCount; ++f)
			{
				scales.push_back (Measure (*build.mesh, f));
				top = std::max (top, scales.back ().top);
			}
			for (const FaceScale &scale : scales)
			{
				const bool isHorizontal = std::fabs (scale.normal[2]) > 0.999;
				const bool isAbacus = std::fabs (scale.normal[2]) < 0.05 && scale.top > top - 0.05;
				horizontal += isHorizontal ? 1u : 0u;
				abacus += isAbacus ? 1u : 0u;
				stretched += (isHorizontal || isAbacus) && !WithinScale (scale) ? 1u : 0u;
			}
		}
		EXPECT_GT (horizontal, 0u);
		EXPECT_GT (abacus, 0u);
		EXPECT_EQ (stretched, 0u);
	}
}

// Aucune face du tour d'une colonne ne traverse le motif : son etendue en U reste sous la moitie de celle de la
// colonne.
TEST (TEST_cgarchi_classical_temple_uv, no_face_of_a_column_crosses_the_whole_pattern)
{
	for (const Case &c : kCases)
	{
		SCOPED_TRACE (NameOf (c));
		const MonumentBuild build = Build (c);
		for (const TempleColumnUv columns : {TempleColumnUv::Cylinder, TempleColumnUv::Unrolled})
		{
			GenerateTempleUv (*build.mesh, build.parts, Settings (columns, false));
			for (const TempleMeshPart &part : build.parts)
			{
				if (!IsTempleColumn (part.address.element))
					continue;
				double least = std::numeric_limits<double>::max (), most = -least, widest = 0.0;
				for (unsigned f = part.firstFace; f < part.firstFace + part.faceCount; ++f)
				{
					// Faces du tour seulement : l'eventail du pied et du dessus a pour rayon celui de la colonne.
					const FaceScale scale = Measure (*build.mesh, f);
					if (std::fabs (scale.normal[2]) > 0.7)
						continue;
					widest = std::max (widest, scale.extentU);
					for (unsigned k = 0; k < 3; ++k)
					{
						const std::size_t t = static_cast<std::size_t> (build.mesh->FaceAt (f)->GetTexCoordIndex (k));
						const double u = build.mesh->GetTextureCoordinates ().at (2 * t) * kTile;
						least = std::min (least, u);
						most = std::max (most, u);
					}
				}
				ASSERT_GT (most, least);
				ASSERT_LT (widest, 0.5 * (most - least)) << static_cast<int> (part.address.element) << " " << part.address.index;
			}
		}
	}
}

// Les coutures suivent les aretes vives : sur les aretes plus douces que le seuil des normales, moins de 1 % de la
// longueur est coupee, dans les deux projections.
TEST (TEST_cgarchi_classical_temple_uv, seams_of_a_column_follow_its_sharp_edges)
{
	struct Side
	{
		std::array<int, 2> uv {};   // indices d'UV aux deux bouts, sommet de plus petit indice d'abord
		Vec3               normal {};
	};
	const double crease = std::cos (static_cast<double> (kDefaultCreaseAngleDeg) * std::acos (-1.0) / 180.0);
	for (const Case &c : {kCases[1], kCases[2], kCases[4]})
	{
		SCOPED_TRACE (NameOf (c));
		const MonumentBuild build = Build (c);
		const auto part = std::find_if (build.parts.begin (), build.parts.end (),
		                                [] (const TempleMeshPart &p) { return p.address.element == TempleElement::Column; });
		ASSERT_NE (part, build.parts.end ());
		for (const TempleColumnUv columns : {TempleColumnUv::Cylinder, TempleColumnUv::Unrolled})
		{
			SCOPED_TRACE (columns == TempleColumnUv::Cylinder ? "cylindre" : "developpement");
			GenerateTempleUv (*build.mesh, build.parts, Settings (columns));
			const std::vector<float> &points = build.mesh->GetVertices ();
			std::map<std::pair<int, int>, Side> open;
			double smooth = 0.0, cut = 0.0;
			for (unsigned f = part->firstFace; f < part->firstFace + part->faceCount; ++f)
			{
				const Vec3 normal = Measure (*build.mesh, f).normal;
				const auto face = build.mesh->FaceAt (f);
				for (unsigned k = 0; k < 3; ++k)
				{
					unsigned from = k, to = (k + 1) % 3;
					if (face->GetVertex (from) > face->GetVertex (to))
						std::swap (from, to);
					const std::pair<int, int> edge {face->GetVertex (from), face->GetVertex (to)};
					const Side side {{face->GetTexCoordIndex (from), face->GetTexCoordIndex (to)}, normal};
					const auto [other, first] = open.emplace (edge, side);
					const Vec3 &n = other->second.normal;
					if (first || n[0] * normal[0] + n[1] * normal[1] + n[2] * normal[2] <= crease)
						continue;
					double squared = 0.0;
					for (std::size_t a = 0; a < 3; ++a)
					{
						const double d = static_cast<double> (points[3 * static_cast<std::size_t> (edge.first) + a]) -
						                 points[3 * static_cast<std::size_t> (edge.second) + a];
						squared += d * d;
					}
					smooth += std::sqrt (squared);
					cut += other->second.uv == side.uv ? 0.0 : std::sqrt (squared);
				}
			}
			EXPECT_GT (cut, 0.0);
			EXPECT_LT (cut, 0.01 * smooth);
		}
	}
}

TEST (TEST_cgarchi_classical_temple_uv, the_geometry_and_the_materials_are_untouched)
{
	const MonumentBuild build = Build (kCases[4]);
	Mesh &mesh = *build.mesh;
	const std::vector<ClassifiedRange> ranges = ClassifyTempleParts (ElementView (), build.parts);
	ApplyClassMaterials (mesh, ranges.data (), ranges.size (), ElementPalette ());
	const Mesh before (mesh);
	GenerateTempleUv (mesh, build.parts, Settings (TempleColumnUv::Cylinder));
	EXPECT_EQ (mesh.GetVertices (), before.GetVertices ());
	EXPECT_EQ (mesh.GetNMaterials (), before.GetNMaterials ());
	ASSERT_EQ (mesh.GetNFaces (), before.GetNFaces ());
	std::size_t changed = 0;
	for (unsigned f = 0; f < mesh.GetNFaces (); ++f)
	{
		changed += mesh.GetFaceMaterialId (f) != before.GetFaceMaterialId (f) ? 1u : 0u;
		for (unsigned k = 0; k < 3; ++k)
			changed += mesh.FaceAt (f)->GetVertex (k) != before.FaceAt (f)->GetVertex (k) ? 1u : 0u;
	}
	EXPECT_EQ (changed, 0u);
}

// Le GLB porte TEXCOORD_0 si et seulement si les UV sont poses, avec les memes materiaux et les memes triangles ; les
// UV et les positions de chaque coin traversent le dedoublement des sommets.
TEST (TEST_cgarchi_classical_temple_uv, the_exported_mesh_carries_the_coordinates)
{
	const MonumentBuild build = Build (kCases[4]);
	Mesh &mesh = *build.mesh;
	const std::vector<ClassifiedRange> ranges = ClassifyTempleParts (ElementView (), build.parts);
	ApplyClassMaterials (mesh, ranges.data (), ranges.size (), ElementPalette ());
	const auto plain = TrianglesByMaterial (GlbHeader (MeshIO::export_glb_bytes (BuildCreaseSplitMesh (mesh))), false);
	EXPECT_EQ (plain.size (), mesh.GetNMaterials ());
	for (const TempleColumnUv columns : {TempleColumnUv::Cylinder, TempleColumnUv::Unrolled})
	{
		GenerateTempleUv (mesh, build.parts, Settings (columns));
		const Mesh split = BuildCreaseSplitMesh (mesh);
		EXPECT_EQ (TrianglesByMaterial (GlbHeader (MeshIO::export_glb_bytes (split)), true), plain);

		const Mesh::PolygonRenderData render = split.BuildPolygonRenderData ();
		ASSERT_EQ (render.texCoords.size () / 2, render.positions.size () / 3);
		ASSERT_EQ (split.GetNFaces (), mesh.GetNFaces ());
		std::size_t different = 0;
		for (unsigned f = 0; f < mesh.GetNFaces (); ++f)
			for (unsigned k = 0; k < 3; ++k)
			{
				const std::size_t from = static_cast<std::size_t> (mesh.FaceAt (f)->GetVertex (k));
				const std::size_t uv = static_cast<std::size_t> (mesh.FaceAt (f)->GetTexCoordIndex (k));
				const std::size_t to = static_cast<std::size_t> (split.FaceAt (f)->GetVertex (k));
				for (std::size_t a = 0; a < 3; ++a)
					different += render.positions.at (3 * to + a) != mesh.GetVertices ()[3 * from + a] ? 1u : 0u;
				for (std::size_t a = 0; a < 2; ++a)
					different += render.texCoords.at (2 * to + a) != mesh.GetTextureCoordinates ()[2 * uv + a] ? 1u : 0u;
			}
		EXPECT_EQ (different, 0u);
	}
}

TEST (TEST_cgarchi_classical_temple_uv, an_image_is_upright_and_reads_from_outside)
{
	// Panneau de normale -Y : vu de l'exterieur, X va vers la droite. V descend de haut en bas.
	const std::unique_ptr<Mesh> mesh = Panel ();
	GenerateTempleUv (*mesh, {PartOf (TempleElement::LongWall, 0, 0, 4, 0, 2)}, Settings (TempleColumnUv::Cylinder, false));
	const std::vector<float> uv = CornerUvs (*mesh);
	EXPECT_NEAR (uv[2] - uv[0], 2.0 / kTile, 1e-5);
	EXPECT_NEAR (uv[3] - uv[1], 0.0, 1e-5);
	EXPECT_NEAR (uv[4] - uv[2], 0.0, 1e-5);
	EXPECT_NEAR (uv[5] - uv[3], -1.0 / kTile, 1e-5);
	EXPECT_EQ (mesh->GetNTextureCoordinates (), 4u);
}

// Cylindre aux valeurs calculees a la main : prisme regulier de rayon 1,5 et de hauteur 3. U = angle x rayon, croissant
// vers la droite vu de l'exterieur (angle croissant), V = hauteur, decroissant vers le haut.
TEST (TEST_cgarchi_classical_temple_uv, a_prism_is_wrapped_by_angle_and_height)
{
	constexpr unsigned kSides = 12;
	constexpr double kRadius = 1.5, kHeight = 3.0;
	const double step = 2.0 * std::acos (-1.0) / kSides;
	Mesh mesh (2 * kSides, 2 * kSides);
	for (unsigned k = 0; k < kSides; ++k)
	{
		const float x = static_cast<float> (kRadius * std::cos (k * step)), y = static_cast<float> (kRadius * std::sin (k * step));
		mesh.SetVertex (k, x, y, 0.0f);
		mesh.SetVertex (kSides + k, x, y, static_cast<float> (kHeight));
		const unsigned next = (k + 1) % kSides;
		mesh.FaceAt (2 * k)->SetTriangle (k, next, kSides + next);
		mesh.FaceAt (2 * k + 1)->SetTriangle (k, kSides + next, kSides + k);
	}
	GenerateTempleUv (mesh, {PartOf (TempleElement::Column, 0, 0, 2 * kSides, 0, 2 * kSides)},
	                  Settings (TempleColumnUv::Cylinder, false));
	const std::vector<float> uv = CornerUvs (mesh);
	const double turn = 2.0 * std::acos (-1.0) * kRadius / kTile;
	for (unsigned f = 0; f < 2 * kSides; ++f)
		for (unsigned k = 0; k < 3; ++k)
		{
			const unsigned v = static_cast<unsigned> (mesh.FaceAt (f)->GetVertex (k));
			const double u = uv[6 * std::size_t (f) + 2 * k], expected = (v % kSides) * step * kRadius / kTile;
			EXPECT_NEAR (std::remainder (u - expected, turn), 0.0, 1e-5) << f << " " << k;
			EXPECT_LE (std::fabs (u), turn / 2.0 + step * kRadius / kTile + 1e-5);
			EXPECT_NEAR (uv[6 * std::size_t (f) + 2 * k + 1], (v < kSides ? 0.5 : -0.5) * kHeight / kTile, 1e-5) << f << " " << k;
		}
}

// Panneau p, p + a, p + a + b, p + b, vu de l'exterieur : U suit `right`, V descend le long de `up`.
TEST (TEST_cgarchi_classical_temple_uv, slopes_tops_and_undersides_are_oriented)
{
	const double c = std::cos (0.5), s = std::sin (0.5);
	const struct
	{
		const char *name;
		Vec3        right, up;
	} cases[] = {{"pan montant vers -X", {0, 1, 0}, {-c, 0, s}}, {"pan montant vers +X", {0, -1, 0}, {c, 0, s}},
	             {"surplomb, normale +X et -Z", {0, 1, 0}, {c, 0, s}}, {"dessus", {1, 0, 0}, {0, 1, 0}},
	             {"dessous", {1, 0, 0}, {0, -1, 0}}};
	for (const auto &panel : cases)
	{
		SCOPED_TRACE (panel.name);
		Mesh mesh (4u, 2u);
		for (unsigned v = 0; v < 4; ++v)
		{
			const double a = v == 1 || v == 2 ? 2.0 : 0.0, b = v >= 2 ? 1.0 : 0.0;
			mesh.SetVertex (v, static_cast<float> (a * panel.right[0] + b * panel.up[0]),
			                static_cast<float> (a * panel.right[1] + b * panel.up[1]),
			                static_cast<float> (a * panel.right[2] + b * panel.up[2]));
		}
		mesh.FaceAt (0)->SetTriangle (0, 1, 2);
		mesh.FaceAt (1)->SetTriangle (0, 2, 3);
		GenerateTempleUv (mesh, {PartOf (TempleElement::RoofLayer, 0, 0, 4, 0, 2)}, Settings (TempleColumnUv::Cylinder));
		const std::vector<float> uv = CornerUvs (mesh);
		EXPECT_NEAR (uv[2] - uv[0], 2.0 / kTile, 1e-5);
		EXPECT_NEAR (uv[3] - uv[1], 0.0, 1e-5);
		EXPECT_NEAR (uv[4] - uv[2], 0.0, 1e-5);
		EXPECT_NEAR (uv[5] - uv[3], -1.0 / kTile, 1e-5);
	}
}

// Bande a 5,2 degres, rattachee a l'horizontale, et sa voisine a 10 degres, plus proche d'elle que l'horizontale : les
// deux triangles d'une bande partagent leurs UV, quel que soit l'ordre des faces.
TEST (TEST_cgarchi_classical_temple_uv, coplanar_faces_share_their_plane)
{
	const double degree = std::acos (-1.0) / 180.0;
	Mesh mesh (6u, 4u);
	const double x[] = {0.0, std::cos (5.2 * degree), std::cos (5.2 * degree) + std::cos (10.0 * degree)};
	const double z[] = {0.0, std::sin (5.2 * degree), std::sin (5.2 * degree) + std::sin (10.0 * degree)};
	for (unsigned k = 0; k < 3; ++k)
		for (unsigned side = 0; side < 2; ++side)
			mesh.SetVertex (2 * k + side, static_cast<float> (x[k]), static_cast<float> (side), static_cast<float> (z[k]));
	mesh.FaceAt (0)->SetTriangle (0, 2, 3);
	mesh.FaceAt (1)->SetTriangle (2, 4, 5);
	mesh.FaceAt (2)->SetTriangle (2, 5, 3);
	mesh.FaceAt (3)->SetTriangle (0, 3, 1);
	GenerateTempleUv (mesh, {PartOf (TempleElement::RoofLayer, 0, 0, 6, 0, 4)}, Settings (TempleColumnUv::Cylinder));
	EXPECT_EQ (mesh.FaceAt (0)->GetTexCoordIndex (0), mesh.FaceAt (3)->GetTexCoordIndex (0));
	EXPECT_EQ (mesh.FaceAt (0)->GetTexCoordIndex (2), mesh.FaceAt (3)->GetTexCoordIndex (1));
	EXPECT_EQ (mesh.FaceAt (1)->GetTexCoordIndex (0), mesh.FaceAt (2)->GetTexCoordIndex (0));
	EXPECT_EQ (mesh.FaceAt (1)->GetTexCoordIndex (2), mesh.FaceAt (2)->GetTexCoordIndex (1));
}

// Deux panneaux d'equerre, six sommets et huit UV, et deux sommets que rien n'emploie : autant d'UV que de sommets. Les
// triangles d'un panneau partagent quand meme leurs sommets exportes.
TEST (TEST_cgarchi_classical_temple_uv, as_many_coordinates_as_vertices_are_not_taken_for_parallel)
{
	Mesh mesh (8u, 4u);
	const float points[8][3] = {{0, 0, 0}, {1, 0, 0}, {1, 0, 1}, {0, 0, 1}, {1, 1, 0}, {1, 1, 1}, {0, 0, 0}, {0, 0, 0}};
	for (unsigned v = 0; v < 8; ++v)
		mesh.SetVertex (v, points[v][0], points[v][1], points[v][2]);
	mesh.FaceAt (0)->SetTriangle (0, 1, 2);
	mesh.FaceAt (1)->SetTriangle (0, 2, 3);
	mesh.FaceAt (2)->SetTriangle (1, 4, 5);
	mesh.FaceAt (3)->SetTriangle (1, 5, 2);
	GenerateTempleUv (mesh, {PartOf (TempleElement::LongWall, 0, 0, 8, 0, 4)}, Settings (TempleColumnUv::Cylinder));
	EXPECT_NE (mesh.GetNTextureCoordinates (), mesh.GetNVertices ());
	const Mesh::PolygonRenderData render = BuildCreaseSplitMesh (mesh).BuildPolygonRenderData ();
	EXPECT_EQ (render.positions.size () / 3, 8u);
	EXPECT_EQ (render.texCoords.size () / 2, 8u);
}

TEST (TEST_cgarchi_classical_temple_uv, neighbouring_pieces_show_different_parts_of_the_pattern)
{
	const auto distance = [] (double a, double b) {
		const double d = std::fabs (a - b);
		return std::min (d, 1.0 - d);
	};
	for (int e = 0; e <= static_cast<int> (TempleElement::Antefix); ++e)
		for (const PeristyleSide side : {PeristyleSide::Front, PeristyleSide::Right, PeristyleSide::Back, PeristyleSide::Left})
			for (int rank = 0; rank < 200; ++rank)
			{
				const std::array<double, 2> a = TempleUvOffset ({static_cast<TempleElement> (e), side, rank});
				const std::array<double, 2> b = TempleUvOffset ({static_cast<TempleElement> (e), side, rank + 1});
				for (std::size_t k = 0; k < 2; ++k)
				{
					ASSERT_GE (a[k], 0.0);
					ASSERT_LT (a[k], 1.0);
					ASSERT_GE (distance (a[k], b[k]), 0.24);
				}
			}
	// Valeur figee : la meme sur toute cible.
	EXPECT_EQ (TempleUvOffset ({TempleElement::Column, PeristyleSide::Front, 1})[0],
	           std::fmod (TempleUvOffset ({TempleElement::Column, PeristyleSide::Front, 0})[0] + 49472.0 / 65536.0, 1.0));
}

// Deux panneaux egaux : memes UV sans decalage, UV differents avec ; l'ordre des plages ne compte pas.
TEST (TEST_cgarchi_classical_temple_uv, the_offset_depends_on_the_address_alone)
{
	const MonumentBuild build = Build (kCases[4]);
	const auto regulaUvs = [&build] (int index) {
		for (const TempleMeshPart &part : build.parts)
			if (part.address.element == TempleElement::Regula && part.address.side == PeristyleSide::Front &&
			    part.address.index == index)
			{
				std::vector<float> uvs = CornerUvs (*build.mesh);
				return std::vector<float> (uvs.begin () + 6 * static_cast<std::ptrdiff_t> (part.firstFace),
				                           uvs.begin () + 6 * static_cast<std::ptrdiff_t> (part.firstFace + part.faceCount));
			}
		return std::vector<float> ();
	};
	const auto widestGap = [] (const std::vector<float> &a, const std::vector<float> &b) {
		double gap = 0.0;
		for (std::size_t k = 0; k < a.size () && k < b.size (); ++k)
			gap = std::max (gap, std::fabs (static_cast<double> (a[k]) - b[k]));
		return gap;
	};
	GenerateTempleUv (*build.mesh, build.parts, Settings (TempleColumnUv::Cylinder, false));
	ASSERT_FALSE (regulaUvs (3).empty ());
	ASSERT_EQ (regulaUvs (3).size (), regulaUvs (4).size ());
	EXPECT_LT (widestGap (regulaUvs (3), regulaUvs (4)), 1e-4);

	GenerateTempleUv (*build.mesh, build.parts, Settings (TempleColumnUv::Cylinder));
	EXPECT_GT (widestGap (regulaUvs (3), regulaUvs (4)), 0.2);

	const std::vector<float> inOrder = CornerUvs (*build.mesh);
	std::vector<TempleMeshPart> reversed (build.parts.rbegin (), build.parts.rend ());
	GenerateTempleUv (*build.mesh, reversed, Settings (TempleColumnUv::Cylinder));
	EXPECT_EQ (CornerUvs (*build.mesh), inOrder);
}

TEST (TEST_cgarchi_classical_temple_uv, the_columns_are_those_of_the_element_view)
{
	for (int e = 0; e <= static_cast<int> (TempleElement::Antefix); ++e)
	{
		const TempleElement element = static_cast<TempleElement> (e);
		EXPECT_EQ (IsTempleColumn (element),
		           ElementView ().ClassOf ({element, PeristyleSide::Front, 0}) == "element:colonne")
			<< e;
	}
}

TEST (TEST_cgarchi_classical_temple_uv, invalid_requests_leave_the_mesh_untouched)
{
	const std::unique_ptr<Mesh> mesh = Panel ();
	const auto refusal = [&mesh] (const std::vector<TempleMeshPart> &parts, double tileSize) {
		TempleUvSettings settings;
		settings.tileSize = tileSize;
		return RefusalOf ([&] { GenerateTempleUv (*mesh, parts, settings); });
	};
	const TempleElement wall = TempleElement::LongWall;
	const std::vector<TempleMeshPart> whole {PartOf (wall, 0, 0, 4, 0, 2)};
	const std::string size = "UV : 'tileSize' doit etre fini et > 0";
	EXPECT_EQ (refusal (whole, 0.0), size);
	EXPECT_EQ (refusal (whole, -1.0), size);
	EXPECT_EQ (refusal (whole, std::numeric_limits<double>::quiet_NaN ()), size);
	EXPECT_EQ (refusal (whole, std::numeric_limits<double>::infinity ()), size);
	EXPECT_EQ (refusal (whole, 1e-300), "UV : coordonnee non finie, 'tileSize' trop petit pour ce maillage");
	EXPECT_EQ (refusal ({PartOf (wall, 0, 0, 4, 0, 3)}, 1.0), "UV : plage hors du maillage");
	EXPECT_EQ (refusal ({PartOf (wall, 0, 0, 5, 0, 2)}, 1.0), "UV : plage hors du maillage");
	EXPECT_EQ (refusal ({PartOf (wall, 0, 0, 4, 0, 2), PartOf (wall, 1, 0, 4, 1, 1)}, 1.0), "UV : face 1 dans deux plages");
	EXPECT_EQ (refusal ({PartOf (wall, 0, 0, 4, 0, 1)}, 1.0), "UV : face 1 hors de toute plage");
	EXPECT_EQ (refusal ({PartOf (wall, 0, 0, 3, 0, 2)}, 1.0), "UV : face 1, sommet hors de sa piece");
	EXPECT_EQ (mesh->GetNTextureCoordinates (), 0u);
	EXPECT_FALSE (mesh->FaceAt (0)->HasTexCoordIndices ());
	EXPECT_FALSE (mesh->FaceAt (0)->UsesTextureCoordinates ());
	EXPECT_EQ (refusal (whole, 1.0), "");
	EXPECT_EQ (mesh->GetNTextureCoordinates (), 4u);

	mesh->SetVertex (2, std::numeric_limits<float>::infinity (), 0.0f, 1.0f);
	EXPECT_EQ (refusal (whole, 1.0), "UV : sommet 2 non fini");

	Mesh quad (4u, 1u);
	quad.FaceAt (0)->SetQuad (0, 1, 2, 3);
	EXPECT_EQ (RefusalOf ([&] { GenerateTempleUv (quad, {PartOf (wall, 0, 0, 4, 0, 1)}, Settings (TempleColumnUv::Cylinder)); }),
	           "UV : face 0 qui n'est pas un triangle");
}
