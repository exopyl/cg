#include <cgarchi/shape_grammar_tholos.h>

#include <algorithm>
#include <any>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <cgarchi/classical_column_detail.h>
#include <cgarchi/classical_mesh.h>
#include <cgarchi/classical_orders.h>
#include <cgarchi/classical_revolve.h>
#include <cgarchi/classical_tholos.h>

#include "mesh.h"

namespace cgarchi::shape_grammar
{

namespace
{

using Matter = classical::PlainMatter;

constexpr double kPi = 3.14159265358979323846;
constexpr int    kMaxColumns = 4096;
constexpr int    kMaxSegments = classical::kMaxRevolveSegments;
constexpr double kShaftTopSlack = 1e-12;   // relatif a la hauteur du profil
// Ecart admis, en pas de la grille angulaire de la revolution, entre un axe
// de colonne et le sommet le plus proche (TH-3) ; meme seuil que les secteurs
// de RevolveSection.
constexpr double kGridSlack = 1e-9;
// Hauteur minimale de l'intrados d'une coupole, relative a la plus grande
// |z| de la coupole : 8 ulp float au moins, le sommet de l'intrados restant
// distinct du dessus de l'appui une fois arrondi en float ; les premiers rangs
// du meridien peuvent partager la cote float de l'appui (TH-25, Dt-239).
constexpr double kFlatIntradosSlack = 8.0 * std::numeric_limits<float>::epsilon ();
// Ecart relatif admis entre la face exterieure d'un piedestal et le bord de
// son appui : arrondis double des soustractions de la grammaire (TH-30).
constexpr double kContactSlack = 1e-12;

// Objet tholos.colonne : maillage construit une fois et cotes lues sur la
// colonne construite (m).
struct ColumnObject
{
	std::shared_ptr<const Mesh> mesh;
	double                      halfPlinth = 0.0;
	double                      planReach = 0.0;      // max sqrt (x^2 + y^2) des sommets
	double                      top = 0.0;            // ancre hauteur
	double                      shaftTopRadius = 0.0; // ancre rayonHaut
	double                      diameter = 0.0;       // 2 x module (float) de la construction
};

// Objet tholos.anneau : anneau regulier de `columns` colonnes, axe de la
// colonne k a `radius` de l'axe du temple, a l'angle phase + 360 k / columns
// degres, pied des colonnes a z = foot ; plinthes controlees une fois (TH-9).
struct RingObject
{
	std::shared_ptr<const ColumnObject> column;
	double                              radius = 0.0;
	double                              phase = 0.0;   // deg, dans [0, 360)
	double                              foot = 0.0;    // z du pied des colonnes (m, TH-30)
	int                                 columns = 0;
};

// Objet appui, rendu par tholos.entablement, tholos.mur et tholos.tambour :
// anneau de la piece et dessus de sa section (TH-15, TH-22).
struct SupportObject
{
	std::shared_ptr<const RingObject> ring;
	double                            top = 0.0;        // z du dessus (m)
	double                            topInner = 0.0;   // plus petit rayon du dessus (m)
	double                            topOuter = 0.0;   // plus grand rayon du dessus (m)
	double                            innerApothem = 0.0;   // distance de l'axe au polygone interieur de la piece et des appuis qu'elle prolonge (m)
	const char                       *name = "";       // complement de nom dans les refus : "de la corniche"
};

void AnchorSupport (PieceOutput &out, const SupportObject &support)
{
	out.Anchor ("sommet", support.top);
	out.Anchor ("dessusInterieur", support.topInner);
	out.Anchor ("dessusExterieur", support.topOuter);
}

[[noreturn]] void Refuse (const TerminalCall &call, const std::string &motif)
{
	throw std::invalid_argument (call.terminal + " : " + motif);
}

std::string Number (double x)
{
	char buffer[32];
	std::snprintf (buffer, sizeof buffer, "%.9g", x);
	return buffer;
}

// Ecriture la plus courte qui relit le meme double (17 chiffres au plus) :
// deux bornes de contact distinctes s'ecrivent toujours differemment.
std::string Exact (double x)
{
	char buffer[32];
	for (int digits = 1; digits <= 17; ++digits)
	{
		std::snprintf (buffer, sizeof buffer, "%.*g", digits, x);
		if (std::strtod (buffer, nullptr) == x)
			break;
	}
	return buffer;
}

// Pieces construites dans le repere du temple (TH-1).
void RequireIdentity (const TerminalCall &call)
{
	if (!std::get<Volume> (call.shape).frame.identity)
		Refuse (call, "placement non admis (pieces construites dans le repere du temple)");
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
		Refuse (call, std::string (key) + " = " + Number (v) + " <= 0");
	return v;
}

// Valeur > 0 convertie en float : refusee si sa conversion n'est pas un float
// positif fini (au-dela de FLT_MAX, ou arrondie a 0).
float PositiveFloat (const TerminalCall &call, const char *key)
{
	const double v = Positive (call, key);
	if (v > static_cast<double> (std::numeric_limits<float>::max ()) || !(static_cast<float> (v) > 0.f))
		Refuse (call, std::string (key) + " = " + Number (v) + " hors des float positifs finis");
	return static_cast<float> (v);
}

int Count (const TerminalCall &call, const char *key, int minimum, int maximum)
{
	const double v = Value (call, key);
	if (v < minimum || v > maximum)
		Refuse (call, std::string (key) + " = " + Number (v) + " hors de [" + std::to_string (minimum) + ", " +
		                  std::to_string (maximum) + "]");
	return static_cast<int> (v);
}

// Appel d'une construction de cgarchi : son refus, faute d'une derivation
// imbriquee comprise (GrammarError), devient un refus du terminal.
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
	catch (const std::runtime_error &e)
	{
		Refuse (call, e.what ());
	}
}

// Rotation d'angle `degrees` autour de Z, sens direct (TH-1) : reduction par
// std::fmod, conversion par pi / 180, en double.
struct Rotation
{
	double c = 1.0, s = 0.0;

