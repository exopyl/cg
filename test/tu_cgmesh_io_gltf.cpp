// ===========================================================================
//  L'ecrivain GLB : oracles de conteneur, de JSON et de couleur
// ===========================================================================
//
// Un GLB ne se juge pas a l'oeil : c'est un conteneur binaire dont les defauts
// sont SILENCIEUX chez le lecteur. Cinq detecteurs, du plus mecanique au plus
// semantique :
//
//   1. CONTENEUR : magic `glTF`, version 2, longueur declaree egale a la taille
//      reelle, chunks alignes sur 4 octets, JSON complete par des ESPACES et BIN
//      par des ZEROS (la specification impose le remplissage, pas seulement
//      l'alignement) ;
//   2. JSON : parsable, asset.version == "2.0", et tout indice d'accessor ou de
//      vue de tampon DANS LES BORNES -- un indice hors bornes ne fait pas
//      echouer l'ecriture, il fait echouer la lecture chez l'autre ;
//   3. COMPTES : une primitive par MaterialRange, un materiau par materiau du
//      maillage (plus UN, et un seul, quand une plage MATERIAL_NONE existe) ;
//   4. COULEUR : baseColorFactor egal a la LINEARISATION sRGB de la couleur
//      source. Sans conversion, le modele sort delave sans que rien ne le dise --
//      c'est precisement ce que ce detecteur attrape ;
//   5. BORNES : min et max de POSITION presents (la specification les EXIGE) et
//      egaux a la boite englobante des positions ecrites.
//
// S'y ajoutent deux proprietes que le format rend piegeuses :
//   - COLOR_0 ABSENT d'un maillage non peint. Mesh::InitVertices remplit les
//     couleurs de sommet du gris 0,5 pour TOUT maillage ; l'emettre quand meme
//     multiplierait baseColorFactor par 0,5 chez tout lecteur PBR ;
//   - relecture par tinygltf : oracle de COHERENCE, pas de conformite -- ecrire
//     et relire avec la meme bibliotheque ne detecte pas une erreur commune aux
//     deux. Il ne remplace pas le validateur officiel.
//
#include <gtest/gtest.h>

#include <cmath>
#include <cstring>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "../src/cggraph/core/evaluator.h"
#include "../src/cggraph/nodes/catalog_factory.h"
#include "../src/cggraph/nodes/io/file_ref.h"
#include "../src/cggraph/nodes/value_types.h"
#include "../src/cgmesh/material.h"
#include "../src/cgmesh/material_pbr.h"
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/mesh_io.h"

#include <nlohmann/json.hpp>
#include <tinygltf/tiny_gltf.h>

using json = nlohmann::json;

namespace {

// --- fabriques de maillages -------------------------------------------------
//
// Des triangles NON PARTAGES : BuildPolygonRenderData indexe alors directement
// les sommets de topologie, donc le nombre de sommets de rendu est previsible et
// egal a celui du maillage. Un n-gon dupliquerait ses coins et brouillerait
// l'oracle de bornes.
Mesh makeTriangles (unsigned int nTriangles)
{
	Mesh m;
	m.Init (nTriangles * 3, nTriangles);
	for (unsigned int t = 0; t < nTriangles; ++t) {
		const float x = (float)t;
		m.SetVertex (t * 3 + 0, x,        0.f, 0.f);
		m.SetVertex (t * 3 + 1, x + 1.f,  0.f, 0.f);
		m.SetVertex (t * 3 + 2, x,       10.f, 2.f);
		m.SetFace (t, t * 3 + 0, t * 3 + 1, t * 3 + 2);
	}
	m.ComputeNormals ();
	return m;
}

// --- lecture du conteneur GLB ----------------------------------------------

unsigned int rd32 (const std::string& b, size_t o)
{
	return (unsigned int)((unsigned char)b[o]
			      | ((unsigned char)b[o + 1] << 8)
			      | ((unsigned char)b[o + 2] << 16)
			      | ((unsigned char)b[o + 3] << 24));
}

struct GlbChunks
{
	bool        ok = false;
	std::string json;
	std::string bin;
	std::string jsonPadBytes;      // remplissage du chunk JSON, tel qu'ecrit
};

// Relit le conteneur COMME LE FERAIT UN LECTEUR TIERS, sans passer par tinygltf :
// un oracle qui reutiliserait l'ecrivain ne verifierait rien.
GlbChunks splitGlb (const std::string& glb)
{
	GlbChunks out;
	if (glb.size() < 12) return out;
	if (glb.compare (0, 4, "glTF") != 0) return out;
	if (rd32 (glb, 4) != 2u) return out;
	if (rd32 (glb, 8) != glb.size()) return out;

	size_t p = 12;
	size_t declared = 12;
	while (p + 8 <= glb.size())
	{
		const unsigned int len = rd32 (glb, p);
		const unsigned int type = rd32 (glb, p + 4);
		if ((len % 4) != 0) return out;              // chunk aligne sur 4
		if (((p + 8) % 4) != 0) return out;          // debut de donnees aligne
		if (p + 8 + len > glb.size()) return out;
		const std::string data = glb.substr (p + 8, len);

		if (type == 0x4E4F534Au) {                   // "JSON"
			size_t end = data.size();
			while (end > 0 && data[end - 1] == ' ') --end;
			out.json = data.substr (0, end);
			out.jsonPadBytes = data.substr (end);
		}
		else if (type == 0x004E4942u) {              // "BIN\0"
			out.bin = data;
		}
		else return out;                             // aucun autre chunk attendu

		declared += 8 + len;
		p += 8 + len;
	}
	if (declared != glb.size()) return out;
	out.ok = !out.json.empty();
	return out;
}

// La courbe sRGB de reference, RE-ECRITE ICI et non appelee depuis l'ecrivain :
// un oracle qui partagerait la fonction testee ne testerait que lui-meme.
double srgbToLinearRef (double c)
{
	return (c <= 0.04045) ? (c / 12.92) : std::pow ((c + 0.055) / 1.055, 2.4);
}

// --- images encodees --------------------------------------------------------

// PNG RGB 2 x 2 complet, decodable : rouge, vert / bleu, (200,150,100). Sa
// taille, 77 octets, n'est pas un multiple de 4 : la vue de tampon suivante exige
// un remplissage.
std::string smallPng ()
{
	static const unsigned char bytes[] = {
		0x89,0x50,0x4e,0x47,0x0d,0x0a,0x1a,0x0a,0x00,0x00,0x00,0x0d,0x49,0x48,0x44,0x52,
		0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x02,0x08,0x02,0x00,0x00,0x00,0xfd,0xd4,0x9a,
		0x73,0x00,0x00,0x00,0x14,0x49,0x44,0x41,0x54,0x78,0x9c,0x63,0xf8,0xcf,0xc0,0xc0,
		0x00,0xc2,0x0c,0xff,0x4f,0x4c,0x4b,0x01,0x00,0x1d,0xdc,0x04,0xc0,0x6b,0x63,0xad,
		0xc3,0x00,0x00,0x00,0x00,0x49,0x45,0x4e,0x44,0xae,0x42,0x60,0x82};
	return std::string ((const char*)bytes, sizeof (bytes));
}

// Debut de JPEG (SOI, APP0) : l'ecrivain ne lit que la signature.
std::string jpegHeader () { return std::string ("\xff\xd8\xff\xe0\0\x10JFIF\0", 11); }

std::unique_ptr<MaterialPbr> encodedMaterial (const std::string& name, std::shared_ptr<const std::string> bytes)
{
	auto mat = std::make_unique<MaterialPbr> ();
	mat->SetName (name);
	mat->EditFactors ().metallic = 0.f;
	mat->EditFactors ().roughness = 0.6f;
	cgpbr::TextureRef map;
	map.name = name + "-image";
	map.encoded = std::move (bytes);
	mat->SetMap (cgpbr::MapSlot::base_color, map);
	return mat;
}

// Un triangle par materiau, avec un jeu d'UV si `withUv`.
Mesh encodedMesh (const std::vector<std::shared_ptr<const std::string>>& images, bool withUv = true)
{
	const unsigned int n = (unsigned int)images.size ();
	Mesh m = makeTriangles (n);
	if (withUv) {
		std::vector<float> uv;
		for (unsigned int v = 0; v < 3 * n; ++v) {
			uv.push_back (0.25f * (float)v);
			uv.push_back (3.f - (float)v);
		}
		m.SetTextureCoordinates (uv, 3 * n);
	}
	for (unsigned int t = 0; t < n; ++t) {
		m.Material_Add (encodedMaterial ("m" + std::to_string (t), images[t]).release ());
		m.FaceAt (t)->SetMaterialId (t);
		if (withUv) {
			for (unsigned int c = 0; c < 3; ++c)
				m.FaceAt (t)->SetTexCoord (c, 3 * t + c);
			m.FaceAt (t)->SetUsesTextureCoordinates (true);
		}
	}
	return m;
}

std::shared_ptr<const std::string> shared (std::string bytes)
{
	return std::make_shared<const std::string> (std::move (bytes));
}

// Octets de l'image `i`, lus par sa vue de tampon.
std::string imageBytes (const GlbChunks& c, const json& j, size_t i)
{
	const json& view = j["bufferViews"].at (j["images"].at (i)["bufferView"].get<size_t> ());
	return c.bin.substr (view.value ("byteOffset", 0u), view["byteLength"].get<size_t> ());
}

} // namespace

