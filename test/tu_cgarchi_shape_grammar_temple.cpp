// Bibliotheque de grammaire `temple` (lot T3 du plan
// src/cgarchi/docs/temple_grammar_plan.md ; conventions C-54 a C-66 du document
// d'execution) : adaptateur DT-3 contre le document fige du cas (F-data, C-129),
// et chaque famille de pieces egale a l'octet a sa plage de BuildTempleMesh pour
// le cas par defaut.
//
// Les grammaires d'essai sont engendrees depuis le document fige monument/v25
// du cas (C-121) : chaque valeur ecrite en %.17g (relue au bit par strtod), les
// cotes des degres et les translations des colonnes prises dans la mise en place
// de BuildTempleMesh (plan T3 : colonnes retranslatees). Le document est
// l'entree, la comparaison se fait dans le meme processus : elle vaut sur toute
// plateforme.

#include <gtest/gtest.h>

#include <algorithm>
#include <any>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

#include <nlohmann/json.hpp>

#include <cgarchi/classical_greek_doric_column.h>
#include <cgarchi/classical_greek_entablature.h>
#include <cgarchi/classical_greek_entablature_detail.h>
#include <cgarchi/classical_greek_pediment_detail.h>
#include <cgarchi/classical_monument.h>
#include <cgarchi/classical_temple.h>
#include <cgarchi/shape_grammar_core.h>
#include <cgarchi/shape_grammar_temple.h>

#include "../src/cgmesh/mesh.h"

#include "tu_cgarchi_doric_temple_documents.h"

using namespace cgarchi::classical;
using namespace cgarchi::shape_grammar;
using nlohmann::json;

