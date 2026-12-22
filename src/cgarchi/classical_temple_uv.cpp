#include <cgarchi/classical_temple_uv.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>

#include "mesh.h"
#include "mesh_crease_normals.h"

namespace cgarchi
{
namespace classical
{

namespace
{
	constexpr double kPi = 3.14159265358979323846;
	constexpr unsigned kNone = 0xFFFFFFFFu;

	using Vec3 = std::array<double, 3>;
	using Vec2 = std::array<double, 2>;
	using Triangle = std::array<unsigned, 3>;   // indices locaux a la piece

	Vec3 Sub (const Vec3 &a, const Vec3 &b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
	double Dot (const Vec3 &a, const Vec3 &b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
	Vec3 Cross (const Vec3 &a, const Vec3 &b)
	{
		return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
	}
	double Length (const Vec3 &a) { return std::sqrt (Dot (a, a)); }

	// Cosinus de l'angle sous lequel deux normales partagent un plan de projection.
	double PlaneCosine ()
	{
		static const double cosine = std::cos (kTempleUvPlaneAngleDeg * kPi / 180.0);
		return cosine;
	}

	[[noreturn]] void Refuse (const std::string &reason) { throw std::invalid_argument ("UV : " + reason); }

	// Une piece, en coordonnees doubles rapportees au centre de sa boite.
	struct Piece
	{
		std::vector<Vec3>     points;
		std::vector<Triangle> faces;
		std::vector<Vec3>     normals;   // unitaires ; (0, 0, 1) pour une face d'aire nulle
		std::vector<double>   areas;
	};

	// Tableau d'UV du maillage et indices de ses coins, trois par face.
	class UvPool
	{
	public:
		UvPool (std::size_t vertices, std::size_t faces) : m_corners (3 * faces, kNone)
		{
			// Deux UV par sommet : ordre de grandeur d'un temple, pas une borne.
			m_uv.reserve (4 * vertices);
			m_next.reserve (2 * vertices);
		}

		// Ouvre une piece de `vertices` sommets.
		void Begin (std::size_t vertices, const Vec2 &offset, double tileSize)
		{
			m_head.assign (vertices, kNone);
			m_offset = offset;
			m_tileSize = tileSize;
		}

		// UV d'un coin, en longueurs du maillage, V vers le haut de la face.
		void Set (std::size_t corner, unsigned vertex, const Vec2 &at)
		{
			const float u = static_cast<float> (at[0] / m_tileSize + m_offset[0]);
			const float v = static_cast<float> (-at[1] / m_tileSize + m_offset[1]);
			if (!std::isfinite (u) || !std::isfinite (v))
				Refuse ("coordonnee non finie, 'tileSize' trop petit pour ce maillage");
			unsigned index = m_head[vertex];
			while (index != kNone && !(m_uv[2 * std::size_t (index)] == u && m_uv[2 * std::size_t (index) + 1] == v))
				index = m_next[index];
			if (index == kNone)
			{
				index = static_cast<unsigned> (m_next.size ());
				m_next.push_back (m_head[vertex]);
				m_head[vertex] = index;
				m_uv.push_back (u);
				m_uv.push_back (v);
			}
			m_corners[corner] = index;
		}

		const std::vector<unsigned> &Corners () const { return m_corners; }
		unsigned Count () const { return static_cast<unsigned> (m_next.size ()); }
		std::vector<float> TakeUv () { return std::move (m_uv); }

	private:
		std::vector<float>    m_uv;
		std::vector<unsigned> m_next;   // UV suivant du meme sommet
		std::vector<unsigned> m_head;   // premier UV de chaque sommet de la piece ouverte
		std::vector<unsigned> m_corners;
		Vec2                  m_offset {};
		double                m_tileSize = 1.0;
	};

	// Repere direct (t, b, n) : t horizontal, b vers le haut de la pente.
	struct PlaneFrame
	{
		Vec3 n, t, b;

		Vec2 At (const Vec3 &p) const { return {Dot (p, t), Dot (p, b)}; }
	};

	PlaneFrame FrameOf (const Vec3 &n)
	{
		Vec3 t {-n[1], n[0], 0.0};   // Z x n
		if (std::fabs (n[2]) >= PlaneCosine ())
			t = {n[2] * n[2] + n[1] * n[1], -n[0] * n[1], -n[0] * n[2]};   // X ramene dans le plan
		const double length = Length (t);
		t = {t[0] / length, t[1] / length, t[2] / length};
		return {n, t, Cross (n, t)};
	}

	// Plans de projection d'une piece : les six directions des axes, puis un plan
	// par groupe de normales obliques.
	class PlaneFrames
	{
	public:
		PlaneFrames ()
		{
			for (const double sign : {1.0, -1.0})
				for (std::size_t axis = 0; axis < 3; ++axis)
				{
					Vec3 n {};
					n[axis] = sign;
					m_frames.push_back (FrameOf (n));
				}
		}

		// Valide jusqu'a l'appel suivant.
		const PlaneFrame &Of (const Vec3 &n)
		{
			// Le premier plan admis, et non le plus proche : un plan ajoute ensuite ne
			// change pas celui d'une normale deja vue.
			for (const PlaneFrame &frame : m_frames)
				if (Dot (frame.n, n) >= PlaneCosine ())
					return frame;
			m_frames.push_back (FrameOf (n));
			return m_frames.back ();
		}

	private:
		std::vector<PlaneFrame> m_frames;
	};

	void ProjectFace (const Piece &piece, std::size_t face, const PlaneFrame &frame, std::size_t firstCorner, UvPool &pool)
	{
		for (std::size_t k = 0; k < 3; ++k)
		{
			const unsigned v = piece.faces[face][k];
			pool.Set (firstCorner + 3 * face + k, v, frame.At (piece.points[v]));
		}
	}

	void ProjectOnPlanes (const Piece &piece, std::size_t firstCorner, UvPool &pool)
	{
		PlaneFrames frames;
		for (std::size_t f = 0; f < piece.faces.size (); ++f)
			ProjectFace (piece, f, frames.Of (piece.normals[f]), firstCorner, pool);
	}

	// ------------------------------------------------------------------------
	//  Colonne sur un cylindre
	// ------------------------------------------------------------------------

	// Part de la hauteur ou chercher les sommets du pied et ceux du dessus : plus
	// que la denivelee qu'un raffinement donne a un anneau, moins que l'ecart de
	// deux anneaux du fut (kGreekDoricMaxShaftSegments) et que l'abaque.
	constexpr double kEndSlice = 0.005;

	// Ecart relatif admis entre un sommet de l'abaque et le contour de la colonne :
	// l'axe d'une colonne raffinee n'est connu qu'a la denivelee de ses anneaux pres.
	constexpr double kContourTolerance = 1e-3;

	// Sommets de la colonne rapportes a son axe : x et y depuis l'axe, a leur cote.
	std::vector<Vec3> AboutAxis (const std::vector<Vec3> &points)
	{
		double low = std::numeric_limits<double>::max (), high = -low;
		for (const Vec3 &p : points)
		{
			low = std::min (low, p[2]);
			high = std::max (high, p[2]);
		}
		const double slice = kEndSlice * (high - low);
		const auto centreOf = [&points] (double from, double to) {
			Vec2 least {std::numeric_limits<double>::max (), std::numeric_limits<double>::max ()};
			Vec2 most {-least[0], -least[1]};
			for (const Vec3 &p : points)
				if (p[2] >= from && p[2] <= to)
					for (std::size_t k = 0; k < 2; ++k)
					{
						least[k] = std::min (least[k], p[k]);
						most[k] = std::max (most[k], p[k]);
					}
			return Vec2 {(least[0] + most[0]) / 2.0, (least[1] + most[1]) / 2.0};
		};
		const Vec2 foot = centreOf (low, low + slice), top = centreOf (high - slice, high);
		std::vector<Vec3> local (points);
		for (Vec3 &p : local)
		{
			const double t = high > low ? (p[2] - low) / (high - low) : 0.0;
			for (std::size_t k = 0; k < 2; ++k)
				p[k] -= foot[k] + t * (top[k] - foot[k]);
		}
		return local;
	}

	// Vrai si la face est dans un cote du contour carre de la colonne, ses trois
	// sommets et sa normale : face de l'abaque.
	bool OnContour (const std::vector<Vec3> &local, const Triangle &face, const Vec3 &normal, const Vec2 &half)
	{
		for (std::size_t k = 0; k < 2; ++k)
			for (const double sign : {1.0, -1.0})
				if (sign * normal[k] >= PlaneCosine () && std::all_of (face.begin (), face.end (), [&] (unsigned v) {
					    return sign * local[v][k] >= half[k] * (1.0 - kContourTolerance);
				    }))
					return true;
		return false;
	}

	void ProjectOnCylinder (const Piece &piece, std::size_t firstCorner, UvPool &pool)
	{
		const std::vector<Vec3> local = AboutAxis (piece.points);
		Vec2 half {};
		for (const Vec3 &p : local)
			for (std::size_t k = 0; k < 2; ++k)
				half[k] = std::max (half[k], std::fabs (p[k]));

		std::vector<double> radius (local.size ()), angle (local.size ());
		for (std::size_t v = 0; v < local.size (); ++v)
		{
			radius[v] = std::hypot (local[v][0], local[v][1]);
			angle[v] = std::atan2 (local[v][1], local[v][0]);
		}

		std::vector<char> planar (piece.faces.size (), 0);
		double weighted = 0.0, area = 0.0;
		for (std::size_t f = 0; f < piece.faces.size (); ++f)
		{
			const Triangle &face = piece.faces[f];
			planar[f] = std::fabs (piece.normals[f][2]) >= PlaneCosine () || OnContour (local, face, piece.normals[f], half) ? 1 : 0;
			if (!planar[f])
			{
				weighted += piece.areas[f] * (radius[face[0]] + radius[face[1]] + radius[face[2]]) / 3.0;
				area += piece.areas[f];
			}
		}
		const double meanRadius = area > 0.0 ? weighted / area : 0.0;

		PlaneFrames frames;
		// Normales dans le demi-plan meridien (rayon, cote), une par groupe.
		std::vector<Vec2> slopes {{1.0, 0.0}, {-1.0, 0.0}};
		for (std::size_t f = 0; f < piece.faces.size (); ++f)
		{
			if (planar[f])
			{
				ProjectFace (piece, f, frames.Of (piece.normals[f]), firstCorner, pool);
				continue;
			}
			const Triangle &face = piece.faces[f];
			const Vec3 &n = piece.normals[f];
			const double x = local[face[0]][0] + local[face[1]][0] + local[face[2]][0];
			const double y = local[face[0]][1] + local[face[1]][1] + local[face[2]][1];
			const double outward = n[0] * x + n[1] * y >= 0.0 ? 1.0 : -1.0;
			const Vec2 meridian {outward * std::hypot (n[0], n[1]), n[2]};
			const auto near = [&meridian] (const Vec2 &s) {
				return s[0] * meridian[0] + s[1] * meridian[1] >= PlaneCosine ();
			};
			auto slope = std::find_if (slopes.begin (), slopes.end (), near);
			if (slope == slopes.end ())
				slope = slopes.insert (slopes.end (), meridian);
			const double middle = std::atan2 (y, x);
			for (std::size_t k = 0; k < 3; ++k)
			{
				const unsigned v = face[k];
				double turn = angle[v];
				if (turn - middle > kPi)
					turn -= 2.0 * kPi;
				else if (turn - middle < -kPi)
					turn += 2.0 * kPi;
				// Montee le long du meridien : (-n_z, |n_xy|), du cote de la normale.
				const double rise = outward * ((*slope)[0] * local[v][2] - (*slope)[1] * radius[v]);
				pool.Set (firstCorner + 3 * f + k, v, {outward * turn * meanRadius, rise});
			}
		}
	}

	// ------------------------------------------------------------------------
	//  Colonne developpee
	// ------------------------------------------------------------------------

	// Vrai si l'image `at` du triangle garde les longueurs a `tolerance` pres dans
	// toute direction, sans le retourner.
	bool KeepsScale (const Vec3 &a, const Vec3 &b, const Vec3 &c, const std::array<Vec2, 3> &at, double tolerance)
	{
		const Vec3 ab = Sub (b, a), ac = Sub (c, a);
		const double x1 = Length (ab);
		if (!(x1 > 0.0))
			return false;
		const double x2 = Dot (ab, ac) / x1, y2 = Length (Cross (ab, ac)) / x1;
		if (!(y2 > 0.0))
			return false;
		// Colonnes de la matrice qui envoie le plan du triangle sur les UV.
		const Vec2 p {(at[1][0] - at[0][0]) / x1, (at[1][1] - at[0][1]) / x1};
		const Vec2 q {(at[2][0] - at[0][0] - p[0] * x2) / y2, (at[2][1] - at[0][1] - p[1] * x2) / y2};
		const double pp = p[0] * p[0] + p[1] * p[1], qq = q[0] * q[0] + q[1] * q[1], pq = p[0] * q[0] + p[1] * q[1];
		const double mean = (pp + qq) / 2.0, spread = std::hypot ((pp - qq) / 2.0, pq);
		const double least = 1.0 - tolerance, most = 1.0 + tolerance;
		return p[0] * q[1] - p[1] * q[0] > 0.0 && mean - spread >= least * least && mean + spread <= most * most;
	}

	// Pour chaque coin k d'une face, face voisine par l'arete (k, k + 1) si elle est
	// plus douce que le seuil des normales ; kNone sinon.
	std::vector<unsigned> SmoothNeighbours (const Piece &piece)
	{
		struct Edge
		{
			unsigned low, high, corner;
		};
		std::vector<Edge> edges;
		edges.reserve (3 * piece.faces.size ());
		for (std::size_t f = 0; f < piece.faces.size (); ++f)
			for (std::size_t k = 0; k < 3; ++k)
			{
				const unsigned a = piece.faces[f][k], b = piece.faces[f][(k + 1) % 3];
				edges.push_back ({std::min (a, b), std::max (a, b), static_cast<unsigned> (3 * f + k)});
			}
		std::sort (edges.begin (), edges.end (), [] (const Edge &a, const Edge &b) {
			return a.low != b.low ? a.low < b.low : a.high != b.high ? a.high < b.high : a.corner < b.corner;
		});
		const double crease = std::cos (static_cast<double> (kDefaultCreaseAngleDeg) * kPi / 180.0);
		std::vector<unsigned> neighbours (3 * piece.faces.size (), kNone);
		for (std::size_t first = 0; first < edges.size ();)
		{
			std::size_t last = first + 1;
			while (last < edges.size () && edges[last].low == edges[first].low && edges[last].high == edges[first].high)
				++last;
			if (last - first == 2)
			{
				const unsigned c0 = edges[first].corner, c1 = edges[first + 1].corner;
				if (Dot (piece.normals[c0 / 3], piece.normals[c1 / 3]) > crease)
				{
					neighbours[c0] = c1 / 3;
					neighbours[c1] = c0 / 3;
				}
			}
			first = last;
		}
		return neighbours;
	}

	void Unroll (const Piece &piece, std::size_t firstCorner, UvPool &pool)
	{
		const std::vector<unsigned> neighbours = SmoothNeighbours (piece);
		std::vector<char> done (piece.faces.size (), 0);
		std::vector<unsigned> chartOf (piece.points.size (), kNone);   // derniere nappe qui a pose le sommet
		std::vector<Vec2> at (piece.points.size ());                   // sa place dans cette nappe
		// Faces a poser, par la plus longue arete commune d'abord : la direction qu'une
		// arete transmet est d'autant plus sure qu'elle est longue.
		std::vector<std::pair<double, unsigned>> front;
		for (std::size_t seed = 0; seed < piece.faces.size (); ++seed)
		{
			if (done[seed])
				continue;
			const unsigned chart = static_cast<unsigned> (seed);
			const auto lay = [&] (std::size_t f, const std::array<Vec2, 3> &place) {
				for (std::size_t k = 0; k < 3; ++k)
				{
					const unsigned v = piece.faces[f][k];
					chartOf[v] = chart;
					at[v] = place[k];
					pool.Set (firstCorner + 3 * f + k, v, place[k]);
					if (const unsigned next = neighbours[3 * f + k]; next != kNone && !done[next])
					{
						front.emplace_back (Length (Sub (piece.points[piece.faces[f][(k + 1) % 3]], piece.points[v])), next);
						std::push_heap (front.begin (), front.end ());
					}
				}
				done[f] = 1;
			};

			// Premiere face : dans son plan ; sur le tour, U part de l'arc au centre de
			// la face, pour que deux cannelures ne montrent pas la meme bande.
			const Triangle &face = piece.faces[seed];
			const PlaneFrame frame = FrameOf (piece.normals[seed]);
			Vec3 centre {};
			for (const unsigned v : face)
				for (std::size_t k = 0; k < 3; ++k)
					centre[k] += piece.points[v][k] / 3.0;
			Vec2 origin = frame.At (centre);
			if (std::fabs (piece.normals[seed][2]) < PlaneCosine ())
				origin[0] = std::hypot (centre[0], centre[1]) * std::atan2 (centre[1], centre[0]);
			std::array<Vec2, 3> place;
			for (std::size_t k = 0; k < 3; ++k)
			{
				const Vec2 local = frame.At (Sub (piece.points[face[k]], centre));
				place[k] = {origin[0] + local[0], origin[1] + local[1]};
			}
			lay (seed, place);

			while (!front.empty ())
			{
				std::pop_heap (front.begin (), front.end ());
				const std::size_t f = front.back ().second;
				front.pop_back ();
				if (done[f])
					continue;
				const Triangle &t = piece.faces[f];
				std::size_t missing = 3, missingCount = 0;
				for (std::size_t k = 0; k < 3; ++k)
				{
					place[k] = at[t[k]];
					if (chartOf[t[k]] != chart)
					{
						missing = k;
						++missingCount;
					}
				}
				if (missingCount > 1)
					continue;
				if (missingCount == 1)
				{
					// Sommet a la gauche de l'arete posee a -> b, a ses distances reelles.
					const std::size_t ka = (missing + 1) % 3, kb = (missing + 2) % 3;
					const Vec3 ab = Sub (piece.points[t[kb]], piece.points[t[ka]]);
					const Vec3 ac = Sub (piece.points[t[missing]], piece.points[t[ka]]);
					const double length = Length (ab);
					const double drawn = std::hypot (place[kb][0] - place[ka][0], place[kb][1] - place[ka][1]);
					if (!(length > 0.0) || !(drawn > 0.0))
						continue;
					const Vec2 dir {(place[kb][0] - place[ka][0]) / drawn, (place[kb][1] - place[ka][1]) / drawn};
					const double along = Dot (ab, ac) / length - length / 2.0, across = Length (Cross (ab, ac)) / length;
					place[missing] = {(place[ka][0] + place[kb][0]) / 2.0 + dir[0] * along - dir[1] * across,
					                  (place[ka][1] + place[kb][1]) / 2.0 + dir[1] * along + dir[0] * across};
				}
				if (KeepsScale (piece.points[t[0]], piece.points[t[1]], piece.points[t[2]], place, kTempleUvUnrollTolerance))
					lay (f, place);
			}
		}
	}

	// ------------------------------------------------------------------------

	Piece ReadPiece (const Mesh &mesh, const TempleMeshPart &part)
	{
		Piece piece;
		const std::vector<float> &vertices = mesh.GetVertices ();
		piece.points.resize (part.vertexCount);
		Vec3 least, most;
		least.fill (std::numeric_limits<double>::max ());
		most.fill (std::numeric_limits<double>::lowest ());
		for (std::size_t v = 0; v < piece.points.size (); ++v)
			for (std::size_t k = 0; k < 3; ++k)
			{
				const double c = vertices[3 * (part.firstVertex + v) + k];
				if (!std::isfinite (c))
					Refuse ("sommet " + std::to_string (part.firstVertex + v) + " non fini");
				piece.points[v][k] = c;
				least[k] = std::min (least[k], c);
				most[k] = std::max (most[k], c);
			}
		for (Vec3 &p : piece.points)
			for (std::size_t k = 0; k < 3; ++k)
				p[k] -= (least[k] + most[k]) / 2.0;

		piece.faces.resize (part.faceCount);
		piece.normals.resize (part.faceCount);
		piece.areas.resize (part.faceCount);
		for (std::size_t f = 0; f < piece.faces.size (); ++f)
		{
			const unsigned index = part.firstFace + static_cast<unsigned> (f);
			const auto face = mesh.FaceAt (index);
			if (face->GetNVertices () != 3)
				Refuse ("face " + std::to_string (index) + " qui n'est pas un triangle");
			for (unsigned k = 0; k < 3; ++k)
			{
				const unsigned v = static_cast<unsigned> (face->GetVertex (k));
				if (v < part.firstVertex || v - part.firstVertex >= part.vertexCount)
					Refuse ("face " + std::to_string (index) + ", sommet hors de sa piece");
				piece.faces[f][k] = v - part.firstVertex;
			}
			const Vec3 &a = piece.points[piece.faces[f][0]];
			const Vec3 n = Cross (Sub (piece.points[piece.faces[f][1]], a), Sub (piece.points[piece.faces[f][2]], a));
			const double length = Length (n);
			piece.areas[f] = length / 2.0;
			piece.normals[f] = length > 0.0 ? Vec3 {n[0] / length, n[1] / length, n[2] / length} : Vec3 {0.0, 0.0, 1.0};
		}
		return piece;
	}

	// Les plages couvrent chaque face une fois et tiennent dans le maillage.
	void CheckParts (const Mesh &mesh, const std::vector<TempleMeshPart> &parts)
	{
		std::vector<char> covered (mesh.GetNFaces (), 0);
		for (const TempleMeshPart &part : parts)
		{
			if (part.firstFace > mesh.GetNFaces () || part.faceCount > mesh.GetNFaces () - part.firstFace ||
			    part.firstVertex > mesh.GetNVertices () || part.vertexCount > mesh.GetNVertices () - part.firstVertex)
				Refuse ("plage hors du maillage");
			for (unsigned f = part.firstFace; f < part.firstFace + part.faceCount; ++f)
			{
				if (covered[f])
					Refuse ("face " + std::to_string (f) + " dans deux plages");
				covered[f] = 1;
			}
		}
		const auto missing = std::find (covered.begin (), covered.end (), char (0));
		if (missing != covered.end ())
			Refuse ("face " + std::to_string (missing - covered.begin ()) + " hors de toute plage");
	}
} // namespace

bool IsTempleColumn (TempleElement element)
{
	using E = TempleElement;
	return element == E::Column || element == E::PorchColumn || element == E::InteriorLowerColumn ||
	       element == E::InteriorUpperColumn || element == E::ColonnadeLowerColumn || element == E::ColonnadeUpperColumn;
}

std::array<double, 2> TempleUvOffset (const TempleAddress &address)
{
	// Depart de chaque (element, cote) : melange de bits (finaliseur de splitmix64).
	std::uint64_t h = (static_cast<std::uint64_t> (address.element) << 8 | static_cast<std::uint64_t> (address.side)) +
	                  0x9E3779B97F4A7C15ull;
	h = (h ^ (h >> 30)) * 0xBF58476D1CE4E5B9ull;
	h = (h ^ (h >> 27)) * 0x94D049BB133111EBull;
	h ^= h >> 31;
	// Un pas par rang, suite a faible discrepance de dimension 2 : 1/p et 1/p^2, p
	// le nombre plastique, en 1/65536 de carreau.
	const std::uint32_t rank = static_cast<std::uint32_t> (address.index);
	const std::uint32_t u = (static_cast<std::uint32_t> (h & 0xFFFFu) + rank * 49472u) & 0xFFFFu;
	const std::uint32_t v = (static_cast<std::uint32_t> (h >> 16 & 0xFFFFu) + rank * 37345u) & 0xFFFFu;
	return {u / 65536.0, v / 65536.0};
}

void GenerateTempleUv (Mesh &mesh, const std::vector<TempleMeshPart> &parts, const TempleUvSettings &settings)
{
	if (!std::isfinite (settings.tileSize) || !(settings.tileSize > 0.0))
		Refuse ("'tileSize' doit etre fini et > 0");
	CheckParts (mesh, parts);

	UvPool pool (mesh.GetNVertices (), mesh.GetNFaces ());
	for (const TempleMeshPart &part : parts)
	{
		const Piece piece = ReadPiece (mesh, part);
		pool.Begin (piece.points.size (), settings.pieceOffset ? TempleUvOffset (part.address) : Vec2 {}, settings.tileSize);
		const std::size_t firstCorner = 3 * static_cast<std::size_t> (part.firstFace);
		if (!IsTempleColumn (part.address.element))
			ProjectOnPlanes (piece, firstCorner, pool);
		else if (settings.columns == TempleColumnUv::Cylinder)
			ProjectOnCylinder (piece, firstCorner, pool);
		else
			Unroll (piece, firstCorner, pool);
	}

	unsigned count = pool.Count ();
	std::vector<float> uv = pool.TakeUv ();
	const std::vector<unsigned> &corners = pool.Corners ();
	// Autant d'UV que de sommets : Mesh::SplitVerticesByUVSeams les tient pour
	// paralleles aux sommets et ne dedouble rien. Quand ils ne le sont pas, un UV
	// que rien ne designe leve l'ambiguite.
	if (count == mesh.GetNVertices ())
	{
		bool parallel = true;
		for (unsigned f = 0; f < mesh.GetNFaces () && parallel; ++f)
			for (unsigned k = 0; k < 3; ++k)
				parallel = parallel && corners[3 * static_cast<std::size_t> (f) + k] ==
				                           static_cast<unsigned> (mesh.FaceAt (f)->GetVertex (k));
		if (!parallel)
		{
			uv.insert (uv.end (), 2, 0.0f);
			++count;
		}
	}
	mesh.SetTextureCoordinates (std::move (uv), count);
	for (unsigned f = 0; f < mesh.GetNFaces (); ++f)
	{
		const auto face = mesh.FaceAt (f);
		face->SetUsesTextureCoordinates (true);
		for (unsigned k = 0; k < 3; ++k)
			face->SetTexCoord (k, corners[3 * static_cast<std::size_t> (f) + k]);
	}
}

} // namespace classical
} // namespace cgarchi
