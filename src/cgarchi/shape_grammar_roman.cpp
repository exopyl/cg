#include <cgarchi/shape_grammar_roman.h>

#include <algorithm>
#include <any>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <optional>
#include <stdexcept>
#include <utility>
#include <variant>
#include <vector>

#include <cgarchi/classical_greek_prism_detail.h>
#include <cgarchi/classical_mesh.h>
#include <cgarchi/classical_revolve.h>
#include <cgarchi/romanesque_wall.h>

#include "mesh.h"

namespace cgarchi::shape_grammar
{

namespace
{

constexpr double kPi = 3.14159265358979323846;
constexpr int    kMinSegments = 16;
constexpr int    kMaxSegments = 4096;
constexpr int    kMaxCount = 1000;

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

int Count (const TerminalCall &call, const char *key, int minimum, int maximum)
{
	const double v = Value (call, key);
	if (v < minimum || v > maximum)
		Refuse (call, std::string (key) + " = " + std::to_string (v) + " hors de [" + std::to_string (minimum) + ", " +
		                  std::to_string (maximum) + "]");
	return static_cast<int> (v);
}

// Construction de cgarchi : son refus devient celui du terminal.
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
	catch (const std::logic_error &e)
	{
		Refuse (call, e.what ());
	}
	catch (const std::runtime_error &e)
	{
		Refuse (call, e.what ());
	}
}

// Segments du tour complet, multiple de 8.
int Segments (const TerminalCall &call)
{
	const int asked = Count (call, "segments", kMinSegments, kMaxSegments);
	return Geometry (call, [&] { return classical::RevolveSegments (asked, 1); });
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
		Refuse (call, std::string ("groupe de baies incomplet : ") + *keys.begin () + " et ses cotes");
	return given != 0;
}

// Argument positionnel `rank` : un nom de matiere.
Matter MatterArgument (const TerminalCall &call, std::size_t rank)
{
	const std::string &name = call.positional.at (rank).string;
	const std::optional<Matter> matter = romanesque::MatterNamed (name);
	if (!matter)
		Refuse (call, "matiere \"" + name + "\" inconnue");
	return *matter;
}

// Piece d'une seule matiere.
void Uniform (PieceOutput &out, const Mesh &mesh, Matter matter, romanesque::UvMap uv)
{
	out.Piece (mesh, RomanPiece {FaceMatters (mesh.GetNFaces (), matter), std::move (uv)});
}

// Normales sortantes des faces planes d'un prisme de section `outline`, a `cap` pres :
// (u, v) -> a u + b v, abouts en -cap et cap.
std::vector<Point3> PrismNormals (const std::vector<Point2> &outline, const Point3 &a, const Point3 &b, const Point3 &cap)
{
	std::vector<Point3> normals = {cap, {-cap[0], -cap[1], -cap[2]}};
	double area = 0.0;
	for (std::size_t i = 0; i < outline.size (); ++i)
	{
		const Point2 &p = outline[i], &q = outline[(i + 1) % outline.size ()];
		area += p[0] * q[1] - q[0] * p[1];
	}
	for (std::size_t i = 0; i < outline.size (); ++i)
	{
		const Point2 &p = outline[i], &q = outline[(i + 1) % outline.size ()];
		const double du = q[0] - p[0], dv = q[1] - p[1], length = std::hypot (du, dv);
		if (!(length > 0.0))
			continue;
		const double u = (area < 0.0 ? -dv : dv) / length, v = (area < 0.0 ? du : -du) / length;
		normals.push_back ({a[0] * u + b[0] * v, a[1] * u + b[1] * v, a[2] * u + b[2] * v});
	}
	return normals;
}

// `outer` et `inset` : les deux parties du parement exterieur, celle du sommet 0
// du contour et l'autre.
FaceMatters WallMatters (const std::vector<romanesque::WallFace> &faces, Matter inner, Matter outer = Matter::Rubble,
                         Matter inset = Matter::Plaster)
{
	FaceMatters matters;
	matters.reserve (faces.size ());
	for (const romanesque::WallFace face : faces)
		switch (face)
		{
		case romanesque::WallFace::Outer: matters.push_back (outer); break;
		case romanesque::WallFace::InnerBeyond:
		case romanesque::WallFace::Edge: matters.push_back (Matter::Rubble); break;
		case romanesque::WallFace::OuterInset: matters.push_back (inset); break;
		case romanesque::WallFace::Inner: matters.push_back (inner); break;
		case romanesque::WallFace::Bay: matters.push_back (Matter::CutStone); break;
		}
	return matters;
}

void DoWall (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const std::string &face = call.positional.at (0).string;
	const double at = Value (call, "position");
	std::function<Point3 (double, double, double)> place;
	if (face == "sud")
		place = [at] (double u, double z, double w) { return Point3 {u, at + w, z}; };
	else if (face == "nord")
		place = [at] (double u, double z, double w) { return Point3 {u, at - w, z}; };
	else if (face == "ouest")
		place = [at] (double u, double z, double w) { return Point3 {at + w, u, z}; };
	else if (face == "est")
		place = [at] (double u, double z, double w) { return Point3 {at - w, u, z}; };
	else
		Refuse (call, "face \"" + face + "\" inconnue (nord, sud, est, ouest)");

	romanesque::StraightWall wall;
	wall.outer = Points (call, "contour");
	wall.inner = Given (call, "contourInterieur") ? Points (call, "contourInterieur") : wall.outer;
	wall.thickness = Positive (call, "epaisseur");
	const int arch = Segments (call) / 4;
	if (Group (call, {"fenetres", "largeurFenetre", "hauteurFenetre", "ebrasement", "tableau"}))
	{
		std::vector<Point2> windows = Points (call, "fenetres");
		if (Given (call, "nombreFenetres"))
			windows.resize (static_cast<std::size_t> (Count (call, "nombreFenetres", 0, static_cast<int> (windows.size ()))));
		for (const Point2 &p : windows)
			wall.bays.push_back (romanesque::SplayedWindow (p[0], p[1], Positive (call, "largeurFenetre") / 2.0,
			                                                Positive (call, "hauteurFenetre"), Positive (call, "ebrasement"),
			                                                Positive (call, "tableau"), wall.thickness, arch));
	}
	const auto straightBays = [&] (const char *points, const char *width, const char *height) {
		if (Group (call, {points, width, height}))
			for (const Point2 &p : Points (call, points))
				wall.bays.push_back (romanesque::StraightBay (p[0], p[1], Positive (call, width) / 2.0, Positive (call, height),
				                                              wall.thickness, arch));
	};
	straightBays ("cloches", "largeurCloche", "hauteurCloche");
	straightBays ("arcades", "largeurArcade", "hauteurArcade");
	if (Group (call, {"largeurPortail", "hauteurPortail", "ressauts", "ressaut"}))
	{
		if (wall.outer.empty ())
			Refuse (call, "contour vide");
		wall.door = romanesque::RecessedPortal (0.0, wall.outer[0][1], Positive (call, "largeurPortail") / 2.0,
		                                        Positive (call, "hauteurPortail"), Count (call, "ressauts", 0, kMaxCount),
		                                        Positive (call, "ressaut"), wall.thickness, arch);
	}
	if (Given (call, "abside"))
	{
		const double inset = Value (call, "abside");
		if (inset < 0.0 || (inset > 0.0 && !wall.door))
			Refuse (call, "abside < 0, ou donnee sans portail");
		// Memes segments que le cul-de-four : lignes brisees homothetiques.
		if (inset > 0.0)
			wall.outerInset = romanesque::OffsetArch (*wall.door, inset, Segments (call) / 2);
	}
	if (Given (call, "horsToit"))
	{
		wall.innerBeyond = Points (call, "horsToit");
		if (Given (call, "nombreHorsToit"))
		{
			const int count = Count (call, "nombreHorsToit", 0, kMaxCount);
			if (count == 0)
				wall.innerBeyond.clear ();
			else if (static_cast<std::size_t> (count) != wall.innerBeyond.size ())
				Refuse (call, "nombreHorsToit ni nul, ni egal au nombre de points de horsToit");
		}
	}
	const Matter inner = MatterArgument (call, 1);
	Matter outer = Matter::Rubble, inset = Matter::Plaster;
	if (Given (call, "sousToit"))
	{
		const double height = Value (call, "sousToit");
		if (height < 0.0 || (height > 0.0 && !wall.outerInset.empty ()))
			Refuse (call, "sousToit < 0, ou donne avec abside");
		if (height > 0.0)
		{
			if (wall.outer.size () < 3)
				Refuse (call, "contour de moins de 3 sommets");
			// La partie basse porte le sommet 0 du contour : elle est `outer`.
			wall.outerInset = {{wall.outer[0][0], height}, {wall.outer[1][0], height}};
			outer = Matter::Plaster;
			inset = Matter::Rubble;
		}
	}
	std::vector<romanesque::WallFace> faces;
	romanesque::UvMap uv;
	const std::unique_ptr<Mesh> mesh = Geometry (call, [&] { return romanesque::StraightWallMesh (wall, place, &faces, &uv); });
	out.Piece (*mesh, RomanPiece {WallMatters (faces, inner, outer, inset), std::move (uv)});
}

void DoApse (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	romanesque::ApseWall wall;
	const double thickness = Positive (call, "epaisseur");
	wall.innerRadius = Positive (call, "rayon");
	wall.outerRadius = wall.innerRadius + thickness;
	wall.top = Positive (call, "hauteur");
	wall.centerX = Value (call, "centre");
	wall.segments = Segments (call);
	const int windows = Count (call, "fenetres", 0, kMaxCount);
	for (int k = 0; k < windows; ++k)
	{
		const double axis = (k - (windows - 1) / 2.0) * Value (call, "pas") * (kPi / 180.0);
		wall.bays.push_back (romanesque::SplayedWindow (axis, Value (call, "appui"), Positive (call, "largeurFenetre") / 2.0,
		                                                Positive (call, "hauteurFenetre"), Positive (call, "ebrasement"),
		                                                Positive (call, "tableau"), wall.outerRadius - wall.innerRadius,
		                                                wall.segments / 4));
	}
	std::vector<romanesque::WallFace> faces;
	romanesque::UvMap uv;
	const std::unique_ptr<Mesh> mesh = Geometry (call, [&] { return romanesque::ApseWallMesh (wall, &faces, &uv); });
	out.Piece (*mesh, RomanPiece {WallMatters (faces, Matter::Plaster), std::move (uv)});
}

// Section (r, z) : lit de pose sur le mur, parement exterieur, egout, pan du
// cone jusqu'a l'axe, puis intrados du cul-de-four, quart de cercle de centre
// (0, naissance).
void DoCrown (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const double inner = Positive (call, "rayon");
	const double outer = inner + Positive (call, "epaisseur");
	const double springing = Value (call, "naissance");
	const double apex = Value (call, "sommet");
	const double slope = Positive (call, "pente");
	const double overhang = Positive (call, "debord");
	const double tile = Positive (call, "tuile");
	const double centre = Value (call, "centre");
	const int segments = Segments (call);
	const auto roof = [&] (double r) { return apex - slope * r; };
	if (!(roof (outer) - tile > springing))
		Refuse (call, "toit du chevet sous la naissance du cul-de-four au nu du mur");
	if (!(apex - inner * std::sqrt (1.0 + slope * slope) > springing))
		Refuse (call, "toit du chevet qui couperait le cul-de-four");

	std::vector<classical::SectionPoint> section = {{inner, springing},
	                                                {outer, springing},
	                                                {outer, roof (outer) - tile},
	                                                {outer + overhang, roof (outer + overhang) - tile},
	                                                {outer + overhang, roof (outer + overhang)},
	                                                {0.0, apex},
	                                                {0.0, springing + inner}};
	// Matiere de l'arete qui part de chaque sommet ; celles de l'intrados suivent.
	std::vector<Matter> edges = {Matter::Rubble, Matter::Rubble, Matter::Tile, Matter::Tile, Matter::Tile, Matter::Rubble};
	const int quarter = segments / 4;
	for (int j = quarter - 1; j >= 1; --j)
	{
		const double phi = (kPi / 2.0) * j / quarter;
		section.push_back ({inner * std::cos (phi), springing + inner * std::sin (phi)});
	}
	classical::RevolveOptions options;
	options.segments = segments;
	options.sector = classical::RevolveSector {-kPi / 2.0, kPi / 2.0};
	romanesque::UvMap uv;
	const std::unique_ptr<Mesh> mesh = Geometry (call, [&] { return classical::RevolveSection (section, options, &uv.ofFace); });
	for (unsigned v = 0; v < mesh->GetNVertices (); ++v)
	{
		float p[3];
		mesh->GetVertex (v, p);
		mesh->SetVertex (v, static_cast<float> (p[0] + centre), p[1], p[2]);
	}
	// La section est directe : RevolveSection rend les bandes de ses aretes dans
	// l'ordre, puis les abouts.
	edges.resize (section.size (), Matter::Plaster);
	const int sectors = classical::RevolveSectorSegments (segments, *options.sector);
	FaceMatters matters;
	for (std::size_t i = 0; i < section.size (); ++i)
	{
		const int offAxis = (section[i][0] != 0.0 ? 1 : 0) + (section[(i + 1) % section.size ()][0] != 0.0 ? 1 : 0);
		matters.insert (matters.end (), static_cast<std::size_t> (offAxis) * static_cast<std::size_t> (sectors), edges[i]);
	}
	matters.resize (mesh->GetNFaces (), Matter::Rubble);

	// Surface de chaque arete, puis des abouts, dans le plan du pignon.
	romanesque::ConeUv pan = romanesque::TiledCone (centre, outer + overhang, slope, sectors, 1), underside = pan, eaves = pan;
	underside.side = -1;
	eaves.run = 0.0;
	eaves.rise = 1.0;
	uv.surfaces = {romanesque::PlaneUv {{0.0, 0.0, -1.0}}, romanesque::CylinderUv {centre, outer, 1}, underside, eaves, pan};
	uv.surfaces.resize (section.size (), romanesque::DomeUv {centre, springing, inner});
	uv.surfaces.emplace_back (romanesque::PlaneUv {{-1.0, 0.0, 0.0}});
	out.Piece (*mesh, RomanPiece {std::move (matters), std::move (uv)});
}

void DoPrism (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const double x0 = Value (call, "debut"), x1 = Value (call, "fin");
	if (!(x0 < x1))
		Refuse (call, "debut >= fin");
	const std::vector<Point2> section = Points (call, "section");
	const Matter matter = MatterArgument (call, 0);
	const std::unique_ptr<Mesh> mesh =
	    Geometry (call, [&] { return classical::detail::PrismMesh (section, classical::detail::Extrusion::AlongX, x0, x1); });
	Uniform (out, *mesh, matter, romanesque::PlanarUv (*mesh, PrismNormals (section, {0.0, 1.0, 0.0}, {0.0, 0.0, 1.0}, {1.0, 0.0, 0.0})));
}

void DoTimber (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const double x0 = Value (call, "debut"), x1 = Value (call, "fin");
	if (!(x0 < x1))
		Refuse (call, "debut >= fin");
	const std::vector<Point2> section = Points (call, "section");
	Point3 grain = {1.0, 0.0, 0.0};
	if (Given (call, "fil"))
	{
		const std::vector<Point2> direction = Points (call, "fil");
		const double length = direction.size () == 1 ? std::hypot (direction[0][0], direction[0][1]) : 0.0;
		if (!(length > 0.0) || !std::isfinite (length))
			Refuse (call, "fil : une seule direction non nulle attendue");
		grain = {0.0, direction[0][0] / length, direction[0][1] / length};
	}
	const std::unique_ptr<Mesh> mesh =
	    Geometry (call, [&] { return classical::detail::PrismMesh (section, classical::detail::Extrusion::AlongX, x0, x1); });
	romanesque::UvMap uv = romanesque::PlanarUv (*mesh, PrismNormals (section, {0.0, 1.0, 0.0}, {0.0, 0.0, 1.0}, {1.0, 0.0, 0.0}));
	// Multiples irrationnels du centre de l'about : deux pieces paralleles different, d'une
	// ferme a l'autre comme d'un versant ou d'une panne a l'autre.
	Point2 centre = {0.0, 0.0};
	for (const Point2 &p : section)
		centre = {centre[0] + p[0] / static_cast<double> (section.size ()), centre[1] + p[1] / static_cast<double> (section.size ())};
	const Point2 shift = {x0 * 1.6180339887 + centre[0] * 2.2360679775 + centre[1] * 3.3166247904,
	                      x0 * 0.4142135624 + centre[0] * 1.7320508076 + centre[1] * 2.6457513111};
	for (romanesque::UvSurface &surface : uv.surfaces)
		surface = romanesque::TimberUv {std::get<romanesque::PlaneUv> (surface).normal, grain, shift};
	Uniform (out, *mesh, Matter::Timber, std::move (uv));
}

void DoBox (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const double x0 = Value (call, "x0"), x1 = Value (call, "x1"), y0 = Value (call, "y0"), y1 = Value (call, "y1"),
	             z0 = Value (call, "z0"), z1 = Value (call, "z1");
	if (!(x0 < x1) || !(y0 < y1) || !(z0 < z1))
		Refuse (call, "boite sans volume");
	const Matter matter = MatterArgument (call, 0);
	const std::unique_ptr<Mesh> mesh = Geometry (call, [&] { return classical::detail::BoxMesh (x0, x1, y0, y1, z0, z1); });
	Uniform (out, *mesh, matter, romanesque::PlanarUv (*mesh, PrismNormals ({{0.0, 0.0}, {1.0, 0.0}, {1.0, 1.0}, {0.0, 1.0}}, {1.0, 0.0, 0.0}, {0.0, 1.0, 0.0}, {0.0, 0.0, 1.0})));
}

// Prisme d'une section (d, z), le long de t ; un sommet de saillie d est a t0 - mitre0 d d'un
// bout et a t1 + mitre1 d de l'autre. `along`, `outward` : directions horizontales de t et de d.
struct MouldingRun
{
	double t0, t1;
	int    mitre0, mitre1;
	Point3 origin, along, outward;
};

void EmitMoulding (const TerminalCall &call, PieceOutput &out, const std::vector<Point2> &section, const MouldingRun &run, Matter matter)
{
	for (const Point2 &p : section)
		if (!(run.t0 - run.mitre0 * p[0] < run.t1 + run.mitre1 * p[0]))
			Refuse (call, "moulure de longueur nulle ou negative");
	// Repere (along, outward, z) direct ou non : l'extremite 0 du prisme d'axe X est a t0, ou a t1.
	const bool direct = run.along[0] * run.outward[1] - run.along[1] * run.outward[0] > 0.0;
	const std::unique_ptr<Mesh> mesh =
	    Geometry (call, [&] { return classical::detail::PrismMesh (section, classical::detail::Extrusion::AlongX, 0.0, 1.0); });
	for (unsigned v = 0; v < mesh->GetNVertices (); ++v)
	{
		float p[3];
		mesh->GetVertex (v, p);
		const double d = p[1], t = (p[0] == 0.f) == direct ? run.t0 - run.mitre0 * d : run.t1 + run.mitre1 * d;
		mesh->SetVertex (v, static_cast<float> (run.origin[0] + d * run.outward[0] + t * run.along[0]),
		                 static_cast<float> (run.origin[1] + d * run.outward[1] + t * run.along[1]), p[2]);
	}
	std::vector<Point3> normals = PrismNormals (section, run.outward, {0.0, 0.0, 1.0}, run.along);
	for (const auto &[mitre, side] : {std::pair<int, double> {run.mitre0, -1.0}, std::pair<int, double> {run.mitre1, 1.0}})
		if (mitre != 0)
		{
			const double h = std::sqrt (0.5);
			normals.push_back ({h * (side * run.along[0] - mitre * run.outward[0]), h * (side * run.along[1] - mitre * run.outward[1]), 0.0});
		}
	Uniform (out, *mesh, matter, romanesque::PlanarUv (*mesh, normals));
}

void DoMoulding (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const std::string &face = call.positional.at (0).string;
	const double at = Value (call, "position");
	MouldingRun run {Value (call, "debut"), Value (call, "fin"), 0, 0, {}, {}, {}};
	if (Given (call, "ongletDebut"))
		run.mitre0 = Count (call, "ongletDebut", -1, 1);
	if (Given (call, "ongletFin"))
		run.mitre1 = Count (call, "ongletFin", -1, 1);
	const double side = face == "nord" || face == "est" ? 1.0 : -1.0;
	if (face == "nord" || face == "sud")
	{
		run.origin = {0.0, at, 0.0};
		run.along = {1.0, 0.0, 0.0};
		run.outward = {0.0, side, 0.0};
	}
	else if (face == "est" || face == "ouest")
	{
		run.origin = {at, 0.0, 0.0};
		run.along = {0.0, 1.0, 0.0};
		run.outward = {side, 0.0, 0.0};
	}
	else
		Refuse (call, "face \"" + face + "\" inconnue (nord, sud, est, ouest)");
	EmitMoulding (call, out, Points (call, "section"), run, MatterArgument (call, 1));
}

void DoCorbel (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const double azimuth = Value (call, "azimut") * (kPi / 180.0), half = Positive (call, "largeur") / 2.0;
	const MouldingRun run {-half, half, 0, 0, {Value (call, "centre"), 0.0, 0.0},
	                       {std::sin (azimuth), -std::cos (azimuth), 0.0}, {std::cos (azimuth), std::sin (azimuth), 0.0}};
	EmitMoulding (call, out, Points (call, "section"), run, MatterArgument (call, 0));
}

void DoRing (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	std::vector<Point2> section = Points (call, "section");
	const double centre = Value (call, "centre");
	const Matter matter = MatterArgument (call, 0);
	double area = 0.0;
	for (std::size_t i = 0; i < section.size (); ++i)
	{
		const Point2 &p = section[i], &q = section[(i + 1) % section.size ()];
		area += p[0] * q[1] - q[0] * p[1];
		if (!(p[0] > 0.0))
			Refuse (call, "section qui touche l'axe");
	}
	if (area < 0.0)
		std::reverse (section.begin (), section.end ());
	classical::RevolveOptions options;
	options.segments = Segments (call);
	options.sector = classical::RevolveSector {-kPi / 2.0, kPi / 2.0};
	romanesque::UvMap uv;
	const std::unique_ptr<Mesh> mesh = Geometry (call, [&] { return classical::RevolveSection (section, options, &uv.ofFace); });
	for (unsigned v = 0; v < mesh->GetNVertices (); ++v)
	{
		float p[3];
		mesh->GetVertex (v, p);
		mesh->SetVertex (v, static_cast<float> (p[0] + centre), p[1], p[2]);
	}
	// Section directe : le dehors est a droite de chaque arete.
	for (std::size_t i = 0; i < section.size (); ++i)
	{
		const Point2 &p = section[i], &q = section[(i + 1) % section.size ()];
		const double dr = q[0] - p[0], dz = q[1] - p[1];
		if (std::fabs (dz) < 1e-9)
			uv.surfaces.emplace_back (romanesque::PlaneUv {{0.0, 0.0, dr < 0.0 ? 1.0 : -1.0}});
		else
			uv.surfaces.emplace_back (romanesque::CylinderUv {centre, std::max (p[0], q[0]), dz > 0.0 ? 1 : -1, std::max (p[1], q[1]), std::hypot (dr, dz) / std::fabs (dz)});
	}
	uv.surfaces.emplace_back (romanesque::PlaneUv {{-1.0, 0.0, 0.0}});
	Uniform (out, *mesh, matter, std::move (uv));
}

void DoPyramid (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const double cx = Value (call, "centre"), h = Positive (call, "demiCote"), z0 = Value (call, "pied"), slope = Positive (call, "pente");
	const double z1 = z0 + Positive (call, "bandeau"), z2 = z1 + h * slope;
	std::vector<Point3> positions;
	for (const double z : {z0, z1})
		for (const Point2 &c : {Point2 {-h, -h}, Point2 {h, -h}, Point2 {h, h}, Point2 {-h, h}})
			positions.push_back ({cx + c[0], c[1], z});
	positions.push_back ({cx, 0.0, z2});
	std::vector<std::array<unsigned, 3>> triangles = {{0, 2, 1}, {0, 3, 2}};
	for (unsigned i = 0; i < 4; ++i)
	{
		const unsigned j = (i + 1) % 4;
		triangles.push_back ({i, j, j + 4});
		triangles.push_back ({i, j + 4, i + 4});
		triangles.push_back ({i + 4, j + 4, 8});
	}
	std::vector<Point3> normals = {{0.0, 0.0, -1.0}};
	const double level = slope / std::hypot (1.0, slope), up = 1.0 / std::hypot (1.0, slope);
	for (const Point2 &d : {Point2 {0.0, -1.0}, Point2 {1.0, 0.0}, Point2 {0.0, 1.0}, Point2 {-1.0, 0.0}})
	{
		normals.push_back ({d[0], d[1], 0.0});
		normals.push_back ({d[0] * level, d[1] * level, up});
	}
	const std::unique_ptr<Mesh> mesh = classical::MakeTriangleMesh (positions, triangles);
	Uniform (out, *mesh, Matter::Tile, romanesque::PlanarUv (*mesh, normals));
}

// Ecart de demi-largeur sous lequel la dalle de la tour affleure celle de la nef ;
// celui de la grammaire (`affleurement`).
constexpr double kFlushSlack = 1e-3;   // m

void DoGround (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const double west = Value (call, "ouest"), east = Value (call, "est"), half = Positive (call, "demiLargeur");
	const double radius = Positive (call, "rayon"), centre = Value (call, "centre");
	const double towerWest = Value (call, "tourOuest"), tower = Positive (call, "demiTour");
	const double thickness = Positive (call, "epaisseur");
	const int segments = Segments (call);
	const double reach = east - centre;
	if (!(west < centre) || !(reach >= 0.0) || !(reach < radius) || !(radius <= half) || !(tower <= half + kFlushSlack))
		Refuse (call, "emprises de la nef, du chevet et de la tour incompatibles");

	// Moitie nord, du chevet vers l'ouest ; la moitie sud en est l'image.
	std::vector<Point2> north;
	const double start = std::acos (reach / radius);
	const int n = segments / 4;
	for (int j = 1; j <= n; ++j)
	{
		const double theta = start * j / n;
		north.push_back ({centre + radius * std::cos (theta), radius * std::sin (theta)});
	}
	north.back ()[0] = east;
	north.push_back ({east, half});
	north.push_back ({west, half});
	if (towerWest < west)
	{
		if (half - tower > kFlushSlack)
		{
			north.push_back ({west, tower});
			north.push_back ({towerWest, tower});
		}
		else
			north.back () = {towerWest, half};
	}
	std::vector<Point2> outline = {{centre + radius, 0.0}};
	outline.insert (outline.end (), north.begin (), north.end ());
	for (std::size_t i = north.size (); i-- > 0;)
		outline.push_back ({north[i][0], -north[i][1]});
	const std::unique_ptr<Mesh> mesh =
	    Geometry (call, [&] { return classical::detail::PrismMesh (outline, classical::detail::Extrusion::AlongZ, -thickness, 0.0); });
	romanesque::UvMap uv = romanesque::PlanarUv (*mesh, PrismNormals (outline, {1.0, 0.0, 0.0}, {0.0, 1.0, 0.0}, {0.0, 0.0, 1.0}));
	// Chant du demi-disque : les faces verticales a l'est de la dalle de la nef.
	uv.surfaces.emplace_back (romanesque::CylinderUv {centre, radius, 1});
	for (unsigned f = 0; f < mesh->GetNFaces (); ++f)
	{
		double x = 0.0, least = 1.0, most = -1.0;
		for (unsigned k = 0; k < 3; ++k)
		{
			float p[3];
			mesh->GetVertex (static_cast<unsigned> (mesh->GetFaceVertex (f, k)), p);
			x += p[0] / 3.0;
			least = std::min (least, static_cast<double> (p[2]));
			most = std::max (most, static_cast<double> (p[2]));
		}
		if (most > least && x > east + kFlushSlack)
			uv.ofFace[f] = static_cast<unsigned> (uv.surfaces.size () - 1);
	}
	Uniform (out, *mesh, Matter::Paving, std::move (uv));
}

NamedParameter Key (const char *key, const char *unit, bool required = true, ArgumentForm form = ArgumentForm::Expr)
{
	return {key, unit, required, {form}};
}

TerminalDeclaration Terminal (const char *name, std::vector<NamedParameter> named, PiecesFunction pieces)
{
	TerminalDeclaration t;
	t.name = name;
	t.named = std::move (named);
	t.pieces = std::move (pieces);
	return t;
}

} // namespace

