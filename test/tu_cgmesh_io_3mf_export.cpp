// Ecriture 3MF (src/cgmesh/mesh_io_3mf.h) : structure du document, transformation du plateau, refus. zlib decomprime, lib3mf relit.

#include <gtest/gtest.h>

#include <algorithm>
#include <clocale>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <functional>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef CG_HAS_ZLIB
#include <zlib.h>
#endif

#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/mesh_io_3mf.h"
#include "../src/cgmesh/vmeshes.h"
#include "../src/cgmesh/vmeshes_io.h"

namespace
{

// Deux cubes de cote 1, le second en x = 2 ; douze triangles chacun, tournes vers l'exterieur.
void Cubes (Mesh &mesh)
{
	const unsigned quads[6][4] = {{0, 2, 3, 1}, {4, 5, 7, 6}, {0, 1, 5, 4}, {2, 6, 7, 3}, {0, 4, 6, 2}, {1, 3, 7, 5}};
	std::vector<float> v;
	std::vector<unsigned> f;
	for (unsigned cube = 0; cube < 2; ++cube)
	{
		for (unsigned i = 0; i < 8; ++i)
			for (unsigned k = 0; k < 3; ++k)
				v.push_back (-0.1f + static_cast<float> (i >> k & 1u) + (k == 0 ? 2.0f * static_cast<float> (cube) : 0.0f));
		for (const auto &q : quads)
			for (const unsigned c : {0u, 1u, 2u, 0u, 2u, 3u})
				f.push_back (8 * cube + q[c]);
	}
	mesh.SetVertices (16, v.data ());
	mesh.SetFaces (24, 3, f.data ());
}

const cg3mf::Part kFirst {0, 8, 0, 12}, kSecond {8, 8, 12, 12};

cg3mf::Model TwoObjects (const Mesh &mesh)
{
	cg3mf::Model m;
	m.title = "a<b & \"c\"";
	m.mesh = &mesh;
	m.colors = {{"Moellon", 166, 148, 124}, {"Verre", 186, 205, 196, 102}};
	m.objects = {{"Moellon", 0, {kFirst}}, {"Verre", 1, {kSecond}}};
	return m;
}

#ifdef CG_HAS_ZLIB
// Le document 3D/3dmodel.model, troisieme entree.
std::string DocumentOf (const std::string &zip)
{
	const auto number = [&zip] (std::size_t i, int n) {
		std::size_t v = 0;
		while (n-- > 0)
			v = v << 8 | static_cast<unsigned char> (zip.at (i + static_cast<std::size_t> (n)));
		return v;
	};
	std::size_t at = 0;
	for (int e = 0; e < 2; ++e)
		at += 30 + number (at + 26, 2) + number (at + 18, 4);
	EXPECT_EQ (zip.substr (at + 30, number (at + 26, 2)), "3D/3dmodel.model");
	std::string text (number (at + 22, 4), '\0');
	z_stream z {};
	inflateInit2 (&z, -15);
	z.next_in = reinterpret_cast<Bytef *> (const_cast<char *> (zip.data ()) + at + 30 + number (at + 26, 2));
	z.avail_in = static_cast<uInt> (number (at + 18, 4));
	z.next_out = reinterpret_cast<Bytef *> (&text[0]);
	z.avail_out = static_cast<uInt> (text.size ());
	EXPECT_EQ (inflate (&z, Z_FINISH), Z_STREAM_END);
	inflateEnd (&z);
	return text;
}
#endif

std::size_t CountOf (const std::string &text, const std::string &what)
{
	std::size_t n = 0;
	for (std::size_t i = text.find (what); i != std::string::npos; i = text.find (what, i + 1))
		++n;
	return n;
}

} // namespace

