// Bibliotheque de grammaire `temple`. Contrat : shape_grammar_temple.h.

#include <cgarchi/shape_grammar_temple.h>

#include <any>
#include <cmath>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

#include <cgarchi/classical_greek_cella.h>
#include <cgarchi/classical_greek_doric_column.h>
#include <cgarchi/classical_greek_entablature.h>
#include <cgarchi/classical_greek_entablature_detail.h>
#include <cgarchi/classical_greek_pediment_detail.h>
#include <cgarchi/classical_krepis.h>
#include <cgarchi/classical_temple.h>
#include <cgarchi/classical_temple_detail.h>

#include "mesh.h"

namespace cgarchi::shape_grammar
{

namespace
{

using namespace classical;

// ---------------------------------------------------------------------------
// Cles des blocs (DT-3) : nom, unite, champ de MonumentData
// ---------------------------------------------------------------------------

using ScalarField = MonumentValue &(*) (MonumentData &);

struct ScalarKey
{
	const char               *key;
	const char               *unit;
	ScalarField               field;
	std::vector<ArgumentForm> forms;
};

#define CG_KEY(block, key, unit) {#key, unit, [] (MonumentData &d) -> MonumentValue & { return d.block.key; }, {ArgumentForm::Expr}}

const std::vector<ScalarKey> &KrepisKeys ()
{
	static const std::vector<ScalarKey> keys = {
		CG_KEY (krepis, stylobateWidth, "m"), CG_KEY (krepis, stylobateLength, "m"), CG_KEY (krepis, stepCount, "1"),
		CG_KEY (krepis, stylobateHeight, "m"), CG_KEY (krepis, secondStepHeight, "m"), CG_KEY (krepis, thirdStepHeight, "m"),
		CG_KEY (krepis, secondStepTread, "m"), CG_KEY (krepis, thirdStepTread, "m"), CG_KEY (krepis, cornerMargin, "m"),
		CG_KEY (krepis, euthynteriaHeight, "m"), CG_KEY (krepis, euthynteriaTread, "m"),
	};
	return keys;
}

const std::vector<ScalarKey> &PeristyleKeys ()
{
	static const std::vector<ScalarKey> keys = {
		CG_KEY (peristyle, frontColumns, "1"), CG_KEY (peristyle, flankColumns, "1"),
		CG_KEY (peristyle, frontSpacing, "m"), CG_KEY (peristyle, flankSpacing, "m"),
		CG_KEY (peristyle, frontCornerSpacing, "m"), CG_KEY (peristyle, flankCornerSpacing, "m"),
	};
	return keys;
}

const std::vector<ScalarKey> &ColumnKeys ()
{
	static const std::vector<ScalarKey> keys = {
		CG_KEY (columns, lowerDiameter, "m"), CG_KEY (columns, cornerLowerDiameter, "m"), CG_KEY (columns, upperDiameter, "m"),
		CG_KEY (columns, height, "m"), CG_KEY (columns, fluteCount, "1"), CG_KEY (columns, fluteDepth, "m"),
		CG_KEY (columns, entasisSagitta, "m"), CG_KEY (columns, entasisHeight, "m"), CG_KEY (columns, abacusHeight, "m"),
		CG_KEY (columns, abacusHalfWidth, "m"), CG_KEY (columns, echinusHeight, "m"), CG_KEY (columns, echinusJunctionDepth, "m"),
		CG_KEY (columns, echinusJunctionRetreat, "m"), CG_KEY (columns, echinusTopRetreat, "m"),
		CG_KEY (columns, echinusLipRadius, "m"), CG_KEY (columns, annuletCount, "1"), CG_KEY (columns, annuletsHeight, "m"),
		CG_KEY (columns, annuletsTopRetreat, "m"), CG_KEY (columns, annuletsBottomRetreat, "m"),
		CG_KEY (columns, hypotrachelionHeight, "m"), CG_KEY (columns, grooveHeight, "m"), CG_KEY (columns, grooveDepth, "m"),
	};
	return keys;
}

const std::vector<ScalarKey> &EntablatureKeys ()
{
	static const std::vector<ScalarKey> keys = {
		CG_KEY (entablature, taeniaHeight, "m"), CG_KEY (entablature, regulaHeight, "m"),
		CG_KEY (entablature, guttaeHeight, "m"), CG_KEY (entablature, architraveHeight, "m"),
		CG_KEY (entablature, architraveFaceHeight, "m"), CG_KEY (entablature, friezeHeight, "m"),
		CG_KEY (entablature, triglyphCapitalListelHeight, "m"), CG_KEY (entablature, triglyphCapitalBandHeight, "m"),
		CG_KEY (entablature, triglyphCapitalHeight, "m"), CG_KEY (entablature, mutulePlateHeight, "m"),
		CG_KEY (entablature, dripHeight, "m"), CG_KEY (entablature, coronaHeight, "m"),
		CG_KEY (entablature, filletHeight, "m"), CG_KEY (entablature, crownHeight, "m"),
		CG_KEY (entablature, corniceHeight, "m"), CG_KEY (entablature, architraveTopProjection, "m"),
		CG_KEY (entablature, architraveFootProjection, "m"), CG_KEY (entablature, taeniaProjection, "m"),
		CG_KEY (entablature, triglyphFace, "m"), CG_KEY (entablature, triglyphCapitalBandProjection, "m"),
		CG_KEY (entablature, triglyphCapitalListelProjection, "m"), CG_KEY (entablature, metopeFace, "m"),
		CG_KEY (entablature, mutulePlateProjection, "m"), CG_KEY (entablature, dripProjection, "m"),
		CG_KEY (entablature, coronaProjection, "m"), CG_KEY (entablature, filletProjection, "m"),
		CG_KEY (entablature, crownProjection, "m"), CG_KEY (entablature, innerFace, "m"),
		CG_KEY (entablature, triglyphWidth, "m"), CG_KEY (entablature, metopeWidth, "m"),
		CG_KEY (entablature, channelDepth, "m"), CG_KEY (entablature, regulaProjection, "m"),
		CG_KEY (entablature, regulaGuttaCount, "1"), CG_KEY (entablature, regulaGuttaDiameter, "m"),
		CG_KEY (entablature, regulaGuttaGap, "m"), CG_KEY (entablature, regulaGuttaTopProjection, "m"),
		CG_KEY (entablature, regulaGuttaFootProjection, "m"), CG_KEY (entablature, mutuleWidth, "m"),
		CG_KEY (entablature, mutuleDepth, "m"), CG_KEY (entablature, soffitSlope, "deg"),
		CG_KEY (entablature, mutuleGuttaFrontDiameter, "m"), CG_KEY (entablature, mutuleGuttaMiddleDiameter, "m"),
		CG_KEY (entablature, mutuleGuttaRearDiameter, "m"), CG_KEY (entablature, mutuleGuttaFrontGap, "m"),
		CG_KEY (entablature, mutuleGuttaRearGap, "m"), CG_KEY (entablature, mutuleGuttaHeight, "m"),
		CG_KEY (entablature, mutuleGuttaEdgeAxis, "m"), CG_KEY (entablature, mutuleGuttaPerRow, "1"),
		CG_KEY (entablature, mutuleGuttaFootFlare, "m"),
	};
	return keys;
}

const std::vector<ScalarKey> &PedimentKeys ()
{
	static const std::vector<ScalarKey> keys = {
		CG_KEY (pediment, rakingRun, "ratio"), CG_KEY (pediment, apexRise, "m"), CG_KEY (pediment, rakingProjection, "m"),
		CG_KEY (pediment, tympanumFace, "m"),
		{"sima", "m", [] (MonumentData &d) -> MonumentValue & { return d.pediment.sima; }, {ArgumentForm::Expr, ArgumentForm::Missing}},
	};
	return keys;
}

const std::vector<ScalarKey> &CellaKeys ()
{
	static const std::vector<ScalarKey> keys = {
		CG_KEY (cella, toichobateRise, "m"), CG_KEY (cella, pteronEast, "m"), CG_KEY (cella, pteronWest, "m"),
		CG_KEY (cella, toichobateOverhang, "m"), CG_KEY (cella, longWallThickness, "m"), CG_KEY (cella, longWallSpan, "m"),
		CG_KEY (cella, wallTop, "m"), CG_KEY (cella, eastCrossWallPosition, "m"), CG_KEY (cella, eastCrossWallThickness, "m"),
		CG_KEY (cella, westCrossWallPosition, "m"), CG_KEY (cella, westCrossWallThickness, "m"), CG_KEY (cella, doorWidth, "m"),
		CG_KEY (cella, naosFloorHeight, "m"), CG_KEY (cella, lintelHeight, "m"), CG_KEY (cella, doorJambOffset, "m"),
		CG_KEY (cella, thresholdLength, "m"), CG_KEY (cella, thresholdProjection, "m"), CG_KEY (cella, thresholdDepth, "m"),
		CG_KEY (cella, eastAntaRetreat, "m"), CG_KEY (cella, westAntaRetreat, "m"), CG_KEY (cella, antaInnerProjection, "m"),
		CG_KEY (cella, antaOuterProjection, "m"), CG_KEY (cella, antaHeadLength, "m"), CG_KEY (cella, porchColumnDiameter, "m"),
		CG_KEY (cella, porchColumnHeight, "m"), CG_KEY (cella, porchColumnOffset, "m"), CG_KEY (cella, pronaosColumnAxis, "m"),
		CG_KEY (cella, opisthodomosColumnAxis, "m"), CG_KEY (cella, porchArchitraveHeight, "m"),
		CG_KEY (cella, porchFriezeHeight, "m"), CG_KEY (cella, porchEntablatureDepth, "m"), CG_KEY (cella, porchEntablatureFront, "m"),
	};
	return keys;
}

#undef CG_KEY

// ---------------------------------------------------------------------------
// Adaptateur : valeurs nommees vers les champs de MonumentData
// ---------------------------------------------------------------------------

[[noreturn]] void Refuse (const TerminalCall &call, const std::string &motif)
{
	throw std::invalid_argument (call.terminal + " : " + motif);
}

MonumentUnit UnitOf (const TerminalCall &call, const std::string &key, const std::string &unit)
{
	if (unit == "m") return MonumentUnit::Metre;
	if (unit == "1") return MonumentUnit::One;
	if (unit == "ratio") return MonumentUnit::Ratio;
	if (unit == "deg") return MonumentUnit::Degree;
	Refuse (call, "'" + key + "' : unite '" + unit + "'");
}

MonumentStatus StatusOf (const NamedValue &v)
{
	if (v.form == ArgumentForm::Missing) return MonumentStatus::Missing;
	return v.convention ? MonumentStatus::Convention : MonumentStatus::Deduced;
}

std::string ReadmeOf (const NamedValue &v) { return "grammaire, l. " + std::to_string (v.line); }

const NamedValue &Given (const TerminalCall &call, const std::string &key, ArgumentForm form)
{
	const auto it = call.named.find (key);
	if (it == call.named.end ())
		Refuse (call, "'" + key + "' absente");
	if (it->second.form != form)
		Refuse (call, "'" + key + "' : forme inattendue");
	return it->second;
}

void FillScalars (const TerminalCall &call, const std::vector<ScalarKey> &keys, MonumentData &data)
{
	for (const ScalarKey &k : keys)
	{
		const auto it = call.named.find (k.key);
		if (it == call.named.end ())
			Refuse (call, std::string ("'") + k.key + "' absente");
		const NamedValue &v = it->second;
		if (v.form != ArgumentForm::Expr && v.form != ArgumentForm::Missing)
			Refuse (call, std::string ("'") + k.key + "' : forme inattendue");
		MonumentValue &out = k.field (data);
		out = MonumentValue ();
		if (v.form == ArgumentForm::Expr)
			out.value = v.values.at (0);
		out.unit = UnitOf (call, k.key, v.unit);
		out.status = StatusOf (v);
		out.sources = v.sources;
		out.readme = ReadmeOf (v);
	}
}

template <typename Kind>
std::vector<Kind> KindsOf (const TerminalCall &call, const std::string &key, const std::vector<std::string> &words,
                           const std::vector<std::pair<const char *, Kind>> &table)
{
	std::vector<Kind> out;
	for (const std::string &w : words)
	{
		bool found = false;
		for (const auto &[word, kind] : table)
			if (w == word)
			{
				out.push_back (kind);
				found = true;
				break;
			}
		if (!found)
			Refuse (call, "'" + key + "' : mot inconnu \"" + w + "\"");
	}
	return out;
}

template <typename Series, typename Kind>
void FillSeries (const TerminalCall &call, const std::string &key, const std::vector<std::pair<const char *, Kind>> &table, Series &out)
{
	const NamedValue &v = Given (call, key, ArgumentForm::Series);
	out = Series ();
	out.values = v.values;
	out.kinds = KindsOf (call, key, v.kinds, table);
	out.unit = UnitOf (call, key, v.unit);
	out.status = StatusOf (v);
	out.sources = v.sources;
	out.readme = ReadmeOf (v);
}

void FillPolygon (const TerminalCall &call, const std::string &key, MonumentPolygon &out)
{
	const NamedValue &v = Given (call, key, ArgumentForm::Polygon);
	out = MonumentPolygon ();
	out.u = v.values;
	out.h = v.h;
	out.unit = UnitOf (call, key, v.unit);
	out.status = StatusOf (v);
	out.sources = v.sources;
	out.readme = ReadmeOf (v);
}

const std::vector<std::pair<const char *, MonumentDivisionKind>> kDivisionWords = {
	{"demi-canal", MonumentDivisionKind::HalfChannel}, {"bande", MonumentDivisionKind::Band}, {"canal", MonumentDivisionKind::Channel}};

const std::vector<std::pair<const char *, MonumentRakingMember>> kRakingWords = {
	{"listel", MonumentRakingMember::Listel},
	{"filet", MonumentRakingMember::Fillet},
	{"larmier", MonumentRakingMember::Corona},
	{"gorge de la sous-face (bec)", MonumentRakingMember::Drip}};

// ---------------------------------------------------------------------------
// Objets (immuables, partages par shared_ptr, C-59)
// ---------------------------------------------------------------------------

struct KrepisObject
{
	KrepisSettings settings;
	KrepisLayout   layout;
};

struct PeristyleObject
{
	PeristyleSettings settings;
	PeristyleLayout   layout;
};

struct ColumnsObject
{
	std::shared_ptr<const KrepisObject>    krepis;
	std::shared_ptr<const PeristyleObject> peristyle;
	MonumentData                           data;   // bloc columns, relu par MonumentPorchSettings
	GreekDoricColumnSettings               column, cornerColumn;
	TempleLayout                           layout; // LayoutTempleColumns
	std::unique_ptr<Mesh>                  columnMesh, cornerMesh;
};

// Ni copie ni deplacement : `measured` designe l'adresse de `settings`, qu'une
// copie ou un deplacement ne suivrait pas.
struct EntablatureObject
{
	EntablatureObject () = default;
	EntablatureObject (const EntablatureObject &) = delete;
	EntablatureObject &operator= (const EntablatureObject &) = delete;
	EntablatureObject (EntablatureObject &&) = delete;
	EntablatureObject &operator= (EntablatureObject &&) = delete;
	~EntablatureObject () = default;