LibraryDeclaration RomanLibrary ()
{
	LibraryDeclaration l;
	l.name = "roman";
	TerminalDeclaration wall = Terminal (
	    "mur",
	    {Key ("contour", "m", true, ArgumentForm::Polygon), Key ("contourInterieur", "m", false, ArgumentForm::Polygon),
	     Key ("position", "m"), Key ("epaisseur", "m"), Key ("segments", "1"),
	     Key ("fenetres", "m", false, ArgumentForm::Polygon), Key ("nombreFenetres", "1", false), Key ("largeurFenetre", "m", false),
	     Key ("hauteurFenetre", "m", false), Key ("ebrasement", "ratio", false), Key ("tableau", "ratio", false),
	     Key ("cloches", "m", false, ArgumentForm::Polygon), Key ("largeurCloche", "m", false),
	     Key ("hauteurCloche", "m", false), Key ("arcades", "m", false, ArgumentForm::Polygon), Key ("largeurArcade", "m", false),
	     Key ("hauteurArcade", "m", false), Key ("largeurPortail", "m", false), Key ("hauteurPortail", "m", false),
	     Key ("ressauts", "1", false), Key ("ressaut", "m", false), Key ("abside", "m", false),
	     Key ("sousToit", "m", false),
	     Key ("horsToit", "m", false, ArgumentForm::Polygon), Key ("nombreHorsToit", "1", false)},
	    DoWall);
	wall.positional = {PositionalParameter (Genre::Str), PositionalParameter (Genre::Str)};
	l.terminals.push_back (std::move (wall));
	l.terminals.push_back (Terminal ("abside",
	                                 {Key ("rayon", "m"), Key ("epaisseur", "m"), Key ("hauteur", "m"), Key ("centre", "m"),
	                                  Key ("fenetres", "1"), Key ("pas", "deg"), Key ("appui", "m"), Key ("largeurFenetre", "m"),
	                                  Key ("hauteurFenetre", "m"), Key ("ebrasement", "ratio"), Key ("tableau", "ratio"),
	                                  Key ("segments", "1")},
	                                 DoApse));
	l.terminals.push_back (Terminal ("couronnement",
	                                 {Key ("rayon", "m"), Key ("epaisseur", "m"), Key ("naissance", "m"), Key ("sommet", "m"),
	                                  Key ("pente", "ratio"), Key ("debord", "m"), Key ("tuile", "m"), Key ("centre", "m"),
	                                  Key ("segments", "1")},
	                                 DoCrown));
	TerminalDeclaration prism =
	    Terminal ("prisme", {Key ("section", "m", true, ArgumentForm::Polygon), Key ("debut", "m"), Key ("fin", "m")}, DoPrism);
	prism.positional = {PositionalParameter (Genre::Str)};
	l.terminals.push_back (std::move (prism));
	l.terminals.push_back (Terminal ("bois",
	                                 {Key ("section", "m", true, ArgumentForm::Polygon), Key ("debut", "m"), Key ("fin", "m"),
	                                  Key ("fil", "ratio", false, ArgumentForm::Polygon)},
	                                 DoTimber));
	TerminalDeclaration moulding = Terminal ("moulure",
	                                         {Key ("position", "m"), Key ("section", "m", true, ArgumentForm::Polygon), Key ("debut", "m"),
	                                          Key ("fin", "m"), Key ("ongletDebut", "1", false), Key ("ongletFin", "1", false)},
	                                         DoMoulding);
	moulding.positional = {PositionalParameter (Genre::Str), PositionalParameter (Genre::Str)};
	l.terminals.push_back (std::move (moulding));
	TerminalDeclaration corbel = Terminal (
	    "corbeau", {Key ("section", "m", true, ArgumentForm::Polygon), Key ("centre", "m"), Key ("azimut", "deg"), Key ("largeur", "m")}, DoCorbel);
	corbel.positional = {PositionalParameter (Genre::Str)};
	l.terminals.push_back (std::move (corbel));
	TerminalDeclaration ring =
	    Terminal ("anneau", {Key ("section", "m", true, ArgumentForm::Polygon), Key ("centre", "m"), Key ("segments", "1")}, DoRing);
	ring.positional = {PositionalParameter (Genre::Str)};
	l.terminals.push_back (std::move (ring));
	TerminalDeclaration box = Terminal (
	    "boite", {Key ("x0", "m"), Key ("x1", "m"), Key ("y0", "m"), Key ("y1", "m"), Key ("z0", "m"), Key ("z1", "m")}, DoBox);
	box.positional = {PositionalParameter (Genre::Str)};
	l.terminals.push_back (std::move (box));
	l.terminals.push_back (Terminal (
	    "pyramide", {Key ("centre", "m"), Key ("demiCote", "m"), Key ("pied", "m"), Key ("bandeau", "m"), Key ("pente", "ratio")},
	    DoPyramid));
	l.terminals.push_back (Terminal ("sol",
	                                 {Key ("ouest", "m"), Key ("est", "m"), Key ("demiLargeur", "m"), Key ("rayon", "m"),
	                                  Key ("centre", "m"), Key ("tourOuest", "m"), Key ("demiTour", "m"), Key ("epaisseur", "m"),
	                                  Key ("segments", "1")},
	                                 DoGround));
	return l;
}

