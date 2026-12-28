// ============================================================================
//  3ds Max R1 et R2 : transformations, modificateur XForm
// ============================================================================
//
// REPERE et sens des quaternions : voir max_legacy.cpp.
//
// XFORM, format OBSERVE sur 1 725 modificateurs de fichiers R2 (aucune specification
// publique, aucun code ni SDK Autodesk). R1 : aucun exemple, blocs supposes identiques [H].
//   Modificateur : 0x39BF (hasModifierHeader) ; references 0 = Position/Rotation/
//     Scale, 1 = centre, un controleur de position, 2 = vide.
//     0x7230 et 0x7231 = 0 dans le Position/Rotation/Scale, de sens inconnu.
//   Controleurs : valeur constante en 0x2503, 0x2504, 0x2505, comme ceux d'un noeud ;
//     0x2035 = 2, sans reference ; 0x3002 = 0, 0x3003 = 80000000 80000000 et 0x2500 = 0 0 ou
//     80000000 7fffffff, de sens inconnu ; 0x2522 ou 0x2524 = cles d'animation.
//     Position de Bezier ou TCB (une piece, valeur nulle), rotation TCB, lineaire ou lisse
//     (une piece) : meme bloc de valeur constante.
//   Contexte : 0x2511 = boite (min, max) du maillage RECU, dans le repere de l'objet ;
//     0x2513 = drapeaux, 0, 0x100, 0x10000000 ou 0x10000100. Jamais de matrice 0x2510.
//   Tous ces blocs sont presents dans chaque exemple : absents ou differents, ils font
//   ecarter l'objet.
//
// EFFET. Sommet rendu = T . R . (A S At) . sommet recu, autour de l'origine de l'objet.
// Appuis : la boite 0x2511 egale celle du maillage recu sur 705 pieces ; places ainsi,
// les 32 pieces d'un modele tombent sur celles de son niveau de detail inferieur, enregistre
// sans modificateur, et les autres formules essayees les en eloignent. Ordre de T et R : deux
// pieces d'un autre modele, qui ont les deux, tombent a 0,04 pres sur celles d'un niveau
// enregistre sans modificateur, contre plus de 20 dans l'ordre inverse.
//
// ECHELLE NON UNIFORME, OU NEGATIVE. Un miroir est toujours ecrit par trois facteurs negatifs,
// la rotation portant le reste. Appuis : les 53 pieces a echelle non uniforme de trineo, dont 30
// dont l'axe compte, tombent sur les sommets du meme modele enregistre sans modificateur (ecart
// moyen de 5e-5 % de leur taille, contre 0,14 a 2 % pour les autres formules la ou
// l'axe compte) ; sous un autre modificateur, la boite 0x2511 de celui-ci est celle du resultat.
//
// MIROIR ET FACES. Le XForm de 3ds Max deplace les sommets sans toucher a l'enroulement : la
// piece y est donc retournee, et l'auteur la redresse par un modificateur Normal ou un Edit
// Mesh. Une piece que rien n'a redressee l'est a la fin de la pile (max_legacy_edit_mesh.cpp).
//
// REFUS, faute d'exemple : centre non nul, matrice 0x2510, animation, echelle nulle, de signes
// melanges ou demesuree dans un sens ou dans l'autre, quaternion non unitaire, bloc, taille, drapeau ou controleur
// inconnu.

#include "max_legacy_transform.h"
#include "max_legacy_blocks.h"

#include <algorithm>
#include <cmath>

