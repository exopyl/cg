#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <limits>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <cgarchi/classical_acanthus.h>
#include <cgarchi/classical_acanthus_detail.h>
#include <cgarchi/classical_acanthus_template.h>
#include <cgarchi/classical_orders.h>
#include <cgarchi/classical_profile.h>
#include <cgarchi/parameterized_classical.h>
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/mesh_crease_normals.h"
#include "../src/cgmesh/mesh_io.h"

using namespace cgarchi;   // fichier de test de cgarchi seul
using namespace cgarchi::classical;

// Instrument des bords de la feuille d'acanthe (diagnostic D2 de acanthus_improvements.md) : une feuille F, E ou D
// plaquee par BuildLeafSheet, aux reglages par defaut et en variantes construites ici sans toucher aux valeurs du
// module (gabarit copie, LeafSpec modifie). Par variante : murs du bord (triangles, aire, hauteur), aire de la face
// exterieure, angles diedres entre triangles voisins de la face exterieure, separes en aretes de frontiere de
// region (lignes step du dessin) et aretes interieures ; au-dela de kDefaultCreaseAngleDeg, la vue lissee de sinaia
// trace une arete vive.

namespace
{

constexpr double kPi = 3.14159265358979323846;
// relief.layer du dessin (acanthus_drawing.json, style olive) : hauteur d'une couche de region, en parties.
constexpr double kLayerUnit = 0.2;

using Vec3 = std::array<double, 3>;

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

Vec3 VertexOf (const Mesh &m, unsigned v, double scale)
{
	float p[3] {};
	m.GetVertex (v, p);
	return {p[0] / scale, p[1] / scale, p[2] / scale};
}

Vec3 Sub (const Vec3 &a, const Vec3 &b)
{
	return {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
}

Vec3 Cross (const Vec3 &a, const Vec3 &b)
{
	return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
}

double Norm (const Vec3 &a)
{
	return std::sqrt (a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
}

double Smootherstep (double a, double b, double x)
{
	const double t = std::clamp ((x - a) / (b - a), 0.0, 1.0);
	return t * t * t * (10.0 - 15.0 * t + 6.0 * t * t);
}

struct EdgeStats
{
	unsigned edges = 0, sharp = 0;   // sharp : diedre > kDefaultCreaseAngleDeg
	double sharpLength = 0.0;        // parties
	std::vector<double> angles;
	double Median () const
	{
		if (angles.empty ())
			return 0.0;
		std::vector<double> a = angles;
		std::nth_element (a.begin (), a.begin () + static_cast<std::ptrdiff_t> (a.size () / 2), a.end ());
		return a[a.size () / 2];
	}
	double P90 () const
	{
		if (angles.empty ())
			return 0.0;
		std::vector<double> a = angles;
		const std::size_t k = (9 * a.size ()) / 10;
		std::nth_element (a.begin (), a.begin () + static_cast<std::ptrdiff_t> (k), a.end ());
		return a[k];
	}
};

struct SheetMeasures
{
	unsigned faces = 0, wallTriangles = 0, rimVertices = 0;
	double outerArea = 0.0, wallArea = 0.0, wallHeightMean = 0.0, wallHeightMax = 0.0, rimLength = 0.0;
	EdgeStats frontier, interior;
	EdgeStats back;   // face interieure (revers), aretes interieures aux regions
};

SheetMeasures Measure (const detail::LeafSheet &sheet, double scale)
{
	const Mesh &m = *sheet.mesh;
	SheetMeasures out;
	out.faces = m.GetNFaces ();
	const unsigned nf = sheet.faceTriangles;
	const auto corner = [&] (unsigned t, unsigned k) { return static_cast<unsigned> (m.GetFaceVertex (t, k)); };
	std::vector<Vec3> normal (nf);
	for (unsigned t = 0; t < nf; ++t)
	{
		const Vec3 a = VertexOf (m, corner (t, 0), scale), b = VertexOf (m, corner (t, 1), scale), c = VertexOf (m, corner (t, 2), scale);
		const Vec3 n = Cross (Sub (b, a), Sub (c, a));
		const double area2 = Norm (n);
		out.outerArea += 0.5 * area2;
		normal[t] = area2 > 0.0 ? Vec3 {n[0] / area2, n[1] / area2, n[2] / area2} : Vec3 {0.0, 0.0, 0.0};
	}
	std::vector<char> onRim (sheet.faceVertices, 0);
	for (unsigned t = 2 * nf; t < m.GetNFaces (); ++t)
	{
		++out.wallTriangles;
		const Vec3 a = VertexOf (m, corner (t, 0), scale), b = VertexOf (m, corner (t, 1), scale), c = VertexOf (m, corner (t, 2), scale);
		out.wallArea += 0.5 * Norm (Cross (Sub (b, a), Sub (c, a)));
		for (unsigned k = 0; k < 3; ++k)
			if (corner (t, k) < sheet.faceVertices)
				onRim[corner (t, k)] = 1;
	}
	for (unsigned v = 0; v < sheet.faceVertices; ++v)
		if (onRim[v])
		{
			const double h = Norm (Sub (VertexOf (m, v, scale), VertexOf (m, v + sheet.faceVertices, scale)));
			++out.rimVertices;
			out.wallHeightMean += h;
			out.wallHeightMax = std::max (out.wallHeightMax, h);
		}
	if (out.rimVertices)
		out.wallHeightMean /= out.rimVertices;

	std::map<std::pair<unsigned, unsigned>, std::vector<unsigned>> edges;
	for (unsigned t = 0; t < nf; ++t)
		for (unsigned k = 0; k < 3; ++k)
		{
			const unsigned a = corner (t, k), b = corner (t, (k + 1) % 3);
			edges[{std::min (a, b), std::max (a, b)}].push_back (t);
		}
	for (const auto &[key, tris] : edges)
	{
		const double length = Norm (Sub (VertexOf (m, key.first, scale), VertexOf (m, key.second, scale)));
		if (tris.size () == 1)
		{
			if (onRim[key.first] && onRim[key.second])
				out.rimLength += length;
			continue;
		}
		const Vec3 &n0 = normal[tris[0]], &n1 = normal[tris[1]];
		const double c = std::clamp (n0[0] * n1[0] + n0[1] * n1[1] + n0[2] * n1[2], -1.0, 1.0);
		const double angle = std::acos (c) * 180.0 / kPi;
		EdgeStats &s = sheet.faceRegion[tris[0]] != sheet.faceRegion[tris[1]] ? out.frontier : out.interior;
		++s.edges;
		s.angles.push_back (angle);
		if (angle > kDefaultCreaseAngleDeg)
		{
			++s.sharp;
			s.sharpLength += length;
		}
	}
	// Revers : triangles [nf, 2 nf), memes regions que la face exterieure.
	std::map<std::pair<unsigned, unsigned>, std::vector<unsigned>> backEdges;
	for (unsigned t = nf; t < 2 * nf; ++t)
		for (unsigned k = 0; k < 3; ++k)
		{
			const unsigned a = corner (t, k), b = corner (t, (k + 1) % 3);
			backEdges[{std::min (a, b), std::max (a, b)}].push_back (t);
		}
	const auto normalOf = [&] (unsigned t) {
		const Vec3 a = VertexOf (m, corner (t, 0), scale), b = VertexOf (m, corner (t, 1), scale), c = VertexOf (m, corner (t, 2), scale);
		const Vec3 n = Cross (Sub (b, a), Sub (c, a));
		const double l = Norm (n);
		return l > 0.0 ? Vec3 {n[0] / l, n[1] / l, n[2] / l} : Vec3 {0.0, 0.0, 0.0};
	};
	for (const auto &[key, tris] : backEdges)
	{
		if (tris.size () != 2 || sheet.faceRegion[tris[0]] != sheet.faceRegion[tris[1]])
			continue;
		const Vec3 n0 = normalOf (tris[0]), n1 = normalOf (tris[1]);
		const double angle = std::acos (std::clamp (n0[0] * n1[0] + n0[1] * n1[1] + n0[2] * n1[2], -1.0, 1.0)) * 180.0 / kPi;
		++out.back.edges;
		out.back.angles.push_back (angle);
		if (angle > kDefaultCreaseAngleDeg)
		{
			++out.back.sharp;
			out.back.sharpLength += Norm (Sub (VertexOf (m, key.first, scale), VertexOf (m, key.second, scale)));
		}
	}
	return out;
}

void Print (const char *rank, const char *level, const char *variant, const SheetMeasures &s)
{
	std::printf ("FEUILLE %s %s %-28s faces %6u | murs %5u tri, aire %7.3f p2 (%.3f de la face ext. %7.3f), hauteur moy %.3f max %.3f, "
	             "bord %.2f p | frontiere %4u aretes, diedre med %5.2f p90 %5.2f, > %.0f deg %4u (%.2f p) | interieur %5u aretes, "
	             "diedre med %5.2f p90 %5.2f, > %.0f deg %4u (%.2f p)\n",
	             rank, level, variant, s.faces, s.wallTriangles, s.wallArea, s.wallArea / s.outerArea, s.outerArea, s.wallHeightMean,
	             s.wallHeightMax, s.rimLength, s.frontier.edges, s.frontier.Median (), s.frontier.P90 (), kDefaultCreaseAngleDeg,
	             s.frontier.sharp, s.frontier.sharpLength, s.interior.edges, s.interior.Median (), s.interior.P90 (),
	             kDefaultCreaseAngleDeg, s.interior.sharp, s.interior.sharpLength);
}

std::string EnvValue (const char *name)
{
#if defined (_MSC_VER)
	char *value = nullptr;
	std::size_t length = 0;
	if (_dupenv_s (&value, &length, name) != 0 || value == nullptr)
		return {};
	const std::string text (value);
	std::free (value);
	return text;
#else
	const char *value = std::getenv (name);
	return value ? std::string (value) : std::string ();
#endif
}

std::string OutputDir ()
{
	return EnvValue ("CG_ACANTHUS_MEASURES_DIR");
}

void WriteGlb (const Mesh &mesh, const std::string &path)
{
	const std::string bytes = MeshIO::export_glb_bytes (mesh);
	std::ofstream f (path, std::ios::binary);
	f.write (bytes.data (), static_cast<std::streamsize> (bytes.size ()));
}

// Couches egalisees : chaque sommet d'une region a nervure est releve de (couche maximale - sa couche) couches,
// dans la part non effacee du relief ; les sauts de couche entre regions voisines disparaissent, la cuvette et la
// nervure de chaque region restent.
detail::LeafTemplate EqualLayers (const detail::LeafTemplate &tpl)
{
	detail::LeafTemplate out = tpl;
	double top = 0.0;
	for (const detail::LeafTemplateRegion &r : tpl.regions)
		top = std::max (top, r.layer);
	for (detail::LeafTemplateVertex &v : out.vertices)
	{
		if (v.region == tpl.stemRegion)
			continue;
		const double fade = 1.0 - Smootherstep (tpl.fade[0], tpl.fade[1], v.y);
		v.H += fade * kLayerUnit * (top - tpl.regions[static_cast<std::size_t> (v.region)].layer);
	}
	return out;
}

// Bord sans relief : H nul sur les sommets du bord de la feuille seule (hors couture), sur une rangee de triangles.
detail::LeafTemplate FlatRim (const detail::LeafTemplate &tpl)
{
	detail::LeafTemplate out = tpl;
	for (const detail::LeafTemplateEdge &e : tpl.leafRim.edges)
		for (const unsigned v : e)
			if (tpl.vertices[v].u != 0.0)
				out.vertices[v].H = 0.0;
	return out;
}

// Pointe : H augmente de `height` (p) sur le seul sommet de la feuille le plus proche de `at` (u, y).
detail::LeafTemplate Spiked (const detail::LeafTemplate &tpl, std::array<double, 2> at, double height)
{
	detail::LeafTemplate out = tpl;
	unsigned best = 0;
	double gap = std::numeric_limits<double>::infinity ();
	for (unsigned v = 0; v < tpl.leafVertices; ++v)
	{
		const double d = std::hypot ((tpl.vertices[v].u - at[0]) * tpl.nominalHalfWidth, (tpl.vertices[v].y - at[1]) * tpl.nominalBody);
		if (d < gap)
		{
			gap = d;
			best = v;
		}
	}
	out.vertices[best].H += height;
	return out;
}

// Feuilles mesurees : F et E de la piece 0, D de la tige 0 (cotes interieur et exterieur), reglages par defaut.
struct LeafCase
{
	const char *rank;
	detail::LeafSpec spec;
	detail::LeafPlacement placement;
	const detail::LeafTemplate *tpl;
};

std::vector<LeafCase> LeafCases (const detail::CapitalEnvelope &env, OrnamentDetail level)
{
	std::vector<LeafCase> cases;
	const detail::LeafTemplate &olive = detail::LeafTemplateOf (detail::LeafStyle::Olive, level);
	for (const CapitalPieceKind kind : {CapitalPieceKind::LowerLeaf, CapitalPieceKind::MiddleLeaf})
		cases.push_back ({kind == CapitalPieceKind::LowerLeaf ? "F" : "E", detail::DefaultLeafSpec (level, detail::LeafStyle::Olive),
		                  detail::DefaultLeafPlacement (kind, detail::RankTheta (kind, 0)), &olive});
	const std::array<detail::LeafPlacement, 4> poses = detail::DefaultMinorLeafPlacements (env);
	const detail::LeafTemplate &minor = detail::LeafTemplateOf (detail::LeafStyle::OliveMinor, level);
	for (std::size_t side = 0; side < 2; ++side)
		cases.push_back ({side == 0 ? "Di" : "De",
		                  detail::DefaultMinorLeafSpec (level, side == 0 ? detail::MinorLeafSide::Inner : detail::MinorLeafSide::Outer),
		                  poses[side], &minor});
	return cases;
}

const char *LevelName (OrnamentDetail level)
{
	return level == OrnamentDetail::Light ? "Light" : level == OrnamentDetail::Heavy ? "Heavy" : "Sculpted";
}

// Oeil du dessin dans la metrique nominale du gabarit (u nominalHalfWidth, y nominalBody, en parties) : tete, axe dans
// (u, y) normalise dans cette metrique, longueur et largeur. Le gabarit compile ne porte pas les oeils.
struct EyeZone
{
	std::array<double, 2> head, axis;
	double length = 0.0, width = 0.0;
};

// Oeils O1 a O3 du style olive, niveau heavy (donc Heavy et Sculpted) : valeurs recopiees de acanthus_drawing.json.
const std::vector<EyeZone> kOliveEyes {{{0.5525, 0.2986}, {-0.151, -0.0582}, 1.2, 1.4},
                                        {{0.6987, 0.548}, {-0.165, -0.0471}, 1.2, 1.4},
                                        {{0.6159, 0.7651}, {-0.1609, -0.0507}, 1.2, 1.4}};
// Rayon de la pointe d'une goutte rapporte a celui de sa tete : EYE_TIP_RATIO de acanthus_leaves_from_drawing.py.
constexpr double kEyeTipRatio = 0.25;
// Une arete « pose » plie sur la feuille avec relief d'au plus kPoseSlackDeg de plus que sur la feuille sans relief ;
// au-dela, le relief ajoute au pli et l'arete reste « interieur ». Seuil fixe apres mesure (hausse max 2,18 deg sur les
// 24 aretes « pose » du D exterieur Heavy et Sculpted, registre AC-122).
constexpr double kPoseSlackDeg = 3.0;

// Diedres de la face exterieure d'une feuille plaquee, par arete interieure au maillage (deux triangles). Classement,
// dans cet ordre, d'apres les quatre sommets des deux triangles : « bec » si l'un d'eux a y > 0,98 ; « bord » si l'un
// porte un mur ; « oeil » si l'un est dans l'empreinte d'un oeil (disques de rayon width / 2 (1 - (1 - kEyeTipRatio) s)
// centres en tete + s length axis, s dans [0, 1] : hors d'elle le creux est nul, et un triangle sans sommet dedans ne
// change pas) ; « marche » si l'un borde deux regions (ligne step) ; « interieur » sinon (les sillons des lignes vein,
// la cote et les cuilleres y sont). Avec `pose` (la meme feuille posee sans relief, meme maillage), une arete deja vive
// sur `pose` dont le diedre ne croit pas de plus de kPoseSlackDeg avec le relief est classee « pose ».
struct LeafDihedrals
{
	struct Class
	{
		unsigned edges = 0, sharp = 0;
		double max = 0.0;
		void Add (double angle)
		{
			++edges;
			sharp += angle > kDefaultCreaseAngleDeg;
			max = std::max (max, angle);
		}
	};
	Class beak, rim, eye, step, pose, inner;
	double poseAngleMax = 0.0, poseGainMax = -std::numeric_limits<double>::infinity ();   // classe « pose » : diedre sans relief, hausse
	std::vector<std::array<double, 3>> innerSharp;   // (u, y, diedre en degres) du milieu des aretes interieures vives
	std::map<int, unsigned> innerSharpByRegion;      // aretes interieures vives par region du gabarit (premier triangle)
	std::array<double, 2> sharpestPose {0.0, 0.0};  // (u, y) du milieu de l'arete « pose » la plus pliee sans relief
	unsigned Edges () const { return beak.edges + rim.edges + eye.edges + step.edges + pose.edges + inner.edges; }
};

// Normales unitaires des triangles de la face exterieure.
std::vector<Vec3> OuterNormals (const detail::LeafSheet &sheet, double scale)
{
	const Mesh &m = *sheet.mesh;
	const auto corner = [&] (unsigned t, unsigned k) { return static_cast<unsigned> (m.GetFaceVertex (t, k)); };
	std::vector<Vec3> normal (sheet.faceTriangles);
	for (unsigned t = 0; t < sheet.faceTriangles; ++t)
	{
		const Vec3 a = VertexOf (m, corner (t, 0), scale), b = VertexOf (m, corner (t, 1), scale), c = VertexOf (m, corner (t, 2), scale);
		const Vec3 n = Cross (Sub (b, a), Sub (c, a));
		const double l = Norm (n);
		normal[t] = l > 0.0 ? Vec3 {n[0] / l, n[1] / l, n[2] / l} : Vec3 {0.0, 0.0, 0.0};
	}
	return normal;
}

double DihedralDeg (const Vec3 &n0, const Vec3 &n1)
{
	return std::acos (std::clamp (n0[0] * n1[0] + n0[1] * n1[1] + n0[2] * n1[2], -1.0, 1.0)) * 180.0 / kPi;
}

LeafDihedrals MeasureLeaf (const detail::LeafSheet &sheet, const detail::LeafTemplate &tpl, double halfWidth, double scale,
                           const std::vector<EyeZone> &eyes, const detail::LeafSheet *pose = nullptr)
{
	const Mesh &m = *sheet.mesh;
	const unsigned nf = sheet.faceTriangles, nv = sheet.faceVertices;
	const auto corner = [&] (unsigned t, unsigned k) { return static_cast<unsigned> (m.GetFaceVertex (t, k)); };
	const std::vector<Vec3> normal = OuterNormals (sheet, scale);
	const std::vector<Vec3> poseNormal = pose != nullptr ? OuterNormals (*pose, scale) : std::vector<Vec3> {};
	std::vector<int> firstRegion (nv, -2);
	std::vector<char> frontier (nv, 0), rim (nv, 0), inEye (nv, 0);
	for (unsigned t = 0; t < nf; ++t)
		for (unsigned k = 0; k < 3; ++k)
		{
			const unsigned v = corner (t, k);
			if (firstRegion[v] == -2)
				firstRegion[v] = sheet.faceRegion[t];
			else if (firstRegion[v] != sheet.faceRegion[t])
				frontier[v] = 1;
		}
	for (unsigned t = 2 * nf; t < m.GetNFaces (); ++t)
		for (unsigned k = 0; k < 3; ++k)
			if (corner (t, k) < nv)
				rim[corner (t, k)] = 1;
	for (unsigned v = 0; v < nv; ++v)
	{
		const double x = std::fabs (sheet.planar[v][0]) / halfWidth * tpl.nominalHalfWidth, y = sheet.planar[v][1] * tpl.nominalBody;
		for (const EyeZone &e : eyes)
		{
			const double ax = e.axis[0] * tpl.nominalHalfWidth, ay = e.axis[1] * tpl.nominalBody, al = std::hypot (ax, ay);
			const double hx = e.head[0] * tpl.nominalHalfWidth, hy = e.head[1] * tpl.nominalBody;
			for (int k = 0; k <= 64 && !inEye[v]; ++k)
			{
				const double s = k / 64.0, cx = hx + s * e.length * ax / al, cy = hy + s * e.length * ay / al;
				inEye[v] = std::hypot (x - cx, y - cy) < 0.5 * e.width * (1.0 - (1.0 - kEyeTipRatio) * s);
			}
		}
	}
	std::map<std::pair<unsigned, unsigned>, std::vector<unsigned>> edges;
	for (unsigned t = 0; t < nf; ++t)
		for (unsigned k = 0; k < 3; ++k)
		{
			const unsigned a = corner (t, k), b = corner (t, (k + 1) % 3);
			edges[{std::min (a, b), std::max (a, b)}].push_back (t);
		}
	LeafDihedrals out;
	for (const auto &[key, tris] : edges)
	{
		if (tris.size () != 2)
			continue;
		bool beak = false, border = false, eye = false, step = false;
		for (const unsigned t : tris)
			for (unsigned k = 0; k < 3; ++k)
			{
				const unsigned v = corner (t, k);
				beak = beak || sheet.planar[v][1] > 0.98;
				border = border || rim[v];
				eye = eye || inEye[v];
				step = step || frontier[v];
			}
		const double angle = DihedralDeg (normal[tris[0]], normal[tris[1]]);
		const double poseAngle = pose != nullptr ? DihedralDeg (poseNormal[tris[0]], poseNormal[tris[1]]) : 0.0;
		const bool posed = poseAngle > kDefaultCreaseAngleDeg && angle - poseAngle <= kPoseSlackDeg;
		(beak ? out.beak : border ? out.rim : eye ? out.eye : step ? out.step : posed ? out.pose : out.inner).Add (angle);
		const std::array<double, 2> mid {0.5 * (std::fabs (sheet.planar[key.first][0]) + std::fabs (sheet.planar[key.second][0])) / halfWidth,
		                                 0.5 * (sheet.planar[key.first][1] + sheet.planar[key.second][1])};
		if (beak || border || eye || step)
			continue;
		if (posed)
		{
			if (poseAngle > out.poseAngleMax)
				out.sharpestPose = mid;
			out.poseAngleMax = std::max (out.poseAngleMax, poseAngle);
			out.poseGainMax = std::max (out.poseGainMax, angle - poseAngle);
		}
		else if (angle > kDefaultCreaseAngleDeg)
		{
			out.innerSharp.push_back ({mid[0], mid[1], angle});
			++out.innerSharpByRegion[sheet.faceRegion[tris[0]]];
		}
	}
	return out;
}

// Plancher du nombre d'aretes « interieur » par niveau et par feuille : la moitie du compte mesure sur le gabarit en
// vigueur (Light, Heavy, Sculpted), arrondie par defaut, valeurs fixees apres mesure (registre AC-122). Un classement
// qui exclurait l'essentiel de la feuille, ou un gabarit plus grossier, le franchit. Les feuilles D Light n'ont aucune
// arete « interieur » (chaque triangle touche une marche ou le bord) : plancher nul.
unsigned InnerFloor (OrnamentDetail level, const std::string &rank)
{
	const std::map<std::string, std::array<unsigned, 3>> floors {
	    {"F", {15u, 869u, 2283u}}, {"E", {25u, 1041u, 2561u}}, {"Di", {0u, 164u, 164u}}, {"De", {0u, 152u, 152u}}};
	return floors.at (rank)[static_cast<std::size_t> (level == OrnamentDetail::Light ? 0 : level == OrnamentDetail::Heavy ? 1 : 2)];
}

void PrintLeafDihedrals (const char *level, const char *rank, const char *what, const LeafDihedrals &d)
{
	std::printf ("FEUILLE %-8s %-2s %-9s %5u aretes | interieur %5u, max %5.2f, > %.0f deg %3u | marche %4u, max %6.2f, > %3u | "
	             "oeil %4u (%.3f des aretes), max %6.2f, > %3u | bord %4u, max %5.2f, > %3u | bec %4u, max %5.2f, > %3u | "
	             "pose %3u, max %5.2f, sans relief max %5.2f, hausse max %+5.2f\n",
	             level, rank, what, d.Edges (), d.inner.edges, d.inner.max, kDefaultCreaseAngleDeg, d.inner.sharp, d.step.edges,
	             d.step.max, d.step.sharp, d.eye.edges, d.Edges () > 0 ? static_cast<double> (d.eye.edges) / d.Edges () : 0.0,
	             d.eye.max, d.eye.sharp, d.rim.edges, d.rim.max, d.rim.sharp, d.beak.edges, d.beak.max, d.beak.sharp, d.pose.edges,
	             d.pose.max, d.poseAngleMax, d.pose.edges > 0 ? d.poseGainMax : 0.0);
	for (const auto &[region, n] : d.innerSharpByRegion)
		std::printf ("    region %d : %u aretes interieures vives\n", region, n);
	for (std::size_t k = 0; k < std::min<std::size_t> (d.innerSharp.size (), 12); ++k)
		std::printf ("    interieur vif (u %.3f, y %.3f) %.2f deg\n", d.innerSharp[k][0], d.innerSharp[k][1], d.innerSharp[k][2]);
}

} // namespace

// Instrument, hors suite (--gtest_also_run_disabled_tests) : les classes de MeasureLeaf (pose sans relief, zones
// kOliveEyes) sur les gabarits du fichier CG_ACANTHUS_TEMPLATES (un acanthus_leaves.json, par exemple celui d'un autre
// commit), pour comparer deux dessins sur les memes zones ; F, E, D interieur et D exterieur aux poses en vigueur (la
// pose des D, calculee sur le gabarit embarque, n'est pas celle de l'autre dessin). Sans la variable : rien.
TEST (TEST_cgarchi_classical_acanthus_leaf_edges, DISABLED_leaf_dihedrals_of_a_template_file)
{
	const std::string path = EnvValue ("CG_ACANTHUS_TEMPLATES");
	if (path.empty ())
		GTEST_SKIP () << "CG_ACANTHUS_TEMPLATES absent";
	std::ifstream in (path, std::ios::binary);
	ASSERT_TRUE (in) << path;
	const std::string json ((std::istreambuf_iterator<char> (in)), std::istreambuf_iterator<char> ());
	const std::vector<detail::LeafTemplate> templates = detail::ParseLeafTemplates (json);
	const ColumnProfile profile = CorinthianProfile ();
	const detail::CapitalEnvelope env = detail::ReadCapitalEnvelope (Corinthian (), profile);
	for (const OrnamentDetail level : {OrnamentDetail::Light, OrnamentDetail::Heavy, OrnamentDetail::Sculpted})
		for (const LeafCase &c : LeafCases (env, level))
		{
			const detail::LeafStyle style = c.tpl->style;
			const auto found = std::find_if (templates.begin (), templates.end (), [&] (const detail::LeafTemplate &t) {
				return t.style == style && t.detail == level;
			});
			ASSERT_NE (found, templates.end ());
			const detail::LeafTemplate &tpl = *found;
			detail::LeafSpec flat = c.spec;
			flat.reliefScale = 0.0;
			const detail::LeafSheet pose = detail::BuildLeafSheet (env, flat, c.placement, tpl);
			const std::vector<EyeZone> eyes = style == detail::LeafStyle::Olive ? kOliveEyes : std::vector<EyeZone> {};
			PrintLeafDihedrals (LevelName (level), c.rank, "fichier",
			                    MeasureLeaf (detail::BuildLeafSheet (env, c.spec, c.placement, tpl), tpl, c.placement.halfWidth, env.scale,
			                                 eyes, &pose));
		}
}

// Instrument, hors suite (--gtest_also_run_disabled_tests). Feuilles F et E de la piece 0, Light et Heavy ; variantes :
// reference ; couches egalisees (sauts de couche entre regions retires) ; sans relief (reliefScale 0) ; sans bande
// (edgeTaper 0 : epaisseur t et revers Hb jusqu'au contour) ; bord sans relief (H nul sur la seule rangee du bord).
// Feuilles D de la tige 0 (interieur Di, exterieur De) : reference seule. Controles de l'instrument : les variantes
// changent les mesures qu'elles visent (couches egalisees : diedres de frontiere ; sans relief : aretes vives
// interieures ; sans bande : hauteur des murs). Avec CG_ACANTHUS_MEASURES_DIR : GLB de chaque feuille Heavy, et de
// la colonne Light avec et sans les normales a angle de pli (BuildCreaseSplitMesh), pour les captures de D1 et D2.
TEST (TEST_cgarchi_classical_acanthus_leaf_edges, DISABLED_leaf_edge_diagnostics)
{
	const ColumnProfile profile = CorinthianProfile ();
	const detail::CapitalEnvelope env = detail::ReadCapitalEnvelope (Corinthian (), profile);
	const std::string dir = OutputDir ();
	for (const OrnamentDetail level : {OrnamentDetail::Light, OrnamentDetail::Heavy})
	{
		const detail::LeafTemplate &tpl = detail::LeafTemplateOf (detail::LeafStyle::Olive, level);
		const detail::LeafTemplate equal = EqualLayers (tpl), flatRim = FlatRim (tpl);
		for (const LeafCase &c : LeafCases (env, level))
		{
			const bool olive = c.tpl == &tpl;
			detail::LeafSpec noRelief = c.spec, noBand = c.spec;
			noRelief.reliefScale = 0.0;
			noBand.edgeTaper = 0.0;
			struct Variant
			{
				const char *name;
				const detail::LeafSpec *spec;
				const detail::LeafTemplate *tpl;
			};
			std::vector<Variant> variants {{"reference", &c.spec, c.tpl}};
			if (olive)
				variants.insert (variants.end (), {{"couches_egalisees", &c.spec, &equal},
				                                   {"sans_relief", &noRelief, c.tpl},
				                                   {"sans_bande", &noBand, c.tpl},
				                                   {"bord_sans_relief", &c.spec, &flatRim}});
			std::vector<SheetMeasures> measures;
			for (const Variant &v : variants)
			{
				const detail::LeafSheet sheet = detail::BuildLeafSheet (env, *v.spec, c.placement, *v.tpl);
				measures.push_back (Measure (sheet, env.scale));
				Print (c.rank, LevelName (level), v.name, measures.back ());
				if (!dir.empty () && level == OrnamentDetail::Heavy)
					WriteGlb (*sheet.mesh, dir + "/leaf_" + c.rank + "_heavy_" + v.name + ".glb");
			}
			if (!olive)
				continue;
			EXPECT_LT (measures[1].frontier.Median (), measures[0].frontier.Median ()) << c.rank;
			EXPECT_LT (measures[2].interior.sharpLength, measures[0].interior.sharpLength) << c.rank;
			EXPECT_GT (measures[3].wallHeightMean, measures[0].wallHeightMean) << c.rank;
		}
	}
	if (!dir.empty ())
	{
		ClassicalColumnSettings s;
		s.order = static_cast<int> (Order::Corinthian);
		s.capitalOrnaments = static_cast<int> (OrnamentDetail::Light);
		const std::unique_ptr<Mesh> column = BuildClassicalColumnMesh (s);
		WriteGlb (*column, dir + "/column_light_raw.glb");
		WriteGlb (BuildCreaseSplitMesh (*column, kDefaultCreaseAngleDeg), dir + "/column_light_crease.glb");
	}
}

// Instrument, hors suite : largeur de la bande de bord (edgeTaper) contre les mesures de D2, pour chaque feuille de
// LeafCases, Light et Heavy ; reglages par defaut hors edgeTaper.
TEST (TEST_cgarchi_classical_acanthus_leaf_edges, DISABLED_edge_taper_sweep)
{
	const ColumnProfile profile = CorinthianProfile ();
	const detail::CapitalEnvelope env = detail::ReadCapitalEnvelope (Corinthian (), profile);
	for (const OrnamentDetail level : {OrnamentDetail::Light, OrnamentDetail::Heavy})
		for (const LeafCase &c : LeafCases (env, level))
			for (const double taper : {0.0, 0.25, 0.5, 0.75, 1.0, 1.25, 1.5, 2.0})
			{
				detail::LeafSpec spec = c.spec;
				spec.edgeTaper = taper;
				const SheetMeasures m = Measure (detail::BuildLeafSheet (env, spec, c.placement, *c.tpl), env.scale);
				std::printf ("BANDE %s %-2s edgeTaper %.2f : murs %.4f de la face, hauteur moyenne %.4f p, aretes vives interieures %4u "
				             "(%.2f p), frontiere %.2f p, revers %4u (%.2f p)\n",
				             LevelName (level), c.rank, taper, m.wallArea / m.outerArea, m.wallHeightMean, m.interior.sharp,
				             m.interior.sharpLength, m.frontier.sharpLength, m.back.sharp, m.back.sharpLength);
			}
}

// Feuille entiere (lot 4, registre AC-117 et AC-122) : F, E, D interieur et D exterieur, Light, Heavy et Sculpted, face
// exterieure plaquee, classement de MeasureLeaf avec pour pose la meme feuille sans relief (reliefScale 0). Aucun diedre
// « interieur » (grappes en cuillere, sillons des lignes de lobe et des veinules, cote, couture de l'axe) ne depasse
// kDefaultCreaseAngleDeg, seuil de lissage de sinaia, et le nombre d'aretes interieures tient son plancher (InnerFloor).
// Exclus de l'assertion et imprimes : le bec (y > 0,98), le bord (murs), l'empreinte des oeils (kOliveEyes, Heavy et
// Sculpted ; les fourches de grappe2 et grappe3 y sont, celle de grappe1 a son bord), les marches de couche (lignes step)
// et les aretes deja vives sans relief dont le relief n'accroit pas le diedre de plus de kPoseSlackDeg (pli de la pose).
// Controles de l'instrument : sur F Heavy, sans empreinte d'oeil, l'interieur depasse le seuil (les creux des oeils
// plient) ; une pointe de 0,5 p sur un sommet de grappe0 le depasse aussi, sur F Heavy et Sculpted et sur D exterieur
// Heavy ; une pointe de 0,5 p au milieu de l'arete « pose » la plus pliee sans relief le depasse, la ou il y a des
// aretes « pose » (D exterieur Heavy et Sculpted).
TEST (TEST_cgarchi_classical_acanthus_leaf_edges, the_lobed_grappe_shades_smoothly_inside)
{
	const ColumnProfile profile = CorinthianProfile ();
	const detail::CapitalEnvelope env = detail::ReadCapitalEnvelope (Corinthian (), profile);
	const auto print = PrintLeafDihedrals;
	for (const OrnamentDetail level : {OrnamentDetail::Light, OrnamentDetail::Heavy, OrnamentDetail::Sculpted})
		for (const LeafCase &c : LeafCases (env, level))
		{
			const std::string rank = c.rank;
			SCOPED_TRACE (std::string (LevelName (level)) + " " + rank);
			const bool olive = c.tpl == &detail::LeafTemplateOf (detail::LeafStyle::Olive, level);
			const std::vector<EyeZone> eyes = olive && level != OrnamentDetail::Light ? kOliveEyes : std::vector<EyeZone> {};
			detail::LeafSpec flat = c.spec;
			flat.reliefScale = 0.0;
			const detail::LeafSheet pose = detail::BuildLeafSheet (env, flat, c.placement, *c.tpl);
			const detail::LeafSheet sheet = detail::BuildLeafSheet (env, c.spec, c.placement, *c.tpl);
			const auto measure = [&] (const detail::LeafSheet &s, const detail::LeafTemplate &t, const std::vector<EyeZone> &zones) {
				return MeasureLeaf (s, t, c.placement.halfWidth, env.scale, zones, &pose);
			};
			const LeafDihedrals d = measure (sheet, *c.tpl, eyes);
			print (LevelName (level), c.rank, "reference", d);
			EXPECT_LT (d.inner.max, kDefaultCreaseAngleDeg);
			EXPECT_GE (d.inner.edges, InnerFloor (level, rank));
			if (d.pose.edges > 0)
			{
				const detail::LeafTemplate spiked = Spiked (*c.tpl, d.sharpestPose, 0.5);
				const LeafDihedrals bump = measure (detail::BuildLeafSheet (env, c.spec, c.placement, spiked), spiked, eyes);
				print (LevelName (level), c.rank, "pointe_pose", bump);
				EXPECT_GT (bump.inner.max, kDefaultCreaseAngleDeg);
			}
			if (rank == "F" && level == OrnamentDetail::Heavy)
			{
				const LeafDihedrals open = measure (sheet, *c.tpl, {});
				print (LevelName (level), c.rank, "sans_oeil", open);
				EXPECT_GT (open.inner.max, kDefaultCreaseAngleDeg);
			}
			if ((rank == "F" && level != OrnamentDetail::Light) || (rank == "De" && level == OrnamentDetail::Heavy))
			{
				const detail::LeafTemplate spiked = Spiked (*c.tpl, {0.3978, 0.0689}, 0.5);
				const LeafDihedrals bump = measure (detail::BuildLeafSheet (env, c.spec, c.placement, spiked), spiked, eyes);
				print (LevelName (level), c.rank, "pointe", bump);
				EXPECT_GT (bump.inner.max, kDefaultCreaseAngleDeg);
			}
		}
}

// Bords amincis (lot 2 de acanthus_improvements.md, registre AC-85 a AC-88), mesures de l'instrument D2 sur F, E,
// D interieur et D exterieur, Light et Heavy. F et E : aire des murs <= 0,15 de la face exterieure et hauteur
// moyenne des murs <= 0,3 p (seuils acceptes le 2026-12-16 pour F Heavy). D : hauteur moyenne <= 0,3 p ; aire des
// murs <= 0,15 pour De (pose du lot 6, AC-106) et <= 0,11 pour Di, mesure du lot 2 arrondie par exces (Dt-75).
// Longueur des aretes vives interieures de la face exterieure (diedre > kDefaultCreaseAngleDeg) au plus la longueur
// de la loi de reference du lot 0 (relief porte par la seule face exterieure) sur les feuilles F et E elargies (registre
// AC-89) et sur les feuilles D posees au lot 6 (AC-106 ; la loi sans bande, edgeTaper = 0, donne la meme longueur),
// plus 1 % : cette longueur saute d'une arete entiere quand un diedre franchit le seuil, et un autre compilateur
// (contraction FMA) peut en faire basculer quelques-unes ; la loi en vigueur la laisse egale, une loi qui l'allonge
// de plus de 1 % est refusee. Controle
// de l'instrument : H annule sur la seule rangee du bord de F Heavy depasse ce plafond.
TEST (TEST_cgarchi_classical_acanthus_leaf_edges, the_leaf_edges_are_thin)
{
	constexpr double kWallShare = 0.15, kWallHeight = 0.3, kSharpMargin = 1.01;
	struct Ceiling
	{
		OrnamentDetail level;
		const char *rank;
		double sharp;       // parties
		double wallShare;   // part de la face exterieure
	};
	static const Ceiling kCeilings[] = {
	    {OrnamentDetail::Light, "F", 167.97, kWallShare},  {OrnamentDetail::Light, "E", 153.86, kWallShare},
	    {OrnamentDetail::Light, "Di", 67.46, 0.11},        {OrnamentDetail::Light, "De", 98.37, kWallShare},
	    {OrnamentDetail::Heavy, "F", 342.83, kWallShare},  {OrnamentDetail::Heavy, "E", 360.53, kWallShare},
	    {OrnamentDetail::Heavy, "Di", 100.56, 0.11},       {OrnamentDetail::Heavy, "De", 131.24, kWallShare}};
	const auto find = [&] (OrnamentDetail level, const std::string &rank) -> const Ceiling & {
		for (const Ceiling &c : kCeilings)
			if (c.level == level && rank == c.rank)
				return c;
		ADD_FAILURE () << "aucun plafond pour " << rank;
		return kCeilings[0];
	};
	const auto ceiling = [&] (OrnamentDetail level, const std::string &rank) { return kSharpMargin * find (level, rank).sharp; };
	const ColumnProfile profile = CorinthianProfile ();
	const detail::CapitalEnvelope env = detail::ReadCapitalEnvelope (Corinthian (), profile);
	for (const OrnamentDetail level : {OrnamentDetail::Light, OrnamentDetail::Heavy})
		for (const LeafCase &c : LeafCases (env, level))
		{
			SCOPED_TRACE (std::string (LevelName (level)) + " " + c.rank);
			const SheetMeasures m = Measure (detail::BuildLeafSheet (env, c.spec, c.placement, *c.tpl), env.scale);
			EXPECT_LE (m.wallArea / m.outerArea, find (level, c.rank).wallShare);
			EXPECT_LE (m.wallHeightMean, kWallHeight);
			EXPECT_LE (m.interior.sharpLength, ceiling (level, c.rank));
			std::printf ("BORD %s %-2s murs %.4f de la face (plafond %.2f), hauteur moyenne %.4f p, aretes vives interieures %.2f p "
			             "(plafond %.2f)\n",
			             LevelName (level), c.rank, m.wallArea / m.outerArea, find (level, c.rank).wallShare, m.wallHeightMean,
			             m.interior.sharpLength, ceiling (level, c.rank));
		}
	const LeafCase f = LeafCases (env, OrnamentDetail::Heavy)[0];
	const SheetMeasures flat = Measure (detail::BuildLeafSheet (env, f.spec, f.placement, FlatRim (*f.tpl)), env.scale);
	EXPECT_GT (flat.interior.sharpLength, ceiling (OrnamentDetail::Heavy, "F"));
}
