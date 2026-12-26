// ============================================================================
//  3ds Max R1 et R2 : primitives parametriques Box et Tube
// ============================================================================
//
// Le fichier n'en porte que les PARAMETRES ; le maillage est refait ici. Format OBSERVE
// sur 77 Box et 16 Tube de fichiers R2 (aucune specification publique, aucun code ni SDK
// Autodesk). R1 : aucun exemple, blocs supposes identiques [H].
//
// OBJET : reference 0 = ParamBlock (8, 0, 8) :
//   0x0001 = u32 nombre de parametres ; 0x0005 = version, 1, en u16 ou u32 ;
//   par parametre, 0x0002 { 0x0003 = u32 rang, 0x0004 vide et facultatif, valeur 0x0100 =
//     f32, 0x0101 = i32 ou 0x0104 = u32 booleen }. Sans valeur : parametre anime.
//
// BOX, 7 parametres : 0 longueur (Y), 1 largeur (X), 2 hauteur (Z), 3 a 5 segments,
//   6 coordonnees de texture [H, toujours 0]. Origine au centre de la base.
// TUBE, 11 parametres : 0 et 1 rayons, le plus grand etant l'exterieur [H], 2 hauteur,
//   3 cotes, 4 et 5 segments, 6 lissage, 7 tranche, 8 et 9 angles de la tranche,
//   10 coordonnees de texture [H, toujours 0].
//
// MAILLAGE. Ordre des sommets et des faces, ID de materiau et groupes de lissage releves
// sur des Box et des Tube deja convertis en maillage et restes intacts : 285 Box sur 345
// (les autres ont ete retouchees), 6 Tube a 24 cotes. Autre nombre de cotes [H].
//
// REFUS, faute d'exemple : dimension negative, nulle, non finie ou demesuree, plusieurs
// segments, tranche, lissage retire, coordonnees de texture, parametre anime.

#include "max_legacy_primitives.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

