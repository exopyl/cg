#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "../src/cgmesh/bundle.h"
#include "../src/cgmesh/bvh.h"
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/mesh_data_manager.h"
#include "../src/cgmesh/parallel_ranges.h"
#include "../src/cgmesh/vmeshes.h"
#include "../src/cgmesh/vmeshes_io.h"

// ===========================================================================
//  Chemins paralleles et lecteurs durcis (debt_cgmesh.md A#1 a A#4, B#3)
// ===========================================================================
//
// Les seuils de parallelisme (4 Mo par bloc de fichier, 2^16 elements par fil)
// depassent la taille de toute donnee de test, et le chemin emprunte dependait
// du nombre de coeurs : aucun test n'exercait le parallele. Ici, chaque lecture
// ou calcul est fait DEUX fois -- force en sequentiel (1 fil, un seul bloc),
// puis force en parallele (7 fils, blocs de 64 octets) -- et les deux
// resultats doivent etre identiques au bit pres (cgmesh_internal::Tuning).

namespace
{
using cgmesh_internal::ScopedParallelTuning;

std::string TempPath (const std::string &name)
{
	return (std::filesystem::temp_directory_path () / ("cg_par_" + name)).string ();
}

std::string WriteFile (const std::string &name, const std::string &content)
{
	const std::string p = TempPath (name);
	std::ofstream out (p, std::ios::binary | std::ios::trunc);
	out << content;
	return p;
}

std::vector<uint32_t> Bits (const std::vector<float> &v)
{
	std::vector<uint32_t> b (v.size ());
	if (!v.empty ())
		memcpy (b.data (), v.data (), v.size () * sizeof (float));
	return b;
}

// Tout ce qu'un lecteur produit, en forme comparable exactement.
struct Snapshot
{
	unsigned int nVertices = 0, nFaces = 0, nMaterials = 0;
	std::vector<uint32_t> vertices, normals, colors, texcoords;
	std::vector<unsigned int> lines, points;
	std::vector<int> faces;   // arite, materiau, sommets, (uv)...
	std::string name;
};

Snapshot Snap (Mesh &m)
{
	Snapshot s;
	s.nVertices = m.GetNVertices ();
	s.nFaces = m.GetNFaces ();
	s.nMaterials = m.GetNMaterials ();
	s.vertices = Bits (m.GetVertices ());
	s.normals = Bits (m.GetVertexNormals ());
	s.colors = Bits (m.GetVertexColors ());
	s.texcoords = Bits (m.GetTextureCoordinates ());
	s.lines = m.GetLines ();
	s.points = m.GetPoints ();
	s.name = m.GetName ();
	for (unsigned int f = 0; f < m.GetNFaces (); f++)
	{
		auto face = m.FaceAt (f);
		const int n = face->GetNVertices ();
		s.faces.push_back (n);
		s.faces.push_back (face->GetMaterialId ());
		for (int k = 0; k < n; k++)
			s.faces.push_back (face->GetVertex (k));
		const bool t = face->UsesTextureCoordinates () && face->HasTexCoordIndices ();
		s.faces.push_back (t ? 1 : 0);
		if (t)
			for (int k = 0; k < n; k++)
				s.faces.push_back (face->GetTexCoordIndex (k));
	}
	return s;
}

void ExpectSame (const Snapshot &a, const Snapshot &b)
{
	EXPECT_EQ (a.nVertices, b.nVertices);
	EXPECT_EQ (a.nFaces, b.nFaces);
	EXPECT_EQ (a.nMaterials, b.nMaterials);
	EXPECT_EQ (a.vertices, b.vertices);
	EXPECT_EQ (a.normals, b.normals);
	EXPECT_EQ (a.colors, b.colors);
	EXPECT_EQ (a.texcoords, b.texcoords);
	EXPECT_EQ (a.lines, b.lines);
	EXPECT_EQ (a.points, b.points);
	EXPECT_EQ (a.faces, b.faces);
	EXPECT_EQ (a.name, b.name);
}

Snapshot LoadMesh (const std::string &path, int *rc = nullptr)
{
	Mesh m;
	const int r = m.load (path.c_str ());
	if (rc) *rc = r;
	return Snap (m);
}

std::vector<Snapshot> LoadScene (const std::string &path)
{
	VMeshes vm;
	VMeshesIO::load (vm, path.c_str ());
	std::vector<Snapshot> out;
	for (Mesh *m : vm.GetMeshes ())
		out.push_back (Snap (*m));
	return out;
}

// La meme lecture en sequentiel puis en parallele (7 fils, blocs de 64 octets).
template <class Load>
void ExpectSerialEqualsParallel (Load load)
{
	auto serial = [&] { ScopedParallelTuning t (1, (size_t)1 << 30); return load (); } ();
	auto parallel = [&] { ScopedParallelTuning t (7, 64); return load (); } ();
	ASSERT_EQ (serial.size (), parallel.size ());
	for (size_t i = 0; i < serial.size (); i++)
		ExpectSame (serial[i], parallel[i]);
}

// OBJ synthetique : objets o et g, usemtl, faces avant tout objet, indices
// negatifs, UV, polygones, indices invalides, l et p, fins de ligne CRLF.
std::string SyntheticObj (const std::string &mtlName)
{
	std::mt19937 rng (7);
	std::uniform_real_distribution<float> u (-10.f, 10.f);
	std::ostringstream o;
	o << "# synthetique\nmtllib " << mtlName << "\n";
	int nv = 0, nvt = 0;
	for (int i = 0; i < 4; i++) { o << "v " << u (rng) << " " << u (rng) << " " << u (rng) << "\n"; nv++; }
	o << "f 1 2 3\nf 2 3 4\n";
	const char *mats[] = { "rouge", "vert", "inconnu" };
	for (int block = 0; block < 400; block++)
	{
		const char *eol = (block % 7 == 0) ? "\r\n" : "\n";
		if (block % 60 == 0) o << (block % 120 == 0 ? "o objet_" + std::to_string (block) : std::string ("o")) << eol;
		if (block % 35 == 0) o << "g groupe_" << block << eol;
		if (block % 25 == 0) o << "usemtl " << mats[block % 3] << eol;
		for (int i = 0; i < 6; i++) { o << "v " << u (rng) << " " << u (rng) << " " << u (rng) << eol; nv++; }
		for (int i = 0; i < 3; i++) { o << "vt " << (u (rng) + 10.f) / 20.f << " " << (u (rng) + 10.f) / 20.f << eol; nvt++; }
		switch (block % 6)
		{
		case 0: o << "f -1 -2 -3" << eol << "f " << nv << "/" << nvt << " " << nv-1 << "/" << nvt-1 << " " << nv-2 << "/" << nvt-2 << eol; break;
		case 1: o << "f " << nv << "//1 " << nv-1 << "//1 " << nv-2 << "//1 " << nv-3 << "//1" << eol; break;
		case 2: o << "f " << nv << " " << nv-1 << " " << nv-2 << " " << nv-3 << " " << nv-4 << eol << "f " << nv << " " << nv + 1000 << " abc " << nv-2 << eol; break;
		case 3: o << "l " << nv << " " << nv-1 << " " << nv-2 << " -1 foo 0" << eol << "p " << nv << " " << nv-3 << " " << nv + 99 << eol; break;
		case 4: o << "f " << nv << "/" << nvt << "/1 " << nv-1 << "/-1/1 " << nv-2 << "/" << nvt + 50 << "/1" << eol; break;
		default: o << "f -1/-1 -2/-2 -3/-3" << eol; break;
		}
	}
	return o.str ();
}

// Grille bruitee de n x n sommets, triangles, plus un quadrilatere et une face
// dupliquee (arete non-manifold) : bords, non-manifold et arites mixtes.
Mesh *MakeGrid (int n)
{
	std::mt19937 rng (3);
	std::uniform_real_distribution<float> u (-0.2f, 0.2f);
	std::vector<float> v;
	for (int j = 0; j < n; j++)
		for (int i = 0; i < n; i++)
		{
			v.push_back ((float)i);
			v.push_back ((float)j);
			v.push_back (u (rng));
		}
	std::vector<unsigned int> f;
	for (int j = 0; j + 1 < n; j++)
		for (int i = 0; i + 1 < n; i++)
		{
			const unsigned int a = j * n + i, b = a + 1, c = a + n, d = c + 1;
			f.insert (f.end (), { a, b, d, a, d, c });
		}
	f.insert (f.end (), { 0, 1, (unsigned int)n + 1 });   // face dupliquee
	Mesh *m = new Mesh ();
	m->Init (0, 0);
	m->SetVertices (std::move (v));
	m->SetTriangleFaces (std::move (f));
	auto quad = m->FaceAt (5);
	quad->SetNVertices (4);
	quad->SetVertex (3, 2);
	return m;
}

std::string Base64 (const std::string &in)
{
	static const char *t = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
	std::string out;
	size_t i = 0;
	for (; i + 2 < in.size (); i += 3)
	{
		const unsigned v = ((unsigned char)in[i] << 16) | ((unsigned char)in[i+1] << 8) | (unsigned char)in[i+2];
		out += t[(v >> 18) & 63]; out += t[(v >> 12) & 63]; out += t[(v >> 6) & 63]; out += t[v & 63];
	}
	if (i + 1 == in.size ())
	{
		const unsigned v = ((unsigned char)in[i] << 16);
		out += t[(v >> 18) & 63]; out += t[(v >> 12) & 63]; out += "==";
	}
	else if (i + 2 == in.size ())
	{
		const unsigned v = ((unsigned char)in[i] << 16) | ((unsigned char)in[i+1] << 8);
		out += t[(v >> 18) & 63]; out += t[(v >> 12) & 63]; out += t[(v >> 6) & 63]; out += "=";
	}
	return out;
}

// glTF a un triangle dont les indices sont `indices` (type `componentType`).
std::string TriangleGltf (const std::vector<unsigned> &indices, int componentType)
{
	std::string bin;
	const float pos[9] = { 0, 0, 0, 1, 0, 0, 0, 1, 0 };
	bin.append ((const char *)pos, sizeof pos);
	const size_t isz = componentType == 5121 ? 1 : componentType == 5123 ? 2 : 4;
	for (unsigned k : indices)
		bin.append ((const char *)&k, isz);   // petit-boutiste
	while (bin.size () % 4) bin.push_back ('\0');
	std::ostringstream j;
	j << "{\"asset\":{\"version\":\"2.0\"},\"scene\":0,\"scenes\":[{\"nodes\":[0]}],\"nodes\":[{\"mesh\":0}],"
	  << "\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0},\"indices\":1}]}],"
	  << "\"buffers\":[{\"byteLength\":" << bin.size () << ",\"uri\":\"data:application/octet-stream;base64," << Base64 (bin) << "\"}],"
	  << "\"bufferViews\":[{\"buffer\":0,\"byteOffset\":0,\"byteLength\":36},{\"buffer\":0,\"byteOffset\":36,\"byteLength\":" << indices.size () * isz << "}],"
	  << "\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":3,\"type\":\"VEC3\",\"min\":[0,0,0],\"max\":[1,1,0]},"
	  << "{\"bufferView\":1,\"componentType\":" << componentType << ",\"count\":" << indices.size () << ",\"type\":\"SCALAR\"}]}";
	return j.str ();
}

// PLY : grille 6 x 6, triangles et un quadrilatere, normales et couleurs.
std::string GridPly (const std::string &format, bool extraElement, int badIndex = -1)
{
	const int n = 6, nv = n * n;
	std::vector<std::vector<int>> faces;
	for (int j = 0; j + 1 < n; j++)
		for (int i = 0; i + 1 < n; i++)
		{
			const int a = j * n + i;
			if (i == 0 && j == 0) { faces.push_back ({ a, a + 1, a + n + 1, a + n }); continue; }
			faces.push_back ({ a, a + 1, a + n + 1 });
			faces.push_back ({ a, a + n + 1, a + n });
		}
	if (badIndex >= 0)
		faces.push_back ({ 0, 1, badIndex });
	std::ostringstream h;
	h << "ply\nformat " << format << " 1.0\ncomment test\nelement vertex " << nv << "\n"
	  << "property float x\nproperty float y\nproperty double z\nproperty float nx\nproperty float ny\nproperty float nz\n"
	  << "property uchar red\nproperty uchar green\nproperty uchar blue\nproperty short extra\n"
	  << "element face " << faces.size () << "\nproperty list uchar int vertex_indices\nproperty uchar flags\n";
	if (extraElement)
		h << "element bonus 0\nproperty float q\n";   // hors du chemin rapide : RPly
	h << "end_header\n";
	std::string out = h.str ();
	const bool big = format == "binary_big_endian";
	auto put = [&] (const void *p, size_t sz)
	{
		const char *c = (const char *)p;
		for (size_t k = 0; k < sz; k++)
			out.push_back (big ? c[sz - 1 - k] : c[k]);
	};
	for (int v = 0; v < nv; v++)
	{
		const float x = (float)(v % n) * 0.37f, y = (float)(v / n) * 1.13f, nz = 1.f, zero = 0.f;
		const double z = std::sin ((double)v) * 0.1;
		const unsigned char rgb[3] = { (unsigned char)(v * 7), (unsigned char)(v * 13), (unsigned char)(v * 29) };
		const short extra = (short)(-v);
		if (format == "ascii")
		{
			char line[256];
			snprintf (line, sizeof line, "%.9g %.9g %.17g %g %g %g %d %d %d %d\n", x, y, z, zero, zero, nz, rgb[0], rgb[1], rgb[2], extra);
			out += line;
		}
		else
		{
			put (&x, 4); put (&y, 4); put (&z, 8); put (&zero, 4); put (&zero, 4); put (&nz, 4);
			out.append ((const char *)rgb, 3); put (&extra, 2);
		}
	}
	for (const auto &f : faces)
	{
		if (format == "ascii")
		{
			out += std::to_string (f.size ());
			for (int k : f) out += " " + std::to_string (k);
			out += " 1\n";
		}
		else
		{
			const unsigned char cnt = (unsigned char)f.size (), flags = 1;
			out.push_back ((char)cnt);
			for (int k : f) put (&k, 4);
			out.push_back ((char)flags);
		}
	}
	return out;
}
}  // namespace

