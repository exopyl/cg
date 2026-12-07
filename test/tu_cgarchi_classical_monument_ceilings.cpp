#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

#include <cgarchi/classical_greek_entablature.h>
#include <cgarchi/classical_greek_entablature_detail.h>
#include <cgarchi/classical_greek_pediment.h>
#include <cgarchi/classical_greek_pediment_detail.h>
#include <cgarchi/classical_greek_peristyle_ceiling.h>
#include <cgarchi/classical_monument.h>
#include <cgarchi/classical_monument_data.h>
#include <cgarchi/classical_temple.h>
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/mesh_crease_normals.h"
#include "../src/cgmesh/mesh_io.h"
#include "../src/cgmesh/mesh_validation.h"

// ===========================================================================
//  Plafonds des pteras dans le format "monument/v25" et dans le temple (lots
//  P9b a P9d ; registre MO-P10 a MO-P12, CE-55, PA-44 a PA-60, decision P9-18)
// ===========================================================================
//
// Parthenon : bloc ceilings, objets pteronEastWest, pteronFlanks et porches du
// README ; partie Ceilings, treizieme ; parties exclues
// (MonumentPartExcludedBy). 100 pieces de plafond : pteras est et ouest, 14
// poutres de 8 sommets et 12 faces, 32 blocs de meme, 16 dalles de 464 et 924 ;
// pteras nord et sud, 2 blocs de 8 et 12, 2 solides de 46 x 2 caissons, 5 968
// et 11 932 ; porches, 14 poutres et 4 demi-poutres de 8 et 12, 16 dalles de
// 2 x 5 caissons, 720 et 1 436. Comble en 7 tranches, 150 sommets et 164 faces
// (74 / 80 sans porches, 62 / 64 sans pteronFlanks ni porches, 6 / 8 sans
// plafonds) ; 637 parties, 1 444 518 sommets, 2 870 480 faces. Sans la partie
// Ceilings, le Parthenon sans plafonds ; sans l'objet porches, celui de P9c ;
// sans pteronFlanks ni porches, celui des seuls pteras est et ouest (K5, plan 4,
// section 25.5).

using namespace cgarchi::classical;
using nlohmann::json;

