#include <gtest/gtest.h>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "../src/cgimg/cgimg.h"
#include "../src/cgimg/image_cel.h"
#include "../src/cgimg/image_tiff.h"

// ===========================================================================
//  Images TIFF (image_tiff.h) et CEL d'Autodesk Animator (image_cel.h)
// ===========================================================================
//
// Fichiers fabriques en memoire : chaque variante lue, chaque variante refusee avec
// son message, et des tailles hostiles, refusees avant toute allocation.

namespace {

using Bytes = std::vector<unsigned char>;

Bytes packLzw (const Bytes& in)
{
	Bytes out;
	uint32_t bits = 0;
	unsigned int held = 0, width = 9, next = 258;
	const auto put = [&] (unsigned int code) {
		bits = (bits << width) | code;
		for (held += width; held >= 8; held -= 8)
			out.push_back ((unsigned char)(bits >> (held - 8)));
	};
	std::map<std::pair<unsigned int, unsigned char>, unsigned int> table;
	put (256);
	unsigned int code = in[0];
	for (size_t i = 1; i < in.size (); ++i)
	{
		const auto known = table.find ({ code, in[i] });
		if (known != table.end ())
		{
			code = known->second;
			continue;
		}
		put (code);
		table[{ code, in[i] }] = next++;
		if (next == (1u << width) && width < 12)
			++width;
		if (next == 4095)
		{
			put (256);
			table.clear ();
			next = 258;
			width = 9;
		}
		code = in[i];
	}
	put (code);
	if (++next == (1u << width) && width < 12)
		++width;
	put (257);
	if (held > 0)
		out.push_back ((unsigned char)(bits << (8 - held)));
	return out;
}

Bytes packBits (const Bytes& in)
{
	Bytes out;
	for (size_t i = 0; i < in.size ();)
	{
		size_t run = 1;
		while (i + run < in.size () && run < 128 && in[i + run] == in[i])
			++run;
		if (run > 1)
			out.insert (out.end (), { (unsigned char)(257 - run), in[i] });
		else
			out.insert (out.end (), { 128, 0, in[i] });   // 128 : octet sans effet
		i += run;
	}
	return out;
}

struct Tiff
{
	uint32_t width = 5, height = 7, rowsPerStrip = 3, compression = 1;
	bool big = false, predictor = false;
	uint32_t samples = 3;
	std::map<uint32_t, std::vector<uint32_t>> tags { { 258, { 8, 8, 8 } }, { 262, { 2 } } };
	Bytes pixels;                                 // composantes entrelacees
	std::function<void (std::map<uint32_t, std::vector<uint32_t>>&)> last = [] (auto&) {};

	Tiff ()
	{
		for (uint32_t i = 0; i < width * height * samples; ++i)
			pixels.push_back ((unsigned char)(i * 37 + i / 11));
	}

	void put (Bytes& out, uint32_t v, int n) const
	{
		for (int i = 0; i < n; ++i)
			out.push_back ((unsigned char)(v >> 8 * (big ? n - 1 - i : i)));
	}