	explicit Rotation (double degrees)
	{
		const double radians = std::fmod (degrees, 360.0) * (kPi / 180.0);
		c = std::cos (radians);
		s = std::sin (radians);
	}

	std::array<double, 2> Apply (double x, double y) const { return {c * x - s * y, s * x + c * y}; }
};

// Rotation de la pose k de l'anneau (TH-2) : angle phase + 360 k / n, en
// double, moins 90 degres (objet construit sur +Y).
Rotation PoseRotation (const RingObject &ring, int k)
{
	const double angle = ring.phase + 360.0 * k / ring.columns;
	return Rotation (angle - 90.0);
}

// x est-il un double dont la conversion en float est finie ?
bool FloatFinite (double x)
{
	return std::fabs (x) <= static_cast<double> (std::numeric_limits<float>::max ());
}

// Les carres de demi-cote h, centres sur +Y a la distance r de l'axe, l'un
// tel quel, l'autre tourne de `alpha` radians autour de Z, ont-ils un point
// interieur commun ? Separation exacte sur les quatre normales des cotes ; un
// contact sans recouvrement n'en est pas un.
bool SquaresOverlap (double r, double h, double alpha)
{
	const double ca = std::cos (alpha), sa = std::sin (alpha);
	const std::array<double, 2> a {0.0, r};
	const std::array<double, 2> b {-sa * r, ca * r};
	const std::array<std::array<double, 2>, 2> sidesA {{{1.0, 0.0}, {0.0, 1.0}}};
	const std::array<std::array<double, 2>, 2> sidesB {{{ca, sa}, {-sa, ca}}};
	const auto dot = [] (const std::array<double, 2> &u, const std::array<double, 2> &v) { return u[0] * v[0] + u[1] * v[1]; };
	const std::array<double, 2> d {b[0] - a[0], b[1] - a[1]};
	for (const auto &sides : {sidesA, sidesB})
		for (const std::array<double, 2> &u : sides)
		{
			const double extent = h * (std::fabs (dot (u, sidesA[0])) + std::fabs (dot (u, sidesA[1])) +
			                           std::fabs (dot (u, sidesB[0])) + std::fabs (dot (u, sidesB[1])));
			if (std::fabs (dot (u, d)) >= extent)
				return false;
		}
	return true;
}

template <typename T>
const std::shared_ptr<const T> &ObjectOf (const TerminalCall &call)
{
	const auto *object = std::any_cast<std::shared_ptr<const T>> (&call.positional.at (0).object);
	if (!object || !*object)
		throw std::logic_error (call.terminal + " : objet de type inattendu");
	return *object;
}

// Options de la revolution complete sur la grille de l'anneau (TH-3) : N plus
// petit multiple de lcm (8, 4 n) >= segments ; refus si les axes de l'anneau
// ne tombent pas sur la grille. `fullTurn` recoit N.
classical::RevolveOptions RingRevolveOptions (const TerminalCall &call, const RingObject &ring, int &fullTurn)
{
	classical::RevolveOptions options;
	options.segments = Count (call, "segments", classical::kMinRevolveSegments, kMaxSegments);
	options.columns = 4 * ring.columns;
	// N multiple de n : l'axe k tombe sur la grille 360 j / N ssi
	// (phase + 360 k / n) N / 360 = phase N / 360 + k N / n est entier, soit ssi
	// phase N / 360 l'est.
	fullTurn = Geometry (call, [&] { return classical::RevolveSegments (options.segments, options.columns); });
	const double step = ring.phase * fullTurn / 360.0;
	if (!(std::fabs (step - std::round (step)) <= kGridSlack))
		Refuse (call, "axes de l'anneau hors de la grille de la revolution : phase x N / 360 = " + Number (step) +
		                  " non entier (phase " + Number (ring.phase) + " deg, N = " + std::to_string (fullTurn) + ")");
	return options;
}

// Piece de revolution complete de `points` : matters[i], matiere de l'arete
// (i, i + 1) de la section (TH-34).
void RevolvedPiece (const TerminalCall &call, const std::vector<classical::SectionPoint> &points,
                    const classical::RevolveOptions &options, const std::vector<Matter> &matters, PieceOutput &out)
{
	std::vector<unsigned> edges;
	const std::unique_ptr<Mesh> mesh = Geometry (call, [&] { return classical::RevolveSection (points, options, &edges); });
	TholosFaceMatters faces;
	faces.reserve (edges.size ());
	for (const unsigned edge : edges)
		faces.push_back (matters.at (edge));
	out.Piece (*mesh, std::move (faces));
}

// Revolution complete de `points` sur la grille de l'anneau (TH-3), une piece.
// Rend N, nombre de segments du tour.
int RevolveOnRing (const TerminalCall &call, const RingObject &ring, const std::vector<classical::SectionPoint> &points,
                   const std::vector<Matter> &matters, PieceOutput &out)
{
	int fullTurn = 0;
	const classical::RevolveOptions options = RingRevolveOptions (call, ring, fullTurn);
	RevolvedPiece (call, points, options, matters, out);
	return fullTurn;
}

// Piece d'une seule matiere.
void UniformPiece (PieceOutput &out, const Mesh &mesh, Matter matter)
{
	out.Piece (mesh, TholosFaceMatters (mesh.GetNFaces (), matter));
}

// Argument positionnel `rank` : un nom de matiere pour toute la section, ou un par
// arete, separes par une espace.
std::vector<Matter> SectionMatters (const TerminalCall &call, std::size_t rank, std::size_t edgeCount)
{
	std::vector<Matter> matters;
	std::istringstream names (call.positional.at (rank).string);
	for (std::string name; names >> name;)
	{
		const auto known = std::find_if (classical::kPlainMatters.begin (), classical::kPlainMatters.end (),
		                                 [&name] (Matter m) { return name == classical::PlainMatterName (m); });
		if (known == classical::kPlainMatters.end ())
			Refuse (call, "matiere \"" + name + "\" inconnue");
		matters.push_back (*known);
	}
	if (matters.size () == 1)
		matters.resize (edgeCount, matters.front ());
	if (matters.size () != edgeCount)
		Refuse (call, std::to_string (matters.size ()) + " matieres pour une section de " + std::to_string (edgeCount) +
		                  " aretes (une seule, ou une par arete)");
	return matters;
}

void DoRevolution (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const RingObject &ring = *ObjectOf<RingObject> (call);
	const NamedValue &section = call.named.at ("section");
	if (section.values.size () != section.h.size ())
		Refuse (call, "section : u et h de longueurs differentes");
	std::vector<classical::SectionPoint> points (section.values.size ());
	for (std::size_t i = 0; i < points.size (); ++i)
		points[i] = {section.values[i], section.h[i]};
	RevolveOnRing (call, ring, points, SectionMatters (call, 1, points.size ()), out);
}

// Entablement de l'anneau (TH-14) : pied sur le haut de la colonne posee
// (pied de l'anneau + hauteur de la colonne construite, TH-30), saillies
// reportees depuis son rayon du haut du fut, plan de symetrie sur le cercle
// des axes.
void DoEntablature (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const RingObject &ring = *ObjectOf<RingObject> (call);
	const std::string &face = call.positional.at (1).string;
	classical::TholosEntablatureSettings settings;
	if (face == "symetrique")
		settings.face = classical::TholosEntablatureFace::Symmetric;
	else if (face == "dos_plan")
		settings.face = classical::TholosEntablatureFace::FlatBack;
	else
		Refuse (call, "face \"" + face + "\" inconnue (symetrique, dos_plan)");
	const ColumnObject &column = *ring.column;
	settings.diameter = column.diameter;
	settings.axisRadius = ring.radius;
	settings.shaftTopRadius = column.shaftTopRadius;
	settings.foot = ring.foot + column.top;
	if (call.named.count ("frise"))
		settings.friezeFactor = Positive (call, "frise");
	const std::vector<classical::SectionPoint> points =
	    Geometry (call, [&] { return classical::TholosEntablatureSection (settings); });
	const int fullTurn = RevolveOnRing (call, ring, points, std::vector<Matter> (points.size (), Matter::Marble), out);

	// Dessus de la section (TH-15) : sommets a la plus grande cote.
	auto object = std::make_shared<SupportObject> ();
	object->ring = ObjectOf<RingObject> (call);
	object->name = "de la corniche";
	object->top = -std::numeric_limits<double>::infinity ();
	for (const classical::SectionPoint &p : points)
		object->top = std::max (object->top, p[1]);
	object->topInner = std::numeric_limits<double>::infinity ();
	object->topOuter = -std::numeric_limits<double>::infinity ();
	for (const classical::SectionPoint &p : points)
		if (p[1] == object->top)
		{
			object->topInner = std::min (object->topInner, p[0]);
			object->topOuter = std::max (object->topOuter, p[0]);
		}
	// N-gone regulier des sommets du rayon minimal de la section.
	double innermost = std::numeric_limits<double>::infinity ();
	for (const classical::SectionPoint &p : points)
		innermost = std::min (innermost, p[0]);
	object->innerApothem = innermost * std::cos (kPi / fullTurn);
	AnchorSupport (out, *object);
	out.Object (std::shared_ptr<const SupportObject> (std::move (object)));
}

// Mur a baie (TH-21) : du pied au dessus de l'appui, sur la grille de son
// anneau ; il doit passer en dedans des plinthes de l'anneau et en dedans du
// polygone interieur de l'appui (il monte jusqu'a lui sans y entrer) : tous
// ses sommets sont sur des cercles de rayon <= exterieur, la condition
// exterieur < apotheme de l'appui suffit quels que soient les N des pieces.
// L'apotheme d'un appui couvre aussi les pieces qu'il prolonge : celle d'un
// tambour est bornee par celle de son appui ; celle d'un mur l'est deja
// (apotheme du mur <= interieur < exterieur < apotheme de son appui).
void DoWall (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const SupportObject &support = *ObjectOf<SupportObject> (call);
	classical::TholosWallSettings settings;
	settings.innerRadius = Positive (call, "interieur");
	settings.outerRadius = Positive (call, "exterieur");
	settings.foot = Value (call, "pied");
	settings.top = support.top;
	settings.bayWidth = Positive (call, "largeurBaie");
	settings.bayHeight = Positive (call, "hauteurBaie");
	settings.bayAngle = std::fmod (Value (call, "angleBaie"), 360.0) * (kPi / 180.0);
	const RingObject &ring = *support.ring;
	const double plinths = ring.radius - ring.column->halfPlinth;
	if (!(settings.outerRadius < plinths))
		Refuse (call, "mur qui toucherait les plinthes : rayon exterieur " + Exact (settings.outerRadius) +
		                  " m, cote interieur des plinthes a " + Exact (plinths) + " m de l'axe");
	if (!(settings.outerRadius < support.innerApothem))
		Refuse (call, std::string ("mur qui entrerait dans l'appui ") + support.name + " : rayon exterieur " +
		                  Exact (settings.outerRadius) + " m, dessus " + support.name + " de r = " +
		                  Exact (support.topInner) + " a " + Exact (support.topOuter) + " m, polygone interieur a " +
		                  Exact (support.innerApothem) + " m de l'axe");
	int fullTurn = 0;
	RingRevolveOptions (call, ring, fullTurn);
	settings.fullTurnSegments = fullTurn;
	std::vector<classical::TholosWallFace> roles;
	const std::unique_ptr<Mesh> mesh = Geometry (call, [&] { return classical::TholosWallMesh (settings, &roles); });
	const double apothem = Geometry (call, [&] { return classical::TholosWallInnerApothem (settings); });
	TholosFaceMatters matters;
	matters.reserve (roles.size ());
	for (const classical::TholosWallFace role : roles)
		matters.push_back (role == classical::TholosWallFace::Inner ? Matter::Plaster : Matter::CutStone);
	out.Piece (*mesh, std::move (matters));

	auto object = std::make_shared<SupportObject> ();
	object->ring = support.ring;
	object->name = "du mur";
	object->top = settings.top;
	object->topInner = settings.innerRadius;
	object->topOuter = settings.outerRadius;
	object->innerApothem = apothem;
	AnchorSupport (out, *object);
	out.Object (std::shared_ptr<const SupportObject> (std::move (object)));
}

// Tambour (TH-22) : anneau du dessus de l'appui, de `hauteur` au-dessus, sur
// la grille de son anneau. Un mur pose sur le tambour monte de son pied au
// dessus du tambour et traverse donc aussi l'appui du tambour : l'apotheme
// publiee est la plus petite de celle du tambour et de celle de son appui.
void DoDrum (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const SupportObject &support = *ObjectOf<SupportObject> (call);
	const double height = Positive (call, "hauteur");
	const double z0 = support.top, z1 = support.top + height;
	const std::vector<classical::SectionPoint> points = {
	    {support.topInner, z0}, {support.topOuter, z0}, {support.topOuter, z1}, {support.topInner, z1}};
	const std::vector<Matter> matters = {Matter::CutStone, Matter::CutStone, Matter::CutStone, Matter::Plaster};
	const int fullTurn = RevolveOnRing (call, *support.ring, points, matters, out);

	auto object = std::make_shared<SupportObject> ();
	object->ring = support.ring;
	object->name = "du tambour";
	object->top = z1;
	object->topInner = support.topInner;
	object->topOuter = support.topOuter;
	object->innerApothem = std::min (support.innerApothem, support.topInner * std::cos (kPi / fullTurn));
	AnchorSupport (out, *object);
	out.Object (std::shared_ptr<const SupportObject> (std::move (object)));
}

// Coupole (TH-16, TH-25) : quart de couronne elliptique de centre (0, dessus
// de l'appui), demi-axes (rayon, hauteur) a l'extrados et (rayon - epaisseur,
// hauteur - epaisseur) a l'intrados, meridien de N / 4 segments, tourne sur
// la grille de l'anneau de l'appui ; sa base doit reposer sur le dessus de
// l'appui (corniche au monoptere, tambour au periptere). Sans `hauteur`,
// hauteur = rayon : demi-sphere.
void DoDome (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const SupportObject &support = *ObjectOf<SupportObject> (call);
	const double outer = Positive (call, "rayon");
	const double thickness = Positive (call, "epaisseur");
	if (!(thickness < outer))
		Refuse (call, "epaisseur = " + Number (thickness) + " >= rayon = " + Number (outer));
	const double height = call.named.count ("hauteur") ? Positive (call, "hauteur") : outer;
	if (!(thickness < height))
		Refuse (call, "epaisseur = " + Number (thickness) + " >= hauteur = " + Number (height));
	const double inner = outer - thickness;
	const double innerHeight = height - thickness;
	const double zScale = std::max (std::fabs (support.top), std::fabs (support.top + height));
	if (!(innerHeight > kFlatIntradosSlack * zScale))
		Refuse (call, "intrados aplati : hauteur - epaisseur = " + Number (innerHeight) + " m, au plus 8 FLT_EPSILON x cote " +
		                  Number (zScale) + " m = " + Number (kFlatIntradosSlack * zScale) +
		                  " m (resolution float de la coupole)");
	if (inner < support.topInner || outer > support.topOuter)
		Refuse (call, std::string ("coupole hors de l'appui ") + support.name + " : base de r = " + Exact (inner) + " a " +
		                  Exact (outer) + " m, dessus " + support.name + " de r = " + Exact (support.topInner) + " a " +
		                  Exact (support.topOuter) + " m");

	int fullTurn = 0;
	const classical::RevolveOptions options = RingRevolveOptions (call, *support.ring, fullTurn);
	// Meridien de M = N / 4 segments : 2 M - 1 aretes hors de l'axe (2 N faces
	// chacune) et 2 aretes touchant l'axe (N faces chacune), soit N^2 faces.
	// Refusee avant construction au-dela de la limite de faces par defaut d'une
	// derivation (une limite plus large passee a Derive n'est pas visible ici).
	const std::size_t faces = static_cast<std::size_t> (fullTurn) * static_cast<std::size_t> (fullTurn);
	const std::size_t faceLimit = DerivationLimits ().faces;
	if (faces > faceLimit)
		Refuse (call, "coupole de N^2 = " + std::to_string (faces) + " faces, au-dela de la limite de " +
		                  std::to_string (faceLimit) + " faces d'une derivation (segments = " +
		                  std::to_string (options.segments) + ", N = " + std::to_string (fullTurn) + ")");
	// N multiple de 8 : le meridien a le pas angulaire 2 pi / N du tour.
	const int meridian = fullTurn / 4;
	const double z0 = support.top;
	std::vector<classical::SectionPoint> points;
	points.reserve (2 * static_cast<std::size_t> (meridian) + 2);
	// Base et extrados en tuile, intrados en enduit.
	std::vector<Matter> matters;
	matters.reserve (points.capacity ());
	points.push_back ({inner, z0});
	points.push_back ({outer, z0});
	for (int j = 1; j < meridian; ++j)
	{
		const double phi = (kPi / 2.0) * j / meridian;
		points.push_back ({outer * std::cos (phi), z0 + height * std::sin (phi)});
	}
	// Sommets d'axe ecrits r = 0 (TH-5).
	points.push_back ({0.0, z0 + height});
	matters.assign (points.size (), Matter::Tile);
	points.push_back ({0.0, z0 + innerHeight});
	for (int j = meridian - 1; j >= 1; --j)
	{
		const double phi = (kPi / 2.0) * j / meridian;
		points.push_back ({inner * std::cos (phi), z0 + innerHeight * std::sin (phi)});
	}
	matters.resize (points.size (), Matter::Plaster);
	RevolvedPiece (call, points, options, matters, out);
	out.Anchor ("sommet", z0 + height);
}

classical::Order OrderOf (const TerminalCall &call)
{
	const std::string &word = call.positional.at (0).string;
	if (word == "ionique")
		return classical::Order::Ionic;
	if (word == "corinthien")
		return classical::Order::Corinthian;
	Refuse (call, "ordre \"" + word + "\" inconnu (ionique, corinthien)");
}

void DoColumn (const TerminalCall &call, PieceOutput &out, const TholosColumnBuilder &build)
{
	RequireIdentity (call);
	ClassicalColumnSettings settings;
	settings.source = static_cast<int> (classical::OrderSource::Vignole);
	settings.order = static_cast<int> (OrderOf (call));
	settings.module = PositiveFloat (call, "module");
	settings.slenderness = PositiveFloat (call, "elancement");

	classical::ColumnProfile profile;
	std::shared_ptr<const Mesh> mesh = Geometry (call, [&] { return build (settings, &profile); });
	if (!mesh)
		throw std::logic_error (call.terminal + " : constructeur de colonne sans maillage");
	const ClassicalColumnLevels levels = Geometry (call, [&] { return ComputeClassicalColumnLevels (settings); });
	const classical::OrderData *order =
	    classical::ClassicalOrders (classical::OrderSource::Vignole).Find (static_cast<classical::Order> (settings.order));
	if (!order)
		throw std::logic_error (call.terminal + " : ordre absent des donnees de Vignole");
	const double scale = classical::detail::LatheScale (*order, settings);

	if (profile.vertices.empty () || profile.vertices.front ().ring.shape != classical::RingShape::Square)
		Refuse (call, "pied de la colonne sans plinthe carree");
	const double halfPlinth = profile.vertices.front ().ring.radius * scale;
	// Rayon du haut du fut : diminution au sommet du fut (ShaftZone::top),
	// rayon de l'anneau du fut a cette cote moins la saillie du conge superieur
	// qui y aboutit.
	const classical::ProfileVertex *shaftTop = nullptr;
	for (const classical::ProfileVertex &v : profile.vertices)
		if (v.member == -1 &&
		    (!shaftTop || std::fabs (v.y - profile.shaft.top) < std::fabs (shaftTop->y - profile.shaft.top)))
			shaftTop = &v;
	if (!shaftTop || !(std::fabs (shaftTop->y - profile.shaft.top) <= kShaftTopSlack * profile.height))
		throw std::logic_error (call.terminal + " : profil sans anneau du fut a ShaftZone::top");

	const double shaftTopRadius = (shaftTop->ring.radius - profile.shaft.topFillet) * scale;

	out.Anchor ("hauteur", levels.top);
	out.Anchor ("hauteurChapiteau", levels.capitalTop - levels.capitalBottom);
	out.Anchor ("demiPlinthe", halfPlinth);
	out.Anchor ("rayonHaut", shaftTopRadius);
	auto object = std::make_shared<ColumnObject> ();
	object->top = levels.top;
	object->shaftTopRadius = shaftTopRadius;
	object->diameter = 2.0 * static_cast<double> (settings.module);
	for (unsigned v = 0; v < mesh->GetNVertices (); ++v)
	{
		float p[3];
		mesh->GetVertex (v, p);
		object->planReach = std::max (object->planReach, std::hypot (static_cast<double> (p[0]), static_cast<double> (p[1])));
	}
	object->mesh = std::move (mesh);
	object->halfPlinth = halfPlinth;
	out.Object (std::shared_ptr<const ColumnObject> (std::move (object)));
}

void DoRing (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	auto ring = std::make_shared<RingObject> ();
	ring->column = ObjectOf<ColumnObject> (call);
	ring->radius = Positive (call, "rayon");
	// Une pose ecrit des float de module au plus (rayon + emprise) (1 + 2^-50),
	// borne de l'arrondi de la rotation en double.
	const double reach = ring->radius + ring->column->planReach;
	if (!(reach * (1.0 + std::ldexp (1.0, -50)) <= static_cast<double> (std::numeric_limits<float>::max ())))
		Refuse (call, "rayon = " + Number (ring->radius) + " : rayon + emprise de la colonne (" + Number (ring->column->planReach) +
		                  " m) hors des float finis");
	// fmod est exact : la phase reduite designe les memes axes.
	double phase = std::fmod (Value (call, "phase"), 360.0);
	if (phase < 0.0)
		phase += 360.0;
	ring->phase = phase < 360.0 ? phase : 0.0;
	ring->columns = Count (call, "colonnes", 1, kMaxColumns);
	if (call.named.count ("pied"))
		ring->foot = Value (call, "pied");
	if (!FloatFinite (std::fabs (ring->foot) + ring->column->top))
		Refuse (call, "pied = " + Number (ring->foot) + " : pied + hauteur de la colonne hors des float finis");

	// Par symetrie de l'anneau, la plinthe 0 contre les n - 1 autres suffit.
	const double halfPlinth = ring->column->halfPlinth;
	for (int j = 1; j < ring->columns; ++j)
		if (SquaresOverlap (ring->radius, halfPlinth, 2.0 * kPi * j / ring->columns))
			Refuse (call, "plinthes qui se recouvriraient : celles des colonnes a " + Number (ring->phase) + " deg et a " +
			                  Number (ring->phase) + " + 360 x " + std::to_string (j) + " / " + std::to_string (ring->columns) +
			                  " deg (demi-cote " + Number (halfPlinth) + " m, rayon " + Number (ring->radius) +
			                  " m)");

	out.Anchor ("colonnes", ring->columns);
	out.Anchor ("rayon", ring->radius);
	out.Anchor ("phase", ring->phase);
	out.Anchor ("pied", ring->foot);
	out.Object (std::shared_ptr<const RingObject> (std::move (ring)));
}

// Colonne k, pied a la cote de l'anneau (TH-30) : un pied a 0 recopie les z
// de la colonne construite.
void DoPose (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const RingObject &ring = *ObjectOf<RingObject> (call);
	const int k = Count (call, "k", 0, ring.columns - 1);

	const Mesh &column = *ring.column->mesh;
	const Rotation rotation = PoseRotation (ring, k);
	Mesh piece (column);
	for (unsigned v = 0; v < piece.GetNVertices (); ++v)
	{
		float p[3];
		column.GetVertex (v, p);
		const std::array<double, 2> q = rotation.Apply (static_cast<double> (p[0]), static_cast<double> (p[1]) + ring.radius);
		const float z = ring.foot == 0.0 ? p[2] : static_cast<float> (static_cast<double> (p[2]) + ring.foot);
		piece.SetVertex (v, static_cast<float> (q[0]), static_cast<float> (q[1]), z);
	}
	UniformPiece (out, piece, Matter::Marble);
}

// Piedestal separe (B6, TH-30) : cube de cote `cote`, de z = pied au pied des
// colonnes de l'anneau, centre sur l'axe k et pose comme la colonne k (TH-2) :
// une face normale au rayon de l'axe, la plinthe de la colonne sur son
// dessus. Refus avant la piece : cube sans hauteur ; cube plus etroit que la
// plinthe (elle deborderait) ; face exterieure au-dela du bord de l'appui
// (rayonAppui, dessus a z = pied) ; cubes de l'anneau qui se recouvriraient
// (controle si le cube est plus large que la plinthe, TH-9 couvrant le cas
// egal).
void DoPedestal (const TerminalCall &call, PieceOutput &out)
{
	RequireIdentity (call);
	const RingObject &ring = *ObjectOf<RingObject> (call);
	const int k = Count (call, "k", 0, ring.columns - 1);
	const double side = Positive (call, "cote");
	const double foot = Value (call, "pied");
	const double support = Positive (call, "rayonAppui");
	const double half = side / 2.0;
	const double halfPlinth = ring.column->halfPlinth;
	const double outerFace = ring.radius + half;
	if (!(foot < ring.foot))
		Refuse (call, "piedestal sans hauteur : pied = " + Exact (foot) + " m, pied des colonnes de l'anneau a " +
		                  Exact (ring.foot) + " m");
	if (half < halfPlinth)
		Refuse (call, "plinthe plus large que le piedestal : cote " + Exact (side) + " m, plinthe de " +
		                  Exact (2.0 * halfPlinth) + " m");
	if (outerFace > support * (1.0 + kContactSlack))
		Refuse (call, "piedestal hors de son appui : face exterieure a " + Exact (outerFace) +
		                  " m de l'axe, bord de l'appui a " + Exact (support) + " m");
	if (!FloatFinite ((ring.radius + half * std::sqrt (2.0)) * (1.0 + std::ldexp (1.0, -50))) || !FloatFinite (foot))
		Refuse (call, "piedestal hors des float finis : cote " + Number (side) + " m, pied " + Number (foot) + " m");
	if (half > halfPlinth)
		for (int j = 1; j < ring.columns; ++j)
			if (SquaresOverlap (ring.radius, half, 2.0 * kPi * j / ring.columns))
				Refuse (call, "piedestaux qui se recouvriraient : ceux des colonnes a " + Number (ring.phase) + " deg et a " +
				                  Number (ring.phase) + " + 360 x " + std::to_string (j) + " / " +
				                  std::to_string (ring.columns) + " deg (cote " + Number (side) + " m, rayon " +
				                  Number (ring.radius) + " m)");

	// Coins dans le repere de la colonne construite sur +Y, sens direct vu
	// d'en haut ; 0-3 au pied, 4-7 au dessus ; normales sortantes.
	const Rotation rotation = PoseRotation (ring, k);
	const std::array<std::array<double, 2>, 4> corners {
	    {{-half, ring.radius - half}, {half, ring.radius - half}, {half, ring.radius + half}, {-half, ring.radius + half}}};
	std::vector<std::array<double, 3>> positions;
	positions.reserve (8);
	for (const double z : {foot, ring.foot})
		for (const std::array<double, 2> &c : corners)
		{
			const std::array<double, 2> q = rotation.Apply (c[0], c[1]);
			positions.push_back ({q[0], q[1], z});
		}
	std::vector<std::array<unsigned, 3>> triangles {{0, 2, 1}, {0, 3, 2}, {4, 5, 6}, {4, 6, 7}};
	for (unsigned i = 0; i < 4; ++i)
	{
		const unsigned j = (i + 1) % 4;
		triangles.push_back ({i, j, j + 4});
		triangles.push_back ({i, j + 4, i + 4});
	}
	UniformPiece (out, *classical::MakeTriangleMesh (positions, triangles), Matter::CutStone);
}

NamedParameter Key (const char *key, const char *unit, ArgumentForm form = ArgumentForm::Expr)
{
	return {key, unit, true, {form}};
}

NamedParameter Optional (const char *key, const char *unit)
{
	return {key, unit, false, {ArgumentForm::Expr}};
}

} // namespace

