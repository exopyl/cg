#include "thumbnail_raster.h"

#include "material.h"
#include "material_convert.h"
#include "material_pbr.h"
#include "mesh.h"
#include "mesh_crease_normals.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>

namespace
{

struct Vec3 { float x = 0.f, y = 0.f, z = 0.f; };

float Dot (const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec3  Cross (const Vec3& a, const Vec3& b)
{
	return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x };
}
Vec3  Normalized (const Vec3& v)
{
	const float n = std::sqrt (Dot (v, v));
	return n > 0.f ? Vec3 { v.x / n, v.y / n, v.z / n } : Vec3 {};
}
bool  Finite (const Vec3& v) { return std::isfinite (v.x) && std::isfinite (v.y) && std::isfinite (v.z); }
Vec3  At (const std::vector<float>& a, std::size_t i) { return { a[3 * i], a[3 * i + 1], a[3 * i + 2] }; }

constexpr Vec3 kGrey { 0.72f, 0.74f, 0.78f };

// Repere de la vue. `toEye` pointe vers l'observateur : devant, a droite, au-dessus.
struct View
{
	Vec3 toEye = Normalized ({ 0.55f, -1.f, 0.6f });
	Vec3 right = Normalized (Cross ({ 0.f, 0.f, 1.f }, toEye));
	Vec3 up    = Cross (toEye, right);
	Vec3 light = Normalized ({ toEye.x + 0.5f * up.x - 0.45f * right.x,
	                           toEye.y + 0.5f * up.y - 0.45f * right.y,
	                           toEye.z + 0.5f * up.z - 0.45f * right.z });

	// Position ecran (avant cadrage) et profondeur, croissante vers l'observateur.
	Vec3 Project (const Vec3& p) const { return { Dot (p, right), Dot (p, up), Dot (p, toEye) }; }
};

struct Canvas
{
	int size = 0;
	std::vector<float> depth;
	std::vector<Vec3>  color;

	explicit Canvas (int n)
		: size (n),
		  depth (static_cast<std::size_t> (n) * n, -std::numeric_limits<float>::infinity ()),
		  color (static_cast<std::size_t> (n) * n) {}

	bool Visible (int x, int y, float z) const
	{
		return z > depth[static_cast<std::size_t> (y) * size + x];
	}
	void Put (int x, int y, float z, const Vec3& c)
	{
		if (x < 0 || y < 0 || x >= size || y >= size || !Visible (x, y, z))
			return;
		const std::size_t i = static_cast<std::size_t> (y) * size + x;
		depth[i] = z;
		color[i] = c;
	}
};

struct Framing
{
	float cx = 0.f, cy = 0.f, scale = 1.f, half = 0.f;
	Vec3 ToCanvas (const Vec3& p) const { return { half + (p.x - cx) * scale, half - (p.y - cy) * scale, p.z }; }
};

// Couleur de base d'un materiau, et sa texture s'il en porte une.
struct Paint
{
	bool       known = false;
	Vec3       diffuse = kGrey;
	const Img* image = nullptr;
	std::unique_ptr<Material> converted;   // projection Phong d'un materiau PBR, proprietaire de `image`

	explicit Paint (const Material* material)
	{
		if (material && material->GetType () == MATERIAL_PBR)
		{
			converted = cgpbr::toPhong (static_cast<const MaterialPbr&> (*material));
			material  = converted.get ();
		}
		if (!material)
			return;
		switch (material->GetType ())
		{
		case MATERIAL_COLOR:
		{
			const auto& m = static_cast<const MaterialColor&> (*material);
			diffuse = { m.GetFloatRed (), m.GetFloatGreen (), m.GetFloatBlue () };
			known = true;
			break;
		}
		case MATERIAL_COLOR_ADV:
		{
			const float* d = static_cast<const MaterialColorExt&> (*material).GetDiffuse ();
			diffuse = { d[0], d[1], d[2] };
			known = true;
			break;
		}
		case MATERIAL_TEXTURE:
		{
			const auto& m = static_cast<const MaterialTexture&> (*material);
			const float* d = m.GetDiffuse ();
			diffuse = { d[0], d[1], d[2] };
			image = m.GetImage ();
			if (image && (!image->data () || image->width () == 0 || image->height () == 0))
				image = nullptr;
			known = true;
			break;
		}
		default:
			break;
		}
	}

