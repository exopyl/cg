#include "image_tiff.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <new>

namespace cgtiff {

namespace {

constexpr uint64_t kMaxPixels = 64ull << 20;

enum Tag : uint32_t
{
	kWidth = 256, kHeight = 257, kBits = 258, kCompression = 259, kPhotometric = 262, kFillOrder = 266,
	kStripOffsets = 273, kOrientation = 274, kSamples = 277, kRowsPerStrip = 278, kStripBytes = 279,
	kPlanar = 284, kPredictor = 317, kColorMap = 320, kTileWidth = 322, kExtraSamples = 338, kSampleFormat = 339
};
constexpr uint32_t kUncompressed = 1, kLzw = 5, kPackBits = 32773;
constexpr uint32_t kWhiteIsZero = 0, kRgb = 2, kPalette = 3;

// Lectures bornees dans l'ordre des octets du fichier.
struct Bytes
{
	const unsigned char* data;
	size_t size;
	bool big = false;

	bool holds (uint64_t offset, uint64_t count) const { return offset <= size && count <= size - offset; }
	uint32_t u16 (uint64_t o) const
	{
		const uint32_t a = data[o], b = data[o + 1];
		return big ? (a << 8) | b : (b << 8) | a;
	}
	uint32_t u32 (uint64_t o) const
	{
		const uint32_t a = u16 (o), b = u16 (o + 2);
		return big ? (a << 16) | b : (b << 16) | a;
	}
};

// Valeurs entieres d'une entree du repertoire ; `count` nul si elle est absente.
struct Field
{
	uint32_t count = 0;
	uint32_t unit = 0;       // octets par valeur : 1, 2 ou 4
	uint64_t offset = 0;

	uint32_t at (const Bytes& in, uint32_t i) const
	{
		const uint64_t o = offset + (uint64_t)i * unit;
		return unit == 1 ? in.data[o] : unit == 2 ? in.u16 (o) : in.u32 (o);
	}
};

struct Layout
{
	uint32_t width = 0, height = 0, samples = 1, compression = kUncompressed, photometric = 0;
	uint32_t rowsPerStrip = 0, strips = 0;
	bool predictor = false;
	enum class Extra { none, ignored, alpha, premultiplied } extra = Extra::none;
	Field offsets, lengths, colorMap;

	size_t rowBytes () const { return (size_t)width * samples; }
	uint32_t rows (uint32_t strip) const { return std::min (rowsPerStrip, height - strip * rowsPerStrip); }
};

struct Directory
{
	const Bytes& in;
	uint64_t entries;
	uint32_t count;

