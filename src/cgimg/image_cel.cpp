#include "image_cel.h"

#include <algorithm>
#include <cstdint>
#include <new>

namespace cgcel {

namespace {

constexpr size_t kPalette = 32, kPixels = kPalette + 3 * 256;

uint32_t u16 (const unsigned char* p) { return p[0] | ((uint32_t)p[1] << 8); }

} // namespace

bool probe (const unsigned char* data, size_t size, unsigned int& width, unsigned int& height)
{
	if (data == nullptr || size < kPixels || u16 (data) != 0x9119 || data[10] != 8 || data[11] != 0)
		return false;
	const uint32_t w = u16 (data + 2), h = u16 (data + 4);
	const uint64_t pixels = (uint64_t)w * h, stored = u16 (data + 12) | ((uint64_t)u16 (data + 14) << 16);
	if (pixels == 0 || stored != pixels || pixels > size - kPixels)
		return false;
	width = w;
	height = h;
	return true;
}

bool decode (const unsigned char* data, size_t size, unsigned int& width, unsigned int& height,
             std::vector<unsigned char>& rgba)
{
	if (!probe (data, size, width, height))
		return false;
	const size_t pixels = (size_t)width * height;
	try
	{
		rgba.resize (4 * pixels);
	}
	catch (const std::bad_alloc&)
	{
		return false;
	}
	for (size_t i = 0; i < pixels; ++i)
	{
		const unsigned char* colour = data + kPalette + 3 * data[kPixels + i];
		for (int c = 0; c < 3; ++c)
			rgba[4 * i + c] = (unsigned char)((std::min<unsigned int> (colour[c], 63) * 255 + 31) / 63);
		rgba[4 * i + 3] = 255;
	}
	return true;
}

} // namespace cgcel
