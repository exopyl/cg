#include <cgarchi/parameterized_classical.h>

#include <algorithm>
#include <array>
#include <charconv>
#include <exception>
#include <string>
#include <string_view>
#include <vector>
#include <memory>
#include <stdexcept>
#include <system_error>
#include <utility>

#include <cgarchi/classical_acanthus.h>
#include <cgarchi/classical_acanthus_detail.h>
#include <cgarchi/classical_column_detail.h>
#include <cgarchi/classical_colonnade.h>
#include <cgarchi/classical_entablature.h>
#include <cgarchi/classical_ionic_capital.h>
#include <cgarchi/classical_lathe.h>
#include <cgarchi/classical_orders.h>
#include <cgarchi/shape_grammar_column.h>
#include "polygon_extrude.h"   // appendMesh

namespace cgarchi
{

namespace
{

// Ramene chaque reglage de valeur finie dans le domaine que son Parameter
// expose : enumerations dans leurs choix, Module, Slenderness, Radial segments,
// Curve segments et Leaf tip overhang dans leurs bornes. Un module, un
// elancement ou un debord NaN reste NaN (std::clamp) ; l'elancement NaN fait
// echouer la construction (ShaftProfile), le debord NaN aussi
// (ColumnMeshParameters).
void ClampClassicalColumnSettings (ClassicalColumnSettings &s)
{
	s.source = std::clamp (s.source, 0, classical::kOrderSourceCount - 1);
	s.order = std::clamp (s.order, 0, classical::kOrderCount - 1);
	s.doricCornice = std::clamp (s.doricCornice, 0, 1);
	s.doricFlutes = std::clamp (s.doricFlutes, 0, 1);
	s.capitalOrnaments = std::clamp (s.capitalOrnaments, 0, kCapitalOrnamentsCount - 1);
	s.module = std::clamp (s.module, kClassicalModuleMin, kClassicalModuleMax);
	s.slenderness = std::clamp (s.slenderness, kClassicalSlendernessMin, kClassicalSlendernessMax);
	s.radialSegments = std::clamp (s.radialSegments, kClassicalRadialSegmentsMin, kClassicalRadialSegmentsMax);
	s.curveSegments = std::clamp (s.curveSegments, kClassicalCurveSegmentsMin, kClassicalCurveSegmentsMax);
	s.beakOverhang = std::clamp (s.beakOverhang, kClassicalBeakOverhangMin, kClassicalBeakOverhangMax);
}

// Conseil de la banniere de la colonnade sur Capital ornaments : un niveau de
// moins (Sculpted : Heavy ; Heavy : Light ; Light : None), si l'ornement du
// chapiteau est construit.
std::string CapitalOrnamentsAdvice (const classical::OrderData &order, const ClassicalColumnSettings &settings)
{
	if (order.order != classical::Order::Corinthian || !settings.volutes)
		return {};
	switch (static_cast<classical::OrnamentDetail> (settings.capitalOrnaments))
	{
	case classical::OrnamentDetail::Sculpted:
		return ", ou regler Capital ornaments a Heavy";
	case classical::OrnamentDetail::Heavy:
		return ", ou regler Capital ornaments a Light";
	case classical::OrnamentDetail::Light:
		return ", ou regler Capital ornaments a None";
	default:
		return {};
	}
}

// Chapiteau d'auteur construit sans ornement (ClassicalColumnWarnings).
// Le chapiteau composite de Vignole, sans volute, est hors perimetre du module
// (en-tete) : la regle vise les donnees d'auteur.
std::string AuthorCapitalWarning (const classical::OrderData &order)
{
	if (order.source == classical::OrderSource::Vignole)
		return {};
	std::string missing;
	switch (order.order)
	{
	case classical::Order::Ionic:
	case classical::Order::Composite:
		if (!classical::detail::OrderHasData (order, "volute"))
			missing = "volutes non tracees, absentes des donnees de la source ; Volutes sans effet";
		break;
	case classical::Order::Corinthian:
		if (!classical::detail::OrderHasData (order, "acanthus"))
			missing = "acanthe non tracee, absente des donnees de la source ; Volutes et Capital ornaments sans effet";
		break;
	default:
		break;
	}
	if (missing.empty ())
		return {};
	return classical::SourceOrderLabel (order.source, order.order) + " : chapiteau construit sans ornement : " + missing;
}

// Raison pour laquelle l'ornement corinthien n'est pas construit, la premiere
// qui s'applique ; nul s'il l'est.
const char *CorinthianOrnamentAbsence (const classical::OrderData &order, const ClassicalColumnSettings &settings)
{
	if (order.order != classical::Order::Corinthian)
		return "ordre non corinthien";
	if (!classical::detail::OrderHasData (order, "acanthus"))
		return "acanthe absente des donnees de la source";
	if (!settings.volutes)
		return "Volutes decoche";
	if (settings.capitalOrnaments == static_cast<int> (classical::OrnamentDetail::None))
		return "Capital ornaments None";
	return nullptr;
}

// Debord des becs (ClassicalColumnWarnings, registre AC-96). Le debord NaN ne
// rend rien : la construction le refuse.
std::string BeakOverhangWarning (const classical::OrderData &order, const ClassicalColumnSettings &settings)
{
	if (!(settings.beakOverhang > 0.f))
		return {};
	if (const char *reason = CorinthianOrnamentAbsence (order, settings))
		return std::string ("Leaf tip overhang sans effet : ") + reason;
	char text[32];
	const std::to_chars_result written = std::to_chars (text, text + sizeof text, settings.beakOverhang);
	const std::string value = written.ec == std::errc () ? std::string (text, written.ptr) : std::string ("?");
	return "ecart a Vignole : debord des becs (Leaf tip overhang " + value +
	       ") : becs des feuilles F avances vers les plans des cornes de l'abaque ; sans effet sur les feuilles E, deja "
	       "au-dela de ces plans";
}

// Vrilles sous les cornes (ClassicalColumnWarnings, registre AC-110).
std::string CornerTendrilsWarning (const classical::OrderData &order, const ClassicalColumnSettings &settings)
{
	if (!settings.cornerTendrils)
		return {};
	if (const char *reason = CorinthianOrnamentAbsence (order, settings))
		return std::string ("Corner tendrils sans effet : ") + reason;
	return "ecart a Vignole : vrille sous chaque corne de l'abaque (Corner tendrils), absente des planches";
}

// Helices jointives (ClassicalColumnWarnings, registre AC-111).
std::string JointHelicesWarning (const classical::OrderData &order, const ClassicalColumnSettings &settings)
{
	if (!settings.jointHelices)
		return {};
	if (const char *reason = CorinthianOrnamentAbsence (order, settings))
		return std::string ("Joint helices sans effet : ") + reason;
	return "ecart a Vignole : helices jointives (Joint helices), jour de la paire c / 2 au lieu du releve de la pl. XXVI "
	       "(2,2 +- 0,6 p)";
}

// Choix du Parameter « Source », dans l'ordre de classical::OrderSource : un
// graphe ou un document persiste l'indice, l'ordre est donc fige.
const std::vector<std::string> &SourceChoices ()
{
	static const std::vector<std::string> choices {"Vignole", "Vitruvius", "Serlio", "Palladio", "Scamozzi"};
	return choices;
}

} // namespace

namespace classical
{
namespace detail
{

OrderSource CheckedSource (const ClassicalColumnSettings &settings, const char *caller)
{
	if (settings.source < 0 || settings.source >= kOrderSourceCount)
		throw std::invalid_argument (std::string (caller) + " : source " + std::to_string (settings.source) +
		                             " hors de [0, " + std::to_string (kOrderSourceCount) + ")");
	return static_cast<OrderSource> (settings.source);
}

const OrderData &CheckedOrder (const ClassicalColumnSettings &settings, const char *caller)
{
	const OrderSource source = CheckedSource (settings, caller);
	if (settings.order < 0 || settings.order >= kOrderCount)
		throw std::invalid_argument (std::string (caller) + " : order " + std::to_string (settings.order) +
		                             " hors de [0, " + std::to_string (kOrderCount) + ")");
	return ClassicalOrders (source).Get (static_cast<Order> (settings.order));
}

void CheckSourceOrnaments (const OrderData &order, const ClassicalColumnSettings &settings, const char *caller)
{
	if (order.source != OrderSource::Vignole && settings.flutes)
		throw std::invalid_argument (std::string (caller) + " : " + SourceOrderLabel (order.source, order.order) +
		                             " : cannelures indisponibles : ornements de la source non lus");
	// Sans bloc corniche_mutules, la grammaire retombe sur la corniche commune :
	// « mutules » serait sans effet. « Dentils », valeur par defaut, reste neutre.
	if (order.order == Order::Doric && settings.entablature && settings.doricCornice &&
	    !order.FindBlock ("corniche_mutules"))
		throw std::invalid_argument (std::string (caller) + " : " + SourceOrderLabel (order.source, order.order) +
		                             " : corniche a mutules indisponible : bloc corniche_mutules absent des donnees "
		                             "de la source");
}

bool OrderHasData (const OrderData &order, std::string_view key)
{
	if (key == "volute") return order.volute.has_value ();
	if (key == "flutes") return order.flutes.has_value ();
	if (key == "acanthus") return HasAcanthusData (order);
	return false;
}

ColumnOptions ColumnOptionsOf (const OrderData &order, const ClassicalColumnSettings &settings)
{
	ColumnOptions options;
	options.order = order.order;
	options.pedestal = settings.pedestal;
	options.entablature = settings.entablature;
	options.doricCornice = settings.doricCornice ? DoricCornice::Mutules : DoricCornice::Dentils;
	options.ornamentEnvelope = settings.envelope;
	options.curveSegments = settings.curveSegments;
	options.shaftSegments = 4 * settings.curveSegments;
	options.shaftHeightFactor = settings.slenderness;
	options.shaftEntasis = settings.entasis;
	options.ionicVolutes = settings.volutes && order.volute.has_value ();
	options.flutes = settings.flutes;
	options.doricFlutes = settings.doricFlutes ? FluteSection::Semicircle : FluteSection::Segment60;
	if (order.flutes)
	{
		// Segments d'arc par demi-cannelure : au moins 6 (ecart radial < 5 %
		// de la profondeur, aire creusee a moins de 1 %), au moins
		// curveSegments, et pas plus grossier que la grille reguliere.
		const int count = order.flutes->count;
		options.fluteSamples = std::max ({6, settings.curveSegments, (settings.radialSegments + 2 * count - 1) / (2 * count)});
	}
	return options;
}

double LatheScale (const OrderData &order, const ClassicalColumnSettings &settings)
{
	return settings.module / order.partsPerModule;
}

void AppendOrnament (Mesh &dest, const OrnamentGeometry &ornament)
{
	const unsigned destNV = dest.GetNVertices ();
	const unsigned destNF = dest.GetNFaces ();
	const std::size_t srcNV = ornament.positions.size ();
	const std::size_t srcNF = ornament.triangles.size ();
	std::vector<float> verts;
	verts.reserve (3 * (destNV + srcNV));
	for (unsigned i = 0; i < destNV; ++i)
	{
		float v[3];
		dest.GetVertex (i, v);
		verts.insert (verts.end (), {v[0], v[1], v[2]});
	}
	for (const std::array<double, 3> &p : ornament.positions)
		verts.insert (verts.end (), {static_cast<float> (p[0]), static_cast<float> (p[1]), static_cast<float> (p[2])});
	std::vector<unsigned> faces;
	faces.reserve (3 * (destNF + srcNF));
	for (unsigned i = 0; i < destNF; ++i)
		for (unsigned j = 0; j < 3; ++j)
			faces.push_back (static_cast<unsigned> (dest.GetFaceVertex (i, j)));
	for (const std::array<unsigned, 3> &t : ornament.triangles)
		faces.insert (faces.end (), {t[0] + destNV, t[1] + destNV, t[2] + destNV});
	dest.SetVertices (static_cast<unsigned> (destNV + srcNV), verts.data ());
	dest.SetFaces (static_cast<unsigned> (destNF + srcNF), 3, faces.data ());
}

std::unique_ptr<Mesh> LatheColumn (const OrderData &order, const ClassicalColumnSettings &settings,
	                               const ColumnProfile &profile)
{
	LatheOptions lathe;
	lathe.radialSegments = settings.radialSegments;
	lathe.scale = LatheScale (order, settings);
	lathe.refinement = AbacusMouldingRefinement (order, profile);
	return LatheColumnProfile (profile, lathe);
}

void AppendIonicVolutes (Mesh &mesh, const OrderData &order, const ClassicalColumnSettings &settings,
	                    const ColumnProfile &profile)
{
	if (!order.volute)
		throw std::invalid_argument ("ionic.volutes : ordre sans donnees de volute : " + order.key);
	VoluteOptions volute;
	volute.segmentsPerQuarter = settings.curveSegments;
	volute.scale = LatheScale (order, settings);
	for (const std::unique_ptr<Mesh> &bolster : BuildIonicVolutes (order, profile, volute))
		appendMesh (mesh, *bolster);
}

void AppendCorinthianOrnament (Mesh &mesh, const OrderData &order, const ClassicalColumnSettings &settings,
	                          const ColumnProfile &profile)
{
	if (order.order != Order::Corinthian)
		throw std::invalid_argument ("corinthian.ornament : ordre corinthien requis : " + order.key);
	if (settings.capitalOrnaments == static_cast<int> (OrnamentDetail::None))
		throw std::invalid_argument ("corinthian.ornament : capitalOrnaments none, aucun ornement a construire");
	AcanthusOptions acanthus;
	acanthus.detail = static_cast<OrnamentDetail> (settings.capitalOrnaments);
	acanthus.scale = LatheScale (order, settings);
	acanthus.radialSegments = settings.radialSegments;
	acanthus.beakOverhang = settings.beakOverhang;
	acanthus.cornerTendrils = settings.cornerTendrils;
	acanthus.jointHelices = settings.jointHelices;
	AppendOrnament (mesh, BuildCorinthianOrnamentGeometry (order, profile, acanthus));
}

} // namespace detail
} // namespace classical

std::unique_ptr<Mesh> BuildClassicalColumnMesh (const ClassicalColumnSettings &settings,
                                                classical::ColumnProfile *profileOut,
                                                std::vector<classical::PlanConflict> *conflictsOut)
{
	return shape_grammar::BuildColumnGrammarMesh (settings, profileOut, conflictsOut);
}

std::string ClassicalColumnWarnings (const ClassicalColumnSettings &settings)
{
	const classical::OrderData &order = classical::detail::CheckedOrder (settings, "ClassicalColumnWarnings");
	std::string warnings;
	for (const std::string &w : {AuthorCapitalWarning (order), BeakOverhangWarning (order, settings), CornerTendrilsWarning (order, settings),
	                             JointHelicesWarning (order, settings)})
		if (!w.empty ())
			warnings += (warnings.empty () ? "" : "\n") + w;
	return warnings;
}

ClassicalColumnLevels ComputeClassicalColumnLevels (const ClassicalColumnSettings &settings)
{
	return shape_grammar::ComputeColumnGrammarLevels (shape_grammar::ColumnOrdersGrammar (), settings);
}

ParameterizedClassicalColumn::ParameterizedClassicalColumn ()
{
	m_settings.capitalOrnaments = static_cast<int> (classical::OrnamentDetail::Light);
	Regenerate ();
}

std::vector<Parameter> ParameterizedClassicalColumn::GetParameters ()
{
	ClassicalColumnSettings &s = m_settings;
	return {
		Parameter::MakeEnum ("Source", &s.source, SourceChoices ()),
		Parameter::MakeEnum ("Order", &s.order, {"Tuscan", "Doric", "Ionic", "Corinthian", "Composite"}),
		Parameter::MakeFloat ("Module", &s.module, kClassicalModuleMin, kClassicalModuleMax),
		Parameter::MakeFloat ("Slenderness", &s.slenderness, kClassicalSlendernessMin, kClassicalSlendernessMax),
		Parameter::MakeBool ("Entasis", &s.entasis),
		Parameter::MakeBool ("Pedestal", &s.pedestal),
		Parameter::MakeBool ("Entablature", &s.entablature),
		Parameter::MakeEnum ("Doric cornice", &s.doricCornice, {"Dentils", "Mutules"}),
		Parameter::MakeBool ("Ornament envelope", &s.envelope),
		Parameter::MakeBool ("Volutes", &s.volutes),
		Parameter::MakeEnum ("Capital ornaments", &s.capitalOrnaments, {"None", "Light", "Heavy", "Sculpted"}),
		Parameter::MakeFloat ("Leaf tip overhang", &s.beakOverhang, kClassicalBeakOverhangMin, kClassicalBeakOverhangMax),
		Parameter::MakeBool ("Corner tendrils", &s.cornerTendrils),
		Parameter::MakeBool ("Joint helices", &s.jointHelices),
		Parameter::MakeBool ("Flutes", &s.flutes),
		Parameter::MakeEnum ("Doric flutes", &s.doricFlutes, {"Segment (A)", "Semicircle (B)"}),
		Parameter::MakeInt ("Radial segments", &s.radialSegments, kClassicalRadialSegmentsMin, kClassicalRadialSegmentsMax),
		Parameter::MakeInt ("Curve segments", &s.curveSegments, kClassicalCurveSegmentsMin, kClassicalCurveSegmentsMax),
	};
}

void ParameterizedClassicalColumn::Regenerate ()
{
	ClampClassicalColumnSettings (m_settings);

	delete m_pMesh;
	m_pMesh = nullptr;
	m_lastError.clear ();
	m_warnings.clear ();
	try
	{
		std::unique_ptr<Mesh> mesh = BuildClassicalColumnMesh (m_settings, &m_profile, &m_conflicts);
		m_warnings = ClassicalColumnWarnings (m_settings);
		m_pMesh = mesh.release ();
	}
	catch (const std::exception &e)
	{
		m_lastError = e.what ();
		m_profile = {};
		m_conflicts.clear ();
		m_pMesh = new Mesh ();
	}
	m_pMesh->ComputeNormals ();
}

std::unique_ptr<Mesh> AssembleColonnadeMesh (const Mesh &column, const std::vector<double> &axes, double scale,
                                             const std::vector<const Mesh *> &rest)
{
	std::size_t vertices = axes.size () * column.GetNVertices (), faces = axes.size () * column.GetNFaces ();
	for (const Mesh *piece : rest)
	{
		vertices += piece->GetNVertices ();
		faces += piece->GetNFaces ();
	}
	std::vector<float> positions;
	std::vector<unsigned int> indices;
	positions.reserve (3 * vertices);
	indices.reserve (3 * faces);
	const auto appendFaces = [&indices] (const Mesh &piece, unsigned int offset) {
		for (unsigned int f = 0; f < piece.GetNFaces (); ++f)
			for (unsigned int k = 0; k < 3; ++k)
				indices.push_back (static_cast<unsigned int> (piece.GetFaceVertex (f, k)) + offset);
	};

	const std::vector<float> &source = column.GetVertices ();
	for (const double axis : axes)
	{
		const unsigned int offset = static_cast<unsigned int> (positions.size () / 3);
		const float dx = static_cast<float> (axis * scale);
		for (std::size_t i = 0; i < source.size (); i += 3)
		{
			positions.push_back (source[i] + dx);
			positions.push_back (source[i + 1]);
			positions.push_back (source[i + 2]);
		}
		appendFaces (column, offset);
	}
	for (const Mesh *piece : rest)
	{
		const unsigned int offset = static_cast<unsigned int> (positions.size () / 3);
		const std::vector<float> &p = piece->GetVertices ();
		positions.insert (positions.end (), p.begin (), p.end ());
		appendFaces (*piece, offset);
	}

	auto mesh = std::make_unique<Mesh> ();
	mesh->SetVertices (static_cast<unsigned int> (positions.size () / 3), positions.data ());
	mesh->SetFaces (static_cast<unsigned int> (indices.size () / 3), 3, indices.data ());
	return mesh;
}

ParameterizedClassicalColonnade::ParameterizedClassicalColonnade ()
{
	m_settings.capitalOrnaments = static_cast<int> (classical::OrnamentDetail::Light);
	Regenerate ();
}

std::vector<Parameter> ParameterizedClassicalColonnade::GetParameters ()
{
	ClassicalColumnSettings &s = m_settings;
	return {
		Parameter::MakeEnum ("Source", &s.source, SourceChoices ()),
		Parameter::MakeEnum ("Order", &s.order, {"Tuscan", "Doric", "Ionic", "Corinthian", "Composite"}),
		Parameter::MakeFloat ("Module", &s.module, kClassicalModuleMin, kClassicalModuleMax),
		Parameter::MakeFloat ("Slenderness", &s.slenderness, kClassicalSlendernessMin, kClassicalSlendernessMax),
		Parameter::MakeBool ("Entasis", &s.entasis),
		Parameter::MakeInt ("Columns", &m_columns, 1, 12),
		Parameter::MakeBool ("Pedestal", &s.pedestal),
		Parameter::MakeEnum ("Doric cornice", &s.doricCornice, {"Dentils", "Mutules"}),
		Parameter::MakeBool ("Ornaments", &m_ornaments),
		Parameter::MakeBool ("Ornament envelope", &s.envelope),
		Parameter::MakeBool ("Volutes", &s.volutes),
		Parameter::MakeEnum ("Capital ornaments", &s.capitalOrnaments, {"None", "Light", "Heavy", "Sculpted"}),
		Parameter::MakeFloat ("Leaf tip overhang", &s.beakOverhang, kClassicalBeakOverhangMin, kClassicalBeakOverhangMax),
		Parameter::MakeBool ("Corner tendrils", &s.cornerTendrils),
		Parameter::MakeBool ("Joint helices", &s.jointHelices),
		Parameter::MakeBool ("Flutes", &s.flutes),
		Parameter::MakeEnum ("Doric flutes", &s.doricFlutes, {"Segment (A)", "Semicircle (B)"}),
		Parameter::MakeInt ("Radial segments", &s.radialSegments, kClassicalRadialSegmentsMin, kClassicalRadialSegmentsMax),
		Parameter::MakeInt ("Curve segments", &s.curveSegments, kClassicalCurveSegmentsMin, kClassicalCurveSegmentsMax),
	};
}

void ParameterizedClassicalColonnade::Regenerate ()
{
	ClassicalColumnSettings &s = m_settings;
	ClampClassicalColumnSettings (s);
	s.entablature = false;
	m_columns = std::clamp (m_columns, 1, 12);

	delete m_pMesh;
	m_pMesh = nullptr;
	m_lastError.clear ();
	m_warnings.clear ();
	try
	{
		const classical::OrderSource source = static_cast<classical::OrderSource> (s.source);
		if (source != classical::OrderSource::Vignole)
			throw std::invalid_argument (std::string ("Classical Colonnade : source ") + classical::OrderSourceKey (source) +
			                             " : colonnade reservee a vignole (entrecolonnement et ornements d'entablement "
			                             "lus dans ses seules donnees)");
		const classical::OrderData &order = classical::ClassicalOrders (source).Get (static_cast<classical::Order> (s.order));
		const double scale = classical::detail::LatheScale (order, s);
		classical::ColumnProfile columnProfile;
		const std::unique_ptr<Mesh> column = BuildClassicalColumnMesh (s, &columnProfile);
		const classical::ColonnadeLayout layout = classical::LayoutColonnade (order, m_columns);

		classical::EntablatureOptions entablature;
		entablature.doricCornice = s.doricCornice ? classical::DoricCornice::Mutules : classical::DoricCornice::Dentils;
		entablature.ornaments = m_ornaments;
		entablature.curveSegments = s.curveSegments;
		const classical::ColumnProfile section = classical::BuildEntablatureSection (order, entablature);
		const std::unique_ptr<Mesh> swept = classical::SweepEntablature (section, layout.halfLength, scale, columnProfile.height);
		std::vector<const Mesh *> rest {swept.get ()};

		std::vector<std::pair<classical::OrnamentKind, std::unique_ptr<Mesh>>> ornaments;
		if (m_ornaments)
		{
			const auto placements = classical::PlaceEntablatureOrnaments (order, layout, section, entablature.doricCornice);
			// Gouttes : 6 cotes au moins, Curve segments au-dela.
			ornaments = classical::BuildOrnamentMeshes (order, layout, placements, columnProfile.height, scale, std::max (6, s.curveSegments));
			for (const auto &family : ornaments)
				rest.push_back (family.second.get ());
		}
		std::unique_ptr<Mesh> mesh = AssembleColonnadeMesh (*column, layout.axes, scale, rest);
		if (mesh->GetNFaces () > kColonnadeFaceWarning)
			m_warnings = "maillage lourd : " + std::to_string (mesh->GetNFaces ()) + " faces (au-dela de " +
			             std::to_string (kColonnadeFaceWarning) +
			             ") : reduire Columns, Radial segments ou Curve segments, decocher Flutes" + CapitalOrnamentsAdvice (order, s);
		m_pMesh = mesh.release ();
	}
	catch (const std::exception &e)
	{
		m_lastError = e.what ();
		m_pMesh = new Mesh ();
	}
	m_pMesh->ComputeNormals ();
}

} // namespace cgarchi
