// ============================================================================
//  3ds Max R1 et R2 : primitives parametriques Box, Tube, Cylinder et Sphere
// ============================================================================
//
// Le fichier n'en porte que les PARAMETRES ; le maillage est refait ici. Format OBSERVE
// sur des fichiers R1 et R2 (aucune specification publique, aucun code ni SDK Autodesk).
//
// OBJET : reference 0 = ParamBlock (8, 0, 8) :
//   0x0001 = u32 nombre de parametres ; 0x0005 = version (Normal 0, Box et Tube 1, Sphere 2,
//   Cylinder 3), en u32 dans les fichiers R1, en u16 dans les fichiers R2 ;
//   par parametre, 0x0002 { 0x0003 = u32 rang, 0x0004 vide et facultatif, valeur 0x0100 =
//     f32, 0x0101 = i32 ou 0x0104 = u32 booleen }. Sans valeur : parametre anime.
// Une Sphere porte en outre, ou non, un bloc 0x0100 vide.
//
// BOX, 7 parametres : 0 longueur (Y), 1 largeur (X), 2 hauteur (Z), 3 a 5 segments en
//   longueur, largeur et hauteur [H pour cet ordre], 6 coordonnees de texture [H, toujours 0].
//   Origine au centre de la base.
// TUBE, 11 parametres : 0 et 1 rayons, le plus grand etant l'exterieur [H], 2 hauteur,
//   3 cotes, 4 et 5 segments, 6 lissage, 7 tranche, 8 et 9 angles de la tranche,
//   10 coordonnees de texture [H, toujours 0].
// CYLINDER, 10 parametres : 0 rayon, 1 hauteur, 2 segments en hauteur [H, toujours 1],
//   3 segments des bases, 4 cotes, 5 lissage, 6 tranche, 7 et 8 ses angles,
//   9 coordonnees de texture [H, toujours 0]. Origine au centre de la base.
// SPHERE, 7 parametres : 0 rayon, 1 segments, 2 lissage, 3 part retranchee par le bas,
//   4 et 5 toujours 0 [H : ecrasement, base au pivot], 6 coordonnees de texture [H, toujours 0].
//   Origine au centre de la sphere entiere.
//
// MAILLAGE. Ordre des sommets et des faces, ID de materiau et groupes de lissage releves sur
// des primitives deja converties en maillage et restees intactes, et sur les Edit Mesh poses
// sur une primitive, dont les coins 0x2780 redonnent les faces recues.
//   Box : 358 a un segment et de hauteur positive, dans les fichiers des CD8 et CD9 de DeEspona ;
//     a plusieurs, 4 x 3 x 1, 4 x 4 x 1, 1 x 1 x 9 et d'autres. Les rangs sont [H] des qu'il y
//     a plusieurs segments, l'ordre des parametres 3 a 5 l'etant ; la forme n'en depend pas. Une
//     hauteur NEGATIVE garde l'ordre des sommets, descend la boite, echange les deux premiers
//     coins de chaque face et les ID du dessus et du dessous : 30 exemples a un segment ; les
//     23 restees des boites droites ont un volume positif.
//   Tube : 6 exemples convertis, tous de 24 cotes. A 16 cotes, rayon 0 le plus grand, sous un Edit
//     Mesh (YDiscDch et YDiscIzq de YFZRR-L) : coin a coin leurs doubles convertis de YFZRR-VL.
//     Autre nombre de cotes, ou rayon 0 le plus petit : rangs [H].
//   Cylinder : 420 aux bases d'un segment, de 4 a 24 cotes. Hauteur NEGATIVE : les angles
//     tournent dans l'autre sens, ce qui garde les faces dehors ; 7 exemples, dont un aux
//     parametres d'un Cylinder du meme fichier reste parametrique. Bases a deux segments : les
//     coins de 7 Edit Mesh. Au-dela, et avec plusieurs segments en hauteur, rangs [H]. ID :
//     0 partout en R1 ; 1, 2 et 0 en R2 (dessous, cotes, dessus) d'apres les Edit Mesh de f-117,
//     alors que d'autres fichiers R2 gardent des Cylinder convertis a l'ID 0 [H] : signale sous un
//     Multi/Sub-Object, comme l'ID d'une Sphere sans bloc 0x0100.
//   Sphere : l'anneau de rang k est a k tours / segments du pole, jusqu'a l'equateur, ou un
//     dernier anneau s'ajoute meme si le precedent y est deja : ses faces nulles sont gardees.
//     Preuves a 14, 16, 19 et 28 segments. Avec le bloc 0x0100, les anneaux partent de +Y,
//     ID 1 pour le dome et 0 pour la base. Sans lui, de +X et ID 0 [H] : les Sphere converties
//     sont de l'une ou de l'autre sorte, jamais d'un melange.
//   Verification d'ensemble, sur f-117 : les 60 Cylinder et 15 des 21 Sphere sous Edit Mesh
//     rendent, une fois edites, un maillage du meme fichier a 1e-5 pres ; les 6 autres Sphere
//     n'y ont pas de double.
//
// REFUS, faute d'exemple : hauteur nulle, dimension negative autre que la hauteur d'une Box ou
// d'un Cylinder, valeur non finie ou demesuree, Tube a plusieurs segments, tranche, lissage
// retire, coordonnees de texture, parametre anime, Sphere autre que la moitie haute, Sphere sans
// bloc 0x0100 dont le quart de tour ne tombe pas sur un segment. Sous un Edit Mesh, toute
// primitive dont les rangs sont [H].