std::shared_ptr<const GrammarTree> LoadRomanGrammar (std::string_view text, const std::string &source)
{
	auto registry = std::make_shared<LibraryRegistry> ();
	registry->Add (RomanLibrary ());
	return LoadGrammar (text, source, registry);
}

std::shared_ptr<const GrammarTree> RomanesqueChurchGrammar ()
{
	static const std::shared_ptr<const GrammarTree> grammar =
	    LoadRomanGrammar (RomanesqueChurchGrammarText (), "embedded:grammar_romanesque_church.grammar");
	return grammar;
}

std::shared_ptr<const GrammarTree> RomanesqueBasilicaGrammar ()
{
	static const std::shared_ptr<const GrammarTree> grammar =
	    LoadRomanGrammar (RomanesqueBasilicaGrammarText (), "embedded:grammar_romanesque_basilica.grammar");
	return grammar;
}

std::vector<classical::ClassifiedRange> RomanMatterRanges (const Instance &instance, const std::vector<MeshPart> &parts)
{
	std::vector<classical::ClassifiedRange> ranges;   // une par suite de faces de meme matiere
	const auto choice = instance.parameters.find ("materiaux");
	if (choice != instance.parameters.end () && choice->second == "non")
		return ranges;
	for (const MeshPart &part : parts)
	{
		const auto *piece = std::any_cast<RomanPiece> (&part.tag);
		if (!piece)
			continue;
		const FaceMatters *matters = &piece->matters;
		if (matters->size () != part.faceCount)
			throw std::invalid_argument (part.terminal + " : " + std::to_string (matters->size ()) + " matieres pour " +
			                             std::to_string (part.faceCount) + " faces");
		for (unsigned f = 0; f < part.faceCount; ++f)
		{
			if (f == 0 || (*matters)[f] != (*matters)[f - 1])
				ranges.push_back ({part.firstFace + f, 0, romanesque::MatterName ((*matters)[f])});
			++ranges.back ().faceCount;
		}
	}
	return ranges;
}