namespace {

json ParthenonDocument ()
{
	const std::string_view text = cgarchi::TempleParthenonJson();
	return json::parse(text.begin(), text.end());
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

// Vide si le document modifie par `edit` est refuse avec "monument/v25 <path> : <motif>" ; sinon l'ecart.
std::string EditRefusalMisses (const std::function<void (json &)> &edit, const std::string &path, const std::string &motif)
{
	json doc = ParthenonDocument();
	edit(doc);
	const std::string expected = std::string(kMonumentSchema) + " " + path + " : " + motif;
	const std::string message = RefusalOf(doc);
	return message.find(expected) != std::string::npos ? std::string() : "attendu : " + expected + "\nrecu : " + message;
}

const MonumentPartReport &ReportOf (const MonumentBuild &b, MonumentPart part)
{
	return b.report[static_cast<std::size_t>(part)];
}

std::vector<std::pair<std::string, MonumentValue *>> CeilingValues (MonumentData &d)
{
	MonumentPteronEastWest &e = d.ceilings.pteronEastWest;
	const std::string p = "ceilings.pteronEastWest.";
	return {{p + "eastBeamCount", &e.eastBeamCount},       {p + "westBeamCount", &e.westBeamCount},
	        {p + "beamSpacing", &e.beamSpacing},           {p + "beamWidth", &e.beamWidth},
	        {p + "beamHeight", &e.beamHeight},             {p + "beamLength", &e.beamLength},
	        {p + "blockWidth", &e.blockWidth},             {p + "blockHeight", &e.blockHeight},
	        {p + "slabLength", &e.slabLength},             {p + "slabOuterWidth", &e.slabOuterWidth},
	        {p + "slabMiddleWidth", &e.slabMiddleWidth},   {p + "slabInnerWidth", &e.slabInnerWidth},
	        {p + "eastInnerSlabWidth", &e.eastInnerSlabWidth}, {p + "slabThickness", &e.slabThickness},
	        {p + "cofferOpening", &e.cofferOpening},       {p + "cofferFloor", &e.cofferFloor},
	        {p + "cofferMargin", &e.cofferMargin},         {p + "cofferDepth", &e.cofferDepth},
	        {p + "cofferRows", &e.cofferRows},             {p + "cofferColumns", &e.cofferColumns}};
}

std::vector<std::pair<std::string, MonumentValue *>> FlankValues (MonumentPteronFlanks &f)
{
	const std::string p = "ceilings.pteronFlanks.";
	return {{p + "slabPitch", &f.slabPitch},         {p + "slabThickness", &f.slabThickness},
	        {p + "cofferOpening", &f.cofferOpening}, {p + "cofferFloor", &f.cofferFloor},
	        {p + "cofferDepth", &f.cofferDepth},     {p + "cofferRows", &f.cofferRows},
	        {p + "blockWidth", &f.blockWidth},       {p + "blockHeight", &f.blockHeight}};
}

std::vector<std::pair<std::string, MonumentValue *>> PorchValues (MonumentPorchCeilings &o)
{
	const std::string p = "ceilings.porches.";
	return {{p + "beamCount", &o.beamCount},         {p + "beamSpacing", &o.beamSpacing},
	        {p + "beamWidth", &o.beamWidth},         {p + "beamHeight", &o.beamHeight},
	        {p + "halfBeamWidth", &o.halfBeamWidth}, {p + "halfBeamOverhang", &o.halfBeamOverhang},
	        {p + "wallBearing", &o.wallBearing},     {p + "slabThickness", &o.slabThickness},
	        {p + "slabRib", &o.slabRib},             {p + "cofferOpening", &o.cofferOpening},
	        {p + "cofferFloor", &o.cofferFloor},     {p + "cofferDepth", &o.cofferDepth},
	        {p + "cofferRows", &o.cofferRows},       {p + "cofferColumns", &o.cofferColumns}};
}

// Parthenon sans les objets pteronFlanks et porches : le document de P9b.
MonumentData WithoutFlanks (MonumentData d)
{
	d.ceilings.pteronFlanks.reset();
	d.ceilings.porches.reset();
	return MonumentWithoutPart(d, MonumentPart::Roof);
}

// Parthenon sans l'objet porches : le document de P9c.
MonumentData WithoutPorches (MonumentData d)
{
	d.ceilings.porches.reset();
	return MonumentWithoutPart(d, MonumentPart::Roof);
}

// Temple du Parthenon tel que le pose BuildMonumentMesh, sans maillage.
TempleSettings ParthenonTemple (const MonumentData &d)
{
	TempleSettings t = MonumentTempleSettings(d);
	t.cellaPlan = MonumentCellaPlanSettings(d);
	t.prostylePorches = MonumentProstylePorchesSettings(d);
	t.cellaFrieze = MonumentCellaFriezeSettings(d);
	t.naosColonnade = MonumentNaosColonnadeSettings(d);
	t.pteronCeilings = MonumentCeilingsSettings(d);
	return t;
}

} // namespace

// MO-P10 : le bloc du README, cle par cle, en metres ; conversion exacte, est = avant.
TEST(TEST_cgarchi_classical_monument_ceilings, the_parthenon_documents_its_pteron_ceilings)
{
	const MonumentData &d = EmbeddedMonument("temple-parthenon");
	ASSERT_TRUE(d.present.ceilings);
	EXPECT_FALSE(d.present.eastCeiling || d.present.flankCeilings);
	const MonumentPteronEastWest &e = d.ceilings.pteronEastWest;
	EXPECT_EQ(e.eastBeamCount.status, MonumentStatus::Read);
	EXPECT_EQ(e.eastBeamCount.sources, std::vector<std::string> {"K"});
	EXPECT_EQ(e.beamSpacing.status, MonumentStatus::Measured);
	EXPECT_EQ(e.beamLength.status, MonumentStatus::Convention);
	// Lieux : section 7.3, longueur des poutres avant la grille des caissons ; numeros non figes (D-P9-8).
	const auto line = [](const std::string &readme) {
		const std::string head = "§7.3, l. ";
		if (readme.rfind(head, 0) != 0 || readme.size() == head.size() ||
		    readme.find_first_not_of("0123456789", head.size()) != std::string::npos)
			return 0;
		return std::stoi(readme.substr(head.size()));
	};
	EXPECT_GT(line(e.beamLength.readme), 0) << e.beamLength.readme;
	EXPECT_LT(line(e.beamLength.readme), line(e.cofferRows.readme)) << e.cofferRows.readme;
	EXPECT_EQ(e.slabThickness.sources, std::vector<std::string> {"Or"});
	const PteronCeilingSettings s = MonumentCeilingsSettings(d);
	EXPECT_EQ(s.eastBeamCount, 7u);
	EXPECT_EQ(s.westBeamCount, 7u);
	EXPECT_EQ(s.beamSpacing, 3.41);
	EXPECT_EQ(s.beamWidth, 1.018);
	EXPECT_EQ(s.beamHeight, 0.545);
	EXPECT_EQ(s.beamLength, 4.41);
	EXPECT_EQ(s.blockWidth, 0.400);
	EXPECT_EQ(s.blockHeight, 0.545);
	EXPECT_EQ(s.slabLength, 3.09);
	EXPECT_EQ(s.slabOuterWidth, 1.16);
	EXPECT_EQ(s.slabMiddleWidth, 1.048);
	EXPECT_EQ(s.slabInnerWidth, 1.25);
	EXPECT_EQ(s.eastInnerSlabWidth, 1.141);
	EXPECT_EQ(s.slabThickness, 0.406);
	EXPECT_EQ(s.cofferOpening, 0.963);
	EXPECT_EQ(s.cofferFloor, 0.470);
	EXPECT_EQ(s.cofferMargin, 0.45);
	EXPECT_EQ(s.cofferDepth, 0.203);
	EXPECT_EQ(s.cofferRows, 2u);
	EXPECT_EQ(s.cofferColumns, 3u);
	EXPECT_EQ(ThrownBy([] { MonumentCeilingsSettings(EmbeddedMonument("temple-hephaistos")); }),
	          "Monument : 'ceilings' : bloc absent du document");

	// MO-P11, PA-52 a PA-56 : pteras nord et sud, ligne [Or] (D39) lue et conventions [Or] ecrites ensuite.
	ASSERT_TRUE(d.ceilings.pteronFlanks.has_value());
	const MonumentPteronFlanks &f = *d.ceilings.pteronFlanks;
	for (const MonumentValue *read : {&f.slabPitch, &f.slabThickness, &f.cofferOpening, &f.cofferFloor, &f.cofferDepth,
	                                  &f.blockWidth})
	{
		EXPECT_EQ(read->status, MonumentStatus::Read);
		EXPECT_EQ(read->sources, std::vector<std::string> {"Or"});
		EXPECT_EQ(read->readme, f.slabPitch.readme);
	}
	for (const MonumentValue *convention : {&f.cofferRows, &f.blockHeight})
	{
		EXPECT_EQ(convention->status, MonumentStatus::Convention);
		EXPECT_EQ(convention->sources, std::vector<std::string> {"Or"});
	}
	EXPECT_GT(line(f.slabPitch.readme), 0) << f.slabPitch.readme;
	EXPECT_LT(line(f.slabPitch.readme), line(f.blockHeight.readme)) << f.blockHeight.readme;
	EXPECT_LT(line(f.blockHeight.readme), line(f.cofferRows.readme)) << f.cofferRows.readme;
	ASSERT_TRUE(s.flanks.has_value());
	EXPECT_EQ(s.flanks->slabPitch, 1.234);
	EXPECT_EQ(s.flanks->slabThickness, 0.406);
	EXPECT_EQ(s.flanks->cofferOpening, 0.885);
	EXPECT_EQ(s.flanks->cofferFloor, 0.56);
	EXPECT_EQ(s.flanks->cofferDepth, 0.223);
	EXPECT_EQ(s.flanks->cofferRows, 2u);
	EXPECT_EQ(s.flanks->blockWidth, 0.906);
	EXPECT_EQ(s.flanks->blockHeight, 0.545);
	EXPECT_FALSE(MonumentCeilingsSettings(WithoutFlanks(d)).flanks.has_value());

	// MO-P12, PA-46, PA-47, PA-57 a PA-60 : porches, lignes [Or] lues et conventions ecrites ensuite.
	ASSERT_TRUE(d.ceilings.porches.has_value());
	const MonumentPorchCeilings &o = *d.ceilings.porches;
	for (const MonumentValue *read : {&o.halfBeamWidth, &o.halfBeamOverhang, &o.cofferOpening, &o.cofferDepth})
	{
		EXPECT_EQ(read->status, MonumentStatus::Read);
		EXPECT_EQ(read->sources, std::vector<std::string> {"Or"});
	}
	EXPECT_EQ(o.beamWidth.status, MonumentStatus::Restitution);
	EXPECT_EQ(o.beamWidth.sources, std::vector<std::string> {"Or"});
	for (const MonumentValue *convention : {&o.beamHeight, &o.slabThickness, &o.cofferFloor, &o.cofferRows, &o.cofferColumns})
	{
		EXPECT_EQ(convention->status, MonumentStatus::Convention);
		EXPECT_EQ(convention->sources, std::vector<std::string> {"Or"});
	}
	for (const MonumentValue *convention : {&o.beamCount, &o.beamSpacing, &o.wallBearing, &o.slabRib})
	{
		EXPECT_EQ(convention->status, MonumentStatus::Convention);
		EXPECT_TRUE(convention->sources.empty());
	}
	EXPECT_EQ(o.wallBearing.unit, MonumentUnit::Ratio);
	EXPECT_EQ(o.beamCount.unit, MonumentUnit::One);
	// Lignes lues avant les conventions ecrites (D-P9-8 : numeros non figes) : pas, bouts, emprise, grille.
	EXPECT_LT(line(o.slabThickness.readme), line(o.beamSpacing.readme)) << o.beamSpacing.readme;
	EXPECT_LT(line(o.beamSpacing.readme), line(o.wallBearing.readme)) << o.wallBearing.readme;
	EXPECT_LT(line(o.wallBearing.readme), line(o.slabRib.readme)) << o.slabRib.readme;
	EXPECT_LT(line(o.slabRib.readme), line(o.cofferFloor.readme)) << o.cofferFloor.readme;
	EXPECT_EQ(o.cofferFloor.readme, o.cofferRows.readme);
	EXPECT_EQ(o.cofferRows.readme, o.cofferColumns.readme);
	ASSERT_TRUE(s.porches.has_value());
	EXPECT_EQ(s.porches->beamCount, 7u);
	EXPECT_EQ(s.porches->beamSpacing, 2.310056);
	EXPECT_EQ(s.porches->beamWidth, 0.735);
	EXPECT_EQ(s.porches->beamHeight, 0.528);
	EXPECT_EQ(s.porches->halfBeamWidth, 0.772);
	EXPECT_EQ(s.porches->halfBeamOverhang, 0.45);
	EXPECT_EQ(s.porches->wallBearing, 2.0);
	EXPECT_EQ(s.porches->slabThickness, 0.25);
	EXPECT_EQ(s.porches->slabRib, 0.16);
	EXPECT_EQ(s.porches->cofferOpening, 0.49);
	EXPECT_EQ(s.porches->cofferFloor, 0.310);
	EXPECT_EQ(s.porches->cofferDepth, 0.125);
	EXPECT_EQ(s.porches->cofferRows, 2u);
	EXPECT_EQ(s.porches->cofferColumns, 5u);
	EXPECT_FALSE(MonumentCeilingsSettings(WithoutPorches(d)).porches.has_value());
	EXPECT_TRUE(MonumentCeilingsSettings(WithoutPorches(d)).flanks.has_value());
	// Le rapport est lu par MonumentRatio : une longueur a sa place est refusee.
	MonumentData metres = d;
	metres.ceilings.porches->wallBearing.unit = MonumentUnit::Metre;
	EXPECT_EQ(ThrownBy([&] { MonumentCeilingsSettings(metres); }),
	          "Monument : 'ceilings.porches.wallBearing' n'est pas un rapport (unite \"ratio\" attendue)");
}

// MO-P10, MO-P11 : 13e partie, dependances, cles consommees exactes dans les deux sens (chaque cle mise a manquant est
// la seule manquante, et la conversion la nomme) : 20 sans les objets pteronFlanks et porches, 28 avec le premier,
// 42 avec les deux.
TEST(TEST_cgarchi_classical_monument_ceilings, the_ceilings_part_consumes_exactly_its_keys)
{
	using P = MonumentPart;
	EXPECT_EQ(kMonumentPartCount, 14u);
	EXPECT_EQ(MonumentPartDependencies(P::Ceilings),
	          (std::vector<P> {P::Krepis, P::Peristyle, P::Columns, P::Entablature, P::Cella, P::Porches}));
	const MonumentData &parthenon = EmbeddedMonument("temple-parthenon");
	MonumentData blank;
	std::vector<std::string> expected;
	for (const auto &[key, value] : CeilingValues(blank))
		expected.push_back(key);
	EXPECT_EQ(expected.size(), 20u);
	EXPECT_EQ(MissingMonumentKeys(MonumentData {}, P::Ceilings), expected);
	blank.ceilings.pteronFlanks.emplace();
	for (const auto &[key, value] : FlankValues(*blank.ceilings.pteronFlanks))
		expected.push_back(key);
	EXPECT_EQ(expected.size(), 28u);
	EXPECT_EQ(MissingMonumentKeys(blank, P::Ceilings), expected);
	blank.ceilings.porches.emplace();
	for (const auto &[key, value] : PorchValues(*blank.ceilings.porches))
		expected.push_back(key);
	EXPECT_EQ(expected.size(), 42u);
	EXPECT_EQ(MissingMonumentKeys(blank, P::Ceilings), expected);
	EXPECT_TRUE(MissingMonumentKeys(parthenon, P::Ceilings).empty());
	for (std::size_t k = 0; k < expected.size(); ++k)
	{
		SCOPED_TRACE(expected[k]);
		MonumentData d = parthenon;
		MonumentValue &v = k < 20   ? *CeilingValues(d)[k].second
		                   : k < 28 ? *FlankValues(*d.ceilings.pteronFlanks)[k - 20].second
		                            : *PorchValues(*d.ceilings.porches)[k - 28].second;
		v.value.reset();
		v.status = MonumentStatus::Missing;
		v.sources.clear();
		EXPECT_EQ(MissingMonumentKeys(d, P::Ceilings), std::vector<std::string> {expected[k]});
		const std::string what = ThrownBy([&] { MonumentCeilingsSettings(d); });
		EXPECT_NE(what.find("'" + expected[k] + "'"), std::string::npos) << what;
		EXPECT_EQ(ReportMonumentParts(d)[static_cast<std::size_t>(P::Ceilings)].state, MonumentPartState::Incomplete);
	}
	// Retrait : Ceilings retire le seul bloc ceilings ; Porches et Cella l'emportent par MO-P2.
	EXPECT_FALSE(MonumentWithoutPart(parthenon, P::Ceilings).present.ceilings);
	EXPECT_TRUE(MonumentWithoutPart(parthenon, P::Ceilings).present.prostylePorches);
	EXPECT_FALSE(MonumentWithoutPart(parthenon, P::Porches).present.ceilings);
	EXPECT_FALSE(MonumentExterior(parthenon).present.ceilings);
	const std::array<MonumentPartReport, kMonumentPartCount> report = ReportMonumentParts(parthenon);
	EXPECT_EQ(report[static_cast<std::size_t>(P::Ceilings)].state, MonumentPartState::Built);
	MonumentData blocked = parthenon;
	blocked.prostylePorches.architraveHeight.value.reset();
	blocked.prostylePorches.architraveHeight.status = MonumentStatus::Missing;
	blocked.prostylePorches.architraveHeight.sources.clear();
	const MonumentPartReport &r = ReportMonumentParts(blocked)[static_cast<std::size_t>(P::Ceilings)];
	EXPECT_EQ(r.state, MonumentPartState::Blocked);
	ASSERT_TRUE(r.blockedBy.has_value());
	EXPECT_EQ(*r.blockedBy, P::Porches);
}

// Decisions P9-18 et F2 : une partie absente dont les blocs sont exclus par un bloc present, directement (table des
// blocs exclusifs du lecteur) ou parce qu'ils exigent un bloc exclu (table des dependances de blocs du lecteur).
TEST(TEST_cgarchi_classical_monument_ceilings, a_part_excluded_by_a_present_block_is_named_by_that_block)
{
	using P = MonumentPart;
	const MonumentData &heph = EmbeddedMonument("temple-hephaistos");
	const MonumentData &parthenon = EmbeddedMonument("temple-parthenon");
	const MonumentData &ares = EmbeddedMonument("temple-ares");
	for (std::size_t k = 0; k < kMonumentPartCount; ++k)
	{
		const P part = static_cast<P>(k);
		SCOPED_TRACE(k);
		const char *h = MonumentPartExcludedBy(heph, part);
		EXPECT_EQ(h ? std::string(h) : std::string(), part == P::Ceilings ? "eastCeiling" : "");
		// Le plafond est et les plafonds des flancs, directement par ceilings ; l'epicranitis (exige cella) et le
		// prolongement est (exige epicranitis), transitivement par cellaPlan.
		const char *p = MonumentPartExcludedBy(parthenon, part);
		EXPECT_EQ(p ? std::string(p) : std::string(),
		          part == P::EastCeiling || part == P::FlankCeilings      ? "ceilings"
		          : part == P::Epicranitis || part == P::PorchExtension ? "cellaPlan"
		                                                                : "");
		EXPECT_EQ(MonumentPartExcludedBy(ares, part), nullptr);
	}
	// Plafonds des flancs seuls (plafond est retire a la main) : ceilings est exclu par flankCeilings.
	MonumentData flanks = heph;
	flanks.present.eastCeiling = false;
	const char *f = MonumentPartExcludedBy(flanks, P::Ceilings);
	EXPECT_EQ(f ? std::string(f) : std::string(), "flankCeilings");
	// Parthenon sans ceilings : Ceilings n'est pas exclue (prostylePorches et cellaPlan presents), elle est absente ;
	// le plafond est et les plafonds des flancs restent exclus, transitivement (eastCeiling exige porchExtension, qui
	// exige epicranitis, qui exige cella, exclue par cellaPlan).
	const MonumentData none = MonumentWithoutPart(parthenon, P::Ceilings);
	EXPECT_EQ(MonumentPartExcludedBy(none, P::Ceilings), nullptr);
	for (const P part : {P::EastCeiling, P::FlankCeilings})
	{
		const char *n = MonumentPartExcludedBy(none, part);
		EXPECT_EQ(n ? std::string(n) : std::string(), "cellaPlan") << static_cast<int>(part);
	}
	EXPECT_EQ(ReportMonumentParts(none)[static_cast<std::size_t>(P::Ceilings)].state, MonumentPartState::Absent);
	// Tous les blocs de la partie doivent etre exclus : l'interieur retire du Parthenon, interior est exclu
	// (il exige cella), mais naosColonnade, qui n'exige que cellaPlan, ne l'est pas ; Interior n'est pas exclue.
	EXPECT_EQ(MonumentPartExcludedBy(MonumentWithoutPart(parthenon, P::Interior), P::Interior), nullptr);
	// Tous les blocs de la partie doivent etre exclus : porches retires, cella (bloc de Porches) exclue par cellaPlan,
	// mais prostylePorches exclu par aucun bloc ; Porches n'est pas exclue.
	EXPECT_EQ(MonumentPartExcludedBy(MonumentWithoutPart(parthenon, P::Porches), P::Porches), nullptr);
	// Partie presente : jamais exclue.
	EXPECT_EQ(MonumentPartExcludedBy(parthenon, P::Ceilings), nullptr);
}

// Lecteur : exclusions (MO-P10), frise exigee, dependance, cles.
TEST(TEST_cgarchi_classical_monument_ceilings, the_reader_refuses_ceilings_without_their_frieze_or_with_the_in_antis_ceilings)
{
	EXPECT_EQ(RefusalOf(ParthenonDocument()), "");
	const json heph = [] {
		const std::string_view text = cgarchi::TempleHephaistosJson();
		return json::parse(text.begin(), text.end());
	}();
	EXPECT_EQ(EditRefusalMisses([&](json &d) { d["eastCeiling"] = heph["eastCeiling"]; }, "ceilings",
	                            "excludes block \"eastCeiling\""),
	          "");
	EXPECT_EQ(EditRefusalMisses([&](json &d) { d["flankCeilings"] = heph["flankCeilings"]; }, "ceilings",
	                            "excludes block \"flankCeilings\""),
	          "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["prostylePorches"].erase("frieze"); }, "ceilings",
	                            "requires object \"prostylePorches.frieze\""),
	          "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d.erase("prostylePorches"); }, "ceilings", "requires block \"prostylePorches\""),
	          "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["ceilings"]["extra"] = d["ceilings"]["pteronEastWest"]["beamWidth"]; },
	                            "ceilings.extra", "unknown field"),
	          "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["ceilings"]["pteronEastWest"].erase("cofferColumns"); },
	                            "ceilings.pteronEastWest.cofferColumns", "required field is missing"),
	          "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["ceilings"].erase("pteronEastWest"); }, "ceilings.pteronEastWest",
	                            "required field is missing"),
	          "");
	// Objet facultatif pteronFlanks (MO-P11) : absent, accepte ; present, toutes ses cles et elles seules.
	json noFlanks = ParthenonDocument();
	noFlanks["ceilings"].erase("pteronFlanks");
	EXPECT_EQ(RefusalOf(noFlanks), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["ceilings"]["pteronFlanks"].erase("blockHeight"); },
	                            "ceilings.pteronFlanks.blockHeight", "required field is missing"),
	          "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["ceilings"]["pteronFlanks"]["extra"] = d["ceilings"]["pteronFlanks"]["slabPitch"]; },
	                            "ceilings.pteronFlanks.extra", "unknown field"),
	          "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["ceilings"]["pteronFlanks"] = 1; }, "ceilings.pteronFlanks", "expected an object"),
	          "");
	// Objet facultatif porches (MO-P12) : absent, accepte, avec ou sans pteronFlanks ; present, toutes ses cles et elles
	// seules ; wallBearing est un rapport.
	json noPorches = ParthenonDocument();
	noPorches["ceilings"].erase("porches");
	EXPECT_EQ(RefusalOf(noPorches), "");
	json porchesOnly = ParthenonDocument();
	porchesOnly["ceilings"].erase("pteronFlanks");
	EXPECT_EQ(RefusalOf(porchesOnly), "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["ceilings"]["porches"].erase("cofferColumns"); },
	                            "ceilings.porches.cofferColumns", "required field is missing"),
	          "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["ceilings"]["porches"]["extra"] = d["ceilings"]["porches"]["slabRib"]; },
	                            "ceilings.porches.extra", "unknown field"),
	          "");
	EXPECT_EQ(EditRefusalMisses([](json &d) { d["ceilings"]["porches"] = 1; }, "ceilings.porches", "expected an object"), "");
	const std::string ratio = RefusalOf([] {
		json d = ParthenonDocument();
		d["ceilings"]["porches"]["wallBearing"]["unit"] = "m";
		return d;
	}());
	EXPECT_NE(ratio.find("ceilings.porches.wallBearing"), std::string::npos) << ratio;
	const std::string length = RefusalOf([] {
		json d = ParthenonDocument();
		d["ceilings"]["porches"]["slabRib"]["unit"] = "ratio";
		return d;
	}());
	EXPECT_NE(length.find("ceilings.porches.slabRib"), std::string::npos) << length;
	// Rapport des parties : un MonumentData modifie a la main, sans frise, est refuse de meme.
	MonumentData noFrieze = EmbeddedMonument("temple-parthenon");
	noFrieze.prostylePorches.frieze.reset();
	EXPECT_EQ(ThrownBy([&] { ReportMonumentParts(noFrieze); }),
	          "Monument : 'ceilings' demande la frise des porches ('prostylePorches.frieze')");
}