	Vec3 Sample (float u, float v) const
	{
		if (!image || !std::isfinite (u) || !std::isfinite (v))
			return diffuse;
		// Premiere ligne de l'image en v = 0, comme le televersement de cgre.
		const auto w = image->width (), h = image->height ();
		const auto x = std::min<unsigned int> (static_cast<unsigned int> ((u - std::floor (u)) * w), w - 1);
		const auto y = std::min<unsigned int> (static_cast<unsigned int> ((v - std::floor (v)) * h), h - 1);
		const unsigned char* p = image->data () + 4 * (static_cast<std::size_t> (y) * w + x);
		return { diffuse.x * p[0] / 255.f, diffuse.y * p[1] / 255.f, diffuse.z * p[2] / 255.f };
	}
};

Vec3 Shade (const Vec3& base, const Vec3& normal, const View& view)
{
	// Deux faces : la normale est tournee vers l'observateur.
	const float side = Dot (normal, view.toEye) < 0.f ? -1.f : 1.f;
	const float k = 0.32f + 0.72f * std::max (0.f, side * Dot (normal, view.light));
	return { base.x * k, base.y * k, base.z * k };
}

void DrawTriangle (Canvas& canvas, const View& view, const Framing& framing,
                   const Mesh::PolygonRenderData& data, const unsigned int* tri,
                   const Paint& paint, bool useVertexColors)
{
	Vec3 world[3], p[3];
	for (int k = 0; k < 3; ++k)
	{
		world[k] = At (data.positions, tri[k]);
		if (!Finite (world[k]))
			return;
		p[k] = framing.ToCanvas (view.Project (world[k]));
	}
	const float area = (p[1].x - p[0].x) * (p[2].y - p[0].y) - (p[2].x - p[0].x) * (p[1].y - p[0].y);
	if (area == 0.f || !std::isfinite (area))
		return;

	const Vec3 faceNormal = Normalized (Cross (
		{ world[1].x - world[0].x, world[1].y - world[0].y, world[1].z - world[0].z },
		{ world[2].x - world[0].x, world[2].y - world[0].y, world[2].z - world[0].z }));

	const bool textured = paint.image && !data.texCoords.empty ();
	const int x0 = std::max (0, static_cast<int> (std::floor (std::min ({ p[0].x, p[1].x, p[2].x }))));
	const int y0 = std::max (0, static_cast<int> (std::floor (std::min ({ p[0].y, p[1].y, p[2].y }))));
	const int x1 = std::min (canvas.size - 1, static_cast<int> (std::ceil (std::max ({ p[0].x, p[1].x, p[2].x }))));
	const int y1 = std::min (canvas.size - 1, static_cast<int> (std::ceil (std::max ({ p[0].y, p[1].y, p[2].y }))));

	for (int y = y0; y <= y1; ++y)
		for (int x = x0; x <= x1; ++x)
		{
			const float px = x + 0.5f, py = y + 0.5f;
			const float b0 = ((p[1].x - px) * (p[2].y - py) - (p[2].x - px) * (p[1].y - py)) / area;
			const float b1 = ((p[2].x - px) * (p[0].y - py) - (p[0].x - px) * (p[2].y - py)) / area;
			const float b2 = 1.f - b0 - b1;
			if (b0 < 0.f || b1 < 0.f || b2 < 0.f)
				continue;
			const float z = b0 * p[0].z + b1 * p[1].z + b2 * p[2].z;
			if (!canvas.Visible (x, y, z))
				continue;

			const auto mix = [&] (const std::vector<float>& a) {
				const Vec3 a0 = At (a, tri[0]), a1 = At (a, tri[1]), a2 = At (a, tri[2]);
				return Vec3 { b0 * a0.x + b1 * a1.x + b2 * a2.x,
				              b0 * a0.y + b1 * a1.y + b2 * a2.y,
				              b0 * a0.z + b1 * a1.z + b2 * a2.z };
			};
			Vec3 normal = faceNormal;
			if (!data.normals.empty ())
			{
				const Vec3 n = Normalized (mix (data.normals));
				if (Finite (n) && Dot (n, n) > 0.f)
					normal = n;
			}
			Vec3 base = paint.diffuse;
			if (textured)
			{
				const auto& t = data.texCoords;
				base = paint.Sample (b0 * t[2 * tri[0]]     + b1 * t[2 * tri[1]]     + b2 * t[2 * tri[2]],
				                     b0 * t[2 * tri[0] + 1] + b1 * t[2 * tri[1] + 1] + b2 * t[2 * tri[2] + 1]);
			}
			else if (useVertexColors)
				base = mix (data.colors);
			canvas.Put (x, y, z, Shade (base, normal, view));
		}
}

void DrawFaces (Canvas& canvas, const View& view, const Framing& framing, const Mesh& mesh)
{
	const Mesh::PolygonRenderData data = mesh.BuildCreaseRenderData (kDefaultCreaseAngleDeg);
	const std::size_t nVertices = data.positions.size () / 3;
	const bool hasColors = data.colors.size () == data.positions.size ();
	for (const Mesh::MaterialRange& range : data.materialRanges)
	{
		const Paint paint (range.materialId < mesh.GetNMaterials () ? mesh.GetMaterial (range.materialId) : nullptr);
		const std::size_t end = std::min<std::size_t> (static_cast<std::size_t> (range.offset) + range.count,
		                                               data.indices.size ());
		for (std::size_t i = range.offset; i + 2 < end; i += 3)
		{
			const unsigned int* tri = &data.indices[i];
			if (tri[0] < nVertices && tri[1] < nVertices && tri[2] < nVertices)
				DrawTriangle (canvas, view, framing, data, tri, paint, hasColors && !paint.known);
		}
	}
}

void DrawCloud (Canvas& canvas, const View& view, const Framing& framing, const Mesh& mesh, int supersample)
{
	const std::vector<float>& vertices = mesh.GetVertices ();
	const std::vector<float>& colors   = mesh.GetVertexColors ();
	const std::vector<float>& normals  = mesh.GetVertexNormals ();
	const std::size_t n = std::min<std::size_t> (mesh.GetNVertices (), vertices.size () / 3);

	// Un nuage peu dense demande des points plus gros pour rester lisible.
	const float side = std::sqrt (static_cast<float> (canvas.size) * canvas.size / (3.f * std::max<std::size_t> (n, 1)));
	const int radius = std::clamp (static_cast<int> (side / 2.f), supersample / 2, 2 * supersample);

	for (std::size_t i = 0; i < n; ++i)
	{
		const Vec3 w = At (vertices, i);
		if (!Finite (w))
			continue;
		const Vec3 p = framing.ToCanvas (view.Project (w));
		Vec3 c = colors.size () >= 3 * n ? At (colors, i) : kGrey;
		if (normals.size () >= 3 * n && Dot (At (normals, i), At (normals, i)) > 0.f)
			c = Shade (c, Normalized (At (normals, i)), view);
		const int x = static_cast<int> (p.x), y = static_cast<int> (p.y);
		for (int dy = -radius; dy <= radius; ++dy)
			for (int dx = -radius; dx <= radius; ++dx)
				if (dx * dx + dy * dy <= radius * radius)
					canvas.Put (x + dx, y + dy, p.z, c);
	}
}

void DrawLines (Canvas& canvas, const View& view, const Framing& framing, const Mesh& mesh, int supersample)
{
	const std::vector<float>& vertices = mesh.GetVertices ();
	const std::vector<unsigned int>& lines = mesh.GetLines ();
	const std::size_t n = vertices.size () / 3;
	for (std::size_t i = 0; i + 1 < lines.size (); i += 2)
	{
		if (lines[i] >= n || lines[i + 1] >= n)
			continue;
		const Vec3 a = At (vertices, lines[i]), b = At (vertices, lines[i + 1]);
		if (!Finite (a) || !Finite (b))
			continue;
		const Vec3 p = framing.ToCanvas (view.Project (a)), q = framing.ToCanvas (view.Project (b));
		const int steps = 1 + static_cast<int> (std::max (std::fabs (q.x - p.x), std::fabs (q.y - p.y)));
		for (int s = 0; s <= steps; ++s)
		{
			const float t = static_cast<float> (s) / steps;
			const int x = static_cast<int> (p.x + t * (q.x - p.x)), y = static_cast<int> (p.y + t * (q.y - p.y));
			for (int dy = 0; dy < supersample; ++dy)
				for (int dx = 0; dx < supersample; ++dx)
					canvas.Put (x + dx, y + dy, p.z + t * (q.z - p.z), { 0.15f, 0.45f, 0.85f });
		}
	}
}

} // namespace