#ifdef CG_HAS_ZLIB
TEST (TEST_cgmesh_io_3mf_export, one_named_object_per_color_under_a_plain_parent)
{
	Mesh mesh;
	Cubes (mesh);
	cg3mf::Model model = TwoObjects (mesh);
	model.faceColor.assign (24, 0);
	std::fill (model.faceColor.begin () + 12, model.faceColor.end (), 1u);
	model.faceColor[3] = 1;   // une face du premier cube
	const std::string xml = DocumentOf (cg3mf::export_bytes (model));
	const auto has = [&xml] (const char *text) { return xml.find (text) != std::string::npos; };
	EXPECT_TRUE (has ("<model unit=\"millimeter\" xmlns=\"http://schemas.microsoft.com/3dmanufacturing/core/2015/02\">"));
	EXPECT_TRUE (has ("<metadata name=\"Title\">a&lt;b &amp; &quot;c&quot;</metadata>"));
	EXPECT_TRUE (has ("<basematerials id=\"1\">\n<base name=\"Moellon\" displaycolor=\"#A6947C\"/>\n<base name=\"Verre\" displaycolor=\"#BACDC466\"/>\n</basematerials>"));
	EXPECT_TRUE (has ("<object id=\"2\" type=\"model\" name=\"Moellon\" pid=\"1\" pindex=\"0\"><mesh>"));
	EXPECT_TRUE (has ("<object id=\"3\" type=\"model\" name=\"Verre\" pid=\"1\" pindex=\"1\"><mesh>"));
	EXPECT_TRUE (has ("<object id=\"4\" type=\"model\" name=\"a&lt;b &amp; &quot;c&quot;\"><components>\n<component objectid=\"2\"/>\n<component objectid=\"3\"/>\n</components></object>"));
	EXPECT_TRUE (has ("<build><item objectid=\"4\" transform=\"1 0 0 0 1 0 0 0 1 0.1 0.1 0.1\"/></build>"));
	EXPECT_EQ (CountOf (xml, "<vertex "), 16u);
	EXPECT_EQ (CountOf (xml, "<triangle "), 24u);
	EXPECT_EQ (CountOf (xml, " p1="), 1u);
	EXPECT_TRUE (has ("\" pid=\"1\" p1=\"1\"/>"));
	// Les sommets du second objet sont comptes depuis son premier.
	EXPECT_EQ (CountOf (xml, "<triangle v1=\"0\" v2=\"2\" v3=\"3\""), 2u);
	EXPECT_TRUE (has ("<vertex x=\"0.9\" y=\"-0.1\" z=\"-0.1\"/>"));
	EXPECT_EQ (CountOf (xml, "-0\""), 0u);
}

TEST (TEST_cgmesh_io_3mf_export, a_single_object_has_no_parent)
{
	Mesh mesh;
	Cubes (mesh);
	cg3mf::Model model = TwoObjects (mesh);
	model.objects = {{"Moellon", 0, {kFirst, kSecond}}};
	const std::string xml = DocumentOf (cg3mf::export_bytes (model));
	EXPECT_EQ (CountOf (xml, "<object "), 1u);
	EXPECT_EQ (CountOf (xml, "<component"), 0u);
	EXPECT_NE (xml.find ("<item objectid=\"2\""), std::string::npos);
	// Deux plages : les indices de la seconde suivent.
	EXPECT_NE (xml.find ("<triangle v1=\"8\" v2=\"10\" v3=\"11\""), std::string::npos);
}
#endif

#ifdef CG_HAS_LIB3MF
TEST (TEST_cgmesh_io_3mf_export, lib3mf_reads_the_piece_on_its_plate)
{
	Mesh mesh;
	Cubes (mesh);
	{
		const std::string bytes = cg3mf::export_bytes (TwoObjects (mesh));
		std::ofstream ("tu_export.3mf", std::ios::binary).write (bytes.data (), static_cast<std::streamsize> (bytes.size ()));
	}
	VMeshes read;
	ASSERT_TRUE (VMeshesIO::load (read, "tu_export.3mf"));
	std::remove ("tu_export.3mf");
	ASSERT_EQ (read.GetMeshes ().size (), 2u);
	for (std::size_t i = 0; i < 2; ++i)
	{
		const Mesh &m = *read.GetMeshes ()[i];
		ASSERT_EQ (m.GetNVertices (), 8u);
		ASSERT_EQ (m.GetNFaces (), 12u);
		for (std::size_t k = 0; k < 24; ++k)
			EXPECT_FLOAT_EQ (m.GetVertices ()[k], mesh.GetVertices ()[24 * i + k] + 0.1f);
	}
}
#endif