// ---------------------------------------------------------------------------
//  Lecteurs : sequentiel == parallele
// ---------------------------------------------------------------------------

TEST (TEST_cgmesh_parallel_paths, obj_flat_and_split_are_identical_in_parallel)
{
	WriteFile ("mats.mtl", "newmtl rouge\nKd 1 0 0\n\nnewmtl vert\nKd 0 1 0\n");
	const std::string path = WriteFile ("synth.obj", SyntheticObj ("cg_par_mats.mtl"));
	ExpectSerialEqualsParallel ([&] { return std::vector<Snapshot> { LoadMesh (path) }; });
	ExpectSerialEqualsParallel ([&] { return LoadScene (path); });

	const std::vector<Snapshot> scene = LoadScene (path);
	EXPECT_GT (scene.size (), 3u);   // le decoupage en objets a bien eu lieu
}

TEST (TEST_cgmesh_parallel_paths, stl_ascii_and_binary_are_identical_in_parallel)
{
	std::mt19937 rng (5);
	std::uniform_real_distribution<float> u (-5.f, 5.f);
	std::ostringstream a;
	a << "solid test\n";
	std::string bin (80, '\0');
	const uint32_t nTri = 300;
	bin.append ((const char *)&nTri, 4);
	for (uint32_t t = 0; t < nTri; t++)
	{
		float c[12] = { 0, 0, 1 };
		for (int k = 3; k < 12; k++) c[k] = u (rng);
		a << "facet normal 0 0 1\n outer loop\n";
		for (int k = 0; k < 3; k++)
			a << (t % 4 == 0 ? "  VERTEX " : "  vertex ") << c[3+3*k] << (t % 3 == 0 ? "\n" : " ") << c[4+3*k] << " " << c[5+3*k] << "\n";
		a << " endloop\nendfacet\n";
		bin.append ((const char *)c, 48);
		bin.append (2, '\0');
	}
	a << "endsolid test\n";
	const std::string ascii = WriteFile ("ascii.stl", a.str ());
	const std::string binary = WriteFile ("binary.stl", bin);
	ExpectSerialEqualsParallel ([&] { return std::vector<Snapshot> { LoadMesh (ascii) }; });
	ExpectSerialEqualsParallel ([&] { return std::vector<Snapshot> { LoadMesh (binary) }; });
	EXPECT_EQ (LoadMesh (ascii).nFaces, nTri);

	// Enregistrement illisible au milieu : la lecture s'arrete la, a l'identique.
	std::string broken = a.str ();
	const size_t mid = broken.find ("vertex", broken.size () / 2);
	broken.replace (mid, 6, "vertex x");
	const std::string brokenPath = WriteFile ("broken.stl", broken);
	ExpectSerialEqualsParallel ([&] { return std::vector<Snapshot> { LoadMesh (brokenPath) }; });
	EXPECT_LT (LoadMesh (brokenPath).nFaces, nTri);
}