// Temple du Parthenon (P9-5, P9-16, PA-50, PA-51, CE-55) : pied des poutres sur le thranos de la frise au bit pres,
// 13,20 en controle a 1 mm ; travees courantes de 2,392 (2,39 en controle a 1 cm) ; poches acceptees en double et en
// float, marge sous les pans a |X| = face interieure de l'anneau >= 0,15 (K3, plan 4, section 25.5).
TEST(TEST_cgarchi_classical_monument_ceilings, the_parthenon_ceilings_rest_on_the_frieze_under_the_roof_pans)
{
	const MonumentData &d = EmbeddedMonument("temple-parthenon");
	const TempleSettings t = ParthenonTemple(d);
	const TempleLayout l = LayoutTemple(t);
	ASSERT_TRUE(l.pteronCeilings.has_value() && l.cellaFrieze.has_value() && l.cellaPlan.has_value());
	const PteronCeilingsLayout &c = *l.pteronCeilings;
	const double z0 = l.cellaPlan->stylobateTop;
	EXPECT_EQ(c.beamFoot, l.cellaFrieze->top);
	EXPECT_NEAR(c.beamFoot - z0, 13.20, 1e-3);
	EXPECT_NEAR(c.beamFoot - z0, 13.1995296, 1e-6);
	EXPECT_NEAR(c.beamTop - z0, 13.7445296, 1e-6);
	EXPECT_NEAR(c.slabTop - z0, 14.1505296, 1e-6);
	ASSERT_EQ(c.east.bays.size(), 8u);
	ASSERT_EQ(c.west.bays.size(), 8u);
	for (std::size_t b = 1; b + 1 < 8; ++b)
		EXPECT_NEAR(c.west.bays[b][1] - c.west.bays[b][0], 2.39, 0.01) << b;
	std::printf("Parthenon : poutres de %.7f a %.7f, dalles a %.7f au-dessus du stylobate ; anneau |X| %.7f ; travee de "
	            "bout %.7f\n",
	            c.beamFoot - z0, c.beamTop - z0, c.slabTop - z0, c.ringX, c.west.bays[0][1] - c.west.bays[0][0]);

	const GreekEntablatureSettings &entablature = *t.entablature;
	const GreekPedimentSettings &pediment = *t.pediment;
	const detail::CheckedEntablature checked = detail::CheckEntablature(entablature);
	const detail::CheckedPediment checkedPediment = detail::CheckPediment(pediment, checked);
	const double zBase = l.entablatureFoot + GreekEntablatureBandBounds(entablature).back();
	const double xTop = detail::PedimentFeet(checkedPediment).back();
	const auto pan = [&](double x) { return zBase + (xTop - std::fabs(x)) / pediment.rakingRun; };
	for (const PteronCeilingLayout *side : {&c.east, &c.west})
	{
		EXPECT_FALSE(detail::PocketMeetsRoof(checkedPediment, checked, l.peristyle, l.entablatureFoot, side->pocket));
		const double margin = pan(c.ringX) - side->pocket.zTop;
		EXPECT_GE(margin, 0.15);
		std::printf("Parthenon : poche %s, plafond %.7f, base du comble %.7f, marge sous le pan %.7f\n",
		            side->side == PeristyleSide::Front ? "avant" : "arriere", side->pocket.zTop - z0, zBase - z0, margin);
	}

	// Flancs (PA-52 a PA-56) : des bouts des poutres E-O, au bit pres ; 46 dalles-poutres au pas de 1,2354007
	// (1,234 lu, ecart < 0,2 %) ; bloc au nu exterieur du mur ; portee libre de 2,7297888 contre 2,61 lu [Or] (ecart
	// de 0,12 consigne) ; dessus a la cote des dalles E-O, au bit pres ; poches sous les pans (K3).
	ASSERT_TRUE(c.flanks.has_value());
	const PteronFlanksLayout &f = *c.flanks;
	EXPECT_EQ(f.y[0], c.east.beams[1]);
	EXPECT_EQ(f.y[1], c.west.beams[0]);
	EXPECT_NEAR(f.y[1], 28.4142168, 1e-6);
	EXPECT_EQ(f.slabCount, 46u);
	EXPECT_NEAR(f.slabPitch, 1.2354007, 1e-6);
	EXPECT_LT(std::fabs(f.slabPitch / 1.234 - 1.0), 0.002);
	EXPECT_EQ(f.right.block[1], l.cellaFrieze->wallOuter);
	EXPECT_NEAR(f.right.block[0], 9.8641080, 1e-6);
	EXPECT_EQ(f.right.slab[1], c.ringX);
	const double span = f.right.span[1] - f.right.span[0];
	EXPECT_NEAR(span, 2.7297888, 1e-6);
	EXPECT_NEAR(span - 2.61, 0.12, 0.001);
	EXPECT_NEAR(f.cofferPitchX, 1.3648944, 1e-6);
	EXPECT_EQ(f.blockFoot, c.beamFoot);
	EXPECT_EQ(f.blockTop, c.beamTop);
	EXPECT_EQ(f.slabTop, c.slabTop);
	for (const PteronFlankLayout *side : {&f.left, &f.right})
	{
		EXPECT_FALSE(detail::PocketMeetsRoof(checkedPediment, checked, l.peristyle, l.entablatureFoot, side->pocket));
		const double margin = pan(c.ringX) - side->pocket.zTop;
		EXPECT_GE(margin, 0.15);
		std::printf("Parthenon : poche du flanc %s, |X| de %.7f a %.7f, |Y| <= %.7f, plafond %.7f, marge sous le pan "
		            "%.7f\n",
		            side->side == PeristyleSide::Left ? "gauche" : "droit", std::fabs(side->pocket.x0),
		            std::fabs(side->pocket.x1), side->pocket.y1, side->pocket.zTop - z0, margin);
	}

	// Porches (PA-57 a PA-60) : pas de 2,310056, 8 travees de meme clair ; demi-poutres en saillie de 0,45 sur les
	// retours ; poutres des bouts des poutres E-O, au bit pres, au milieu du mur transversal ; dalles du nu du mur au
	// thranos ; R4 : dessus des poutres sous celui de l'anneau, jeu >= 1 mm en float ; poches sous les pans (K3),
	// contigues a celles des pteras est et ouest, plafonds distincts en float.
	ASSERT_TRUE(c.porches.has_value());
	const PorchCeilingsLayout &o = *c.porches;
	const PorchCeilingSettings &os = *t.pteronCeilings->porches;
	ASSERT_EQ(o.beamAxes.size(), 7u);
	EXPECT_EQ(o.beamAxes[3], 0.0);
	EXPECT_NEAR(o.beamAxes.back(), 6.930168, 1e-9);
	EXPECT_NEAR(o.rightHalfBeam[0], 8.872724, 1e-6);
	EXPECT_NEAR(o.rightHalfBeam[1], 9.644724, 1e-6);
	EXPECT_EQ(o.rightHalfBeam[0], l.cellaFrieze->returnInner - os.halfBeamOverhang);
	const double clear = o.beamAxes[1] - o.beamAxes[0] - os.beamWidth;
	EXPECT_NEAR(o.rightHalfBeam[0] - o.beamAxes.back() - os.beamWidth / 2.0, clear, 1e-12);
	EXPECT_NEAR(os.beamSpacing / 2.27 - 1.0, 0.018, 0.001);
	EXPECT_EQ(o.beamFoot, l.cellaFrieze->top);
	EXPECT_EQ(o.front.beams[0], c.east.beams[1]);
	EXPECT_EQ(o.back.beams[1], c.west.beams[0]);
	const CellaFriezeCrossWall &frontWall = l.cellaFrieze->crossWalls.front(), &backWall = l.cellaFrieze->crossWalls.back();
	EXPECT_EQ(o.front.beams[1], -(-frontWall.front - (frontWall.back - frontWall.front) / 2.0));
	EXPECT_NEAR(o.front.beams[1], -23.0948484, 1e-6);
	EXPECT_NEAR(o.back.beams[0], 23.1923844, 1e-6);
	EXPECT_EQ(o.front.slabY, (std::array<double, 2> {l.cellaFrieze->front.inner, frontWall.front}));
	EXPECT_EQ(o.back.slabY, (std::array<double, 2> {backWall.back, l.cellaFrieze->back.inner}));
	EXPECT_NEAR(o.slabs[1][1] - o.slabs[1][0], 1.990056, 1e-9);
	EXPECT_NEAR(o.slabs.back()[1] - o.slabs.back()[0], 2.008556, 1e-9);
	EXPECT_NEAR(o.beamTop - z0, 13.7275296, 1e-6);
	EXPECT_NEAR(o.slabTop - z0, 13.9775296, 1e-6);
	const float ringTop = static_cast<float>(zBase), beamTop = static_cast<float>(o.beamTop);
	EXPECT_GE(ringTop - beamTop, 0.001f);
	std::printf("Parthenon : porches, dessus des poutres %.7f, de l'anneau %.7f, jeu en float %.7f ; pas %.7f, clair "
	            "%.7f\n",
	            o.beamTop - z0, zBase - z0, static_cast<double>(ringTop - beamTop), os.beamSpacing, clear);
	for (const PorchCeilingLayout *porch : {&o.front, &o.back})
	{
		EXPECT_FALSE(detail::PocketMeetsRoof(checkedPediment, checked, l.peristyle, l.entablatureFoot, porch->pocket));
		const double margin = pan(porch->pocket.x1) - porch->pocket.zTop;
		EXPECT_GE(margin, 0.15);
		EXPECT_LT(static_cast<float>(porch->pocket.zTop), static_cast<float>(c.slabTop));
		std::printf("Parthenon : poche du porche %s, |X| <= %.7f, Y de %.7f a %.7f, plafond %.7f, marge sous le pan %.7f\n",
		            porch->side == PeristyleSide::Front ? "avant" : "arriere", porch->pocket.x1, porch->pocket.y0,
		            porch->pocket.y1, porch->pocket.zTop - z0, margin);
	}
	EXPECT_EQ(o.front.pocket.y0, c.east.pocket.y1);
	EXPECT_EQ(o.back.pocket.y1, c.west.pocket.y0);

	// Angles (C41, P9-19) : la face Y = +-(R - L) du flanc contre les bouts de la poutre E-O extreme et du bloc cote
	// porche de la travee de bout ; recouvrements en X mesures, contact vertical coplanaire. Les dalles-poutres
	// (au-dessus de beamTop) ne touchent ces bouts que par une arete, a la cote du dessus des poutres.
	const double halfBeam = t.pteronCeilings->beamWidth / 2.0;
	for (const PteronCeilingLayout *eo : {&c.east, &c.west})
	{
		const double end = eo->side == PeristyleSide::Front ? eo->porchBlocks[1] : eo->porchBlocks[0];
		EXPECT_EQ(end, eo->side == PeristyleSide::Front ? f.y[0] : f.y[1]);
		const std::array<double, 2> beam {eo->beamAxes.back() - halfBeam, eo->beamAxes.back() + halfBeam};
		const std::array<double, 2> bay = eo->bays.back();
		const std::array<double, 2> &block = f.right.block;
		const double withBeam = std::min(beam[1], block[1]) - std::max(beam[0], block[0]);
		const double withBlock = std::min(bay[1], block[1]) - std::max(bay[0], block[0]);
		EXPECT_GT(withBeam, 0.0);
		EXPECT_GT(withBlock, 0.0);
		EXPECT_NEAR(withBeam + withBlock, block[1] - block[0], 1e-12);
		EXPECT_EQ(beam[1], bay[0]);
		std::printf("Parthenon : angle %s, Y %.7f ; bloc du flanc |X| %.7f a %.7f contre la poutre E-O (%.7f a %.7f) sur "
		            "%.7f et le bloc E-O (%.7f a %.7f) sur %.7f, Z de %.7f a %.7f ; dalles-poutres au-dessus de %.7f\n",
		            eo->side == PeristyleSide::Front ? "est" : "ouest", end, block[0], block[1], beam[0], beam[1], withBeam,
		            bay[0], bay[1], withBlock, f.blockFoot - z0, f.blockTop - z0, c.beamTop - z0);
	}
}