	Bytes file () const
	{
		Bytes out = big ? Bytes { 'M', 'M', 0, 42 } : Bytes { 'I', 'I', 42, 0 }, body;
		auto all = tags;
		all[256] = { width };
		all[257] = { height };
		all[259] = { compression };
		all[277] = { samples };
		all[278] = { rowsPerStrip };
		if (predictor)
			all[317] = { 2 };
		const size_t row = (size_t)width * samples;
		for (uint32_t y = 0; y < height; y += rowsPerStrip)
		{
			Bytes strip (pixels.begin () + (std::ptrdiff_t)(y * row),
			             pixels.begin () + (std::ptrdiff_t)(std::min (height, y + rowsPerStrip) * row));
			if (predictor)
				for (size_t x = strip.size (); x-- > 0;)
					if (x % row >= samples)
						strip[x] = (unsigned char)(strip[x] - strip[x - samples]);
			if (compression == 5)
				strip = packLzw (strip);
			else if (compression == 32773)
				strip = packBits (strip);
			all[273].push_back ((uint32_t)(8 + body.size ()));
			all[279].push_back ((uint32_t)strip.size ());
			body.insert (body.end (), strip.begin (), strip.end ());
		}
		last (all);
		put (out, (uint32_t)(8 + body.size ()), 4);
		out.insert (out.end (), body.begin (), body.end ());
		Bytes more;
		const size_t end = out.size () + 2 + 12 * all.size () + 4;
		put (out, (uint32_t)all.size (), 2);
		for (const auto& t : all)
		{
			const bool wide = t.first != 258 && t.first != 320 && t.first != 262;   // LONG, sinon SHORT
			const int unit = wide ? 4 : 2;
			put (out, t.first, 2);
			put (out, wide ? 4 : 3, 2);
			put (out, (uint32_t)t.second.size (), 4);
			Bytes values;
			for (uint32_t v : t.second)
				put (values, v, unit);
			if (values.size () > 4)
			{
				put (out, (uint32_t)(end + more.size ()), 4);
				more.insert (more.end (), values.begin (), values.end ());
			}
			else
			{
				values.resize (4);
				out.insert (out.end (), values.begin (), values.end ());
			}
		}
		put (out, 8, 4);                          // image suivante : jamais suivie
		out.insert (out.end (), more.begin (), more.end ());
		return out;
	}
};

std::string refusal (const Bytes& file)
{
	unsigned int w = 0, h = 0;
	Bytes rgba;
	const std::string err = cgtiff::decode (file.data (), file.size (), w, h, rgba);
	Img img;
	EXPECT_EQ (img.load_from_memory (file.data (), file.size ()) == 0, err.empty ());
	if (!err.empty ())
	{
		EXPECT_TRUE (rgba.empty () || err == "damaged TIFF strip") << err;
		EXPECT_EQ (img.width (), 0u);
	}
	return err;
}

std::string refusal (const std::function<void (Tiff&)>& change)
{
	Tiff t;
	change (t);
	return refusal (t.file ());
}

// Pixels lus par Img, ou vide.
Bytes read (const Bytes& file, unsigned int width, unsigned int height)
{
	Img img;
	if (img.load_from_memory (file.data (), file.size ()) != 0 || img.width () != width || img.height () != height)
		return Bytes ();
	return Bytes (img.data (), img.data () + 4 * (size_t)width * height);
}

void expectRgb (const Tiff& t)
{
	Bytes expected;
	for (size_t i = 0; i < t.pixels.size (); i += 3)
		expected.insert (expected.end (), { t.pixels[i], t.pixels[i + 1], t.pixels[i + 2], 255 });
	EXPECT_EQ (read (t.file (), t.width, t.height), expected);
}

Bytes cel (unsigned int w, unsigned int h)
{
	Bytes f (32 + 768 + (size_t)w * h);
	const unsigned int header[] = { 0x9119, w, h, 105, 48, 8, w * h };
	for (size_t i = 0; i < 7; ++i)
	{
		f[2 * i] = (unsigned char)header[i];
		f[2 * i + 1] = (unsigned char)(header[i] >> 8);
	}
	for (size_t i = 0; i < 256; ++i)
		f[32 + 3 * i] = (unsigned char)(i % 64), f[33 + 3 * i] = 63;
	for (size_t i = 0; i < (size_t)w * h; ++i)
		f[800 + i] = (unsigned char)i;
	return f;
}

}  // namespace

TEST (TEST_cgimg_io_tiff, every_compression_and_byte_order_gives_the_same_pixels)
{
	for (uint32_t compression : { 1u, 5u, 32773u })
		for (bool big : { false, true })
			for (uint32_t rows : { 1u, 3u, 7u, 0xFFFFFFFFu })
			{
				SCOPED_TRACE (std::to_string (compression) + (big ? " MM " : " II ") + std::to_string (rows));
				Tiff t;
				t.compression = compression;
				t.big = big;
				t.rowsPerStrip = rows == 0xFFFFFFFFu ? 7 : rows;
				if (rows == 0xFFFFFFFFu)
					t.last = [] (auto& tags) { tags.erase (278); };
				expectRgb (t);
			}
}