	// Faux si l'entree existe mais sort du fichier ou n'est pas entiere.
	bool find (uint32_t tag, Field& field) const
	{
		field = Field ();
		for (uint32_t i = 0; i < count; ++i)
		{
			const uint64_t o = entries + 12 * (uint64_t)i;
			if (in.u16 (o) != tag)
				continue;
			const uint32_t type = in.u16 (o + 2);
			field.count = in.u32 (o + 4);
			field.unit = type == 1 ? 1 : type == 3 ? 2 : type == 4 ? 4 : 0;
			const uint64_t bytes = (uint64_t)field.count * field.unit;
			field.offset = bytes <= 4 ? o + 8 : in.u32 (o + 8);
			return field.unit != 0 && field.count != 0 && in.holds (field.offset, bytes);
		}
		return true;
	}
};

std::string unsupported (const char* what, uint32_t value)
{
	return std::string ("TIFF ") + what + " " + std::to_string (value) + " not supported";
}

std::string readLayout (Bytes& in, Layout& out)
{
	if (!matches (in.data, in.size))
		return "not a TIFF file";
	in.big = in.data[0] == 'M';
	const uint64_t start = in.u32 (4);
	if (!in.holds (start, 2) || !in.holds (start + 2, 12 * (uint64_t)in.u16 (start)))
		return "TIFF directory outside the file";
	const Directory dir { in, start + 2, in.u16 (start) };

	std::string err;
	const auto number = [&] (uint32_t tag, uint32_t fallback) {
		Field f;
		if (!dir.find (tag, f))
			err = "TIFF tag " + std::to_string (tag) + " unreadable";
		return f.count != 0 && err.empty () ? f.at (in, 0) : fallback;
	};
	out.width = number (kWidth, 0);
	out.height = number (kHeight, 0);
	out.samples = number (kSamples, 1);
	out.compression = number (kCompression, kUncompressed);
	out.photometric = number (kPhotometric, 0xFFFFFFFFu);
	out.rowsPerStrip = number (kRowsPerStrip, 0xFFFFFFFFu);
	const uint32_t predictor = number (kPredictor, 1);
	const uint32_t planar = number (kPlanar, 1);
	const uint32_t orientation = number (kOrientation, 1);
	const uint32_t fillOrder = number (kFillOrder, 1);
	const uint32_t format = number (kSampleFormat, 1);
	const uint32_t extra = number (kExtraSamples, 0);
	const bool tiled = number (kTileWidth, 0) != 0;
	Field bits;
	if (!dir.find (kBits, bits) || !dir.find (kStripOffsets, out.offsets) || !dir.find (kStripBytes, out.lengths)
	    || !dir.find (kColorMap, out.colorMap))
		return "TIFF tag unreadable";
	if (!err.empty ())
		return err;

	if (out.width == 0 || out.height == 0)
		return "TIFF without dimensions";
	if (tiled)
		return "tiled TIFF not supported";
	if (out.compression != kUncompressed && out.compression != kLzw && out.compression != kPackBits)
		return unsupported ("compression", out.compression);
	if (out.photometric > kPalette)
		return unsupported ("colour model", out.photometric);
	const uint32_t colours = out.photometric == kRgb ? 3 : 1;
	if (out.samples < colours || out.samples > colours + (out.photometric == kPalette ? 0 : 1))
		return unsupported ("number of components", out.samples);
	if (bits.count != 0 && bits.count < out.samples)
		return "TIFF tag unreadable";
	for (uint32_t i = 0; i < out.samples; ++i)
	{
		const uint32_t depth = bits.count != 0 ? bits.at (in, i) : 1;
		if (depth != 8)
			return unsupported ("bits per component", depth);
	}
	if (format != 1)
		return unsupported ("sample format", format);
	if (planar != 1 && out.samples > 1)
		return unsupported ("planar configuration", planar);
	if (predictor != 1 && predictor != 2)
		return unsupported ("predictor", predictor);
	if (orientation != 1)
		return unsupported ("orientation", orientation);
	if (fillOrder != 1)
		return unsupported ("bit order", fillOrder);
	if (out.photometric == kPalette && out.colorMap.count != 3 * 256)
		return "TIFF palette missing or incomplete";
	out.predictor = predictor == 2 && out.compression != kUncompressed && out.compression != kPackBits;
	if (out.samples > colours)
		out.extra = extra == 1 ? Layout::Extra::premultiplied : extra == 2 ? Layout::Extra::alpha : Layout::Extra::ignored;

	if ((uint64_t)out.width * out.height > kMaxPixels)
		return "TIFF dimensions too large";
	if (out.rowsPerStrip == 0)
		return "TIFF strips without rows";
	out.rowsPerStrip = std::min (out.rowsPerStrip, out.height);
	out.strips = (out.height - 1) / out.rowsPerStrip + 1;
	if (out.offsets.count < out.strips || out.lengths.count < out.strips)
		return "TIFF strips missing";

	// Les bandes se partagent au plus les octets du fichier, et chacune doit pouvoir
	// rendre ses lignes : la taille decodee, puis le travail, restent proportionnels au
	// fichier. Rapports maximaux : 3 octets LZW pour deux chaines de moins de 4096, 2
	// octets PackBits pour 128.
	const uint64_t ratio = out.compression == kLzw ? 2731 : out.compression == kPackBits ? 64 : 1;
	uint64_t total = 0;
	for (uint32_t s = 0; s < out.strips; ++s)
	{
		const uint64_t length = out.lengths.at (in, s);
		if (!in.holds (out.offsets.at (in, s), length))
			return "TIFF strip outside the file";
		total += length;
		if (length * ratio < (uint64_t)out.rows (s) * out.rowBytes ())
			return "TIFF strip too short for its rows";
	}
	if (total > in.size)
		return "TIFF strips overlap";
	return std::string ();
}

// Codes de 9 a 12 bits, bits de poids fort d'abord, elargis un code en avance.
bool unpackLzw (const unsigned char* in, size_t size, unsigned char* out, size_t need)
{
	constexpr unsigned int kClear = 256, kEnd = 257, kFirst = 258, kCodes = 4096;
	uint16_t prefix[kCodes], length[kCodes];
	unsigned char last[kCodes], first[kCodes];
	for (unsigned int i = 0; i < 256; ++i)
	{
		length[i] = 1;
		last[i] = first[i] = (unsigned char)i;
	}
	unsigned int next = kFirst, width = 9, previous = kClear, held = 0;
	uint32_t bits = 0;
	size_t filled = 0, at = 0;
	while (filled < need)
	{
		while (held < width)
		{
			if (at >= size)
				return false;
			bits = (bits << 8) | in[at++];
			held += 8;
		}
		held -= width;
		const unsigned int code = (bits >> held) & ((1u << width) - 1);
		if (code == kEnd)
			return false;
		if (code == kClear)
		{
			next = kFirst;
			width = 9;
			previous = kClear;
			continue;
		}
		if (previous == kClear ? code > 255 : code > next || (code == next && next >= kCodes))
			return false;
		if (previous != kClear && next < kCodes)
		{
			prefix[next] = (uint16_t)previous;
			length[next] = (uint16_t)(length[previous] + 1);
			first[next] = first[previous];
			last[next] = first[code];             // code peut etre `next`
			++next;
			if (next == (1u << width) - 1 && width < 12)
				++width;
		}
		const size_t end = filled + length[code];
		unsigned int c = code;
		for (size_t p = end; p-- > filled; c = prefix[c])
		{
			if (p < need)
				out[p] = last[c];
			if (p == filled)
				break;
		}
		filled = end;
		previous = code;
	}
	return true;
}

bool unpackBits (const unsigned char* in, size_t size, unsigned char* out, size_t need)
{
	size_t at = 0, filled = 0;
	while (filled < need)
	{
		if (at >= size)
			return false;
		const unsigned int n = in[at++];
		if (n == 128)
			continue;
		const size_t count = n < 128 ? n + 1 : 257 - n;
		const size_t written = std::min (count, need - filled);
		if (size - at < (n < 128 ? count : 1))
			return false;
		if (n < 128)
			std::memcpy (out + filled, in + at, written);
		else
			std::memset (out + filled, in[at], written);
		at += n < 128 ? count : 1;
		filled += written;
	}
	return true;
}

void toRgba (const Layout& image, const unsigned char palette[256][3], const unsigned char* in, size_t pixels, unsigned char* out)
{
	for (size_t i = 0; i < pixels; ++i, in += image.samples, out += 4)
	{
		if (image.photometric == kRgb)
			std::memcpy (out, in, 3);
		else if (image.photometric == kPalette)
			std::memcpy (out, palette[in[0]], 3);
		else
			std::memset (out, image.photometric == kWhiteIsZero ? 255 - in[0] : in[0], 3);
		const unsigned int extra = in[image.samples - 1];
		out[3] = image.extra == Layout::Extra::none || image.extra == Layout::Extra::ignored ? 255 : (unsigned char)extra;
		if (image.extra == Layout::Extra::premultiplied)
			for (int c = 0; c < 3; ++c)
				out[c] = extra == 0 ? 0 : (unsigned char)std::min (255u, (out[c] * 255u + extra / 2) / extra);
	}
}

} // namespace

bool matches (const unsigned char* data, size_t size)
{
	return data != nullptr && size >= 8 && (std::memcmp (data, "II*\0", 4) == 0 || std::memcmp (data, "MM\0*", 4) == 0);
}

std::string probe (const unsigned char* data, size_t size, unsigned int& width, unsigned int& height)
{
	Bytes in { data, size };
	Layout image;
	const std::string err = readLayout (in, image);
	width = image.width;
	height = image.height;
	return err;
}

std::string decode (const unsigned char* data, size_t size, unsigned int& width, unsigned int& height,
                    std::vector<unsigned char>& rgba)
{
	Bytes in { data, size };
	Layout image;
	const std::string err = readLayout (in, image);
	if (!err.empty ())
		return err;

	unsigned char palette[256][3] = {};
	if (image.photometric == kPalette)
		for (uint32_t i = 0; i < 256; ++i)
			for (uint32_t c = 0; c < 3; ++c)
			{
				const uint32_t v = image.colorMap.at (in, 256 * c + i);
				palette[i][c] = (unsigned char)(image.colorMap.unit == 2 ? v >> 8 : v);
			}

	std::vector<unsigned char> strip;
	try
	{
		rgba.resize (4 * (size_t)image.width * image.height);
		strip.resize (image.rowBytes () * image.rowsPerStrip);
	}
	catch (const std::bad_alloc&)
	{
		return "not enough memory for the TIFF image";
	}
	for (uint32_t s = 0; s < image.strips; ++s)
	{
		const unsigned char* from = data + image.offsets.at (in, s);
		const size_t length = image.lengths.at (in, s), need = image.rowBytes () * image.rows (s);
		if (image.compression == kUncompressed)
			std::memcpy (strip.data (), from, need);
		else if (!(image.compression == kLzw ? unpackLzw (from, length, strip.data (), need)
		                                     : unpackBits (from, length, strip.data (), need)))
			return "damaged TIFF strip";
		if (image.predictor)
			for (uint32_t y = 0; y < image.rows (s); ++y)
			{
				unsigned char* row = strip.data () + y * image.rowBytes ();
				for (size_t x = image.samples; x < image.rowBytes (); ++x)
					row[x] = (unsigned char)(row[x] + row[x - image.samples]);
			}
		toRgba (image, palette, strip.data (), (size_t)image.width * image.rows (s),
		        rgba.data () + 4 * (size_t)image.width * image.rowsPerStrip * s);
	}
	width = image.width;
	height = image.height;
	return std::string ();
}

} // namespace cgtiff
