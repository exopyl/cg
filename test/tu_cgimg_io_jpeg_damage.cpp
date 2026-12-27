#include <gtest/gtest.h>

#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "../src/cgimg/image.h"
#include "../src/cgimg/image_jpeg_check.h"

// restart.jpg : gris 200 uni, 8 x 8 blocs, un marqueur de reprise apres chaque bloc.
// lost.jpg : le meme, sans les marqueurs qui suivent les blocs 20 a 22. Le decodeur, qui
// lit deux blocs d'avance, s'arrete apres le bloc 20.

namespace {

using Bytes = std::vector<unsigned char>;

const char* const kWhole = "./test/data/max/maps/restart.jpg";
const char* const kLost = "./test/data/max/maps/lost.jpg";

Bytes read (const char* path)
{
	std::ifstream in (path, std::ios::binary);
	return Bytes ((std::istreambuf_iterator<char> (in)), std::istreambuf_iterator<char> ());
}

std::string defect (const Bytes& b)
{
	const char* why = cgjpeg::incomplete (b.data (), b.size ());
	return why ? why : "";
}

// Laisse au tas des blocs de la taille du plan de l'image, pleins d'autre chose que zero.
void soilHeap ()
{
	std::vector<void*> blocks;
	for (int i = 0; i < 64; ++i)
		for (const size_t size : { (size_t)64 * 64 + 15, (size_t)4 * 64 * 64 })
		{
			blocks.push_back (std::malloc (size));
			ASSERT_NE (blocks.back (), nullptr);
			std::memset (blocks.back (), 0xAA, size);
		}
	for (void* p : blocks)
		std::free (p);
}

void expectBlackAfterBlock20 (const Img& img)
{
	ASSERT_EQ (img.width (), 64u);
	ASSERT_EQ (img.height (), 64u);
	for (size_t y = 0; y < 64; ++y)
		for (size_t x = 0; x < 64; ++x)
			for (size_t c = 0; c < 4; ++c)
				ASSERT_EQ (img.data ()[4 * (64 * y + x) + c], c == 3 ? 255 : y / 8 * 8 + x / 8 <= 20 ? 200 : 0) << x << ", " << y;
}

const std::string kNoEnd = "JPEG without its end marker, part of the image may be missing";
const std::string kLostRestart = "damaged JPEG, restart marker lost, part of the image is missing";

}  // namespace

TEST (TEST_cgimg_io_jpeg_damage, a_lost_restart_marker_leaves_black_and_not_the_heap)
{
	const Bytes lost = read (kLost);
	ASSERT_FALSE (lost.empty ());
	for (int run = 0; run < 8; ++run)
	{
		Img memory, file;
		soilHeap ();
		ASSERT_EQ (memory.load_from_memory (lost.data (), lost.size ()), 0);
		expectBlackAfterBlock20 (memory);
		soilHeap ();
		ASSERT_EQ (file.load (kLost), 0);
		expectBlackAfterBlock20 (file);
	}
}

TEST (TEST_cgimg_io_jpeg_damage, missing_parts_are_seen_from_the_markers)
{
	const Bytes whole = read (kWhole);
	ASSERT_FALSE (whole.empty ());
	EXPECT_EQ (defect (whole), "");
	EXPECT_EQ (defect (read (kLost)), kLostRestart);

	const size_t scan = whole.size () - 2 - (64 * 2 + 63 * 2);
	ASSERT_EQ (whole[scan + 2], 0xFF);
	ASSERT_EQ (whole[scan + 3], 0xD0);
	const auto with = [&] (size_t at, size_t removed, const Bytes& inserted) {
		Bytes b = whole;
		b.erase (b.begin () + (std::ptrdiff_t)at, b.begin () + (std::ptrdiff_t)(at + removed));
		b.insert (b.begin () + (std::ptrdiff_t)at, inserted.begin (), inserted.end ());
		return defect (b);
	};
	EXPECT_EQ (with (scan + 3, 1, { 0xD1 }), kLostRestart) << "desordre";
	EXPECT_EQ (with (whole.size () - 6, 2, {}), kLostRestart) << "le dernier manque";
	EXPECT_EQ (with (whole.size () - 2, 2, {}), kNoEnd);
	EXPECT_EQ (with (whole.size () - 1, 1, {}), kNoEnd);
	// Ce qui n'est pas un defaut.
	EXPECT_EQ (with (whole.size () - 2, 0, { 0xFF, 0xD7 }), "") << "un marqueur de reprise de trop, a la fin";
	EXPECT_EQ (with (scan, 0, { 0xFF, 0x00 }), "") << "octet FF code";
	EXPECT_EQ (with (scan + 2, 0, { 0xFF }), "") << "bourrage avant un marqueur";
	EXPECT_EQ (with (whole.size (), 0, { 1, 2, 3 }), "") << "octets apres la fin";
	EXPECT_EQ (with (2, 0, { 0xFF, 0xE1, 0, 6, 0xFF, 0xD9, 0xFF, 0xDA }), "") << "marqueurs dans un segment, une vignette";
	EXPECT_EQ (defect ({ 'B', 'M', 0, 0, 0 }), "");
	EXPECT_EQ (defect ({}), "");
}

// Deux composantes 2 x 1 : les unites d'un balayage entrelace, puis d'un balayage par composante.
TEST (TEST_cgimg_io_jpeg_damage, restart_markers_are_counted_per_scan)
{
	const auto file = [] (const std::vector<std::pair<Bytes, int>>& scans) {
		// 40 x 8 pixels, reprise toutes les 2 unites.
		Bytes b { 0xFF, 0xD8, 0xFF, 0xC2, 0, 14, 8, 0, 8, 0, 40, 2, 1, 0x21, 0, 2, 0x11, 0, 0xFF, 0xDD, 0, 4, 0, 2 };
		for (const auto& s : scans)
		{
			b.insert (b.end (), { 0xFF, 0xDA, 0, (unsigned char)(s.first.size () + 2) });
			b.insert (b.end (), s.first.begin (), s.first.end ());
			b.push_back (0x55);
			for (int i = 0; i < s.second; ++i)
				b.insert (b.end (), { 0xFF, (unsigned char)(0xD0 + i % 8), 0x55 });
		}
		b.insert (b.end (), { 0xFF, 0xD9 });
		return b;
	};
	const Bytes both { 2, 1, 0, 2, 0, 0, 0, 0 }, one { 1, 1, 0, 1, 63, 0 }, two { 1, 2, 0, 1, 63, 0 };
	EXPECT_EQ (defect (file ({ { both, 1 }, { one, 2 }, { two, 1 } })), "") << "3, 5 et 3 unites";
	EXPECT_EQ (defect (file ({ { both, 0 }, { one, 2 }, { two, 1 } })), kLostRestart);
	EXPECT_EQ (defect (file ({ { both, 1 }, { one, 1 }, { two, 1 } })), kLostRestart);
	EXPECT_EQ (defect (file ({ { both, 1 }, { one, 2 }, { two, 0 } })), kLostRestart);
}

TEST (TEST_cgimg_io_jpeg_damage, any_bytes_are_examined_safely)
{
	const Bytes whole = read (kWhole);
	for (size_t n = 0; n < whole.size (); ++n)
	{
		const std::vector<unsigned char> cut (whole.begin (), whole.begin () + (std::ptrdiff_t)n);
		EXPECT_EQ (defect (cut), n < 4 ? "" : kNoEnd) << n;
		Bytes bad = whole;
		for (const unsigned char v : { 0x00, 0xFF, 0xD9, 0xDA })
		{
			bad[n] = v;
			defect (bad);
		}
	}
}