namespace
{

// ---------------------------------------------------------------------------
// Corpus admis : M puis K, dans l'ordre des rangs des documents figes (C-121)
// ---------------------------------------------------------------------------

struct Case
{
	int         columns = 6;
	std::string module = "0.5";
	std::string cella = "in_antis";
};

std::string Text17 (double x)
{
	char buffer[40];
	std::snprintf (buffer, sizeof buffer, "%.17g", x);
	return buffer;
}

std::vector<Case> AdmittedCases ()
{
	const std::vector<std::string> m = {"0.1", "0.37", "0.5", "1", "3"};
	const std::vector<std::string> k = {Text17 (std::nextafter (0.1, 1.0)), Text17 (std::nextafter (3.0, 0.0)), "0.13", "0.25",
	                                    "0.42", "0.7", "1.15", "1.9", "2.45"};
	std::vector<Case> out;
	for (const std::vector<std::string> *modules : {&m, &k})
		for (int c : {4, 6, 8, 10, 12})
			for (const std::string &module : *modules)
				for (const char *cella : {"in_antis", "aucune"})
					out.push_back ({c, module, cella});
	return out;
}

std::string NameOf (const Case &c) { return std::to_string (c.columns) + " / " + c.module + " / " + c.cella; }

// Nom du document fige du cas (C-121, C-129).
std::string DocumentFileName (const Case &c) { return doric_temple_documents::FileNameOf (AdmittedCases (), c); }

// Octets du document fige du cas.
std::string DocumentOf (const Case &c) { return doric_temple_documents::Read (DocumentFileName (c)); }

// ---------------------------------------------------------------------------
// Grammaire engendree depuis le document
// ---------------------------------------------------------------------------

// Cle "bloc.cle" a alterer d'1 ulp float (C-6), vide pour aucune.
using Alteration = std::string;

double Altered (double v) { return static_cast<double> (std::nextafter (static_cast<float> (v), INFINITY)); }

std::string Number (double v, bool alter) { return Text17 (alter ? Altered (v) : v); }

std::string List (const json &values, bool alter)
{
	std::string out = "[";
	for (std::size_t i = 0; i < values.size (); ++i)
		out += (i ? ", " : "") + Number (values[i].get<double> (), alter && i == values.size () / 2);
	return out + "]";
}

std::string UnitWord (const std::string &unit) { return unit == "\302\260" ? "deg" : unit; }

std::string Provenance (const json &v)
{
	std::string out;
	if (v.at ("status").get<std::string> () == "convention")
		out += " convention";
	const json &sources = v.at ("sources");
	for (std::size_t i = 0; i < sources.size (); ++i)
		out += (i ? ", " : " @") + sources[i].get<std::string> ();
	return out;
}

std::string Arguments (const json &doc, const std::string &block, const Alteration &alter)
{
	std::string out = " {\n";
	for (const auto &[key, v] : doc.at (block).items ())
	{
		const bool a = alter == block + "." + key;
		out += "        " + key + " = ";
		const std::string unit = UnitWord (v.at ("unit").get<std::string> ());
		if (v.at ("status").get<std::string> () == "manquant")
			out += "manquant " + unit;
		else if (v.contains ("kinds"))
		{
			out += "serie " + List (v.at ("values"), a) + " kinds [";
			const json &kinds = v.at ("kinds");
			for (std::size_t i = 0; i < kinds.size (); ++i)
				out += (i ? ", \"" : "\"") + kinds[i].get<std::string> () + "\"";
			out += "] " + unit + Provenance (v);
		}
		else if (v.contains ("u"))
			out += "polygone u " + List (v.at ("u"), a) + " h " + List (v.at ("h"), false) + " " + unit + Provenance (v);
		else
			out += Number (v.at ("value").get<double> (), a) + " " + unit + Provenance (v);
		out += "\n";
	}
	return out + "    }";
}

const char *SideName (PeristyleSide s)
{
	switch (s)
	{
	case PeristyleSide::Front: return "Front";
	case PeristyleSide::Right: return "Right";
	case PeristyleSide::Back: return "Back";
	case PeristyleSide::Left: return "Left";
	}
	return "?";
}

// Les six constructeurs ; avec `layout`, les pieces dans l'ordre de
// BuildTempleMesh : degres, colonnes, anneau, triglyphes, regulae, mutules,
// corniches rampantes Front et Back, comble, cella, colonnes des porches.
std::string TempleText (const json &doc, const TempleLayout *layout, const Alteration &alter = {})
{
	const bool cella = doc.contains ("cella");
	std::string t = "grammar temple-essai/v2\nuses temple\n";
	for (const auto &[id, label] : doc.at ("sources").items ())
		t += "source " + id + " \"" + label.get<std::string> () + "\"\n";
	t += "axiom Temple\nTemple --> {\n";
	t += "    temple.krepis" + Arguments (doc, "krepis", alter) + " -> kr\n";
	t += "    temple.peristyle" + Arguments (doc, "peristyle", alter) + " -> pe\n";
	t += "    temple.columns(kr, pe)" + Arguments (doc, "columns", alter) + " @ (0, 0, kr.dessus) -> co\n";
	t += "    temple.entablature(pe)" + Arguments (doc, "entablature", alter) + " -> en\n";
	t += "    temple.pediment(en)" + Arguments (doc, "pediment", alter) + " -> pd\n";
	if (cella)
		t += "    temple.cella(co)" + Arguments (doc, "cella", alter) + " -> ce\n";
	if (layout)
	{
		for (std::size_t k = 0; k < layout->krepis.steps.size (); ++k)
		{
			const KrepisBox &b = layout->krepis.steps[k];
			t += "    temple.krepisCourse(" + Number (b.halfWidth, false) + ", " + Number (b.halfDepth, false) + ", " +
			     Number (b.zBottom, false) + ", " + Number (b.zTop, alter == "krepisCourse.zTop" && k == 0) + ", " +
			     std::to_string (k) + ")\n";
		}
		for (const TemplePlacement &c : layout->columns)
			t += std::string ("    temple.column(co, \"") + (c.corner ? "angle" : "courante") + "\", \"" + SideName (c.address.side) +
			     "\", " + std::to_string (c.address.index) + ") @ (" + Number (c.x, false) + ", " + Number (c.y, false) + ", " +
			     Number (c.z, false) + ")\n";
		t += "    temple.ring(en, co.sommet)\n"
		     "    each p in temple.frieze(en) : temple.triglyph(p, co.sommet)\n"
		     "    each p in temple.regulae(en) : temple.regula(p, co.sommet)\n"
		     "    each p in temple.mutules(en) : temple.mutule(p, co.sommet)\n"
		     "    temple.rakingCornice(pd, \"Front\", co.sommet)\n"
		     "    temple.rakingCornice(pd, \"Back\", co.sommet)\n"
		     "    temple.roofPocket(pd, co.sommet)\n";
		if (cella)
			t += "    temple.cellaPieces(ce, en, co.sommet) -> cl\n"
			     "    each p in temple.porchAxes(cl) : temple.porchColumn(ce, p) @ p\n";
	}
	return t + "}\n";
}

std::shared_ptr<const LibraryRegistry> Temple (std::shared_ptr<std::vector<TerminalCall>> constructors = nullptr)
{
	LibraryDeclaration l = TempleLibrary ();
	if (constructors)
		for (TerminalDeclaration &t : l.terminals)
		{
			static const std::set<std::string> names = {"krepis", "peristyle", "columns", "entablature", "pediment", "cella"};
			if (!names.count (t.name))
				continue;
			PiecesFunction f = t.pieces;
			t.pieces = [f, constructors] (const TerminalCall &call, PieceOutput &out) {
				constructors->push_back (call);
				f (call, out);
			};
		}
	auto r = std::make_shared<LibraryRegistry> ();
	r->Add (std::move (l));
	return r;
}

void DeriveText (const std::string &text, MeshSink &sink, std::shared_ptr<std::vector<TerminalCall>> constructors = nullptr)
{
	Derive (Instantiate (LoadGrammar (text, "temple-essai.grammar", Temple (constructors)), {}), sink);
}

// ---------------------------------------------------------------------------
// F-data : MonumentData de l'adaptateur contre ParseMonument du document (C-63)
// ---------------------------------------------------------------------------

using FieldOf = std::function<const MonumentValue & (const MonumentData &)>;

#define CG_FIELD(block, key) {#block "." #key, [] (const MonumentData &d) -> const MonumentValue & { return d.block.key; }}

const std::map<std::string, FieldOf> &ScalarFields ()
{
	static const std::map<std::string, FieldOf> fields = {
		CG_FIELD (krepis, stylobateWidth), CG_FIELD (krepis, stylobateLength), CG_FIELD (krepis, stepCount),
		CG_FIELD (krepis, stylobateHeight), CG_FIELD (krepis, secondStepHeight), CG_FIELD (krepis, thirdStepHeight),
		CG_FIELD (krepis, secondStepTread), CG_FIELD (krepis, thirdStepTread), CG_FIELD (krepis, cornerMargin),
		CG_FIELD (krepis, euthynteriaHeight), CG_FIELD (krepis, euthynteriaTread),
		CG_FIELD (peristyle, frontColumns), CG_FIELD (peristyle, flankColumns), CG_FIELD (peristyle, frontSpacing),
		CG_FIELD (peristyle, flankSpacing), CG_FIELD (peristyle, frontCornerSpacing), CG_FIELD (peristyle, flankCornerSpacing),
		CG_FIELD (columns, lowerDiameter), CG_FIELD (columns, cornerLowerDiameter), CG_FIELD (columns, upperDiameter),
		CG_FIELD (columns, height), CG_FIELD (columns, fluteCount), CG_FIELD (columns, fluteDepth),
		CG_FIELD (columns, entasisSagitta), CG_FIELD (columns, entasisHeight), CG_FIELD (columns, abacusHeight),
		CG_FIELD (columns, abacusHalfWidth), CG_FIELD (columns, echinusHeight), CG_FIELD (columns, echinusJunctionDepth),
		CG_FIELD (columns, echinusJunctionRetreat), CG_FIELD (columns, echinusTopRetreat), CG_FIELD (columns, echinusLipRadius),
		CG_FIELD (columns, annuletCount), CG_FIELD (columns, annuletsHeight), CG_FIELD (columns, annuletsTopRetreat),
		CG_FIELD (columns, annuletsBottomRetreat), CG_FIELD (columns, hypotrachelionHeight), CG_FIELD (columns, grooveHeight),
		CG_FIELD (columns, grooveDepth),
		CG_FIELD (entablature, architraveHeight), CG_FIELD (entablature, taeniaHeight), CG_FIELD (entablature, regulaHeight),
		CG_FIELD (entablature, guttaeHeight), CG_FIELD (entablature, architraveFaceHeight), CG_FIELD (entablature, friezeHeight),
		CG_FIELD (entablature, triglyphCapitalHeight), CG_FIELD (entablature, corniceHeight),
		CG_FIELD (entablature, mutulePlateHeight), CG_FIELD (entablature, dripHeight), CG_FIELD (entablature, coronaHeight),
		CG_FIELD (entablature, filletHeight), CG_FIELD (entablature, crownHeight),
		CG_FIELD (entablature, architraveTopProjection), CG_FIELD (entablature, architraveFootProjection),
		CG_FIELD (entablature, taeniaProjection), CG_FIELD (entablature, triglyphFace),
		CG_FIELD (entablature, triglyphCapitalBandProjection), CG_FIELD (entablature, triglyphCapitalListelProjection),
		CG_FIELD (entablature, triglyphCapitalListelHeight), CG_FIELD (entablature, triglyphCapitalBandHeight),
		CG_FIELD (entablature, metopeFace), CG_FIELD (entablature, mutulePlateProjection), CG_FIELD (entablature, dripProjection),
		CG_FIELD (entablature, coronaProjection), CG_FIELD (entablature, filletProjection), CG_FIELD (entablature, crownProjection),
		CG_FIELD (entablature, innerFace), CG_FIELD (entablature, triglyphWidth), CG_FIELD (entablature, metopeWidth),
		CG_FIELD (entablature, channelDepth), CG_FIELD (entablature, regulaProjection), CG_FIELD (entablature, regulaGuttaCount),
		CG_FIELD (entablature, regulaGuttaDiameter), CG_FIELD (entablature, regulaGuttaGap),
		CG_FIELD (entablature, regulaGuttaTopProjection), CG_FIELD (entablature, regulaGuttaFootProjection),
		CG_FIELD (entablature, mutuleWidth), CG_FIELD (entablature, mutuleDepth), CG_FIELD (entablature, soffitSlope),
		CG_FIELD (entablature, mutuleGuttaFrontDiameter), CG_FIELD (entablature, mutuleGuttaMiddleDiameter),
		CG_FIELD (entablature, mutuleGuttaRearDiameter), CG_FIELD (entablature, mutuleGuttaFrontGap),
		CG_FIELD (entablature, mutuleGuttaRearGap), CG_FIELD (entablature, mutuleGuttaHeight),
		CG_FIELD (entablature, mutuleGuttaEdgeAxis), CG_FIELD (entablature, mutuleGuttaPerRow),
		CG_FIELD (entablature, mutuleGuttaFootFlare),
		CG_FIELD (pediment, apexRise), CG_FIELD (pediment, rakingRun), CG_FIELD (pediment, rakingProjection),
		CG_FIELD (pediment, tympanumFace), CG_FIELD (pediment, sima),
		CG_FIELD (cella, toichobateRise), CG_FIELD (cella, pteronEast), CG_FIELD (cella, pteronWest),
		CG_FIELD (cella, toichobateOverhang), CG_FIELD (cella, longWallThickness), CG_FIELD (cella, longWallSpan),
		CG_FIELD (cella, wallTop), CG_FIELD (cella, eastCrossWallPosition), CG_FIELD (cella, eastCrossWallThickness),
		CG_FIELD (cella, westCrossWallPosition), CG_FIELD (cella, westCrossWallThickness), CG_FIELD (cella, doorWidth),
		CG_FIELD (cella, lintelHeight), CG_FIELD (cella, doorJambOffset), CG_FIELD (cella, thresholdLength),
		CG_FIELD (cella, thresholdProjection), CG_FIELD (cella, thresholdDepth), CG_FIELD (cella, naosFloorHeight),
		CG_FIELD (cella, eastAntaRetreat), CG_FIELD (cella, westAntaRetreat), CG_FIELD (cella, antaInnerProjection),
		CG_FIELD (cella, antaOuterProjection), CG_FIELD (cella, antaHeadLength), CG_FIELD (cella, porchColumnDiameter),
		CG_FIELD (cella, porchColumnHeight), CG_FIELD (cella, porchColumnOffset), CG_FIELD (cella, pronaosColumnAxis),
		CG_FIELD (cella, opisthodomosColumnAxis), CG_FIELD (cella, porchArchitraveHeight), CG_FIELD (cella, porchFriezeHeight),
		CG_FIELD (cella, porchEntablatureDepth), CG_FIELD (cella, porchEntablatureFront),
	};
	return fields;
}

#undef CG_FIELD

bool SameBits (double a, double b) { return std::memcmp (&a, &b, sizeof a) == 0; }

bool SameBits (const std::vector<double> &a, const std::vector<double> &b)
{
	return a.size () == b.size () && std::equal (a.begin (), a.end (), b.begin (), [] (double x, double y) { return SameBits (x, y); });
}

bool SameValue (const MonumentValue &a, const MonumentValue &b)
{
	return a.value.has_value () == b.value.has_value () && (!a.value || SameBits (*a.value, *b.value)) && a.unit == b.unit &&
	       a.status == b.status && a.sources == b.sources;
}

template <typename Series> bool SameSeries (const Series &a, const Series &b)
{
	return SameBits (a.values, b.values) && a.kinds == b.kinds && a.unit == b.unit && a.status == b.status && a.sources == b.sources;
}

bool SamePolygon (const MonumentPolygon &a, const MonumentPolygon &b)
{
	return SameBits (a.u, b.u) && SameBits (a.h, b.h) && a.unit == b.unit && a.status == b.status && a.sources == b.sources;
}

// Champs differents, "bloc.cle", entre l'adaptateur (constructeurs d'une
// derivation de `text`) et le document.
std::vector<std::string> DataDifferences (const std::string &document, const std::string &text)
{
	const MonumentData expected = ParseMonument (document);
	auto calls = std::make_shared<std::vector<TerminalCall>> ();
	MeshSink sink;
	DeriveText (text, sink, calls);
	MonumentData adapted;
	for (const TerminalCall &call : *calls)
		TempleMonumentBlock (call, adapted);
	std::vector<std::string> out;
	if (calls->size () != (expected.present.cella ? 6u : 5u))
		out.push_back ("constructeurs : " + std::to_string (calls->size ()));
	for (const auto &[name, field] : ScalarFields ())
	{
		const std::string block = name.substr (0, name.find ('.'));
		if (block == "cella" && !expected.present.cella)
			continue;
		if (!SameValue (field (adapted), field (expected)))
			out.push_back (name);
	}
	if (!SameSeries (adapted.entablature.triglyphDivisions, expected.entablature.triglyphDivisions))
		out.push_back ("entablature.triglyphDivisions");
	if (!SameSeries (adapted.pediment.rakingHeights, expected.pediment.rakingHeights))
		out.push_back ("pediment.rakingHeights");
	if (!SamePolygon (adapted.pediment.rakingSection, expected.pediment.rakingSection))
		out.push_back ("pediment.rakingSection");
	const MonumentBlocks &a = adapted.present, &e = expected.present;
	if (a.krepis != e.krepis || a.peristyle != e.peristyle || a.columns != e.columns || a.entablature != e.entablature ||
	    a.pediment != e.pediment || a.cella != e.cella || a.controls != e.controls)
		out.push_back ("present");
	return out;
}

// ---------------------------------------------------------------------------
// Familles : plages de BuildTempleMesh contre pieces du puits
// ---------------------------------------------------------------------------

struct Reference
{
	std::string                 document;
	json                        doc;
	TempleLayout                layout;
	std::vector<TempleMeshPart> parts;
	std::unique_ptr<Mesh>       mesh;
	MeshSink                    sink;   // derivation fidele
};

const Reference &DefaultTemple ()
{
	static const Reference r = [] {
		Reference out;
		out.document = DocumentOf (Case ());
		out.doc = json::parse (out.document);
		const MonumentData data = ParseMonument (out.document);
		TempleSettings settings = MonumentTempleSettings (data);
		settings.cella = MonumentCellaSettings (data);
		settings.cella->porches = MonumentPorchSettings (data);
		out.mesh = BuildTempleMesh (settings, &out.layout, &out.parts);
		DeriveText (TempleText (out.doc, &out.layout), out.sink);
		return out;
	}();
	return r;
}

using Family = std::set<TempleElement>;

const Family kKrepis = {TempleElement::KrepisStep};
const Family kColumns = {TempleElement::Column};
const Family kRing = {TempleElement::Entablature};
const Family kOrnaments = {TempleElement::Triglyph, TempleElement::Regula, TempleElement::Mutule};
const Family kPediment = {TempleElement::RakingCornice, TempleElement::Roof};
const Family kPorchColumns = {TempleElement::PorchColumn};

// Cella : tout ce qui n'est d'aucune autre famille.
bool InFamily (const Family &f, TempleElement e)
{
	if (!f.empty ())
		return f.count (e) != 0;
	for (const Family *other : {&kKrepis, &kColumns, &kRing, &kOrnaments, &kPediment, &kPorchColumns})
		if (other->count (e))
			return false;
	return true;
}

// Premiere difference de la famille `f` (vide pour la cella) entre `sink` et
// BuildTempleMesh ; "" si egales a l'octet (sommets, faces rapportees au
// premier sommet de la piece, adresses, dans l'ordre).
std::string FamilyDifference (const MeshSink &sink, const Family &f)
{
	const Reference &r = DefaultTemple ();
	std::vector<const TempleMeshPart *> expected;
	for (const TempleMeshPart &p : r.parts)
		if (InFamily (f, p.address.element))
			expected.push_back (&p);
	std::vector<const MeshPart *> got;
	for (const MeshPart &p : sink.Parts ())
	{
		const TempleAddress *a = std::any_cast<TempleAddress> (&p.tag);
		if (!a)
			return "piece sans adresse, terminal " + p.terminal;
		if (InFamily (f, a->element))
			got.push_back (&p);
	}
	if (expected.empty ())
		return "famille vide";
	if (got.size () != expected.size ())
		return "pieces : " + std::to_string (got.size ()) + " au lieu de " + std::to_string (expected.size ());
	const std::vector<float> &rv = r.mesh->GetVertices ();
	for (std::size_t k = 0; k < got.size (); ++k)
	{
		const TempleMeshPart &e = *expected[k];
		const MeshPart &g = *got[k];
		const TempleAddress &a = *std::any_cast<TempleAddress> (&g.tag);
		const std::string at = "piece " + std::to_string (k) + " (" + g.terminal + ")";
		if (a.element != e.address.element || a.side != e.address.side || a.index != e.address.index)
			return at + " : adresse";
		if (g.vertexCount != e.vertexCount || g.faceCount != e.faceCount)
			return at + " : comptes " + std::to_string (g.vertexCount) + "/" + std::to_string (g.faceCount) + " au lieu de " +
			       std::to_string (e.vertexCount) + "/" + std::to_string (e.faceCount);
		if (std::memcmp (sink.Vertices ().data () + 3 * g.firstVertex, rv.data () + 3 * e.firstVertex, 3 * e.vertexCount * sizeof (float)) != 0)
			return at + " : sommets";
		for (unsigned i = 0; i < 3 * e.faceCount; ++i)
			if (sink.Faces ()[3 * g.firstFace + i] - g.firstVertex != r.mesh->GetFaceVertex ((e.firstFace * 3 + i) / 3, i % 3) - e.firstVertex)
				return at + " : faces";
	}
	return "";
}

// Famille egale a l'octet sur la derivation fidele ; differente sur la
// derivation dont `alter` est altere d'1 ulp float (C-6, C-66).
void ExpectFamily (const Family &f, const Alteration &alter)
{
	const Reference &r = DefaultTemple ();
	EXPECT_EQ(FamilyDifference (r.sink, f), "");
	MeshSink altered;
	ASSERT_NO_THROW(DeriveText (TempleText (r.doc, &r.layout, alter), altered)) << alter;
	EXPECT_NE(FamilyDifference (altered, f), "") << alter << " : alteration sans effet sur la famille";
}

} // namespace