TEST (TEST_cgimg_io_tiff, the_horizontal_predictor_is_undone)
{
	Tiff t;
	t.compression = 5;
	t.predictor = true;
	expectRgb (t);
}

// Assez de chaines pour passer par toutes les largeurs de code et vider la table.
TEST (TEST_cgimg_io_tiff, lzw_codes_widen_and_restart)
{
	Tiff t;
	t.compression = 5;
	t.width = 211;
	t.height = t.rowsPerStrip = 97;
	t.pixels.clear ();
	uint32_t state = 1;
	for (uint32_t i = 0; i < t.width * t.height * 3; ++i)
	{
		state = state * 1103515245u + 12345u;
		t.pixels.push_back ((unsigned char)(state >> 16 & 15));
	}
	expectRgb (t);

	// Une seule valeur : chaque code est celui qui vient d'etre cree.
	std::fill (t.pixels.begin (), t.pixels.end (), (unsigned char)9);
	expectRgb (t);
}

TEST (TEST_cgimg_io_tiff, grey_and_palette)
{
	Tiff t;
	t.samples = 1;
	t.pixels.resize (35);
	t.tags[258] = { 8 };
	for (uint32_t model : { 0u, 1u, 3u })
	{
		t.tags[262] = { model };
		if (model == 3)
			for (uint32_t i = 0; i < 768; ++i)
				t.tags[320].push_back (((i * 7 + i / 256 * 50) % 256) << 8 | 0x55);
		Bytes expected;
		for (unsigned char v : t.pixels)
			for (uint32_t c = 0; c < 4; ++c)
				expected.push_back (c == 3 ? 255 : model == 0 ? (unsigned char)(255 - v) : model == 1 ? v
				                    : (unsigned char)(v * 7 + c * 50));
		EXPECT_EQ (read (t.file (), 5, 7), expected) << model;
	}
}

TEST (TEST_cgimg_io_tiff, a_fourth_component_is_alpha_only_when_it_says_so)
{
	Tiff t;
	t.width = 2;
	t.height = t.rowsPerStrip = 1;
	t.samples = 4;
	t.tags[258] = { 8, 8, 8, 8 };
	t.pixels = { 100, 50, 0, 100, 7, 8, 9, 0 };
	EXPECT_EQ (read (t.file (), 2, 1), (Bytes { 100, 50, 0, 255, 7, 8, 9, 255 })) << "sans declaration";
	t.tags[338] = { 0 };
	EXPECT_EQ (read (t.file (), 2, 1), (Bytes { 100, 50, 0, 255, 7, 8, 9, 255 }));
	t.tags[338] = { 2 };
	EXPECT_EQ (read (t.file (), 2, 1), (Bytes { 100, 50, 0, 100, 7, 8, 9, 0 }));
	t.tags[338] = { 1 };
	EXPECT_EQ (read (t.file (), 2, 1), (Bytes { 255, 128, 0, 100, 0, 0, 0, 0 })) << "premultiplie";
}

TEST (TEST_cgimg_io_tiff, other_variants_are_refused_with_their_reason)
{
	const auto tag = [] (uint32_t id, std::vector<uint32_t> v) {
		return refusal ([&] (Tiff& t) { t.last = [=] (auto& tags) { tags[id] = v; }; });
	};
	EXPECT_EQ (tag (259, { 8 }), "TIFF compression 8 not supported");
	EXPECT_EQ (tag (259, { 7 }), "TIFF compression 7 not supported");
	EXPECT_EQ (tag (262, { 6 }), "TIFF colour model 6 not supported");
	EXPECT_EQ (tag (258, { 16, 16, 16 }), "TIFF bits per component 16 not supported");
	EXPECT_EQ (tag (258, { 8, 8, 4 }), "TIFF bits per component 4 not supported");
	EXPECT_EQ (tag (258, { 8 }), "TIFF tag unreadable");
	EXPECT_EQ (tag (277, { 2 }), "TIFF number of components 2 not supported");
	EXPECT_EQ (tag (277, { 5 }), "TIFF number of components 5 not supported");
	EXPECT_EQ (tag (339, { 3 }), "TIFF sample format 3 not supported");
	EXPECT_EQ (tag (284, { 2 }), "TIFF planar configuration 2 not supported");
	EXPECT_EQ (tag (317, { 3 }), "TIFF predictor 3 not supported");
	EXPECT_EQ (tag (274, { 3 }), "TIFF orientation 3 not supported");
	EXPECT_EQ (tag (266, { 2 }), "TIFF bit order 2 not supported");
	EXPECT_EQ (tag (322, { 16 }), "tiled TIFF not supported");
	EXPECT_EQ (refusal ([] (Tiff& t) { t.last = [] (auto& tags) { tags.erase (258); }; }), "TIFF bits per component 1 not supported");
	EXPECT_EQ (refusal ([] (Tiff& t) { t.samples = 1; t.pixels.resize (35); t.tags[258] = { 8 }; t.tags[262] = { 3 }; }),
	           "TIFF palette missing or incomplete");
}

