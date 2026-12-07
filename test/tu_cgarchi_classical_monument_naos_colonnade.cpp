#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

#include <nlohmann/json.hpp>

#include <cgarchi/classical_greek_cella_frieze.h>
#include <cgarchi/classical_greek_cella_plan.h>
#include <cgarchi/classical_greek_doric_column.h>
#include <cgarchi/classical_greek_entablature.h>
#include <cgarchi/classical_greek_naos_colonnade.h>
#include <cgarchi/classical_greek_prostyle_porches.h>
#include <cgarchi/classical_krepis.h>
#include <cgarchi/classical_monument.h>
#include <cgarchi/classical_temple.h>
#include "../src/cgmesh/mesh.h"
#include "greek_doric_test_support.h"
#include "monument_cella_plan_document.h"

// ===========================================================================
//  Colonnade du naos dans le format "monument/v25" et dans le temple
//  (decision P8-1 ; registre MO-P9, CG-18, CG-19)
// ===========================================================================
//
// Donnees :
//   - le document synthetique NaosColonnadeDocument (monument_cella_plan_document.h) :
//     celui de la frise, plus le bloc naosColonnade (flancs de 4, fond de 2,
//     thranos de 0,125) ;
//   - un temple dyadique (DyadicTemple), celui du test de la frise, avec la
//     colonnade du test du module (lot P8a) : flancs de 5, fond de 3, dessus
//     de la colonnade a 9 ; avec un entablement, dessus de l'anneau a 11.
// Les gardes strictes sont eprouvees a egalite (refus) et a un pas dyadique du
// cote de l'acceptation. Les valeurs attendues sont ecrites a la main, jamais
// recalculees par une expression du test.

using namespace cgarchi::classical;
using cgarchi_test::CellaFriezeDocument;
using cgarchi_test::NaosColonnadeDocument;
using cgarchi_test::SyntheticLength;
using nlohmann::json;

namespace {

MonumentData Parse (const json &doc)
{
	return ParseMonument(doc.dump());
}

const MonumentData &Synthetic ()
{
	static const MonumentData data = Parse(NaosColonnadeDocument());
	return data;
}

std::string RefusalOf (const json &doc)
{
	try
	{
		ParseMonument(doc.dump());
	}
	catch (const std::runtime_error &e)
	{
		return e.what();
	}
	return std::string();
}

// Vide si le document a colonnade modifie par `edit` est refuse avec "monument/v25 <path> : <motif>" ; sinon l'ecart.
std::string EditRefusalMisses (const std::function<void (json &)> &edit, const std::string &path, const std::string &motif)
{
	json doc = NaosColonnadeDocument();
	edit(doc);
	const std::string expected = std::string(kMonumentSchema) + " " + path + " : " + motif;
	const std::string message = RefusalOf(doc);
	return message.find(expected) != std::string::npos ? std::string() : "attendu : " + expected + "\nrecu : " + message;
}

template <class F>
std::string ThrownBy (F f)
{
	try
	{
		f();
	}
	catch (const std::invalid_argument &e)
	{
		return e.what();
	}
	return std::string();
}

void MakeMissing (MonumentValue &v)
{
	v.value.reset();
	v.status = MonumentStatus::Missing;
	v.sources.clear();
}

bool Is (const TempleAddress &a, TempleElement element, PeristyleSide side, int index)
{
	return a.element == element && a.side == side && a.index == index;
}

std::size_t CountOf (const std::vector<TempleMeshPart> &parts, TempleElement element)
{
	return static_cast<std::size_t>(std::count_if(parts.begin(), parts.end(), [&](const TempleMeshPart &p) {
		return p.address.element == element;
	}));
}

const MonumentPartReport &ReportOf (const std::array<MonumentPartReport, kMonumentPartCount> &r, MonumentPart part)
{
	return r[static_cast<std::size_t>(part)];
}

// Temples du document synthetique, construits une fois : avec et sans colonnade.
const MonumentBuild &ColonnadeBuild ()
{
	static const MonumentBuild build = BuildMonumentMesh(Synthetic());
	return build;
}

const MonumentBuild &FriezeBuild ()
{
	static const MonumentBuild build = BuildMonumentMesh(Parse(CellaFriezeDocument()));
	return build;
}

// Vide si `prefix` est un prefixe de `full` (parties, sommets et faces) avec `extra` parties de plus ; sinon l'ecart.
std::string PrefixMisses (const MonumentBuild &prefix, const MonumentBuild &full, std::size_t extra)
{
	if (full.parts.size() != prefix.parts.size() + extra)
		return "parties : " + std::to_string(prefix.parts.size()) + " et " + std::to_string(full.parts.size());
	for (std::size_t i = 0; i < prefix.parts.size(); ++i)
	{
		const TempleMeshPart &a = prefix.parts[i], &b = full.parts[i];
		if (!Is(a.address, b.address.element, b.address.side, b.address.index) || a.firstVertex != b.firstVertex ||
		    a.vertexCount != b.vertexCount || a.firstFace != b.firstFace || a.faceCount != b.faceCount)
			return "partie " + std::to_string(i);
	}
	const std::vector<float> &va = prefix.mesh->GetVertices();
	const std::vector<float> &vb = full.mesh->GetVertices();
	if (!(va.size() < vb.size()) || !std::equal(va.begin(), va.end(), vb.begin()))
		return "sommets";
	if (!(prefix.mesh->GetNFaces() < full.mesh->GetNFaces()))
		return "faces : compte";
	for (unsigned f = 0; f < prefix.mesh->GetNFaces(); ++f)
		for (unsigned j = 0; j < 3; ++j)
			if (prefix.mesh->GetFaceVertex(f, j) != full.mesh->GetFaceVertex(f, j))
				return "face " + std::to_string(f);
	return std::string();
}

json SyntheticRefinements ()
{
	return {{"northSagitta", SyntheticLength(0.015625)}, {"southSagitta", SyntheticLength(0.015625)},
	        {"eastSagitta", SyntheticLength(0.0078125)}, {"westSagitta", SyntheticLength(0.0078125)},
	        {"columnInclination", SyntheticLength(0.03125)}};
}

// Temple du document, comme le pose l'appelant d'un temple raffine (MonumentRefinementSettings) : cella generalisee,
// porches, frise et colonnade.
TempleSettings RefinedTempleOf (const MonumentData &d)
{
	TempleSettings t = MonumentTempleSettings(d);
	t.cellaPlan = MonumentCellaPlanSettings(d);
	t.prostylePorches = MonumentProstylePorchesSettings(d);
	t.cellaFrieze = MonumentCellaFriezeSettings(d);
	t.naosColonnade = MonumentNaosColonnadeSettings(d);
	t.refinement = MonumentRefinementSettings(d);
	return t;
}

// --- Temple dyadique --------------------------------------------------------

// Colonne lisse du test de la frise, de hauteur donnee.
GreekDoricColumnSettings Column (double lowerDiameter, double upperDiameter, double height)
{
	GreekDoricColumnSettings s;
	s.height = height;
	s.lowerDiameter = lowerDiameter;
	s.upperDiameter = upperDiameter;
	s.entasisSagitta = 0.013;
	s.entasisHeight = 1.9;
	s.hypotrachelionHeight = 0.097;
	s.grooveHeight = 0.0071;
	s.grooveDepth = 0.0263;
	s.annulets = {{0.0113, 0.023}, {0.0097, 0.037}, {0.0089, 0.049}};
	s.echinusHeight = 0.27;
	s.echinusFootProjection = 0.061;
	s.echinusJunctionHeight = 0.21;
	s.echinusJunctionProjection = 0.205;
	s.echinusTopProjection = 0.223;
	s.echinusLipRadius = 0.047;
	s.abacusHeight = 0.19;
	s.abacusProjection = 0.25;
	s.curveSegments = 2;
	s.shaftSegments = 4;
	s.radialSegments = 16;
	return s;
}

CellaPlanSettings PorchPlan ()
{
	CellaPlanSettings s;
	s.stepHeights = {0.25, 0.5};
	s.treads = {{0.5, 0.5, 0.25}};
	s.frontPteron = 4.0;
	s.backPteron = 4.0;
	s.wallRetreat = 0.25;
	s.sideWallThickness = 1.25;
	s.sideWallSpan = 16.0;
	s.wallTop = 9.0;
	s.frontWallPosition = 5.0;
	s.backWallPosition = 5.5;
	s.crossWalls = {{2.0, CellaPlanDoor {4.0, 7.5}}, {1.0, std::nullopt}, {2.0, CellaPlanDoor {4.5, 7.0}}};
	s.roomLengths = {25.0, std::nullopt};
	s.naosRoom = 0;
	s.antae = CellaPlanAntae {0.25, 0.125, 1.5};
	return s;
}

ProstylePorchesSettings Porches ()
{
	ProstylePorchesSettings s;
	s.front = {Column(1.0, 0.75, 8.25), 6, 3.0, 3.5, 1.25};
	s.back = {Column(0.875, 0.625, 8.25), 4, 4.0, 4.5, 1.5};
	s.architraveHeight = 1.25;
	s.architraveDepth = 1.0;
	return s;
}

// Colonnade du test du module (lot P8a) : sol 1,25, dessus de l'architrave superieure 8,75, thranos `thranos`.
NaosColonnadeSettings Colonnade (std::optional<double> thranos = 0.25)
{
	NaosColonnadeSettings s;
	s.flank = {5, 2.0, 4.0, 5.0};
	s.back = {3, 2.0};
	s.axisSpan = 10.0;
	s.lowerColumn = Column(1.0, 0.75, 3.5);
	s.upperColumn = Column(0.6875, 0.5, 2.75);
	s.lowerArchitraveHeight = 0.75;
	s.lowerArchitraveSoffit = 0.75;
	s.upperArchitraveHeight = 0.5;
	s.upperArchitraveSoffit = 0.5;
	s.thranosHeight = thranos;
	return s;
}

TempleSettings DyadicTemple (bool entablature, const NaosColonnadeSettings &colonnade = Colonnade())
{
	TempleSettings t;
	t.krepis.stylobateHalfWidth = 12.0;
	t.krepis.stylobateHalfDepth = 30.0;
	t.krepis.stylobateHeight = 0.5;
	t.peristyle.front = 5;
	t.peristyle.flank = 13;
	t.peristyle.frontSpacing = 5.5;
	t.peristyle.flankSpacing = 4.5;
	t.peristyle.frontCornerSpacing = 5.5;
	t.peristyle.flankCornerSpacing = 4.5;
	t.column = Column(1.0, 0.75, 8.25);
	t.cornerColumn = t.column;
	if (entablature)
	{
		GreekEntablatureSettings e = cgarchi_test::SyntheticEntablatureSettings();
		for (EntablatureBand &b : e.bands)
			b.height = 0.25;
		e.innerFace = 0.75;
		t.entablature = e;
	}
	t.cellaPlan = PorchPlan();
	t.prostylePorches = Porches();
	CellaFriezeSettings frieze;
	frieze.wallArchitraveHeight = 1.25;
	frieze.friezeHeight = 0.125;
	frieze.thranosHeight = 0.0625;
	t.cellaFrieze = frieze;
	t.naosColonnade = colonnade;
	return t;
}

std::string TempleRefusal (const TempleSettings &t)
{
	return ThrownBy([&] { LayoutTemple(t); });
}

// Vide si le temple est refuse, champ entre apostrophes et regle nommes ; sinon le refus obtenu.
std::string TempleRefusalMisses (const TempleSettings &t, const char *field, const char *rule)
{
	const std::string what = TempleRefusal(t);
	const bool named = what.find(std::string("Temple : '") + field + "'") != std::string::npos;
	return named && what.find(rule) != std::string::npos ? std::string() : std::string(rule) + " : '" + what + "'";
}

const double kStep20 = std::ldexp(1.0, -20);

} // namespace