bool RenderThumbnail (const std::vector<Mesh*>& meshes, int size, ThumbnailImage& out, int supersample)
{
	if (size < 8 || size > 4096 || supersample < 1 || supersample > 4)
		return false;

	const View view;
	constexpr float inf = std::numeric_limits<float>::infinity ();
	float x0 = inf, y0 = inf, x1 = -inf, y1 = -inf;
	for (const Mesh* mesh : meshes)
	{
		if (!mesh)
			continue;
		const std::vector<float>& v = mesh->GetVertices ();
		for (std::size_t i = 0; i < v.size () / 3; ++i)
		{
			const Vec3 p = view.Project (At (v, i));
			if (!Finite (p))
				continue;
			x0 = std::min (x0, p.x); x1 = std::max (x1, p.x);
			y0 = std::min (y0, p.y); y1 = std::max (y1, p.y);
		}
	}
	if (!(x0 <= x1) || !std::isfinite (x1 - x0) || !std::isfinite (y1 - y0))
		return false;

	Canvas canvas (size * supersample);
	Framing framing;
	const float extent = std::max (x1 - x0, y1 - y0);
	framing.cx    = x0 + 0.5f * (x1 - x0);
	framing.cy    = y0 + 0.5f * (y1 - y0);
	framing.half  = 0.5f * canvas.size;
	framing.scale = extent > 0.f ? 0.92f * canvas.size / extent : 1.f;

	for (const Mesh* mesh : meshes)
	{
		if (!mesh)
			continue;
		if (mesh->GetNFaces () > 0)
			DrawFaces (canvas, view, framing, *mesh);
		else if (mesh->GetNLines () == 0)
			DrawCloud (canvas, view, framing, *mesh, supersample);
		if (mesh->GetNLines () > 0)
			DrawLines (canvas, view, framing, *mesh, supersample);
	}

	out.size = size;
	out.rgba.assign (static_cast<std::size_t> (size) * size * 4, 0);
	const auto byte = [] (float f) {
		return static_cast<std::uint8_t> (std::isfinite (f) ? std::clamp (f, 0.f, 1.f) * 255.f + 0.5f : 0.f);
	};
	for (int y = 0; y < size; ++y)
		for (int x = 0; x < size; ++x)
		{
			Vec3 sum;
			int covered = 0;
			for (int sy = 0; sy < supersample; ++sy)
				for (int sx = 0; sx < supersample; ++sx)
				{
					const std::size_t i = static_cast<std::size_t> (y * supersample + sy) * canvas.size
					                      + x * supersample + sx;
					if (canvas.depth[i] == -inf)
						continue;
					++covered;
					sum.x += canvas.color[i].x; sum.y += canvas.color[i].y; sum.z += canvas.color[i].z;
				}
			if (covered == 0)
				continue;
			std::uint8_t* p = &out.rgba[4 * (static_cast<std::size_t> (y) * size + x)];
			p[0] = byte (sum.x / covered);
			p[1] = byte (sum.y / covered);
			p[2] = byte (sum.z / covered);
			p[3] = byte (static_cast<float> (covered) / (supersample * supersample));
		}
	return true;
}