namespace cgmax {

namespace {

// Bornes de vraisemblance, sans appui dans le format.
constexpr uint32_t kMaxSides = 1000;
constexpr float kMaxDimension = 1e7f;

constexpr uint16_t kReal = 0x0100, kInteger = 0x0101, kBoolean = 0x0104;
constexpr std::array<uint16_t, 7> kBoxTypes {{ kReal, kReal, kReal, kInteger, kInteger, kInteger, kInteger }};
constexpr std::array<uint16_t, 11> kTubeTypes {{ kReal, kReal, kReal, kInteger, kInteger, kInteger, kBoolean, kInteger,
                                                 kReal, kReal, kInteger }};

struct BoxFace { std::array<uint32_t, 3> v; uint32_t smoothing, id; };
constexpr std::array<BoxFace, 12> kBoxFaces {{
	{ {{ 0, 2, 3 }}, 2, 1 },  { {{ 3, 1, 0 }}, 2, 1 },  { {{ 4, 5, 7 }}, 4, 0 },  { {{ 7, 6, 4 }}, 4, 0 },
	{ {{ 0, 1, 5 }}, 32, 4 }, { {{ 5, 4, 0 }}, 32, 4 }, { {{ 1, 3, 7 }}, 16, 3 }, { {{ 7, 5, 1 }}, 16, 3 },
	{ {{ 3, 2, 6 }}, 32, 5 }, { {{ 6, 7, 3 }}, 32, 5 }, { {{ 2, 0, 4 }}, 64, 2 }, { {{ 4, 6, 2 }}, 64, 2 } }};

bool isBox (const ClassKey& k)  { return k.is (0x10, 0, 0x0010); }
bool isTube (const ClassKey& k) { return k.is (0x7B21, 0, 0x0010); }

// Les `count` parametres de l'objet, de types `types`, en bits du fichier.
bool readParameters (const Scene& scene, const Chunk& object, const uint16_t* types, uint32_t count,
                     std::array<uint32_t, 11>& values, std::string& err)
{
	if (!onlyKnown (object, { 0x2034 }, err))
		return false;
	const Chunk* link = object.find (0x2034);
	uint32_t index = 0;
	if (!isLeaf (link, 4) || !link->u32 (0, index))
		return fail (err, "missing or invalid references");
	const Chunk* block = scene.object ((int32_t)index);
	const ClassKey* k = block ? scene.classOf (index) : nullptr;
	if (!k || !k->is (8, 0, 8))
		return fail (err, "missing parameters");
	if (block->children.size () != (size_t)count + 2)
		return fail (err, "unexpected number of parameters");
	const Chunk* announced = block->find (0x0001);
	const Chunk* version = block->find (0x0005);
	uint32_t n = 0;
	if (!isLeaf (announced, 4) || !announced->u32 (0, n) || n != count
	    || (!isLeaf (version, 2) && !isLeaf (version, 4)) || version->data[0] != 1
	    || std::any_of (version->data + 1, version->data + version->size, [] (uint8_t b) { return b != 0; }))
		return fail (err, "unknown version of the parameters");
	std::array<bool, 11> seen {};
	for (const Chunk& c : block->children)
	{
		if (c.id == 0x0001 || c.id == 0x0005)
			continue;
		uint32_t rank = 0;
		const Chunk* id = c.id == 0x0002 && c.children.size () <= 3 ? c.find (0x0003) : nullptr;
		if (!isLeaf (id, 4) || !id->u32 (0, rank) || rank >= count || seen[rank])
			return fail (err, "invalid parameter list");
		seen[rank] = true;
		const Chunk* empty = c.find (0x0004);
		const Chunk* value = c.find (types[rank]);
		if (!isLeaf (value, 4) || (empty && !isLeaf (empty, 0)) || c.children.size () != (empty ? 3u : 2u))
			return fail (err, "parameter " + std::to_string (rank) + " animated or of unknown type");
		value->u32 (0, values[rank]);
	}
	return true;
}

bool isDimension (float v) { return v > 0.f && v <= kMaxDimension; }   // faux pour NaN

void appendPoint (std::vector<uint8_t>& out, double x, double y, double z)
{
	for (const double v : { x, y, z })
	{
		const float f = (float)v;
		uint32_t bits;
		std::memcpy (&bits, &f, 4);
		append (out, bits);
	}
}

void appendFace (std::vector<uint8_t>& out, const std::array<uint32_t, 3>& v, uint32_t smoothing, uint32_t id)
{
	append (out, v);
	append (out, smoothing);
	append (out, id << 16);
}

} // namespace

bool isPrimitive (const ClassKey& k) { return isBox (k) || isTube (k); }

MeshSize Primitive::size () const
{
	MeshSize s;
	s.vertices = tube ? 4 * (uint64_t)sides : 8;
	s.faces = tube ? 8 * (uint64_t)sides : kBoxFaces.size ();
	return s;
}

bool readPrimitive (const Scene& scene, int32_t index, Primitive& out, std::string& err)
{
	const Chunk* object = scene.object (index);
	const ClassKey* k = object ? scene.classOf ((size_t)index) : nullptr;
	if (!k || !isPrimitive (*k))
		return fail (err, "not a primitive");
	out.tube = isTube (*k);
	const auto refuse = [&] (const std::string& what) { return fail (err, std::string (out.kind ()) + ": " + what); };

	std::array<uint32_t, 11> p {};
	if (!(out.tube ? readParameters (scene, *object, kTubeTypes.data (), (uint32_t)kTubeTypes.size (), p, err)
	               : readParameters (scene, *object, kBoxTypes.data (), (uint32_t)kBoxTypes.size (), p, err)))
		return refuse (err);

	const float a = asFloat (p[0]), b = asFloat (p[1]);
	out.height = asFloat (p[2]);
	if (!isDimension (a) || !isDimension (b) || !isDimension (out.height))
		return refuse ("dimension negative, null or out of range");
	if (!out.tube)
	{
		if (p[3] != 1 || p[4] != 1 || p[5] != 1)
			return refuse ("several segments");
		if (p[6] != 0)
			return refuse ("generated mapping coordinates");
		out.length = a;
		out.width = b;
		return true;
	}
	if (a == b)
		return refuse ("equal radii");
	if (p[3] < 3 || p[3] > kMaxSides)
		return refuse ("number of sides out of range");
	if (p[4] != 1 || p[5] != 1)
		return refuse ("several segments");
	if (p[6] != 1)
		return refuse ("smoothing removed");
	if (p[7] != 0 || asFloat (p[8]) != 0.f || asFloat (p[9]) != 0.f)
		return refuse ("slice");
	if (p[10] != 0)
		return refuse ("generated mapping coordinates");
	out.outer = std::max (a, b);
	out.inner = std::min (a, b);
	out.sides = p[3];
	return true;
}

void buildPrimitive (const Primitive& p, OwnedMesh& out)
{
	const MeshSize size = p.size ();
	out.vertices.reserve (4 + 12 * (size_t)size.vertices);
	out.faces.reserve (4 + 20 * (size_t)size.faces);
	append (out.vertices, (uint32_t)size.vertices);
	append (out.faces, (uint32_t)size.faces);
	if (!p.tube)
	{
		for (uint32_t i = 0; i < 8; ++i)
			appendPoint (out.vertices, (i & 1 ? 0.5 : -0.5) * p.width, (i & 2 ? 0.5 : -0.5) * p.length, i & 4 ? p.height : 0.0);
		for (const BoxFace& f : kBoxFaces)
			appendFace (out.faces, f.v, f.smoothing, f.id);
		return;
	}
	// Par cote, l'anneau d'un angle : exterieur bas, haut, interieur haut, bas. Les angles
	// tournent dans le sens horaire vu de +Z.
	const uint32_t n = p.sides;
	for (uint32_t k = 0; k < n; ++k)
	{
		const double angle = -2.0 * 3.14159265358979323846 * k / n, x = std::cos (angle), y = std::sin (angle);
		appendPoint (out.vertices, p.outer * x, p.outer * y, 0.0);
		appendPoint (out.vertices, p.outer * x, p.outer * y, p.height);
		appendPoint (out.vertices, p.inner * x, p.inner * y, p.height);
		appendPoint (out.vertices, p.inner * x, p.inner * y, 0.0);
	}
	for (uint32_t k = 0; k < n; ++k)
		for (uint32_t c = 0; c < 4; ++c)
		{
			const uint32_t here = 4 * k, next = 4 * ((k + 1) % n), d = (c + 1) % 4;
			const uint32_t smoothing = c % 2 == 0 ? 2 : 4;   // parois, puis tranches annulaires
			appendFace (out.faces, {{ here + c, next + d, next + c }}, smoothing, 0);
			appendFace (out.faces, {{ here + c, here + d, next + d }}, smoothing, 0);
		}
}

} // namespace cgmax