// Lecture : le bloc naosColonnade, dans le repere du README ; thranos absent, la colonnade n'en a pas.
TEST(TEST_cgarchi_classical_monument_naos_colonnade, the_colonnade_block_is_read_with_its_optional_thranos)
{
	const MonumentData &d = Synthetic();
	EXPECT_TRUE(d.present.naosColonnade);
	EXPECT_TRUE(d.present.cellaPlan);
	EXPECT_FALSE(d.present.interior);
	const MonumentNaosColonnade &c = d.naosColonnade;
	EXPECT_EQ(c.flank.columnCount.value, 4.0);
	EXPECT_EQ(c.flank.firstAxis.value, 1.0);
	EXPECT_EQ(c.flank.meanSpacing.value, 1.5);
	EXPECT_EQ(c.flank.backSpacing.value, 1.75);
	EXPECT_EQ(c.back.columnCount.value, 2.0);
	EXPECT_EQ(c.back.meanSpacing.value, 1.5);
	EXPECT_EQ(c.axisSpan.value, 4.0);
	EXPECT_EQ(c.lowerColumn.height.value, 3.5);
	EXPECT_EQ(c.upperColumn.upperDiameter.value, 0.28125);
	EXPECT_EQ(c.upperColumn.fluteCount.value, 16.0);
	EXPECT_EQ(c.lowerArchitraveSoffit.value, 0.5);
	EXPECT_EQ(c.upperArchitraveHeight.value, 0.25);
	ASSERT_TRUE(c.thranos.has_value());
	EXPECT_EQ(c.thranos->height.value, 0.125);
	EXPECT_EQ(c.thranos->height.status, MonumentStatus::Convention);
	EXPECT_EQ(c.axisSpan.readme, cgarchi_test::kSyntheticPlace);

	json noThranos = NaosColonnadeDocument();
	noThranos["naosColonnade"].erase("thranos");
	EXPECT_FALSE(Parse(noThranos).naosColonnade.thranos.has_value());
	EXPECT_FALSE(Parse(CellaFriezeDocument()).present.naosColonnade);
}

