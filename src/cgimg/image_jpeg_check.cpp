#include "image_jpeg_check.h"

#include <algorithm>
#include <cstdint>

namespace cgjpeg {

namespace {

constexpr const char* kNoEnd = "JPEG without its end marker, part of the image may be missing";
constexpr const char* kLostRestart = "damaged JPEG, restart marker lost, part of the image is missing";

struct Frame
{
	uint32_t width = 0, height = 0;
	int components = 0;
	uint32_t id[4] = {}, h[4] = {}, v[4] = {};
};

uint32_t u16 (const unsigned char* p) { return ((uint32_t)p[0] << 8) | p[1]; }

uint64_t blocks (uint64_t length, uint64_t size) { return (length + size - 1) / size; }

// Unites (MCU) du balayage dont l'en-tete est `scan`, 0 si l'en-tete est incoherent.
uint64_t unitsOf (const Frame& f, const unsigned char* scan, size_t size)
{
	if (size < 2 || f.components == 0)
		return 0;
	const uint32_t hMax = *std::max_element (f.h, f.h + f.components), vMax = *std::max_element (f.v, f.v + f.components);
	if (scan[0] != 1)
		return blocks (f.width, 8ull * hMax) * blocks (f.height, 8ull * vMax);
	for (int c = 0; c < f.components; ++c)
		if (f.id[c] == scan[1])
			return blocks (blocks ((uint64_t)f.width * f.h[c], hMax), 8) * blocks (blocks ((uint64_t)f.height * f.v[c], vMax), 8);
	return 0;
}

} // namespace

const char* incomplete (const unsigned char* data, size_t size)
{
	if (data == nullptr || size < 4 || data[0] != 0xFF || data[1] != 0xD8)
		return nullptr;
	Frame frame;
	uint64_t interval = 0;
	size_t at = 2;
	for (;;)
	{
		while (at < size && data[at] != 0xFF)
			++at;
		while (at < size && data[at] == 0xFF)
			++at;
		if (at >= size)
			return kNoEnd;
		const unsigned int marker = data[at++];
		if (marker == 0xD9)
			return nullptr;
		if (marker <= 0x01 || (marker >= 0xD0 && marker <= 0xD8))
			continue;
		if (size - at < 2 || u16 (data + at) < 2 || size - at < u16 (data + at))
			return kNoEnd;
		const unsigned char* body = data + at + 2;
		const size_t length = u16 (data + at) - 2;
		at += length + 2;

		if (marker == 0xDD && length >= 2)
			interval = u16 (body);
		else if (marker >= 0xC0 && marker <= 0xCF && marker != 0xC4 && marker != 0xC8 && marker != 0xCC)
		{
			frame = Frame ();
			if (length < 6 || body[5] > 4 || length < 6 + 3 * (size_t)body[5])
				continue;
			frame.height = u16 (body + 1);
			frame.width = u16 (body + 3);
			frame.components = body[5];
			for (int c = 0; c < frame.components; ++c)
			{
				frame.id[c] = body[6 + 3 * c];
				frame.h[c] = std::max (1, body[7 + 3 * c] >> 4);
				frame.v[c] = std::max (1, body[7 + 3 * c] & 15);
			}
		}
		if (marker != 0xDA)
			continue;

		// Donnees codees : FF 00 est un octet FF, FF FF du bourrage.
		const uint64_t units = unitsOf (frame, body, length);
		const uint64_t expected = interval != 0 && units != 0 ? (units - 1) / interval : 0;
		uint64_t restarts = 0;
		for (;; ++at)
		{
			if (size - at < 2)
				return kNoEnd;
			if (data[at] != 0xFF || data[at + 1] == 0x00 || data[at + 1] == 0xFF)
				continue;
			if (data[at + 1] < 0xD0 || data[at + 1] > 0xD7)
				break;
			if (interval != 0 && data[at + 1] != 0xD0 + restarts % 8)
				return kLostRestart;
			++restarts;
			++at;
		}
		if (restarts < expected)
			return kLostRestart;
	}
}

} // namespace cgjpeg