TEST (TEST_cgmesh_parallel_paths, point_clouds_are_identical_in_parallel_and_stop_at_garbage)
{
	std::ostringstream asc, pset, pts;
	for (int i = 0; i < 500; i++)
	{
		asc << i * 0.5f << " " << -i * 0.25f << " " << i % 7 << " " << i % 256 << " " << (i * 3) % 256 << " " << (i * 7) % 256 << " 0 0 1\n";
		pset << i * 0.5f << " " << -i * 0.25f << " " << i % 7 << " 0 1 0\n";
		pts << i * 0.5f << " " << -i * 0.25f << " " << i % 7 << " " << i % 256 << " 10 20\n";
	}
	const std::string a = WriteFile ("cloud.asc", asc.str ());
	const std::string p = WriteFile ("cloud.pset", pset.str ());
	const std::string t = WriteFile ("cloud.pts", pts.str ());
	for (const std::string &path : { a, p, t })
	{
		SCOPED_TRACE (path);
		ExpectSerialEqualsParallel ([&] { return std::vector<Snapshot> { LoadMesh (path) }; });
		EXPECT_EQ (LoadMesh (path).nVertices, 500u);
	}

	// Un mot non numerique : l'ancien lecteur bouclait sans fin. Les points
	// COMPLETS qui le precedent sont gardes, en sequentiel comme en parallele.
	std::string garbage = asc.str ();
	garbage.insert (garbage.size () / 2, " oops ");
	const std::string g = WriteFile ("garbage.asc", garbage);
	ExpectSerialEqualsParallel ([&] { return std::vector<Snapshot> { LoadMesh (g) }; });
	const unsigned int kept = LoadMesh (g).nVertices;
	EXPECT_GT (kept, 0u);
	EXPECT_LT (kept, 500u);
}