// Refus du lecteur, chemin nomme ; le bloc est complet ou absent, le thranos complet ou absent ; il demande cellaPlan
// et exclut interior.
TEST(TEST_cgarchi_classical_monument_naos_colonnade, a_malformed_colonnade_block_is_refused_by_name)
{
	EXPECT_EQ(RefusalOf(NaosColonnadeDocument()), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["naosColonnade"]["extra"] = 1; }, "naosColonnade.extra", "unknown field"), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["naosColonnade"]["flank"]["extra"] = 1; }, "naosColonnade.flank.extra",
	                            "unknown field"), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["naosColonnade"]["thranos"]["extra"] = 1; }, "naosColonnade.thranos.extra",
	                            "unknown field"), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["naosColonnade"]["upperColumn"]["extra"] = 1; },
	                            "naosColonnade.upperColumn.extra", "unknown field"), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["naosColonnade"].erase("axisSpan"); }, "naosColonnade.axisSpan",
	                            "required field is missing"), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["naosColonnade"]["flank"].erase("meanSpacing"); },
	                            "naosColonnade.flank.meanSpacing", "required field is missing"), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["naosColonnade"]["back"].erase("columnCount"); },
	                            "naosColonnade.back.columnCount", "required field is missing"), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["naosColonnade"]["upperColumn"].erase("fluteCount"); },
	                            "naosColonnade.upperColumn.fluteCount", "required field is missing"), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["naosColonnade"]["thranos"].erase("height"); },
	                            "naosColonnade.thranos.height", "required field is missing"), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["naosColonnade"].erase("lowerColumn"); }, "naosColonnade.lowerColumn",
	                            "required field is missing"), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["naosColonnade"]["thranos"] = 1; }, "naosColonnade.thranos",
	                            "expected an object"), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["naosColonnade"]["back"] = json::array(); }, "naosColonnade.back",
	                            "expected an object"), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["naosColonnade"]["axisSpan"]["unit"] = "1"; }, "naosColonnade.axisSpan.unit",
	                            ""), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["naosColonnade"]["flank"]["columnCount"]["unit"] = "m"; },
	                            "naosColonnade.flank.columnCount.unit", ""), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["naosColonnade"]["lowerArchitraveSoffit"]["value"] = -0.5; },
	                            "naosColonnade.lowerArchitraveSoffit.value", ""), "");
	// Hors du bloc : cle inconnue des porches comme de la racine.
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["prostylePorches"]["naosColonnade"] = d["naosColonnade"]; },
	                            "prostylePorches.naosColonnade", "unknown field"), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["thranos"] = d["naosColonnade"]["thranos"]; }, "thranos", "unknown field"),
	          "");
	// Dependance et exclusion (MO-P2, P8-1).
	EXPECT_EQ(EditRefusalMisses([](json &d) { d.erase("cellaPlan"); d.erase("prostylePorches"); }, "naosColonnade",
	                            "requires block \"cellaPlan\""), "");
	EXPECT_EQ(EditRefusalMisses(
	              [](json &d) {
		              const std::string_view text = cgarchi::TempleHephaistosJson();
		              d["interior"] = json::parse(text.begin(), text.end())["interior"];
	              },
	              "naosColonnade", "excludes block \"interior\""),
	          "");
}