// Comptes figes du Parthenon complet (predits : sections 25.15, 25.18 et 25.21) : 637 parties, 1 444 518 sommets,
// 2 870 480 faces ; 100 pieces de plafond en dernier (62 des pteras est et ouest, 2 blocs et 2 solides des flancs,
// puis 34 des porches), comble en 7 tranches.
TEST(TEST_cgarchi_classical_monument_ceilings, the_parthenon_builds_its_100_ceiling_pieces_last)
{
	// Sans la partie Roof, dont la sima vient apres les plafonds (registre CG-23).
	const MonumentBuild b = BuildMonumentMesh(MonumentWithoutPart(EmbeddedMonument("temple-parthenon"), MonumentPart::Roof));
	ASSERT_TRUE(b.mesh);
	EXPECT_EQ(b.mesh->GetNVertices(), 1444518u);
	EXPECT_EQ(b.mesh->GetNFaces(), 2870480u);
	ASSERT_EQ(b.parts.size(), 637u);
	EXPECT_EQ(ReportOf(b, MonumentPart::Ceilings).state, MonumentPartState::Built);
	std::size_t beams = 0, blocks = 0, slabs = 0, flankBlocks = 0, flankSlabs = 0, porchBeams = 0, porchHalfBeams = 0,
	            porchSlabs = 0, roofs = 0, roofVertices = 0, roofFaces = 0;
	for (std::size_t k = 0; k < b.parts.size(); ++k)
	{
		const TempleMeshPart &p = b.parts[k];
		const bool flank = p.address.side == PeristyleSide::Left || p.address.side == PeristyleSide::Right;
		switch (p.address.element)
		{
		case TempleElement::PorchCeilingBeam:
		case TempleElement::PorchCeilingHalfBeam:
			EXPECT_GE(k, 603u);
			EXPECT_EQ(p.vertexCount, 8u) << k;
			EXPECT_EQ(p.faceCount, 12u) << k;
			++(p.address.element == TempleElement::PorchCeilingBeam ? porchBeams : porchHalfBeams);
			break;
		case TempleElement::PorchCeilingSlab:
			EXPECT_GE(k, 603u);
			EXPECT_EQ(p.vertexCount, 720u) << k;
			EXPECT_EQ(p.faceCount, 1436u) << k;
			++porchSlabs;
			break;
		case TempleElement::CeilingBeam:
		case TempleElement::CeilingBlock:
			EXPECT_GE(k, 537u);
			EXPECT_EQ(p.vertexCount, 8u) << k;
			EXPECT_EQ(p.faceCount, 12u) << k;
			if (flank)
			{
				EXPECT_GE(k, 599u);
				EXPECT_LT(k, 603u);
				++flankBlocks;
			}
			else
				++(p.address.element == TempleElement::CeilingBeam ? beams : blocks);
			break;
		case TempleElement::CeilingSlab:
			EXPECT_GE(k, 537u);
			EXPECT_EQ(p.vertexCount, flank ? 5968u : 464u) << k;
			EXPECT_EQ(p.faceCount, flank ? 11932u : 924u) << k;
			++(flank ? flankSlabs : slabs);
			break;
		case TempleElement::Roof:
			++roofs;
			roofVertices += p.vertexCount;
			roofFaces += p.faceCount;
			break;
		default:
			EXPECT_LT(k, 537u) << k;
			break;
		}
	}
	EXPECT_EQ(beams, 14u);
	EXPECT_EQ(blocks, 32u);
	EXPECT_EQ(slabs, 16u);
	EXPECT_EQ(flankBlocks, 2u);
	EXPECT_EQ(flankSlabs, 2u);
	EXPECT_EQ(porchBeams, 14u);
	EXPECT_EQ(porchHalfBeams, 4u);
	EXPECT_EQ(porchSlabs, 16u);
	EXPECT_EQ(roofs, 7u);
	EXPECT_EQ(roofVertices, 150u);
	EXPECT_EQ(roofFaces, 164u);

	// K1 (plan 4, section 25.5) au Parthenon : chaque piece de plafond, seule, passe ValidateMesh (une composante,
	// volume positif).
	const std::vector<float> &v = b.mesh->GetVertices();
	std::size_t valid = 0;
	for (const TempleMeshPart &p : b.parts)
	{
		if (p.address.element != TempleElement::CeilingBeam && p.address.element != TempleElement::CeilingBlock &&
		    p.address.element != TempleElement::CeilingSlab && p.address.element != TempleElement::PorchCeilingBeam &&
		    p.address.element != TempleElement::PorchCeilingHalfBeam && p.address.element != TempleElement::PorchCeilingSlab)
			continue;
		Mesh piece;
		piece.SetVertices(p.vertexCount, v.data() + 3 * static_cast<std::size_t>(p.firstVertex));
		std::vector<unsigned> faces;
		for (unsigned f = p.firstFace; f < p.firstFace + p.faceCount; ++f)
			for (unsigned j = 0; j < 3; ++j)
				faces.push_back(static_cast<unsigned>(b.mesh->GetFaceVertex(f, j)) - p.firstVertex);
		piece.SetFaces(p.faceCount, 3, faces.data());
		MeshValidationOptions options;
		options.expectedComponents = 1u;
		const MeshValidationReport r = ValidateMesh(piece, options);
		EXPECT_TRUE(r.IsValid()) << static_cast<int>(p.address.element) << " " << p.address.index;
		EXPECT_GT(r.signedVolume, 0.0);
		valid += r.IsValid() && r.signedVolume > 0.0 ? 1u : 0u;
	}
	EXPECT_EQ(valid, 100u);
}

