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
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <cgarchi/classical_greek_prism_detail.h>
#include <cgarchi/classical_mesh.h>
#include <cgarchi/classical_revolve.h>
#include <cgarchi/romanesque_groin_vault.h>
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

// Ecart du centre d'une branche d'arc a l'axe de sa baie (ArchedBay::centerOffset), argument facultatif `key` ; 0 : plein cintre.
double CenterOffset (const TerminalCall &call, const char *key)
{
	const double c = Given (call, key) ? Value (call, key) : 0.0;
	if (c < 0.0)
		Refuse (call, std::string (key) + " = " + std::to_string (c) + " < 0");
	return c;
}

// Le meme, d'un groupe de baies donne ou non : refuse sans lui.
double GroupOffset (const TerminalCall &call, const char *key, bool given)
{
	if (!given && Given (call, key))
		Refuse (call, std::string (key) + " donne sans ses baies");
	return CenterOffset (call, key);
}

// Ordonnee de l'axe d'un chevet, argument facultatif `centreY` ; 0 : dans l'axe de la nef.
double CentreY (const TerminalCall &call)
{
	return Given (call, "centreY") ? Value (call, "centreY") : 0.0;
}

// Deplace `mesh`, tourne autour de l'axe (0, 0), autour de (x, y).
void MoveAxis (Mesh &mesh, double x, double y)
{
	for (unsigned v = 0; v < mesh.GetNVertices (); ++v)
	{
		float p[3];
		mesh.GetVertex (v, p);
		mesh.SetVertex (v, static_cast<float> (p[0] + x), static_cast<float> (p[1] + y), p[2]);
	}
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
void Uniform (PieceOutput &out, const Mesh &mesh, Matter matter, romanesque::UvMap uv, std::vector<Point3> lift = {})
{
	out.Piece (mesh, RomanPiece {FaceMatters (mesh.GetNFaces (), matter), std::move (uv), {}, std::move (lift)});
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

// Pierre de ce qu'un mur montre dehors, tranches comprises : `exterieur`, 0 ou absent, moellon ; 1, pierre taillee.
Matter OuterStone (const TerminalCall &call)
{
	return Given (call, "exterieur") && Count (call, "exterieur", 0, 1) == 1 ? Matter::CutStone : Matter::Rubble;
}

// `outer` et `inset` : les deux parties du parement exterieur, celle du sommet 0
// du contour et l'autre ; `stone` : les tranches, et le parement interieur hors du toit.
FaceMatters WallMatters (const std::vector<romanesque::WallFace> &faces, Matter stone, Matter inner, Matter outer, Matter inset)
{
	FaceMatters matters;
	matters.reserve (faces.size ());
	for (const romanesque::WallFace face : faces)
		switch (face)
		{
		case romanesque::WallFace::Outer: matters.push_back (outer); break;
		case romanesque::WallFace::InnerBeyond:
		case romanesque::WallFace::Edge: matters.push_back (stone); break;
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
	const bool windowed = Group (call, {"fenetres", "largeurFenetre", "hauteurFenetre", "ebrasement", "tableau"});
	const double windowOffset = GroupOffset (call, "ecartFenetres", windowed);
	const bool twoHeights = Group (call, {"fenetresHautes", "hauteurFenetreHaute"});
	if (twoHeights && !windowed)
		Refuse (call, "fenetresHautes donne sans fenetres");
	if (windowed)
	{
		std::vector<Point2> windows = Points (call, "fenetres");
		const std::size_t high = twoHeights ? static_cast<std::size_t> (Count (call, "fenetresHautes", 0, static_cast<int> (windows.size ()))) : 0;
		if (Given (call, "nombreFenetres"))
			windows.resize (static_cast<std::size_t> (Count (call, "nombreFenetres", 0, static_cast<int> (windows.size ()))));
		for (std::size_t i = 0; i < windows.size (); ++i)
			wall.bays.push_back (romanesque::SplayedWindow (windows[i][0], windows[i][1], Positive (call, "largeurFenetre") / 2.0,
			                                                Positive (call, i < high ? "hauteurFenetreHaute" : "hauteurFenetre"), Positive (call, "ebrasement"),
			                                                Positive (call, "tableau"), wall.thickness, arch, windowOffset));
	}
	const auto straightBays = [&] (const char *points, const char *width, const char *height, double offset) {
		if (Group (call, {points, width, height}))
			for (const Point2 &p : Points (call, points))
				wall.bays.push_back (romanesque::StraightBay (p[0], p[1], Positive (call, width) / 2.0, Positive (call, height),
				                                              wall.thickness, arch, offset));
	};
	straightBays ("cloches", "largeurCloche", "hauteurCloche", 0.0);
	const std::size_t before = wall.bays.size ();
	straightBays ("arcades", "largeurArcade", "hauteurArcade", GroupOffset (call, "ecartArcades", Given (call, "arcades")));
	if (Given (call, "arcadesOuvertes") && Count (call, "arcadesOuvertes", 0, 1) == 1)
	{
		if (wall.bays.size () == before)
			Refuse (call, "arcadesOuvertes donne sans arcades");
		const auto first = wall.bays.begin () + static_cast<std::ptrdiff_t> (before);
		wall.footBays.assign (first, wall.bays.end ());
		wall.bays.erase (first, wall.bays.end ());
	}
	const bool round = Group (call, {"oculus", "rayonOculus"});
	if (!round && Given (call, "nombreOculus"))
		Refuse (call, "nombreOculus donne sans son oculus");
	if (round)
	{
		const std::vector<Point2> centre = Points (call, "oculus");
		if (centre.size () != 1)
			Refuse (call, "oculus : un seul point attendu, (axe, centre)");
		if (!Given (call, "nombreOculus") || Count (call, "nombreOculus", 0, 1) == 1)
			wall.oculi.push_back ({centre[0][0], centre[0][1], Positive (call, "rayonOculus"), Segments (call)});
	}
	const bool doored = Group (call, {"largeurPortail", "hauteurPortail", "ressauts", "ressaut"});
	const double doorOffset = GroupOffset (call, "ecartPortail", doored);
	if (doored)
	{
		if (wall.outer.empty ())
			Refuse (call, "contour vide");
		wall.door = romanesque::RecessedPortal (0.0, wall.outer[0][1], Positive (call, "largeurPortail") / 2.0,
		                                        Positive (call, "hauteurPortail"), Count (call, "ressauts", 0, kMaxCount),
		                                        Positive (call, "ressaut"), wall.thickness, arch, doorOffset);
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
	if (Given (call, "anneauArcades"))
	{
		const double distance = Value (call, "anneauArcades");
		if (distance < 0.0 || (distance > 0.0 && (wall.bays.size () == before || wall.outer.empty ())))
			Refuse (call, "anneauArcades < 0, ou donne sans arcades closes");
		if (distance > 0.0)
			for (std::size_t b = before; b < wall.bays.size (); ++b)
			{
				romanesque::ArchedBay ring = wall.bays[b];
				// Le pied de l'anneau est entre le seuil et le pied du mur.
				ring.stages.front ().sill = (ring.stages.front ().sill + wall.outer[0][1]) / 2.0;
				wall.outerRings.push_back (romanesque::OffsetArch (ring, distance, Segments (call) / 2));
			}
	}
	if (Group (call, {"champs", "largeurChamp", "hauteurChamp", "arceaux", "retraitChamp"}))
	{
		const std::vector<Point2> feet = Points (call, "champs");
		const std::size_t count = Given (call, "nombreChamps") ? static_cast<std::size_t> (Count (call, "nombreChamps", 0, static_cast<int> (feet.size ()))) : feet.size ();
		for (std::size_t k = 0; k < count; ++k)
			wall.fields.push_back (Geometry (call, [&] {
				return romanesque::RecessedField {romanesque::LombardField (feet[k][0], feet[k][1], Positive (call, "largeurChamp"), Positive (call, "hauteurChamp"),
				                                                            Count (call, "arceaux", 1, kMaxCount), std::max (6, arch / 2)),
				                                  Positive (call, "retraitChamp")};
			}));
	}
	else if (Given (call, "nombreChamps"))
		Refuse (call, "nombreChamps donne sans champs");
	if (Given (call, "sousLigne"))
	{
		if (Given (call, "sousToit") || !wall.outerInset.empty ())
			Refuse (call, "sousLigne donne avec sousToit ou abside");
		wall.outerInset = Points (call, "sousLigne");
		if (Given (call, "nombreSousLigne"))
		{
			const int count = Count (call, "nombreSousLigne", 0, kMaxCount);
			if (count == 0)
				wall.outerInset.clear ();
			else if (static_cast<std::size_t> (count) != wall.outerInset.size ())
				Refuse (call, "nombreSousLigne ni nul, ni egal au nombre de points de sousLigne");
		}
	}
	else if (Given (call, "nombreSousLigne"))
		Refuse (call, "nombreSousLigne donne sans sousLigne");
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
	const Matter stone = OuterStone (call);
	Matter outer = stone, inset = Matter::Plaster;
	if (Given (call, "sousToit"))
	{
		const double height = Value (call, "sousToit");
		if (height < 0.0 || (height > 0.0 && !wall.outerInset.empty ()))
			Refuse (call, "sousToit < 0, ou donne avec abside");
		if (height > 0.0)
		{
			if (wall.outer.size () < 3)
				Refuse (call, "contour de moins de 3 sommets");
			// La partie basse porte le sommet 0 du contour : elle est `outer`. Au dessus du mur, elle est tout le parement.
			if (!std::all_of (wall.outer.begin () + 2, wall.outer.end (), [height] (const Point2 &p) { return std::fabs (p[1] - height) < 1e-6; }))
				wall.outerInset = {{wall.outer[0][0], height}, {wall.outer[1][0], height}};
			outer = Matter::Plaster;
			inset = stone;
		}
	}
	std::vector<romanesque::WallFace> faces;
	romanesque::UvMap uv;
	const std::unique_ptr<Mesh> mesh = Geometry (call, [&] { return romanesque::StraightWallMesh (wall, place, &faces, &uv); });
	FaceMatters matters = WallMatters (faces, stone, inner, outer, inset);
	out.Piece (*mesh, RomanPiece {std::move (matters), std::move (uv), std::move (faces)});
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
	wall.centerY = CentreY (call);
	wall.segments = Segments (call);
	const int windows = Count (call, "fenetres", 0, kMaxCount);
	for (int k = 0; k < windows; ++k)
	{
		const double axis = (k - (windows - 1) / 2.0) * Value (call, "pas") * (kPi / 180.0);
		wall.bays.push_back (romanesque::SplayedWindow (axis, Value (call, "appui"), Positive (call, "largeurFenetre") / 2.0,
		                                                Positive (call, "hauteurFenetre"), Positive (call, "ebrasement"),
		                                                Positive (call, "tableau"), wall.outerRadius - wall.innerRadius,
		                                                wall.segments / 4, CenterOffset (call, "ecartFenetres")));
	}
	std::vector<romanesque::WallFace> faces;
	romanesque::UvMap uv;
	const std::unique_ptr<Mesh> mesh = Geometry (call, [&] { return romanesque::ApseWallMesh (wall, &faces, &uv); });
	const Matter stone = OuterStone (call);
	FaceMatters matters = WallMatters (faces, stone, Matter::Plaster, stone, stone);
	out.Piece (*mesh, RomanPiece {std::move (matters), std::move (uv), std::move (faces)});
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
	const double centre = Value (call, "centre"), centreY = CentreY (call);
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
	const Matter stone = OuterStone (call);
	std::vector<Matter> edges = {stone, stone, Matter::Tile, Matter::Tile, Matter::Tile, stone};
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
	MoveAxis (*mesh, centre, centreY);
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
	matters.resize (mesh->GetNFaces (), stone);

	// Surface de chaque arete, puis des abouts, dans le plan du pignon.
	romanesque::ConeUv pan = romanesque::TiledCone (centre, outer + overhang, slope, sectors, 1);
	pan.centerY = centreY;
	romanesque::ConeUv underside = pan, eaves = pan;
	underside.side = -1;
	eaves.run = 0.0;
	eaves.rise = 1.0;
	uv.surfaces = {romanesque::PlaneUv {{0.0, 0.0, -1.0}}, romanesque::CylinderUv {centre, outer, 1, 0.0, 1.0, centreY}, underside, eaves, pan};
	uv.surfaces.resize (section.size (), romanesque::DomeUv {centre, springing, inner, centreY});
	uv.surfaces.emplace_back (romanesque::PlaneUv {{-1.0, 0.0, 0.0}});
	out.Piece (*mesh, RomanPiece {std::move (matters), std::move (uv)});
}

// Image des faces laterales de `mesh`, prisme d'axe X rendu par PrismMesh, deroulee le long de la section : U = x, V la
// longueur parcourue depuis le premier sommet. PrismMesh rend les n sommets de la section, sens direct, puis ceux de l'autre
// about ; 2 (n - 2) triangles d'abouts, puis deux par arete.
void UnrollSides (const Mesh &mesh, romanesque::UvMap &uv)
{
	const unsigned n = mesh.GetNVertices () / 2;
	std::size_t face = 2 * (static_cast<std::size_t> (n) - 2);
	double run = 0.0;
	for (unsigned i = 0; i < n; ++i)
	{
		float a[3], b[3];
		mesh.GetVertex (i, a);
		mesh.GetVertex ((i + 1) % n, b);
		const double dy = static_cast<double> (b[1]) - a[1], dz = static_cast<double> (b[2]) - a[2], length = std::max (std::hypot (dy, dz), 1e-12);
		// La normale sortante (0, dz, -dy) croisee avec le sens du parcours donne +X : jamais de miroir.
		uv.surfaces.emplace_back (romanesque::AffineUv {{a[0], a[1], a[2]}, {a[0], run}, {1.0, 0.0, 0.0}, {0.0, dy / length, dz / length}});
		for (int k = 0; k < 2; ++k)
			uv.ofFace.at (face++) = static_cast<unsigned> (uv.surfaces.size () - 1);
		run += length;
	}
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
	romanesque::UvMap uv = romanesque::PlanarUv (*mesh, PrismNormals (section, {0.0, 1.0, 0.0}, {0.0, 0.0, 1.0}, {1.0, 0.0, 0.0}));
	if (Given (call, "deroule") && Count (call, "deroule", 0, 1) == 1)
		UnrollSides (*mesh, uv);
	Uniform (out, *mesh, matter, std::move (uv));
}

void DoGroinVault (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	romanesque::GroinVault vault;
	vault.start = Value (call, "debut");
	vault.end = Value (call, "fin");
	vault.axis = Value (call, "axe");
	vault.halfSpan = Positive (call, "demiLargeur");
	vault.springing = Value (call, "naissance");
	vault.thickness = Positive (call, "epaisseur");
	vault.embed = Positive (call, "prise");
	vault.segments = Segments (call);
	for (const Point2 &p : Points (call, "lunettes"))
	{
		if (p[1] != 0.0)
			Refuse (call, "lunettes : h non nul (lunette surhaussee)");
		vault.lunettes.push_back (p[0]);
	}
	const Matter matter = MatterArgument (call, 0);
	romanesque::UvMap uv;
	const std::unique_ptr<Mesh> mesh = Geometry (call, [&] { return romanesque::GroinVaultMesh (vault, &uv); });
	Uniform (out, *mesh, matter, std::move (uv));
}

// Surfaces planes de `uv` changees en faces de bois de fil `grain`, pour une piece dont la section, au
// depart `start`, a les sommets `section`. Decalage de l'image : multiples irrationnels du centre de l'about ;
// deux pieces paralleles different, d'une ferme a l'autre comme d'un versant ou d'une panne a l'autre.
void AlongGrain (romanesque::UvMap &uv, const Point3 &grain, double start, const std::vector<Point2> &section)
{
	Point2 centre = {0.0, 0.0};
	for (const Point2 &p : section)
		centre = {centre[0] + p[0] / static_cast<double> (section.size ()), centre[1] + p[1] / static_cast<double> (section.size ())};
	const Point2 shift = {start * 1.6180339887 + centre[0] * 2.2360679775 + centre[1] * 3.3166247904,
	                      start * 0.4142135624 + centre[0] * 1.7320508076 + centre[1] * 2.6457513111};
	for (romanesque::UvSurface &surface : uv.surfaces)
		surface = romanesque::TimberUv {std::get<romanesque::PlaneUv> (surface).normal, grain, shift};
}

void DoTimber (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const double x0 = Value (call, "debut"), x1 = Value (call, "fin");
	if (!(x0 < x1))
		Refuse (call, "debut >= fin");
	const std::vector<Point2> section = Points (call, "section");
	const bool northward = Given (call, "versNord") && Count (call, "versNord", 0, 1) == 1;
	const Point3 along = northward ? Point3 {0.0, 1.0, 0.0} : Point3 {1.0, 0.0, 0.0}, across = northward ? Point3 {1.0, 0.0, 0.0} : Point3 {0.0, 1.0, 0.0};
	Point3 grain = along;
	if (Given (call, "fil"))
	{
		const std::vector<Point2> direction = Points (call, "fil");
		const double length = direction.size () == 1 ? std::hypot (direction[0][0], direction[0][1]) : 0.0;
		if (!(length > 0.0) || !std::isfinite (length))
			Refuse (call, "fil : une seule direction non nulle attendue");
		grain = {across[0] * direction[0][0] / length, across[1] * direction[0][0] / length, direction[0][1] / length};
	}
	const std::unique_ptr<Mesh> mesh = Geometry (call, [&] {
		return classical::detail::PrismMesh (section, northward ? classical::detail::Extrusion::AlongY : classical::detail::Extrusion::AlongX, x0, x1);
	});
	romanesque::UvMap uv = romanesque::PlanarUv (*mesh, PrismNormals (section, across, {0.0, 0.0, 1.0}, along));
	AlongGrain (uv, grain, x0, section);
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
	const MouldingRun run {-half, half, 0, 0, {Value (call, "centre"), CentreY (call), 0.0},
	                       {std::sin (azimuth), -std::cos (azimuth), 0.0}, {std::cos (azimuth), std::sin (azimuth), 0.0}};
	EmitMoulding (call, out, Points (call, "section"), run, MatterArgument (call, 0));
}

// Surface de chaque arete d'une section (r, z) directe, tournee autour de l'axe vertical (x, y).
std::vector<romanesque::UvSurface> RevolvedSurfaces (const std::vector<Point2> &section, double x, double y)
{
	std::vector<romanesque::UvSurface> surfaces;
	// Section directe : le dehors est a droite de chaque arete.
	for (std::size_t i = 0; i < section.size (); ++i)
	{
		const Point2 &p = section[i], &q = section[(i + 1) % section.size ()];
		const double dr = q[0] - p[0], dz = q[1] - p[1];
		if (std::fabs (dz) < 1e-9)
			surfaces.emplace_back (romanesque::PlaneUv {{0.0, 0.0, dr < 0.0 ? 1.0 : -1.0}});
		else
			surfaces.emplace_back (romanesque::CylinderUv {x, std::max (p[0], q[0]), dz > 0.0 ? 1 : -1, std::max (p[1], q[1]), std::hypot (dr, dz) / std::fabs (dz), y});
	}
	return surfaces;
}

void DoRing (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	std::vector<Point2> section = Points (call, "section");
	const double centre = Value (call, "centre"), centreY = CentreY (call);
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
	MoveAxis (*mesh, centre, centreY);
	uv.surfaces = RevolvedSurfaces (section, centre, centreY);
	uv.surfaces.emplace_back (romanesque::PlaneUv {{-1.0, 0.0, 0.0}});
	Uniform (out, *mesh, matter, std::move (uv));
}

// Pierre plaquee a un parement, plan ou cylindrique (abside). (u, z) : point de sa face, u le
// long du mur, compte de l'axe de la baie dans l'abside ; d : saillie sur le parement.
struct StoneSeat
{
	std::function<Point3 (double, double, double)> place;
	double back = 0.0;      // d du dos
	double release = 0.0;   // recul du dos, hors du jour de la baie
	std::optional<romanesque::CylinderUv> cylinder;  // parement de l'abside, vu de dehors
};

// Dans l'abside, le dos entre dans le mur, dont les facettes passent sous le cylindre ; il recule du
// jour, pour que le flanc de la pierre ne soit pas dans le plan du tableau.
constexpr double kStoneRelease = 0.005;   // m

// Pas de la direction d'avance d'une pierre (RomanPiece::lift), en metres.
constexpr double kLiftStep = 0.01;

StoneSeat SeatOf (const TerminalCall &call, const std::string &face)
{
	StoneSeat seat;
	const double at = Value (call, "position");
	if (face == "abside")
	{
		if (!Group (call, {"centre", "azimut", "prise"}))
			Refuse (call, "abside sans centre, azimut et prise");
		const double centre = Value (call, "centre"), centreY = CentreY (call), azimuth = Value (call, "azimut") * (kPi / 180.0);
		seat.back = -Positive (call, "prise");
		if (!(at + seat.back > 0.0))
			Refuse (call, "prise plus grande que le rayon");
		seat.release = kStoneRelease;
		seat.cylinder = romanesque::CylinderUv {centre, at, 1, 0.0, 1.0, centreY};
		seat.place = [=] (double u, double z, double d) {
			const double r = at + d, angle = azimuth + std::asin (std::clamp (u / r, -1.0, 1.0));
			return Point3 {centre + r * std::cos (angle), centreY + r * std::sin (angle), z};
		};
	}
	else if (Given (call, "centre") || Given (call, "centreY") || Given (call, "azimut") || Given (call, "prise"))
		Refuse (call, "centre, centreY, azimut et prise ne valent que pour l'abside");
	else if (face == "nord" || face == "sud")
		seat.place = [at, side = face == "nord" ? 1.0 : -1.0] (double u, double z, double d) { return Point3 {u, at + side * d, z}; };
	else if (face == "est" || face == "ouest")
		seat.place = [at, side = face == "est" ? 1.0 : -1.0] (double u, double z, double d) { return Point3 {at + side * d, u, z}; };
	else
		Refuse (call, "face \"" + face + "\" inconnue (nord, sud, est, ouest, abside)");
	return seat;
}

// Pierre dont la face est comprise entre une ligne `jour`, d'au moins deux points, au bord de la baie, et
// le segment `tail`, de meme sens. `away` : direction du recul du dos en un point du jour.
void EmitStone (PieceOutput &out, const StoneSeat &seat, const std::vector<Point2> &jour, const std::array<Point2, 2> &tail,
                const std::function<Point2 (const Point2 &)> &away, double relief, Matter matter)
{
	std::vector<Point2> front = jour, back = jour;
	for (Point2 &p : back)
	{
		const Point2 w = away (p);
		p = {p[0] + seat.release * w[0], p[1] + seat.release * w[1]};
	}
	for (std::vector<Point2> *ring : {&front, &back})
		ring->insert (ring->end (), {tail[1], tail[0]});
	std::vector<Point3> positions, lift;
	for (const Point2 &p : front)
	{
		const Point3 at = seat.place (p[0], p[1], relief), beyond = seat.place (p[0], p[1], relief + kLiftStep);
		positions.push_back (at);
		lift.push_back ({(beyond[0] - at[0]) / kLiftStep, (beyond[1] - at[1]) / kLiftStep, (beyond[2] - at[2]) / kLiftStep});
	}
	lift.resize (2 * front.size ());
	for (const Point2 &p : back)
		positions.push_back (seat.place (p[0], p[1], seat.back));

	const unsigned n = static_cast<unsigned> (front.size ()), last = n - 3, middle = (last + 1) / 2;
	std::vector<std::array<unsigned, 3>> triangles;
	romanesque::UvMap uv;
	const auto surface = [&uv] (romanesque::UvSurface s) {
		uv.surfaces.push_back (std::move (s));
		return static_cast<unsigned> (uv.surfaces.size () - 1);
	};
	const auto normal = [&positions] (unsigned a, unsigned b, unsigned c, unsigned d) {   // d'un quadrilatere, par ses diagonales
		const Point3 &p = positions[a], &q = positions[b], &r = positions[c], &s = positions[d];
		const Point3 e = {r[0] - p[0], r[1] - p[1], r[2] - p[2]}, f = {s[0] - q[0], s[1] - q[1], s[2] - q[2]};
		Point3 m = {e[1] * f[2] - e[2] * f[1], e[2] * f[0] - e[0] * f[2], e[0] * f[1] - e[1] * f[0]};
		const double length = std::sqrt (m[0] * m[0] + m[1] * m[1] + m[2] * m[2]);
		for (double &c1 : m)
			c1 /= length;
		return m;
	};
	// La face, vue de dehors, puis le dos : eventail de chaque bout de `tail`, puis leur triangle commun.
	const auto cover = [&] (unsigned first, bool turned, unsigned on) {
		const auto add = [&] (unsigned a, unsigned b, unsigned c) {
			triangles.push_back (turned ? std::array<unsigned, 3> {first + a, first + c, first + b} : std::array<unsigned, 3> {first + a, first + b, first + c});
			uv.ofFace.push_back (on);
		};
		for (unsigned i = 0; i < last; ++i)
			add (i, i + 1, i < middle ? n - 1 : n - 2);
		add (middle, n - 2, n - 1);
	};
	// Sens de la face : direct quand sa normale sort du parement.
	const Point3 inside = seat.place (tail[0][0], tail[0][1], seat.back), outside = seat.place (tail[0][0], tail[0][1], relief);
	const Point3 facing = normal (0, last, n - 2, n - 1);
	const bool turned = facing[0] * (outside[0] - inside[0]) + facing[1] * (outside[1] - inside[1]) + facing[2] * (outside[2] - inside[2]) < 0.0;
	const double sign = turned ? -1.0 : 1.0;
	const auto flat = [] (Point3 m, double s) { return romanesque::PlaneUv {{s * m[0], s * m[1], s * m[2]}}; };
	const auto skin = [&] (double d, int side) {
		if (!seat.cylinder)
			return romanesque::UvSurface {flat (facing, sign * side)};
		romanesque::CylinderUv round = *seat.cylinder;
		round.radius += d;
		round.side = side;
		return romanesque::UvSurface {round};
	};
	cover (0, turned, surface (skin (relief, 1)));
	cover (n, !turned, surface (skin (seat.back, -1)));
	for (unsigned i = 0; i < n; ++i)
	{
		const unsigned j = (i + 1) % n;
		const unsigned on = surface (flat (normal (i, n + i, n + j, j), sign));
		for (std::array<unsigned, 3> t : {std::array<unsigned, 3> {i, n + i, n + j}, std::array<unsigned, 3> {i, n + j, j}})
		{
			if (turned)
				std::swap (t[1], t[2]);
			triangles.push_back (t);
			uv.ofFace.push_back (on);
		}
	}
	Uniform (out, *classical::MakeTriangleMesh (positions, triangles), matter, std::move (uv), std::move (lift));
}

// Distance sous laquelle un sommet du cintre et un joint se confondent.
constexpr double kVoussoirSnap = 2e-3;   // m

// Arc brise : chaque branche a la moitie des pierres, egales a l'intrados, aux flancs diriges vers le centre de leur
// branche ; le joint de la clef est vertical. Calcul sur la branche de droite, dont l'autre est l'image.
struct PointedArch
{
	double axis, springing, halfWidth, height, offset, joint;
	int    half, arch;   // pierres d'une branche ; facettes du cintre
};

void EmitPointedVoussoir (const TerminalCall &call, PieceOutput &out, const StoneSeat &seat, const PointedArch &a, int rank, double relief, Matter matter)
{
	const double inner = a.halfWidth + a.offset, outer = inner + a.height, key = std::acos (a.offset / inner), pitch = key / a.half;
	const double near = a.joint / 2.0 / inner, far = a.joint / 2.0 / outer;
	const int step = rank < a.half ? rank : 2 * a.half - 1 - rank;
	const double mirror = rank < a.half ? 1.0 : -1.0;
	const bool last = step == a.half - 1;
	// Angles du flanc haut ; a la clef, ceux ou chaque arc est a un demi-joint de l'axe.
	const double from = pitch * step, abreast = a.offset + a.joint / 2.0;
	const double innerTo = last ? std::acos (abreast / inner) : from + pitch - near, outerTo = last ? std::acos (abreast / outer) : from + pitch - far;
	if (!(from + near < innerTo))
		Refuse (call, "claveau moins large que son joint");
	if (!(outer * std::cos ((outerTo - from - far) / 2.0) > inner))
		Refuse (call, "claveau dont l'extrados coupe le jour");
	const auto at = [&] (double r, double angle) { return Point2 {r * std::cos (angle) - a.offset, r * std::sin (angle)}; };
	const auto corner = [&] (int j) { return romanesque::ArchPoint (a.halfWidth, a.offset, j, a.arch); };
	const auto apart = [] (const Point2 &p, const Point2 &q) { return std::hypot (q[0] - p[0], q[1] - p[1]); };
	// L'intrados suit les facettes de la baie : son bout, sur la facette que coupe le flanc, ou au sommet voisin.
	const double facet = 2.0 * key / a.arch;
	const auto end = [&] (double angle, bool median) {
		const int k = std::clamp (static_cast<int> (std::floor (angle / facet)), 0, a.arch / 2 - 1);
		const Point2 p = corner (k), q = corner (k + 1);
		// Flanc : droite issue du centre de la branche, ou verticale a un demi-joint de l'axe.
		const double c = std::cos (angle), s = std::sin (angle);
		const auto side = [&] (const Point2 &v) { return median ? a.joint / 2.0 - v[0] : v[1] * c - (v[0] + a.offset) * s; };
		const double t = std::clamp (side (p) / (side (p) - side (q)), 0.0, 1.0);
		const Point2 cut = {p[0] + t * (q[0] - p[0]), p[1] + t * (q[1] - p[1])};
		return apart (cut, p) < kVoussoirSnap ? p : apart (cut, q) < kVoussoirSnap ? q : cut;
	};
	std::vector<Point2> jour = {end (from + near, false)};
	const Point2 top = end (innerTo, last);
	for (int k = 1; k < a.arch / 2; ++k)
		if (const Point2 p = corner (k); p[1] > jour.front ()[1] && p[1] < top[1] && apart (p, jour.front ()) >= kVoussoirSnap && apart (p, top) >= kVoussoirSnap)
			jour.push_back (p);
	jour.push_back (top);
	std::array<Point2, 2> tail = {at (outer, from + far), at (outer, outerTo)};
	for (Point2 &p : jour)
		p = {a.axis + mirror * p[0], a.springing + p[1]};
	for (Point2 &p : tail)
		p = {a.axis + mirror * p[0], a.springing + p[1]};
	// Au joint de la clef, le dos recule le long du joint : ce flanc reste plan et vertical.
	const auto away = [&] (const Point2 &p) {
		return last && mirror * (p[0] - a.axis) < a.joint / 2.0 + kVoussoirSnap ? Point2 {0.0, 1.0}
		                                                                       : Point2 {(p[0] - a.axis + mirror * a.offset) / inner, (p[1] - a.springing) / inner};
	};
	EmitStone (out, seat, jour, tail, away, relief, matter);
}

void DoVoussoir (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const StoneSeat seat = SeatOf (call, call.positional.at (0).string);
	const double axis = Value (call, "axe"), springing = Value (call, "naissance"), inner = Positive (call, "rayon"),
	             outer = inner + Positive (call, "hauteur"), joint = Positive (call, "joint"), relief = Positive (call, "saillie");
	const int count = Count (call, "nombre", 1, kMaxCount), rank = Count (call, "rang", 0, count - 1), arch = Segments (call) / 4;
	const double offset = CenterOffset (call, "ecart");
	if (offset > 0.0)
	{
		if (count % 2 != 0)
			Refuse (call, "nombre impair de claveaux dans un arc brise");
		if (seat.cylinder && !(std::fabs (axis) + outer < seat.cylinder->radius + seat.back))
			Refuse (call, "claveau plus large que l'abside");
		EmitPointedVoussoir (call, out, seat, {axis, springing, inner, outer - inner, offset, joint, count / 2, arch}, rank, relief, MatterArgument (call, 1));
		return;
	}
	const double from = kPi * rank / count, to = kPi * (rank + 1) / count, near = joint / 2.0 / inner, far = joint / 2.0 / outer;
	if (!(from + near < to - near))
		Refuse (call, "claveau moins large que son joint");
	// L'extrados est droit : le milieu de sa corde reste hors du cercle de l'intrados.
	if (!(outer * std::cos (kPi / (2.0 * count) - far) > inner))
		Refuse (call, "claveau dont l'extrados coupe le jour");
	if (seat.cylinder && !(std::fabs (axis) + outer < seat.cylinder->radius + seat.back))
		Refuse (call, "claveau plus large que l'abside");
	const auto at = [&] (double r, double angle) { return Point2 {axis + r * std::cos (angle), springing + r * std::sin (angle)}; };
	// L'intrados suit les facettes du cintre de la baie ; un sommet a moins de 2 mm d'un joint le recoit.
	const double step = kPi / arch, snap = kVoussoirSnap / inner;
	std::vector<Point2> jour;
	const auto chord = [&] (double angle) {
		const double nearest = std::round (angle / step) * step;
		if (std::fabs (angle - nearest) < snap)
			return at (inner, nearest);
		const double middle = (std::floor (angle / step) + 0.5) * step;
		return at (inner * std::cos (step / 2.0) / std::cos (angle - middle), angle);
	};
	jour.push_back (chord (from + near));
	for (int k = 0; k <= arch; ++k)
		if (k * step > from + near + snap && k * step < to - near - snap)
			jour.push_back (at (inner, k * step));
	jour.push_back (chord (to - near));
	const Matter matter = MatterArgument (call, 1);
	EmitStone (out, seat, jour, {at (outer, from + far), at (outer, to - far)},
	           [&] (const Point2 &p) { return Point2 {(p[0] - axis) / inner, (p[1] - springing) / inner}; }, relief, matter);
}

void DoJambStone (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const StoneSeat seat = SeatOf (call, call.positional.at (0).string);
	const double edge = Value (call, "bord"), length = Value (call, "longueur"), foot = Value (call, "pied"), head = Value (call, "tete"),
	             relief = Positive (call, "saillie");
	if (length == 0.0 || !(foot < head))
		Refuse (call, "pierre sans face");
	if (seat.cylinder && !(std::max (std::fabs (edge), std::fabs (edge + length)) < seat.cylinder->radius + seat.back))
		Refuse (call, "pierre plus large que l'abside");
	const double away = length > 0.0 ? 1.0 : -1.0;
	const Matter matter = MatterArgument (call, 1);
	EmitStone (out, seat, {{edge, foot}, {edge, head}}, {Point2 {edge + length, foot}, Point2 {edge + length, head}},
	           [away] (const Point2 &) { return Point2 {away, 0.0}; }, relief, matter);
}

// Equerre autour d'un angle saillant du mur.
void DoQuoin (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const double x = Value (call, "x"), y = Value (call, "y"), z0 = Value (call, "pied"), z1 = Value (call, "tete"), relief = Positive (call, "saillie");
	const double sx = Value (call, "sensX"), sy = Value (call, "sensY"), ax = Positive (call, "longueurX"), ay = Positive (call, "longueurY");
	if (std::fabs (sx) != 1.0 || std::fabs (sy) != 1.0)
		Refuse (call, "sensX et sensY valent 1 ou -1");
	if (!(z0 < z1))
		Refuse (call, "pied >= tete");
	const std::vector<Point2> plan = {{x, y}, {x - sx * ax, y}, {x - sx * ax, y + sy * relief}, {x + sx * relief, y + sy * relief}, {x + sx * relief, y - sy * ay}, {x, y - sy * ay}};
	const Matter matter = MatterArgument (call, 0);
	const std::unique_ptr<Mesh> mesh =
	    Geometry (call, [&] { return classical::detail::PrismMesh (plan, classical::detail::Extrusion::AlongZ, z0, z1); });
	std::vector<Point3> lift;
	for (unsigned v = 0; v < mesh->GetNVertices (); ++v)
	{
		float p[3];
		mesh->GetVertex (v, p);
		// Hors du mur d'un cote, de l'autre ou des deux.
		lift.push_back ({(p[0] - x) * sx > relief / 2.0 ? sx : 0.0, (p[1] - y) * sy > relief / 2.0 ? sy : 0.0, 0.0});
	}
	Uniform (out, *mesh, matter, romanesque::PlanarUv (*mesh, PrismNormals (plan, {1.0, 0.0, 0.0}, {0.0, 1.0, 0.0}, {0.0, 0.0, 1.0})), std::move (lift));
}

// --- portail ---

double SignedArea (const std::vector<Point2> &polygon)
{
	double area = 0.0;
	for (std::size_t i = 0; i < polygon.size (); ++i)
	{
		const Point2 &p = polygon[i], &q = polygon[(i + 1) % polygon.size ()];
		area += p[0] * q[1] - q[0] * p[1];
	}
	return area / 2.0;
}

// Triangles d'un polygone simple, par indices de ses sommets, dans l'ordre de ceux-ci : parmi toutes les
// triangulations, une de celles dont la plus petite hauteur d'un triangle est la plus grande. Le sens du
// contour est libre : deux contours images l'un de l'autre, sommet pour sommet, ont les memes triangles.
// Cout cubique, d'ou la borne sur le nombre de sommets.
std::vector<std::array<unsigned, 3>> Triangulated (const TerminalCall &call, const std::vector<Point2> &polygon)
{
	constexpr std::size_t kMost = 256;
	const std::size_t n = polygon.size ();
	if (n > kMost)
		Refuse (call, "contour de plus de " + std::to_string (kMost) + " sommets");
	// Refus d'un contour non simple.
	const std::unique_ptr<Mesh> prism =
	    Geometry (call, [&] { return classical::detail::PrismMesh (polygon, classical::detail::Extrusion::AlongZ, 0.0, 1.0); });
	if (prism->GetNVertices () != 2 * n)
		Refuse (call, "section a sommets alignes ou confondus");
	const double sense = SignedArea (polygon) < 0.0 ? -1.0 : 1.0;
	const auto apart = [&] (std::size_t a, std::size_t b) { return std::hypot (polygon[b][0] - polygon[a][0], polygon[b][1] - polygon[a][1]); };
	const auto altitude = [&] (std::size_t a, std::size_t b, std::size_t c) {
		const Point2 &p = polygon[a], &q = polygon[b], &r = polygon[c];
		const double area = sense * ((q[0] - p[0]) * (r[1] - p[1]) - (q[1] - p[1]) * (r[0] - p[0]));
		return area > 0.0 ? area / std::max ({apart (a, b), apart (b, c), apart (c, a)}) : 0.0;
	};
	// best[i * n + j] : plus petite hauteur dans la meilleure triangulation du contour i, i + 1, ..., j, et le
	// troisieme sommet du triangle porte par i j. Des triangles tous du sens d'un contour simple ne peuvent se
	// recouvrir : aucun controle de visibilite n'est du.
	std::vector<double> best (n * n, 1e300);
	std::vector<std::size_t> apex (n * n, 0);
	for (std::size_t span = 2; span < n; ++span)
		for (std::size_t i = 0; i + span < n; ++i)
		{
			const std::size_t j = i + span;
			best[i * n + j] = 0.0;
			for (std::size_t k = i + 1; k < j; ++k)
			{
				const double sides = std::min (best[i * n + k], best[k * n + j]);
				if (!(sides > best[i * n + j]))
					continue;
				const double least = std::min (sides, altitude (i, k, j));
				if (least > best[i * n + j])
				{
					best[i * n + j] = least;
					apex[i * n + j] = k;
				}
			}
		}
	if (!(best[n - 1] > 1e-9))
		Refuse (call, "contour sans triangulation");
	std::vector<std::array<unsigned, 3>> triangles;
	std::vector<std::array<std::size_t, 2>> open = {{0, n - 1}};
	while (!open.empty ())
	{
		const auto [i, j] = open.back ();
		open.pop_back ();
		if (j < i + 2)
			continue;
		const std::size_t k = apex[i * n + j];
		triangles.push_back ({static_cast<unsigned> (i), static_cast<unsigned> (k), static_cast<unsigned> (j)});
		open.push_back ({i, k});
		open.push_back ({k, j});
	}
	return triangles;
}

// Section d'un argument, en sens direct.
std::vector<Point2> DirectSection (const TerminalCall &call, const char *key)
{
	std::vector<Point2> section = Points (call, key);
	if (SignedArea (section) < 0.0)
		std::reverse (section.begin (), section.end ());
	return section;
}

// Solide de coupes successives, de meme nombre de sommets : `rings[j][i]`, bouts triangules. Le sens des
// faces est retabli par le signe du volume. Faces : premier bout, dernier bout, puis, coupe par coupe, deux
// triangles par arete. Si `strip` est donne, `stripFaces` remplace ceux de la coupe `strip` a la suivante : rangs des
// sommets dans ces deux coupes mises bout a bout, dans le sens des autres faces.
struct Loft
{
	std::vector<std::vector<Point3>>     rings;
	std::vector<std::array<unsigned, 3>> first, last;   // triangles des bouts, dans l'ordre des sommets de la coupe
	std::optional<unsigned>              strip;
	std::vector<std::array<unsigned, 3>> stripFaces;
};

std::unique_ptr<Mesh> LoftMesh (const Loft &loft)
{
	const unsigned n = static_cast<unsigned> (loft.rings.front ().size ()), levels = static_cast<unsigned> (loft.rings.size ());
	std::vector<Point3> positions;
	for (const std::vector<Point3> &ring : loft.rings)
		positions.insert (positions.end (), ring.begin (), ring.end ());
	std::vector<std::array<unsigned, 3>> triangles;
	const unsigned end = (levels - 1) * n;
	for (const std::array<unsigned, 3> &t : loft.first)
		triangles.push_back ({t[0], t[2], t[1]});
	for (const std::array<unsigned, 3> &t : loft.last)
		triangles.push_back ({end + t[0], end + t[1], end + t[2]});
	for (unsigned j = 0; j + 1 < levels; ++j)
	{
		const unsigned base = j * n;
		if (loft.strip == j)
			for (const std::array<unsigned, 3> &t : loft.stripFaces)
				triangles.push_back ({base + t[0], base + t[1], base + t[2]});
		else
			for (unsigned i = 0; i < n; ++i)
			{
				const unsigned a = base + i, b = base + (i + 1) % n;
				triangles.insert (triangles.end (), {{a, b, b + n}, {a, b + n, a + n}});
			}
	}
	double volume = 0.0;
	const Point3 &o = positions[0];
	for (const std::array<unsigned, 3> &t : triangles)
	{
		const Point3 &p = positions[t[0]], &q = positions[t[1]], &r = positions[t[2]];
		const Point3 a = {p[0] - o[0], p[1] - o[1], p[2] - o[2]}, b = {q[0] - o[0], q[1] - o[1], q[2] - o[2]}, c = {r[0] - o[0], r[1] - o[1], r[2] - o[2]};
		volume += a[0] * (b[1] * c[2] - b[2] * c[1]) + a[1] * (b[2] * c[0] - b[0] * c[2]) + a[2] * (b[0] * c[1] - b[1] * c[0]);
	}
	if (volume < 0.0)
		for (std::array<unsigned, 3> &t : triangles)
			std::swap (t[1], t[2]);
	return classical::MakeTriangleMesh (positions, triangles);
}

// Parement droit de `face` ; l'abside est refusee.
StoneSeat StraightSeat (const TerminalCall &call)
{
	StoneSeat seat = SeatOf (call, call.positional.at (0).string);
	if (seat.cylinder)
		Refuse (call, "parement droit attendu (nord, sud, est, ouest)");
	return seat;
}

// Directions du parement : le long du mur, et de la profondeur vers l'interieur.
std::array<Point3, 2> AxesOf (const StoneSeat &seat)
{
	const Point3 o = seat.place (0.0, 0.0, 0.0), u = seat.place (1.0, 0.0, 0.0), d = seat.place (0.0, 0.0, 1.0);
	return {{{u[0] - o[0], u[1] - o[1], 0.0}, {o[0] - d[0], o[1] - d[1], 0.0}}};
}

// Section (r, p) balayee sur un cintre, d'une naissance a l'autre ; brise, ses deux branches se rejoignent dans le plan
// vertical de l'axe.
void DoArchivolt (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const StoneSeat seat = StraightSeat (call);
	const double axis = Value (call, "axe"), springing = Value (call, "naissance");
	const std::vector<Point2> section = DirectSection (call, "section");
	const int arch = Segments (call) / 4;
	double least = section[0][0], most = least;
	for (const Point2 &p : section)
	{
		least = std::min (least, p[0]);
		most = std::max (most, p[0]);
	}
	if (!(least > 0.0))
		Refuse (call, "section qui touche l'axe");
	const Matter matter = MatterArgument (call, 1);
	const double offset = CenterOffset (call, "ecart");
	Loft loft;
	loft.first = loft.last = Triangulated (call, section);
	for (int k = 0; k <= arch; ++k)
	{
		const double angle = kPi * k / arch;
		std::vector<Point3> &ring = loft.rings.emplace_back ();
		for (const Point2 &p : section)
			if (offset > 0.0)
			{
				const Point2 at = romanesque::ArchPoint (p[0], offset, k, arch);
				ring.push_back (seat.place (axis + at[0], springing + at[1], -p[1]));
			}
			else
				ring.push_back (k == arch ? seat.place (axis - p[0], springing, -p[1])
				                          : seat.place (axis + p[0] * std::cos (angle), springing + p[0] * std::sin (angle), -p[1]));
	}
	// Un seul rayon pour toute la section : les joints de l'image la traversent d'un trait.
	const std::array<Point3, 2> axes = AxesOf (seat);
	romanesque::BayUv band;
	band.origin = seat.place (axis, springing, 0.0);
	band.across = axes[0];
	band.inward = axes[1];
	band.radius = (least + most) / 2.0 + offset;
	band.offset = offset;
	romanesque::UvMap uv;
	uv.surfaces.emplace_back (romanesque::PlaneUv {{0.0, 0.0, -1.0}});
	for (std::size_t i = 0; i < section.size (); ++i)
	{
		const Point2 &p = section[i], &q = section[(i + 1) % section.size ()];
		const double dr = q[0] - p[0], dp = q[1] - p[1], length = std::hypot (dr, dp);
		romanesque::BayUv edge = band;
		// Section directe : le dehors est a droite de chaque arete, (dp, -dr). Une arete a 45 degres, a l'arrondi pres, est
		// developpee dans sa profondeur, sans etirement.
		if (std::fabs (dr) > std::fabs (dp) * (1.0 + 1e-9))
			edge.step = dr > 0.0 ? -1 : 1;
		else
			edge.jambScale = dp < 0.0 ? length / -dp : -length / dp;   // vers l'axe, ou a l'oppose : image retournee
		uv.surfaces.emplace_back (edge);
	}
	uv.ofFace.assign (2 * loft.first.size (), 0u);
	for (int k = 0; k < arch; ++k)
		for (unsigned i = 0; i < section.size (); ++i)
			uv.ofFace.insert (uv.ofFace.end (), 2, i + 1);
	Uniform (out, *LoftMesh (loft), matter, std::move (uv));
}

// Plaque de contour (u, z), dans l'epaisseur d'un mur, de la profondeur `front` a `front + thickness`. Ses bouts
// sont en eventail du premier sommet, d'ou tout le contour est en vue ; pris dans l'axe d'une plaque
// symetrique, il en donne les triangles symetriques.
void EmitSlab (const TerminalCall &call, PieceOutput &out, const StoneSeat &seat, const std::vector<Point2> &outline, Matter matter)
{
	const double front = Value (call, "profondeur"), thickness = Positive (call, "epaisseur");
	Loft loft;
	for (unsigned i = 1; i + 1 < outline.size (); ++i)
		loft.first.push_back ({0u, i, i + 1});
	loft.last = loft.first;
	for (const double depth : {front, front + thickness})
	{
		std::vector<Point3> &ring = loft.rings.emplace_back ();
		for (const Point2 &p : outline)
			ring.push_back (seat.place (p[0], p[1], -depth));
	}
	const std::array<Point3, 2> axes = AxesOf (seat);
	const std::unique_ptr<Mesh> mesh = LoftMesh (loft);
	Uniform (out, *mesh, matter, romanesque::PlanarUv (*mesh, PrismNormals (outline, axes[0], {0.0, 0.0, 1.0}, axes[1])));
}

// Linteau sous un cintre de rayon `radius` : son dessus, compte de la naissance, est a `crown` dans l'axe et
// descend en deux pentes a `ends` au bord du jour.
struct LintelTop
{
	double axis, springing, radius, crown, ends;

	explicit LintelTop (const TerminalCall &call)
	    : axis (Value (call, "axe")), springing (Value (call, "naissance")), radius (Positive (call, "rayon")), crown (Positive (call, "milieu")),
	      ends (Positive (call, "about"))
	{
		if (!(ends <= crown) || !(crown < radius))
			Refuse (call, "about <= milieu < rayon attendu");
	}
	double Fall () const { return (crown - ends) / radius; }
};

void DoLintel (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const StoneSeat seat = StraightSeat (call);
	const LintelTop top (call);
	const double half = top.radius + Positive (call, "encastrement"), end = top.springing + top.crown - half * top.Fall ();
	if (!(end > top.springing))
		Refuse (call, "linteau sans epaisseur a son about");
	const std::vector<Point2> outline = {{top.axis, top.springing + top.crown}, {top.axis - half, end}, {top.axis - half, top.springing},
	                                     {top.axis + half, top.springing}, {top.axis + half, end}};
	EmitSlab (call, out, seat, outline, MatterArgument (call, 1));
}

void DoTympanum (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const StoneSeat seat = StraightSeat (call);
	const LintelTop top (call);
	const double reach = top.radius + Positive (call, "encastrement");
	const int arch = Segments (call) / 4;
	// Angle ou l'arc de rayon `reach` coupe le dessus du linteau.
	const double from = std::asin (top.crown / (reach * std::hypot (1.0, top.Fall ()))) - std::atan (top.Fall ()), snap = 2e-3 / reach;
	std::vector<Point2> outline = {{top.axis, top.springing + top.crown}};
	const auto add = [&] (double angle) { outline.push_back ({top.axis + reach * std::cos (angle), top.springing + reach * std::sin (angle)}); };
	add (from);
	for (int k = 1; k < arch; ++k)
		if (kPi * k / arch > from + snap && kPi * k / arch < kPi - from - snap)
			add (kPi * k / arch);
	add (kPi - from);
	EmitSlab (call, out, seat, outline, MatterArgument (call, 1));
}

// --- menuiserie, vitrages, ferrures ---

// Partie du polygone convexe direct `polygon` a gauche de la droite p -> q.
std::vector<Point2> ClippedLeft (const std::vector<Point2> &polygon, const Point2 &p, const Point2 &q)
{
	const auto side = [&] (const Point2 &a) { return (q[0] - p[0]) * (a[1] - p[1]) - (q[1] - p[1]) * (a[0] - p[0]); };
	std::vector<Point2> kept;
	for (std::size_t i = 0; i < polygon.size (); ++i)
	{
		const Point2 &a = polygon[i], &b = polygon[(i + 1) % polygon.size ()];
		const double sa = side (a), sb = side (b);
		if (sa >= 0.0)
			kept.push_back (a);
		if ((sa > 0.0 && sb < 0.0) || (sa < 0.0 && sb > 0.0))
			kept.push_back ({a[0] + (b[0] - a[0]) * sa / (sa - sb), a[1] + (b[1] - a[1]) * sa / (sa - sb)});
	}
	return kept;
}

// Rectangle (u, z), restreint au contour d'une baie de demi-largeur `radius`, en plein cintre ou en arc brise
// (`offset` > 0), aux facettes de `arch` cotes : un contour convexe. Un sommet du cintre a moins de 2 mm d'un autre sommet s'y confond.
std::vector<Point2> UnderArch (std::vector<Point2> outline, double axis, double springing, double radius, double offset, int arch)
{
	const auto at = [&] (int k) {
		if (offset > 0.0)
		{
			const Point2 p = romanesque::ArchPoint (radius, offset, k, arch);
			return Point2 {axis + p[0], springing + p[1]};
		}
		return Point2 {axis + radius * std::cos (kPi * k / arch), springing + radius * std::sin (kPi * k / arch)};
	};
	outline = ClippedLeft (outline, {axis + radius, springing - 1.0}, {axis + radius, springing});
	for (int k = 0; k < arch; ++k)
		outline = ClippedLeft (outline, at (k), at (k + 1));
	outline = ClippedLeft (outline, {axis - radius, springing}, {axis - radius, springing - 1.0});
	const auto onArch = [&] (const Point2 &p) {
		for (int k = 0; k <= arch; ++k)
			if (std::hypot (p[0] - at (k)[0], p[1] - at (k)[1]) < 1e-9)
				return true;
		return false;
	};
	for (std::size_t i = 0; i < outline.size () && outline.size () > 3;)
	{
		const std::size_t j = (i + 1) % outline.size ();
		if (std::hypot (outline[j][0] - outline[i][0], outline[j][1] - outline[i][1]) < 2e-3)
		{
			outline.erase (outline.begin () + static_cast<std::ptrdiff_t> (onArch (outline[i]) ? i : j));
			i = 0;
		}
		else
			++i;
	}
	return outline;
}

// Panneau plan parallele a un parement : planche, traverse, bande de fer, verre, barlotiere.
void DoPanel (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const std::string &face = call.positional.at (0).string;
	const Matter matter = MatterArgument (call, 1);
	const double u0 = Value (call, "u0"), u1 = Value (call, "u1"), foot = Value (call, "pied"), head = Value (call, "tete"),
	             front = Value (call, "profondeur"), thickness = Positive (call, "epaisseur"), at = Value (call, "position");
	if (!(u0 < u1) || !(foot < head))
		Refuse (call, "panneau sans face");
	std::vector<Point2> outline = {{u0, foot}, {u1, foot}, {u1, head}, {u0, head}};
	const bool arched = Group (call, {"axe", "naissance", "rayon", "segments"});
	const double offset = GroupOffset (call, "ecart", arched);
	if (arched)
		outline = UnderArch (std::move (outline), Value (call, "axe"), Value (call, "naissance"), Positive (call, "rayon"), offset, Segments (call) / 4);
	if (outline.size () < 3 || !(SignedArea (outline) > 1e-6))
		Refuse (call, Given (call, "axe") ? "panneau hors de son cintre, ou de moins de 1 mm2 dessous" : "panneau de moins de 1 mm2");

	// Repere : `origin` au parement, `along` le long de lui, `inward` vers l'interieur.
	Point3 origin = {0.0, 0.0, 0.0}, along = {0.0, 0.0, 0.0}, inward = {0.0, 0.0, 0.0};
	if (face == "abside")
	{
		if (!Group (call, {"centre", "azimut"}))
			Refuse (call, "abside sans centre et azimut");
		const double azimuth = Value (call, "azimut") * (kPi / 180.0), c = std::cos (azimuth), s = std::sin (azimuth);
		origin = {Value (call, "centre") + at * c, CentreY (call) + at * s, 0.0};
		along = {-s, c, 0.0};
		inward = {-c, -s, 0.0};
	}
	else
	{
		if (Given (call, "centre") || Given (call, "centreY") || Given (call, "azimut"))
			Refuse (call, "centre, centreY et azimut ne valent que pour l'abside");
		const StoneSeat seat = SeatOf (call, face);
		const std::array<Point3, 2> axes = AxesOf (seat);
		origin = seat.place (0.0, 0.0, 0.0);
		along = axes[0];
		inward = axes[1];
	}
	Loft loft;
	loft.first = loft.last = Triangulated (call, outline);
	for (const double depth : {front, front + thickness})
	{
		std::vector<Point3> &ring = loft.rings.emplace_back ();
		for (const Point2 &p : outline)
			ring.push_back ({origin[0] + p[0] * along[0] + depth * inward[0], origin[1] + p[0] * along[1] + depth * inward[1], p[1]});
	}
	const std::unique_ptr<Mesh> mesh = LoftMesh (loft);
	romanesque::UvMap uv = romanesque::PlanarUv (*mesh, PrismNormals (outline, along, {0.0, 0.0, 1.0}, inward));
	const bool upright = Given (call, "debout") && Count (call, "debout", 0, 1) == 1;
	if (matter == Matter::Timber)
		AlongGrain (uv, upright ? Point3 {0.0, 0.0, 1.0} : along, at + front, outline);
	Uniform (out, *mesh, matter, std::move (uv));
}

// Dalle plaquee sur un parement, d'un contour (u, z) simple, arcs compris : arcature d'une corniche.
constexpr double kThinnestSlab = 1e-3;   // m

void DoArcading (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const Matter matter = MatterArgument (call, 1);
	const double projection = Positive (call, "saillie");
	if (projection < kThinnestSlab)
		Refuse (call, "saillie de moins de 1 mm");
	std::vector<Point2> outline = Points (call, "contour");
	if (std::fabs (SignedArea (outline)) < 1e-6)
		Refuse (call, "contour de moins de 1 mm2");
	if (SignedArea (outline) < 0.0)
		std::reverse (outline.begin (), outline.end ());
	const StoneSeat seat = SeatOf (call, call.positional.at (0).string);
	const std::array<Point3, 2> axes = AxesOf (seat);
	Loft loft;
	loft.first = loft.last = Triangulated (call, outline);
	for (const double depth : {-projection, 0.0})
	{
		std::vector<Point3> &ring = loft.rings.emplace_back ();
		for (const Point2 &p : outline)
			ring.push_back (seat.place (p[0], p[1], -depth));
	}
	const std::unique_ptr<Mesh> mesh = LoftMesh (loft);
	Uniform (out, *mesh, matter, romanesque::PlanarUv (*mesh, PrismNormals (outline, axes[0], {0.0, 0.0, 1.0}, axes[1])));
}

// Assise horizontale, d'un contour a un autre de memes sommets, aux aretes paralleles deux a deux.
void DoCourse (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const std::vector<Point2> below = Points (call, "dessous"), above = Points (call, "dessus");
	if (below.size () != above.size ())
		Refuse (call, "dessous et dessus de nombres de sommets differents");
	if (!(SignedArea (below) * SignedArea (above) > 0.0))
		Refuse (call, "dessous et dessus de sens contraires, ou sans aire");
	for (std::size_t i = 0; i < below.size (); ++i)
	{
		const std::size_t j = (i + 1) % below.size ();
		const double du = below[j][0] - below[i][0], dv = below[j][1] - below[i][1], eu = above[j][0] - above[i][0], ev = above[j][1] - above[i][1];
		const double lengths = std::hypot (du, dv) * std::hypot (eu, ev);
		if (!(du * eu + dv * ev > 0.0) || !(std::fabs (du * ev - dv * eu) <= 1e-6 * lengths))
			Refuse (call, "arete " + std::to_string (i) + " de dessus non parallele a celle de dessous");
	}
	const double z0 = Value (call, "pied"), z1 = Value (call, "tete"), edge = Given (call, "arete") ? Value (call, "arete") : z1;
	if (!(z0 < edge) || !(edge <= z1))
		Refuse (call, "pied < arete <= tete attendu");
	Loft loft;
	loft.first = Triangulated (call, below);
	loft.last = Triangulated (call, above);
	const auto ring = [&] (const std::vector<Point2> &plan, double z) {
		std::vector<Point3> &points = loft.rings.emplace_back ();
		for (const Point2 &p : plan)
			points.push_back ({p[0], p[1], z});
	};
	ring (below, z0);
	ring (above, edge);
	if (edge < z1)
		ring (above, z1);
	const Matter matter = MatterArgument (call, 0);
	std::vector<Point3> normals = PrismNormals (above, {1.0, 0.0, 0.0}, {0.0, 1.0, 0.0}, {0.0, 0.0, 1.0});
	// Biseaux : normale de l'arete, inclinee du retrait de `dessous`.
	const double sense = SignedArea (above) < 0.0 ? -1.0 : 1.0;
	for (std::size_t i = 0; i < above.size (); ++i)
	{
		const Point2 &p = above[i], &q = above[(i + 1) % above.size ()], &r = below[i];
		const double du = q[0] - p[0], dv = q[1] - p[1], length = std::hypot (du, dv);
		const Point2 n = {sense * dv / length, -sense * du / length};
		const double out1 = (p[0] - r[0]) * n[0] + (p[1] - r[1]) * n[1], rise = edge - z0, slant = std::hypot (rise, out1);
		normals.push_back ({n[0] * rise / slant, n[1] * rise / slant, -out1 / slant});
	}
	const std::unique_ptr<Mesh> mesh = LoftMesh (loft);
	Uniform (out, *mesh, matter, romanesque::PlanarUv (*mesh, normals));
}

// Solide de revolution d'axe vertical (x, y).
void DoTurned (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const double x = Value (call, "x"), y = Value (call, "y");
	const std::vector<Point2> section = DirectSection (call, "section");
	const Matter matter = MatterArgument (call, 0);
	classical::RevolveOptions options;
	options.segments = Segments (call);
	romanesque::UvMap uv;
	const std::unique_ptr<Mesh> mesh = Geometry (call, [&] { return classical::RevolveSection (section, options, &uv.ofFace); });
	MoveAxis (*mesh, x, y);
	uv.surfaces = RevolvedSurfaces (section, x, y);
	Uniform (out, *mesh, matter, std::move (uv));
}

// Chapiteau : coupes circulaires de l'astragale, puis corbeille developpable du dernier cercle a un carre, puis de.
void DoCapital (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const double x = Value (call, "x"), y = Value (call, "y"), half = Positive (call, "demiCote"), die = Value (call, "de"), head = Value (call, "tete");
	const std::vector<Point2> astragal = Points (call, "astragale");
	const int segments = Segments (call);
	for (std::size_t i = 0; i < astragal.size (); ++i)
		if (!(astragal[i][0] > 0.0) || (i > 0 && !(astragal[i - 1][1] < astragal[i][1])))
			Refuse (call, "astragale : rayons > 0 et cotes croissantes attendus");
	if (astragal.empty () || !(astragal.back ()[1] < die) || !(die < head))
		Refuse (call, "astragale < de < tete attendu");
	if (!(astragal.back ()[0] < half))
		Refuse (call, "corbeille qui ne s'evase pas");
	const Matter matter = MatterArgument (call, 0);
	Loft loft;
	romanesque::UvMap uv;
	uv.surfaces = {romanesque::PlaneUv {{0.0, 0.0, -1.0}}, romanesque::PlaneUv {{0.0, 0.0, 1.0}}};
	std::vector<Point2> flat;
	const auto ring = [&] (double z, const std::function<double (double)> &radius) {
		std::vector<Point3> &points = loft.rings.emplace_back ();
		flat.clear ();
		for (int i = 0; i < segments; ++i)
		{
			const double angle = 2.0 * kPi * i / segments, r = radius (angle);
			flat.push_back ({r * std::cos (angle), r * std::sin (angle)});
			points.push_back ({x + flat.back ()[0], y + flat.back ()[1], z});
		}
	};
	const auto fan = [&] {
		std::vector<std::array<unsigned, 3>> triangles;
		for (unsigned i = 1; i + 1 < static_cast<unsigned> (segments); ++i)
			triangles.push_back ({0, i, i + 1});
		return triangles;
	};
	for (const Point2 &p : astragal)
		ring (p[1], [&] (double) { return p[0]; });
	loft.first = fan ();
	loft.strip = static_cast<unsigned> (loft.rings.size () - 1);
	const auto square = [&] (double angle) { return half / std::max (std::fabs (std::cos (angle)), std::fabs (std::sin (angle))); };
	ring (die, square);
	ring (head, square);
	// Les cotes du carre portent des sommets alignes : bandes d'un cote au suivant autour de chaque angle,
	// puis le carre des quatre milieux.
	const unsigned count = static_cast<unsigned> (segments), side = count / 4, corner = side / 2;
	for (unsigned middle = 0; middle < count; middle += side)
		for (unsigned i = 0; i < corner; ++i)
		{
			const unsigned a = middle + i, b = middle + side - i;
			loft.last.push_back ({a, a + 1, b % count});
			if (a + 1 < b - 1)
				loft.last.push_back ({a + 1, b - 1, b % count});
		}
	loft.last.push_back ({0, side, 2 * side});
	loft.last.push_back ({0, 2 * side, 3 * side});
	// Corbeille developpable, donc sans pli : par cote du carre, un triangle plan de sommet le milieu de l'arc ; par
	// angle, un secteur de cone de sommet cet angle. Elle garde les symetries du carre.
	for (unsigned middle = 0; middle < count; middle += side)
	{
		const unsigned next = (middle + side) % count, onSquare = count + middle, angle = onSquare + corner;
		for (unsigned i = 0; i < corner; ++i)
			loft.stripFaces.push_back ({middle, onSquare + i + 1, onSquare + i});
		for (unsigned i = 0; i < side; ++i)
			loft.stripFaces.push_back ({middle + i, (middle + i + 1) % count, angle});
		for (unsigned i = corner; i < side; ++i)
			loft.stripFaces.push_back ({next, count + (middle + i + 1) % count, onSquare + i});
	}
	uv.ofFace.assign (loft.first.size (), 0u);
	uv.ofFace.insert (uv.ofFace.end (), loft.last.size (), 1u);
	std::vector<Point2> profile = astragal;
	profile.insert (profile.end (), {{half, die}, {half, head}});
	for (std::size_t j = 0; j + 1 < profile.size (); ++j)
	{
		const Point2 &p = profile[j], &q = profile[j + 1];
		const double dz = q[1] - p[1];
		uv.surfaces.emplace_back (romanesque::CylinderUv {x, std::max (p[0], q[0]), 1, q[1], std::hypot (q[0] - p[0], dz) / dz, y});
		uv.ofFace.insert (uv.ofFace.end (), 2 * static_cast<std::size_t> (segments), static_cast<unsigned> (uv.surfaces.size () - 1));
	}
	Uniform (out, *LoftMesh (loft), matter, std::move (uv));
}

// Chapiteau cubique : coupes circulaires de l'astragale, sphere du dernier cercle, puis de dont elle arrondit les angles du bas.
// Sphere et de ont le meme axe ; la sphere passe par les quatre angles du de, a la hauteur de son centre, et laisse sur chaque face un
// ecusson demi-circulaire.
void DoCushionCapital (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const double x = Value (call, "x"), y = Value (call, "y"), half = Positive (call, "demiCote"), head = Value (call, "tete");
	const std::vector<Point2> astragal = Points (call, "astragale");
	const unsigned segments = static_cast<unsigned> (Segments (call)), side = segments / 4, levels = std::max (2u, segments / 8);
	for (std::size_t i = 0; i < astragal.size (); ++i)
		if (!(astragal[i][0] > 0.0) || (i > 0 && !(astragal[i - 1][1] < astragal[i][1])))
			Refuse (call, "astragale : rayons > 0 et cotes croissantes attendus");
	if (astragal.empty () || !(astragal.back ()[0] < half))
		Refuse (call, "astragale vide, ou de plus etroit que lui");
	const double foot = astragal.back ()[1], radius = half * std::sqrt (2.0), centre = foot + std::sqrt (radius * radius - astragal.back ()[0] * astragal.back ()[0]);
	if (!(centre < head))
		Refuse (call, "chapiteau trop bas pour son de");
	const Matter matter = MatterArgument (call, 0);

	std::vector<Point3> positions;
	std::vector<std::array<unsigned, 3>> triangles;
	romanesque::UvMap uv;
	const auto add = [&] (double u, double v, double z) {
		positions.push_back ({x + u, y + v, z});
		return static_cast<unsigned> (positions.size () - 1);
	};
	const auto onSurface = [&] (romanesque::UvSurface surface) {
		uv.surfaces.push_back (std::move (surface));
		uv.ofFace.resize (triangles.size (), static_cast<unsigned> (uv.surfaces.size () - 1));
	};
	const auto band = [&] (const Point2 &p, const Point2 &q) {
		const double dz = q[1] - p[1];
		onSurface (romanesque::CylinderUv {x, std::max (p[0], q[0]), 1, q[1], std::hypot (q[0] - p[0], dz) / dz, y});
	};

	// Cercles de l'astragale, puis de la sphere, jusqu'a celui qui touche les faces du de, a la pointe des ecussons.
	const double lowest = std::asin ((centre - foot) / radius), touch = kPi / 4.0;
	std::vector<Point2> circles = astragal;
	const unsigned below = std::max (1u, static_cast<unsigned> (std::ceil ((lowest - touch) / touch * levels)));
	for (unsigned j = 1; j <= below; ++j)
	{
		const double latitude = lowest + (touch - lowest) * j / below;
		circles.push_back ({j == below ? half : radius * std::cos (latitude), centre - (j == below ? half : radius * std::sin (latitude))});
	}
	std::vector<std::vector<unsigned>> rings;
	for (const Point2 &c : circles)
	{
		std::vector<unsigned> &ring = rings.emplace_back ();
		for (unsigned i = 0; i < segments; ++i)
		{
			const Point2 p = romanesque::ArchPoint (1.0, 0.0, static_cast<int> (i % (2 * side)), static_cast<int> (2 * side));
			const double sign = i < 2 * side ? 1.0 : -1.0;
			ring.push_back (add (sign * c[0] * p[0], sign * c[0] * p[1], c[1]));
		}
	}
	for (unsigned i = 1; i + 1 < segments; ++i)
		triangles.push_back ({rings[0][0], rings[0][i + 1], rings[0][i]});
	onSurface (romanesque::PlaneUv {{0.0, 0.0, -1.0}});
	for (std::size_t j = 0; j + 1 < rings.size (); ++j)
	{
		for (unsigned i = 0; i < segments; ++i)
		{
			const unsigned a = rings[j][i], b = rings[j][(i + 1) % segments], c = rings[j + 1][(i + 1) % segments], d = rings[j + 1][i];
			triangles.insert (triangles.end (), {{a, b, c}, {a, c, d}});
		}
		band (circles[j], circles[j + 1]);
	}

	// Au-dessus, par angle du de, un arc de sphere entre deux faces, qui se reduit a cet angle a la hauteur du centre. Les coupes
	// partagent l'ecusson en angles egaux, et les pas d'un arc suivent son ouverture. A la pointe, ou l'ecusson est tangent au cercle
	// du dessous, un triangle n'a la pente de la sphere que si les deux montent du meme pas : d'ou une premiere coupe a un pas de cercle.
	using Arc = std::vector<unsigned>;
	std::array<std::vector<Arc>, 4> arcs;
	std::vector<Point2> sections = {circles.back ()};
	std::vector<Point2> spans = {{0.0, kPi / 2.0}};   // de chaque arc : angle de depart, ouverture
	std::vector<double> reaches = {0.0};               // demi-largeur de l'ecusson
	const unsigned cuts = levels + 1;
	for (unsigned j = 1; j <= cuts; ++j)
	{
		const double phi = j == 1 ? kPi / 2.0 / side : kPi / 2.0 * (j - 1) / levels, below = j == cuts ? 0.0 : half * std::cos (phi);
		reaches.push_back (j == cuts ? half : half * std::sin (phi));
		const double start = std::atan2 (reaches.back (), half);
		spans.push_back ({start, j == cuts ? 0.0 : kPi / 2.0 - 2.0 * start});
		sections.push_back ({std::hypot (half, reaches.back ()), centre - below});
	}
	for (unsigned c = 0; c < 4; ++c)
	{
		const auto turned = [c] (double u, double v) {
			return c == 0 ? Point2 {u, v} : c == 1 ? Point2 {-v, u} : c == 2 ? Point2 {-u, -v} : Point2 {v, -u};
		};
		Arc first;
		for (unsigned i = 0; i <= side; ++i)
			first.push_back (rings.back ()[(c * side + i) % segments]);
		arcs[c].push_back (std::move (first));
		for (unsigned j = 1; j <= cuts; ++j)
		{
			Arc arc;
			const double r = sections[j][0], z = sections[j][1], reach = reaches[j], start = spans[j][0], span = spans[j][1];
			const unsigned steps = std::max (1u, static_cast<unsigned> (side * span / (kPi / 2.0) + 0.5 + 1e-9));
			for (unsigned i = 0; i <= steps; ++i)
			{
				const double angle = start + span * i / steps;
				Point2 p = {r * std::cos (angle), r * std::sin (angle)};
				if (i == 0)
					p = {half, reach};
				else if (i == steps)
					p = {reach, half};
				if (j == cuts)
					p = {half, half};
				const Point2 q = turned (p[0], p[1]);
				arc.push_back (add (q[0], q[1], z));
				if (j == cuts)
					break;
			}
			arcs[c].push_back (std::move (arc));
		}
	}
	for (unsigned j = 0; j < cuts; ++j)
	{
		for (unsigned c = 0; c < 4; ++c)
		{
			const Arc &low = arcs[c][j], &high = arcs[c][j + 1];
			const std::size_t n = low.size () - 1, m = high.size () - 1;
			const auto at = [] (const Point2 &span, std::size_t i, std::size_t steps) { return steps == 0 ? kPi / 4.0 : span[0] + span[1] * static_cast<double> (i) / static_cast<double> (steps); };
			// Des deux diagonales possibles, la plus courte en angle ; a egalite, la premiere, a l'arrondi pres.
			for (std::size_t i = 0, k = 0; i < n || k < m;)
				if (k == m || (i < n && at (spans[j], i + 1, n) - at (spans[j + 1], k, m) <= at (spans[j + 1], k + 1, m) - at (spans[j], i, n) + 1e-9))
				{
					triangles.push_back ({low[i], low[i + 1], high[k]});
					++i;
				}
				else
				{
					triangles.push_back ({low[i], high[k + 1], high[k]});
					++k;
				}
		}
		band (sections[j], sections[j + 1]);
	}

	// Faces : ecusson, puis de ; dessus.
	std::array<unsigned, 4> top {};
	for (unsigned c = 0; c < 4; ++c)
		top[c] = add (c == 0 || c == 3 ? half : -half, c < 2 ? half : -half, head);
	for (unsigned c = 0; c < 4; ++c)
	{
		// Face entre l'angle c - 1, a droite vue de dedans, et l'angle c.
		const unsigned before = (c + 3) % 4;
		const std::vector<Arc> &left = arcs[before], &right = arcs[c];
		for (unsigned j = 0; j < cuts; ++j)
		{
			if (j > 0)
				triangles.push_back ({left[j].back (), right[j].front (), right[j + 1].front ()});
			triangles.push_back ({left[j].back (), right[j + 1].front (), left[j + 1].back ()});
		}
		const unsigned a = left[cuts].back (), b = right[cuts].front ();
		triangles.insert (triangles.end (), {{a, b, top[c]}, {a, top[c], top[before]}});
		onSurface (romanesque::PlaneUv {c == 0 ? Point3 {1.0, 0.0, 0.0} : c == 1 ? Point3 {0.0, 1.0, 0.0} : c == 2 ? Point3 {-1.0, 0.0, 0.0} : Point3 {0.0, -1.0, 0.0}});
	}
	triangles.insert (triangles.end (), {{top[0], top[1], top[2]}, {top[0], top[2], top[3]}});
	onSurface (romanesque::PlaneUv {{0.0, 0.0, 1.0}});
	Uniform (out, *classical::MakeTriangleMesh (positions, triangles), matter, std::move (uv));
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

// Tuile faitiere ou d'aretier, sur l'arete ou deux pans se rejoignent. En coupe, perpendiculairement a
// l'arete, les pans descendent de `pans` par metre ; la section est la meme, a l'echelle de la demi-largeur w :
// demi-ellipse a six facettes, de demi-axes w et max (w, w (pans + kSunk + kCrest)), dont le pied est a
// kSunk w sous les pans, et dessous a cette meme distance d'eux. C'est un demi-cercle tant que son sommet
// passe l'arete de kCrest w.
constexpr unsigned kRidgeFacets = 6;
constexpr double kSunk = 0.125, kCrest = 0.35;

void DoRidgeTile (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const Point3 start = {Value (call, "x0"), Value (call, "y0"), Value (call, "z0")}, end = {Value (call, "x1"), Value (call, "y1"), Value (call, "z1")};
	const double run = std::hypot (end[0] - start[0], end[1] - start[1]), drop = start[2] - end[2], length = std::hypot (run, drop);
	if (!(run > 1e-3))
		Refuse (call, "arete verticale ou nulle");
	const double pans = Positive (call, "pans");
	const std::vector<Point2> profile = Points (call, "profil");
	if (profile.size () < 2)
		Refuse (call, "profil : au moins deux points attendus");
	for (std::size_t i = 0; i < profile.size (); ++i)
		if (!(profile[i][1] > 0.0) || !(profile[i][0] >= 0.0) || !(profile[i][0] <= length + 1e-9) || (i > 0 && !(profile[i - 1][0] < profile[i][0])))
			Refuse (call, "profil : distances croissantes le long de l'arete et demi-largeurs > 0 attendues");
	const int mitre = Given (call, "onglet") ? Count (call, "onglet", 0, 1) : 0;

	const Point3 axis = {(end[0] - start[0]) / length, (end[1] - start[1]) / length, -drop / length};
	const Point3 up = {axis[0] * drop / run, axis[1] * drop / run, run / length};   // perpendiculaire a l'arete, dans son plan vertical
	const Point3 across = {-axis[1] * length / run, axis[0] * length / run, 0.0};    // up x axis
	const double steep = drop / run, secant = std::hypot (1.0, steep);
	const double height = std::max (1.0, pans + kSunk + kCrest);
	std::vector<Point2> unit = {{0.0, -kSunk}};
	std::vector<double> girth = {0.0};   // developpee depuis le premier pied
	for (unsigned i = 0; i <= kRidgeFacets; ++i)
	{
		const double angle = kPi * i / kRidgeFacets;
		unit.push_back ({2 * i == kRidgeFacets ? 0.0 : std::cos (angle), height * std::sin (angle) - pans - kSunk});
		girth.push_back (i == 0 ? 0.0 : girth.back () + std::hypot (unit[i + 1][0] - unit[i][0], unit[i + 1][1] - unit[i][1]));
	}
	Loft loft;
	for (std::size_t j = 0; j < profile.size (); ++j)
	{
		std::vector<Point3> &ring = loft.rings.emplace_back ();
		for (const Point2 &p : unit)
		{
			const double e = p[0] * profile[j][1], n = p[1] * profile[j][1];
			// Onglet : le bout est dans les deux plans verticaux, a 45 degres de l'arete en plan, qui se croisent en `profil`.
			const double s = profile[j][0] - (mitre == 1 && j + 1 == profile.size () ? std::fabs (e) * secant + n * steep : 0.0);
			ring.push_back ({start[0] + axis[0] * s + across[0] * e + up[0] * n, start[1] + axis[1] * s + across[1] * e + up[1] * n,
			                 start[2] + axis[2] * s + up[2] * n});
		}
	}
	const unsigned corners = static_cast<unsigned> (unit.size ());
	for (unsigned i = 1; i + 1 < corners; ++i)
		loft.first.push_back ({0, i, i + 1});
	loft.last = loft.first;
	const std::unique_ptr<Mesh> mesh = LoftMesh (loft);

	romanesque::UvMap uv;
	const unsigned ends = 2 * (corners - 2);
	for (unsigned f = 0; f < mesh->GetNFaces (); ++f)
	{
		std::array<Point3, 3> p;
		for (unsigned k = 0; k < 3; ++k)
		{
			float v[3];
			mesh->GetVertex (static_cast<unsigned> (mesh->GetFaceVertex (f, k)), v);
			p[k] = {v[0], v[1], v[2]};
		}
		const Point3 a = {p[1][0] - p[0][0], p[1][1] - p[0][1], p[1][2] - p[0][2]}, b = {p[2][0] - p[0][0], p[2][1] - p[0][1], p[2][2] - p[0][2]};
		Point3 normal = {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
		const double size = std::sqrt (normal[0] * normal[0] + normal[1] * normal[1] + normal[2] * normal[2]);
		if (!(size > 0.0))
			Refuse (call, "tuile sans longueur");
		for (double &c : normal)
			c /= size;
		const unsigned side = f < ends ? 0 : (f - ends) / 2 % corners, span = f < ends ? 0 : (f - ends) / 2 / corners;
		uv.ofFace.push_back (f);
		if (side == 0 || side + 1 == corners)   // about, dessous
		{
			uv.surfaces.emplace_back (romanesque::PlaneUv {normal});
			continue;
		}
		// Axe d'un couvrant de l'image sur la ligne de crete ; U decroit du premier pied au second.
		romanesque::RidgeUv facet;
		facet.normal = normal;
		facet.axis = axis;
		for (const std::size_t j : {static_cast<std::size_t> (span), static_cast<std::size_t> (span) + 1})
			for (const unsigned i : {side, side + 1})
			{
				for (std::size_t k = 0; k < 3; ++k)
					facet.point[k] += loft.rings[j][i][k] / 4.0;
				facet.girth += (girth.back () / 2.0 - girth[i]) * profile[j][1] / 4.0;
			}
		facet.girth += romanesque::kTileChannelMeters / 2.0;
		uv.surfaces.emplace_back (facet);
	}
	Uniform (out, *mesh, Matter::Tile, std::move (uv));
}

// Ecart de demi-largeur sous lequel la dalle de la tour affleure celle de la nef ;
// celui de la grammaire (`affleurement`).
constexpr double kFlushSlack = 1e-3;   // m

void DoGround (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const double west = Value (call, "ouest"), east = Value (call, "est"), half = Positive (call, "demiLargeur");
	const double radius = Positive (call, "rayon"), centre = Value (call, "centre");
	const bool lateral = Group (call, {"axeLateral", "rayonLateral"});
	const double sideAxis = lateral ? Positive (call, "axeLateral") : 0.0, sideRadius = lateral ? Positive (call, "rayonLateral") : 0.0;
	const double towerWest = Value (call, "tourOuest"), tower = Positive (call, "demiTour");
	const double thickness = Positive (call, "epaisseur");
	const int segments = Segments (call);
	const bool square = Given (call, "profondeur");
	const double depth = square ? Positive (call, "profondeur") : 0.0;
	const double reach = east - centre;
	if (!(west < centre) || !(reach >= 0.0) || !(reach < (square ? depth : radius)) || !(radius <= half) || !(tower <= half + kFlushSlack))
		Refuse (call, "emprises de la nef, du chevet et de la tour incompatibles");
	if (lateral && (!(reach < sideRadius) || !(sideAxis + sideRadius <= half) || !(sideAxis > std::fabs (radius - sideRadius)) ||
	                !(sideAxis * sideAxis + radius * radius > sideRadius * sideRadius)))
		Refuse (call, "saillie laterale hors du bout de la nef, ou confondue avec celle du chevet");
	if (square && (lateral || !(radius < half)))
		Refuse (call, "saillie rectangulaire confondue avec la nef, ou donnee avec des saillies laterales");

	// Moitie nord, du chevet vers l'ouest ; la moitie sud en est l'image.
	std::vector<Point2> north;
	const double start = square ? 0.0 : std::acos (reach / radius);
	const int n = segments / 4;
	// Arc d'axe (centre, y), de l'angle `from`, exclu, a `to`.
	const auto arc = [&] (double y, double r, double from, double to) {
		const int steps = std::max (1, static_cast<int> (std::ceil (n * (to - from) / std::acos (reach / r) - 1e-9)));
		for (int j = 1; j <= steps; ++j)
		{
			const double theta = from + (to - from) * j / steps;
			north.push_back ({centre + r * std::cos (theta), y + r * std::sin (theta)});
		}
	};
	if (square)
		north = {{centre + depth, radius}, {east, radius}};
	else if (lateral)
	{
		// Point commun aux deux grands cercles, s'il est au-dela du bout de la nef.
		const double yCross = (sideAxis * sideAxis + radius * radius - sideRadius * sideRadius) / (2.0 * sideAxis);
		const double xCross = radius > yCross ? std::sqrt (radius * radius - yCross * yCross) : 0.0, sideStart = std::acos (reach / sideRadius);
		if (xCross > reach)
		{
			arc (0.0, radius, 0.0, std::atan2 (yCross, xCross));
			arc (sideAxis, sideRadius, std::atan2 (yCross - sideAxis, xCross), sideStart);
		}
		else
		{
			arc (0.0, radius, 0.0, start);
			north.back ()[0] = east;
			const double side = sideAxis - sideRadius * std::sin (sideStart);
			if (side - north.back ()[1] > kFlushSlack)
				north.push_back ({east, side});
			arc (sideAxis, sideRadius, -sideStart, sideStart);
		}
	}
	else
		arc (0.0, radius, 0.0, start);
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
	std::vector<Point2> outline;
	if (!square)
		outline.push_back ({centre + radius, 0.0});
	outline.insert (outline.end (), north.begin (), north.end ());
	for (std::size_t i = north.size (); i-- > 0;)
		outline.push_back ({north[i][0], -north[i][1]});
	const std::unique_ptr<Mesh> mesh =
	    Geometry (call, [&] { return classical::detail::PrismMesh (outline, classical::detail::Extrusion::AlongZ, -thickness, 0.0); });
	romanesque::UvMap uv = romanesque::PlanarUv (*mesh, PrismNormals (outline, {1.0, 0.0, 0.0}, {0.0, 1.0, 0.0}, {0.0, 0.0, 1.0}));
	// Chant des saillies de l'est : les faces verticales au-dela de la dalle de la nef, chacune sur le cercle qui la porte.
	const unsigned rounds = static_cast<unsigned> (uv.surfaces.size ());
	uv.surfaces.emplace_back (romanesque::CylinderUv {centre, radius, 1});
	if (lateral)
		for (const double y : {-sideAxis, sideAxis})
			uv.surfaces.emplace_back (romanesque::CylinderUv {centre, sideRadius, 1, 0.0, 1.0, y});
	for (unsigned f = 0; f < (square ? 0u : mesh->GetNFaces ()); ++f)
	{
		double x = 0.0, y = 0.0, least = 1.0, most = -1.0;
		for (unsigned k = 0; k < 3; ++k)
		{
			float p[3];
			mesh->GetVertex (static_cast<unsigned> (mesh->GetFaceVertex (f, k)), p);
			x += p[0] / 3.0;
			y += p[1] / 3.0;
			least = std::min (least, static_cast<double> (p[2]));
			most = std::max (most, static_cast<double> (p[2]));
		}
		if (!(most > least) || !(x > east + kFlushSlack))
			continue;
		const auto off = [&] (double axis, double r) { return std::fabs (std::hypot (x - centre, y - axis) - r); };
		const bool onSide = lateral && off (std::copysign (sideAxis, y), sideRadius) < off (0.0, radius);
		uv.ofFace[f] = rounds + (onSide ? (y < 0.0 ? 1u : 2u) : 0u);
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
	     Key ("hauteurFenetre", "m", false), Key ("ebrasement", "ratio", false), Key ("tableau", "ratio", false), Key ("ecartFenetres", "m", false),
	     Key ("fenetresHautes", "1", false), Key ("hauteurFenetreHaute", "m", false),
	     Key ("cloches", "m", false, ArgumentForm::Polygon), Key ("largeurCloche", "m", false),
	     Key ("hauteurCloche", "m", false), Key ("arcades", "m", false, ArgumentForm::Polygon), Key ("largeurArcade", "m", false),
	     Key ("hauteurArcade", "m", false), Key ("ecartArcades", "m", false), Key ("arcadesOuvertes", "1", false), Key ("oculus", "m", false, ArgumentForm::Polygon),
	     Key ("rayonOculus", "m", false), Key ("nombreOculus", "1", false), Key ("largeurPortail", "m", false), Key ("hauteurPortail", "m", false),
	     Key ("ressauts", "1", false), Key ("ressaut", "m", false), Key ("ecartPortail", "m", false), Key ("abside", "m", false),
	     Key ("sousToit", "m", false), Key ("sousLigne", "m", false, ArgumentForm::Polygon), Key ("nombreSousLigne", "1", false), Key ("anneauArcades", "m", false),
	     Key ("champs", "m", false, ArgumentForm::Polygon), Key ("nombreChamps", "1", false), Key ("largeurChamp", "m", false), Key ("hauteurChamp", "m", false),
	     Key ("arceaux", "1", false), Key ("retraitChamp", "m", false), Key ("exterieur", "1", false),
	     Key ("horsToit", "m", false, ArgumentForm::Polygon), Key ("nombreHorsToit", "1", false)},
	    DoWall);
	wall.positional = {PositionalParameter (Genre::Str), PositionalParameter (Genre::Str)};
	l.terminals.push_back (std::move (wall));
	l.terminals.push_back (Terminal ("abside",
	                                 {Key ("rayon", "m"), Key ("epaisseur", "m"), Key ("hauteur", "m"), Key ("centre", "m"), Key ("centreY", "m", false),
	                                  Key ("fenetres", "1"), Key ("pas", "deg"), Key ("appui", "m"), Key ("largeurFenetre", "m"),
	                                  Key ("hauteurFenetre", "m"), Key ("ebrasement", "ratio"), Key ("tableau", "ratio"),
	                                  Key ("ecartFenetres", "m", false), Key ("segments", "1"), Key ("exterieur", "1", false)},
	                                 DoApse));
	l.terminals.push_back (Terminal ("couronnement",
	                                 {Key ("rayon", "m"), Key ("epaisseur", "m"), Key ("naissance", "m"), Key ("sommet", "m"),
	                                  Key ("pente", "ratio"), Key ("debord", "m"), Key ("tuile", "m"), Key ("centre", "m"), Key ("centreY", "m", false),
	                                  Key ("segments", "1"), Key ("exterieur", "1", false)},
	                                 DoCrown));
	TerminalDeclaration prism =
	    Terminal ("prisme", {Key ("section", "m", true, ArgumentForm::Polygon), Key ("debut", "m"), Key ("fin", "m"), Key ("deroule", "1", false)}, DoPrism);
	prism.positional = {PositionalParameter (Genre::Str)};
	l.terminals.push_back (std::move (prism));
	TerminalDeclaration groin = Terminal ("aretes",
	                                      {Key ("debut", "m"), Key ("fin", "m"), Key ("axe", "m"), Key ("demiLargeur", "m"), Key ("naissance", "m"),
	                                       Key ("lunettes", "m", true, ArgumentForm::Polygon), Key ("epaisseur", "m"), Key ("prise", "m"), Key ("segments", "1")},
	                                      DoGroinVault);
	groin.positional = {PositionalParameter (Genre::Str)};
	l.terminals.push_back (std::move (groin));
	l.terminals.push_back (Terminal ("bois",
	                                 {Key ("section", "m", true, ArgumentForm::Polygon), Key ("debut", "m"), Key ("fin", "m"),
	                                  Key ("fil", "ratio", false, ArgumentForm::Polygon), Key ("versNord", "1", false)},
	                                 DoTimber));
	TerminalDeclaration moulding = Terminal ("moulure",
	                                         {Key ("position", "m"), Key ("section", "m", true, ArgumentForm::Polygon), Key ("debut", "m"),
	                                          Key ("fin", "m"), Key ("ongletDebut", "1", false), Key ("ongletFin", "1", false)},
	                                         DoMoulding);
	moulding.positional = {PositionalParameter (Genre::Str), PositionalParameter (Genre::Str)};
	l.terminals.push_back (std::move (moulding));
	TerminalDeclaration corbel = Terminal (
	    "corbeau", {Key ("section", "m", true, ArgumentForm::Polygon), Key ("centre", "m"), Key ("centreY", "m", false), Key ("azimut", "deg"), Key ("largeur", "m")}, DoCorbel);
	corbel.positional = {PositionalParameter (Genre::Str)};
	l.terminals.push_back (std::move (corbel));
	TerminalDeclaration ring =
	    Terminal ("anneau", {Key ("section", "m", true, ArgumentForm::Polygon), Key ("centre", "m"), Key ("centreY", "m", false), Key ("segments", "1")}, DoRing);
	ring.positional = {PositionalParameter (Genre::Str)};
	l.terminals.push_back (std::move (ring));
	TerminalDeclaration voussoir = Terminal ("claveau",
	                                         {Key ("position", "m"), Key ("axe", "m"), Key ("naissance", "m"), Key ("rayon", "m"), Key ("hauteur", "m"),
	                                          Key ("rang", "1"), Key ("nombre", "1"), Key ("joint", "m"), Key ("saillie", "m"), Key ("segments", "1"), Key ("ecart", "m", false),
	                                          Key ("centre", "m", false), Key ("centreY", "m", false), Key ("azimut", "deg", false), Key ("prise", "m", false)},
	                                         DoVoussoir);
	voussoir.positional = {PositionalParameter (Genre::Str), PositionalParameter (Genre::Str)};
	l.terminals.push_back (std::move (voussoir));
	TerminalDeclaration jambStone = Terminal ("piedroit",
	                                          {Key ("position", "m"), Key ("bord", "m"), Key ("longueur", "m"), Key ("pied", "m"), Key ("tete", "m"),
	                                           Key ("saillie", "m"), Key ("centre", "m", false), Key ("centreY", "m", false), Key ("azimut", "deg", false), Key ("prise", "m", false)},
	                                          DoJambStone);
	jambStone.positional = {PositionalParameter (Genre::Str), PositionalParameter (Genre::Str)};
	l.terminals.push_back (std::move (jambStone));
	TerminalDeclaration quoin = Terminal ("harpe",
	                                      {Key ("x", "m"), Key ("y", "m"), Key ("sensX", "1"), Key ("sensY", "1"), Key ("longueurX", "m"),
	                                       Key ("longueurY", "m"), Key ("pied", "m"), Key ("tete", "m"), Key ("saillie", "m")},
	                                      DoQuoin);
	quoin.positional = {PositionalParameter (Genre::Str)};
	l.terminals.push_back (std::move (quoin));
	const auto stone = [&l] (const char *name, std::vector<NamedParameter> named, PiecesFunction pieces, std::size_t positional) {
		TerminalDeclaration t = Terminal (name, std::move (named), std::move (pieces));
		t.positional.assign (positional, PositionalParameter (Genre::Str));
		l.terminals.push_back (std::move (t));
	};
	stone ("archivolte", {Key ("position", "m"), Key ("axe", "m"), Key ("naissance", "m"), Key ("section", "m", true, ArgumentForm::Polygon), Key ("segments", "1"),
	                      Key ("ecart", "m", false)},
	       DoArchivolt, 2);
	stone ("linteau",
	       {Key ("position", "m"), Key ("axe", "m"), Key ("naissance", "m"), Key ("rayon", "m"), Key ("milieu", "m"), Key ("about", "m"), Key ("encastrement", "m"),
	        Key ("profondeur", "m"), Key ("epaisseur", "m")},
	       DoLintel, 2);
	stone ("tympan",
	       {Key ("position", "m"), Key ("axe", "m"), Key ("naissance", "m"), Key ("rayon", "m"), Key ("milieu", "m"), Key ("about", "m"), Key ("encastrement", "m"),
	        Key ("profondeur", "m"), Key ("epaisseur", "m"), Key ("segments", "1")},
	       DoTympanum, 2);
	stone ("panneau",
	       {Key ("position", "m"), Key ("u0", "m"), Key ("u1", "m"), Key ("pied", "m"), Key ("tete", "m"), Key ("profondeur", "m"), Key ("epaisseur", "m"),
	        Key ("axe", "m", false), Key ("naissance", "m", false), Key ("rayon", "m", false), Key ("ecart", "m", false), Key ("segments", "1", false),
	        Key ("centre", "m", false), Key ("centreY", "m", false), Key ("azimut", "deg", false), Key ("debout", "1", false)},
	       DoPanel, 2);
	stone ("arcature", {Key ("position", "m"), Key ("contour", "m", true, ArgumentForm::Polygon), Key ("saillie", "m")}, DoArcading, 2);
	stone ("assise",
	       {Key ("dessous", "m", true, ArgumentForm::Polygon), Key ("dessus", "m", true, ArgumentForm::Polygon), Key ("pied", "m"), Key ("arete", "m", false),
	        Key ("tete", "m")},
	       DoCourse, 1);
	stone ("tournee", {Key ("section", "m", true, ArgumentForm::Polygon), Key ("x", "m"), Key ("y", "m"), Key ("segments", "1")}, DoTurned, 1);
	stone ("chapiteau",
	       {Key ("x", "m"), Key ("y", "m"), Key ("astragale", "m", true, ArgumentForm::Polygon), Key ("demiCote", "m"), Key ("de", "m"), Key ("tete", "m"),
	        Key ("segments", "1")},
	       DoCapital, 1);
	stone ("cubique",
	       {Key ("x", "m"), Key ("y", "m"), Key ("astragale", "m", true, ArgumentForm::Polygon), Key ("demiCote", "m"), Key ("tete", "m"), Key ("segments", "1")},
	       DoCushionCapital, 1);
	TerminalDeclaration box = Terminal (
	    "boite", {Key ("x0", "m"), Key ("x1", "m"), Key ("y0", "m"), Key ("y1", "m"), Key ("z0", "m"), Key ("z1", "m")}, DoBox);
	box.positional = {PositionalParameter (Genre::Str)};
	l.terminals.push_back (std::move (box));
	l.terminals.push_back (Terminal (
	    "pyramide", {Key ("centre", "m"), Key ("demiCote", "m"), Key ("pied", "m"), Key ("bandeau", "m"), Key ("pente", "ratio")},
	    DoPyramid));
	l.terminals.push_back (Terminal ("faitiere",
	                                 {Key ("x0", "m"), Key ("y0", "m"), Key ("z0", "m"), Key ("x1", "m"), Key ("y1", "m"), Key ("z1", "m"),
	                                  Key ("pans", "ratio"), Key ("profil", "m", true, ArgumentForm::Polygon), Key ("onglet", "1", false)},
	                                 DoRidgeTile));
	l.terminals.push_back (Terminal ("sol",
	                                 {Key ("ouest", "m"), Key ("est", "m"), Key ("demiLargeur", "m"), Key ("rayon", "m"),
	                                  Key ("centre", "m"), Key ("profondeur", "m", false), Key ("axeLateral", "m", false), Key ("rayonLateral", "m", false), Key ("tourOuest", "m"), Key ("demiTour", "m"), Key ("epaisseur", "m"),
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

std::shared_ptr<const GrammarTree> RomanesqueVaultedGrammar ()
{
	static const std::shared_ptr<const GrammarTree> grammar =
	    LoadRomanGrammar (RomanesqueVaultedGrammarText (), "embedded:grammar_romanesque_vaulted.grammar");
	return grammar;
}

std::shared_ptr<const GrammarTree> RomanesqueProvenceGrammar ()
{
	static const std::shared_ptr<const GrammarTree> grammar =
	    LoadRomanGrammar (RomanesqueProvenceGrammarText (), "embedded:grammar_romanesque_provence.grammar");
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