TEST (TEST_cgmesh_parallel_paths, ply_fast_path_matches_rply_in_every_format)
{
	for (const char *format : { "ascii", "binary_little_endian", "binary_big_endian" })
	{
		SCOPED_TRACE (format);
		const std::string fast = WriteFile (std::string ("fast_") + format + ".ply", GridPly (format, false));
		const std::string rply = WriteFile (std::string ("rply_") + format + ".ply", GridPly (format, true));
		int rcFast = -2, rcRply = -2;
		const Snapshot a = LoadMesh (fast, &rcFast);
		const Snapshot b = LoadMesh (rply, &rcRply);
		ASSERT_EQ (rcFast, 0);
		ASSERT_EQ (rcRply, 0);
		ExpectSame (a, b);
		ExpectSerialEqualsParallel ([&] { return std::vector<Snapshot> { LoadMesh (fast) }; });
	}
}

// ---------------------------------------------------------------------------
//  Indices forges (A#1)
// ---------------------------------------------------------------------------

TEST (TEST_cgmesh_parallel_paths, ply_out_of_range_index_is_refused_on_both_paths)
{
	for (const char *format : { "ascii", "binary_little_endian" })
		for (bool rplyPath : { false, true })
		{
			SCOPED_TRACE (std::string (format) + (rplyPath ? " rply" : " rapide"));
			const std::string p = WriteFile ("bad.ply", GridPly (format, rplyPath, 1000));
			int rc = 0;
			LoadMesh (p, &rc);
			EXPECT_NE (rc, 0);
		}
}