// ---------------------------------------------------------------------------
//  1. Le conteneur
// ---------------------------------------------------------------------------

TEST(TEST_cgmesh_io_gltf, the_container_is_a_valid_glb)
{
	Mesh m = makeTriangles (4);
	m.ApplyMaterial (m.Material_Add (new MaterialColor (10, 20, 30)));

	const std::string glb = MeshIO::export_glb_bytes (m);
	ASSERT_FALSE(glb.empty());

	ASSERT_GE(glb.size(), 12u);
	EXPECT_EQ(glb.compare (0, 4, "glTF"), 0)  << "magic";
	EXPECT_EQ(rd32 (glb, 4), 2u)              << "version glTF";
	EXPECT_EQ(rd32 (glb, 8), glb.size())      << "longueur declaree vs taille reelle";

	const GlbChunks chunks = splitGlb (glb);
	ASSERT_TRUE(chunks.ok) << "conteneur illisible : chunks, alignement ou longueurs";
	EXPECT_FALSE(chunks.bin.empty()) << "la geometrie doit vivre dans le chunk BIN";

	// Le remplissage a un CONTENU impose : espaces pour le JSON, zeros pour le
	// BIN. Un remplissage a zero derriere le JSON casse les lecteurs stricts.
	for (char c : chunks.jsonPadBytes)
		EXPECT_EQ(c, ' ') << "le remplissage du chunk JSON doit etre des espaces";
	EXPECT_EQ(chunks.bin.size() % 4, 0u) << "le chunk BIN doit rester multiple de 4";

	// LE DETECTEUR SE VALIDE SUR DES CAS POSITIFS. Un lecteur de conteneur qui
	// accepte tout ne prouve rien : on lui presente quatre GLB corrompus, chacun
	// sur UN seul defaut, et il doit refuser les quatre.
	{
		std::string bad = glb; bad[0] = 'x';
		EXPECT_FALSE(splitGlb (bad).ok) << "magic altere";
	}
	{
		std::string bad = glb; bad[4] = 1;
		EXPECT_FALSE(splitGlb (bad).ok) << "version 1";
	}
	{
		std::string bad = glb; bad[8] = (char)((unsigned char)bad[8] ^ 0x01);
		EXPECT_FALSE(splitGlb (bad).ok) << "longueur declaree fausse";
	}
	{
		// Longueur du premier chunk decalee de 1 : elle cesse d'etre un
		// multiple de 4, ET la somme des chunks cesse de tomber juste.
		std::string bad = glb; bad[12] = (char)((unsigned char)bad[12] + 1);
		EXPECT_FALSE(splitGlb (bad).ok) << "chunk JSON desaligne";
	}
}

// ---------------------------------------------------------------------------
//  2. Le JSON, et tout indice dans les bornes
// ---------------------------------------------------------------------------

