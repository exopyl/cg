// Compression deflate (src/cgmesh/deflate.h) et entrees compressees d'une archive (zip_manager.h).
//
//   zlib relit ce que Deflate ecrit ;
//   la sortie ne depend ni du decoupage en morceaux, ni de la plateforme (empreintes figees) ;
//   une archive sans entree compressee garde ses octets.

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef CG_HAS_ZLIB
#include <zlib.h>
#endif

#include "../src/cgmesh/deflate.h"
#include "../src/cgmesh/zip_manager.h"

namespace
{

std::string Compressed (const std::string &data, std::size_t chunk = std::string::npos)
{
	std::string out;
	Deflate deflate (out);
	for (std::size_t i = 0; i < data.size (); i += std::min (chunk, data.size () - i))
		deflate.Write (data.data () + i, std::min (chunk, data.size () - i));
	deflate.Finish ();
	return out;
}

#ifdef CG_HAS_ZLIB
// Octets relus ; "refuse" si zlib n'atteint pas la fin exacte du flux.
std::string Inflated (const std::string &data)
{
	z_stream z {};
	if (inflateInit2 (&z, -15) != Z_OK)
		return "refuse";
	z.next_in = reinterpret_cast<Bytef *> (const_cast<char *> (data.data ()));
	z.avail_in = static_cast<uInt> (data.size ());
	std::string out;
	std::vector<char> buffer (1 << 16);
	int status = Z_OK;
	while (status == Z_OK)
	{
		z.next_out = reinterpret_cast<Bytef *> (buffer.data ());
		z.avail_out = static_cast<uInt> (buffer.size ());
		status = inflate (&z, Z_NO_FLUSH);
		out.append (buffer.data (), buffer.size () - z.avail_out);
	}
	const bool whole = status == Z_STREAM_END && z.avail_in == 0;
	inflateEnd (&z);
	return whole ? out : "refuse";
}
#endif

std::string Random (std::size_t size, unsigned values = 256)
{
	std::mt19937 draw (12345);
	std::string s (size, '\0');
	for (char &c : s)
		c = static_cast<char> ((draw () >> 8) % values);
	return s;
}

std::string Numbers (std::size_t size)
{
	std::mt19937 draw (7);
	std::string s;
	while (s.size () < size)
	{
		// Un tirage par instruction : dans une meme expression, leur ordre depend du compilateur.
		const std::string v2 = std::to_string (draw () % 90000);
		const std::string v1 = std::to_string (draw () % 90000);
		s += "<triangle v1=\"" + v1 + "\" v2=\"" + v2 + "\"/>\n";
	}
	return s;
}

// Un symbole sur deux est le premier, un sur quatre le deuxieme... : un code de Huffman sans limite y passerait 15 bits.
std::string Skewed (std::size_t size)
{
	std::mt19937 draw (99);
	std::string s (size, '\0');
	for (char &c : s)
	{
		std::uint32_t x = draw ();
		while (c < 40 && (x & 1u) == 0)
		{
			++c;
			x = x >> 1 | (c == 30 ? draw () : 0u);
		}
	}
	// Tous les rangs, meme les plus rares.
	for (int k = 0; k < 40; ++k)
		s[static_cast<std::size_t> (k) * 701 % size] = static_cast<char> (k);
	return s;
}

struct Case { const char *name; std::string data; std::uint32_t crc; };   // crc : de la sortie

const std::vector<Case> &Cases ()
{
	static const std::vector<Case> cases = [] {
		const std::string block = Random (32768), wide = Random (32769);
		return std::vector<Case> {
			{"empty", "", 1794392380u},
			{"one byte", "a", 3890380343u},
			{"two bytes", "ab", 652678662u},
			{"three equal bytes", "aaa", 623888480u},
			{"all bytes", [] { std::string s; for (int k = 0; k < 1024; ++k) s += static_cast<char> (k); return s; } (), 2129359166u},
			{"zeros", std::string (5000000, '\0'), 3533036079u},
			{"run of the longest match and one more", std::string (259, 'x') + "y" + std::string (260, 'x'), 3649454269u},
			{"incompressible", Random (3000000), 2555333259u},
			{"incompressible, one block", Random (32768), 207651771u},
			{"incompressible, one byte more", Random (32769), 2782092879u},
			{"repeated at the largest distance", block + block + block, 61837491u},
			{"repeated one byte too far", wide + wide + wide, 1481582054u},
			{"compressible, then not, then again", Numbers (300000) + Random (200000) + Numbers (300000), 2979328178u},
			{"numbers", Numbers (4000000), 2369479478u},
			{"skewed", Skewed (2000000), 1144980022u},
			{"two values", Random (100000, 2), 4100328142u}};
	}();
	return cases;
}

unsigned Crc (const std::string &s) { return ZipManager::Crc32 (s.data (), s.size ()); }

unsigned At32 (const std::string &s, std::size_t i)
{
	unsigned v = 0;
	for (int k = 3; k >= 0; --k)
		v = v << 8 | static_cast<unsigned char> (s.at (i + static_cast<std::size_t> (k)));
	return v;
}

} // namespace

