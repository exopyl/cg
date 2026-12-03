#include <cgarchi/parameterized_classical.h>

#include <algorithm>
#include <array>
#include <exception>
#include <string>
#include <vector>
#include <memory>
#include <stdexcept>
#include <utility>

#include <cgarchi/classical_acanthus.h>
#include <cgarchi/classical_acanthus_detail.h>
#include <cgarchi/classical_column_detail.h>
#include <cgarchi/classical_colonnade.h>
#include <cgarchi/classical_entablature.h>
#include <cgarchi/classical_ionic_capital.h>
#include <cgarchi/classical_lathe.h>
#include <cgarchi/classical_orders.h>
#include <cgarchi/classical_grammar.h>
#include <cgarchi/classical_grammar_column.h>
#include "polygon_extrude.h"   // appendMesh

namespace cgarchi
{

namespace
{

// Ramene chaque reglage de valeur finie dans le domaine que son Parameter
// expose : enumerations dans leurs choix, Module, Slenderness, Radial segments
// et Curve segments dans leurs bornes. Un module ou un elancement NaN reste NaN
// (std::clamp) ; l'elancement NaN fait echouer la construction (ShaftProfile).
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
}

// Conseil de la banniere de la colonnade sur Capital ornaments : un niveau de
// moins (Heavy : Light ; Light : None), si l'ornement du chapiteau est construit.
std::string CapitalOrnamentsAdvice (const classical::OrderData &order, const ClassicalColumnSettings &settings)
{
	if (order.order != classical::Order::Corinthian || !settings.volutes)
		return {};
	switch (static_cast<classical::OrnamentDetail> (settings.capitalOrnaments))
	{
	case classical::OrnamentDetail::Heavy:
		return ", ou regler Capital ornaments a Light";
	case classical::OrnamentDetail::Light:
		return ", ou regler Capital ornaments a None";
	default:
		return {};
	}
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
	AppendOrnament (mesh, BuildCorinthianOrnamentGeometry (order, profile, acanthus));
}

} // namespace detail
} // namespace classical

std::unique_ptr<Mesh> BuildClassicalColumnMeshFromGrammar (const classical::grammar::Grammar &grammar,
                                                           const ClassicalColumnSettings &settings,
                                                           classical::ColumnProfile *profileOut,
                                                           std::vector<classical::PlanConflict> *conflictsOut,
                                                           classical::grammar::Derivation *details)
{
	namespace g = classical::grammar;
	const classical::OrderData &order = classical::detail::CheckedOrder (settings, "BuildClassicalColumnMeshFromGrammar");
	if (settings.capitalOrnaments < 0 || settings.capitalOrnaments >= kCapitalOrnamentsCount)
		throw std::invalid_argument ("BuildClassicalColumnMeshFromGrammar : capitalOrnaments " +
		                             std::to_string (settings.capitalOrnaments) + " hors de [0, " +
		                             std::to_string (kCapitalOrnamentsCount) + ")");
	const classical::ColumnOptions options = classical::detail::ColumnOptionsOf (order, settings);
	classical::ColumnProfile profile = g::DeriveColumnProfile (grammar, order, options, details);
	classical::detail::CheckSourceOrnaments (order, settings, "BuildClassicalColumnMeshFromGrammar");
	if (conflictsOut) *conflictsOut = classical::FindPlanConflicts (profile);
	g::CloseParameters close;
	close.volutes = settings.volutes;
	close.capitalOrnaments = static_cast<g::OrnamentLevel> (settings.capitalOrnaments);
	std::unique_ptr<Mesh> mesh;
	for (const g::CloseStep &step : grammar.close)
	{
		if (step.when && !g::EvaluateGuard (*step.when, order, options, &close)) continue;
		if (step.terminal == g::Terminal::Lathe)
		{
			if (mesh) throw std::invalid_argument (grammar.name + "/" + step.id + " : lathe déjà exécuté");
			mesh = classical::detail::LatheColumn (order, settings, profile);
		}
		else if (step.terminal == g::Terminal::IonicVolutes)
		{
			if (!mesh) throw std::invalid_argument (grammar.name + "/" + step.id + " : lathe absent avant volutes");
			classical::detail::AppendIonicVolutes (*mesh, order, settings, profile);
		}
		else if (step.terminal == g::Terminal::CorinthianOrnament)
		{
			if (!mesh) throw std::invalid_argument (grammar.name + "/" + step.id + " : lathe absent avant ornement");
			classical::detail::AppendCorinthianOrnament (*mesh, order, settings, profile);
		}
		else throw std::invalid_argument (grammar.name + "/" + step.id + " : terminal de clôture invalide");
	}
	if (!mesh) throw std::invalid_argument (grammar.name + " : clôture sans terminal lathe applicable");
	if (profileOut) *profileOut = profile;
	return mesh;
}