// Conversion : chaque cle sous son nom, colonnes par la mise a l'echelle CE-16/17 ; valeur manquante nommee, dans l'ordre
// du document ; entraxes moyens non lus sous leur compte ; thranos absent ; bloc absent nomme.
TEST(TEST_cgarchi_classical_monument_naos_colonnade, the_colonnade_converts_in_document_order)
{
	ASSERT_EQ(ThrownBy([] { MonumentNaosColonnadeSettings(Synthetic()); }), "");
	const NaosColonnadeSettings s = MonumentNaosColonnadeSettings(Synthetic());
	EXPECT_EQ(s.flank.columnCount, 4u);
	EXPECT_EQ(s.flank.firstAxis, 1.0);
	EXPECT_EQ(s.flank.meanSpacing, 1.5);
	EXPECT_EQ(s.flank.backSpacing, 1.75);
	EXPECT_EQ(s.back.columnCount, 2u);
	EXPECT_EQ(s.back.meanSpacing, 1.5);
	EXPECT_EQ(s.axisSpan, 4.0);
	EXPECT_EQ(s.lowerColumn.lowerDiameter, 0.5);
	EXPECT_EQ(s.lowerColumn.upperDiameter, 0.375);
	EXPECT_EQ(s.lowerColumn.height, 3.5);
	EXPECT_EQ(s.lowerColumn.fluteCount, 16);
	EXPECT_EQ(s.upperColumn.lowerDiameter, 0.375);
	EXPECT_EQ(s.upperColumn.upperDiameter, 0.28125);
	EXPECT_EQ(s.upperColumn.height, 2.0);
	EXPECT_EQ(s.upperColumn.fluteCount, 16);
	EXPECT_EQ(s.lowerArchitraveHeight, 0.375);
	EXPECT_EQ(s.lowerArchitraveSoffit, 0.5);
	EXPECT_EQ(s.upperArchitraveHeight, 0.25);
	EXPECT_EQ(s.upperArchitraveSoffit, 0.375);
	ASSERT_TRUE(s.thranosHeight.has_value());
	EXPECT_EQ(*s.thranosHeight, 0.125);
	// Colonnes du porche : la meme mise a l'echelle, sur la meme colonne courante.
	const ProstylePorchesSettings porches = MonumentProstylePorchesSettings(Synthetic());
	EXPECT_EQ(s.lowerColumn.radialSegments, porches.front.column.radialSegments);
	EXPECT_EQ(s.lowerColumn.shaftSegments, porches.front.column.shaftSegments);
	// Les six cles de chaque colonne : sur les valeurs des colonnes des porches (est, ouest), la colonnade convertit
	// les colonnes des porches, maillages au bit pres.
	json porchValues = NaosColonnadeDocument();
	porchValues["naosColonnade"]["lowerColumn"] = porchValues["prostylePorches"]["east"]["column"];
	porchValues["naosColonnade"]["upperColumn"] = porchValues["prostylePorches"]["west"]["column"];
	const MonumentData porchData = Parse(porchValues);
	const NaosColonnadeSettings asPorches = MonumentNaosColonnadeSettings(porchData);
	const ProstylePorchesSettings porchColumns = MonumentProstylePorchesSettings(porchData);
	const auto sameMesh = [](const GreekDoricColumnSettings &a, const GreekDoricColumnSettings &b) {
		return BuildGreekDoricColumnMesh(a)->GetVertices() == BuildGreekDoricColumnMesh(b)->GetVertices();
	};
	EXPECT_TRUE(sameMesh(asPorches.lowerColumn, porchColumns.front.column));
	EXPECT_TRUE(sameMesh(asPorches.upperColumn, porchColumns.back.column));
	EXPECT_FALSE(sameMesh(asPorches.lowerColumn, asPorches.upperColumn));

	const auto refusalNaming = [](const MonumentData &d, const std::string &key) {
		const std::string what = ThrownBy([&] { MonumentNaosColonnadeSettings(d); });
		return what.find("'" + key + "'") != std::string::npos ? std::string() : key + " : '" + what + "'";
	};
	// Chaque valeur manquante seule, nommee.
	const std::vector<std::pair<std::string, std::function<MonumentValue &(MonumentData &)>>> values = {
		{"naosColonnade.flank.columnCount", [](MonumentData &d) -> MonumentValue & { return d.naosColonnade.flank.columnCount; }},
		{"naosColonnade.flank.firstAxis", [](MonumentData &d) -> MonumentValue & { return d.naosColonnade.flank.firstAxis; }},
		{"naosColonnade.flank.meanSpacing", [](MonumentData &d) -> MonumentValue & { return d.naosColonnade.flank.meanSpacing; }},
		{"naosColonnade.flank.backSpacing", [](MonumentData &d) -> MonumentValue & { return d.naosColonnade.flank.backSpacing; }},
		{"naosColonnade.back.columnCount", [](MonumentData &d) -> MonumentValue & { return d.naosColonnade.back.columnCount; }},
		{"naosColonnade.back.meanSpacing", [](MonumentData &d) -> MonumentValue & { return d.naosColonnade.back.meanSpacing; }},
		{"naosColonnade.axisSpan", [](MonumentData &d) -> MonumentValue & { return d.naosColonnade.axisSpan; }},
		{"naosColonnade.lowerColumn.lowerDiameter", [](MonumentData &d) -> MonumentValue & { return d.naosColonnade.lowerColumn.lowerDiameter; }},
		{"naosColonnade.lowerColumn.abacus", [](MonumentData &d) -> MonumentValue & { return d.naosColonnade.lowerColumn.abacus; }},
		{"naosColonnade.lowerColumn.fluteCount", [](MonumentData &d) -> MonumentValue & { return d.naosColonnade.lowerColumn.fluteCount; }},
		{"naosColonnade.upperColumn.height", [](MonumentData &d) -> MonumentValue & { return d.naosColonnade.upperColumn.height; }},
		{"naosColonnade.upperColumn.fluteCount", [](MonumentData &d) -> MonumentValue & { return d.naosColonnade.upperColumn.fluteCount; }},
		{"naosColonnade.lowerArchitraveHeight", [](MonumentData &d) -> MonumentValue & { return d.naosColonnade.lowerArchitraveHeight; }},
		{"naosColonnade.lowerArchitraveSoffit", [](MonumentData &d) -> MonumentValue & { return d.naosColonnade.lowerArchitraveSoffit; }},
		{"naosColonnade.upperArchitraveHeight", [](MonumentData &d) -> MonumentValue & { return d.naosColonnade.upperArchitraveHeight; }},
		{"naosColonnade.upperArchitraveSoffit", [](MonumentData &d) -> MonumentValue & { return d.naosColonnade.upperArchitraveSoffit; }},
		{"naosColonnade.thranos.height", [](MonumentData &d) -> MonumentValue & { return d.naosColonnade.thranos->height; }}};
	for (const auto &[key, at] : values)
	{
		MonumentData missing = Synthetic();
		MakeMissing(at(missing));
		EXPECT_EQ(refusalNaming(missing, key), "");
	}
	// Deux valeurs manquantes : la premiere dans l'ordre du document (colonne avant architrave, longueurs de la
	// colonne avant ses cannelures, ecart avant la colonne).
	MonumentData two = Synthetic();
	MakeMissing(two.naosColonnade.lowerArchitraveHeight);
	MakeMissing(two.naosColonnade.upperColumn.lowerDiameter);
	EXPECT_EQ(refusalNaming(two, "naosColonnade.upperColumn.lowerDiameter"), "");
	MonumentData flutes = Synthetic();
	MakeMissing(flutes.naosColonnade.lowerColumn.fluteCount);
	MakeMissing(flutes.naosColonnade.lowerColumn.capitalHeight);
	EXPECT_EQ(refusalNaming(flutes, "naosColonnade.lowerColumn.capitalHeight"), "");
	MonumentData span = Synthetic();
	MakeMissing(span.naosColonnade.lowerColumn.lowerDiameter);
	MakeMissing(span.naosColonnade.axisSpan);
	EXPECT_EQ(refusalNaming(span, "naosColonnade.axisSpan"), "");
	MonumentData counts = Synthetic();
	MakeMissing(counts.naosColonnade.back.columnCount);
	MakeMissing(counts.naosColonnade.flank.backSpacing);
	EXPECT_EQ(refusalNaming(counts, "naosColonnade.flank.backSpacing"), "");

	// Entraxes moyens sous leur compte : non lus, 0.
	MonumentData few = Synthetic();
	few.naosColonnade.flank.columnCount.value = 2.0;
	few.naosColonnade.back.columnCount.value = 1.0;
	MakeMissing(few.naosColonnade.flank.meanSpacing);
	MakeMissing(few.naosColonnade.back.meanSpacing);
	ASSERT_EQ(ThrownBy([&] { MonumentNaosColonnadeSettings(few); }), "");
	EXPECT_EQ(MonumentNaosColonnadeSettings(few).flank.meanSpacing, 0.0);
	EXPECT_EQ(MonumentNaosColonnadeSettings(few).back.meanSpacing, 0.0);
	MonumentData three = few;
	three.naosColonnade.flank.columnCount.value = 3.0;
	EXPECT_EQ(refusalNaming(three, "naosColonnade.flank.meanSpacing"), "");
	MonumentData two2 = few;
	two2.naosColonnade.back.columnCount.value = 2.0;
	EXPECT_EQ(refusalNaming(two2, "naosColonnade.back.meanSpacing"), "");

	MonumentData noThranos = Synthetic();
	noThranos.naosColonnade.thranos.reset();
	EXPECT_FALSE(MonumentNaosColonnadeSettings(noThranos).thranosHeight.has_value());
	MonumentData absent = Synthetic();
	absent.present.naosColonnade = false;
	EXPECT_NE(ThrownBy([&] { MonumentNaosColonnadeSettings(absent); }).find("'naosColonnade' : bloc absent"),
	          std::string::npos);
}