#include "max_legacy_primitives.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

namespace cgmax {

namespace {

// Bornes de vraisemblance, sans appui dans le format.
constexpr uint32_t kMaxSides = 1000;
constexpr uint32_t kMaxSegments = 1000;
constexpr uint64_t kMaxFaces = 200000;   // d'une primitive
constexpr float kMaxDimension = 1e7f;

constexpr double kPi = 3.14159265358979323846;

constexpr std::array<uint16_t, 7> kBoxTypes {{ kReal, kReal, kReal, kInteger, kInteger, kInteger, kInteger }};
constexpr std::array<uint16_t, 11> kTubeTypes {{ kReal, kReal, kReal, kInteger, kInteger, kInteger, kBoolean, kInteger,
                                                 kReal, kReal, kInteger }};
constexpr std::array<uint16_t, 10> kCylinderTypes {{ kReal, kReal, kInteger, kInteger, kInteger, kBoolean, kInteger,
                                                     kReal, kReal, kInteger }};
constexpr std::array<uint16_t, 7> kSphereTypes {{ kReal, kInteger, kBoolean, kReal, kInteger, kInteger, kInteger }};

bool isBox (const ClassKey& k)  { return k.is (0x10, 0, 0x0010); }
bool isTube (const ClassKey& k) { return k.is (0x7B21, 0, 0x0010); }
bool isCylinder (const ClassKey& k) { return k.is (0x12, 0, 0x0010); }
bool isSphere (const ClassKey& k) { return k.is (0x11, 0, 0x0010); }

} // namespace

bool readParamBlock (const Scene& scene, const Chunk* link, uint8_t wanted, const uint16_t* types, uint32_t count,
                     ParamValues& values, std::string& err)
{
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
	    || (!isLeaf (version, 2) && !isLeaf (version, 4)) || version->data[0] != wanted
	    || std::any_of (version->data + 1, version->data + version->size, [] (uint8_t b) { return b != 0; }))
		return fail (err, "unknown version of the parameters");
	std::array<bool, std::tuple_size<ParamValues>::value> seen {};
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

namespace {

// Les parametres d'une primitive, dans son unique reference.
template <size_t N>
bool readParameters (const Scene& scene, const Chunk& object, uint8_t version, const std::array<uint16_t, N>& types,
                     ParamValues& values, std::string& err)
{
	static_assert (N <= std::tuple_size<ParamValues>::value, "ParamValues trop court");
	return readParamBlock (scene, object.find (0x2034), version, types.data (), (uint32_t)N, values, err);
}

// Version du ParamBlock en u32, propre a R1. A appeler sur des parametres deja lus.
bool isFirstRelease (const Scene& scene, const Chunk& object)
{
	uint32_t index = 0;
	object.find (0x2034)->u32 (0, index);
	return scene.object ((int32_t)index)->find (0x0005)->size == 4;
}

bool isDimension (float v) { return v > 0.f && v <= kMaxDimension; }   // faux pour NaN

bool isSegments (uint32_t n) { return n >= 1 && n <= kMaxSegments; }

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

// Groupes de lissage et ID de materiau d'une face.
struct Zone { uint32_t smoothing, id; };

using Corners = std::array<uint32_t, 4>;

// Deux triangles, dans l'ordre des coins ; `mirrored` : vus de l'autre cote.
void appendQuad (std::vector<uint8_t>& out, const Corners& q, bool mirrored, const Zone& zone)
{
	const size_t first = mirrored ? 1 : 0, second = 1 - first;
	const Corners turned {{ q[2], q[3], q[0], q[1] }};
	for (const Corners& c : { q, turned })
		appendFace (out, {{ c[first], c[second], c[2] }}, zone.smoothing, zone.id);
}

// Grille du dessous, grille du dessus, puis un tour de sommets par niveau intermediaire.
void buildBox (const Primitive& p, OwnedMesh& out)
{
	const uint32_t nx = p.widthSegments, ny = p.lengthSegments, nz = p.heightSegments;
	const uint32_t row = nx + 1, grid = row * (ny + 1);
	const auto point = [&] (uint32_t at, uint32_t level) {
		appendPoint (out.vertices, ((double)(at % row) / nx - 0.5) * p.width, ((double)(at / row) / ny - 0.5) * p.length,
		             (double)p.height * level / nz);
	};
	// Tour du dessous, depuis le coin -X -Y, dans le sens direct vu de +Z.
	std::vector<uint32_t> around;
	for (uint32_t i = 0; i < nx; ++i)
		around.push_back (i);
	for (uint32_t i = 0; i < ny; ++i)
		around.push_back (i * row + nx);
	for (uint32_t i = 0; i < nx; ++i)
		around.push_back (ny * row + nx - i);
	for (uint32_t i = 0; i < ny; ++i)
		around.push_back ((ny - i) * row);
	const uint32_t turn = (uint32_t)around.size ();

	for (const uint32_t level : { 0u, nz })
		for (uint32_t i = 0; i < grid; ++i)
			point (i, level);
	for (uint32_t level = 1; level < nz; ++level)
		for (const uint32_t at : around)
			point (at, level);

	const bool down = p.height < 0.f;
	const auto cap = [&] (bool top) {
		for (uint32_t y = 0; y < ny; ++y)
			for (uint32_t x = 0; x < nx; ++x)
			{
				const uint32_t a = (top ? grid : 0) + y * row + x;
				const Corners quad = top ? Corners {{ a, a + 1, a + row + 1, a + row }} : Corners {{ a, a + row, a + row + 1, a + 1 }};
				appendQuad (out.faces, quad, down, { top ? 4u : 2u, top == down ? 1u : 0u });
			}
	};
	cap (false);
	cap (true);
	const auto side = [&] (uint32_t level, uint32_t i) {
		i %= turn;
		return level == 0 ? around[i] : level == nz ? grid + around[i] : 2 * grid + (level - 1) * turn + i;
	};
	const Zone zones[4] = { { 32, 4 }, { 16, 3 }, { 32, 5 }, { 64, 2 } };
	uint32_t first = 0;
	for (uint32_t s = 0; s < 4; ++s)
	{
		const uint32_t count = s % 2 == 0 ? nx : ny;
		for (uint32_t level = 0; level < nz; ++level)
			for (uint32_t i = first; i < first + count; ++i)
				appendQuad (out.faces, {{ side (level, i), side (level, i + 1), side (level + 1, i + 1), side (level + 1, i) }}, down, zones[s]);
		first += count;
	}
}

void buildTube (const Primitive& p, OwnedMesh& out)
{
	// Par cote, l'anneau d'un angle : exterieur bas, haut, interieur haut, bas. Les angles
	// tournent dans le sens horaire vu de +Z.
	const uint32_t n = p.sides;
	for (uint32_t k = 0; k < n; ++k)
	{
		const double angle = -2.0 * kPi * k / n, x = std::cos (angle), y = std::sin (angle);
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

// Anneau de `n` sommets autour de Z ; `zone` : des faces qui le relient a ce qui precede.
struct Ring { double radius, z; Zone zone; };

// Un pole, des anneaux de `n` sommets, un pole. `start` et `step` : angle du premier sommet et
// d'un cote. `upwards` : les anneaux montent.
void buildRings (uint32_t n, double start, double step, bool upwards, double firstZ, const std::vector<Ring>& rings,
                 double lastZ, const Zone& lastZone, OwnedMesh& out)
{
	appendPoint (out.vertices, 0.0, 0.0, firstZ);
	for (const Ring& r : rings)
		for (uint32_t j = 0; j < n; ++j)
			appendPoint (out.vertices, r.radius * std::cos (start + step * j), r.radius * std::sin (start + step * j), r.z);
	appendPoint (out.vertices, 0.0, 0.0, lastZ);

	const auto face = [&] (uint32_t a, uint32_t b, uint32_t c, const Zone& zone) {
		appendFace (out.faces, {{ a, upwards ? b : c, upwards ? c : b }}, zone.smoothing, zone.id);
	};
	for (uint32_t j = 0; j < n; ++j)
		face (0, 1 + (j + 1) % n, 1 + j, rings.front ().zone);
	uint32_t here = 1;
	for (size_t r = 1; r < rings.size (); ++r, here += n)
		for (uint32_t j = 0; j < n; ++j)
		{
			const uint32_t next = (j + 1) % n;
			face (here + j, here + n + next, here + n + j, rings[r].zone);
			face (here + j, here + next, here + n + next, rings[r].zone);
		}
	for (uint32_t j = 0; j < n; ++j)
		face (here + n, here + j, here + (j + 1) % n, lastZone);
}

void buildCylinder (const Primitive& p, OwnedMesh& out)
{
	const Zone bottom { 1, p.firstRelease ? 0u : 1u }, side { 8, p.firstRelease ? 0u : 2u }, top { 1, 0 };
	const uint32_t caps = p.capSegments, levels = p.heightSegments;
	std::vector<Ring> rings;
	for (uint32_t i = 1; i <= caps; ++i)
		rings.push_back ({ (double)p.outer * i / caps, 0.0, bottom });
	for (uint32_t i = 1; i <= levels; ++i)
		rings.push_back ({ p.outer, (double)p.height * i / levels, side });
	for (uint32_t i = caps - 1; i >= 1; --i)
		rings.push_back ({ (double)p.outer * i / caps, p.height, top });
	// Hauteur negative : angles dans le sens horaire vu de +Z.
	buildRings (p.sides, 0.0, (p.height < 0.f ? -2.0 : 2.0) * kPi / p.sides, true, 0.0, rings, p.height, top, out);
}

// Anneaux d'une demi-sphere : ceux du pole a l'equateur, puis l'equateur.
uint32_t hemisphereRings (uint32_t segments) { return segments / 4 + 1; }

void buildSphere (const Primitive& p, OwnedMesh& out)
{
	const Zone dome { 1, p.quarterTurn ? 1u : 0u }, base { 2, 0 };
	const double step = 2.0 * kPi / p.sides;
	std::vector<Ring> rings;
	for (uint32_t k = 1; k < hemisphereRings (p.sides); ++k)
		if (4 * k < p.sides)
			rings.push_back ({ p.outer * std::sin (step * k), p.outer * std::cos (step * k), dome });
		else
			rings.push_back ({ p.outer, 0.0, dome });
	rings.push_back ({ p.outer, 0.0, dome });
	buildRings (p.sides, p.quarterTurn ? kPi / 2 : 0.0, step, false, p.outer, rings, 0.0, base, out);
}

} // namespace

bool isPrimitive (const ClassKey& k) { return isBox (k) || isTube (k) || isCylinder (k) || isSphere (k); }

const char* Primitive::name () const
{
	switch (kind)
	{
	case PrimitiveKind::box:      return "Box";
	case PrimitiveKind::tube:     return "Tube";
	case PrimitiveKind::cylinder: return "Cylinder";
	case PrimitiveKind::sphere:   break;
	}
	return "Sphere";
}

MeshSize Primitive::size () const
{
	const uint64_t n = sides, x = widthSegments, y = lengthSegments, z = heightSegments;
	MeshSize s;
	if (kind == PrimitiveKind::box)
	{
		s.vertices = 2 * (x + 1) * (y + 1) + 2 * (x + y) * (z - 1);
		s.faces = 4 * (x * y + y * z + z * x);
	}
	else if (kind == PrimitiveKind::tube)
	{
		s.vertices = 4 * n;
		s.faces = 8 * n;
	}
	else
	{
		const uint64_t rings = kind == PrimitiveKind::sphere ? hemisphereRings (sides) : z + 2 * (uint64_t)capSegments - 1;
		s.vertices = 2 + n * rings;
		s.faces = 2 * n * rings;
	}
	return s;
}

namespace {

bool readBox (const Scene& scene, const Chunk& object, Primitive& out, std::string& err)
{
	ParamValues p {};
	if (!onlyKnown (object, { 0x2034 }, err) || !readParameters (scene, object, 1, kBoxTypes, p, err))
		return false;
	out.length = asFloat (p[0]);
	out.width = asFloat (p[1]);
	out.height = asFloat (p[2]);
	if (!isDimension (out.length) || !isDimension (out.width))
		return fail (err, "dimension negative, null or out of range");
	if (!isDimension (std::fabs (out.height)))
		return fail (err, "height null or out of range");
	if (!isSegments (p[3]) || !isSegments (p[4]) || !isSegments (p[5]))
		return fail (err, "number of segments out of range");
	if (p[6] != 0)
		return fail (err, "generated mapping coordinates");
	out.lengthSegments = p[3];
	out.widthSegments = p[4];
	out.heightSegments = p[5];
	out.numbered = p[3] == 1 && p[4] == 1 && p[5] == 1;
	return true;
}

bool readTube (const Scene& scene, const Chunk& object, Primitive& out, std::string& err)
{
	ParamValues p {};
	if (!onlyKnown (object, { 0x2034 }, err) || !readParameters (scene, object, 1, kTubeTypes, p, err))
		return false;
	const float a = asFloat (p[0]), b = asFloat (p[1]);
	out.height = asFloat (p[2]);
	if (!isDimension (a) || !isDimension (b) || !isDimension (out.height))
		return fail (err, "dimension negative, null or out of range");
	if (a == b)
		return fail (err, "equal radii");
	if (p[3] < 3 || p[3] > kMaxSides)
		return fail (err, "number of sides out of range");
	if (p[4] != 1 || p[5] != 1)
		return fail (err, "several segments");
	if (p[6] != 1)
		return fail (err, "smoothing removed");
	if (p[7] != 0 || asFloat (p[8]) != 0.f || asFloat (p[9]) != 0.f)
		return fail (err, "slice");
	if (p[10] != 0)
		return fail (err, "generated mapping coordinates");
	out.outer = std::max (a, b);
	out.inner = std::min (a, b);
	out.sides = p[3];
	out.numbered = a > b && (p[3] == 16 || p[3] == 24);
	return true;
}

bool readCylinder (const Scene& scene, const Chunk& object, Primitive& out, std::string& err)
{
	ParamValues p {};
	if (!onlyKnown (object, { 0x2034 }, err) || !readParameters (scene, object, 3, kCylinderTypes, p, err))
		return false;
	out.outer = asFloat (p[0]);
	out.height = asFloat (p[1]);
	if (!isDimension (out.outer))
		return fail (err, "radius negative, null or out of range");
	if (!isDimension (std::fabs (out.height)))
		return fail (err, "height null or out of range");
	if (!isSegments (p[2]) || !isSegments (p[3]))
		return fail (err, "number of segments out of range");
	if (p[4] < 3 || p[4] > kMaxSides)
		return fail (err, "number of sides out of range");
	if (p[5] != 1)
		return fail (err, "smoothing removed");
	if (p[6] != 0 || asFloat (p[7]) != 0.f || asFloat (p[8]) != 0.f)
		return fail (err, "slice");
	if (p[9] != 0)
		return fail (err, "generated mapping coordinates");
	out.heightSegments = p[2];
	out.capSegments = p[3];
	out.sides = p[4];
	out.firstRelease = isFirstRelease (scene, object);
	out.numbered = p[2] == 1 && p[3] <= 2;
	out.identified = out.firstRelease;
	return true;
}

bool readSphere (const Scene& scene, const Chunk& object, Primitive& out, std::string& err)
{
	ParamValues p {};
	if (!onlyKnown (object, { 0x2034, 0x0100 }, err) || !readParameters (scene, object, 2, kSphereTypes, p, err))
		return false;
	const Chunk* own = object.find (0x0100);
	if (own && !isLeaf (own, 0))
		return fail (err, "invalid block 0x0100");
	out.outer = asFloat (p[0]);
	if (!isDimension (out.outer))
		return fail (err, "radius negative, null or out of range");
	if (p[1] < 4 || p[1] > kMaxSides)
		return fail (err, "number of segments out of range");
	if (p[2] != 1)
		return fail (err, "smoothing removed");
	if (asFloat (p[3]) != 0.5f)
		return fail (err, "not a half sphere");
	if (p[4] != 0 || p[5] != 0)
		return fail (err, "squashed or based at the pivot");
	if (p[6] != 0)
		return fail (err, "generated mapping coordinates");
	// Le depart des anneaux ne change pas la forme si un quart de tour y ramene un sommet.
	if (!own && p[1] % 4 != 0)
		return fail (err, "unknown first angle");
	out.sides = p[1];
	out.quarterTurn = own != nullptr;
	out.numbered = own != nullptr;
	out.identified = own != nullptr;
	return true;
}

} // namespace

bool readPrimitive (const Scene& scene, int32_t index, Primitive& out, std::string& err)
{
	const Chunk* object = scene.object (index);
	const ClassKey* k = object ? scene.classOf ((size_t)index) : nullptr;
	if (!k || !isPrimitive (*k))
		return fail (err, "not a primitive");
	out = Primitive ();
	out.kind = isBox (*k) ? PrimitiveKind::box : isTube (*k) ? PrimitiveKind::tube
		: isCylinder (*k) ? PrimitiveKind::cylinder : PrimitiveKind::sphere;
	const auto read = out.kind == PrimitiveKind::box ? readBox : out.kind == PrimitiveKind::tube ? readTube
		: out.kind == PrimitiveKind::cylinder ? readCylinder : readSphere;
	if (read (scene, *object, out, err) && (out.size ().faces <= kMaxFaces || fail (err, "too many faces")))
		return true;
	return fail (err, std::string (out.name ()) + ": " + err);
}

void buildPrimitive (const Primitive& p, OwnedMesh& out)
{
	const MeshSize size = p.size ();
	out.vertices.reserve (4 + 12 * (size_t)size.vertices);
	out.faces.reserve (4 + 20 * (size_t)size.faces);
	append (out.vertices, (uint32_t)size.vertices);
	append (out.faces, (uint32_t)size.faces);
	switch (p.kind)
	{
	case PrimitiveKind::box:      buildBox (p, out); break;
	case PrimitiveKind::tube:     buildTube (p, out); break;
	case PrimitiveKind::cylinder: buildCylinder (p, out); break;
	case PrimitiveKind::sphere:   buildSphere (p, out); break;
	}
}

} // namespace cgmax
