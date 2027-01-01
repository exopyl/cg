#include <cgarchi/romanesque_uv.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>

#include "mesh.h"

namespace cgarchi
{
namespace romanesque
{

namespace
{

constexpr double kPi = 3.14159265358979323846;
constexpr double kEndGrain = 0.02;   // sinus de l'angle du fil a la face, au-dela duquel la face est un bout
constexpr double kLevel = 1e-5;   // m : sommet tenu pour pose a la naissance d'un cintre
constexpr Point3 kUp = {0.0, 0.0, 1.0};

double Dot (const Point3 &a, const Point3 &b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

Point3 Cross (const Point3 &a, const Point3 &b)
{
	return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
}

Point3 Minus (const Point3 &a, const Point3 &b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }

Point3 NormalOf (const std::array<Point3, 3> &p) { return Cross (Minus (p[1], p[0]), Minus (p[2], p[0])); }

Point3 Centre (const std::array<Point3, 3> &p)
{
	return {(p[0][0] + p[1][0] + p[2][0]) / 3.0, (p[0][1] + p[1][1] + p[2][1]) / 3.0, (p[0][2] + p[1][2] + p[2][2]) / 3.0};
}

double Sign (double x) { return x < 0.0 ? -1.0 : 1.0; }

using Uv = std::array<Point2, 3>;

// Repere (droite, haut, normale) direct : l'image n'est pas en miroir.
Uv Develop (const PlaneUv &s, const std::array<Point3, 3> &corners)
{
	const double level = std::hypot (s.normal[0], s.normal[1]);
	const Point3 right = level < 1e-6 ? Point3 {1.0, 0.0, 0.0} : Point3 {-s.normal[1] / level, s.normal[0] / level, 0.0};
	const Point3 up = Cross (s.normal, right);
	Uv uv;
	for (std::size_t k = 0; k < 3; ++k)
		uv[k] = {Dot (right, corners[k]), -Dot (up, corners[k])};
	return uv;
}

Uv Develop (const TimberUv &s, const std::array<Point3, 3> &corners)
{
	const double along = Dot (s.grain, s.normal);
	Point3 right = {s.grain[0] - along * s.normal[0], s.grain[1] - along * s.normal[1], s.grain[2] - along * s.normal[2]};
	const double length = std::sqrt (Dot (right, right));
	Uv uv;
	if (length * length < 1.0 - kEndGrain * kEndGrain)   // bout : le fil sort de la face
		uv = Develop (PlaneUv {s.normal}, corners);
	else
	{
		for (double &c : right)
			c /= length;
		const Point3 up = Cross (s.normal, right);
		for (std::size_t k = 0; k < 3; ++k)
			uv[k] = {Dot (right, corners[k]), -Dot (up, corners[k])};
	}
	for (Point2 &p : uv)
		p = {p[0] + s.shift[0], p[1] + s.shift[1]};
	return uv;
}

Uv Develop (const BayUv &s, const std::array<Point3, 3> &corners)
{
	const Point3 c = Minus (Centre (corners), s.origin);
	const bool arch = c[2] > kLevel;
	// Jambage du cote de `across` ou de l'autre ; un plein cintre entier continue le premier, une branche
	// d'arc brise, le sien.
	const double side = arch && s.offset == 0.0 ? 1.0 : Sign (Dot (c, s.across));
	const double alongWall = Dot (s.origin, s.across), alongDepth = Dot (s.origin, s.inward);
	const Point3 normal = NormalOf (corners);
	const bool sill = s.step == 0 && !arch && std::fabs (Dot (normal, s.across)) < std::fabs (normal[2]);
	// Sens de U : a droite pour qui regarde la face.
	const double wallRight = Dot (Cross (kUp, s.inward), s.across) * s.step;
	const double jambRight = -side * Dot (Cross (kUp, s.across), s.inward);

	Uv uv;
	for (std::size_t k = 0; k < 3; ++k)
	{
		const Point3 p = Minus (corners[k], s.origin);
		const double across = Dot (p, s.across), depth = Dot (p, s.inward) - s.depth;
		const double height = std::fabs (p[2]) < kLevel ? 0.0 : p[2];
		if (sill)
		{
			uv[k] = {alongWall + across, -Dot (Cross (kUp, s.across), s.inward) * (alongDepth + s.sill + depth * s.sillScale)};
			continue;
		}
		const double level = side * across + s.offset;   // depuis le centre de la branche
		const double rise = arch ? s.radius * std::atan2 (height, level) : height;
		const double abreast = arch ? side * (std::hypot (level, height) - s.offset) : across;
		uv[k] = {s.step != 0 ? wallRight * (alongWall + abreast) : jambRight * (alongDepth + s.jamb + depth * s.jambScale),
		         -(s.origin[2] + rise)};
	}
	return uv;
}

Uv Develop (const CylinderUv &s, const std::array<Point3, 3> &corners)
{
	constexpr double kOnAxis = 1e-4;   // m
	std::array<double, 3> angle {};
	std::size_t tip = 3;   // coin sur l'axe, s'il y en a un
	for (std::size_t k = 0; k < 3; ++k)
	{
		angle[k] = std::atan2 (corners[k][1] - s.centerY, corners[k][0] - s.centerX);
		if (std::hypot (corners[k][0] - s.centerX, corners[k][1] - s.centerY) < kOnAxis)
			tip = k;
	}
	// La pointe d'un cone n'a pas d'angle : elle prend le milieu de ceux des deux autres coins.
	if (tip < 3)
		angle[tip] = angle[(tip + 1) % 3];
	// Face a cheval sur l'angle pi : ses trois angles du meme tour.
	const auto [least, most] = std::minmax_element (angle.begin (), angle.end ());
	if (*most - *least > kPi)
		for (double &a : angle)
			a += a < 0.0 ? 2.0 * kPi : 0.0;
	if (tip < 3)
		angle[tip] = (angle[(tip + 1) % 3] + angle[(tip + 2) % 3]) / 2.0;
	Uv uv;
	for (std::size_t k = 0; k < 3; ++k)
		uv[k] = {s.side * s.radius * angle[k], -(s.level + (corners[k][2] - s.level) * s.alongSlope)};
	return uv;
}

Uv Develop (const ConeUv &s, const std::array<Point3, 3> &corners)
{
	const auto turn = [&] (const Point3 &p) {   // en secteurs, depuis -pi / 2
		return (std::atan2 (p[1] - s.centerY, p[0] - s.centerX) / kPi + 0.5) * s.sectors;
	};
	const int group = std::clamp (static_cast<int> (std::floor (turn (Centre (corners)))), 0, s.sectors - 1) / s.groupSectors;
	const double perSector = s.groupChannels * kTileChannelMeters / s.groupSectors;
	const double axis = (group + 0.5) * s.groupChannels * kTileChannelMeters;
	Uv uv;
	for (std::size_t k = 0; k < 3; ++k)
	{
		const double r = std::hypot (corners[k][0] - s.centerX, corners[k][1] - s.centerY);
		uv[k] = {s.side * (axis + (r > 0.0 ? (turn (corners[k]) * perSector - axis) * (r / s.eaves) : 0.0)),
		         r * s.run - corners[k][2] * s.rise};
	}
	return uv;
}

Uv Develop (const DomeUv &s, const std::array<Point3, 3> &corners)
{
	const double h = std::sqrt (0.5);
	const Point3 axis = {h, 0.0, h}, right = {0.0, -1.0, 0.0}, up = {-h, 0.0, h};
	Uv uv;
	for (std::size_t k = 0; k < 3; ++k)
	{
		Point3 d = Minus (corners[k], {s.centerX, s.centerY, s.springing});
		const double length = std::sqrt (Dot (d, d));
		for (double &c : d)
			c /= length;
		const double scale = s.radius * std::sqrt (2.0 / (1.0 + Dot (d, axis)));
		uv[k] = {scale * Dot (d, right), -scale * Dot (d, up)};
	}
	return uv;
}

Uv Develop (const RidgeUv &s, const std::array<Point3, 3> &corners)
{
	const double along = Dot (s.axis, s.normal);
	Point3 down = {s.axis[0] - along * s.normal[0], s.axis[1] - along * s.normal[1], s.axis[2] - along * s.normal[2]};
	const double length = std::sqrt (Dot (down, down));
	for (double &c : down)
		c /= length;
	const Point3 right = Cross (s.normal, down);
	Uv uv;
	for (std::size_t k = 0; k < 3; ++k)
		uv[k] = {s.girth + Dot (right, Minus (corners[k], s.point)), Dot (down, corners[k])};
	return uv;
}

Uv Develop (const AffineUv &s, const std::array<Point3, 3> &corners)
{
	Uv uv;
	for (std::size_t k = 0; k < 3; ++k)
	{
		const Point3 d = Minus (corners[k], s.point);
		uv[k] = {s.at[0] + Dot (s.alongU, d), s.at[1] + Dot (s.alongV, d)};
	}
	return uv;
}

} // namespace

std::vector<UvSurface> BayBands (const ArchedBay &bay, const Point3 &origin, const Point3 &across, const Point3 &inward)
{
	const std::vector<BayStage> &stages = bay.stages;
	const auto isStep = [&] (std::size_t s) { return stages[s].depth == stages[s + 1].depth; };
	std::vector<UvSurface> bands;
	double jamb = 0.0, sill = 0.0;
	for (std::size_t s = 0; s + 1 < stages.size (); ++s)
	{
		const BayStage &a = stages[s], &b = stages[s + 1];
		BayUv band;
		band.origin = origin;
		band.across = across;
		band.inward = inward;
		band.depth = a.depth;
		band.jamb = jamb;
		band.sill = sill;
		std::size_t first = s, last = s + 1;
		if (isStep (s))
			band.step = b.halfWidth < a.halfWidth ? -1 : 1;
		else
		{
			const double depth = b.depth - a.depth;
			band.jambScale = std::hypot (1.0, (b.halfWidth - a.halfWidth) / depth);
			band.sillScale = std::hypot (1.0, (b.sill - a.sill) / depth);
			jamb += depth * band.jambScale;
			sill += depth * band.sillScale;
			while (first > 0 && !isStep (first - 1))
				--first;
			while (last + 1 < stages.size () && !isStep (last))
				++last;
		}
		double least = a.halfWidth, most = a.halfWidth;
		for (std::size_t i = first; i <= last; ++i)
		{
			least = std::min (least, stages[i].halfWidth);
			most = std::max (most, stages[i].halfWidth);
		}
		band.radius = (least + most) / 2.0 + bay.centerOffset;
		band.offset = bay.centerOffset;
		bands.emplace_back (band);
	}
	return bands;
}

ConeUv TiledCone (double centerX, double eaves, double slope, int sectors, int side)
{
	ConeUv cone;
	cone.centerX = centerX;
	cone.eaves = eaves;
	cone.run = 1.0 / std::hypot (1.0, slope);
	cone.rise = slope * cone.run;
	cone.side = side;
	cone.sectors = sectors;
	const double channels = kPi * eaves / sectors / kTileChannelMeters;   // canaux par secteur
	const int most = std::max (4, static_cast<int> (std::ceil (channels)));
	double best = -1.0;
	for (int q = 1; q <= sectors; ++q)
		for (int m = 1; sectors % q == 0 && m <= most; ++m)
		{
			// Groupe large : canaux plus loin de la ligne de pente. A etirement voisin,
			// le plus etroit.
			const double cost = std::fabs (std::log (q * channels / m)) + 0.02 * m;
			if (best < 0.0 || cost < best)
			{
				best = cost;
				cone.groupSectors = q;
				cone.groupChannels = m;
			}
		}
	return cone;
}

UvMap PlanarUv (const Mesh &mesh, const std::vector<Point3> &normals)
{
	UvMap map;
	for (const Point3 &n : normals)
		map.surfaces.emplace_back (PlaneUv {n});
	for (unsigned f = 0; f < mesh.GetNFaces (); ++f)
	{
		std::array<Point3, 3> p;
		for (unsigned k = 0; k < 3; ++k)
		{
			float v[3];
			mesh.GetVertex (static_cast<unsigned> (mesh.GetFaceVertex (f, k)), v);
			p[k] = {v[0], v[1], v[2]};
		}
		const Point3 n = NormalOf (p);
		const auto nearest = std::max_element (normals.begin (), normals.end (),
		                                       [&n] (const Point3 &a, const Point3 &b) { return Dot (a, n) < Dot (b, n); });
		map.ofFace.push_back (static_cast<unsigned> (nearest - normals.begin ()));
	}
	return map;
}

std::array<Point2, 3> DevelopUv (const UvSurface &surface, const std::array<Point3, 3> &corners)
{
	return std::visit ([&corners] (const auto &s) { return Develop (s, corners); }, surface);
}

UvWriter::UvWriter (const Mesh &mesh) : m_mesh (mesh)
{
	m_corners.reserve (3 * static_cast<std::size_t> (mesh.GetNFaces ()));
}

void UvWriter::Add (unsigned face, const UvSurface &surface, double tile)
{
	const auto triangle = m_mesh.FaceAt (face);
	if (triangle->GetNVertices () != 3)
		throw std::invalid_argument ("UV : face " + std::to_string (face) + " qui n'est pas un triangle");
	std::array<Point3, 3> p;
	std::array<unsigned, 3> vertex {};
	for (unsigned k = 0; k < 3; ++k)
	{
		vertex[k] = static_cast<unsigned> (triangle->GetVertex (k));
		float v[3];
		m_mesh.GetVertex (vertex[k], v);
		p[k] = {v[0], v[1], v[2]};
	}
	const std::array<Point2, 3> uv = DevelopUv (surface, p);
	for (unsigned k = 0; k < 3; ++k)
	{
		// + 0 : -0 et 0 sont la meme valeur.
		const float u = static_cast<float> (uv[k][0] / tile) + 0.0f, v = static_cast<float> (uv[k][1] / tile) + 0.0f;
		if (!std::isfinite (u) || !std::isfinite (v))
			throw std::invalid_argument ("UV : face " + std::to_string (face) + ", valeur non finie");
		m_corners.push_back ({vertex[k], u, v, 3 * face + k});
	}
}

void UvWriter::Write (Mesh &mesh) const
{
	if (m_corners.empty ())
		return;
	std::vector<Corner> sorted = m_corners;
	const auto key = [] (const Corner &c) { return std::tie (c.vertex, c.u, c.v); };
	std::sort (sorted.begin (), sorted.end (), [&key] (const Corner &a, const Corner &b) {
		return key (a) != key (b) ? key (a) < key (b) : a.corner < b.corner;
	});
	std::vector<float> uv;
	std::vector<std::pair<unsigned, unsigned>> indices;   // coin, rang de son UV
	bool parallel = true;
	for (std::size_t i = 0; i < sorted.size (); ++i)
	{
		if (i == 0 || key (sorted[i]) != key (sorted[i - 1]))
			uv.insert (uv.end (), {sorted[i].u, sorted[i].v});
		indices.emplace_back (sorted[i].corner, static_cast<unsigned> (uv.size () / 2 - 1));
		parallel = parallel && indices.back ().second == sorted[i].vertex;
	}
	// Autant d'UV que de sommets : Mesh::SplitVerticesByUVSeams les tient pour
	// paralleles aux sommets. Quand ils ne le sont pas, un UV que rien ne designe
	// leve l'ambiguite.
	if (uv.size () == 2 * static_cast<std::size_t> (mesh.GetNVertices ()) && !parallel)
		uv.insert (uv.end (), 2, 0.0f);
	const unsigned count = static_cast<unsigned> (uv.size () / 2);
	mesh.SetTextureCoordinates (std::move (uv), count);
	for (unsigned f = 0; f < mesh.GetNFaces (); ++f)
		mesh.FaceAt (f)->SetUsesTextureCoordinates (false);
	for (const auto &[corner, index] : indices)
	{
		const auto face = mesh.FaceAt (corner / 3);
		face->SetUsesTextureCoordinates (true);
		face->SetTexCoord (corner % 3, index);
	}
}

} // namespace romanesque
} // namespace cgarchi