// ---------------------------------------------------------------------------
// Adaptateur (F-data)
// ---------------------------------------------------------------------------

TEST(TEST_cgarchi_shape_grammar_temple, the_scalar_field_table_has_the_125_keys_of_the_document)
{
	EXPECT_EQ(ScalarFields ().size (), 125u);
}

// Le repertoire des documents figes contient exactement les 140 documents des
// cas admis et son README (C-121, C-129).
TEST(TEST_cgarchi_shape_grammar_temple, the_frozen_documents_are_the_admitted_cases_and_their_readme)
{
	const std::vector<Case> admitted = AdmittedCases ();
	ASSERT_EQ(admitted.size (), 140u);
	std::set<std::string> expected = {"README.md"};
	for (const Case &c : admitted)
		expected.insert (DocumentFileName (c));
	ASSERT_EQ(expected.size (), 141u);

	std::error_code error;
	std::set<std::string> present;
	for (const std::filesystem::directory_entry &e : std::filesystem::directory_iterator (doric_temple_documents::kDirectory, error))
		present.insert (e.path ().filename ().string ());
	ASSERT_FALSE(error) << doric_temple_documents::kDirectory << " : " << error.message ();
	for (const std::string &name : expected)
		EXPECT_TRUE(present.count (name)) << "absent : " << name;
	for (const std::string &name : present)
		EXPECT_TRUE(expected.count (name)) << "en trop : " << name;
}