TEST(TEST_cgmesh_io_gltf, every_index_of_the_json_stays_in_bounds)
{
	Mesh m = makeTriangles (6);
	const unsigned int a = m.Material_Add (new MaterialColor (200, 40, 40));
	const unsigned int b = m.Material_Add (new MaterialColor (40, 200, 40));
	for (unsigned int f = 0; f < m.GetNFaces (); ++f)
		m.SetFaceMaterialId (f, (f % 2) ? b : a);

	const GlbChunks chunks = splitGlb (MeshIO::export_glb_bytes (m));
	ASSERT_TRUE(chunks.ok);

	json j = json::parse (chunks.json, nullptr, false);
	ASSERT_FALSE(j.is_discarded()) << "le chunk JSON doit etre parsable";
	ASSERT_TRUE(j.contains ("asset"));
	EXPECT_EQ(j["asset"]["version"].get<std::string>(), "2.0");

	const size_t nAcc  = j.value ("accessors",  json::array ()).size ();
	const size_t nView = j.value ("bufferViews", json::array ()).size ();
	const size_t nBuf  = j.value ("buffers",     json::array ()).size ();
	const size_t nMat  = j.value ("materials",   json::array ()).size ();
	ASSERT_GT(nAcc, 0u);
	ASSERT_GT(nView, 0u);
	ASSERT_EQ(nBuf, 1u) << "un GLB n'a qu'un tampon, et il est sans URI";
	EXPECT_FALSE(j["buffers"][0].contains ("uri")) << "le tampon 0 EST le chunk BIN";

	// Chaque vue tient dans le tampon.
	const size_t bufLen = j["buffers"][0]["byteLength"].get<size_t>();
	EXPECT_EQ(bufLen, chunks.bin.size ()) << "byteLength doit couvrir le chunk BIN";
	for (const json& v : j["bufferViews"]) {
		EXPECT_LT(v["buffer"].get<size_t>(), nBuf);
		const size_t off = v.value ("byteOffset", (size_t)0);
		EXPECT_LE(off + v["byteLength"].get<size_t>(), bufLen);
	}

	// Chaque accessor designe une vue existante et tient dedans.
	for (const json& acc : j["accessors"]) {
		ASSERT_TRUE(acc.contains ("bufferView"));
		const size_t vi = acc["bufferView"].get<size_t>();
		ASSERT_LT(vi, nView);
		const size_t compSize =
			(acc["componentType"].get<int>() == TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT) ? 2
			: 4;
		const std::string type = acc["type"].get<std::string>();
		const size_t comps = (type == "SCALAR") ? 1 : (type == "VEC2") ? 2 : 3;
		const size_t need = acc["count"].get<size_t>() * comps * compSize;
		const size_t off = acc.value ("byteOffset", (size_t)0);
		EXPECT_LE(off + need, j["bufferViews"][vi]["byteLength"].get<size_t>())
			<< "accessor deborde de sa vue";
	}

	// Chaque primitive designe des accessors et un materiau existants.
	ASSERT_TRUE(j.contains ("meshes"));
	for (const json& prim : j["meshes"][0]["primitives"]) {
		EXPECT_LT(prim["indices"].get<size_t>(), nAcc);
		EXPECT_LT(prim["material"].get<size_t>(), nMat)
			<< "un materiau OMIS renverrait au defaut du lecteur, qui est metallique";
		for (auto it = prim["attributes"].begin (); it != prim["attributes"].end (); ++it)
			EXPECT_LT(it.value ().get<size_t>(), nAcc) << "attribut " << it.key ();
	}

	// Le noeud porte la conversion d'unite et d'orientation.
	ASSERT_TRUE(j.contains ("nodes"));
	const json& node = j["nodes"][0];
	ASSERT_TRUE(node.contains ("scale"));
	EXPECT_NEAR(node["scale"][0].get<double>(), 0.001, 1e-9) << "millimetres -> metres";
	ASSERT_TRUE(node.contains ("rotation"));
	EXPECT_NEAR(node["rotation"][0].get<double>(), -std::sqrt (0.5), 1e-6)
		<< "-90 degres autour de X : notre Z-up vers le Y-up de glTF";
	EXPECT_NEAR(node["rotation"][3].get<double>(), std::sqrt (0.5), 1e-6);
}

// ---------------------------------------------------------------------------
//  3. Les comptes : une primitive par plage, un materiau par materiau
// ---------------------------------------------------------------------------

TEST(TEST_cgmesh_io_gltf, one_primitive_per_material_range)
{
	// Mono, bi, puis un maillage dont une partie des faces n'a AUCUN materiau.
	struct Case { unsigned int nMat; bool leaveSomeFacesUnassigned; };
	const Case cases[] = { { 1, false }, { 2, false }, { 2, true } };

	for (const Case& c : cases)
	{
		Mesh m = makeTriangles (6);
		std::vector<unsigned int> ids;
		for (unsigned int i = 0; i < c.nMat; ++i)
			ids.push_back (m.Material_Add (
				new MaterialColor ((unsigned char)(30 + 60 * i), 90, 120)));
		for (unsigned int f = 0; f < m.GetNFaces (); ++f) {
			if (c.leaveSomeFacesUnassigned && (f % 3) == 0)
				continue;                       // reste a MATERIAL_NONE
			m.SetFaceMaterialId (f, ids[f % c.nMat]);
		}

		const Mesh::PolygonRenderData rd = m.BuildPolygonRenderData (false);
		const GlbChunks chunks = splitGlb (MeshIO::export_glb_bytes (m));
		ASSERT_TRUE(chunks.ok);
		const json j = json::parse (chunks.json);

		EXPECT_EQ(j["meshes"][0]["primitives"].size (), rd.materialRanges.size ())
			<< "une primitive par plage de materiau";

		// Un materiau glTF par materiau du maillage, PLUS le gris de
		// remplacement quand une plage MATERIAL_NONE existe.
		bool hasNoneRange = false;
		for (const Mesh::MaterialRange& r : rd.materialRanges)
			if (r.materialId >= m.GetNMaterials ()) hasNoneRange = true;
		EXPECT_EQ(j["materials"].size (), m.GetNMaterials () + (hasNoneRange ? 1u : 0u))
			<< "materiaux du maillage" << (hasNoneRange ? " + le gris de remplacement" : "");

		// Chaque primitive relit la BONNE tranche d'indices.
		for (size_t k = 0; k < rd.materialRanges.size (); ++k) {
			const json& acc = j["accessors"][j["meshes"][0]["primitives"][k]["indices"].get<size_t>()];
			EXPECT_EQ(acc["count"].get<unsigned int>(), rd.materialRanges[k].count);
			const size_t compSize =
				(acc["componentType"].get<int>() == TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT) ? 2 : 4;
			EXPECT_EQ(acc.value ("byteOffset", (size_t)0),
				  (size_t)rd.materialRanges[k].offset * compSize);
		}

		// Tous les materiaux sortent en NON metallique et double face.
		for (const json& mat : j["materials"]) {
			EXPECT_EQ(mat["pbrMetallicRoughness"]["metallicFactor"].get<double>(), 0.0)
				<< "le defaut glTF est 1.0, et rend NOIR sans carte d'environnement";
			EXPECT_TRUE(mat.value ("doubleSided", false));
		}
	}
}

// ---------------------------------------------------------------------------
//  4. La couleur : sRGB -> lineaire
// ---------------------------------------------------------------------------
//
// Le detecteur qui justifie ce fichier. baseColorFactor est LINEAIRE ; la couleur
// source est en sRGB. Sans conversion, l'ecart est de 0,21 sur un canal a 0,5 --
// tres visible, et pourtant silencieux : rien dans le fichier ne le signale.

