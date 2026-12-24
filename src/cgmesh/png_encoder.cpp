#include "png_encoder.h"

#ifdef CG_HAS_ZLIB

#include <zlib.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <vector>

namespace {

void put32 (std::string& out, uint32_t v)
{
	for (int shift = 24; shift >= 0; shift -= 8)
		out += (char)(unsigned char)(v >> shift);
}

// Bloc PNG : longueur, type, donnees, CRC32 du type et des donnees.
void putChunk (std::string& out, const char type[5], const unsigned char* data, size_t size)
{
	put32 (out, (uint32_t)size);
	const size_t begin = out.size ();
	out.append (type, 4);
	if (size > 0)
		out.append (reinterpret_cast<const char*> (data), size);
	put32 (out, (uint32_t)crc32 (0L, reinterpret_cast<const Bytef*> (out.data () + begin), (uInt)(size + 4)));
}

int paeth (int a, int b, int c)
{
	const int pa = std::abs (b - c), pb = std::abs (a - c), pc = std::abs (a + b - 2 * c);
	return (pa <= pb && pa <= pc) ? a : (pb <= pc ? b : c);
}

constexpr int kFilters = 5;   // None, Sub, Up, Average, Paeth : numeros du format

unsigned char filtered (int filter, int x, int a, int b, int c)
{
	switch (filter)
	{
	case 1:  return (unsigned char)(x - a);
	case 2:  return (unsigned char)(x - b);
	case 3:  return (unsigned char)(x - (a + b) / 2);
	case 4:  return (unsigned char)(x - paeth (a, b, c));
	default: return (unsigned char)x;
	}
}

} // namespace

std::string cgpng::encode (const unsigned char* rgba, unsigned int width, unsigned int height, bool keepAlpha)
{
	const size_t bpp = keepAlpha ? 4 : 3;
	constexpr uint64_t kMaxRaw = (uint64_t)1 << 30;
	if (rgba == nullptr || width == 0 || height == 0
	    || (uint64_t)width * bpp + 1 > kMaxRaw / height)
		return std::string ();

	// Filtre par ligne : le plus petit total des ecarts pris en valeur signee,
	// heuristique recommandee par la specification PNG pour les images RVB.
	const size_t stride = (size_t)width * bpp;
	std::vector<unsigned char> raw;
	raw.reserve ((stride + 1) * height);
	std::vector<unsigned char> previous (stride, 0), current (stride);
	std::array<std::vector<unsigned char>, kFilters> candidates;
	for (auto& c : candidates)
		c.resize (stride);
	for (unsigned int y = 0; y < height; ++y)
	{
		const unsigned char* src = rgba + (size_t)y * width * 4;
		for (size_t x = 0; x < width; ++x)
			for (size_t k = 0; k < bpp; ++k)
				current[x * bpp + k] = src[4 * x + k];

		int best = 0;
		uint64_t bestCost = UINT64_MAX;
		for (int f = 0; f < kFilters; ++f)
		{
			uint64_t cost = 0;
			for (size_t i = 0; i < stride; ++i)
			{
				const int a = i >= bpp ? current[i - bpp] : 0;
				const int c = i >= bpp ? previous[i - bpp] : 0;
				const unsigned char v = filtered (f, current[i], a, previous[i], c);
				candidates[(size_t)f][i] = v;
				cost += v < 128 ? v : 256u - v;
			}
			if (cost < bestCost)
			{
				bestCost = cost;
				best = f;
			}
		}
		raw.push_back ((unsigned char)best);
		raw.insert (raw.end (), candidates[(size_t)best].begin (), candidates[(size_t)best].end ());
		previous.swap (current);
	}

	uLongf packedSize = compressBound ((uLong)raw.size ());
	std::vector<unsigned char> packed (packedSize);
	if (compress2 (packed.data (), &packedSize, raw.data (), (uLong)raw.size (), Z_DEFAULT_COMPRESSION) != Z_OK)
		return std::string ();

	std::string header;
	put32 (header, width);
	put32 (header, height);
	header += (char)8;                      // bits par canal
	header += (char)(keepAlpha ? 6 : 2);    // RGBA ou RGB
	header.append (3, '\0');                // deflate, filtres adaptatifs, non entrelace

	std::string out ("\x89PNG\r\n\x1a\n", 8);
	out.reserve (packedSize + 64);
	putChunk (out, "IHDR", reinterpret_cast<const unsigned char*> (header.data ()), header.size ());
	putChunk (out, "IDAT", packed.data (), packedSize);
	putChunk (out, "IEND", nullptr, 0);
	return out;
}

#else

std::string cgpng::encode (const unsigned char*, unsigned int, unsigned int, bool)
{
	return std::string ();
}

#endif // CG_HAS_ZLIB