// K5 (plan 4, section 25.5) : sans la partie Ceilings, le maillage du lot P8d (531 parties, 1 412 966 sommets,
// 2 807 908 faces, comble d'une piece de 6 sommets et 8 faces). Avec CG_P9B_GLB=<chemin>, son GLB est ecrit comme par
// opus (millimetres, normales a aretes vives) pour comparer son empreinte a celle de P8d.
TEST(TEST_cgarchi_classical_monument_ceilings, without_the_ceilings_part_the_parthenon_is_the_p8d_mesh)
{
	const MonumentData d = MonumentWithoutPart(
		MonumentWithoutPart(EmbeddedMonument("temple-parthenon"), MonumentPart::Roof), MonumentPart::Ceilings);
	MonumentBuild b = BuildMonumentMesh(d);
	ASSERT_TRUE(b.mesh);
	EXPECT_EQ(b.mesh->GetNVertices(), 1412966u);
	EXPECT_EQ(b.mesh->GetNFaces(), 2807908u);
	ASSERT_EQ(b.parts.size(), 531u);
	std::size_t roofs = 0;
	for (const TempleMeshPart &p : b.parts)
		if (p.address.element == TempleElement::Roof)
		{
			++roofs;
			EXPECT_EQ(p.vertexCount, 6u);
			EXPECT_EQ(p.faceCount, 8u);
		}
	EXPECT_EQ(roofs, 1u);
	EXPECT_EQ(ReportOf(b, MonumentPart::Ceilings).state, MonumentPartState::Absent);
	if (const char *path = std::getenv("CG_P9B_GLB"))
	{
		b.mesh->scale(1000.0f);
		const Mesh exported = BuildCreaseSplitMesh(*b.mesh, kDefaultCreaseAngleDeg);
		EXPECT_EQ(MeshIO::export_glb(exported, path), 0);
	}
}