	std::shared_ptr<const PeristyleObject>     peristyle;
	GreekEntablatureSettings                   settings;   // adresse fixe, designee par les preuves (K-2)
	std::optional<classical::detail::MeasuredEntablature> measured;
	std::vector<RingSectionPoint>              section;
	FriezeLayout                               frieze;
	std::optional<OrnamentLayout>              ornaments;  // absent sans regulae ni mutules
};

// Ni copie ni deplacement : `checked` designe l'adresse de `settings`.
struct PedimentObject
{
	PedimentObject () = default;
	PedimentObject (const PedimentObject &) = delete;
	PedimentObject &operator= (const PedimentObject &) = delete;
	PedimentObject (PedimentObject &&) = delete;
	PedimentObject &operator= (PedimentObject &&) = delete;
	~PedimentObject () = default;

	std::shared_ptr<const EntablatureObject> entablature;
	GreekPedimentSettings                    settings;
	std::optional<classical::detail::CheckedPediment>   checked;
};

static_assert (!std::is_copy_constructible_v<EntablatureObject> && !std::is_move_constructible_v<EntablatureObject> &&
                   !std::is_copy_assignable_v<EntablatureObject> && !std::is_move_assignable_v<EntablatureObject>,
               "EntablatureObject : preuve d'adresse sur ses reglages");
static_assert (!std::is_copy_constructible_v<PedimentObject> && !std::is_move_constructible_v<PedimentObject> &&
                   !std::is_copy_assignable_v<PedimentObject> && !std::is_move_assignable_v<PedimentObject>,
               "PedimentObject : preuve d'adresse sur ses reglages");

struct CellaObject
{
	std::shared_ptr<const ColumnsObject> columns;
	CellaSettings                        settings;   // porches compris
	CellaLayout                          layout;     // LayoutGreekCella, hors des colonnes (C-107)
	std::unique_ptr<Mesh>                porchColumnMesh;
};

struct CellaLayoutObject
{
	std::shared_ptr<const CellaObject> cella;
	CellaLayout                        layout;
};

// Charges des elements de suite.
struct FriezeItem
{
	std::shared_ptr<const EntablatureObject> entablature;
	std::size_t                              index = 0;
};

struct OrnamentItem
{
	std::shared_ptr<const EntablatureObject> entablature;
	bool                                     regula = true;
	std::size_t                              index = 0;
};

struct PorchItem
{
	std::shared_ptr<const CellaLayoutObject> layout;
	std::size_t                              index = 0;
};

template <typename T>
std::shared_ptr<const T> ObjectOf (const TerminalCall &call, std::size_t i)
{
	const auto *object = std::any_cast<std::shared_ptr<const T>> (&call.positional.at (i).object);
	if (!object || !*object)
		throw std::logic_error (call.terminal + " : objet de type inattendu");
	return *object;
}

template <typename T>
const T &PayloadOf (const TerminalCall &call, std::size_t i, const char *expected)
{
	const T *element = std::any_cast<T> (&call.positional.at (i).frame.payload);
	if (!element)
		Refuse (call, std::string ("element de '") + expected + "' attendu");
	return *element;
}

double FiniteNumber (const TerminalCall &call, std::size_t i, const char *what)
{
	const double x = call.positional.at (i).number;
	if (!std::isfinite (x))
		Refuse (call, std::string (what) + " non fini");
	return x;
}

int Rank (const TerminalCall &call, std::size_t i)
{
	const double x = FiniteNumber (call, i, "rang");
	if (x < 0.0 || x != std::floor (x) || x > 1e6)
		Refuse (call, "rang entier de 0 a 10^6 attendu");
	return static_cast<int> (x);
}

PeristyleSide SideOf (const TerminalCall &call, std::size_t i)
{
	const std::string &s = call.positional.at (i).string;
	if (s == "Front") return PeristyleSide::Front;
	if (s == "Right") return PeristyleSide::Right;
	if (s == "Back") return PeristyleSide::Back;
	if (s == "Left") return PeristyleSide::Left;
	Refuse (call, "cote \"" + s + "\" : Front, Right, Back ou Left attendu");
}

const Frame &FrameOfCall (const TerminalCall &call) { return std::get<Volume> (call.shape).frame; }

MonumentData BlockData (const TerminalCall &call)
{
	MonumentData data;
	TempleMonumentBlock (call, data);
	return data;
}

// ---------------------------------------------------------------------------
// Constructeurs
// ---------------------------------------------------------------------------

std::vector<NamedParameter> Parameters (const std::vector<ScalarKey> &keys)
{
	std::vector<NamedParameter> out;
	for (const ScalarKey &k : keys)
		out.push_back ({k.key, k.unit, true, k.forms});
	return out;
}

void DoKrepis (const TerminalCall &call, PieceOutput &out)
{
	auto o = std::make_shared<KrepisObject> ();
	o->settings = MonumentKrepisSettings (BlockData (call));
	o->layout = LayoutKrepis (o->settings);
	out.Anchor ("dessus", o->layout.stylobateTop);
	out.Object (std::shared_ptr<const KrepisObject> (std::move (o)));
}

void DoPeristyle (const TerminalCall &call, PieceOutput &out)
{
	auto o = std::make_shared<PeristyleObject> ();
	o->settings = MonumentPeristyleSettings (BlockData (call));
	o->layout = LayoutPeristyle (o->settings);
	// Axes d'angle de la disposition (C-70) : premier et dernier axe de chaque rangee.
	out.Anchor ("axeXmin", o->layout.columns.front ().x);
	out.Anchor ("axeXmax", o->layout.halfWidth);
	out.Anchor ("axeYmin", o->layout.columns.front ().y);
	out.Anchor ("axeYmax", o->layout.halfDepth);
	out.Object (std::shared_ptr<const PeristyleObject> (std::move (o)));
}

void DoColumns (const TerminalCall &call, PieceOutput &out)
{
	auto o = std::make_shared<ColumnsObject> ();
	o->krepis = ObjectOf<KrepisObject> (call, 0);
	o->peristyle = ObjectOf<PeristyleObject> (call, 1);
	o->data = BlockData (call);
	o->column = MonumentColumnSettings (o->data, false);
	o->cornerColumn = MonumentColumnSettings (o->data, true);
	o->layout = classical::detail::LayoutTempleColumns (o->krepis->settings, o->peristyle->settings, o->column, o->cornerColumn);
	const float top = classical::detail::RequireOneColumnTop (o->column, o->cornerColumn);
	o->columnMesh = BuildGreekDoricColumnMesh (o->column);
	o->cornerMesh = BuildGreekDoricColumnMesh (o->cornerColumn);
	out.Anchor ("sommet", static_cast<double> (top) + FrameOfCall (call).t.z);
	out.Object (std::shared_ptr<const ColumnsObject> (std::move (o)));
}

void DoEntablature (const TerminalCall &call, PieceOutput &out)
{
	auto o = std::make_shared<EntablatureObject> ();
	o->peristyle = ObjectOf<PeristyleObject> (call, 0);
	o->settings = MonumentEntablatureSettings (BlockData (call));
	const classical::detail::CheckedEntablature checked = classical::detail::CheckEntablature (o->settings);
	o->measured.emplace (classical::detail::MeasureEntablature (checked));
	o->section = classical::detail::EntablatureSection (*o->measured);
	o->frieze = classical::detail::PlaceFrieze (*o->measured, o->peristyle->layout);
	if (o->settings.regulae || o->settings.mutules)
		o->ornaments = classical::detail::PlaceOrnaments (*o->measured, o->peristyle->layout, o->frieze);
	out.Object (std::shared_ptr<const EntablatureObject> (std::move (o)));
}

void DoPediment (const TerminalCall &call, PieceOutput &out)
{
	auto o = std::make_shared<PedimentObject> ();
	o->entablature = ObjectOf<EntablatureObject> (call, 0);
	o->settings = MonumentPedimentSettings (BlockData (call));
	o->checked.emplace (classical::detail::CheckPediment (o->settings, o->entablature->measured->Checked ()));
	classical::detail::RequirePedimentTopWithinCrown (*o->checked, o->entablature->peristyle->layout.halfWidth);
	out.Object (std::shared_ptr<const PedimentObject> (std::move (o)));
}

void DoCella (const TerminalCall &call, PieceOutput &out)
{
	auto o = std::make_shared<CellaObject> ();
	o->columns = ObjectOf<ColumnsObject> (call, 0);
	MonumentData data = o->columns->data;
	TempleMonumentBlock (call, data);
	o->settings = MonumentCellaSettings (data);
	o->settings.porches = MonumentPorchSettings (data);
	// Ce que la cella et les colonnes suffisent a valider (C-107) : sa mise en
	// place sur la krepis, puis son emprise hors des colonnes du peristyle.
	o->layout = LayoutGreekCella (o->settings, o->columns->krepis->layout);
	classical::detail::RequireCellaInTemple (o->layout, o->columns->layout, nullptr, nullptr);
	o->porchColumnMesh = BuildGreekDoricColumnMesh (o->settings.porches->column);
	out.Object (std::shared_ptr<const CellaObject> (std::move (o)));
}

// ---------------------------------------------------------------------------
// Pieces et suites
// ---------------------------------------------------------------------------

void DoKrepisCourse (const TerminalCall &call, PieceOutput &out)
{
	KrepisBox box;
	box.halfWidth = FiniteNumber (call, 0, "demi-largeur");
	box.halfDepth = FiniteNumber (call, 1, "demi-profondeur");
	box.zBottom = FiniteNumber (call, 2, "zBas");
	box.zTop = FiniteNumber (call, 3, "zHaut");
	if (!(box.halfWidth > 0.0 && box.halfWidth <= kKrepisMaxLength && box.halfDepth > 0.0 && box.halfDepth <= kKrepisMaxLength))
		Refuse (call, "demi-cotes dans ]0, kKrepisMaxLength] attendus");
	if (!(box.zBottom < box.zTop))
		Refuse (call, "zBas < zHaut attendu");
	out.Piece (*BuildKrepisCourseMesh (box), TempleAddress {TempleElement::KrepisStep, PeristyleSide::Front, Rank (call, 4)});
}

void DoColumn (const TerminalCall &call, PieceOutput &out)
{
	const std::shared_ptr<const ColumnsObject> co = ObjectOf<ColumnsObject> (call, 0);
	const std::string &kind = call.positional.at (1).string;
	if (kind != "courante" && kind != "angle")
		Refuse (call, "sorte \"" + kind + "\" : courante ou angle attendue");
	out.Piece (kind == "angle" ? *co->cornerMesh : *co->columnMesh,
	           TempleAddress {TempleElement::Column, SideOf (call, 2), Rank (call, 3)});
}

void DoRing (const TerminalCall &call, PieceOutput &out)
{
	const std::shared_ptr<const EntablatureObject> en = ObjectOf<EntablatureObject> (call, 0);
	const PeristyleLayout &p = en->peristyle->layout;
	out.Piece (*SweepRectangularRing (en->section, p.halfWidth, p.halfDepth, FiniteNumber (call, 1, "pied")),
	           TempleAddress {TempleElement::Entablature, PeristyleSide::Front, 0});
}

std::vector<SequenceElement> DoFrieze (const TerminalCall &call)
{
	const std::shared_ptr<const EntablatureObject> en = ObjectOf<EntablatureObject> (call, 0);
	std::vector<SequenceElement> out;
	for (std::size_t k = 0; k < en->frieze.triglyphs.size (); ++k)
		out.push_back ({{}, std::any (FriezeItem {en, k})});
	return out;
}

std::vector<SequenceElement> DoOrnaments (const TerminalCall &call, bool regulae)
{
	const std::shared_ptr<const EntablatureObject> en = ObjectOf<EntablatureObject> (call, 0);
	std::vector<SequenceElement> out;
	if (!en->ornaments)
		return out;
	const std::size_t n = regulae ? en->ornaments->regulae.size () : en->ornaments->mutules.size ();
	for (std::size_t k = 0; k < n; ++k)
		out.push_back ({{}, std::any (OrnamentItem {en, regulae, k})});
	return out;
}

void DoTriglyph (const TerminalCall &call, PieceOutput &out)
{
	const FriezeItem &e = PayloadOf<FriezeItem> (call, 0, "temple.frieze");
	const FriezePiece &piece = e.entablature->frieze.triglyphs.at (e.index);
	out.Piece (*BuildTriglyphMesh (e.entablature->settings, e.entablature->peristyle->layout, piece, FiniteNumber (call, 1, "pied")),
	           TempleAddress {TempleElement::Triglyph, piece.side, piece.rank});
}

void DoOrnament (const TerminalCall &call, PieceOutput &out, bool regula)
{
	const OrnamentItem &e = PayloadOf<OrnamentItem> (call, 0, regula ? "temple.regulae" : "temple.mutules");
	if (e.regula != regula)
		Refuse (call, regula ? "element de 'temple.regulae' attendu" : "element de 'temple.mutules' attendu");
	const OrnamentLayout &layout = *e.entablature->ornaments;
	const OrnamentPiece &piece = regula ? layout.regulae.at (e.index) : layout.mutules.at (e.index);
	out.Piece (*BuildOrnamentMesh (e.entablature->settings, e.entablature->peristyle->layout, layout, piece,
	                               FiniteNumber (call, 1, "pied")),
	           TempleAddress {regula ? TempleElement::Regula : TempleElement::Mutule, piece.side, piece.rank});
}

// Pieces du fronton dans l'ordre de BuildPedimentPieces : Front, Back, comble.
std::unique_ptr<Mesh> PedimentPiece (const TerminalCall &call, std::size_t k)
{
	const std::shared_ptr<const PedimentObject> pd = ObjectOf<PedimentObject> (call, 0);
	const EntablatureObject &en = *pd->entablature;
	std::vector<std::unique_ptr<Mesh>> pieces =
		classical::detail::BuildPedimentPieces (*pd->checked, en.measured->Checked (), en.peristyle->layout,
	                                 FiniteNumber (call, call.positional.size () - 1, "pied"), [] (const Mesh &) {});
	if (pieces.size () != 3)
		throw std::logic_error (call.terminal + " : fronton de " + std::to_string (pieces.size ()) + " pieces, 3 attendues");
	return std::move (pieces[k]);
}

void DoRakingCornice (const TerminalCall &call, PieceOutput &out)
{
	const PeristyleSide side = SideOf (call, 1);
	if (side != PeristyleSide::Front && side != PeristyleSide::Back)
		Refuse (call, "cote Front ou Back attendu");
	out.Piece (*PedimentPiece (call, side == PeristyleSide::Front ? 0 : 1), TempleAddress {TempleElement::RakingCornice, side, 0});
}

void DoRoofPocket (const TerminalCall &call, PieceOutput &out)
{
	out.Piece (*PedimentPiece (call, 2), TempleAddress {TempleElement::Roof, PeristyleSide::Front, 0});
}

void DoCellaPieces (const TerminalCall &call, PieceOutput &out)
{
	const std::shared_ptr<const CellaObject> ce = ObjectOf<CellaObject> (call, 0);
	const std::shared_ptr<const EntablatureObject> en = ObjectOf<EntablatureObject> (call, 1);
	const ColumnsObject &co = *ce->columns;
	if (en->peristyle != co.peristyle)
		Refuse (call, "entablement et colonnes poses sur deux objets de peristyle differents");
	auto o = std::make_shared<CellaLayoutObject> ();
	o->cella = ce;
	o->layout = ce->layout;
	TempleLayout ring = co.layout;
	ring.entablatureFoot = FiniteNumber (call, 2, "pied");
	classical::detail::RequireCellaInTemple (o->layout, ring, &en->settings, &*en->measured);
	for (const CellaPiece &piece : BuildGreekCellaPieces (ce->settings, o->layout))
		out.Piece (*piece.mesh, TempleAddressOf (piece));
	out.Object (std::shared_ptr<const CellaLayoutObject> (std::move (o)));
}

std::vector<SequenceElement> DoPorchAxes (const TerminalCall &call)
{
	const std::shared_ptr<const CellaLayoutObject> cl = ObjectOf<CellaLayoutObject> (call, 0);
	std::vector<SequenceElement> out;
	for (std::size_t k = 0; k < cl->layout.porchColumns.size (); ++k)
	{
		const CellaPorchColumn &c = cl->layout.porchColumns[k];
		out.push_back ({{c.x, c.y, c.z}, std::any (PorchItem {cl, k})});
	}
	return out;
}

void DoPorchColumn (const TerminalCall &call, PieceOutput &out)
{
	const std::shared_ptr<const CellaObject> ce = ObjectOf<CellaObject> (call, 0);
	const PorchItem &e = PayloadOf<PorchItem> (call, 1, "temple.porchAxes");
	if (e.layout->cella != ce)
		Refuse (call, "element d'une autre cella");
	const CellaPorchColumn &c = e.layout->layout.porchColumns.at (e.index);
	out.Piece (*ce->porchColumnMesh, TempleAddress {TempleElement::PorchColumn, c.side, c.index});
}

TerminalDeclaration Constructor (const char *name, std::vector<PositionalParameter> positional, std::vector<NamedParameter> named,
                                 std::vector<std::string> anchors, PiecesFunction f)
{
	TerminalDeclaration t;
	t.name = name;
	t.positional = std::move (positional);
	t.named = std::move (named);
	t.anchorFields = std::move (anchors);
	t.object = name;
	t.pieces = std::move (f);
	return t;
}

TerminalDeclaration PiecesTerminal (const char *name, std::vector<PositionalParameter> positional, PiecesFunction f)
{
	TerminalDeclaration t;
	t.name = name;
	t.positional = std::move (positional);
	t.pieces = std::move (f);
	return t;
}

TerminalDeclaration SequenceTerminal (const char *name, std::vector<PositionalParameter> positional, SequenceFunction f)
{
	TerminalDeclaration t;
	t.name = name;
	t.kind = TerminalDeclaration::Kind::Sequence;
	t.positional = std::move (positional);
	t.sequence = std::move (f);
	return t;
}

} // namespace

void TempleMonumentBlock (const TerminalCall &call, MonumentData &data)
{
	if (call.terminal == "temple.krepis")
	{
		FillScalars (call, KrepisKeys (), data);
		data.present.krepis = true;
	}
	else if (call.terminal == "temple.peristyle")
	{
		FillScalars (call, PeristyleKeys (), data);
		data.present.peristyle = true;
		data.present.controls = true;
	}
	else if (call.terminal == "temple.columns")
	{
		FillScalars (call, ColumnKeys (), data);
		data.present.columns = true;
	}
	else if (call.terminal == "temple.entablature")
	{
		FillScalars (call, EntablatureKeys (), data);
		FillSeries (call, "triglyphDivisions", kDivisionWords, data.entablature.triglyphDivisions);
		data.present.entablature = true;
	}
	else if (call.terminal == "temple.pediment")
	{
		FillScalars (call, PedimentKeys (), data);
		FillSeries (call, "rakingHeights", kRakingWords, data.pediment.rakingHeights);
		FillPolygon (call, "rakingSection", data.pediment.rakingSection);
		data.present.pediment = true;
	}
	else if (call.terminal == "temple.cella")
	{
		FillScalars (call, CellaKeys (), data);
		data.present.cella = true;
	}
	else
		throw std::invalid_argument ("TempleMonumentBlock : '" + call.terminal + "' n'est pas un constructeur de temple.*");
}

LibraryDeclaration TempleLibrary ()
{
	LibraryDeclaration l;
	l.name = "temple";

	std::vector<NamedParameter> entablature = Parameters (EntablatureKeys ());
	entablature.push_back ({"triglyphDivisions", "m", true, {ArgumentForm::Series}});
	std::vector<NamedParameter> pediment = Parameters (PedimentKeys ());
	pediment.push_back ({"rakingHeights", "m", true, {ArgumentForm::Series}});
	pediment.push_back ({"rakingSection", "m", true, {ArgumentForm::Polygon}});

	const PositionalParameter num (Genre::Num), str (Genre::Str), frame (Genre::Frame);
	l.terminals.push_back (Constructor ("krepis", {}, Parameters (KrepisKeys ()), {"dessus"}, DoKrepis));
	l.terminals.push_back (Constructor ("peristyle", {}, Parameters (PeristyleKeys ()), {"axeXmin", "axeXmax", "axeYmin", "axeYmax"}, DoPeristyle));
	l.terminals.push_back (Constructor ("columns", {ObjectParameter ("krepis"), ObjectParameter ("peristyle")},
	                                    Parameters (ColumnKeys ()), {"sommet"}, DoColumns));
	l.terminals.push_back (Constructor ("entablature", {ObjectParameter ("peristyle")}, std::move (entablature), {}, DoEntablature));
	l.terminals.push_back (Constructor ("pediment", {ObjectParameter ("entablature")}, std::move (pediment), {}, DoPediment));
	l.terminals.push_back (Constructor ("cella", {ObjectParameter ("columns")}, Parameters (CellaKeys ()), {}, DoCella));

	l.terminals.push_back (PiecesTerminal ("krepisCourse", {num, num, num, num, num}, DoKrepisCourse));
	l.terminals.push_back (PiecesTerminal ("column", {ObjectParameter ("columns"), str, str, num}, DoColumn));
	l.terminals.push_back (PiecesTerminal ("ring", {ObjectParameter ("entablature"), num}, DoRing));
	l.terminals.push_back (PiecesTerminal ("triglyph", {frame, num}, DoTriglyph));
	l.terminals.push_back (PiecesTerminal ("regula", {frame, num}, [] (const TerminalCall &c, PieceOutput &o) { DoOrnament (c, o, true); }));
	l.terminals.push_back (PiecesTerminal ("mutule", {frame, num}, [] (const TerminalCall &c, PieceOutput &o) { DoOrnament (c, o, false); }));
	l.terminals.push_back (PiecesTerminal ("rakingCornice", {ObjectParameter ("pediment"), str, num}, DoRakingCornice));
	l.terminals.push_back (PiecesTerminal ("roofPocket", {ObjectParameter ("pediment"), num}, DoRoofPocket));
	TerminalDeclaration cellaPieces =
		PiecesTerminal ("cellaPieces", {ObjectParameter ("cella"), ObjectParameter ("entablature"), num}, DoCellaPieces);
	cellaPieces.object = "cellaLayout";
	l.terminals.push_back (std::move (cellaPieces));
	l.terminals.push_back (PiecesTerminal ("porchColumn", {ObjectParameter ("cella"), frame}, DoPorchColumn));

	l.terminals.push_back (SequenceTerminal ("frieze", {ObjectParameter ("entablature")}, DoFrieze));
	l.terminals.push_back (SequenceTerminal ("regulae", {ObjectParameter ("entablature")}, [] (const TerminalCall &c) { return DoOrnaments (c, true); }));
	l.terminals.push_back (SequenceTerminal ("mutules", {ObjectParameter ("entablature")}, [] (const TerminalCall &c) { return DoOrnaments (c, false); }));
	l.terminals.push_back (SequenceTerminal ("porchAxes", {ObjectParameter ("cellaLayout")}, DoPorchAxes));
	return l;
}

} // namespace cgarchi::shape_grammar
