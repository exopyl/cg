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
	const Matter matter = MatterArgument (call, 1);
	EmitPlate (call, out, plate, place, matter, Matter::CutStone);
}

void DoRing (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const std::string &face = call.positional.at (0).string;
	const double at = Value (call, "position"), axis = Value (call, "axe"), foot = Value (call, "pied"), springing = Value (call, "naissance");
	const double half = Positive (call, "ouverture") / 2.0, radius = Positive (call, "rayon"), width = Positive (call, "largeur");
	const int segments = Segments (call);
	double sense = 1.0;
	if (face == "nord")
		sense = -1.0;
	else if (face != "sud")
		Refuse (call, "face \"" + face + "\" inconnue (nord, sud)");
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
	EmitPlate (call, out, plate, [=] (double u, double z, double w) { return Point3 {u, at + sense * w, z}; }, matter, matter);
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
	if (!(head < pier) || !(centre <= head - grip) || !(std::fabs (centre + radius - pier) <= 1e-6))
		Refuse (call, "arc qui ne va pas de la tete a la culee");
	const auto at = [&] (double r) { return Point2 {r, springing + std::sqrt (std::max (0.0, radius * radius - (r - centre) * (r - centre)))}; };
	const double sweep = std::acos ((head - centre) / radius);
	const int n = gothic::ArcSegments (sweep, segments);
	gothic::PiercedPlate plate;
	plate.depth0 = -thickness / 2.0;
	plate.depth1 = thickness / 2.0;
	plate.outer = {at (head - grip), at (head)};
	for (int j = 1; j < n; ++j)
	{
		const double angle = sweep * (n - j) / n;
		plate.outer.push_back ({centre + radius * std::cos (angle), springing + radius * std::sin (angle)});
	}
	plate.outer.push_back ({pier, springing});
	for (const Point2 &p : plate.outer)
		if (!(top - slope * (p[0] - head) > p[1]))
			Refuse (call, "dessus sous l'intrados");
	plate.outer.push_back ({pier + grip, springing});
	plate.outer.push_back ({pier + grip, top - slope * (pier + grip - head)});
	plate.outer.push_back ({head, top});
	plate.outer.push_back ({head - grip, top + slope * grip});
	const Matter matter = MatterArgument (call, 0);
	EmitPlate (call, out, plate, [=] (double u, double z, double w) { return Point3 {axis + w, origin + sense * u, z}; }, matter, matter);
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
	romanesque::UvMap uv;
	for (const std::array<unsigned, 3> &t : triangles)
	{
		const Point3 &p = points[t[0]], &q = points[t[1]], &r = points[t[2]];
		const Point3 a = {q[0] - p[0], q[1] - p[1], q[2] - p[2]}, b = {r[0] - p[0], r[1] - p[1], r[2] - p[2]};
		const Point3 n = {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
		const double l = std::sqrt (n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
		uv.ofFace.push_back (static_cast<unsigned> (uv.surfaces.size ()));
		uv.surfaces.emplace_back (romanesque::PlaneUv {{n[0] / l, n[1] / l, n[2] / l}});
	}
	const Matter matter = MatterArgument (call, 0);
	out.Piece (*classical::MakeTriangleMesh (points, triangles), RomanPiece {FaceMatters (triangles.size (), matter), std::move (uv)});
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
	                                  Key ("rayonArcade", "m", false), Key ("centre", "m", false), Key ("azimut", "deg", false)},
	                                 DoPlate));
	l.terminals.push_back (Terminal ("rouleau", 2,
	                                 {Key ("position", "m"), Key ("epaisseur", "m"), Key ("axe", "m"), Key ("pied", "m"), Key ("naissance", "m"),
	                                  Key ("ouverture", "m"), Key ("rayon", "m"), Key ("largeur", "m"), Key ("segments", "1")},
	                                 DoRing));
	l.terminals.push_back (Terminal ("arcboutant", 1,
	                                 {Key ("axe", "m"), Key ("epaisseur", "m"), Key ("origine", "m"), Key ("sens", "1"), Key ("tete", "m"), Key ("culee", "m"),
	                                  Key ("centre", "m"), Key ("naissance", "m"), Key ("rayon", "m"), Key ("rampant", "m"), Key ("pente", "ratio"),
	                                  Key ("prise", "m"), Key ("segments", "1")},
	                                 DoFlyer));
	l.terminals.push_back (Terminal ("croupe", 1,
	                                 {Key ("ouest", "m"), Key ("centre", "m"), Key ("demiLargeur", "m"), Key ("egout", "m"), Key ("pente", "ratio"),
	                                  Key ("epaisseur", "m")},
	                                 DoHip));
	return l;
}

std::shared_ptr<const GrammarTree> GothicChurchGrammar ()
{
	static const std::shared_ptr<const GrammarTree> grammar = [] {
		auto registry = std::make_shared<LibraryRegistry> ();
		registry->Add (RomanLibrary ());
		registry->Add (GothicLibrary ());
		return LoadGrammar (GothicChurchGrammarText (), "embedded:grammar_gothic_church.grammar", registry);
	}();
	return grammar;
}

} // namespace cgarchi::shape_grammar