TEST (TEST_cgmesh_io_3mf_export, the_locale_does_not_show)
{
	Mesh mesh;
	Cubes (mesh);
	const std::string bytes = cg3mf::export_bytes (TwoObjects (mesh));
	const std::string before = std::setlocale (LC_ALL, nullptr);
	const bool changed = std::setlocale (LC_ALL, "fr_FR.UTF-8") || std::setlocale (LC_ALL, "French_France.1252");
	const std::string again = cg3mf::export_bytes (TwoObjects (mesh));
	std::setlocale (LC_ALL, before.c_str ());
	EXPECT_TRUE (bytes == again);
	if (!changed)
		GTEST_SKIP () << "locale francaise absente";
}

TEST (TEST_cgmesh_io_3mf_export, what_is_not_a_closed_solid_is_refused)
{
	const auto refused = [] (const std::function<void (Mesh &, cg3mf::Model &)> &spoil) {
		Mesh mesh;
		Cubes (mesh);
		cg3mf::Model model = TwoObjects (mesh);
		spoil (mesh, model);
		try { cg3mf::export_bytes (model); }
		catch (const std::invalid_argument &e) { return std::string (e.what ()); }
		return std::string ("accepte");
	};
	const std::string open = "surface ouverte ou mal orientee";
	const auto holds = [] (const std::string &motif, const std::string &part) { return motif.rfind ("3MF : ", 0) == 0 && motif.find (part) != std::string::npos; };
	EXPECT_EQ (refused ([] (Mesh &, cg3mf::Model &) {}), "accepte");
	EXPECT_TRUE (holds (refused ([] (Mesh &, cg3mf::Model &m) { m.objects[0].parts[0].faceCount = 11; }), open));
	EXPECT_TRUE (holds (refused ([] (Mesh &m, cg3mf::Model &) { m.FaceAt (0)->SetTriangle (0, 3, 2); }), open));
	// Les faces de la seconde plage prennent les sommets de la premiere.
	EXPECT_TRUE (holds (refused ([] (Mesh &m, cg3mf::Model &) {
		const std::vector<float> v = m.GetVertices ();
		std::vector<unsigned> f;
		for (unsigned i = 0; i < 24; ++i)
			for (unsigned k = 0; k < 3; ++k)
				f.push_back (static_cast<unsigned> (m.FaceAt (i < 12 ? i : i - 12)->GetVertex (k)));
		m.SetFaces (24, 3, f.data ());
	}), "sommet hors de la plage"));
	// Un cube donne deux fois : chaque arete a son opposee, mais deux fois.
	EXPECT_TRUE (holds (refused ([] (Mesh &m, cg3mf::Model &model) {
		std::vector<unsigned> f;
		for (unsigned i = 0; i < 24; ++i)
			for (unsigned k = 0; k < 3; ++k)
				f.push_back (static_cast<unsigned> (m.FaceAt (i % 12)->GetVertex (k)));
		m.SetFaces (24, 3, f.data ());
		model.objects = {{"double", 0, {{0, 8, 0, 24}}}};
	}), open));
	EXPECT_TRUE (holds (refused ([] (Mesh &m, cg3mf::Model &) { m.FaceAt (0)->SetTriangle (0, 0, 2); }), "degenere"));
	EXPECT_TRUE (holds (refused ([] (Mesh &m, cg3mf::Model &) { m.SetVertex (9, std::numeric_limits<float>::quiet_NaN (), 0, 0); }), "non finie"));
	EXPECT_TRUE (holds (refused ([] (Mesh &, cg3mf::Model &m) { m.objects[1].parts[0].faceCount = 13; }), "hors du maillage"));
	EXPECT_TRUE (holds (refused ([] (Mesh &, cg3mf::Model &m) { m.objects[1].parts.clear (); }), "vide"));
	EXPECT_TRUE (holds (refused ([] (Mesh &, cg3mf::Model &m) { m.objects[1].color = 2; }), "couleur"));
	EXPECT_TRUE (holds (refused ([] (Mesh &, cg3mf::Model &m) { m.faceColor.assign (24, 2u); }), "couleur"));
	EXPECT_TRUE (holds (refused ([] (Mesh &, cg3mf::Model &m) { m.faceColor.assign (23, 0u); }), "une couleur par face"));
	EXPECT_TRUE (holds (refused ([] (Mesh &, cg3mf::Model &m) { m.objects.clear (); }), "aucun objet"));
}