TEST(TEST_cgmesh_io_gltf, base_color_factor_is_the_srgb_colour_linearised)
{
	Mesh m = makeTriangles (2);
	// 128,64,192 : trois canaux de part et d'autre du seuil 0,04045, donc les
	// DEUX branches de la courbe sont eprouvees par la meme mesure.
	m.ApplyMaterial (m.Material_Add (new MaterialColor (128, 64, 192, 255)));

	const GlbChunks chunks = splitGlb (MeshIO::export_glb_bytes (m));
	ASSERT_TRUE(chunks.ok);
	const json j = json::parse (chunks.json);
	ASSERT_EQ(j["materials"].size (), 1u);

	const json& f = j["materials"][0]["pbrMetallicRoughness"]["baseColorFactor"];
	ASSERT_EQ(f.size (), 4u) << "baseColorFactor porte l'alpha, donc QUATRE composantes";

	const double src[3] = { 128. / 255., 64. / 255., 192. / 255. };
	for (int k = 0; k < 3; ++k)
		EXPECT_NEAR(f[k].get<double>(), srgbToLinearRef (src[k]), 1e-3)
			<< "canal " << k << " : baseColorFactor est LINEAIRE, MaterialColor est en sRGB";

	// L'alpha n'est pas un signal lumineux : il ne se linearise pas.
	EXPECT_NEAR(f[3].get<double>(), 1.0, 1e-6);
	EXPECT_EQ(j["materials"][0].value ("alphaMode", std::string ("OPAQUE")), "OPAQUE")
		<< "ne pas armer la transparence sans raison";
}

TEST(TEST_cgmesh_io_gltf, a_translucent_material_arms_blend_and_carries_its_alpha)
{
	Mesh m = makeTriangles (2);
	m.ApplyMaterial (m.Material_Add (new MaterialColor (255, 255, 255, 128)));

	const GlbChunks chunks = splitGlb (MeshIO::export_glb_bytes (m));
	ASSERT_TRUE(chunks.ok);
	const json j = json::parse (chunks.json);
	EXPECT_NEAR(j["materials"][0]["pbrMetallicRoughness"]["baseColorFactor"][3].get<double>(),
		    128. / 255., 1e-6);
	EXPECT_EQ(j["materials"][0]["alphaMode"].get<std::string>(), "BLEND");
}

// ---------------------------------------------------------------------------
//  5. Les bornes de POSITION
// ---------------------------------------------------------------------------

TEST(TEST_cgmesh_io_gltf, position_accessor_declares_the_bounding_box)
{
	Mesh m = makeTriangles (5);
	m.ApplyMaterial (m.Material_Add (new MaterialColor (10, 10, 10)));

	const Mesh::PolygonRenderData rd = m.BuildPolygonRenderData (false);
	ASSERT_FALSE(rd.positions.empty ());
	float lo[3] = { rd.positions[0], rd.positions[1], rd.positions[2] };
	float hi[3] = { lo[0], lo[1], lo[2] };
	for (size_t i = 0; i + 2 < rd.positions.size (); i += 3)
		for (int k = 0; k < 3; ++k) {
			lo[k] = std::min (lo[k], rd.positions[i + (size_t)k]);
			hi[k] = std::max (hi[k], rd.positions[i + (size_t)k]);
		}

	const GlbChunks chunks = splitGlb (MeshIO::export_glb_bytes (m));
	ASSERT_TRUE(chunks.ok);
	const json j = json::parse (chunks.json);

	const size_t posAcc = j["meshes"][0]["primitives"][0]["attributes"]["POSITION"].get<size_t>();
	const json& acc = j["accessors"][posAcc];
	ASSERT_TRUE(acc.contains ("min")) << "min et max sont EXIGES sur POSITION";
	ASSERT_TRUE(acc.contains ("max"));
	EXPECT_EQ(acc["count"].get<size_t>(), rd.positions.size () / 3);
	for (int k = 0; k < 3; ++k) {
		EXPECT_NEAR(acc["min"][k].get<double>(), lo[k], 1e-5);
		EXPECT_NEAR(acc["max"][k].get<double>(), hi[k], 1e-5);
	}
}

// ---------------------------------------------------------------------------
//  COLOR_0 : present seulement si le maillage est PEINT
// ---------------------------------------------------------------------------

TEST(TEST_cgmesh_io_gltf, color0_is_absent_from_an_unpainted_mesh)
{
	Mesh m = makeTriangles (3);
	m.ApplyMaterial (m.Material_Add (new MaterialColor (200, 100, 50)));

	const GlbChunks chunks = splitGlb (MeshIO::export_glb_bytes (m));
	ASSERT_TRUE(chunks.ok);
	const json j = json::parse (chunks.json);
	for (const json& prim : j["meshes"][0]["primitives"])
		EXPECT_EQ(prim["attributes"].count ("COLOR_0"), 0u)
			<< "le gris 0,5 de Mesh::InitVertices assombrirait baseColorFactor de moitie";
}

TEST(TEST_cgmesh_io_gltf, color0_is_emitted_when_the_mesh_really_is_painted)
{
	Mesh m = makeTriangles (3);
	m.ApplyMaterial (m.Material_Add (new MaterialColor (200, 100, 50)));
	for (unsigned int v = 0; v < m.GetNVertices (); ++v)
		m.SetVertexColor (v, 1.f, 0.f, 0.25f);

	const GlbChunks chunks = splitGlb (MeshIO::export_glb_bytes (m));
	ASSERT_TRUE(chunks.ok);
	const json j = json::parse (chunks.json);
	for (const json& prim : j["meshes"][0]["primitives"])
		EXPECT_EQ(prim["attributes"].count ("COLOR_0"), 1u);
}

// ---------------------------------------------------------------------------
//  Relecture par tinygltf -- oracle de COHERENCE, pas de conformite
// ---------------------------------------------------------------------------