TEST(TEST_cgarchi_shape_grammar_temple, every_admitted_case_lands_bit_exact_through_the_adapter)
{
	const std::vector<Case> cases = AdmittedCases ();
	ASSERT_EQ(cases.size (), 140u);
	int equal = 0;
	for (const Case &c : cases)
	{
		const std::string document = DocumentOf (c);
		const std::vector<std::string> d = DataDifferences (document, TempleText (json::parse (document), nullptr));
		EXPECT_TRUE(d.empty ()) << NameOf (c) << " : " << (d.empty () ? "" : d.front ()) << " (" << d.size () << " champs)";
		equal += d.empty () ? 1 : 0;
	}
	EXPECT_EQ(equal, 140);
}

TEST(TEST_cgarchi_shape_grammar_temple, the_adapter_comparison_sees_one_float_ulp)
{
	const Reference &r = DefaultTemple ();
	for (const char *key : {"krepis.stylobateHeight", "columns.height", "entablature.soffitSlope", "pediment.rakingHeights",
	                        "pediment.rakingSection", "cella.wallTop"})
	{
		const std::vector<std::string> d = DataDifferences (r.document, TempleText (r.doc, nullptr, key));
		ASSERT_EQ(d.size (), 1u) << key;
		EXPECT_EQ(d.front (), key);
	}
}