// K5 (plan 4, sections 25.5 et 25.18) : sans les objets pteronFlanks et porches, le maillage du lot P9b (597 parties, 1 420 814
// sommets, 2 823 300 faces, comble en 5 tranches de 62 sommets et 64 faces). Avec CG_P9C_GLB=<chemin>, son GLB est
// ecrit comme par opus pour comparer son empreinte a celle de P9b.
TEST(TEST_cgarchi_classical_monument_ceilings, without_the_flanks_the_parthenon_is_the_p9b_mesh)
{
	MonumentBuild b = BuildMonumentMesh(WithoutFlanks(EmbeddedMonument("temple-parthenon")));
	ASSERT_TRUE(b.mesh);
	EXPECT_EQ(b.mesh->GetNVertices(), 1420814u);
	EXPECT_EQ(b.mesh->GetNFaces(), 2823300u);
	ASSERT_EQ(b.parts.size(), 597u);
	std::size_t roofs = 0, roofVertices = 0, roofFaces = 0, flankPieces = 0;
	for (const TempleMeshPart &p : b.parts)
	{
		flankPieces += (p.address.side == PeristyleSide::Left || p.address.side == PeristyleSide::Right) &&
		                       (p.address.element == TempleElement::CeilingBlock ||
		                        p.address.element == TempleElement::CeilingSlab)
		                   ? 1u
		                   : 0u;
		if (p.address.element == TempleElement::Roof)
		{
			++roofs;
			roofVertices += p.vertexCount;
			roofFaces += p.faceCount;
		}
	}
	EXPECT_EQ(flankPieces, 0u);
	EXPECT_EQ(roofs, 5u);
	EXPECT_EQ(roofVertices, 62u);
	EXPECT_EQ(roofFaces, 64u);
	EXPECT_EQ(ReportOf(b, MonumentPart::Ceilings).state, MonumentPartState::Built);
	if (const char *path = std::getenv("CG_P9C_GLB"))
	{
		b.mesh->scale(1000.0f);
		const Mesh exported = BuildCreaseSplitMesh(*b.mesh, kDefaultCreaseAngleDeg);
		EXPECT_EQ(MeshIO::export_glb(exported, path), 0);
	}
}

