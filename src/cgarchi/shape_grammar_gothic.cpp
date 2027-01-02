#include <cgarchi/shape_grammar_gothic.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <cgarchi/classical_mesh.h>
#include <cgarchi/gothic_arc.h>
#include <cgarchi/gothic_plate.h>
#include <cgarchi/gothic_support.h>
#include <cgarchi/gothic_tracery.h>
#include <cgarchi/gothic_vault.h>
#include <cgarchi/shape_grammar_roman.h>

#include "mesh.h"

namespace cgarchi::shape_grammar
{

namespace
{

constexpr double kPi = 3.14159265358979323846;
constexpr int    kMinSegments = 16;
constexpr int    kMaxSegments = 4096;

using romanesque::Matter;
using romanesque::Point2;
using romanesque::Point3;

[[noreturn]] void Refuse (const TerminalCall &call, const std::string &motif)
{
	throw std::invalid_argument (call.terminal + " : " + motif);
}

void RequireIdentity (const TerminalCall &call)
{
	if (!std::get<Volume> (call.shape).frame.identity)
		Refuse (call, "placement non admis (pieces construites dans le repere de l'eglise)");
}

bool Given (const TerminalCall &call, const char *key)
{
	return call.named.count (key) != 0;
}

double Value (const TerminalCall &call, const char *key)
{
	const double v = call.named.at (key).values.at (0);
	if (!std::isfinite (v))
		Refuse (call, std::string (key) + " non fini");
	return v;
}

double Positive (const TerminalCall &call, const char *key)
{
	const double v = Value (call, key);
	if (!(v > 0.0))
		Refuse (call, std::string (key) + " = " + std::to_string (v) + " <= 0");
	return v;
}

int Segments (const TerminalCall &call)
{
	const double v = Value (call, "segments");
	if (v < kMinSegments || v > kMaxSegments)
		Refuse (call, "segments = " + std::to_string (v) + " hors de [" + std::to_string (kMinSegments) + ", " + std::to_string (kMaxSegments) + "]");
	return static_cast<int> (v);
}

std::vector<Point2> Points (const TerminalCall &call, const char *key)
{
	const NamedValue &v = call.named.at (key);
	if (v.values.size () != v.h.size ())
		Refuse (call, std::string (key) + " : u et h de longueurs differentes");
	std::vector<Point2> points (v.values.size ());
	for (std::size_t i = 0; i < points.size (); ++i)
		points[i] = {v.values[i], v.h[i]};
	return points;
}

// Un groupe d'arguments facultatifs se donne en entier ou pas du tout.
bool Group (const TerminalCall &call, std::initializer_list<const char *> keys)
{
	std::size_t given = 0;
	for (const char *key : keys)
		given += Given (call, key) ? 1 : 0;
	if (given != 0 && given != keys.size ())
		Refuse (call, std::string ("groupe incomplet : ") + *keys.begin () + " et ses cotes");
	return given != 0;
}

Matter MatterArgument (const TerminalCall &call, std::size_t rank)
{
	const std::string &name = call.positional.at (rank).string;
	const std::optional<Matter> matter = romanesque::MatterNamed (name);
	if (!matter)
		Refuse (call, "matiere \"" + name + "\" inconnue");
	return *matter;
}

// Piece de matiere `matter`, bords des baies de matiere `bay`. Les roles ne sont pas donnes au RomanPiece :
// ils sont ceux d'un mur roman, que le relief des pierres sait traiter.
void EmitPlate (const TerminalCall &call, PieceOutput &out, const gothic::PiercedPlate &plate, const gothic::PlatePlace &place, Matter matter, Matter bay)
{
	std::vector<romanesque::WallFace> roles;
	romanesque::UvMap uv;
	std::unique_ptr<Mesh> mesh;
	try
	{
		mesh = gothic::PiercedPlateMesh (plate, place, &roles, &uv);
	}
	catch (const std::exception &e)
	{
		Refuse (call, e.what ());
	}
	FaceMatters matters;
	for (const romanesque::WallFace role : roles)
		matters.push_back (role == romanesque::WallFace::Bay ? bay : matter);
	out.Piece (*mesh, RomanPiece {std::move (matters), std::move (uv)});
}

gothic::PlatePlace PlaceOf (const TerminalCall &call, const std::string &face)
{
	const double at = Value (call, "position");
	const bool turned = Group (call, {"centre", "azimut"});
	if (turned != (face == "pan" || face == "rayon"))
		Refuse (call, "centre et azimut : pour les faces pan et rayon, et elles seules");
	if (face == "sud")
		return [at] (double u, double z, double w) { return Point3 {u, at + w, z}; };
	if (face == "nord")
		return [at] (double u, double z, double w) { return Point3 {u, at - w, z}; };
	if (face == "ouest")
		return [at] (double u, double z, double w) { return Point3 {at + w, u, z}; };
	if (face == "est")
		return [at] (double u, double z, double w) { return Point3 {at - w, u, z}; };
	if (face == "plan")
		return [at] (double u, double z, double w) { return Point3 {u, z, at - w}; };
	if (turned)
	{
		const double centre = Value (call, "centre"), angle = Value (call, "azimut") * (kPi / 180.0);
		const double c = std::cos (angle), s = std::sin (angle);
		if (face == "pan")
			return [=] (double u, double z, double w) { return Point3 {centre + (at - w) * c - u * s, (at - w) * s + u * c, z}; };
		return [=] (double u, double z, double w) { return Point3 {centre + u * c - (at - w) * s, u * s + (at - w) * c, z}; };
	}
	Refuse (call, "face \"" + face + "\" inconnue (nord, sud, est, ouest, plan, pan, rayon)");
}

template <typename F>
auto Geometry (const TerminalCall &call, F f) -> decltype (f ())
{
	try
	{
		return f ();
	}
	catch (const std::invalid_argument &e)
	{
		Refuse (call, e.what ());
	}
}

int BayArchSegments (double half, double radius, int segments)
{
	const gothic::PointedArc arc {2.0 * half, gothic::ArcRise (half, radius), 0.0};
	return gothic::ArcSegments (arc.Sweep (), segments);
}

void DoPlate (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const gothic::PlatePlace place = PlaceOf (call, call.positional.at (0).string);
	const int segments = Segments (call);
	gothic::PiercedPlate plate;
	plate.depth1 = Positive (call, "epaisseur");
	plate.outer = Points (call, "contour");
	if (Given (call, "contourInterieur"))
		plate.inner = Points (call, "contourInterieur");
	if (Group (call, {"arcades", "ouvertureArcade", "rayonArcade"}))
	{
		const std::vector<Point2> arcades = Points (call, "arcades");
		const double half = Positive (call, "ouvertureArcade") / 2.0, radius = Positive (call, "rayonArcade");
		const auto notch = [&] (std::vector<Point2> &outline) {
			outline = Geometry (call, [&] { return gothic::NotchedOutline (outline, arcades, half, radius, BayArchSegments (half, radius, segments)); });
		};
		notch (plate.outer);
		if (!plate.inner.empty ())
			notch (plate.inner);
	}
	if (Group (call, {"baies", "arcs", "brisure"}))
	{
		const std::vector<Point2> bays = Points (call, "baies"), arches = Points (call, "arcs");
		const double sharpness = Positive (call, "brisure");
		if (bays.size () != arches.size ())
			Refuse (call, "baies et arcs en nombres differents");
		for (std::size_t i = 0; i < bays.size (); ++i)
			plate.holes.push_back (Geometry (call, [&] {
				const double half = arches[i][0], radius = 2.0 * half * sharpness;
				return gothic::PointedBay (bays[i][0], bays[i][1], half, arches[i][1], radius, BayArchSegments (half, radius, segments));
			}));
	}
	if (Group (call, {"renfoncements", "largeurRenfoncement", "hauteurRenfoncement", "profondeurRenfoncement"}))
	{
		const double half = Positive (call, "largeurRenfoncement") / 2.0, height = Positive (call, "hauteurRenfoncement");
		plate.recessDepth = Positive (call, "profondeurRenfoncement");
		for (const Point2 &r : Points (call, "renfoncements"))
			plate.recesses.push_back ({{r[0] - half, r[1]}, {r[0] + half, r[1]}, {r[0] + half, r[1] + height}, {r[0] - half, r[1] + height}});
	}
	if (Group (call, {"oculus", "rayonOculus"}))
	{
		const double radius = Positive (call, "rayonOculus");
		for (const Point2 &centre : Points (call, "oculus"))
			plate.holes.push_back (gothic::CircleOutline (centre, radius, segments));
	}
	const Matter matter = MatterArgument (call, 1);
	EmitPlate (call, out, plate, place, matter, Matter::CutStone);
}

void DoRing (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const std::string &face = call.positional.at (0).string;
	if (face != "nord" && face != "sud" && face != "est" && face != "ouest")
		Refuse (call, "face \"" + face + "\" inconnue (nord, sud, est, ouest)");
	const gothic::PlatePlace place = PlaceOf (call, face);
	const double axis = Value (call, "axe"), foot = Value (call, "pied"), springing = Value (call, "naissance");
	const double half = Positive (call, "ouverture") / 2.0, radius = Positive (call, "rayon"), width = Positive (call, "largeur");
	const int segments = Segments (call);
	gothic::PiercedPlate plate;
	plate.depth1 = Positive (call, "epaisseur");
	plate.outer = Geometry (call, [&] {
		const int n = BayArchSegments (half, radius, segments);
		const std::vector<Point2> outside = gothic::PointedBay (axis, foot, half + width, springing, radius + width, n);
		const std::vector<Point2> inside = gothic::PointedBay (axis, foot, half, springing, radius, n);
		// Du pied exterieur droit au pied exterieur gauche, par l'extrados, puis retour par l'intrados.
		std::vector<Point2> band (outside.begin () + 1, outside.end ());
		band.push_back (outside.front ());
		band.push_back (inside.front ());
		band.insert (band.end (), inside.rbegin (), inside.rend () - 1);
		return band;
	});
	const Matter matter = MatterArgument (call, 1);
	EmitPlate (call, out, plate, place, matter, matter);
}

void DoFlyer (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const double axis = Value (call, "axe"), thickness = Positive (call, "epaisseur"), origin = Value (call, "origine"), sense = Value (call, "sens");
	const double head = Value (call, "tete"), pier = Value (call, "culee"), centre = Value (call, "centre"), springing = Value (call, "naissance");
	const double radius = Positive (call, "rayon"), top = Value (call, "rampant"), slope = Positive (call, "pente"), grip = Positive (call, "prise");
	const int segments = Segments (call);
	if (sense != 1.0 && sense != -1.0)
		Refuse (call, "sens ni -1 ni 1");
	const bool raised = Given (call, "retombee");
	if (!(head < pier) || !(centre <= (raised ? head : head - grip)) || (raised ? !(radius > pier - centre) : !(std::fabs (centre + radius - pier) <= 1e-6)))
		Refuse (call, "arc qui ne va pas de la tete a la culee");
	const auto at = [&] (double r) { return Point2 {r, springing + std::sqrt (std::max (0.0, radius * radius - (r - centre) * (r - centre)))}; };
	const Point2 foot = raised ? at (pier) : Point2 {pier, springing};
	if (raised && !(std::fabs (foot[1] - Value (call, "retombee")) <= 1e-6))
		Refuse (call, "retombee hors de l'arc");
	const double last = raised ? std::acos ((pier - centre) / radius) : 0.0, sweep = std::acos ((head - centre) / radius) - last;
	const int n = gothic::ArcSegments (sweep, segments);
	gothic::PiercedPlate plate;
	plate.depth0 = -thickness / 2.0;
	plate.depth1 = thickness / 2.0;
	plate.outer = {at (head - grip), at (head)};
	for (int j = 1; j < n; ++j)
	{
		const double angle = last + sweep * (n - j) / n;
		plate.outer.push_back ({centre + radius * std::cos (angle), springing + radius * std::sin (angle)});
	}
	plate.outer.push_back (foot);
	for (const Point2 &p : plate.outer)
		if (!(top - slope * (p[0] - head) > p[1]))
			Refuse (call, "dessus sous l'intrados");
	plate.outer.push_back ({pier + grip, foot[1]});
	plate.outer.push_back ({pier + grip, top - slope * (pier + grip - head)});
	plate.outer.push_back ({head, top});
	plate.outer.push_back ({head - grip, top + slope * grip});
	const Matter matter = MatterArgument (call, 0);
	EmitPlate (call, out, plate, [=] (double u, double z, double w) { return Point3 {axis + w, origin + sense * u, z}; }, matter, matter);
}

Point3 UnitNormal (const Point3 &p, const Point3 &q, const Point3 &r)
{
	const Point3 a = {q[0] - p[0], q[1] - p[1], q[2] - p[2]}, b = {r[0] - p[0], r[1] - p[1], r[2] - p[2]};
	const Point3 n = {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
	const double l = std::sqrt (n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
	return {n[0] / l, n[1] / l, n[2] / l};
}

// Piece a facettes planes, chacune developpee dans son plan.
void EmitFacets (PieceOutput &out, const std::vector<Point3> &points, const std::vector<std::array<unsigned, 3>> &triangles, Matter matter)
{
	romanesque::UvMap uv;
	for (const std::array<unsigned, 3> &t : triangles)
	{
		uv.ofFace.push_back (static_cast<unsigned> (uv.surfaces.size ()));
		uv.surfaces.emplace_back (romanesque::PlaneUv {UnitNormal (points[t[0]], points[t[1]], points[t[2]])});
	}
	out.Piece (*classical::MakeTriangleMesh (points, triangles), RomanPiece {FaceMatters (triangles.size (), matter), std::move (uv)});
}

void DoPier (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	gothic::PierSettings p;
	p.x = Value (call, "x");
	p.y = Value (call, "y");
	p.core = Value (call, "noyau");
	p.column = Value (call, "colonne");
	p.half = Value (call, "demiPile");
	p.west = Value (call, "ouest");
	p.east = Value (call, "est");
	p.ground = Value (call, "sol");
	p.socle = Value (call, "socle");
	p.slope = Value (call, "glacis");
	p.plinth = Value (call, "plinthe");
	p.socleOffset = Value (call, "debordSocle");
	p.plinthOffset = Value (call, "debordPlinthe");
	p.base = Value (call, "base");
	p.spread = Value (call, "empattement");
	p.bell = Value (call, "corbeille");
	p.abacus = Value (call, "tailloir");
	p.springing = Value (call, "naissance");
	p.abacusHalf = Value (call, "demiTailloir");
	p.chamfer = Value (call, "biseau");
	if (Given (call, "colonnes"))
	{
		const double columns = Value (call, "colonnes");
		if (columns != 4.0 && columns != 1.0 && columns != 0.0 && columns != -1.0)
			Refuse (call, "colonnes autres que 4, 1, 0 ou -1");
		p.columns = static_cast<int> (columns);
	}
	const Matter matter = MatterArgument (call, 0);
	for (const gothic::Solid &s : Geometry (call, [&] { return gothic::CompoundPier (p); }))
		EmitFacets (out, s.points, s.triangles, matter);
}

constexpr double kSeat = 0.05;   // m : prise des colonnettes et du dosseret dans leur appui et sous le tailloir

void DoBundle (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const double x = Value (call, "x"), y = Value (call, "y"), azimuth = Value (call, "azimut") * (kPi / 180.0);
	const double radius = Positive (call, "rayon"), spread = Positive (call, "empattement"), flare = Positive (call, "evasement");
	const double half = Positive (call, "demiTable"), back = Value (call, "fond"), front = Value (call, "avant"), chamfer = Positive (call, "biseau");
	const double foot = Value (call, "pied"), base = Value (call, "base"), bell = Value (call, "corbeille"), abacus = Value (call, "tailloir");
	const double springing = Value (call, "naissance"), c = std::cos (azimuth), s = std::sin (azimuth);
	const Matter matter = MatterArgument (call, 0);
	const auto place = [=] (double u, double along, double z) { return Point3 {x + along * c - u * s, y + along * s + u * c, z}; };
	const auto emit = [&] (gothic::Solid solid) {
		for (Point3 &p : solid.points)
			p = place (p[1], p[0], p[2]);
		EmitFacets (out, solid.points, solid.triangles, matter);
	};
	if (!(abacus + kSeat < springing) || !(foot < base) || !(abacus + chamfer < springing))
		Refuse (call, "pied < base < corbeille < tailloir < naissance attendu");
	gothic::PiercedPlate backing;
	backing.outer = Points (call, "dosseret");
	backing.depth0 = foot - kSeat;
	backing.depth1 = abacus + kSeat;
	EmitPlate (call, out, backing, [&] (double u, double along, double z) { return place (u, along, z); }, matter, matter);
	for (const Point2 &axis : Points (call, "colonnettes"))
		emit (Geometry (call, [&] {
			return gothic::Shaft (axis[1], axis[0], {{radius + spread, foot - kSeat}, {radius, base}, {radius, bell}, {radius + flare, abacus + kSeat}});
		}));
	emit (Geometry (call, [&] { return gothic::Table (back, half, {{front - chamfer, abacus}, {front, abacus + chamfer}, {front, springing}}); }));
	if (Given (call, "sol"))
		emit (Geometry (call, [&] { return gothic::Table (back, half, {{front, Value (call, "sol")}, {front, foot - chamfer}, {front - chamfer, foot}}); }));
	if (Given (call, "bagues"))
		for (const Point2 &ring : Points (call, "bagues"))
			emit (Geometry (call, [&] { return gothic::Table (back, half, {{front - chamfer, ring[0] - ring[1]}, {front - chamfer, ring[0]}}); }));
}

void DoHip (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const double west = Value (call, "ouest"), centre = Value (call, "centre"), half = Positive (call, "demiLargeur"), eaves = Value (call, "egout");
	const double slope = Positive (call, "pente"), thickness = Positive (call, "epaisseur");
	const double side = half * (std::sqrt (2.0) - 1.0), ridge = eaves + half * slope;
	if (!(west < centre))
		Refuse (call, "ouest >= centre");
	const std::array<Point3, 8> under = {{{west, -half, eaves}, {centre + side, -half, eaves}, {centre + half, -side, eaves}, {centre + half, side, eaves},
	                                      {centre + side, half, eaves}, {west, half, eaves}, {west, 0.0, ridge}, {centre, 0.0, ridge}}};
	const std::vector<std::array<unsigned, 3>> top = {{0, 1, 7}, {0, 7, 6}, {1, 2, 7}, {2, 3, 7}, {3, 4, 7}, {4, 5, 6}, {4, 6, 7}};
	std::vector<Point3> points;
	for (const Point3 &p : under)
		points.push_back ({p[0], p[1], p[2] + thickness});
	points.insert (points.end (), under.begin (), under.end ());
	std::vector<std::array<unsigned, 3>> triangles = top;
	for (const std::array<unsigned, 3> &t : top)
		triangles.push_back ({t[2] + 8, t[1] + 8, t[0] + 8});
	const std::array<unsigned, 7> rim = {0, 1, 2, 3, 4, 5, 6};
	for (std::size_t i = 0; i < rim.size (); ++i)
	{
		const unsigned a = rim[i], b = rim[(i + 1) % rim.size ()];
		triangles.push_back ({a, a + 8, b + 8});
		triangles.push_back ({a, b + 8, b});
	}
	EmitFacets (out, points, triangles, MatterArgument (call, 0));
}

// Demi-tailloirs, un par pied d'ogive : serie dont chaque mot est `tailloir`.
std::vector<double> Seats (const TerminalCall &call)
{
	if (!Given (call, "demiTables"))
		return {};
	if (Given (call, "demiTable"))
		Refuse (call, "demiTable et demiTables a la fois");
	const NamedValue &v = call.named.at ("demiTables");
	for (const std::string &kind : v.kinds)
		if (kind != "tailloir")
			Refuse (call, "demiTables : mot \"" + kind + "\" inconnu (tailloir)");
	return v.values;
}

// Cotes communes aux deux terminaux de voute.
gothic::VaultBay VaultCommon (const TerminalCall &call)
{
	gothic::VaultBay bay;
	bay.springing = Value (call, "naissance");
	bay.rise = Positive (call, "fleche");
	bay.raise = Given (call, "relevement") ? Value (call, "relevement") : 0.0;
	bay.transverse = {Positive (call, "largeurDoubleau"), Positive (call, "hauteurDoubleau")};
	bay.diagonal = {Positive (call, "largeurOgive"), Positive (call, "hauteurOgive")};
	bay.wall = {bay.diagonal.width / 2.0, bay.diagonal.depth / 2.0};
	bay.doming = Value (call, "bombement");
	bay.thickness = Positive (call, "epaisseur");
	bay.keyRadius = Positive (call, "rayonClef");
	bay.embedment = Positive (call, "priseRive");
	bay.seat = Given (call, "demiTable") ? Positive (call, "demiTable") : 0.0;
	bay.seats = Seats (call);
	bay.ridgeAside = Given (call, "gardeClef") ? Positive (call, "gardeClef") : 0.0;
	bay.courses = Segments (call) / 4;
	const double steps = Positive (call, "pas");
	if (steps > kMaxSegments)
		Refuse (call, "trop de pas");
	bay.steps = static_cast<int> (steps);
	return bay;
}

// Descente du sommet d'une rive sous la clef ; 0 en l'absence de la cle.
double Drop (const TerminalCall &call, const char *key)
{
	const double v = Given (call, key) ? Value (call, key) : 0.0;
	if (v < 0.0)
		Refuse (call, std::string (key) + " negatif");
	return v;
}

// Nervures, sommiers et clef de la premiere matiere, intrados des voutains de la deuxieme, leur dos de la troisieme.
void EmitVault (const TerminalCall &call, PieceOutput &out, const gothic::VaultBay &bay)
{
	const Matter ribs = MatterArgument (call, 0), soffit = MatterArgument (call, 1), back = MatterArgument (call, 2);
	for (gothic::VaultPiece &piece : Geometry (call, [&] { return gothic::BuildVault (bay); }))
	{
		if (piece.role != gothic::VaultRole::Web)
		{
			EmitFacets (out, piece.solid.points, piece.solid.triangles, ribs);
			continue;
		}
		FaceMatters matters (piece.solid.triangles.size (), back);
		std::fill_n (matters.begin (), piece.intrados, soffit);
		out.Piece (*classical::MakeTriangleMesh (piece.solid.points, piece.solid.triangles), RomanPiece {std::move (matters), std::move (piece.uv), {}, {}, piece.intrados});
	}
}

void DoVault (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	gothic::VaultBay bay = VaultCommon (call);
	bay.feet = Points (call, "pieds");
	const std::vector<Point2> keys = Points (call, "clef"), edges = Points (call, "rives");
	const NamedValue &rises = call.named.at ("fleches");
	const std::size_t n = bay.feet.size ();
	if (keys.size () != 1 || edges.size () != 2 * n || rises.values.size () != n || rises.kinds.size () != n)
		Refuse (call, "une clef, et pour chaque cote deux pieds de rive, une fleche et un genre attendus");
	bay.key = keys.front ();
	const double wallDrop = Drop (call, "retraitFormeret"), transverseDrop = Drop (call, "retraitDoubleau");
	for (std::size_t i = 0; i < n; ++i)
	{
		const std::string &kind = rises.kinds[i];
		if (kind != "formeret" && kind != "doubleau" && kind != "voisin")
			Refuse (call, "genre de cote \"" + kind + "\" inconnu (formeret, doubleau, voisin)");
		bay.sides.push_back ({edges[2 * i], edges[2 * i + 1], rises.values[i], bay.raise + bay.rise - rises.values[i] - (kind == "formeret" ? wallDrop : transverseDrop),
		                      kind == "formeret" ? gothic::VaultSideKind::Wall : kind == "doubleau" ? gothic::VaultSideKind::Transverse : gothic::VaultSideKind::Neighbour});
	}
	EmitVault (call, out, bay);
}

void DoApseVault (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	gothic::VaultBay bay = VaultCommon (call);
	const double centre = Value (call, "centre"), apothem = Positive (call, "rive"), foot = Positive (call, "pied"), line = Value (call, "ligne");
	const double half = Positive (call, "portee") / 2.0, rise = Positive (call, "flecheFormeret"), raise = bay.raise + bay.rise - rise - Drop (call, "retraitFormeret");
	const double span = Positive (call, "porteeDoubleau") / 2.0, drop = Drop (call, "retraitDoubleau");
	bay.key = {centre, 0.0};
	for (int i = 0; i < 6; ++i)
	{
		const double a = (-112.5 + 45.0 * i) * (kPi / 180.0);
		bay.feet.push_back ({centre + foot * std::cos (a), foot * std::sin (a)});
	}
	for (int i = 0; i < 5; ++i)
	{
		const double a = (-90.0 + 45.0 * i) * (kPi / 180.0), c = std::cos (a), s = std::sin (a);
		const auto at = [&] (double u) { return Point2 {centre + apothem * c - u * s, apothem * s + u * c}; };
		bay.sides.push_back ({at (-half), at (half), rise, raise, gothic::VaultSideKind::Wall});
	}
	bay.sides.push_back ({{line, span}, {line, -span}, bay.rise - drop, bay.raise, gothic::VaultSideKind::Transverse});
	EmitVault (call, out, bay);
}

// Fenetre a arc equilateral et face d'un mur, communes a `remplage` et a `vitrage`.
gothic::Window WindowOf (const TerminalCall &call)
{
	const std::string &face = call.positional.at (0).string;
	if (face == "plan" || face == "rayon")
		Refuse (call, "face \"" + face + "\" : une fenetre est dans un mur (nord, sud, est, ouest, pan)");
	return {Value (call, "axe"), Value (call, "appui"), Value (call, "naissance"), Positive (call, "largeur")};
}

void DoTracery (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const gothic::Window window = WindowOf (call);
	const gothic::PlatePlace place = PlaceOf (call, call.positional.at (0).string);
	const Matter matter = MatterArgument (call, 1);
	const gothic::TracerySections sections {{Positive (call, "meneau"), Positive (call, "profondeurMeneau")},
	                                        {Positive (call, "meneauSecond"), Positive (call, "profondeurSecond")}, Positive (call, "prise")};
	const double lights = Value (call, "lancettes");
	if (lights != 2.0 && lights != 4.0)
		Refuse (call, "lancettes = " + std::to_string (lights) + " (2 ou 4)");
	const int segments = Segments (call);
	for (const gothic::PiercedPlate &plate : Geometry (call, [&] { return gothic::Tracery (window, sections, static_cast<int> (lights), segments); }))
		EmitPlate (call, out, plate, place, matter, matter);
}

void DoGlazing (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const gothic::Window window = WindowOf (call);
	const gothic::PlatePlace place = PlaceOf (call, call.positional.at (0).string);
	const Matter glass = MatterArgument (call, 1), iron = MatterArgument (call, 2);
	const double sense = Value (call, "sens");
	if (sense != 1.0 && sense != -1.0)
		Refuse (call, "sens ni -1 ni 1");
	const gothic::GlazingParts parts {Positive (call, "epaisseur"), Positive (call, "prise"), Positive (call, "hauteurBarre"), Positive (call, "epaisseurBarre"),
	                                  Positive (call, "priseBarre"), Positive (call, "pasBarres"), sense > 0.0};
	const int segments = Segments (call);
	const std::vector<gothic::PiercedPlate> plates = Geometry (call, [&] { return gothic::Glazing (window, parts, segments); });
	for (std::size_t i = 0; i < plates.size (); ++i)
		EmitPlate (call, out, plates[i], place, i == 0 ? glass : iron, i == 0 ? glass : iron);
}

// Faces d'une rose ou d'un disque : celles d'un mur droit.
gothic::PlatePlace RoundPlace (const TerminalCall &call)
{
	const std::string &face = call.positional.at (0).string;
	if (face != "nord" && face != "sud" && face != "est" && face != "ouest")
		Refuse (call, "face \"" + face + "\" inconnue (nord, sud, est, ouest)");
	return PlaceOf (call, face);
}

void DoRose (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const gothic::PlatePlace place = RoundPlace (call);
	const Point2 centre = {Value (call, "axe"), Value (call, "hauteur")};
	const double radius = Positive (call, "rayon"), grip = Positive (call, "prise"), depth = Positive (call, "epaisseur");
	const int segments = Segments (call);
	const Matter matter = MatterArgument (call, 1);
	EmitPlate (call, out, Geometry (call, [&] { return gothic::RoseTracery (centre, radius, grip, depth, segments); }), place, matter, matter);
}

void DoDisc (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const gothic::PlatePlace place = RoundPlace (call);
	const Point2 centre = {Value (call, "axe"), Value (call, "hauteur")};
	const double radius = Positive (call, "rayon");
	const int segments = Segments (call);
	gothic::PiercedPlate plate;
	plate.depth1 = Positive (call, "epaisseur");
	plate.outer = gothic::CircleOutline (centre, radius, segments);
	if (Given (call, "rayonInterieur"))
		plate.holes.push_back (gothic::CircleOutline (centre, Positive (call, "rayonInterieur"), segments));
	const Matter matter = MatterArgument (call, 1);
	EmitPlate (call, out, plate, place, matter, matter);
}

void DoTimber (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const gothic::PlatePlace place = PlaceOf (call, call.positional.at (0).string);
	gothic::PiercedPlate plate;
	plate.depth1 = Positive (call, "epaisseur");
	plate.outer = Points (call, "contour");
	if (Given (call, "contourInterieur"))
		plate.inner = Points (call, "contourInterieur");
	Point2 along = {1.0, 0.0};
	if (Given (call, "fil"))
	{
		const std::vector<Point2> direction = Points (call, "fil");
		const double length = direction.size () == 1 ? std::hypot (direction[0][0], direction[0][1]) : 0.0;
		if (!(length > 0.0) || !std::isfinite (length))
			Refuse (call, "fil : une seule direction non nulle attendue");
		along = {direction[0][0] / length, direction[0][1] / length};
	}
	std::unique_ptr<Mesh> mesh;
	try
	{
		mesh = gothic::PiercedPlateMesh (plate, place, nullptr, nullptr);
	}
	catch (const std::exception &e)
	{
		Refuse (call, e.what ());
	}
	Point2 middle = {0.0, 0.0};
	for (const Point2 &p : plate.outer)
		middle = {middle[0] + p[0] / static_cast<double> (plate.outer.size ()), middle[1] + p[1] / static_cast<double> (plate.outer.size ())};
	const Point3 origin = place (0.0, 0.0, 0.0), tip = place (along[0], along[1], 0.0), centre = place (middle[0], middle[1], 0.0);
	const Point3 grain = {tip[0] - origin[0], tip[1] - origin[1], tip[2] - origin[2]};
	// Multiples irrationnels du centre : deux pieces paralleles ne montrent pas le meme dessin.
	const Point2 shift = {centre[0] * 1.6180339887 + centre[1] * 2.2360679775 + centre[2] * 3.3166247904,
	                      centre[0] * 0.4142135624 + centre[1] * 1.7320508076 + centre[2] * 2.6457513111};
	romanesque::UvMap uv;
	for (unsigned f = 0; f < mesh->GetNFaces (); ++f)
	{
		std::array<Point3, 3> p;
		for (unsigned k = 0; k < 3; ++k)
		{
			float v[3];
			mesh->GetVertex (static_cast<unsigned> (mesh->GetFaceVertex (f, k)), v);
			p[k] = {v[0], v[1], v[2]};
		}
		uv.ofFace.push_back (f);
		uv.surfaces.emplace_back (romanesque::TimberUv {UnitNormal (p[0], p[1], p[2]), grain, shift});
	}
	out.Piece (*mesh, RomanPiece {FaceMatters (mesh->GetNFaces (), Matter::Timber), std::move (uv)});
}

NamedParameter Key (const char *key, const char *unit, bool required = true, ArgumentForm form = ArgumentForm::Expr)
{
	return {key, unit, required, {form}};
}

TerminalDeclaration Terminal (const char *name, std::size_t positional, std::vector<NamedParameter> named, PiecesFunction pieces)
{
	TerminalDeclaration t;
	t.name = name;
	t.positional.assign (positional, PositionalParameter (Genre::Str));
	t.named = std::move (named);
	t.pieces = std::move (pieces);
	return t;
}

} // namespace

LibraryDeclaration GothicLibrary ()
{
	constexpr ArgumentForm kPolygon = ArgumentForm::Polygon;
	LibraryDeclaration l;
	l.name = "gothique";
	l.terminals.push_back (Terminal ("dalle", 2,
	                                 {Key ("position", "m"), Key ("epaisseur", "m"), Key ("contour", "m", true, kPolygon), Key ("segments", "1"),
	                                  Key ("contourInterieur", "m", false, kPolygon), Key ("baies", "m", false, kPolygon), Key ("arcs", "m", false, kPolygon),
	                                  Key ("brisure", "ratio", false), Key ("arcades", "m", false, kPolygon), Key ("ouvertureArcade", "m", false),
	                                  Key ("rayonArcade", "m", false), Key ("centre", "m", false), Key ("azimut", "deg", false),
	                                  Key ("renfoncements", "m", false, kPolygon), Key ("largeurRenfoncement", "m", false),
	                                  Key ("hauteurRenfoncement", "m", false), Key ("profondeurRenfoncement", "m", false),
	                                  Key ("oculus", "m", false, kPolygon), Key ("rayonOculus", "m", false)},
	                                 DoPlate));
	l.terminals.push_back (Terminal ("rouleau", 2,
	                                 {Key ("position", "m"), Key ("epaisseur", "m"), Key ("axe", "m"), Key ("pied", "m"), Key ("naissance", "m"),
	                                  Key ("ouverture", "m"), Key ("rayon", "m"), Key ("largeur", "m"), Key ("segments", "1")},
	                                 DoRing));
	l.terminals.push_back (Terminal ("arcboutant", 1,
	                                 {Key ("axe", "m"), Key ("epaisseur", "m"), Key ("origine", "m"), Key ("sens", "1"), Key ("tete", "m"), Key ("culee", "m"),
	                                  Key ("centre", "m"), Key ("naissance", "m"), Key ("rayon", "m"), Key ("rampant", "m"), Key ("pente", "ratio"),
	                                  Key ("prise", "m"), Key ("segments", "1"), Key ("retombee", "m", false)},
	                                 DoFlyer));
	l.terminals.push_back (Terminal ("croupe", 1,
	                                 {Key ("ouest", "m"), Key ("centre", "m"), Key ("demiLargeur", "m"), Key ("egout", "m"), Key ("pente", "ratio"),
	                                  Key ("epaisseur", "m")},
	                                 DoHip));
	l.terminals.push_back (Terminal ("pile", 1,
	                                 {Key ("x", "m"), Key ("y", "m"), Key ("noyau", "m"), Key ("colonne", "m"), Key ("demiPile", "m"), Key ("ouest", "m"),
	                                  Key ("est", "m"), Key ("sol", "m"), Key ("socle", "m"), Key ("glacis", "m"), Key ("plinthe", "m"), Key ("debordSocle", "m"),
	                                  Key ("debordPlinthe", "m"), Key ("base", "m"), Key ("empattement", "m"), Key ("corbeille", "m"), Key ("tailloir", "m"),
	                                  Key ("naissance", "m"), Key ("demiTailloir", "m"), Key ("biseau", "m"), Key ("colonnes", "1", false)},
	                                 DoPier));
	l.terminals.push_back (Terminal ("faisceau", 1,
	                                 {Key ("x", "m"), Key ("y", "m"), Key ("azimut", "deg"), Key ("dosseret", "m", true, kPolygon),
	                                  Key ("colonnettes", "m", true, kPolygon), Key ("rayon", "m"), Key ("empattement", "m"), Key ("evasement", "m"),
	                                  Key ("demiTable", "m"), Key ("fond", "m"), Key ("avant", "m"), Key ("biseau", "m"), Key ("pied", "m"), Key ("base", "m"),
	                                  Key ("corbeille", "m"), Key ("tailloir", "m"), Key ("naissance", "m"), Key ("sol", "m", false),
	                                  Key ("bagues", "m", false, kPolygon)},
	                                 DoBundle));
	const auto vault = [] (const char *name, std::vector<NamedParameter> own, PiecesFunction pieces) {
		for (const char *key : {"naissance", "fleche", "largeurDoubleau", "hauteurDoubleau", "largeurOgive", "hauteurOgive", "bombement", "epaisseur", "rayonClef", "priseRive"})
			own.push_back (Key (key, "m"));
		own.push_back (Key ("relevement", "m", false));
		own.push_back (Key ("retraitFormeret", "m", false));
		own.push_back (Key ("retraitDoubleau", "m", false));
		own.push_back (Key ("gardeClef", "m", false));
		own.push_back (Key ("demiTable", "m", false));
		own.push_back (Key ("demiTables", "m", false, ArgumentForm::Series));
		own.push_back (Key ("pas", "1"));
		own.push_back (Key ("segments", "1"));
		return Terminal (name, 3, std::move (own), std::move (pieces));
	};
	l.terminals.push_back (vault ("voute",
	                              {Key ("pieds", "m", true, kPolygon), Key ("clef", "m", true, kPolygon), Key ("rives", "m", true, kPolygon),
	                               Key ("fleches", "m", true, ArgumentForm::Series)},
	                              DoVault));
	l.terminals.push_back (vault ("voute_abside",
	                              {Key ("centre", "m"), Key ("rive", "m"), Key ("pied", "m"), Key ("portee", "m"), Key ("flecheFormeret", "m"),
	                               Key ("ligne", "m"), Key ("porteeDoubleau", "m")},
	                              DoApseVault));
	const auto window = [] (const char *name, std::size_t positional, std::initializer_list<const char *> own, PiecesFunction pieces) {
		std::vector<NamedParameter> named;
		for (const char *key : {"position", "axe", "appui", "naissance", "largeur", "prise"})
			named.push_back (Key (key, "m"));
		for (const char *key : own)
			named.push_back (Key (key, "m"));
		named.push_back (Key (positional == 2 ? "lancettes" : "sens", "1"));
		named.push_back (Key ("segments", "1"));
		named.push_back (Key ("centre", "m", false));
		named.push_back (Key ("azimut", "deg", false));
		return Terminal (name, positional, std::move (named), std::move (pieces));
	};
	l.terminals.push_back (window ("remplage", 2, {"meneau", "profondeurMeneau", "meneauSecond", "profondeurSecond"}, DoTracery));
	l.terminals.push_back (window ("vitrage", 3, {"epaisseur", "hauteurBarre", "epaisseurBarre", "priseBarre", "pasBarres"}, DoGlazing));
	l.terminals.push_back (Terminal ("rose", 2,
	                                 {Key ("position", "m"), Key ("epaisseur", "m"), Key ("axe", "m"), Key ("hauteur", "m"), Key ("rayon", "m"), Key ("prise", "m"),
	                                  Key ("segments", "1")},
	                                 DoRose));
	l.terminals.push_back (Terminal ("disque", 2,
	                                 {Key ("position", "m"), Key ("epaisseur", "m"), Key ("axe", "m"), Key ("hauteur", "m"), Key ("rayon", "m"),
	                                  Key ("segments", "1"), Key ("rayonInterieur", "m", false)},
	                                 DoDisc));
	l.terminals.push_back (Terminal ("bois", 1,
	                                 {Key ("position", "m"), Key ("epaisseur", "m"), Key ("contour", "m", true, kPolygon), Key ("contourInterieur", "m", false, kPolygon),
	                                  Key ("fil", "ratio", false, kPolygon), Key ("centre", "m", false), Key ("azimut", "deg", false)},
	                                 DoTimber));
	return l;
}

namespace
{

std::shared_ptr<const GrammarTree> Embedded (std::string_view text, const char *name)
{
	auto registry = std::make_shared<LibraryRegistry> ();
	registry->Add (RomanLibrary ());
	registry->Add (GothicLibrary ());
	return LoadGrammar (text, name, registry);
}

} // namespace

std::shared_ptr<const GrammarTree> GothicChurchGrammar ()
{
	static const std::shared_ptr<const GrammarTree> grammar = Embedded (GothicChurchGrammarText (), "embedded:grammar_gothic_church.grammar");
	return grammar;
}

std::shared_ptr<const GrammarTree> GothicSmallChurchGrammar ()
{
	static const std::shared_ptr<const GrammarTree> grammar = Embedded (GothicSmallChurchGrammarText (), "embedded:grammar_gothic_small_church.grammar");
	return grammar;
}

} // namespace cgarchi::shape_grammar