TEST(TEST_cgarchi_shape_grammar_temple, the_adapter_writes_the_grammar_line_as_readme)
{
	const Reference &r = DefaultTemple ();
	auto calls = std::make_shared<std::vector<TerminalCall>> ();
	MeshSink sink;
	DeriveText (TempleText (r.doc, nullptr), sink, calls);
	MonumentData data;
	TempleMonumentBlock (calls->front (), data);
	EXPECT_EQ(data.krepis.stylobateWidth.readme, "grammaire, l. " + std::to_string (calls->front ().named.at ("stylobateWidth").line));
	EXPECT_TRUE(data.present.krepis);
}

// ---------------------------------------------------------------------------
// Familles de pieces : cas par defaut (6, 0.5, in_antis), plan T3
// ---------------------------------------------------------------------------

TEST(TEST_cgarchi_shape_grammar_temple, krepis_courses_equal_their_ranges)
{
	ExpectFamily (kKrepis, "krepisCourse.zTop");
}

TEST(TEST_cgarchi_shape_grammar_temple, peristyle_columns_equal_their_ranges)
{
	ExpectFamily (kColumns, "columns.height");
}

TEST(TEST_cgarchi_shape_grammar_temple, the_ring_equals_its_range)
{
	ExpectFamily (kRing, "entablature.friezeHeight");
}

TEST(TEST_cgarchi_shape_grammar_temple, triglyphs_regulae_and_mutules_equal_their_ranges)
{
	ExpectFamily (kOrnaments, "entablature.triglyphFace");
}

TEST(TEST_cgarchi_shape_grammar_temple, raking_cornices_and_roof_equal_their_ranges)
{
	ExpectFamily (kPediment, "pediment.tympanumFace");
}