#ifdef CG_HAS_ZLIB
TEST (TEST_cgmesh_deflate, zlib_reads_everything_back)
{
	for (const Case &c : Cases ())
		EXPECT_TRUE (Inflated (Compressed (c.data)) == c.data) << c.name;
	// Fins de flux de toutes les longueurs, autour de la plus petite reserve de Compress.
	const std::string text = Numbers (700);
	for (std::size_t n = 0; n < 600; ++n)
		ASSERT_TRUE (Inflated (Compressed (text.substr (0, n))) == text.substr (0, n)) << n;
}

// La taille reste proche de celle de zlib, et un contenu incompressible ne grossit que de ses en-tetes de bloc.
TEST (TEST_cgmesh_deflate, is_nearly_as_small_as_zlib)
{
	for (const Case &c : Cases ())
	{
		std::vector<Bytef> z (compressBound (static_cast<uLong> (c.data.size ())));
		uLongf size = static_cast<uLongf> (z.size ());
		ASSERT_EQ (compress2 (z.data (), &size, reinterpret_cast<const Bytef *> (c.data.data ()), static_cast<uLong> (c.data.size ()), 6), Z_OK);
		const std::size_t mine = Compressed (c.data).size ();
		EXPECT_LE (mine, size * 106 / 100 + 16) << c.name;
		EXPECT_LE (mine, c.data.size () + 5 * (c.data.size () / 32768 + 1)) << c.name;
	}
}
#endif

TEST (TEST_cgmesh_deflate, the_chunks_do_not_show)
{
	for (const Case &c : Cases ())
	{
		const std::string whole = Compressed (c.data);
		for (const std::size_t chunk : {std::size_t {977}, std::size_t {65536}, std::size_t {262144}, std::size_t {262145}})
			EXPECT_TRUE (Compressed (c.data, chunk) == whole) << c.name << " " << chunk;
		if (c.data.size () < 1000000)
			EXPECT_TRUE (Compressed (c.data, 1) == whole) << c.name;
	}
}

TEST (TEST_cgmesh_deflate, the_bytes_are_the_same_everywhere)
{
	for (const Case &c : Cases ())
		EXPECT_EQ (Crc (Compressed (c.data)), c.crc) << c.name;
}