TEST (TEST_cgmesh_parallel_paths, gltf_out_of_range_index_drops_the_primitive)
{
	const std::string ok = WriteFile ("ok.gltf", TriangleGltf ({ 0, 1, 2 }, 5123));
	const std::string bad = WriteFile ("bad.gltf", TriangleGltf ({ 0, 1, 7 }, 5123));
	const std::string u8 = WriteFile ("u8.gltf", TriangleGltf ({ 0, 2, 1 }, 5121));

	const std::vector<Snapshot> good = LoadScene (ok);
	ASSERT_EQ (good.size (), 1u);
	EXPECT_EQ (good[0].nFaces, 1u);

	for (const Snapshot &s : LoadScene (bad))   // primitive ecartee : aucun indice >= 3
		for (size_t k = 0; k < s.faces.size (); k++)
			EXPECT_LT (s.faces[k], 3) << "indice de sommet hors bornes conserve";

	const std::vector<Snapshot> byte = LoadScene (u8);   // indices 8 bits : lus
	ASSERT_EQ (byte.size (), 1u);
	ASSERT_EQ (byte[0].nFaces, 1u);
	EXPECT_EQ (byte[0].faces[3], 2);   // arite, materiau, puis 0 2 1
	EXPECT_EQ (byte[0].faces[4], 1);
}