TEST(TEST_cgarchi_shape_grammar_temple, cella_pieces_equal_their_ranges)
{
	ExpectFamily ({}, "cella.longWallThickness");
}

TEST(TEST_cgarchi_shape_grammar_temple, porch_columns_equal_their_ranges)
{
	ExpectFamily (kPorchColumns, "cella.porchColumnDiameter");
}

// Les sept familles couvrent tout le maillage : le puits entier egal a
// BuildTempleMesh (P1 a P3), dans l'ordre des parties.
TEST(TEST_cgarchi_shape_grammar_temple, the_whole_default_temple_equals_build_temple_mesh)
{
	const Reference &r = DefaultTemple ();
	ASSERT_EQ(r.sink.Parts ().size (), r.parts.size ());
	EXPECT_EQ(r.sink.Vertices (), r.mesh->GetVertices ());
	std::vector<unsigned> faces;
	for (unsigned f = 0; f < r.mesh->GetNFaces (); ++f)
		for (unsigned k = 0; k < 3; ++k)
			faces.push_back (static_cast<unsigned> (r.mesh->GetFaceVertex (f, k)));
	EXPECT_EQ(r.sink.Faces (), faces);
}

// ---------------------------------------------------------------------------
// Validations croisees (C-61) et refus des terminaux
// ---------------------------------------------------------------------------

namespace
{

// Issue d'une derivation : "categorie|sujet" et motif de la faute (what ()
// sans "source, l. N : "), ou "derive".
struct Outcome
{
	std::string kind = "derive";
	std::string motif;
};

Outcome Derived (const std::string &text)
{
	try
	{
		MeshSink sink;
		DeriveText (text, sink);
	}
	catch (const GrammarError &e)
	{
		const std::string what = e.what ();
		const std::size_t at = what.find (" : ");
		return {std::string (CategoryId (e.Category ())) + "|" + e.Subject (), at == std::string::npos ? what : what.substr (at + 3)};
	}
	return {};
}

// Refus de `text` de categorie et sujet `kind`, dont le motif contient `motif`.
::testing::AssertionResult Refused (const std::string &text, const std::string &kind, const std::string &motif)
{
	const Outcome o = Derived (text);
	if (o.kind == kind && o.motif.find (motif) != std::string::npos)
		return ::testing::AssertionSuccess ();
	return ::testing::AssertionFailure () << o.kind << " : " << o.motif << " (attendu " << kind << ", motif contenant \"" << motif
	                                      << "\")";
}

// `t` ou `from` est remplace par `to` (une occurrence).
std::string Replaced (std::string t, const std::string &from, const std::string &to)
{
	const std::size_t at = t.find (from);
	EXPECT_NE(at, std::string::npos) << from;
	return at == std::string::npos ? t : t.replace (at, from.size (), to);
}

// Texte du cas par defaut ou `from` est remplace par `to` (une occurrence).
std::string Replaced (const std::string &from, const std::string &to)
{
	const Reference &r = DefaultTemple ();
	return Replaced (TempleText (r.doc, &r.layout), from, to);
}

std::string ValueText (const std::string &block, const std::string &key)
{
	return key + " = " + Text17 (DefaultTemple ().doc.at (block).at (key).at ("value").get<double> ()) + " ";
}

// Valeur scalaire `block.key` du cas par defaut remplacee par `value`.
struct Change
{
	std::string block, key;
	double      value = 0.0;
};

std::string GrammarWith (const std::vector<Change> &changes)
{
	const Reference &r = DefaultTemple ();
	std::string t = TempleText (r.doc, &r.layout);
	for (const Change &c : changes)
		t = Replaced (t, ValueText (c.block, c.key), c.key + " = " + Text17 (c.value) + " ");
	return t;
}

// what () du refus de BuildMonumentMesh sur le document modifie, "construit"
// sans refus.
std::string MonumentRefusal (const std::vector<Change> &changes)
{
	json doc = DefaultTemple ().doc;
	for (const Change &c : changes)
		doc.at (c.block).at (c.key).at ("value") = c.value;
	try
	{
		BuildMonumentMesh (ParseMonument (doc.dump ()));
	}
	catch (const std::invalid_argument &e)
	{
		return e.what ();
	}
	return "construit";
}

// Les memes valeurs refusees par `terminal` (primitive) sur la voie .grammar,
// motif contenant `motif`, et par la voie monument avec le meme message.
::testing::AssertionResult RefusedOnBothPaths (const std::vector<Change> &changes, const std::string &terminal,
                                               const std::string &motif)
{
	const Outcome g = Derived (GrammarWith (changes));
	const std::string m = MonumentRefusal (changes);
	if (g.kind == "primitive|" + terminal && g.motif.find (motif) != std::string::npos && g.motif == m)
		return ::testing::AssertionSuccess ();
	return ::testing::AssertionFailure () << "grammaire " << g.kind << " : " << g.motif << " ; monument : " << m
	                                      << " (attendu primitive|" << terminal << ", motif contenant \"" << motif
	                                      << "\", meme message)";
}

} // namespace

// Le refus de deux hauteurs de colonne differentes en float (EN10) n'est pas
// atteignable par les cles : les deux tours lisent la meme cle `height`
// (MonumentColumnSettings, corner ne change que le diametre inferieur).
TEST(TEST_cgarchi_shape_grammar_temple, the_columns_constructor_refuses_te4_and_te3)
{
	// TE4 : entraxe courant plus petit que deux demi-etendues.
	EXPECT_TRUE(RefusedOnBothPaths ({{"peristyle", "frontSpacing", 0.5}}, "temple.columns",
	                                "'peristyle.frontSpacing' place deux colonnes a moins de la somme de leurs demi-etendues"));
	// TE3 : stylobate plus etroit que les pieds.
	EXPECT_TRUE(RefusedOnBothPaths ({{"krepis", "stylobateWidth", 2.0}}, "temple.columns", "ne contient pas le pied d'une colonne"));
}