// K5 (plan 4, sections 25.5 et 25.21) : sans l'objet porches, le maillage du lot P9c (601 parties, 1 432 778 sommets,
// 2 847 204 faces, comble en 5 tranches de 74 sommets et 80 faces). Avec CG_P9D_GLB=<chemin>, son GLB est ecrit comme
// par opus pour comparer son empreinte a celle de P9c.
TEST(TEST_cgarchi_classical_monument_ceilings, without_the_porches_the_parthenon_is_the_p9c_mesh)
{
	MonumentBuild b = BuildMonumentMesh(WithoutPorches(EmbeddedMonument("temple-parthenon")));
	ASSERT_TRUE(b.mesh);
	EXPECT_EQ(b.mesh->GetNVertices(), 1432778u);
	EXPECT_EQ(b.mesh->GetNFaces(), 2847204u);
	ASSERT_EQ(b.parts.size(), 601u);
	std::size_t roofs = 0, roofVertices = 0, roofFaces = 0, porchPieces = 0;
	for (const TempleMeshPart &p : b.parts)
	{
		porchPieces += p.address.element == TempleElement::PorchCeilingBeam ||
		                       p.address.element == TempleElement::PorchCeilingHalfBeam ||
		                       p.address.element == TempleElement::PorchCeilingSlab
		                   ? 1u
		                   : 0u;
		if (p.address.element == TempleElement::Roof)
		{
			++roofs;
			roofVertices += p.vertexCount;
			roofFaces += p.faceCount;
		}
	}
	EXPECT_EQ(porchPieces, 0u);
	EXPECT_EQ(roofs, 5u);
	EXPECT_EQ(roofVertices, 74u);
	EXPECT_EQ(roofFaces, 80u);
	EXPECT_EQ(ReportOf(b, MonumentPart::Ceilings).state, MonumentPartState::Built);
	if (const char *path = std::getenv("CG_P9D_GLB"))
	{
		b.mesh->scale(1000.0f);
		const Mesh exported = BuildCreaseSplitMesh(*b.mesh, kDefaultCreaseAngleDeg);
		EXPECT_EQ(MeshIO::export_glb(exported, path), 0);
	}
}