TEST (TEST_cgmesh_parallel_paths, pgm_ascii_values_and_binary_first_pixel_are_read)
{
	// P2 : des ENTIERS (l'ancien lecteur lisait des caracteres).
	const std::string p2 = WriteFile ("img.pgm", "P2\n# commentaire\n3 2\n255\n0 100 255\n50 150 200\n");
	Mesh m2;
	ASSERT_EQ (m2.load (p2.c_str ()), 0);
	ASSERT_EQ (m2.GetNVertices (), 6u);
	EXPECT_EQ (m2.GetNFaces (), 4u);
	EXPECT_FLOAT_EQ (m2.GetVertices ()[3 * 2 + 2], (float)(255 - 255 / 3.0) - 150.f);

	// P5 dont le premier pixel vaut 10 (un saut de ligne) : l'ancien lecteur
	// sautait tous les blancs apres l'en-tete et l'avalait.
	std::string bin = "P5\n2 1\n255\n";
	bin.push_back ((char)10);
	bin.push_back ((char)250);
	const std::string p5 = WriteFile ("img5.pgm", bin);
	Mesh m5;
	ASSERT_EQ (m5.load (p5.c_str ()), 0);
	ASSERT_EQ (m5.GetNVertices (), 2u);
	EXPECT_FLOAT_EQ (m5.GetVertices ()[2], (float)(255 - 0 / 3.0) - 150.f);   // egalise : 10 -> 0
	EXPECT_FLOAT_EQ (m5.GetVertices ()[5], (float)(255 - 255 / 3.0) - 150.f);

	const std::string truncated = WriteFile ("trunc.pgm", "P5\n100 100\n255\nabc");
	Mesh mt;
	EXPECT_NE (mt.load (truncated.c_str ()), 0);
}