TEST(TEST_cgmesh_io_gltf, the_written_glb_reloads_with_the_same_geometry)
{
	Mesh m = makeTriangles (7);
	const unsigned int a = m.Material_Add (new MaterialColor (250, 10, 10));
	const unsigned int b = m.Material_Add (new MaterialColor (10, 10, 250));
	for (unsigned int f = 0; f < m.GetNFaces (); ++f)
		m.SetFaceMaterialId (f, (f % 2) ? b : a);

	const std::string glb = MeshIO::export_glb_bytes (m);
	ASSERT_FALSE(glb.empty ());
	const Mesh::PolygonRenderData rd = m.BuildPolygonRenderData (false);

	tinygltf::Model model;
	tinygltf::TinyGLTF loader;
	std::string err, warn;
	ASSERT_TRUE(loader.LoadBinaryFromMemory (&model, &err, &warn,
						 (const unsigned char*)glb.data (),
						 (unsigned int)glb.size ()))
		<< err;
	EXPECT_TRUE(err.empty ()) << err;
	ASSERT_EQ(model.meshes.size (), 1u);
	EXPECT_EQ(model.meshes[0].primitives.size (), rd.materialRanges.size ());

	const int posAcc = model.meshes[0].primitives[0].attributes.at ("POSITION");
	EXPECT_EQ(model.accessors[(size_t)posAcc].count, rd.positions.size () / 3);

	size_t totalIndices = 0;
	for (const tinygltf::Primitive& p : model.meshes[0].primitives)
		totalIndices += model.accessors[(size_t)p.indices].count;
	EXPECT_EQ(totalIndices, rd.indices.size ()) << "aucun triangle perdu ni double";
}

// ---------------------------------------------------------------------------
//  Le cas de charge : le Tigre, 39 materiaux
// ---------------------------------------------------------------------------
//
// Meme chaine que l'export OBJ colore (tu_cgmesh_io_obj_materials.cpp) : le sujet
// est le trajet des couleurs du document jusqu'aux octets, pas un maillage de
// laboratoire.

namespace {

using namespace cggraph;
using namespace cggraph_nodes;

std::shared_ptr<const Mesh> buildTiger ()
{
	Graph graph;
	const NodeId file  = graph.AddNode (MakeNode ("file.ref"));
	const NodeId svg   = graph.AddNode (MakeNode ("svg.extrude.colored"));
	const NodeId color = graph.AddNode (MakeNode ("mesh.color"));
	static_cast<FileRefNode*> (graph.FindNode (file))
		->SetPath ("./test/data/svg/Ghostscript_Tiger.svg");
	graph.Connect (file, 0, svg, 0);
	graph.Connect (svg, 0, color, 0);
	graph.FindNode (svg)->GetParams ().SetBool ("useSvgColors", true);

	Evaluator evaluator (graph);
	EvalContext ctx;
	ValueList outputs;
	if (!evaluator.Evaluate (color, outputs, ctx).IsOk () || outputs.empty ())
		return nullptr;
	return outputs[0].Share<Mesh> (Types ().mesh);
}

} // namespace

TEST(TEST_cgmesh_io_gltf, the_tiger_exports_every_material_as_its_own_primitive)
{
	std::shared_ptr<const Mesh> mesh = buildTiger ();
	ASSERT_NE(mesh, nullptr);
	ASSERT_GE(mesh->GetNMaterials (), 30u) << "le document doit porter sa palette";

	const std::string glb = MeshIO::export_glb_bytes (*mesh);
	ASSERT_FALSE(glb.empty ());

	const GlbChunks chunks = splitGlb (glb);
	ASSERT_TRUE(chunks.ok) << "conteneur du Tigre illisible";

	const json j = json::parse (chunks.json);
	const Mesh::PolygonRenderData rd = mesh->BuildPolygonRenderData (false);
	EXPECT_EQ(j["meshes"][0]["primitives"].size (), rd.materialRanges.size ());
	EXPECT_GE(j["meshes"][0]["primitives"].size (), 30u);

	// 74 296 sommets de rendu : UNSIGNED_SHORT ne suffit plus.
	const size_t posAcc = j["meshes"][0]["primitives"][0]["attributes"]["POSITION"].get<size_t>();
	EXPECT_EQ(j["accessors"][posAcc]["count"].get<size_t>(), rd.positions.size () / 3);
	if (rd.positions.size () / 3 > 65535) {
		const size_t idxAcc = j["meshes"][0]["primitives"][0]["indices"].get<size_t>();
		EXPECT_EQ(j["accessors"][idxAcc]["componentType"].get<int>(),
			  TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT)
			<< "au-dela de 65535 sommets, USHORT ne designe plus tout le tampon";
	}

	// Des couleurs DISTINCTES : trente fois la meme passerait tous les tests
	// mecaniques ci-dessus.
	// baseColorFactor ABSENT vaut [1,1,1,1] : le serialiseur omet la valeur par
	// defaut, et un blanc omis reste un blanc. Le comparer a la chaine "null"
	// confondrait tous les blancs avec une absence de couleur.
	std::set<std::string> factors;
	for (const json& mat : j["materials"]) {
		const json& pbr = mat["pbrMetallicRoughness"];
		factors.insert (pbr.contains ("baseColorFactor")
				? pbr["baseColorFactor"].dump ()
				: std::string ("[1.0,1.0,1.0,1.0]"));
	}
	EXPECT_GE(factors.size (), 30u) << "la palette doit traverser jusqu'au fichier";

	// Ecrit sur disque : c'est ce fichier que la sonde three.js et Blender
	// ouvrent.
	EXPECT_EQ(MeshIO::export_glb (*mesh, "./tu_tiger.glb"), 0);
}

// ===========================================================================
//  L'IMPORT : la hierarchie de noeuds, et l'aller-retour
// ===========================================================================
//
// Ces deux tests couvrent un trou : rien n'exercait VMeshesIO::load sur un glTF.
// L'import lisait model.meshes en ignorant model.nodes, donc toute matrice de
// scene -- une omission qu'aucun oracle d'ECRITURE ne pouvait voir, puisque
// l'ecrivain, lui, ecrit bien son noeud.
//
// Le premier test est la propriete que le defaut violait : ecrire puis relire
// doit redonner le maillage de depart. Le second l'ancre sur un fichier reel,
// dont le noeud racine porte une echelle -- sans quoi le premier passerait meme
// si la conversion d'unite et la conversion d'axe s'annulaient par erreur entre
// elles.

#include "../src/cgmesh/tangents.h"
#include "../src/cgmesh/vmeshes.h"
#include "../src/cgmesh/vmeshes_io.h"

TEST(TEST_cgmesh_io_gltf, a_glb_round_trip_gives_back_the_same_coordinates)
{
	Mesh m = makeTriangles (3);
	ASSERT_EQ(MeshIO::export_glb (m, "./tu_gltf_roundtrip.glb"), 0);

	VMeshes vm;
	ASSERT_TRUE(VMeshesIO::load (vm, "./tu_gltf_roundtrip.glb"));
	ASSERT_EQ(vm.GetNMeshes (), 1u);

	const Mesh* back = vm.GetMeshes ()[0];
	ASSERT_NE(back, nullptr);
	ASSERT_EQ(back->GetNVertices (), m.GetNVertices ());

	// L'ecrivain met le maillage en metres et en Y-up sur son noeud ; le lecteur
	// doit defaire exactement cela. La tolerance couvre le seul aller-retour de
	// 0,001 et de 1000 en double, pas une erreur de repere : une rotation oubliee
	// deplacerait les sommets de plusieurs millimetres.
	const std::vector<float>& src = m.GetVertices ();
	const std::vector<float>& dst = back->GetVertices ();
	ASSERT_EQ(src.size (), dst.size ());
	for (size_t i = 0; i < src.size (); ++i)
		EXPECT_NEAR(dst[i], src[i], 1e-3f) << "composante " << i;
}