namespace cgmax {

namespace {

// Ecart tolere a la norme 1, rotation et axe d'echelle : ceux des fichiers sont sous 1e-6.
constexpr double kQuaternionTolerance = 1e-3;
// Une echelle dont un facteur est quasi nul devant un autre ne supporte pas le residu de calcul
// qu'est un axe sous kAxisNoise : il ferait passer dans la direction ecrasee une part de l'autre,
// qu'un enfant a l'echelle inverse grossirait d'autant. Seuils choisis ; residus vus : jusqu'a 3e-13.
constexpr double kAxisNoise = 1e-12;
constexpr double kFlatScale = 1e-6;
// Echelles vraisemblables, sans appui dans le format : les fichiers vont de 0,1 a 200 en valeur absolue.
constexpr float kMinScale = 1e-6f, kMaxScale = 1e6f;

Matrix3 multiply (const Matrix3& a, const Matrix3& b)
{
	Matrix3 r {};
	for (size_t i = 0; i < 3; ++i)
		for (size_t j = 0; j < 3; ++j)
			for (size_t k = 0; k < 3; ++k)
				r[i][j] += a[i][k] * b[k][j];
	return r;
}

// Quaternion de Max (x, y, z, w) -> matrice en vecteurs colonnes : formule
// standard appliquee au CONJUGUE. Un quaternion nul donne l'identite.
Matrix3 rotation (const float q[4])
{
	const double n = std::sqrt ((double)q[0] * q[0] + (double)q[1] * q[1] + (double)q[2] * q[2] + (double)q[3] * q[3]);
	if (!(n > 1e-12) || !std::isfinite (n))
		return Transform ().m;
	const double x = -q[0] / n, y = -q[1] / n, z = -q[2] / n, w = q[3] / n;
	return {{ {{ 1 - 2 * (y * y + z * z), 2 * (x * y - z * w),     2 * (x * z + y * w) }},
	          {{ 2 * (x * y + z * w),     1 - 2 * (x * x + z * z), 2 * (y * z - x * w) }},
	          {{ 2 * (x * z - y * w),     2 * (y * z + x * w),     1 - 2 * (x * x + y * y) }} }};
}

bool isUnit (const float q[4])
{
	const double norm = std::sqrt ((double)q[0] * q[0] + (double)q[1] * q[1] + (double)q[2] * q[2] + (double)q[3] * q[3]);
	return std::fabs (norm - 1.0) <= kQuaternionTolerance;
}

bool isPosition (const ClassKey& k) { return k.is (0x2008, 0, 0x900B) || k.is (0x442312, 0, 0x900B); }
bool isRotation (const ClassKey& k) { return k.is (0x442313, 0, 0x900C) || k.is (0x2003, 0, 0x900C) || k.is (0x2009, 0, 0x900C); }
bool isScale (const ClassKey& k)    { return k.is (0x2010, 0, 0x900D); }

// Objet `index` si sa classe convient, nul sinon.
const Chunk* objectOf (const Scene& scene, int32_t index, bool (*accepts) (const ClassKey&))
{
	const Chunk* o = scene.object (index);
	const ClassKey* k = o ? scene.classOf ((size_t)index) : nullptr;
	return k && accepts (*k) ? o : nullptr;
}

// Les trois references d'un objet, -1 pour une vide.
bool threeReferences (const Chunk& o, std::array<int32_t, 3>& refs)
{
	const Chunk* list = o.find (0x2034);
	if (!isLeaf (list, 12))
		return false;
	for (size_t i = 0; i < 3; ++i)
	{
		uint32_t v = 0;
		list->u32 (4 * i, v);
		refs[i] = (int32_t)v;
	}
	return true;
}

// Valeur constante, n flottants finis dans le bloc `id`, d'un controleur non anime.
bool constantValue (const Chunk* controller, uint16_t id, size_t n, const Chunk*& value, std::string& err)
{
	if (!controller)
		return fail (err, "unknown controller");
	for (const uint16_t keys : { (uint16_t)0x2522, (uint16_t)0x2524 })
		if (controller->children.size () <= 8 && controller->find (keys))
			return fail (err, "animated transform");
	if (!onlyKnown (*controller, { 0x2035, id, 0x2500, 0x3002, 0x3003 }, err))
		return false;
	const Chunk* range = controller->find (0x2500);
	for (const uint16_t block : { (uint16_t)0x2035, (uint16_t)0x3002 })
		if (!isWords (controller->find (block), { block == 0x2035 ? 2u : 0u }))
			return fail (err, "missing or unknown block " + hexId (block));
	if (!isWords (controller->find (0x3003), { 0x80000000u, 0x80000000u }))
		return fail (err, "missing or unknown block 0x3003");
	if (!isWords (range, { 0u, 0u }) && !isWords (range, { 0x80000000u, 0x7FFFFFFFu }))
		return fail (err, "missing or unknown block 0x2500");
	value = controller->find (id);
	if (!isLeaf (value, 4 * n))
		return fail (err, "missing or invalid controller value " + hexId (id));
	for (size_t i = 0; i < n; ++i)
	{
		float v = 0;
		value->f32 (4 * i, 1, &v);
		if (!std::isfinite (v))
			return fail (err, "non-finite transform");
	}
	return true;
}

} // namespace

bool isPrs (const ClassKey& k)   { return k.is (0x2005, 0, 0x9008); }
bool isXForm (const ClassKey& k) { return k.is (0x25215824, 0, 0x0810); }

std::array<double, 3> Transform::apply (const std::array<double, 3>& p) const
{
	std::array<double, 3> r;
	for (size_t i = 0; i < 3; ++i)
		r[i] = m[i][0] * p[0] + m[i][1] * p[1] + m[i][2] * p[2] + t[i];
	return r;
}

Transform multiply (const Transform& a, const Transform& b)
{
	Transform r;
	r.m = multiply (a.m, b.m);
	r.t = a.apply (b.t);
	return r;
}

double determinant (const Matrix3& m)
{
	return m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1])
	     - m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0])
	     + m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
}