// TE4 des voisines d'angle : atteignable seulement si la colonne d'angle est
// moins etendue que la courante (entraxe d'angle entre ec + en et 2 en).
TEST(TEST_cgarchi_shape_grammar_temple, the_columns_constructor_refuses_corner_neighbours_too_close)
{
	EXPECT_TRUE(RefusedOnBothPaths (
		{{"columns", "lowerDiameter", 1.2}, {"peristyle", "frontCornerSpacing", 1.16}, {"peristyle", "flankCornerSpacing", 1.16}},
		"temple.columns", "ne separent pas les deux voisines d'un angle"));
}

TEST(TEST_cgarchi_shape_grammar_temple, the_pediment_constructor_refuses_a_top_beyond_the_crown)
{
	EXPECT_TRUE(RefusedOnBothPaths ({{"pediment", "apexRise", 3.0}}, "temple.pediment", "au-dela de l'avant du couronnement"));
}

// LayoutGreekCella et la premiere branche de detail::RequireCellaInTemple
// (contact avec une colonne) ne lisent que la cella et l'objet des colonnes :
// le constructeur de la cella les valide (C-107).
TEST(TEST_cgarchi_shape_grammar_temple, the_cella_constructor_refuses_a_toichobate_off_the_stylobate)
{
	EXPECT_TRUE(RefusedOnBothPaths ({{"cella", "longWallSpan", 12.0}}, "temple.cella", "sort le toichobate du dessus du stylobate"));
}

// Les trois branches de detail::RequireCellaInTemple, chacune atteinte par des
// valeurs que LayoutGreekCella admet. Le toichobate elargi touche les colonnes
// de flanc et sortirait aussi de la face interieure : le contact est controle le
// premier, par le constructeur (sujet temple.cella), la face interieure ensuite,
// par les pieces (sujet temple.cellaPieces) ; le sujet et le motif distinguent
// les deux refus.
TEST(TEST_cgarchi_shape_grammar_temple, the_cella_constructor_refuses_a_toichobate_touching_a_column)
{
	EXPECT_TRUE(RefusedOnBothPaths ({{"cella", "toichobateOverhang", 2.3}}, "temple.cella",
	                                "place le toichobate au contact d'une colonne du peristyle"));
}

TEST(TEST_cgarchi_shape_grammar_temple, cella_pieces_refuse_a_cella_outside_the_inner_face_of_the_ring)
{
	EXPECT_TRUE(RefusedOnBothPaths ({{"entablature", "innerFace", 3.0}}, "temple.cellaPieces",
	                                "sort de la face interieure de l'anneau de l'entablement"));
}

TEST(TEST_cgarchi_shape_grammar_temple, cella_pieces_refuse_a_cella_above_the_ring)
{
	EXPECT_TRUE(RefusedOnBothPaths ({{"cella", "wallTop", 20.0}}, "temple.cellaPieces", "depasse le dessus de l'entablement"));
}

TEST(TEST_cgarchi_shape_grammar_temple, terminals_refuse_their_wrong_arguments)
{
	EXPECT_TRUE(Refused (Replaced ("temple.column(co, \"angle\"", "temple.column(co, \"coin\""), "primitive|temple.column",
	                     "sorte \"coin\" : courante ou angle attendue"));
	EXPECT_TRUE(Refused (Replaced ("\"Front\", 0) @", "\"Nord\", 0) @"), "primitive|temple.column",
	                     "cote \"Nord\" : Front, Right, Back ou Left attendu"));
	EXPECT_TRUE(Refused (Replaced ("temple.rakingCornice(pd, \"Front\"", "temple.rakingCornice(pd, \"Left\""),
	                     "primitive|temple.rakingCornice", "cote Front ou Back attendu"));
	EXPECT_TRUE(Refused (Replaced ("temple.triglyph(p,", "temple.regula(p,"), "primitive|temple.regula",
	                     "element de 'temple.regulae' attendu"));
	EXPECT_TRUE(Refused (Replaced ("temple.regula(p,", "temple.mutule(p,"), "primitive|temple.mutule",
	                     "element de 'temple.mutules' attendu"));
	EXPECT_TRUE(Refused (Replaced ("temple.krepisCourse(", "temple.krepisCourse(-"), "primitive|temple.krepisCourse",
	                     "demi-cotes dans ]0, kKrepisMaxLength] attendus"));
	EXPECT_TRUE(Refused (Replaced ("        regulaGuttaGap", "        regulaGuttaGap = serie [1] kinds [\"a\"] m\n        x"),
	                     "type|regulaGuttaGap", "forme non admise par 'temple.entablature'"));
	EXPECT_TRUE(Refused (Replaced ("temple.cellaPieces(ce, en", "temple.cellaPieces(ce, pd"), "type|temple.cellaPieces",
	                     "objet 'temple.entablature' attendu, 'pd' est un objet 'temple.pediment'"));
}

TEST(TEST_cgarchi_shape_grammar_temple, cella_pieces_refuse_two_peristyle_objects)
{
	std::string t = Replaced ("temple.entablature(pe)", "temple.entablature(pe2)");
	t.insert (t.find ("    temple.columns("), "    temple.peristyle" + Arguments (DefaultTemple ().doc, "peristyle", {}) + " -> pe2\n");
	EXPECT_TRUE(Refused (t, "primitive|temple.cellaPieces", "entablement et colonnes poses sur deux objets de peristyle differents"));
}