TEST(TEST_cgmesh_io_gltf, the_root_node_scale_of_a_real_file_is_honoured)
{
	// Duck.glb (Khronos) : son noeud racine porte une echelle uniforme de 0,01,
	// et le maillage est un enfant de ce noeud. Ignoree, elle faisait arriver le
	// canard 100 fois trop grand -- et couche, faute de conversion Y-up -> Z-up.
	VMeshes vm;
	ASSERT_TRUE(VMeshesIO::load (vm, "./test/data/Duck.glb"));
	ASSERT_GE(vm.GetNMeshes (), 1u);

	BoundingBox bbox;
	for (Mesh* mesh : vm.GetMeshes ())
	{
		ASSERT_NE(mesh, nullptr);
		mesh->computebbox ();
		bbox.AddBoundingBox (mesh->bbox ());
	}
	float mn[3], mx[3];
	bbox.GetMinMax (mn, mx);

	// Coordonnees brutes du fichier : X -69,30..96,18  Y 9,93..163,97
	//                                 Z -61,33..53,93
	// Attendu = brut x 0,01 (noeud) x 1000 (metre -> millimetre), puis
	// (x,y,z) -> (x,-z,y) pour passer en Z-up.
	EXPECT_NEAR(mn[0], -692.985f, 0.5f);
	EXPECT_NEAR(mx[0],  961.799f, 0.5f);
	EXPECT_NEAR(mn[1], -539.252f, 0.5f);
	EXPECT_NEAR(mx[1],  613.282f, 0.5f);
	EXPECT_NEAR(mn[2],   99.294f, 0.5f);
	EXPECT_NEAR(mx[2], 1639.700f, 0.5f);

	// La consequence qui se voit a l'ecran, et qui a motive le correctif : le
	// canard ne traverse plus le plan Z = 0 de la base de coupe. C'est la seule
	// propriete d'orientation qu'on puisse affirmer ici -- ce canard est plus
	// LARGE que haut (1655 mm en X contre 1540 en Z), donc « la plus grande
	// dimension est la hauteur » serait faux.
}

// ---------------------------------------------------------------------------
//  Images deja encodees
// ---------------------------------------------------------------------------

TEST(TEST_cgmesh_io_gltf, encoded_images_are_embedded_as_they_are)
{
	const Mesh m = encodedMesh ({shared (smallPng ()), shared (jpegHeader ())});
	const GlbChunks c = splitGlb (MeshIO::export_glb_bytes (m));
	ASSERT_TRUE(c.ok);
	const json j = json::parse (c.json);

	ASSERT_EQ(j["images"].size (), 2u);
	EXPECT_EQ(j["images"][0]["mimeType"], "image/png");
	EXPECT_EQ(j["images"][1]["mimeType"], "image/jpeg");
	EXPECT_EQ(j["images"][0]["name"], "m0-image");
	EXPECT_TRUE(imageBytes (c, j, 0) == smallPng ());
	EXPECT_TRUE(imageBytes (c, j, 1) == jpegHeader ());
	for (const json& image : j["images"]) {
		EXPECT_FALSE(image.contains ("uri"));
		const json& view = j["bufferViews"].at (image["bufferView"].get<size_t> ());
		EXPECT_FALSE(view.contains ("target"));
		EXPECT_EQ(view.value ("byteOffset", 0u) % 4, 0u);
	}

	// Un seul echantillonneur : repetition, lineaire, mipmaps.
	ASSERT_EQ(j["samplers"].size (), 1u);
	EXPECT_EQ(j["samplers"][0]["wrapS"], 10497);
	EXPECT_EQ(j["samplers"][0]["wrapT"], 10497);
	EXPECT_EQ(j["samplers"][0]["magFilter"], 9729);
	EXPECT_EQ(j["samplers"][0]["minFilter"], 9987);

	ASSERT_EQ(j["materials"].size (), 2u);
	ASSERT_EQ(j["textures"].size (), 2u);
	for (size_t i = 0; i < 2; ++i) {
		const json& pbr = j["materials"][i]["pbrMetallicRoughness"];
		const json& texture = j["textures"].at (pbr["baseColorTexture"]["index"].get<size_t> ());
		EXPECT_EQ(texture["source"].get<size_t> (), i);
		EXPECT_EQ(texture["sampler"], 0);
		EXPECT_EQ(pbr["baseColorTexture"].value ("texCoord", 0), 0);
		// Facteur blanc : ecrit, ou absent, sa valeur par defaut dans la norme.
		EXPECT_EQ(pbr.value ("baseColorFactor", json::array ({1.0, 1.0, 1.0, 1.0})), json::array ({1.0, 1.0, 1.0, 1.0}));
		EXPECT_EQ(pbr["metallicFactor"], 0.0);
		EXPECT_NEAR(pbr["roughnessFactor"].get<double> (), 0.6, 1e-6);
	}
	for (const json& p : j["meshes"][0]["primitives"])
		EXPECT_TRUE(p["attributes"].contains ("TEXCOORD_0"));
}

TEST(TEST_cgmesh_io_gltf, the_same_encoded_image_is_embedded_once)
{
	const auto png = shared (smallPng ());
	// Partagee par les deux premiers materiaux, egale a l'octet pour le troisieme.
	const Mesh m = encodedMesh ({png, png, shared (smallPng ()), shared (jpegHeader ())});
	const GlbChunks c = splitGlb (MeshIO::export_glb_bytes (m));
	ASSERT_TRUE(c.ok);
	const json j = json::parse (c.json);
	ASSERT_EQ(j["images"].size (), 2u);
	ASSERT_EQ(j["materials"].size (), 4u);
	const int expected[] = {0, 0, 0, 1};
	for (size_t i = 0; i < 4; ++i) {
		const size_t texture = j["materials"][i]["pbrMetallicRoughness"]["baseColorTexture"]["index"];
		EXPECT_EQ(j["textures"].at (texture)["source"], expected[i]) << i;
	}
}