// Mode partiel (MO-P9) : la colonnade est la partie Interior de la cella generalisee ; une cle manquante la rend
// incomplete, et rien d'elle n'est construit ; le thranos absent n'est pas une cle manquante ; retiree avec la partie
// Interior, avec la cella qui la porte et par l'exterieur.
TEST(TEST_cgarchi_classical_monument_naos_colonnade, partial_mode_consumes_the_colonnade_as_the_interior)
{
	const MonumentData &d = Synthetic();
	const auto report = ReportMonumentParts(d);
	EXPECT_EQ(ReportOf(report, MonumentPart::Interior).state, MonumentPartState::Built);
	EXPECT_EQ(ReportOf(report, MonumentPart::Cella).state, MonumentPartState::Built);
	EXPECT_EQ(ReportOf(report, MonumentPart::Porches).state, MonumentPartState::Built);
	EXPECT_TRUE(MissingMonumentKeys(d, MonumentPart::Interior).empty());
	EXPECT_EQ(MonumentPartDependencies(MonumentPart::Interior),
	          (std::vector<MonumentPart> {MonumentPart::Krepis, MonumentPart::Peristyle, MonumentPart::Columns,
	                                      MonumentPart::Cella}));

	MonumentData noThranos = d;
	noThranos.naosColonnade.thranos.reset();
	EXPECT_EQ(ReportOf(ReportMonumentParts(noThranos), MonumentPart::Interior).state, MonumentPartState::Built);

	MonumentData missing = d;
	MakeMissing(missing.naosColonnade.thranos->height);
	EXPECT_EQ(MissingMonumentKeys(missing, MonumentPart::Interior),
	          std::vector<std::string> {"naosColonnade.thranos.height"});
	const auto incomplete = ReportMonumentParts(missing);
	EXPECT_EQ(ReportOf(incomplete, MonumentPart::Interior).state, MonumentPartState::Incomplete);
	EXPECT_EQ(ReportOf(incomplete, MonumentPart::Cella).state, MonumentPartState::Built);
	MonumentBuild withoutColonnade;
	EXPECT_EQ(ThrownBy([&] { withoutColonnade = BuildMonumentMesh(missing); }), "");
	EXPECT_EQ(CountOf(withoutColonnade.parts, TempleElement::ColonnadeLowerArchitrave), 0u);
	EXPECT_EQ(CountOf(withoutColonnade.parts, TempleElement::ColonnadeLowerColumn), 0u);
	EXPECT_EQ(CountOf(withoutColonnade.parts, TempleElement::CellaThranos), 4u);

	// Toutes les cles manquantes : dans l'ordre du document ; les entraxes moyens sous leur compte n'en sont pas.
	MonumentData many = d;
	MakeMissing(many.naosColonnade.flank.firstAxis);
	MakeMissing(many.naosColonnade.back.meanSpacing);
	MakeMissing(many.naosColonnade.lowerColumn.abacus);
	MakeMissing(many.naosColonnade.upperArchitraveSoffit);
	MakeMissing(many.naosColonnade.thranos->height);
	EXPECT_EQ(MissingMonumentKeys(many, MonumentPart::Interior),
	          (std::vector<std::string> {"naosColonnade.flank.firstAxis", "naosColonnade.back.meanSpacing",
	                                     "naosColonnade.lowerColumn.abacus", "naosColonnade.upperArchitraveSoffit",
	                                     "naosColonnade.thranos.height"}));
	MonumentData few = d;
	few.naosColonnade.flank.columnCount.value = 2.0;
	few.naosColonnade.back.columnCount.value = 1.0;
	MakeMissing(few.naosColonnade.flank.meanSpacing);
	MakeMissing(few.naosColonnade.back.meanSpacing);
	EXPECT_TRUE(MissingMonumentKeys(few, MonumentPart::Interior).empty());
	MonumentData countMissing = d;
	MakeMissing(countMissing.naosColonnade.flank.columnCount);
	MakeMissing(countMissing.naosColonnade.flank.meanSpacing);
	EXPECT_EQ(MissingMonumentKeys(countMissing, MonumentPart::Interior),
	          (std::vector<std::string> {"naosColonnade.flank.columnCount", "naosColonnade.flank.meanSpacing"}));

	// Retrait : la partie Interior retire la colonnade seule ; la cella la retire avec elle (MO-P2) ; l'exterieur de meme.
	const MonumentData without = MonumentWithoutPart(d, MonumentPart::Interior);
	EXPECT_FALSE(without.present.naosColonnade);
	EXPECT_FALSE(without.naosColonnade.thranos.has_value());
	EXPECT_TRUE(without.present.cellaPlan && without.present.prostylePorches);
	EXPECT_EQ(ReportOf(ReportMonumentParts(without), MonumentPart::Interior).state, MonumentPartState::Absent);
	const MonumentData cellaless = MonumentWithoutPart(d, MonumentPart::Cella);
	EXPECT_FALSE(cellaless.present.naosColonnade || cellaless.present.cellaPlan);
	const MonumentData exterior = MonumentExterior(d);
	EXPECT_FALSE(exterior.present.naosColonnade);
	EXPECT_EQ(ReportOf(ReportMonumentParts(exterior), MonumentPart::Interior).state, MonumentPartState::Absent);
	// Drapeaux contradictoires (MonumentData modifie a la main) : refuses par la table du lecteur.
	MonumentData orphan = d;
	orphan.present.cellaPlan = false;
	orphan.present.prostylePorches = false;
	EXPECT_NE(ThrownBy([&] { ReportMonumentParts(orphan); }).find("'naosColonnade' demande le bloc 'cellaPlan'"),
	          std::string::npos);
	// interior et naosColonnade ensemble : interior demande cella, que cellaPlan exclut ; le refus est celui de la
	// dependance ou de l'exclusion des cellas, avant celui de l'exclusion des interieurs (garde de defense).
	MonumentData interiorOnly = d;
	interiorOnly.present.interior = true;
	EXPECT_NE(ThrownBy([&] { ReportMonumentParts(interiorOnly); }).find("'interior' demande le bloc 'cella'"),
	          std::string::npos);
	MonumentData exclusive = interiorOnly;
	exclusive.present.cella = true;
	EXPECT_NE(ThrownBy([&] { ReportMonumentParts(exclusive); }).find("'cellaPlan' et 'cella' s'excluent"),
	          std::string::npos);
}

// Decision D2 (registre CG-19) : sans porches, pas de frise ni de murs eleves ; retirer les porches retire la
// colonnade dont le dessus atteint celui des murs (6,625 contre 6,375 au-dessus du stylobate ; a egalite, colonnes
// superieures de 1,75 : 6,375), et garde celle qui reste dessous (1,75 - 2^-20). Le document sans porches dont la
// colonnade depasse les murs est refuse par le temple.
TEST(TEST_cgarchi_classical_monument_naos_colonnade, removing_the_porches_removes_a_colonnade_that_reaches_the_wall_top)
{
	const MonumentData &d = Synthetic();
	const MonumentData porchless = MonumentWithoutPart(d, MonumentPart::Porches);
	EXPECT_FALSE(porchless.present.prostylePorches);
	EXPECT_FALSE(porchless.present.naosColonnade);
	EXPECT_FALSE(porchless.naosColonnade.thranos.has_value());
	EXPECT_TRUE(porchless.present.cellaPlan);
	EXPECT_EQ(ReportOf(ReportMonumentParts(porchless), MonumentPart::Interior).state, MonumentPartState::Absent);
	MonumentBuild bare;
	EXPECT_EQ(ThrownBy([&] { bare = BuildMonumentMesh(porchless); }), "");
	EXPECT_EQ(CountOf(bare.parts, TempleElement::ColonnadeLowerColumn), 0u);
	EXPECT_EQ(CountOf(bare.parts, TempleElement::ColonnadeThranos), 0u);
	EXPECT_EQ(CountOf(bare.parts, TempleElement::CellaRaisedCrossWall), 0u);

	MonumentData level = d;
	level.naosColonnade.upperColumn.height.value = 1.75;
	EXPECT_FALSE(MonumentWithoutPart(level, MonumentPart::Porches).present.naosColonnade);

	MonumentData under = d;
	under.naosColonnade.upperColumn.height.value = 1.75 - kStep20;
	const MonumentData underless = MonumentWithoutPart(under, MonumentPart::Porches);
	EXPECT_TRUE(underless.present.naosColonnade);
	EXPECT_FALSE(underless.present.prostylePorches);
	EXPECT_EQ(ReportOf(ReportMonumentParts(underless), MonumentPart::Interior).state, MonumentPartState::Built);
	MonumentBuild kept;
	EXPECT_EQ(ThrownBy([&] { kept = BuildMonumentMesh(underless); }), "");
	EXPECT_EQ(CountOf(kept.parts, TempleElement::ColonnadeLowerColumn), 10u);
	EXPECT_EQ(CountOf(kept.parts, TempleElement::ColonnadeUpperColumn), 10u);
	EXPECT_EQ(CountOf(kept.parts, TempleElement::ColonnadeThranos), 3u);
	EXPECT_EQ(CountOf(kept.parts, TempleElement::CellaRaisedCrossWall), 0u);

	// Les autres parties ne touchent pas a la colonnade, meme au-dessus des murs.
	for (const MonumentPart part : {MonumentPart::Epicranitis, MonumentPart::PorchExtension, MonumentPart::EastCeiling,
	                                MonumentPart::FlankCeilings})
		EXPECT_TRUE(MonumentWithoutPart(d, part).present.naosColonnade) << static_cast<int>(part);
	// Colonnade incomplete : non construite, laissee au document.
	MonumentData missing = d;
	MakeMissing(missing.naosColonnade.upperColumn.height);
	EXPECT_TRUE(MonumentWithoutPart(missing, MonumentPart::Porches).present.naosColonnade);

	json noPorches = NaosColonnadeDocument();
	noPorches.erase("prostylePorches");
	const MonumentData orphan = Parse(noPorches);
	EXPECT_NE(ThrownBy([&] { BuildMonumentMesh(orphan); }).find("Temple : 'naosColonnade' atteint le dessus des murs"),
	          std::string::npos);
}