TEST (TEST_cgimg_io_tiff, hostile_sizes_are_refused_before_allocating)
{
	const auto tag = [] (uint32_t id, std::vector<uint32_t> v) {
		return refusal ([&] (Tiff& t) { t.last = [=] (auto& tags) { tags[id] = v; }; });
	};
	EXPECT_EQ (tag (256, { 0 }), "TIFF without dimensions");
	EXPECT_EQ (tag (256, { 0xFFFFFFFF }), "TIFF dimensions too large");
	EXPECT_EQ (refusal ([] (Tiff& t) { t.last = [] (auto& tags) { tags[256] = tags[257] = { 0x80000000u }; }; }),
	           "TIFF dimensions too large");
	EXPECT_EQ (tag (257, { 8000000 }), "TIFF strips missing");
	EXPECT_EQ (tag (256, { 6 }), "TIFF strip too short for its rows");
	EXPECT_EQ (tag (278, { 0 }), "TIFF strips without rows");
	EXPECT_EQ (tag (273, { 8, 8 }), "TIFF strips missing");
	EXPECT_EQ (tag (273, { 8, 8, 0xFFFFFFF0 }), "TIFF strip outside the file");
	EXPECT_EQ (tag (279, { 45, 45, 0xFFFFFFFF }), "TIFF strip outside the file");
	EXPECT_EQ (tag (273, {}), "TIFF tag unreadable");
	// Trois bandes sur les memes octets, sans depasser le fichier, puis au-dela.
	EXPECT_EQ (refusal ([] (Tiff& t) { t.last = [] (auto& tags) { tags[273] = { 8, 8, 8 }; tags[279] = { 45, 45, 45 }; }; }), "");
	EXPECT_EQ (refusal ([] (Tiff& t) { t.last = [] (auto& tags) { tags[273] = { 0, 0, 0 }; tags[279] = { 200, 200, 200 }; }; }),
	           "TIFF strips overlap");

	// Rapport de compression impossible : 1 Mpx annonces pour quelques octets.
	for (uint32_t compression : { 5u, 32773u })
		EXPECT_EQ (refusal ([=] (Tiff& t) {
			t.compression = compression;
			t.rowsPerStrip = 7;
			t.last = [] (auto& tags) { tags[256] = tags[257] = tags[278] = { 1024 }; };
		}), "TIFF strip too short for its rows");
}