LibraryDeclaration TholosLibrary ()
{
	return TholosLibrary ([] (const ClassicalColumnSettings &settings, classical::ColumnProfile *profile) {
		return BuildClassicalColumnMesh (settings, profile);
	});
}

LibraryDeclaration TholosLibrary (TholosColumnBuilder build)
{
	if (!build)
		throw std::invalid_argument ("TholosLibrary : constructeur de colonne vide");
	LibraryDeclaration l;
	l.name = "tholos";

	TerminalDeclaration revolution;
	revolution.name = "revolution";
	revolution.positional = {ObjectParameter ("anneau"), PositionalParameter (Genre::Str)};
	revolution.named = {Key ("section", "m", ArgumentForm::Polygon), Key ("segments", "1")};
	revolution.pieces = DoRevolution;
	l.terminals.push_back (std::move (revolution));

	TerminalDeclaration column;
	column.name = "colonne";
	column.positional = {PositionalParameter (Genre::Str)};
	column.named = {Key ("module", "m"), Key ("elancement", "ratio")};
	column.anchorFields = {"hauteur", "hauteurChapiteau", "demiPlinthe", "rayonHaut"};
	column.object = "colonne";
	column.pieces = [build = std::move (build)] (const TerminalCall &call, PieceOutput &out) { DoColumn (call, out, build); };
	l.terminals.push_back (std::move (column));

	TerminalDeclaration ring;
	ring.name = "anneau";
	ring.positional = {ObjectParameter ("colonne")};
	ring.named = {Key ("rayon", "m"), Key ("colonnes", "1"), Key ("phase", "deg"), Optional ("pied", "m")};
	ring.anchorFields = {"colonnes", "rayon", "phase", "pied"};
	ring.object = "anneau";
	ring.pieces = DoRing;
	l.terminals.push_back (std::move (ring));

	TerminalDeclaration pose;
	pose.name = "pose";
	pose.positional = {ObjectParameter ("anneau")};
	pose.named = {Key ("k", "1")};
	pose.pieces = DoPose;
	l.terminals.push_back (std::move (pose));

	TerminalDeclaration pedestal;
	pedestal.name = "piedestal";
	pedestal.positional = {ObjectParameter ("anneau")};
	pedestal.named = {Key ("k", "1"), Key ("cote", "m"), Key ("pied", "m"), Key ("rayonAppui", "m")};
	pedestal.pieces = DoPedestal;
	l.terminals.push_back (std::move (pedestal));

	TerminalDeclaration entablature;
	entablature.name = "entablement";
	entablature.positional = {ObjectParameter ("anneau"), PositionalParameter (Genre::Str)};
	entablature.named = {Key ("segments", "1"), Optional ("frise", "ratio")};
	entablature.anchorFields = {"sommet", "dessusInterieur", "dessusExterieur"};
	entablature.object = "appui";
	entablature.pieces = DoEntablature;
	l.terminals.push_back (std::move (entablature));

	TerminalDeclaration wall;
	wall.name = "mur";
	wall.positional = {ObjectParameter ("appui")};
	wall.named = {Key ("interieur", "m"),   Key ("exterieur", "m"),   Key ("pied", "m"),       Key ("largeurBaie", "m"),
	              Key ("hauteurBaie", "m"), Key ("angleBaie", "deg"), Key ("segments", "1")};
	wall.anchorFields = {"sommet", "dessusInterieur", "dessusExterieur"};
	wall.object = "appui";
	wall.pieces = DoWall;
	l.terminals.push_back (std::move (wall));

	TerminalDeclaration drum;
	drum.name = "tambour";
	drum.positional = {ObjectParameter ("appui")};
	drum.named = {Key ("hauteur", "m"), Key ("segments", "1")};
	drum.anchorFields = {"sommet", "dessusInterieur", "dessusExterieur"};
	drum.object = "appui";
	drum.pieces = DoDrum;
	l.terminals.push_back (std::move (drum));

	TerminalDeclaration dome;
	dome.name = "coupole";
	dome.positional = {ObjectParameter ("appui")};
	dome.named = {Key ("rayon", "m"), Key ("epaisseur", "m"), Key ("segments", "1"), Optional ("hauteur", "m")};
	dome.anchorFields = {"sommet"};
	dome.pieces = DoDome;
	l.terminals.push_back (std::move (dome));
	return l;
}