// Prefixes (P8-12) : le temple sans colonnade est un prefixe du temple avec colonnade, 9 pieces et 20 colonnes de
// moins ; l'exterieur est un prefixe des deux. Comptes : plan 4 § 24.13, murs eleves § 24.15.
TEST(TEST_cgarchi_classical_monument_naos_colonnade, the_temple_without_its_colonnade_is_a_prefix_of_the_temple_with_it)
{
	const MonumentBuild &full = ColonnadeBuild();
	EXPECT_EQ(PrefixMisses(FriezeBuild(), full, 29u), "");
	EXPECT_EQ(full.parts.size(), 392u);
	EXPECT_EQ(full.mesh->GetNVertices(), 805596);
	EXPECT_EQ(full.mesh->GetNFaces(), 1597756u);
	EXPECT_EQ(FriezeBuild().parts.size(), 363u);
	const MonumentBuild outside = BuildMonumentMesh(MonumentExterior(Synthetic()));
	EXPECT_EQ(PrefixMisses(outside, full, 392u - 318u), "");
	json noThranos = NaosColonnadeDocument();
	noThranos["naosColonnade"].erase("thranos");
	const MonumentBuild bare = BuildMonumentMesh(Parse(noThranos));
	EXPECT_EQ(PrefixMisses(FriezeBuild(), bare, 26u), "");
	EXPECT_EQ(bare.mesh->GetNVertices(), 805596 - 24);
	EXPECT_EQ(bare.mesh->GetNFaces(), 1597756u - 36u);
	std::printf("temple synthetique a colonnade : %u sommets, %u faces, %zu parties ; sans colonnade : %u sommets, "
	            "%u faces, %zu parties ; exterieur : %zu parties\n",
	            full.mesh->GetNVertices(), full.mesh->GetNFaces(), full.parts.size(), FriezeBuild().mesh->GetNVertices(),
	            FriezeBuild().mesh->GetNFaces(), FriezeBuild().parts.size(), outside.parts.size());
}

// Adresses des pieces et des colonnes de la colonnade (DG-4), toutes distinctes ; cablage : en dernier, apres la frise,
// pieces puis colonnes inferieures puis superieures ; chaque colonne de 16 cannelures a 10 754 sommets et 21 504 faces.
TEST(TEST_cgarchi_classical_monument_naos_colonnade, the_temple_wires_the_colonnade_last)
{
	const MonumentBuild &b = ColonnadeBuild();
	using E = TempleElement;
	using S = PeristyleSide;
	std::vector<std::tuple<E, S, int>> expected = {
		{E::ColonnadeLowerArchitrave, S::Left, 0}, {E::ColonnadeLowerArchitrave, S::Right, 0}, {E::ColonnadeLowerArchitrave, S::Back, 0},
		{E::ColonnadeUpperArchitrave, S::Left, 0}, {E::ColonnadeUpperArchitrave, S::Right, 0}, {E::ColonnadeUpperArchitrave, S::Back, 0},
		{E::ColonnadeThranos, S::Left, 0},         {E::ColonnadeThranos, S::Right, 0},         {E::ColonnadeThranos, S::Back, 0}};
	for (const E storey : {E::ColonnadeLowerColumn, E::ColonnadeUpperColumn})
	{
		for (int k = 0; k < 4; ++k)
			expected.emplace_back(storey, S::Left, k);
		for (int k = 0; k < 2; ++k)
			expected.emplace_back(storey, S::Back, k);
		for (int k = 0; k < 4; ++k)
			expected.emplace_back(storey, S::Right, k);
	}
	ASSERT_EQ(expected.size(), 29u);
	ASSERT_GE(b.parts.size(), expected.size() + 1u);
	const std::size_t first = b.parts.size() - expected.size();
	std::set<std::tuple<E, S, int>> distinct;
	for (std::size_t i = 0; i < expected.size(); ++i)
	{
		const TempleMeshPart &p = b.parts[first + i];
		const auto &[element, side, index] = expected[i];
		EXPECT_TRUE(Is(p.address, element, side, index)) << i;
		distinct.insert({p.address.element, p.address.side, p.address.index});
		const bool piece = i < 9u;
		EXPECT_EQ(p.vertexCount, piece ? 8u : 10754u) << i;
		EXPECT_EQ(p.faceCount, piece ? 12u : 21504u) << i;
	}
	EXPECT_EQ(distinct.size(), 29u);
	EXPECT_EQ(b.parts[first - 1].address.element, TempleElement::CellaRaisedCrossWall);

	// Disposition du temple : colonnade presente avec ses reglages, absente sans eux ; le compte des faces avant
	// construction (CountTempleMeshFaces) comprend celles de la colonnade.
	TempleLayout with;
	const std::unique_ptr<Mesh> withMesh = BuildTempleMesh(DyadicTemple(false), &with);
	ASSERT_TRUE(withMesh);
	EXPECT_EQ(CountTempleMeshFaces(DyadicTemple(false)), withMesh->GetNFaces());
	ASSERT_TRUE(with.naosColonnade.has_value());
	EXPECT_EQ(with.naosColonnade->top, 9.0);
	EXPECT_EQ(with.naosColonnade->columns.size(), 26u);
	TempleSettings plain = DyadicTemple(false);
	plain.naosColonnade.reset();
	EXPECT_FALSE(LayoutTemple(plain).naosColonnade.has_value());
	TempleLayout without;
	const std::unique_ptr<Mesh> withoutMesh = BuildTempleMesh(plain, &without);
	EXPECT_EQ(withMesh->GetNVertices(), withoutMesh->GetNVertices() + 9692);
	EXPECT_EQ(withMesh->GetNFaces(), withoutMesh->GetNFaces() + 19244u);
}