bool IsRomanTextured (const Instance &instance)
{
	const auto choice = instance.parameters.find ("materiaux");
	return choice != instance.parameters.end () && choice->second == "textures";
}

void ApplyRomanUv (const Instance &instance, const std::vector<MeshPart> &parts, Mesh &mesh)
{
	if (!IsRomanTextured (instance))
		return;
	romanesque::UvWriter writer (mesh);
	for (const MeshPart &part : parts)
	{
		const auto *piece = std::any_cast<RomanPiece> (&part.tag);
		if (!piece)
			continue;
		if (piece->matters.size () != part.faceCount || piece->uv.ofFace.size () != part.faceCount)
			throw std::invalid_argument (part.terminal + " : " + std::to_string (piece->uv.ofFace.size ()) + " surfaces pour " +
			                             std::to_string (part.faceCount) + " faces");
		if (part.firstFace > mesh.GetNFaces () || part.faceCount > mesh.GetNFaces () - part.firstFace)
			throw std::invalid_argument (part.terminal + " : faces hors du maillage");
		for (unsigned f = 0; f < part.faceCount; ++f)
			writer.Add (part.firstFace + f, piece->uv.surfaces.at (piece->uv.ofFace[f]), romanesque::MatterTileMeters (piece->matters[f]));
	}
	writer.Write (mesh);
}

void ApplyRomanMaterials (const Instance &instance, const std::vector<MeshPart> &parts, Mesh &mesh)
{
	const std::vector<classical::ClassifiedRange> ranges = RomanMatterRanges (instance, parts);
	const bool textured = IsRomanTextured (instance);
	classical::ApplyClassMaterials (mesh, ranges.data (), ranges.size (), textured ? romanesque::TexturedMatterPalette () : romanesque::MatterPalette ());
	ApplyRomanUv (instance, parts, mesh);
}

} // namespace cgarchi::shape_grammar
