#include <cgarchi/shape_grammar_roman.h>

#include <any>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <initializer_list>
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
	if (Group (call, {"cloches", "largeurCloche", "hauteurCloche"}))
		for (const Point2 &p : Points (call, "cloches"))
			wall.bays.push_back (romanesque::StraightBay (p[0], p[1], Positive (call, "largeurCloche") / 2.0,
			                                              Positive (call, "hauteurCloche"), wall.thickness, arch));
	if (Group (call, {"largeurPortail", "hauteurPortail", "ressauts", "ressaut"}))
	{
		if (wall.outer.empty ())
			Refuse (call, "contour vide");
		wall.door = romanesque::RecessedPortal (0.0, wall.outer[0][1], Positive (call, "largeurPortail") / 2.0,
		                                        Positive (call, "hauteurPortail"), Count (call, "ressauts", 0, kMaxCount),
		                                        Positive (call, "ressaut"), wall.thickness, arch);
	}
	out.Piece (*Geometry (call, [&] { return romanesque::StraightWallMesh (wall, place); }), std::any ());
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
	out.Piece (*Geometry (call, [&] { return romanesque::ApseWallMesh (wall); }), std::any ());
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
	const int quarter = segments / 4;
	for (int j = quarter - 1; j >= 1; --j)
	{
		const double phi = (kPi / 2.0) * j / quarter;
		section.push_back ({inner * std::cos (phi), springing + inner * std::sin (phi)});
	}
	classical::RevolveOptions options;
	options.segments = segments;
	options.sector = classical::RevolveSector {-kPi / 2.0, kPi / 2.0};
	const std::unique_ptr<Mesh> mesh = Geometry (call, [&] { return classical::RevolveSection (section, options); });
	for (unsigned v = 0; v < mesh->GetNVertices (); ++v)
	{
		float p[3];
		mesh->GetVertex (v, p);
		mesh->SetVertex (v, static_cast<float> (p[0] + centre), p[1], p[2]);
	}
	out.Piece (*mesh, std::any ());
}

void DoPrism (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const double x0 = Value (call, "debut"), x1 = Value (call, "fin");
	if (!(x0 < x1))
		Refuse (call, "debut >= fin");
	const std::vector<Point2> section = Points (call, "section");
	out.Piece (*Geometry (call, [&] { return classical::detail::PrismMesh (section, classical::detail::Extrusion::AlongX, x0, x1); }),
	           std::any ());
}

void DoBox (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const double x0 = Value (call, "x0"), x1 = Value (call, "x1"), y0 = Value (call, "y0"), y1 = Value (call, "y1"),
	             z0 = Value (call, "z0"), z1 = Value (call, "z1");
	if (!(x0 < x1) || !(y0 < y1) || !(z0 < z1))
		Refuse (call, "boite sans volume");
	out.Piece (*Geometry (call, [&] { return classical::detail::BoxMesh (x0, x1, y0, y1, z0, z1); }), std::any ());
}

void DoPyramid (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const double cx = Value (call, "centre"), h = Positive (call, "demiCote"), z0 = Value (call, "pied");
	const double z1 = z0 + Positive (call, "bandeau"), z2 = z1 + h * Positive (call, "pente");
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
	out.Piece (*classical::MakeTriangleMesh (positions, triangles), std::any ());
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
	out.Piece (*Geometry (call, [&] { return classical::detail::PrismMesh (outline, classical::detail::Extrusion::AlongZ, -thickness, 0.0); }),
	           std::any ());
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
	     Key ("hauteurCloche", "m", false), Key ("largeurPortail", "m", false), Key ("hauteurPortail", "m", false),
	     Key ("ressauts", "1", false), Key ("ressaut", "m", false)},
	    DoWall);
	wall.positional = {PositionalParameter (Genre::Str)};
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
	l.terminals.push_back (
	    Terminal ("prisme", {Key ("section", "m", true, ArgumentForm::Polygon), Key ("debut", "m"), Key ("fin", "m")}, DoPrism));
	l.terminals.push_back (Terminal (
	    "boite", {Key ("x0", "m"), Key ("x1", "m"), Key ("y0", "m"), Key ("y1", "m"), Key ("z0", "m"), Key ("z1", "m")}, DoBox));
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

} // namespace cgarchi::shape_grammar
