#include <cgarchi/shape_grammar_rose.h>

#include <any>
#include <cmath>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>

#include <cgarchi/gothic_rose.h>

#include "architecture_gothic_detail.h"
#include "clipper2/clipper.h"
#include "contour_validation.h"
#include "mesh.h"
#include "polygon_extrude.h"

namespace cgarchi::shape_grammar
{

namespace
{

constexpr int kMaxCount = 1 << 20;

constexpr double PowerOfTen (int exponent)
{
	double p = 1.0;
	for (int k = 0; k < (exponent < 0 ? -exponent : exponent); ++k)
		p *= 10.0;
	return exponent < 0 ? 1.0 / p : p;
}

// Hauteur minimale d'un ecoincon ajoure (rayon_exterieur moins la distance de
// son sommet bas a l'origine), unites canoniques : diametre de l'ouverture de
// la garde de rose.pierre, 2 kGothicGuardGridSteps pas de la grille du booleen
// (1e-kGothicClipperPrecision). Un ecoincon moins haut tombe (FeatureDropped)
// plutot que d'etre efface sans trace par l'accrochage de rose.pierre a cette
// grille. La borne est suffisante, pas necessaire : des vides de 0,036 de haut
// gardent leur trou (journal de gothic_rose_windows_implementation.md, par.
// 1.25).
constexpr double kMinSpandrelHeight = 2.0 * kGothicGuardGridSteps / PowerOfTen (kGothicClipperPrecision);

enum class SectorKind { Compartment, Pair, Spandrels };

// Objet rose.secteur : anneaux sur l'axe +Y, role de leurs champs, terminal qui
// l'a rendu, compartiment de la couronne qui l'a construit (tete apres la
// chute, compte, rayons et membre en unites canoniques ; rayon_interieur nul
// pour une paire). rose.couple lit le compartiment interieur (RF-13, RF-14),
// rose.ecoincon la tete et le compte de la paire (RF-16).
struct SectorObject
{
	rose::RoseSector       sector;
	RoseFieldRole          role = RoseFieldRole::Compartment;
	SectorKind             kind = SectorKind::Compartment;
	rose::CompartmentShape shape;
};

[[noreturn]] void Refuse (const TerminalCall &call, const std::string &motif)
{
	throw std::invalid_argument (call.terminal + " : " + motif);
}

// Contexte de l'appel ; refus si l'hote n'en donne pas (RF-1).
RoseDerivationContext &ContextOf (const TerminalCall &call)
{
	if (!call.context || !call.context->has_value ())
		Refuse (call, "contexte RoseDerivationContext absent");
	RoseDerivationContext *const *context = std::any_cast<RoseDerivationContext *> (call.context);
	if (!context || !*context)
		throw std::logic_error (call.terminal + " : contexte autre que RoseDerivationContext *");
	return **context;
}

// Calques canoniques et centres : aucun placement (RF-9).
void RequireIdentity (const TerminalCall &call)
{
	if (!std::get<Volume> (call.shape).frame.identity)
		Refuse (call, "placement non admis (calques canoniques, centres a l'origine)");
}

void RequireBeforeStone (const TerminalCall &call, const RoseDerivationContext &context)
{
	if (context.stoneDone)
		Refuse (call, "appele apres rose.pierre");
}

double Value (const TerminalCall &call, const char *key)
{
	const double v = call.named.at (key).values.at (0);
	if (!std::isfinite (v))
		Refuse (call, std::string (key) + " non fini");
	return v;
}

int Count (const TerminalCall &call, const char *key, int minimum)
{
	const double v = Value (call, key);
	if (v < minimum || v > kMaxCount)
		Refuse (call, std::string (key) + " hors de [" + std::to_string (minimum) + ", " + std::to_string (kMaxCount) + "]");
	return static_cast<int> (v);
}

int Level (const TerminalCall &call)
{
	if (call.named.find ("niveau") == call.named.end ())
		return 0;
	return Count (call, "niveau", 0);
}

// Appel d'une construction de gothic_rose.h : son refus porte le nom du
// terminal.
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

void AddField (RoseDerivationContext &context, GothicRing ring, RoseFieldRole role, int level)
{
	context.vertices.layers += ring.size ();
	RoseField field;
	field.ring = std::move (ring);
	field.role = role;
	field.level = level;
	field.index = context.fields.size ();
	context.fields.push_back (std::move (field));
}

std::string Defects (const ContourValidationReport &check)
{
	std::ostringstream os;
	for (std::size_t k = 0; k < kContourDefectCount; ++k)
		if (check.counts[k])
			os << ' ' << ContourDefectName (static_cast<ContourDefect> (k)) << '=' << check.counts[k];
	if (check.truncated)
		os << " (validation tronquee)";
	return os.str ();
}

void DoFrame (const TerminalCall &call, PieceOutput &)
{
	RoseDerivationContext &context = ContextOf (call);
	RequireIdentity (call);
	RequireBeforeStone (call, context);
	if (context.scale)
		Refuse (call, "deja appele");
	const double diameter = Value (call, "diametre");
	const int count = Count (call, "compte", 1);
	const double phase = Value (call, "phase");
	const double scale = Geometry (call, [&] { return rose::scaleOf (diameter); });
	rose::RoseRing ring = Geometry (call, [&] { return rose::circleRing (rose::kCanonicalRadius, count, phase); });
	context.scale = scale;
	context.vertices.layers += ring.points.size ();
	context.frame = std::move (ring.points);
}

void DoEye (const TerminalCall &call, PieceOutput &)
{
	RoseDerivationContext &context = ContextOf (call);
	RequireIdentity (call);
	RequireBeforeStone (call, context);
	const double radius = Value (call, "rayon");
	if (!(radius > 0.0 && radius < 0.5))
		Refuse (call, "rayon hors de ]0, 0,5[");
	const int count = Count (call, "compte", 1);
	const double phase = Value (call, "phase");
	const int level = Level (call);
	rose::RoseRing ring =
	    Geometry (call, [&] { return rose::circleRing (radius * rose::kCanonicalDiameter, count, phase); });
	AddField (context, std::move (ring.points), RoseFieldRole::Eye, level);
}

// Valeur de tete (argument positionnel `index`) de rose.compartiment et de
// rose.couple, sans ses lobes.
rose::HeadShape ReadHead (const TerminalCall &call, std::size_t index)
{
	const std::string &head = call.positional.at (index).string;
	rose::HeadShape shape;
	if (head == "plein_cintre")
		shape.head = rose::Head::Round;
	else if (head == "brisee")
		shape.head = rose::Head::Pointed;
	else if (head == "trilobee")
		shape.head = rose::Head::Trefoil;
	else if (head == "trilobee_piedroits")
		shape.jambs = true;
	else
		Refuse (call, "tete \"" + head + "\" inconnue (plein_cintre, brisee, trilobee, trilobee_piedroits)");
	return shape;
}

// RF-11 : lobe et recouvrement requis pour trilobee_piedroits, ignores pour
// les autres tetes.
void ReadLobes (const TerminalCall &call, rose::HeadShape &shape)
{
	if (!shape.jambs)
		return;
	for (const char *key : {"lobe", "recouvrement"})
		if (call.named.find (key) == call.named.end ())
			Refuse (call, std::string (key) + " requis pour trilobee_piedroits");
	shape.lobes.lobe = Value (call, "lobe");
	shape.lobes.overlap = Value (call, "recouvrement");
}

// Chute d'une tete trilobee (C1, C1-P) dont le lobe, de rayon `lobe`, est
// trop petit pour le membre : plein cintre, FeatureDropped (parametre "tete").
// Rend vrai si la tete tombe.
bool DropHead (RoseDerivationContext &context, rose::HeadShape &shape, double lobe, double member)
{
	if (!(shape.jambs || shape.head == rose::Head::Trefoil) || rose::trefoilLobeFits (lobe, member))
		return false;
	std::ostringstream os;
	os << (shape.jambs ? "tete trilobee a piedroits abandonnee" : "tete trilobee abandonnee")
	   << " pour le plein cintre : lobe de rayon " << lobe << " < " << rose::kTrefoilMinLobeToMember << " x membre (" << member
	   << ")";
	context.report.Record (GothicBuildWarning::FeatureDropped, "tete", os.str ());
	shape = rose::HeadShape {};
	return true;
}

const SectorObject &SectorOf (const TerminalCall &call)
{
	const auto *object = std::any_cast<std::shared_ptr<const SectorObject>> (&call.positional.at (0).object);
	if (!object || !*object)
		throw std::logic_error (call.terminal + " : objet de type inattendu");
	return **object;
}

void DoCompartment (const TerminalCall &call, PieceOutput &out)
{
	RoseDerivationContext &context = ContextOf (call);
	RequireIdentity (call);
	rose::HeadShape head = ReadHead (call, 0);
	const int count = Count (call, "compte", 3);
	const double inner = Value (call, "rayon_interieur");
	const double outer = Value (call, "rayon_exterieur");
	const double member = Value (call, "membre");
	if (!(inner >= 0.0 && inner < outer && outer <= 0.5))
		Refuse (call, "rayons hors de 0 <= rayon_interieur < rayon_exterieur <= 0,5");
	if (member < 0.0)
		Refuse (call, "membre < 0");
	const double d = rose::kCanonicalDiameter;
	rose::CompartmentShape shape;
	shape.count = count;
	shape.innerRadius = inner * d;
	shape.outerRadius = outer * d;
	shape.memberWidth = member * d;
	if (head.head == rose::Head::Trefoil && !head.jambs)
		DropHead (context, head,
		          Geometry (call, [&] { return rose::trefoilLobeRadius (count, inner * d, outer * d, member * d); }),
		          member * d);
	ReadLobes (call, head);
	shape.head = head;
	rose::RoseRing ring = Geometry (call, [&] { return rose::compartment (shape); });
	// C1-P : premier arc, lobe lateral droit, de rayon r.
	if (head.jambs && DropHead (context, shape.head, ring.arcs.front ().radius, member * d))
		ring = Geometry (call, [&] { return rose::compartment (shape); });
	auto sector = std::make_shared<SectorObject> ();
	sector->sector.rings.push_back (std::move (ring));
	sector->role = RoseFieldRole::Compartment;
	sector->kind = SectorKind::Compartment;
	sector->shape = shape;
	out.Object (std::shared_ptr<const SectorObject> (std::move (sector)));
}

void DoPose (const TerminalCall &call, PieceOutput &)
{
	RoseDerivationContext &context = ContextOf (call);
	RequireIdentity (call);
	RequireBeforeStone (call, context);
	const SectorObject &object = SectorOf (call);
	const double angle = Value (call, "angle");
	const int level = Level (call);
	if (object.sector.rings.empty ())
		return;
	rose::RoseSector placed = Geometry (call, [&] { return rose::posed (object.sector, angle); });
	for (rose::RoseRing &ring : placed.rings)
		AddField (context, std::move (ring.points), object.role, level);
}

void DoPair (const TerminalCall &call, PieceOutput &out)
{
	RoseDerivationContext &context = ContextOf (call);
	RequireIdentity (call);
	const SectorObject &inner = SectorOf (call);
	if (inner.kind != SectorKind::Compartment)
		Refuse (call, "si : secteur qui n'est pas un compartiment (objet de rose.compartiment attendu)");
	rose::HeadShape head = ReadHead (call, 1);
	const int count = Count (call, "compte", 3);
	if (count != 2 * inner.shape.count)
		Refuse (call, "compte = " + std::to_string (count) + " different de 2 x compte du compartiment interieur (" +
		                  std::to_string (inner.shape.count) + ")");
	const double outer = Value (call, "rayon_exterieur");
	const double arcature = Value (call, "arcature");
	const double member = Value (call, "membre");
	if (!(outer > 0.0 && outer <= 0.5))
		Refuse (call, "rayon_exterieur hors de ]0, 0,5]");
	if (!(arcature > 0.0))
		Refuse (call, "arcature <= 0");
	if (member < 0.0)
		Refuse (call, "membre < 0");
	ReadLobes (call, head);
	const double d = rose::kCanonicalDiameter;
	DropHead (context, head, Geometry (call, [&] { return rose::headLobeRadius (head, count, outer * d, member * d); }),
	          member * d);
	auto sector = std::make_shared<SectorObject> ();
	sector->sector =
	    Geometry (call, [&] { return rose::offsetPair (inner.shape, head, count, outer * d, member * d, arcature * d); });
	sector->role = RoseFieldRole::Compartment;
	sector->kind = SectorKind::Pair;
	sector->shape.head = head;
	sector->shape.count = count;
	sector->shape.outerRadius = outer * d;
	sector->shape.memberWidth = member * d;
	out.Object (std::shared_ptr<const SectorObject> (std::move (sector)));
}

void DoSpandrel (const TerminalCall &call, PieceOutput &out)
{
	RoseDerivationContext &context = ContextOf (call);
	RequireIdentity (call);
	const SectorObject &pair = SectorOf (call);
	if (pair.kind != SectorKind::Pair)
		Refuse (call, "sp : secteur qui n'est pas une paire (objet de rose.couple attendu)");
	const double outer = Value (call, "rayon_exterieur");
	const double member = Value (call, "membre");
	if (!(outer > 0.0 && outer <= 0.5))
		Refuse (call, "rayon_exterieur hors de ]0, 0,5]");
	if (member < 0.0)
		Refuse (call, "membre < 0");
	const double d = rose::kCanonicalDiameter;
	const rose::CompartmentShape &p = pair.shape;
	auto sector = std::make_shared<SectorObject> ();
	sector->sector = Geometry (call, [&] {
		return rose::pairSpandrels (p.head, p.count, p.outerRadius, p.memberWidth, outer * d, member * d);
	});
	if (sector->sector.rings.empty ())
	{
		std::ostringstream os;
		os << "ecoincons ajoures abandonnes : les tetes dilatees de " << member * d
		   << " se rejoignent au-dela du cercle de rayon " << outer * d << " ou sur lui, a " << rose::kOffsetTolerance
		   << " pres";
		context.report.Record (GothicBuildWarning::FeatureDropped, "ecoincons", os.str ());
	}
	else
	{
		double low = outer * d;
		for (const Vector2d &q : sector->sector.rings.front ().points)
			low = std::fmin (low, std::hypot (q.x, q.y));
		if (outer * d - low < kMinSpandrelHeight)
		{
			std::ostringstream os;
			os << "ecoincons ajoures abandonnes : hauteur " << outer * d - low << " < " << kMinSpandrelHeight
			   << " (diametre de l'ouverture de la garde de rose.pierre)";
			context.report.Record (GothicBuildWarning::FeatureDropped, "ecoincons", os.str ());
			sector->sector.rings.clear ();
		}
	}
	sector->role = RoseFieldRole::Spandrel;
	sector->kind = SectorKind::Spandrels;
	sector->shape = p;
	out.Object (std::shared_ptr<const SectorObject> (std::move (sector)));
}

void DoStone (const TerminalCall &call, PieceOutput &)
{
	RoseDerivationContext &context = ContextOf (call);
	RequireIdentity (call);
	if (context.stoneDone)
		Refuse (call, "deja appele");
	if (!context.scale)
		Refuse (call, "rose.cadre absent");

	GothicStoneInput input;
	input.frame = context.frame;
	input.voids.reserve (context.fields.size ());
	for (const RoseField &f : context.fields)
		input.voids.push_back (f.ring);
	bool guardApplied = false;
	GothicGuardOutcome outcome = GothicGuardOutcome::NotNeeded;
	std::vector<GothicRing> stone =
	    buildGothicStoneRegion (input, kGothicClipperPrecision, kGothicGuardGridSteps, &guardApplied, &outcome);

	GothicBuildReport &report = context.report;
	if (guardApplied)
		report.Record (GothicBuildWarning::MorphologicalGuard);
	if (outcome == GothicGuardOutcome::ClosingFallback)
		report.Record (GothicBuildWarning::GuardClosingFallback, std::string (),
		               "garde : l'ouverture puis la fermeture laissaient un defaut, fermeture seule retenue");
	else if (outcome == GothicGuardOutcome::Insufficient)
		report.Record (GothicBuildWarning::GuardInsufficient, std::string (), "garde : la pierre garde un defaut de contour");
	if (stone.empty ())
		report.Record (GothicBuildWarning::RegionInvalid, std::string (), "pierre vide : le cadre est entierement evide");
	else if (const ContourValidationReport check = ValidateContours (gothicRegionToContours (stone)); !check.IsValid ())
		report.Record (GothicBuildWarning::RegionInvalid, std::string (), "pierre, apres le booleen et la garde :" + Defects (check));

	Clipper2Lib::PathsD frame {gothic::detail::toPathD (context.frame)};
	Clipper2Lib::PathsD solid;
	solid.reserve (stone.size ());
	for (const GothicRing &r : stone)
		solid.push_back (gothic::detail::toPathD (r));
	const Clipper2Lib::PathsD glass =
	    Clipper2Lib::Difference (frame, solid, Clipper2Lib::FillRule::NonZero, kGothicClipperPrecision);

	context.glass.clear ();
	for (const Clipper2Lib::PathD &p : glass)
		context.glass.push_back (gothic::detail::fromPathD (p));
	context.vertices.stone = 0;
	for (const GothicRing &r : stone)
		context.vertices.stone += r.size ();
	context.stone = std::move (stone);
	context.guard = outcome;
	context.stoneDone = true;
}

void DoExtrusion (const TerminalCall &call, PieceOutput &out)
{
	RoseDerivationContext &context = ContextOf (call);
	RequireIdentity (call);
	if (!context.stoneDone)
		Refuse (call, "appele avant rose.pierre");
	if (context.extrusionDone)
		Refuse (call, "deja appele");
	const double thickness = Value (call, "epaisseur");
	if (!(thickness > 0.0))
		Refuse (call, "epaisseur <= 0");
	if (context.stone.empty ())
		Refuse (call, "pierre vide");

	const double scale = *context.scale;
	std::vector<GothicRing> scaled = context.stone;
	for (GothicRing &r : scaled)
		for (Vector2d &p : r)
			p = Vector2d (p.x * scale, p.y * scale);
	Polygon2 polygon = gothicRegionToPolygon2 (scaled);
	Mesh piece;
	try
	{
		extrudeToMesh (polygon, piece, 0.0, thickness);
	}
	catch (const std::runtime_error &e)
	{
		Refuse (call, std::string ("extrusion : ") + e.what ());
	}
	for (unsigned f = 0; f < piece.GetNFaces (); ++f)
		if (piece.GetFaceNVertices (f) != 3)
			Refuse (call, "extrusion : face " + std::to_string (f) + " non triangulee");
	context.vertices.mesh = piece.GetNVertices ();
	context.extrusionDone = true;
	out.Piece (piece, std::any ());
}

TerminalDeclaration Terminal (std::string name, std::vector<PositionalParameter> positional,
                              std::vector<NamedParameter> named, PiecesFunction f)
{
	TerminalDeclaration t;
	t.name = std::move (name);
	t.positional = std::move (positional);
	t.named = std::move (named);
	t.pieces = std::move (f);
	return t;
}

NamedParameter Key (const char *key, const char *unit, bool required = true)
{
	return {key, unit, required, {ArgumentForm::Expr}};
}

bool IsInstantiationCategory (ErrorCategory c)
{
	return c == ErrorCategory::ParametreInconnu || c == ErrorCategory::ParametreType ||
	       c == ErrorCategory::ParametreDomaine || c == ErrorCategory::Contrainte;
}

} // namespace

LibraryDeclaration RoseLibrary ()
{
	LibraryDeclaration l;
	l.name = "rose";
	const NamedParameter count = Key ("compte", "1"), phase = Key ("phase", "deg"), level = Key ("niveau", "1", false);
	l.terminals.push_back (Terminal ("cadre", {}, {Key ("diametre", "m"), count, phase}, DoFrame));
	l.terminals.push_back (Terminal ("oeil", {}, {Key ("rayon", "ratio"), count, phase, level}, DoEye));
	TerminalDeclaration compartment =
	    Terminal ("compartiment", {PositionalParameter (Genre::Str)},
	              {count, Key ("rayon_interieur", "ratio"), Key ("rayon_exterieur", "ratio"), Key ("membre", "ratio"),
	               Key ("lobe", "ratio", false), Key ("recouvrement", "ratio", false)},
	              DoCompartment);
	compartment.object = "secteur";
	l.terminals.push_back (std::move (compartment));
	TerminalDeclaration pair =
	    Terminal ("couple", {ObjectParameter ("secteur"), PositionalParameter (Genre::Str)},
	              {count, Key ("rayon_exterieur", "ratio"), Key ("arcature", "ratio"), Key ("membre", "ratio"),
	               Key ("lobe", "ratio", false), Key ("recouvrement", "ratio", false)},
	              DoPair);
	pair.object = "secteur";
	l.terminals.push_back (std::move (pair));
	TerminalDeclaration spandrel = Terminal ("ecoincon", {ObjectParameter ("secteur")},
	                                         {Key ("rayon_exterieur", "ratio"), Key ("membre", "ratio")}, DoSpandrel);
	spandrel.object = "secteur";
	l.terminals.push_back (std::move (spandrel));
	l.terminals.push_back (Terminal ("pose", {ObjectParameter ("secteur")}, {Key ("angle", "deg"), level}, DoPose));
	l.terminals.push_back (Terminal ("pierre", {}, {}, DoStone));
	l.terminals.push_back (Terminal ("extrusion", {}, {Key ("epaisseur", "m")}, DoExtrusion));
	return l;
}

std::shared_ptr<const GrammarTree> LoadRoseGrammar (std::string_view text, const std::string &source)
{
	auto registry = std::make_shared<LibraryRegistry> ();
	registry->Add (RoseLibrary ());
	return LoadGrammar (text, source, registry);
}

std::shared_ptr<const GrammarTree> RoseWheelGrammar ()
{
	static const std::shared_ptr<const GrammarTree> grammar =
	    LoadRoseGrammar (RoseWheelGrammarText (), "embedded:grammar_rose_wheel.grammar");
	return grammar;
}

std::shared_ptr<const GrammarTree> RoseZonesGrammar ()
{
	static const std::shared_ptr<const GrammarTree> grammar =
	    LoadRoseGrammar (RoseZonesGrammarText (), "embedded:grammar_rose_zones.grammar");
	return grammar;
}

std::shared_ptr<const GrammarTree> EmbeddedRoseGrammar (std::string_view id)
{
	for (const std::shared_ptr<const GrammarTree> &grammar : {RoseWheelGrammar (), RoseZonesGrammar ()})
		if (grammar->id == id)
			return grammar;
	return nullptr;
}

bool UsesRose (const GrammarTree &grammar)
{
	for (const Located &u : grammar.uses)
		if (u.name == "rose")
			return true;
	return false;
}

bool FinishRoseDerivation (RoseDerivationContext &context)
{
	if (!context.stoneDone)
	{
		context.report.Record (GothicBuildError::ConstructionFailed, std::string (), "rose.pierre absent");
		return false;
	}
	if (!context.extrusionDone)
		return false;
	if (context.report.Count (GothicBuildWarning::RegionInvalid) > 0)
		context.report.Record (GothicBuildError::MeshNotStrict, std::string (), "pierre invalide extrudee");
	return true;
}

RoseDerivation::RoseDerivation () = default;
RoseDerivation::RoseDerivation (RoseDerivation &&) noexcept = default;
RoseDerivation &RoseDerivation::operator= (RoseDerivation &&) noexcept = default;
RoseDerivation::~RoseDerivation () = default;

RoseDerivation DeriveRose (const std::shared_ptr<const GrammarTree> &grammar, const GrammarParameters &parameters)
{
	RoseDerivation result;
	RoseDerivationContext &context = result.layers;
	std::any any (&context);
	MeshSink sink;
	try
	{
		Derive (Instantiate (grammar, parameters), sink, any);
	}
	catch (const GrammarError &e)
	{
		if (IsInstantiationCategory (e.Category ()))
			context.report.Record (GothicBuildError::InvalidParameter, e.Subject (), e.what ());
		else
			context.report.Record (GothicBuildError::ConstructionFailed, std::string (), e.what ());
		return result;
	}
	if (FinishRoseDerivation (context))
	{
		result.mesh = std::make_unique<Mesh> ();
		sink.MoveInto (*result.mesh);
	}
	return result;
}

RoseDerivation DeriveRose (const GrammarParameters &parameters)
{
	return DeriveRose (RoseWheelGrammar (), parameters);
}

} // namespace cgarchi::shape_grammar
