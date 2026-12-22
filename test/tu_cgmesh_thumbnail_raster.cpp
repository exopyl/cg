//
// Rendu logiciel des vignettes (src/cgmesh/thumbnail_raster.h).
//
#include <gtest/gtest.h>

#include "../src/cgmesh/material.h"
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/thumbnail_raster.h"

#include <limits>
#include <vector>

namespace {

const std::uint8_t* Pixel (const ThumbnailImage& image, int x, int y)
{
	return &image.rgba[4 * (static_cast<std::size_t> (y) * image.size + x)];
}

// Carre horizontal z = h, vu de dessus par la camera de trois quarts.
void MakeSquare (Mesh& mesh, float h, unsigned char r, unsigned char g, unsigned char b)
{
	const float v[] = { -1, -1, h,  1, -1, h,  1, 1, h,  -1, 1, h };
	mesh.SetVertices (4, v);
	mesh.SetTriangleFaces ({ 0, 1, 2, 0, 2, 3 });
	mesh.ApplyMaterial (mesh.Material_Add (new MaterialColor (r, g, b)));
}

} // namespace

TEST (ThumbnailRaster, RendersMaterialColorOnTransparentBackground)
{
	Mesh square;
	MakeSquare (square, 0.f, 255, 0, 0);
	ThumbnailImage image;
	ASSERT_TRUE (RenderThumbnail ({ &square }, 64, image));
	ASSERT_EQ (image.rgba.size (), 64u * 64u * 4u);
	EXPECT_EQ (Pixel (image, 0, 0)[3], 0);
	const std::uint8_t* c = Pixel (image, 32, 32);
	EXPECT_EQ (c[3], 255);
	EXPECT_GT (c[0], 60);
	EXPECT_EQ (c[1], 0);
	EXPECT_EQ (c[2], 0);
}

TEST (ThumbnailRaster, NearestSurfaceWinsWhateverTheOrder)
{
	Mesh low, high;
	MakeSquare (low, 0.f, 255, 0, 0);
	MakeSquare (high, 0.1f, 0, 0, 255);
	for (const std::vector<Mesh*>& order : { std::vector<Mesh*> { &low, &high }, std::vector<Mesh*> { &high, &low } })
	{
		ThumbnailImage image;
		ASSERT_TRUE (RenderThumbnail (order, 64, image));
		EXPECT_EQ (Pixel (image, 32, 32)[0], 0);
		EXPECT_GT (Pixel (image, 32, 32)[2], 60);
	}
}

TEST (ThumbnailRaster, FramingIgnoresScaleAndPosition)
{
	Mesh a, b;
	MakeSquare (a, 0.f, 200, 200, 200);
	MakeSquare (b, 0.f, 200, 200, 200);
	b.scale (1000.f);
	b.translate (5000.f, -3000.f, 200.f);
	ThumbnailImage ia, ib;
	ASSERT_TRUE (RenderThumbnail ({ &a }, 64, ia));
	ASSERT_TRUE (RenderThumbnail ({ &b }, 64, ib));
	int coveredA = 0, coveredB = 0;
	for (std::size_t i = 3; i < ia.rgba.size (); i += 4)
	{
		coveredA += ia.rgba[i] > 0;
		coveredB += ib.rgba[i] > 0;
	}
	EXPECT_NEAR (coveredA, coveredB, 40);
}

TEST (ThumbnailRaster, PointCloudIsDrawn)
{
	Mesh cloud;
	std::vector<float> v;
	for (int i = 0; i < 1000; ++i)
		for (const int k : { i % 10, (i / 10) % 10, i / 100 })
			v.push_back (static_cast<float> (k));
	cloud.SetVertices (1000, v.data ());
	ThumbnailImage image;
	ASSERT_TRUE (RenderThumbnail ({ &cloud }, 64, image));
	int covered = 0;
	for (std::size_t i = 3; i < image.rgba.size (); i += 4)
		covered += image.rgba[i] > 0;
	EXPECT_GT (covered, 400);
}

TEST (ThumbnailRaster, RejectsWhatCannotBeDrawn)
{
	ThumbnailImage image;
	Mesh empty;
	EXPECT_FALSE (RenderThumbnail ({}, 64, image));
	EXPECT_FALSE (RenderThumbnail ({ &empty, nullptr }, 64, image));

	Mesh nan;
	const float q = std::numeric_limits<float>::quiet_NaN ();
	const float v[] = { q, q, q, q, q, q, q, q, q };
	nan.SetVertices (3, v);
	nan.SetTriangleFaces ({ 0, 1, 2 });
	EXPECT_FALSE (RenderThumbnail ({ &nan }, 64, image));

	Mesh square;
	MakeSquare (square, 0.f, 1, 1, 1);
	EXPECT_FALSE (RenderThumbnail ({ &square }, 0, image));
	EXPECT_EQ (image.size, 0);
}