std::shared_ptr<const GrammarTree> LoadTholosGrammar (std::string_view text, const std::string &source)
{
	auto registry = std::make_shared<LibraryRegistry> ();
	registry->Add (TholosLibrary ());
	return LoadGrammar (text, source, registry);
}

std::shared_ptr<const GrammarTree> TholosGrammar ()
{
	static const std::shared_ptr<const GrammarTree> grammar =
	    LoadTholosGrammar (TholosGrammarText (), "embedded:grammar_tholos.grammar");
	return grammar;
}

std::vector<classical::ClassifiedRange> TholosMatterRanges (const Instance &instance, const std::vector<MeshPart> &parts)
{
	std::vector<classical::ClassifiedRange> ranges;   // une par suite de faces de meme matiere
	const auto choice = instance.parameters.find ("materiaux");
	if (choice == instance.parameters.end () || choice->second != "oui")
		return ranges;
	for (const MeshPart &part : parts)
	{
		const auto *matters = std::any_cast<TholosFaceMatters> (&part.tag);
		if (!matters)
			continue;
		if (matters->size () != part.faceCount)
			throw std::invalid_argument (part.terminal + " : " + std::to_string (matters->size ()) + " matieres pour " +
			                             std::to_string (part.faceCount) + " faces");
		for (unsigned f = 0; f < part.faceCount; ++f)
		{
			if (f == 0 || (*matters)[f] != (*matters)[f - 1])
				ranges.push_back ({part.firstFace + f, 0, classical::PlainMatterName ((*matters)[f])});
			++ranges.back ().faceCount;
		}
	}
	return ranges;
}

void ApplyTholosMaterials (const Instance &instance, const std::vector<MeshPart> &parts, Mesh &mesh)
{
	const std::vector<classical::ClassifiedRange> ranges = TholosMatterRanges (instance, parts);
	classical::ApplyClassMaterials (mesh, ranges.data (), ranges.size (), classical::PlainMatterPalette ());
}

} // namespace cgarchi::shape_grammar