// Les pieces et les colonnes de la colonnade du temple sont, au bit pres, celles du module sur le meme plan (contacts
// du lot P8a, C26 a C31) : pieces a translation nulle, colonnes translatees du tour par leur placement.
TEST(TEST_cgarchi_classical_monument_naos_colonnade, the_temple_places_the_module_pieces_and_columns_unchanged)
{
	const TempleSettings t = DyadicTemple(false);
	std::vector<TempleMeshPart> parts;
	const std::unique_ptr<Mesh> mesh = BuildTempleMesh(t, nullptr, &parts);
	const CellaPlanLayout plan = LayoutGreekCellaPlan(t.cellaPlan.value(), LayoutKrepis(t.krepis));
	const NaosColonnadeLayout layout = LayoutGreekNaosColonnade(Colonnade(), plan);
	const std::vector<NaosColonnadePiece> pieces = BuildGreekNaosColonnadePieces(layout);
	ASSERT_EQ(pieces.size(), 9u);
	ASSERT_GE(parts.size(), 35u);
	const std::size_t first = parts.size() - 35u;
	const std::vector<float> &v = mesh->GetVertices();
	for (std::size_t i = 0; i < pieces.size(); ++i)
	{
		const TempleMeshPart &p = parts[first + i];
		const std::vector<float> &w = pieces[i].mesh->GetVertices();
		ASSERT_EQ(3u * p.vertexCount, w.size()) << i;
		EXPECT_TRUE(std::equal(w.begin(), w.end(), v.begin() + 3 * std::size_t(p.firstVertex))) << i;
		EXPECT_TRUE(Is(p.address, TempleAddressOf(pieces[i]).element, pieces[i].side, 0)) << i;
	}
	const std::unique_ptr<Mesh> lower = BuildGreekDoricColumnMesh(Colonnade().lowerColumn);
	const std::unique_ptr<Mesh> upper = BuildGreekDoricColumnMesh(Colonnade().upperColumn);
	ASSERT_EQ(layout.columns.size(), 26u);
	for (std::size_t c = 0; c < layout.columns.size(); ++c)
	{
		const NaosColonnadeColumn &placed = layout.columns[c];
		const TempleMeshPart &p = parts[first + 9u + c];
		const Mesh &tour = placed.storey == NaosColonnadeStorey::Lower ? *lower : *upper;
		ASSERT_EQ(p.vertexCount, tour.GetNVertices()) << c;
		const std::vector<float> &w = tour.GetVertices();
		bool same = true;
		for (std::size_t k = 0; k < w.size() && same; ++k)
		{
			const double shift = k % 3 == 0 ? placed.x : k % 3 == 1 ? placed.y : placed.z;
			same = v[3 * std::size_t(p.firstVertex) + k] == static_cast<float>(double(w[k]) + shift);
		}
		EXPECT_TRUE(same) << c;
		EXPECT_EQ(p.address.side, placed.side) << c;
		EXPECT_EQ(p.address.index, placed.index) << c;
	}
}

// Registre CE-9 etendue (CG-19) : la colonnade ne prend pas de raffinement, refus avant ceux de l'interieur et de la
// frise ; elle demande la cella generalisee et exclut l'interieur de la cella in antis.
TEST(TEST_cgarchi_classical_monument_naos_colonnade, the_temple_refuses_the_colonnade_with_refinements_without_plan_or_with_interior)
{
	EXPECT_EQ(TempleRefusal(DyadicTemple(false)), "");
	EXPECT_EQ(TempleRefusal(DyadicTemple(true)), "");

	TempleSettings refined = DyadicTemple(false);
	refined.refinement = cgarchi_test::SyntheticRefinementSettings();
	EXPECT_EQ(TempleRefusalMisses(refined, "naosColonnade", "CE-9"), "");
	TempleSettings orphan = DyadicTemple(false);
	orphan.cellaPlan.reset();
	EXPECT_EQ(TempleRefusalMisses(orphan, "naosColonnade", "demande la cella generalisee ('cellaPlan')"), "");
	TempleSettings refinedOrphan = orphan;
	refinedOrphan.refinement = cgarchi_test::SyntheticRefinementSettings();
	EXPECT_EQ(TempleRefusalMisses(refinedOrphan, "naosColonnade", "CE-9"), "");
	TempleSettings withInterior = DyadicTemple(false);
	withInterior.interior = NaosInteriorSettings {};
	EXPECT_EQ(TempleRefusalMisses(withInterior, "naosColonnade", "decision P8-1"), "");

	// Par le format : le document a colonnade et raffinements, pose comme un temple raffine, est refuse par la colonnade.
	json withRefinements = NaosColonnadeDocument();
	withRefinements["refinements"] = SyntheticRefinements();
	const MonumentData refinedData = Parse(withRefinements);
	ASSERT_TRUE(refinedData.present.refinements);
	EXPECT_EQ(TempleRefusalMisses(RefinedTempleOf(refinedData), "naosColonnade", "CE-9"), "");
}

// CE-4 etendue a la colonnade : dessus strictement sous le dessus de l'anneau (11), thranos ou, sans lui, architrave
// superieure ; refus du module transmis. A 2^-20 sous l'anneau, la colonnade depasse le thranos de la frise (10,9375) :
// refusee par D2 etendue, qui couvre CE-4 tant que la frise est sous l'anneau ; sans entablement, de meme.
TEST(TEST_cgarchi_classical_monument_naos_colonnade, the_temple_keeps_the_colonnade_under_the_ring_top)
{
	const TempleSettings with = DyadicTemple(true);
	ASSERT_EQ(GreekEntablatureBandBounds(*with.entablature).back(), 2.25);
	const TempleLayout base = LayoutTemple(with);
	ASSERT_EQ(base.entablatureFoot, 8.75);
	ASSERT_TRUE(base.naosColonnade.has_value());
	EXPECT_EQ(base.naosColonnade->upperArchitraveTop, 8.75);
	EXPECT_EQ(base.naosColonnade->top, 9.0);

	const char *const kRaised = "atteint le dessus des murs eleves par la frise de la cella ('cellaFrieze')";
	// Thranos de 2,25 : dessus a 11, refuse par CE-4 ; 2,25 - 2^-20, refuse par D2 etendue.
	EXPECT_EQ(TempleRefusalMisses(DyadicTemple(true, Colonnade(2.25)), "naosColonnade", "CE-4"), "");
	EXPECT_EQ(TempleRefusalMisses(DyadicTemple(true, Colonnade(2.25 - kStep20)), "naosColonnade", kRaised), "");
	// Sans thranos : architrave superieure de 2,75, dessus a 11, refusee par CE-4 ; 2,75 - 2^-20, par D2 etendue.
	NaosColonnadeSettings tall = Colonnade(std::nullopt);
	tall.upperArchitraveHeight = 2.75;
	EXPECT_EQ(TempleRefusalMisses(DyadicTemple(true, tall), "naosColonnade", "CE-4"), "");
	tall.upperArchitraveHeight = 2.75 - kStep20;
	EXPECT_EQ(TempleRefusalMisses(DyadicTemple(true, tall), "naosColonnade", kRaised), "");
	// Sans entablement, pas d'anneau : le meme thranos est refuse par D2 etendue.
	EXPECT_EQ(TempleRefusalMisses(DyadicTemple(false, Colonnade(2.25)), "naosColonnade", kRaised), "");

	// Refus du module, tel quel : flancs au contact des murs longs.
	NaosColonnadeSettings wide = Colonnade();
	wide.axisSpan = 15.0;
	EXPECT_NE(TempleRefusal(DyadicTemple(false, wide)).find("Interieur : 'naosColonnade.axisSpan'"), std::string::npos)
		<< TempleRefusal(DyadicTemple(false, wide));
}