TEST (TEST_cgmesh_parallel_paths, bundle_readers_refuse_malformed_files)
{
	Bundle truncated;
	const std::string t = WriteFile ("trunc.out", "# Bundle file v0.3\n2 3\n100 0 0\n1 0 0\n");
	EXPECT_EQ (truncated.Load ((char *)t.c_str ()), -1);

	const std::string bundle = WriteFile ("vis.out",
		"# Bundle file v0.3\n1 1\n100 0 0\n1 0 0\n0 1 0\n0 0 1\n1 2 3\n0.5 0.5 0.5\n10 20 30\n1 5 0 1.0 2.0\n");
	const std::string list = WriteFile ("vis.list", "img.jpg\n");
	Bundle badCamera;   // la camera 5 n'existe pas : cmap[5] etait lu hors bornes
	EXPECT_EQ (badCamera.Load2 ((char *)bundle.c_str (), (char *)list.c_str (), nullptr), -1);
}

// ---------------------------------------------------------------------------
//  Calculs : sequentiel == parallele
// ---------------------------------------------------------------------------

TEST (TEST_cgmesh_parallel_paths, normals_topology_and_bvh_are_identical_in_parallel)
{
	Mesh *serialMesh = MakeGrid (40);
	Mesh *parallelMesh = MakeGrid (40);
	std::vector<unsigned int> nmS, bS, nmP, bP;
	BVH bvhS, bvhP;
	{
		ScopedParallelTuning t (1, (size_t)1 << 30);
		serialMesh->ComputeNormals ();
		serialMesh->GetTopologicIssues (nmS, bS);
		bvhS.build (*serialMesh);
	}
	{
		ScopedParallelTuning t (5, 64);
		parallelMesh->ComputeNormals ();
		parallelMesh->GetTopologicIssues (nmP, bP);
		bvhP.build (*parallelMesh);
	}
	EXPECT_EQ (Bits (serialMesh->GetVertexNormals ()), Bits (parallelMesh->GetVertexNormals ()));
	EXPECT_EQ (Bits (serialMesh->GetFaceNormals ()), Bits (parallelMesh->GetFaceNormals ()));
	EXPECT_EQ (nmS, nmP);
	EXPECT_EQ (bS, bP);
	EXPECT_FALSE (nmS.empty ());   // la face dupliquee
	EXPECT_FALSE (bS.empty ());    // les bords de la grille

	std::mt19937 rng (11);
	std::uniform_real_distribution<float> u (0.f, 39.f);
	for (int k = 0; k < 200; k++)
	{
		const Vector3f o (u (rng), u (rng), 5.f), dir (0.f, 0.f, -1.f);
		EXPECT_EQ (bvhS.nearest (o, dir, 0.f), bvhP.nearest (o, dir, 0.f));
		const Vector3f q (u (rng), u (rng), u (rng) / 10.f);
		EXPECT_EQ (bvhS.closest_distance2 (q), bvhP.closest_distance2 (q));
	}
	delete serialMesh;
	delete parallelMesh;
}

// ---------------------------------------------------------------------------
//  MeshDataManager (A#2)
// ---------------------------------------------------------------------------

TEST (TEST_cgmesh_parallel_paths, destroying_a_mesh_purges_its_cached_data)
{
	MeshDataManager &mdm = MeshDataManager::GetInstance ();
	const size_t before = mdm.CachedEntryCount ();
	Mesh *m = MakeGrid (10);
	mdm.GetTopologicIssues (m);
	mdm.GetTriangles (m);
	EXPECT_EQ (mdm.CachedEntryCount (), before + 2);
	delete m;   // Invalidate n'avait aucun appelant : ces entrees restaient a vie
	EXPECT_EQ (mdm.CachedEntryCount (), before);
}

TEST (TEST_cgmesh_parallel_paths, revisions_are_unique_across_meshes)
{
	Mesh a, b;
	EXPECT_NE (a.GetRevision (), b.GetRevision ());
	a.IncrementRevision ();
	b.IncrementRevision ();
	EXPECT_NE (a.GetRevision (), b.GetRevision ());
	const Mesh copy (a);
	EXPECT_EQ (copy.GetRevision (), a.GetRevision ());   // meme geometrie, meme revision
}