// Le materiau sort alors sans sa texture ; les autres gardent la leur.
TEST(TEST_cgmesh_io_gltf, bytes_neither_png_nor_jpeg_are_not_embedded)
{
	const std::string png = smallPng ();
	for (const std::string& bytes : {std::string (), std::string ("BM not an image"), png.substr (0, 8), png.substr (0, 20), png.substr (1)})
	{
		SCOPED_TRACE(bytes.size ());
		EXPECT_EQ(cgpbr::encodedImageMimeType (bytes), nullptr);
		const GlbChunks c = splitGlb (MeshIO::export_glb_bytes (encodedMesh ({shared (png), shared (bytes)})));
		ASSERT_TRUE(c.ok);
		const json j = json::parse (c.json);
		ASSERT_EQ(j["images"].size (), 1u);
		EXPECT_TRUE(imageBytes (c, j, 0) == png);
		EXPECT_TRUE(j["materials"][0]["pbrMetallicRoughness"].contains ("baseColorTexture"));
		EXPECT_FALSE(j["materials"][1]["pbrMetallicRoughness"].contains ("baseColorTexture"));
	}
}

TEST(TEST_cgmesh_io_gltf, a_mesh_without_the_designated_uv_set_keeps_its_factors_only)
{
	// Sans UV : memes octets que le meme materiau sans image.
	const Mesh with = encodedMesh ({shared (smallPng ())}, false);
	Mesh without = makeTriangles (1);
	auto plain = encodedMaterial ("m0", nullptr);
	without.Material_Add (plain.release ());
	without.FaceAt (0)->SetMaterialId (0);
	const std::string glb = MeshIO::export_glb_bytes (with);
	EXPECT_TRUE(glb == MeshIO::export_glb_bytes (without));
	EXPECT_FALSE(json::parse (splitGlb (glb).json).contains ("images"));

	// Le jeu 1, quand le maillage n'a que le jeu 0, et un jeu qui n'existe pas.
	for (const std::uint8_t uvSet : {std::uint8_t (1), std::uint8_t (2)})
	{
		SCOPED_TRACE ("jeu " + std::to_string (uvSet));
		Mesh second = encodedMesh ({shared (smallPng ())});
		auto mat = encodedMaterial ("second", shared (smallPng ()));
		cgpbr::TextureRef map = mat->GetMap (cgpbr::MapSlot::base_color);
		map.uvSet = uvSet;
		mat->SetMap (cgpbr::MapSlot::base_color, map);
		second.FaceAt (0)->SetMaterialId (second.Material_Add (mat.release ()));
		const json j = json::parse (splitGlb (MeshIO::export_glb_bytes (second)).json);
		EXPECT_TRUE(j["materials"][0]["pbrMetallicRoughness"].contains ("baseColorTexture"));
		EXPECT_FALSE(j["materials"][1]["pbrMetallicRoughness"].contains ("baseColorTexture"));
	}
}

// ---------------------------------------------------------------------------
//  Cartes de normales
// ---------------------------------------------------------------------------

namespace {

std::shared_ptr<Img> bluishImage ()
{
	auto image = std::make_shared<Img> (3, 2);
	for (int p = 0; p < 6; ++p) {
		const unsigned char rgba[4] = {(unsigned char)(120 + p), (unsigned char)(130 - p), 250, 255};
		std::copy (rgba, rgba + 4, image->data () + 4 * p);
	}
	return image;
}

// Pose la carte sur le materiau `i`.
void setNormalMap (Mesh& m, unsigned int i, cgpbr::TextureRef map, float scale = 1.f)
{
	auto* pbr = dynamic_cast<MaterialPbr*> (m.GetMaterial (i));
	map.colorSpace = cgpbr::ColorSpace::linear;
	pbr->SetMap (cgpbr::MapSlot::normal, std::move (map));
	pbr->EditFactors ().normalScale = scale;
}

cgpbr::TextureRef normalRef (std::shared_ptr<Img> image, std::shared_ptr<const std::string> encoded, std::uint8_t uvSet = 0)
{
	cgpbr::TextureRef map;
	map.name = "relief";
	map.image = std::move (image);
	map.encoded = std::move (encoded);
	map.uvSet = uvSet;
	return map;
}

} // namespace

TEST(TEST_cgmesh_io_gltf, a_normal_map_is_written_with_its_scale_and_shares_equal_images)
{
	const auto png = shared (smallPng ());
	Mesh m = encodedMesh ({png, nullptr, nullptr});
	setNormalMap (m, 0, normalRef (nullptr, shared (smallPng ())), 0.25f);   // egale a la couleur
	setNormalMap (m, 1, normalRef (nullptr, shared (jpegHeader ())));
	const GlbChunks c = splitGlb (MeshIO::export_glb_bytes (m));
	ASSERT_TRUE(c.ok);
	const json j = json::parse (c.json);
	ASSERT_EQ(j["images"].size (), 2u);
	EXPECT_TRUE(imageBytes (c, j, 1) == jpegHeader ());
	EXPECT_EQ(j["samplers"].size (), 1u);
	const json& first = j["materials"][0];
	EXPECT_EQ(first["normalTexture"]["index"], first["pbrMetallicRoughness"]["baseColorTexture"]["index"]);
	EXPECT_NEAR(first["normalTexture"]["scale"].get<double> (), 0.25, 1e-6);
	EXPECT_EQ(j["textures"].at (j["materials"][1]["normalTexture"]["index"].get<size_t> ())["source"], 1);
	EXPECT_FALSE(j["materials"][1]["pbrMetallicRoughness"].contains ("baseColorTexture"));
	EXPECT_FALSE(j["materials"][2].contains ("normalTexture"));
}

TEST(TEST_cgmesh_io_gltf, a_decoded_normal_map_is_encoded_once_and_comes_back)
{
#ifndef CG_HAS_ZLIB
	GTEST_SKIP() << "encodeur PNG absent : build sans zlib";
#endif
	Mesh m = encodedMesh ({nullptr, nullptr});
	const auto image = bluishImage ();
	setNormalMap (m, 0, normalRef (image, nullptr));
	setNormalMap (m, 1, normalRef (image, nullptr), 0.5f);
	const json j = json::parse (splitGlb (MeshIO::export_glb_bytes (m)).json);
	ASSERT_EQ(j["images"].size (), 1u);
	EXPECT_EQ(j["images"][0]["mimeType"], "image/png");

	const char* path = "./tu_gltf_normal.glb";
	ASSERT_EQ(MeshIO::export_glb (m, path), 0);
	VMeshes vm;
	const bool ok = VMeshesIO::load (vm, path);
	std::remove (path);
	ASSERT_TRUE(ok);
	const auto* pbr = dynamic_cast<const MaterialPbr*> (vm.GetMeshes ()[0]->GetMaterial (0));
	ASSERT_NE(pbr, nullptr);
	ASSERT_TRUE(pbr->HasMap (cgpbr::MapSlot::normal));
	const cgpbr::TextureRef& back = pbr->GetMap (cgpbr::MapSlot::normal);
	EXPECT_EQ(back.colorSpace, cgpbr::ColorSpace::linear);
	ASSERT_EQ(back.image->width (), 3u);
	ASSERT_EQ(back.image->height (), 2u);
	EXPECT_TRUE(std::equal (image->data (), image->data () + 24, back.image->data ()));
}