std::unique_ptr<Mesh> BuildClassicalColumnMesh (const ClassicalColumnSettings &settings,
                                                classical::ColumnProfile *profileOut,
                                                std::vector<classical::PlanConflict> *conflictsOut)
{
	const classical::OrderSource source = classical::detail::CheckedSource (settings, "BuildClassicalColumnMesh");
	return BuildClassicalColumnMeshFromGrammar (classical::grammar::ColumnGrammar (source), settings, profileOut,
	                                            conflictsOut);
}

std::string ClassicalColumnWarnings (const ClassicalColumnSettings &settings)
{
	const classical::OrderData &order = classical::detail::CheckedOrder (settings, "ClassicalColumnWarnings");
	// Le chapiteau composite de Vignole, sans volute, est hors perimetre du
	// module (en-tete) : la regle vise les donnees d'auteur.
	if (order.source == classical::OrderSource::Vignole)
		return {};
	std::string missing;
	switch (order.order)
	{
	case classical::Order::Ionic:
	case classical::Order::Composite:
		if (!classical::grammar::OrderHasData (order, "volute"))
			missing = "volutes non tracees, absentes des donnees de la source ; Volutes sans effet";
		break;
	case classical::Order::Corinthian:
		if (!classical::grammar::OrderHasData (order, "acanthus"))
			missing = "acanthe non tracee, absente des donnees de la source ; Volutes et Capital ornaments sans effet";
		break;
	default:
		break;
	}
	if (missing.empty ())
		return {};
	return classical::SourceOrderLabel (order.source, order.order) + " : chapiteau construit sans ornement : " + missing;
}

ClassicalColumnLevels ComputeClassicalColumnLevels (const ClassicalColumnSettings &settings)
{
	const classical::OrderSource source = classical::detail::CheckedSource (settings, "ComputeClassicalColumnLevels");
	return ComputeClassicalColumnLevelsFromGrammar (classical::grammar::ColumnGrammar (source), settings);
}

ClassicalColumnLevels ComputeClassicalColumnLevelsFromGrammar (const classical::grammar::Grammar &grammar,
                                                               const ClassicalColumnSettings &settings,
                                                               classical::grammar::Derivation *details)
{
	const classical::OrderData &order = classical::detail::CheckedOrder (settings, "ComputeClassicalColumnLevels");
	classical::grammar::Derivation localDetails;
	classical::grammar::Derivation *derivation = details ? details : &localDetails;
	const classical::ColumnProfile profile = classical::grammar::DeriveColumnProfile (
	    grammar, order, classical::detail::ColumnOptionsOf (order, settings), derivation);
	classical::detail::CheckSourceOrnaments (order, settings, "ComputeClassicalColumnLevels");
	const double scale = classical::detail::LatheScale (order, settings);
	if (profile.vertices.empty ())
		throw std::runtime_error ("ComputeClassicalColumnLevels : profil sans sommet : " + order.key);
	const auto anchor = [&] (classical::grammar::Anchor key) {
		const auto &value = derivation->anchors[static_cast<std::size_t> (key)];
		if (!value)
			throw std::runtime_error ("ComputeClassicalColumnLevels : ancrage de grammaire absent : " + order.key);
		return *value * scale;
	};

	// Le pied public du fut est celui que le terminal profile.shaft ecrit
	// (ShaftZone::foot), au-dessus des membres hors module de la base. L'ancrage
	// shaftFoot est la cote d'assemblage que ce terminal lit, sous ces membres.
	if (!(profile.shaft.top > profile.shaft.foot))
		throw std::runtime_error ("ComputeClassicalColumnLevels : profil sans fut : " + order.key);

	ClassicalColumnLevels levels;
	levels.foot = profile.vertices.front ().y * scale;
	if (settings.pedestal)
		levels.pedestalTop = anchor (classical::grammar::Anchor::PedestalTop);
	levels.shaftFoot = profile.shaft.foot * scale;
	levels.shaftTop = anchor (classical::grammar::Anchor::ShaftTop);
	levels.capitalBottom = anchor (classical::grammar::Anchor::CapitalBottom);
	levels.capitalTop = anchor (classical::grammar::Anchor::CapitalTop);
	levels.top = profile.height * scale;
	if (settings.entablature)
		levels.entablatureFoot = anchor (classical::grammar::Anchor::EntablatureFoot);
	return levels;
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
		Parameter::MakeEnum ("Capital ornaments", &s.capitalOrnaments, {"None", "Light", "Heavy"}),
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
		Parameter::MakeEnum ("Capital ornaments", &s.capitalOrnaments, {"None", "Light", "Heavy"}),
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