Transform compose (const Chunk* position, const Chunk* orientation, const Chunk* scale)
{
	float p[3] = { 0, 0, 0 }, q[4] = { 0, 0, 0, 1 }, s[7] = { 1, 1, 1, 0, 0, 0, 1 };
	if (position)
		position->f32 (0, 3, p);
	if (orientation)
		orientation->f32 (0, 4, q);
	if (scale && !scale->f32 (0, 7, s))
		scale->f32 (0, 3, s);

	const auto range = std::minmax ({ std::fabs (s[0]), std::fabs (s[1]), std::fabs (s[2]) });
	const bool noise = range.first < kFlatScale * range.second
		&& std::max ({ std::fabs (s[3]), std::fabs (s[4]), std::fabs (s[5]) }) < kAxisNoise * std::fabs (s[6]);
	const Matrix3 axis = noise ? Transform ().m : rotation (s + 3);
	Matrix3 stretch {};
	for (size_t i = 0; i < 3; ++i)
		for (size_t j = 0; j < 3; ++j)
			for (size_t k = 0; k < 3; ++k)
				stretch[i][j] += axis[i][k] * s[k] * axis[j][k];
	Transform r;
	r.m = multiply (rotation (q), stretch);
	r.t = {{ p[0], p[1], p[2] }};
	return r;
}

bool readXForm (const Scene& scene, const Chunk& modifier, const Chunk& context, XForm& out, std::string& err)
{
	if (!onlyKnown (modifier, { 0x2034, 0x39BF }, err) || !hasModifierHeader (modifier, err)
	    || !onlyKnown (context, { 0x2511, 0x2513 }, err))
		return false;
	const Chunk* box = context.find (0x2511);
	const Chunk* flags = context.find (0x2513);
	uint32_t contextFlags = 0;
	if (!isLeaf (box, 24) || !isLeaf (flags, 4))
		return fail (err, "missing or invalid block 0x2511 or 0x2513");
	flags->u32 (0, contextFlags);
	if (!isOneOf (contextFlags, { 0u, 0x100u, 0x10000000u, 0x10000100u }))
		return fail (err, "unknown flags in block 0x2513");
	box->f32 (0, 6, out.box.data ());

	std::array<int32_t, 3> refs, parts;
	if (!threeReferences (modifier, refs) || refs[2] != -1)
		return fail (err, "missing or invalid references");
	const Chunk* prs = objectOf (scene, refs[0], isPrs);
	if (!prs)
		return fail (err, "unknown controller");
	if (!onlyKnown (*prs, { 0x2034, 0x7230, 0x7231 }, err))
		return false;
	if (!threeReferences (*prs, parts))
		return fail (err, "missing or invalid references");
	for (const uint16_t block : { (uint16_t)0x7230, (uint16_t)0x7231 })
		if (!isWords (prs->find (block), { 0u }))
			return fail (err, "missing or unknown block " + hexId (block));
	const Chunk *centre = nullptr, *position = nullptr, *orientation = nullptr, *scale = nullptr;
	if (!constantValue (objectOf (scene, refs[1], isPosition), 0x2503, 3, centre, err)
	    || !constantValue (objectOf (scene, parts[0], isPosition), 0x2503, 3, position, err)
	    || !constantValue (objectOf (scene, parts[1], isRotation), 0x2504, 4, orientation, err)
	    || !constantValue (objectOf (scene, parts[2], isScale), 0x2505, 7, scale, err))
		return false;

	float c[3], q[4], s[7];
	centre->f32 (0, 3, c);
	orientation->f32 (0, 4, q);
	scale->f32 (0, 7, s);
	if (c[0] != 0.f || c[1] != 0.f || c[2] != 0.f)
		return fail (err, "centre away from the origin of the object");
	if (!isUnit (q))
		return fail (err, "invalid rotation");
	if (!isUnit (s + 3))
		return fail (err, "invalid scale axis");
	if (s[0] == 0.f || s[1] == 0.f || s[2] == 0.f)
		return fail (err, "null scale");
	if ((s[0] < 0.f) != (s[1] < 0.f) || (s[0] < 0.f) != (s[2] < 0.f))
		return fail (err, "scale of mixed signs");
	for (size_t i = 0; i < 3; ++i)
		if (std::fabs (s[i]) < kMinScale || std::fabs (s[i]) > kMaxScale)
			return fail (err, "scale out of range");
	out.transform = compose (position, orientation, scale);
	out.mirrored = s[0] < 0.f;
	return true;
}

} // namespace cgmax