TEST(TEST_cgarchi_shape_grammar_temple, a_porch_column_refuses_an_element_of_another_cella)
{
	std::string t = Replaced ("temple.porchColumn(ce, p)", "temple.porchColumn(ce2, p)");
	t.insert (t.find ("    temple.krepisCourse("), "    temple.cella(co)" + Arguments (DefaultTemple ().doc, "cella", {}) + " -> ce2\n");
	EXPECT_TRUE(Refused (t, "primitive|temple.porchColumn", "element d'une autre cella"));
}

// Les objets ne survivent pas a la derivation : aucune etiquette n'en porte
// (C-59) ; chaque piece porte une adresse de temple.
TEST(TEST_cgarchi_shape_grammar_temple, every_piece_tag_is_a_temple_address)
{
	for (const MeshPart &p : DefaultTemple ().sink.Parts ())
		EXPECT_NE(std::any_cast<TempleAddress> (&p.tag), nullptr) << p.terminal;
}

// ---------------------------------------------------------------------------
// Instrument (reserve R-1 de l'etude, prediction 6 et 7 du document
// d'execution, section 6.1) : medianes en microsecondes, c = 12.
// ---------------------------------------------------------------------------

TEST(TEST_cgarchi_shape_grammar_temple, DISABLED_measure_unit_costs_at_twelve_columns)
{
	using Clock = std::chrono::steady_clock;
	const auto median = [] (int n, const std::function<void ()> &f) {
		std::vector<double> t;
		for (int i = 0; i < n; ++i)
		{
			const auto t0 = Clock::now ();
			f ();
			t.push_back (std::chrono::duration<double, std::micro> (Clock::now () - t0).count ());
		}
		std::sort (t.begin (), t.end ());
		return t[t.size () / 2];
	};
	const Case c {12, "0.5", "in_antis"};
	const std::string document = DocumentOf (c);
	const MonumentData data = ParseMonument (document);
	TempleSettings settings = MonumentTempleSettings (data);
	settings.cella = MonumentCellaSettings (data);
	settings.cella->porches = MonumentPorchSettings (data);
	TempleLayout layout;
	BuildTempleMesh (settings, &layout);
	const detail::CheckedEntablature checked = detail::CheckEntablature (*settings.entablature);
	const detail::MeasuredEntablature measured = detail::MeasureEntablature (checked);
	const FriezeLayout frieze = detail::PlaceFrieze (measured, layout.peristyle);
	const std::string text = TempleText (json::parse (document), &layout);
	const auto grammar = LoadGrammar (text, "temple-essai.grammar", Temple ());
	std::printf ("PlaceFrieze %.1f us\n", median (51, [&] { detail::PlaceFrieze (measured, layout.peristyle); }));
	std::printf ("PlaceOrnaments %.1f us\n", median (51, [&] { detail::PlaceOrnaments (measured, layout.peristyle, frieze); }));
	std::printf ("BuildGreekDoricColumnMesh %.1f us\n", median (21, [&] { BuildGreekDoricColumnMesh (settings.column); }));
	std::printf ("BuildTempleMesh %.1f us\n", median (11, [&] { BuildTempleMesh (settings); }));
	std::printf (".grammar (Instantiate + Derive) %.1f us\n", median (11, [&] {
		            MeshSink sink;
		            Derive (Instantiate (grammar, {}), sink);
	            }));
	std::printf (".grammar (LoadGrammar + Instantiate + Derive) %.1f us\n", median (11, [&] {
		            MeshSink sink;
		            Derive (Instantiate (LoadGrammar (text, "temple-essai.grammar", Temple ()), {}), sink);
	            }));

	// Travail repete par piece, non optimise : validation de l'entablement par
	// triglyphe, regula et mutule (BuildTriglyphMesh, BuildOrnamentMesh), et
	// fronton reconstruit par chacun de ses trois terminaux (C-65).
	const std::size_t v0 = detail::EntablatureValidations ();
	BuildTempleMesh (settings);
	const std::size_t v1 = detail::EntablatureValidations ();
	MeshSink once;
	Derive (Instantiate (grammar, {}), once);
	const std::size_t v2 = detail::EntablatureValidations ();
	std::size_t ornaments = 0, pediment = 0;
	for (const MeshPart &p : once.Parts ())
	{
		ornaments += p.terminal == "temple.triglyph" || p.terminal == "temple.regula" || p.terminal == "temple.mutule" ? 1 : 0;
		pediment += p.terminal == "temple.rakingCornice" || p.terminal == "temple.roofPocket" ? 1 : 0;
	}
	const double validation = median (51, [&] { ValidateGreekEntablatureSettings (*settings.entablature); });
	const detail::CheckedPediment checkedPediment = detail::CheckPediment (*settings.pediment, checked);
	const double pedimentPieces = median (21, [&] {
		detail::BuildPedimentPieces (checkedPediment, checked, layout.peristyle, layout.entablatureFoot, [] (const Mesh &) {});
	});
	const double grammarDerive = median (11, [&] {
		MeshSink sink;
		Derive (Instantiate (grammar, {}), sink);
	});
	const std::size_t repeated = (v2 - v1) - (v1 - v0);
	const double wasted = validation * static_cast<double> (repeated) + pedimentPieces * static_cast<double> (pediment - 1);
	std::printf ("validations de l'entablement : BuildTempleMesh %zu, .grammar %zu (pieces d'ornement %zu)\n", v1 - v0, v2 - v1,
	             ornaments);
	std::printf ("ValidateGreekEntablatureSettings %.2f us ; %zu en plus : %.1f us\n", validation, repeated,
	             validation * static_cast<double> (repeated));
	std::printf ("BuildPedimentPieces %.1f us ; %zu appels au lieu de 1 : %.1f us en plus\n", pedimentPieces, pediment,
	             pedimentPieces * static_cast<double> (pediment - 1));
	std::printf ("travail repete : %.1f us sur %.1f us de derivation .grammar (%.1f %%)\n", wasted, grammarDerive,
	             100.0 * wasted / grammarDerive);
}