TEST(TEST_cgmesh_io_gltf, a_normal_map_designates_its_own_uv_set)
{
#ifndef CG_HAS_ZLIB
	GTEST_SKIP() << "encodeur PNG absent : build sans zlib";
#endif
	Mesh m = encodedMesh ({shared (smallPng ())});
	m.SetTextureCoordinates1 ({0.f, 0.f, 1.f, 0.f, 0.f, 1.f});
	setNormalMap (m, 0, normalRef (bluishImage (), nullptr, 1));
	const json j = json::parse (splitGlb (MeshIO::export_glb_bytes (m)).json);
	const json& mat = j["materials"][0];
	ASSERT_TRUE(mat.contains ("normalTexture"));
	EXPECT_EQ(mat["normalTexture"].value ("texCoord", 0), 1);
	EXPECT_EQ(mat["pbrMetallicRoughness"]["baseColorTexture"].value ("texCoord", 0), 0);
}

TEST(TEST_cgmesh_io_gltf, stale_tangents_are_not_written)
{
	Mesh m = encodedMesh ({shared (smallPng ())});
	m.ComputeNormals ();
	ASSERT_TRUE(generateTangents (m));
	const auto written = [&] {
		const json j = json::parse (splitGlb (MeshIO::export_glb_bytes (m)).json);
		return j["meshes"][0]["primitives"][0]["attributes"].contains ("TANGENT");
	};
	EXPECT_TRUE(written ());
	m.scale_xyz (1.f, 2.f, 3.f);
	EXPECT_EQ(m.GetNTangents (), m.GetNVertices ()) << "le tableau survit a l'edition";
	EXPECT_FALSE(written ());
	ASSERT_TRUE(generateTangents (m));
	EXPECT_TRUE(written ());
}

TEST(TEST_cgmesh_io_gltf, a_normal_map_that_cannot_be_written_leaves_no_trace)
{
	const std::string plain = MeshIO::export_glb_bytes (encodedMesh ({nullptr}));
	Mesh other = encodedMesh ({nullptr});
	setNormalMap (other, 0, normalRef (bluishImage (), nullptr, 1));   // le maillage n'a que le jeu 0
	EXPECT_TRUE(MeshIO::export_glb_bytes (other) == plain);
	Mesh bare = encodedMesh ({nullptr}, false);
	const std::string bareBytes = MeshIO::export_glb_bytes (bare);
	setNormalMap (bare, 0, normalRef (bluishImage (), nullptr));
	EXPECT_TRUE(MeshIO::export_glb_bytes (bare) == bareBytes);

	setNormalMap (other, 0, normalRef (nullptr, shared ("BM")));
	EXPECT_TRUE(MeshIO::export_glb_bytes (other) == plain);
}

TEST(TEST_cgmesh_io_gltf, an_embedded_image_comes_back_through_the_reader)
{
	ASSERT_EQ(MeshIO::export_glb (encodedMesh ({shared (smallPng ())}), "./tu_gltf_image.glb"), 0);
	VMeshes vm;
	ASSERT_TRUE(VMeshesIO::load (vm, "./tu_gltf_image.glb"));
	ASSERT_EQ(vm.GetNMeshes (), 1u);
	const Mesh* back = vm.GetMeshes ()[0];
	ASSERT_EQ(back->GetNMaterials (), 1u);
	const auto* pbr = dynamic_cast<const MaterialPbr*> (back->GetMaterial (0));
	ASSERT_NE(pbr, nullptr);
	ASSERT_TRUE(pbr->HasMap (cgpbr::MapSlot::base_color));
	const Img& image = *pbr->GetMap (cgpbr::MapSlot::base_color).image;
	ASSERT_EQ(image.width (), 2u);
	ASSERT_EQ(image.height (), 2u);
	const std::set<std::vector<int>> expected = {{255, 0, 0}, {0, 255, 0}, {0, 0, 255}, {200, 150, 100}};
	std::set<std::vector<int>> found;
	for (int p = 0; p < 4; ++p)
		found.insert ({image.data ()[4 * p], image.data ()[4 * p + 1], image.data ()[4 * p + 2]});
	EXPECT_EQ(found, expected);
}

// ---------------------------------------------------------------------------
//  Facteur d'echelle
// ---------------------------------------------------------------------------

TEST(TEST_cgmesh_io_gltf, the_scale_factor_only_changes_the_node)
{
	const Mesh m = makeTriangles (3);
	const std::string plain = MeshIO::export_glb_bytes (m);
	ASSERT_FALSE(plain.empty ());
	EXPECT_TRUE(plain == MeshIO::export_glb_bytes (m, 1.0));
	const GlbChunks reference = splitGlb (plain);
	EXPECT_EQ(json::parse (reference.json)["nodes"][0]["scale"], json::array ({0.001, 0.001, 0.001}));

	const GlbChunks scaled = splitGlb (MeshIO::export_glb_bytes (m, 17.8));
	ASSERT_TRUE(scaled.ok);
	EXPECT_TRUE(scaled.bin == reference.bin);
	json a = json::parse (reference.json), b = json::parse (scaled.json);
	for (int k = 0; k < 3; ++k)
		EXPECT_NEAR(b["nodes"][0]["scale"][k].get<double> (), 0.0178, 1e-12);
	a["nodes"][0].erase ("scale");
	b["nodes"][0].erase ("scale");
	EXPECT_EQ(a, b);
}

TEST(TEST_cgmesh_io_gltf, an_invalid_scale_factor_is_refused)
{
	const Mesh m = makeTriangles (1);
	for (const double scale : {0.0, -1.0, std::nan (""), HUGE_VAL, -HUGE_VAL, 5e-324})
	{
		::testing::internal::CaptureStderr ();
		const bool refused = MeshIO::export_glb_bytes (m, scale).empty ();
		const std::string err = ::testing::internal::GetCapturedStderr ();
		EXPECT_TRUE(refused) << scale;
		EXPECT_NE(err.find ("export_glb"), std::string::npos) << scale;
		EXPECT_EQ(MeshIO::export_glb (m, "./tu_gltf_refused_scale.glb", scale), -1) << scale;
	}
}