TEST (TEST_cgimg_io_tiff, damaged_strips_and_directories_are_refused)
{
	for (uint32_t compression : { 1u, 5u, 32773u })
	{
		Tiff t;
		t.compression = compression;
		const Bytes whole = t.file ();
		EXPECT_EQ (refusal (whole), "");
		for (size_t n = 0; n < whole.size () - 40; ++n)
			ASSERT_NE (refusal (Bytes (whole.begin (), whole.begin () + (std::ptrdiff_t)n)), "") << n;
		for (size_t n = 0; n < whole.size (); ++n)
			for (int v : { 0, 1, 127, 128, 255 })
			{
				Bytes bad = whole;
				bad[n] = (unsigned char)v;
				refusal (bad);
			}
	}
	Tiff t;
	t.compression = 5;
	t.rowsPerStrip = 7;
	const auto lzw = [&] (std::vector<unsigned int> codes) {
		Bytes strip;
		uint32_t bits = 0, held = 0;
		codes.resize (64, codes.back ());
		for (unsigned int c : codes)
			for (bits = bits << 9 | c, held += 9; held >= 8; held -= 8)
				strip.push_back ((unsigned char)(bits >> (held - 8)));
		Bytes file = t.file ();
		std::copy (strip.begin (), strip.end (), file.begin () + 8);
		return refusal (file);
	};
	EXPECT_EQ (lzw ({ 256, 300 }), "damaged TIFF strip") << "chaine inconnue";
	EXPECT_EQ (lzw ({ 256, 65, 259 }), "damaged TIFF strip") << "deux codes d'avance";
	EXPECT_EQ (lzw ({ 256, 65, 257 }), "damaged TIFF strip") << "fin prematuree";
	EXPECT_EQ (lzw ({ 256 }), "damaged TIFF strip") << "que des remises a zero";

	// Bande PackBits qui annonce plus d'octets qu'il ne lui en reste.
	for (const Bytes& strip : { Bytes { 14, 1, 2, 3 }, Bytes { 257 - 15 }, Bytes { 128, 128 } })
	{
		Tiff p;
		p.compression = 32773;
		p.height = p.rowsPerStrip = 1;
		p.last = [&] (auto& tags) { tags[279] = { (uint32_t)strip.size () }; };
		Bytes file = p.file ();
		std::copy (strip.begin (), strip.end (), file.begin () + 8);
		EXPECT_EQ (refusal (file), "damaged TIFF strip") << strip.size ();
	}
}

TEST (TEST_cgimg_io_tiff, files_are_loaded_by_extension_and_read_by_content)
{
	const auto write = [] (const char* path, const Bytes& b) {
		std::ofstream (path, std::ios::binary).write ((const char*)b.data (), (std::streamsize)b.size ());
	};
	for (const char* path : { "tu_tiff_a.tif", "tu_tiff_b.TIFF", "tu_tiff_c.cel" })
	{
		Img img;
		write (path, Tiff ().file ());
		EXPECT_EQ (img.load (path), 0) << path;
		EXPECT_EQ (img.width (), 5u);
		write (path, cel (6, 4));
		EXPECT_EQ (img.load (path), 0) << path;
		EXPECT_EQ (img.width (), 6u);
		write (path, Bytes ());
		EXPECT_NE (img.load (path), 0) << path;
		std::remove (path);
		EXPECT_NE (img.load (path), 0) << path;
	}
}

TEST (TEST_cgimg_io_cel, palette_and_rows)
{
	const Bytes pixels = read (cel (6, 4), 6, 4);
	ASSERT_EQ (pixels.size (), 96u);
	for (size_t i = 0; i < 24; ++i)
	{
		EXPECT_EQ (pixels[4 * i], (i * 255 + 31) / 63);
		EXPECT_EQ (pixels[4 * i + 1], 255);
		EXPECT_EQ (pixels[4 * i + 2], 0);
		EXPECT_EQ (pixels[4 * i + 3], 255);
	}
}

TEST (TEST_cgimg_io_cel, an_inconsistent_header_is_not_a_cel)
{
	unsigned int w = 0, h = 0;
	const Bytes good = cel (6, 4);
	EXPECT_TRUE (cgcel::probe (good.data (), good.size (), w, h));
	EXPECT_FALSE (cgcel::probe (good.data (), good.size () - 1, w, h));
	EXPECT_FALSE (cgcel::probe (good.data (), 40, w, h));
	EXPECT_FALSE (cgcel::probe (nullptr, 0, w, h));
	for (size_t at : { 0, 1, 2, 4, 10, 11, 12, 15 })
	{
		Bytes bad = good;
		bad[at] ^= 1;
		EXPECT_FALSE (cgcel::probe (bad.data (), bad.size (), w, h)) << at;
	}
	Bytes empty = good;
	empty[2] = empty[12] = 0;
	EXPECT_FALSE (cgcel::probe (empty.data (), empty.size (), w, h));
}