TEST (TEST_cgmesh_zip_writer, a_deflated_entry_describes_itself)
{
	const std::string text = Numbers (500000);
	ZipManager::Writer writer;
	writer.Store ("a", "bonjour");
	writer.BeginDeflated ("3D/b.model");
	for (std::size_t i = 0; i < text.size (); i += 1000)
		writer.Append (text.data () + i, std::min<std::size_t> (1000, text.size () - i));
	writer.EndDeflated ();
	writer.BeginDeflated ("vide");
	writer.EndDeflated ();
	const std::string zip = writer.Finish ();

	const std::string deflated = Compressed (text);
	const std::size_t b = 30 + 1 + 7;   // en-tete local de l'entree b
	EXPECT_EQ (At32 (zip, 0), 0x04034b50u);
	EXPECT_EQ (zip[8], 0);
	ASSERT_EQ (At32 (zip, b), 0x04034b50u);
	EXPECT_EQ (zip[b + 8], 8);
	EXPECT_EQ (At32 (zip, b + 14), Crc (text));
	EXPECT_EQ (At32 (zip, b + 18), deflated.size ());
	EXPECT_EQ (At32 (zip, b + 22), text.size ());
	EXPECT_TRUE (zip.substr (b + 40, deflated.size ()) == deflated);
	const std::size_t end = zip.size () - 22;
	ASSERT_EQ (At32 (zip, end), 0x06054b50u);
	EXPECT_EQ (zip[end + 10], 3);
	// Repertoire central : l'entree b, apres celle de a.
	const std::size_t central = At32 (zip, end + 16) + 46 + 1;
	ASSERT_EQ (At32 (zip, central), 0x02014b50u);
	EXPECT_EQ (zip[central + 10], 8);
	EXPECT_EQ (zip.substr (central + 16, 12), zip.substr (b + 14, 12));
	EXPECT_EQ (At32 (zip, central + 42), b);
	EXPECT_EQ (zip.substr (central + 46, 10), "3D/b.model");
}

// Les octets d'une archive sans compression, ecrits a la main d'apres la norme.
TEST (TEST_cgmesh_zip_writer, a_stored_archive_keeps_its_bytes)
{
	const auto le = [] (unsigned v, int n) { std::string s; for (int k = 0; k < n; ++k) s += static_cast<char> (v >> 8 * k); return s; };
	const std::string body = le (20, 2) + le (0, 2) + le (0, 2) + le (0, 2) + le (0x21, 2) + le (0x3610a686u, 4) + le (5, 4) + le (5, 4) + le (3, 2) + le (0, 2);
	const std::string expected = "PK\x03\x04" + body + "x.y" + "hello" +
	                             "PK\x01\x02" + le (20, 2) + body + le (0, 2) + le (0, 2) + le (0, 2) + le (0, 4) + le (0, 4) + "x.y" +
	                             "PK\x05\x06" + le (0, 4) + le (1, 2) + le (1, 2) + le (49, 4) + le (38, 4) + le (0, 2);
	EXPECT_TRUE (ZipManager::BuildStored ({{"x.y", "hello"}}) == expected);
	EXPECT_EQ (ZipManager::BuildStored ({}), "");
}

TEST (TEST_cgmesh_zip_writer, what_needs_zip64_is_refused)
{
	const std::string data (2000, 'a');
	{
		ZipManager::Writer w (1999);
		EXPECT_THROW (w.Store ("a", data), ZipManager::TooLarge);
	}
	{
		// Peu d'octets une fois comprimes, trop avant.
		ZipManager::Writer w (1999);
		w.BeginDeflated ("a");
		w.Append (data.data (), 1999);
		EXPECT_THROW (w.Append (data.data (), 1), std::length_error);
	}
	{
		// Chaque entree tient, pas l'archive.
		ZipManager::Writer w (3000);
		w.Store ("a", data);
		w.Store ("b", data);
		EXPECT_THROW (w.Finish (), std::length_error);
	}
	{
		ZipManager::Writer w;
		EXPECT_THROW (w.Store (std::string (65536, 'n'), ""), std::length_error);
	}
	EXPECT_EQ (ZipManager::BuildStored ({{std::string (65536, 'n'), ""}}), "");
	EXPECT_EQ (ZipManager::BuildStored (std::vector<ZipManager::Entry> (65536, {"n", ""})), "");
	EXPECT_NE (ZipManager::BuildStored (std::vector<ZipManager::Entry> (65535, {"n", ""})), "");
}

TEST (TEST_cgmesh_zip_writer, calls_out_of_order_are_refused)
{
	ZipManager::Writer w;
	EXPECT_THROW (w.Append ("a", 1), std::logic_error);
	EXPECT_THROW (w.EndDeflated (), std::logic_error);
	w.BeginDeflated ("a");
	EXPECT_THROW (w.Store ("b", ""), std::logic_error);
	EXPECT_THROW (w.BeginDeflated ("b"), std::logic_error);
	EXPECT_THROW (w.Finish (), std::logic_error);
}