// Decision D2 (registre CG-19) : sans frise, les murs transversaux ne sont pas eleves ; dessus de la colonnade
// strictement sous celui des murs (9,5). Thranos de 0,75 : dessus a 9,5, refuse ; 0,75 - 2^-20, accepte ; sans
// thranos, architrave superieure de 1,25 de meme. Avec la frise, la meme colonnade est acceptee ; sans porches, la
// garde est la meme ; avec un entablement, CE-4 precede.
TEST(TEST_cgarchi_classical_monument_naos_colonnade, the_temple_keeps_the_colonnade_under_the_wall_top_without_the_frieze)
{
	const auto friezeless = [](bool entablature, const NaosColonnadeSettings &colonnade) {
		TempleSettings t = DyadicTemple(entablature, colonnade);
		t.cellaFrieze.reset();
		return t;
	};
	const TempleLayout base = LayoutTemple(friezeless(false, Colonnade()));
	ASSERT_TRUE(base.cellaPlan.has_value() && base.naosColonnade.has_value());
	ASSERT_EQ(base.cellaPlan->wallTop, 9.5);
	ASSERT_EQ(base.naosColonnade->top, 9.0);
	const char *const kRule = "atteint le dessus des murs sans la frise de la cella ('cellaFrieze')";

	EXPECT_EQ(TempleRefusalMisses(friezeless(false, Colonnade(0.75)), "naosColonnade", kRule), "");
	EXPECT_EQ(TempleRefusalMisses(friezeless(false, Colonnade(1.0)), "naosColonnade", kRule), "");
	EXPECT_EQ(TempleRefusal(friezeless(false, Colonnade(0.75 - kStep20))), "");
	NaosColonnadeSettings tall = Colonnade(std::nullopt);
	tall.upperArchitraveHeight = 1.25;
	EXPECT_EQ(TempleRefusalMisses(friezeless(false, tall), "naosColonnade", kRule), "");
	tall.upperArchitraveHeight = 1.25 - kStep20;
	EXPECT_EQ(TempleRefusal(friezeless(false, tall)), "");

	EXPECT_EQ(TempleRefusal(DyadicTemple(false, Colonnade(0.75))), "");
	EXPECT_EQ(TempleRefusal(DyadicTemple(false, Colonnade(1.0))), "");

	TempleSettings porchless = friezeless(false, Colonnade(0.75));
	porchless.prostylePorches.reset();
	EXPECT_EQ(TempleRefusalMisses(porchless, "naosColonnade", kRule), "");
	porchless.naosColonnade = Colonnade(0.75 - kStep20);
	EXPECT_EQ(TempleRefusal(porchless), "");

	EXPECT_EQ(TempleRefusalMisses(friezeless(true, Colonnade(0.75)), "naosColonnade", kRule), "");
	EXPECT_EQ(TempleRefusalMisses(friezeless(true, Colonnade(2.25)), "naosColonnade", "CE-4"), "");
}

// Parthenon (lot P8d ; registre PA-35 a PA-41) : partie Interior construite par la colonnade ; 10 colonnes par flanc
// et 3 au fond, deux etages ; apres les 476 parties du temple sans colonnade, les 9 prismes puis 23 colonnes
// inferieures et 23 superieures de 10 754 sommets et 21 504 faces (16 cannelures, R-P8-2). Dessus du thranos a
// 13,1742968 au-dessus du stylobate (sol a 2 x 1,1455 ft = 0,6982968, puis la chaine restituee de [Or], 12,476, P8-6) :
// au-dessus des murs (10,7905296), donc tenu par la frise et ses murs eleves (D2), sous le thranos de la cella
// (13,1995296).
TEST(TEST_cgarchi_classical_monument_naos_colonnade, the_parthenon_builds_its_naos_colonnade_last)
{
	const MonumentData &d = EmbeddedMonument("temple-parthenon");
	ASSERT_TRUE(d.present.naosColonnade);
	EXPECT_EQ(ReportOf(ReportMonumentParts(d), MonumentPart::Interior).state, MonumentPartState::Built);
	TempleSettings t = MonumentTempleSettings(d);
	t.cellaPlan = MonumentCellaPlanSettings(d);
	t.prostylePorches = MonumentProstylePorchesSettings(d);
	t.cellaFrieze = MonumentCellaFriezeSettings(d);
	t.naosColonnade = MonumentNaosColonnadeSettings(d);
	const TempleLayout l = LayoutTemple(t);
	ASSERT_TRUE(l.naosColonnade.has_value() && l.cellaPlan.has_value() && l.cellaFrieze.has_value());
	EXPECT_EQ(l.naosColonnade->flankAxes.size(), 10u);
	EXPECT_EQ(l.naosColonnade->backAxes.size(), 3u);
	EXPECT_EQ(l.naosColonnade->columns.size(), 46u);
	const double z0 = l.cellaPlan->stylobateTop;
	EXPECT_NEAR(l.naosColonnade->top - z0, 13.1742968, 1e-6);
	EXPECT_GT(l.naosColonnade->top, l.cellaPlan->wallTop);
	EXPECT_LT(l.naosColonnade->top, l.cellaFrieze->top);
	std::printf("Parthenon : colonnade, dessus %.7f au-dessus du stylobate ; murs %.7f ; thranos de la cella %.7f\n",
	            l.naosColonnade->top - z0, l.cellaPlan->wallTop - z0, l.cellaFrieze->top - z0);

	// Plafonds des pteras retires (lot P9b) : la colonnade reste en fin de maillage.
	const MonumentBuild b = BuildMonumentMesh(MonumentWithoutPart(MonumentWithoutPart(d, MonumentPart::Roof),
	                                                              MonumentPart::Ceilings));
	ASSERT_EQ(b.parts.size(), 531u);
	for (std::size_t i = 476; i < 485; ++i)
	{
		const TempleElement e = b.parts[i].address.element;
		EXPECT_TRUE(e == TempleElement::ColonnadeLowerArchitrave || e == TempleElement::ColonnadeUpperArchitrave ||
		            e == TempleElement::ColonnadeThranos) << i;
	}
	for (std::size_t i = 485; i < 531; ++i)
	{
		const TempleMeshPart &p = b.parts[i];
		EXPECT_EQ(p.address.element, i < 508 ? TempleElement::ColonnadeLowerColumn : TempleElement::ColonnadeUpperColumn)
			<< i;
		EXPECT_EQ(p.vertexCount, 10754u) << i;
		EXPECT_EQ(p.faceCount, 21504u) << i;
	}
}

// Decision D2 etendue (registre CG-19) : avec la frise, dessus de la colonnade strictement sous celui des murs eleves,
// dessus du thranos de la frise (10,9375). Thranos de 2,1875 : dessus a 10,9375, refuse ; 2,1875 - 2^-20, accepte ;
// sans thranos, architrave superieure de 2,6875 de meme ; avec ou sans entablement (anneau a 11).
TEST(TEST_cgarchi_classical_monument_naos_colonnade, the_temple_keeps_the_colonnade_under_the_raised_walls_with_the_frieze)
{
	const TempleLayout base = LayoutTemple(DyadicTemple(false));
	ASSERT_TRUE(base.cellaFrieze.has_value() && base.naosColonnade.has_value());
	ASSERT_EQ(base.cellaFrieze->top, 10.9375);
	const char *const kRule = "atteint le dessus des murs eleves par la frise de la cella ('cellaFrieze')";
	for (const bool entablature : {false, true})
	{
		SCOPED_TRACE(entablature);
		EXPECT_EQ(TempleRefusalMisses(DyadicTemple(entablature, Colonnade(2.1875)), "naosColonnade", kRule), "");
		EXPECT_EQ(TempleRefusal(DyadicTemple(entablature, Colonnade(2.1875 - kStep20))), "");
		NaosColonnadeSettings tall = Colonnade(std::nullopt);
		tall.upperArchitraveHeight = 2.6875;
		EXPECT_EQ(TempleRefusalMisses(DyadicTemple(entablature, tall), "naosColonnade", kRule), "");
		tall.upperArchitraveHeight = 2.6875 - kStep20;
		EXPECT_EQ(TempleRefusal(DyadicTemple(entablature, tall)), "");
	}
}
