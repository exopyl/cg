#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <map>
#include <optional>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

#include <cgarchi/classical_greek_entablature.h>
#include <cgarchi/classical_greek_pediment.h>
#include <cgarchi/classical_greek_roof.h>
#include <cgarchi/classical_monument.h>
#include <cgarchi/classical_monument_data.h>
#include <cgarchi/classical_temple.h>
#include <cgarchi/parameterized_greek_temple.h>
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/mesh_crease_normals.h"
#include "../src/cgmesh/mesh_io.h"
#include "../src/cgmesh/mesh_validation.h"

// ===========================================================================
//  Sima rampante, couverture des pans et egout dans le format "monument/v25" et
//  dans le temple (lots P10b a P10d ; registre MO-P13 a MO-P15, PE7, PE9, PE10,
//  CG-23 a CG-25, PA-61 a PA-67, PA-70 a PA-75, decisions P10-2, P10-3, P10-7,
//  P10-9, P10-10, P10-12, P10-14 a P10-22)
// ===========================================================================
//
// Parthenon : bloc roof, objets sima, tiles et eaves ; partie Roof,
// quatorzieme. Deux simas, Front puis Back : Lambda de 3n sommets et 6n - 4
// faces, n = 16 ; puis les couches des pans droit et gauche (8 sommets, 12
// faces) et 95 couvre-joints plies au faite (9 sommets, 14 faces), coupes au dos
// de la bande d'egout ; puis les deux bandes d'egout (10 sommets, 16 faces) et
// 126 antefixes (8 sommets, 12 faces), en fin de maillage ; 864 parties,
// 1 446 513 sommets, 2 873 562 faces. Sans l'objet eaves, le Parthenon du lot
// P10c au bit pres ; sans tiles ni eaves, celui du lot P10b ; sans la partie
// Roof, celui du lot P9d.

using namespace cgarchi::classical;
using json = nlohmann::json;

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

const MonumentPartReport &ReportOf (const std::array<MonumentPartReport, kMonumentPartCount> &r, MonumentPart part)
{
	return r[static_cast<std::size_t>(part)];
}

// Piece `p` du maillage, sommets et faces recopies.
Mesh PieceOf (const Mesh &mesh, const TempleMeshPart &p)
{
	Mesh piece;
	piece.SetVertices(p.vertexCount, mesh.GetVertices().data() + 3 * static_cast<std::size_t>(p.firstVertex));
	std::vector<unsigned> faces;
	for (unsigned f = p.firstFace; f < p.firstFace + p.faceCount; ++f)
		for (unsigned j = 0; j < 3; ++j)
			faces.push_back(static_cast<unsigned>(mesh.GetFaceVertex(f, j)) - p.firstVertex);
	piece.SetFaces(p.faceCount, 3, faces.data());
	return piece;
}

// Sommets d'une piece, en float, tels qu'ecrits au maillage.
std::vector<std::array<float, 3>> PointsOf (const Mesh &mesh, const TempleMeshPart &p)
{
	std::vector<std::array<float, 3>> out;
	const std::vector<float> &v = mesh.GetVertices();
	for (unsigned k = p.firstVertex; k < p.firstVertex + p.vertexCount; ++k)
		out.push_back({v[3 * k], v[3 * k + 1], v[3 * k + 2]});
	return out;
}

// Reglages du Parthenon autour du fronton : entablement, fronton, sima et peristyle.
struct ParthenonPediment
{
	GreekEntablatureSettings entablature;
	GreekPedimentSettings    pediment;
	GreekSimaSettings        sima;
	TempleLayout             layout;
};

ParthenonPediment PedimentOfParthenon ()
{
	const MonumentData d = EmbeddedMonument("temple-parthenon");
	ParthenonPediment p;
	p.entablature = MonumentEntablatureSettings(d);
	p.pediment = MonumentPedimentSettings(d);
	p.sima = MonumentSimaSettings(d);
	TempleSettings t = MonumentTempleSettings(d);
	p.layout = LayoutTemple(t);
	return p;
}

// Antefixes de l'egout, des deux flancs : n - 1 par flanc, n = rowCount antefixIntervals / tileRows (PA-75).
unsigned AntefixCount (const GreekRoofTileSettings &t)
{
	return 2u * static_cast<unsigned>(t.rowCount * t.antefixIntervals / t.tileRows - 1);
}

std::string SimaRefusal (const std::function<void (GreekSimaSettings &)> &edit)
{
	ParthenonPediment p = PedimentOfParthenon();
	edit(p.sima);
	return ThrownBy([&] { ValidateGreekSimaSettings(p.sima, p.pediment, p.entablature); });
}

} // namespace

// MO-P13 : le bloc du README, cle par cle, en metres ; la conversion recopie la section et la saillie.
TEST(TEST_cgarchi_classical_roof, the_parthenon_documents_its_sima)
{
	const MonumentData d = EmbeddedMonument("temple-parthenon");
	ASSERT_TRUE(d.present.roof);
	const MonumentPolygon &s = d.roof.sima.section;
	EXPECT_EQ(s.u.size(), 16u);
	EXPECT_EQ(s.h.size(), 16u);
	EXPECT_EQ(s.status, MonumentStatus::Measured);
	EXPECT_EQ(s.sources, std::vector<std::string>({"P"}));
	ASSERT_TRUE(d.roof.sima.projection.value);
	EXPECT_EQ(*d.roof.sima.projection.value, 1.0007);
	EXPECT_EQ(d.roof.sima.projection.status, MonumentStatus::Deduced);

	const GreekSimaSettings sima = MonumentSimaSettings(d);
	ASSERT_EQ(sima.section.size(), 16u);
	EXPECT_EQ(sima.section[1].u, 0.906);
	EXPECT_EQ(sima.section[1].z, 0.0);
	EXPECT_EQ(sima.section[8].u, 1.0007);
	EXPECT_EQ(sima.section[8].z, 0.4359);
	EXPECT_EQ(sima.section.back().u, 0.0);
	EXPECT_EQ(sima.section.back().z, 0.0531);
	EXPECT_EQ(sima.projection, 1.0007);

	const auto report = ReportMonumentParts(d);
	EXPECT_EQ(ReportOf(report, MonumentPart::Roof).state, MonumentPartState::Built);
	EXPECT_EQ(MonumentPartDependencies(MonumentPart::Roof),
	          (std::vector<MonumentPart>{MonumentPart::Krepis, MonumentPart::Peristyle, MonumentPart::Columns,
	                                     MonumentPart::Entablature, MonumentPart::Pediment}));
}

// P10-8 et P10-9 : l'Hephaisteion et Ares n'ont pas de bloc roof ; la partie Roof y est absente et n'est pas listee
// parmi les absentes.
TEST(TEST_cgarchi_classical_roof, an_absent_roof_is_not_listed_as_missing)
{
	for (const char *name : {"temple-hephaistos", "temple-ares"})
	{
		const MonumentData d = EmbeddedMonument(name);
		EXPECT_FALSE(d.present.roof) << name;
		EXPECT_EQ(ReportOf(ReportMonumentParts(d), MonumentPart::Roof).state, MonumentPartState::Absent) << name;
		EXPECT_EQ(MonumentPartExcludedBy(d, MonumentPart::Roof), nullptr) << name;
		EXPECT_EQ(cgarchi::GreekTempleMonumentWarning(name).find("couverture"), std::string::npos) << name;
	}
	EXPECT_EQ(cgarchi::GreekTempleMonumentWarning("temple-parthenon"), std::string());
	EXPECT_EQ(cgarchi::GreekTempleMonumentWarning("temple-hephaistos"), std::string());
}

// MO-P13 : cles consommees dans l'ordre du document ; le bloc roof demande le fronton.
TEST(TEST_cgarchi_classical_roof, the_roof_part_consumes_its_keys_and_requires_the_pediment)
{
	MonumentData d = EmbeddedMonument("temple-parthenon");
	EXPECT_TRUE(MissingMonumentKeys(d, MonumentPart::Roof).empty());
	MonumentData missing = d;
	missing.roof.sima.section.status = MonumentStatus::Missing;
	missing.roof.sima.projection.value.reset();
	missing.roof.sima.projection.status = MonumentStatus::Missing;
	EXPECT_EQ(MissingMonumentKeys(missing, MonumentPart::Roof),
	          (std::vector<std::string>{"roof.sima.section", "roof.sima.projection"}));
	EXPECT_EQ(ReportOf(ReportMonumentParts(missing), MonumentPart::Roof).state, MonumentPartState::Incomplete);

	json doc = ParthenonDocument();
	doc.erase("pediment");
	EXPECT_NE(RefusalOf(doc).find(std::string(kMonumentSchema) + " roof : requires block \"pediment\""), std::string::npos)
		<< RefusalOf(doc);
	json extra = ParthenonDocument();
	extra["roof"]["sima"]["extra"] = 1;
	EXPECT_NE(RefusalOf(extra).find("roof.sima.extra : unknown field"), std::string::npos) << RefusalOf(extra);
	json noSima = ParthenonDocument();
	noSima["roof"].erase("sima");
	EXPECT_NE(RefusalOf(noSima).find("roof"), std::string::npos);

	// Sans le fronton, la partie Roof est bloquee ; MonumentWithoutPart (Pediment) retire aussi roof (MO-P2).
	const MonumentData withoutPediment = MonumentWithoutPart(d, MonumentPart::Pediment);
	EXPECT_FALSE(withoutPediment.present.roof);
	MonumentData blocked = d;
	blocked.pediment.apexRise.value.reset();
	blocked.pediment.apexRise.status = MonumentStatus::Missing;
	const auto report = ReportMonumentParts(blocked);
	EXPECT_EQ(ReportOf(report, MonumentPart::Roof).state, MonumentPartState::Blocked);
	ASSERT_TRUE(ReportOf(report, MonumentPart::Roof).blockedBy);
	EXPECT_EQ(*ReportOf(report, MonumentPart::Roof).blockedBy, MonumentPart::Pediment);
}

// CG-23 : la hauteur de la section est controlee par pediment.sima a la demi-unite du README (0,0005 ft).
TEST(TEST_cgarchi_classical_roof, the_sima_height_is_checked_against_the_read_height)
{
	MonumentData d = EmbeddedMonument("temple-parthenon");
	EXPECT_NO_THROW(MonumentSimaSettings(d));
	MonumentData high = d;
	high.roof.sima.section.h[8] = 0.4361;
	high.roof.sima.section.h[9] = 0.4361;
	EXPECT_NE(ThrownBy([&] { MonumentSimaSettings(high); }).find("Monument : 'roof.sima.section' : hauteur"), std::string::npos);
	MonumentData near = d;
	near.roof.sima.section.h[8] = 0.436;
	near.roof.sima.section.h[9] = 0.436;
	EXPECT_EQ(ThrownBy([&] { MonumentSimaSettings(near); }), std::string());
	// Cote en pieds et pouces : demi-unite du troisieme chiffre decimal des pouces, 0,0005 in = 1,27e-5 m.
	MonumentData footInch = d;
	footInch.pediment.sima.unit = MonumentUnit::FootInch;
	footInch.pediment.sima.value = 1.0;
	footInch.pediment.sima.inches = 5.161;   // 0,4358894 m, a 1,06e-5 de 0,4359
	EXPECT_EQ(ThrownBy([&] { MonumentSimaSettings(footInch); }), std::string());
	footInch.pediment.sima.inches = 5.16;    // 0,435864 m, a 3,6e-5
	EXPECT_NE(ThrownBy([&] { MonumentSimaSettings(footInch); }).find("Monument : 'roof.sima.section' : hauteur"),
	          std::string::npos);
	MonumentData noRoof = d;
	noRoof.present.roof = false;
	EXPECT_EQ(ThrownBy([&] { MonumentSimaSettings(noRoof); }), "Monument : 'roof' : bloc absent du document");
}

// PE7 : refus nommes de la section et de la saillie.
TEST(TEST_cgarchi_classical_roof, a_wrong_sima_is_refused_by_name)
{
	EXPECT_EQ(SimaRefusal([](GreekSimaSettings &) {}), std::string());
	const std::string s = "Sima : 'roof.sima.section' ";
	auto has = [](const std::string &message, const std::string &part) { return message.find(part) != std::string::npos; };
	EXPECT_TRUE(has(SimaRefusal([](GreekSimaSettings &v) { v.section.resize(2); }), s + "compte 2 sommet(s)"));
	EXPECT_TRUE(has(SimaRefusal([](GreekSimaSettings &v) { v.section[3].u = std::nan(""); }), "'roof.sima.section[3]' n'est pas fini"));
	EXPECT_TRUE(has(SimaRefusal([](GreekSimaSettings &v) { v.section[0].z = 0.01; }), s + "doit commencer en (0, 0)"));
	EXPECT_TRUE(has(SimaRefusal([](GreekSimaSettings &v) { v.section[1].z = 0.001; }), s + "doit avoir un second sommet"));
	EXPECT_TRUE(has(SimaRefusal([](GreekSimaSettings &v) { v.section.back().u = 0.01; }), s + "doit finir en (0, h)"));
	EXPECT_TRUE(has(SimaRefusal([](GreekSimaSettings &v) { v.section[5].z = 0.0; }), s + "a un sommet 5"));
	EXPECT_TRUE(has(SimaRefusal([](GreekSimaSettings &v) { v.section[5].u = 0.0; }), s + "a un sommet 5"));
	EXPECT_TRUE(has(SimaRefusal([](GreekSimaSettings &v) { v.section[3] = v.section[2]; }), s + "a deux sommets consecutifs egaux"));
	EXPECT_TRUE(has(SimaRefusal([](GreekSimaSettings &v) { std::swap(v.section[4], v.section[11]); }), s + "n'est pas un polygone simple"));
	// Pas de refus du sens indirect : un polygone simple qui tient les regles precedentes (lit de (0, 0) vers u > 0,
	// dos de (0, h) a (0, 0), autres sommets dans u > 0, h > 0) est de sens direct ; la section parcourue a l'envers
	// est refusee par la regle du second sommet.
	EXPECT_TRUE(has(SimaRefusal([](GreekSimaSettings &v) { std::reverse(v.section.begin() + 1, v.section.end()); }),
	                s + "doit avoir un second sommet"));
	EXPECT_TRUE(has(SimaRefusal([](GreekSimaSettings &v) {
		            for (RingSectionPoint &q : v.section)
			            if (q.u > 0.0)
				            q.u += 0.001;
		            v.projection += 0.001;
	            }),
	                s + "met l'avant du lit au-dela du dessus plat de la corniche rampante"));
	EXPECT_TRUE(has(SimaRefusal([](GreekSimaSettings &v) { v.projection = 1.0; }), "Sima : 'roof.sima.projection' doit etre fini et egal"));
	EXPECT_TRUE(has(SimaRefusal([](GreekSimaSettings &v) { v.projection = std::nan(""); }), "Sima : 'roof.sima.projection'"));

	// Dessus de la corniche rampante non plat (avant-dernier sommet de la section rampante sous h = T) : aucune avance
	// du lit n'est admise.
	{
		ParthenonPediment q = PedimentOfParthenon();
		q.pediment.rakingSection[q.pediment.rakingSection.size() - 2].z -= 0.01;
		EXPECT_TRUE(has(ThrownBy([&] { ValidateGreekSimaSettings(q.sima, q.pediment, q.entablature); }),
		                s + "met l'avant du lit au-dela du dessus plat de la corniche rampante (u 0.000000"));
	}

	// Sommet de h > 0 arrondi en float sur le plan du lit : refus a la construction, pas a la validation.
	{
		ParthenonPediment q = PedimentOfParthenon();
		q.sima.section[5].z = 1e-9;
		EXPECT_EQ(ThrownBy([&] { ValidateGreekSimaSettings(q.sima, q.pediment, q.entablature); }), std::string());
		EXPECT_EQ(ThrownBy([&] {
			          BuildGreekSimaPieceMeshes(q.sima, q.pediment, q.entablature, q.layout.peristyle, q.layout.entablatureFoot);
		          }).rfind("Sima : 'roof.sima.section[5]' met un sommet de h > 0 sur le plan du lit", 0),
		          0u);
	}

	// Deux sommets voisins distincts en double, confondus en float : refus a la construction, pas a la validation.
	ParthenonPediment p = PedimentOfParthenon();
	p.sima.section[3] = {p.sima.section[2].u + 1e-9, p.sima.section[2].z + 1e-9};
	EXPECT_EQ(ThrownBy([&] { ValidateGreekSimaSettings(p.sima, p.pediment, p.entablature); }), std::string());
	EXPECT_EQ(ThrownBy([&] {
		          BuildGreekSimaPieceMeshes(p.sima, p.pediment, p.entablature, p.layout.peristyle, p.layout.entablatureFoot);
	          }).rfind("Sima : sommets confondus en float", 0),
	          0u);
}

// CG-23 : la sima demande un fronton et refuse le raffinement.
TEST(TEST_cgarchi_classical_roof, the_temple_refuses_a_sima_without_pediment_or_with_refinement)
{
	const MonumentData d = EmbeddedMonument("temple-parthenon");
	TempleSettings t = MonumentTempleSettings(d);
	t.sima = MonumentSimaSettings(d);
	EXPECT_EQ(ThrownBy([&] { LayoutTemple(t); }), std::string());
	TempleSettings noPediment = t;
	noPediment.pediment.reset();
	EXPECT_NE(ThrownBy([&] { LayoutTemple(noPediment); }).find("'sima' demande un fronton"), std::string::npos);
	TempleSettings refined = t;
	refined.refinement = MonumentRefinementSettings(d);
	EXPECT_NE(ThrownBy([&] { LayoutTemple(refined); }).find("'sima' et 'refinement' ne se combinent pas"), std::string::npos);
	TempleSettings wrong = t;
	wrong.sima->projection = 1.0;
	EXPECT_NE(ThrownBy([&] { LayoutTemple(wrong); }).find("Sima : 'roof.sima.projection'"), std::string::npos);
}

// Lambda de la sima : comptes, fermeture, bout dans le plan x = +-xTop, lit et dos partages au bit pres avec le haut
// de la corniche rampante, haut au faite. Les simas precedent la couverture des pans.
TEST(TEST_cgarchi_classical_roof, the_parthenon_builds_its_two_simas_before_its_roof_tiles)
{
	const MonumentData d = EmbeddedMonument("temple-parthenon");
	MonumentBuild b = BuildMonumentMesh(d);
	ASSERT_TRUE(b.mesh);
	// Comptes du lot P10b (sans tiles ni eaves) plus ceux de la couverture, 2 couches et rowCount - 1 couvre-joints,
	// et de l'egout, 2 bandes et 126 antefixes.
	const unsigned covers = static_cast<unsigned>(MonumentRoofTileSettings(d)->rowCount - 1);
	const unsigned antefixes = AntefixCount(*MonumentRoofTileSettings(d));
	EXPECT_EQ(antefixes, 126u);
	EXPECT_EQ(b.mesh->GetNVertices(), 1444614u + 2u * 8u + covers * 9u + 2u * 10u + antefixes * 8u);
	EXPECT_EQ(b.mesh->GetNFaces(), 2870664u + 2u * 12u + covers * 14u + 2u * 16u + antefixes * 12u);
	ASSERT_EQ(b.parts.size(), 639u + 2u + covers + 2u + antefixes);
	EXPECT_EQ(ReportOf(b.report, MonumentPart::Roof).state, MonumentPartState::Built);
	const TempleMeshPart &front = b.parts[637], &back = b.parts[638];
	EXPECT_EQ(front.address.element, TempleElement::Sima);
	EXPECT_EQ(front.address.side, PeristyleSide::Front);
	EXPECT_EQ(back.address.element, TempleElement::Sima);
	EXPECT_EQ(back.address.side, PeristyleSide::Back);
	std::size_t simas = 0;
	for (const TempleMeshPart &p : b.parts)
		simas += p.address.element == TempleElement::Sima ? 1u : 0u;
	EXPECT_EQ(simas, 2u);

	for (const TempleMeshPart *p : {&front, &back})
	{
		EXPECT_EQ(p->vertexCount, 48u);
		EXPECT_EQ(p->faceCount, 92u);
		const Mesh piece = PieceOf(*b.mesh, *p);
		MeshValidationOptions options;
		options.expectedComponents = 1u;
		const MeshValidationReport r = ValidateMesh(piece, options);
		EXPECT_TRUE(r.IsValid());
		EXPECT_GT(r.signedVolume, 0.0);
	}

	// Repere : les cotes du fronton, par les fonctions du depot.
	const ParthenonPediment pp = PedimentOfParthenon();
	const std::vector<std::unique_ptr<Mesh>> raking =
		BuildGreekPedimentPieceMeshes(pp.pediment, pp.entablature, pp.layout.peristyle, pp.layout.entablatureFoot);
	const double s = std::hypot(pp.pediment.rakingRun, 1.0) / pp.pediment.rakingRun;
	const std::vector<float> &rv = raking[0]->GetVertices();
	const std::size_t n = pp.pediment.rakingSection.size();
	// Lambda de la corniche Front : faite 0 .. n - 1 ; haut du dos (T) et avant du dessus (T - 1).
	const std::array<float, 3> ridgeBack {rv[3 * (n - 1)], rv[3 * (n - 1) + 1], rv[3 * (n - 1) + 2]};
	const std::array<float, 3> ridgeFront {rv[3 * (n - 2)], rv[3 * (n - 2) + 1], rv[3 * (n - 2) + 2]};
	const std::array<float, 3> footBack {rv[3 * (2 * n - 1)], rv[3 * (2 * n - 1) + 1], rv[3 * (2 * n - 1) + 2]};
	const std::vector<std::array<float, 3>> sf = PointsOf(*b.mesh, front);
	// Sima Front : faite 0 .. 15, bout droit 16 .. 31 ; sommets 0 et 1 du lit.
	EXPECT_EQ(sf[0], ridgeBack);
	EXPECT_EQ(sf[1], ridgeFront);
	EXPECT_EQ(sf[16], footBack);
	const float xTop = footBack[0];
	const float zBase = footBack[2];
	for (std::size_t k = 16; k < 32; ++k)
		EXPECT_EQ(sf[k][0], xTop) << k;
	for (std::size_t k = 32; k < 48; ++k)
		EXPECT_EQ(sf[k][0], -xTop) << k;
	EXPECT_EQ(sf[17][2], zBase);
	EXPECT_NEAR(xTop, 15.9461405, 1e-5);
	// Cotes du plan 4 (section 26) depuis le dessus du stylobate.
	const double z0 = pp.layout.krepis.stylobateTop;
	EXPECT_NEAR(zBase - z0, 13.730021, 1e-5);
	// Haut au faite : ridge[T] + 0,4359 s (plan 4, section 26.14 : 18,032055) ; [P] 18,022 a 1,1 cm.
	EXPECT_NEAR(sf[8][2], static_cast<double>(ridgeBack[2]) + 0.4359 * s, 1e-5);
	EXPECT_NEAR(sf[8][2] - z0, 18.032055, 1e-5);
	EXPECT_NEAR(sf[8][1], -(pp.layout.peristyle.halfDepth + pp.pediment.tympanumFace + 1.0007), 1e-5);
}

// P10-10 et critere R3 : sans la partie Roof, le Parthenon et son exterieur sont des prefixes, sommets et faces, du
// Parthenon et de l'exterieur avec sima et couverture des pans, et ont les comptes du lot P9d. L'egalite au bit pres avec P9d est mesuree sur
// les GLB : avec CG_P10B_GLB=<prefixe>, les deux sont ecrits comme par opus (<prefixe>_parthenon.glb,
// <prefixe>_exterieur.glb), a comparer a a92a22ff... et 5ffd8e66....
TEST(TEST_cgarchi_classical_roof, without_the_roof_part_the_parthenon_is_a_prefix_of_the_parthenon)
{
	const MonumentData whole = EmbeddedMonument("temple-parthenon");
	const MonumentData d = MonumentWithoutPart(whole, MonumentPart::Roof);
	EXPECT_FALSE(d.present.roof);
	EXPECT_TRUE(d.present.pediment);
	MonumentBuild b = BuildMonumentMesh(d);
	EXPECT_EQ(b.mesh->GetNVertices(), 1444518u);
	EXPECT_EQ(b.mesh->GetNFaces(), 2870480u);
	EXPECT_EQ(b.parts.size(), 637u);
	EXPECT_EQ(ReportOf(b.report, MonumentPart::Roof).state, MonumentPartState::Absent);
	MonumentBuild e = BuildMonumentMesh(MonumentWithoutPart(MonumentExterior(whole), MonumentPart::Roof));
	MonumentBuild ew = BuildMonumentMesh(MonumentExterior(whole));
	// Deux simas de 3n sommets et 6n - 4 faces (n = 16), deux couches, rowCount - 1 couvre-joints, deux bandes
	// d'egout et les antefixes.
	const unsigned covers = static_cast<unsigned>(MonumentRoofTileSettings(whole)->rowCount - 1);
	const unsigned antefixes = AntefixCount(*MonumentRoofTileSettings(whole));
	const unsigned roofVertices = 2u * 48u + 2u * 8u + covers * 9u + 2u * 10u + antefixes * 8u;
	const unsigned roofFaces = 2u * 92u + 2u * 12u + covers * 14u + 2u * 16u + antefixes * 12u;
	EXPECT_EQ(ew.mesh->GetNVertices(), e.mesh->GetNVertices() + roofVertices);
	EXPECT_EQ(ew.mesh->GetNFaces(), e.mesh->GetNFaces() + roofFaces);
	// Prefixe : les sommets et les faces de la couverture viennent en dernier.
	auto isPrefix = [](const Mesh &part, const Mesh &all) {
		const std::vector<float> &c = part.GetVertices(), &a = all.GetVertices();
		if (!(c.size() <= a.size() && std::equal(c.begin(), c.end(), a.begin())))
			return false;
		for (unsigned f = 0; f < part.GetNFaces(); ++f)
			for (unsigned j = 0; j < 3; ++j)
				if (part.GetFaceVertex(f, j) != all.GetFaceVertex(f, j))
					return false;
		return part.GetNFaces() <= all.GetNFaces();
	};
	EXPECT_TRUE(isPrefix(*e.mesh, *ew.mesh));
	{
		const MonumentBuild w = BuildMonumentMesh(whole);
		EXPECT_EQ(w.mesh->GetNVertices(), b.mesh->GetNVertices() + roofVertices);
		EXPECT_EQ(w.mesh->GetNFaces(), b.mesh->GetNFaces() + roofFaces);
		EXPECT_TRUE(isPrefix(*b.mesh, *w.mesh));
	}
	if (const char *prefix = std::getenv("CG_P10B_GLB"))
	{
		b.mesh->scale(1000.0f);
		e.mesh->scale(1000.0f);
		EXPECT_EQ(MeshIO::export_glb(BuildCreaseSplitMesh(*b.mesh, kDefaultCreaseAngleDeg), (std::string(prefix) + "_parthenon.glb").c_str()), 0);
		EXPECT_EQ(MeshIO::export_glb(BuildCreaseSplitMesh(*e.mesh, kDefaultCreaseAngleDeg), (std::string(prefix) + "_exterieur.glb").c_str()), 0);
	}
}

namespace {

// Sous-assemblage anneau, corniches rampantes, comble et simas, puis le meme sans les simas : recouvrements par paire
// d'etiquettes, aretes non manifold et, parmi elles, celles dont les deux bouts sont des sommets du lit de la sima
// (sections 0 et 1, au faite et aux deux bouts).
enum SimaLabel { Ring, Raking, Comble, Sima };

struct SimaContacts
{
	std::map<std::pair<int, int>, std::size_t> before, after;   // recouvrements par paire d'etiquettes
	MeshValidationReport r0, r1;                                 // sans, avec les simas
	std::size_t bedEdges0 = 0, bedEdges1 = 0;                    // aretes non manifold sur le lit
	// Aretes non manifold sur le lit, par sorte : "dos" (ligne u = 0, du faite a un bout), "avant" (ligne de l'avant
	// du lit), "faite" (sommets 0 et 1 au faite), "bout" (sommets 0 et 1 d'un bout).
	std::map<std::string, std::size_t> kinds0, kinds1;
};

SimaContacts ClassifySimaContacts (const MonumentBuild &b)
{
	std::vector<std::pair<const TempleMeshPart *, SimaLabel>> chosen;
	for (const TempleMeshPart &p : b.parts)
	{
		if (p.address.element == TempleElement::Entablature)
			chosen.push_back({&p, Ring});
		else if (p.address.element == TempleElement::RakingCornice)
			chosen.push_back({&p, Raking});
		else if (p.address.element == TempleElement::Roof)
			chosen.push_back({&p, Comble});
		else if (p.address.element == TempleElement::Sima)
			chosen.push_back({&p, Sima});
	}
	std::map<std::array<float, 3>, std::pair<std::size_t, std::size_t>> bed;   // position -> (anneau, sommet 0 ou 1)
	for (const auto &[p, label] : chosen)
		if (label == Sima)
		{
			const std::size_t n = p->vertexCount / 3;
			const std::vector<std::array<float, 3>> pts = PointsOf(*b.mesh, *p);
			for (std::size_t ring = 0; ring < 3; ++ring)
				for (std::size_t k : {std::size_t(0), std::size_t(1)})
					bed[pts[ring * n + k]] = {ring, k};
		}
	auto kindOf = [](const std::pair<std::size_t, std::size_t> &a, const std::pair<std::size_t, std::size_t> &b) {
		if (a.second == b.second)
			return std::string(a.second == 0 ? "dos" : "avant");
		return std::string(a.first == 0 ? "faite" : "bout");
	};
	auto run = [&](bool withSima, std::map<std::pair<int, int>, std::size_t> &pairs, std::size_t &bedEdges,
	               std::map<std::string, std::size_t> &kinds) {
		std::vector<float> vertices;
		std::vector<unsigned> faces;
		std::vector<SimaLabel> faceLabel;
		for (const auto &[p, label] : chosen)
		{
			if (label == Sima && !withSima)
				continue;
			const unsigned base = static_cast<unsigned>(vertices.size() / 3);
			for (const std::array<float, 3> &q : PointsOf(*b.mesh, *p))
				vertices.insert(vertices.end(), q.begin(), q.end());
			for (unsigned f = p->firstFace; f < p->firstFace + p->faceCount; ++f)
			{
				for (unsigned j = 0; j < 3; ++j)
					faces.push_back(static_cast<unsigned>(b.mesh->GetFaceVertex(f, j)) - p->firstVertex + base);
				faceLabel.push_back(label);
			}
		}
		Mesh m;
		m.SetVertices(static_cast<unsigned>(vertices.size() / 3), vertices.data());
		m.SetFaces(static_cast<unsigned>(faces.size() / 3), 3, faces.data());
		MeshValidationOptions options;
		options.maxRecordsPerKind = 1000000;
		options.maxSelfIntersectionPairs = 400000000;
		MeshValidationReport r = ValidateMesh(m, options);
		auto at = [&](unsigned v) { return std::array<float, 3>{vertices[3 * v], vertices[3 * v + 1], vertices[3 * v + 2]}; };
		for (const MeshDefectRecord &rec : r.records)
		{
			if (rec.kind == MeshDefect::SelfIntersection)
				++pairs[std::minmax(static_cast<int>(faceLabel[rec.faces[0]]), static_cast<int>(faceLabel[rec.faces[1]]))];
			else if (rec.kind == MeshDefect::NonManifoldEdge)
			{
				const auto i = bed.find(at(rec.vertices[0])), j = bed.find(at(rec.vertices[1]));
				if (i != bed.end() && j != bed.end())
				{
					++bedEdges;
					++kinds[kindOf(i->second, j->second)];
				}
			}
		}
		return r;
	};
	SimaContacts c;
	c.r0 = run(false, c.before, c.bedEdges0, c.kinds0);
	c.r1 = run(true, c.after, c.bedEdges1, c.kinds1);
	for (const auto &[kind, count] : c.kinds1)
		std::printf("aretes non manifold du lit, %s : %zu (avant %zu)\n", kind.c_str(), count,
		            c.kinds0.count(kind) ? c.kinds0.at(kind) : 0u);
	for (const auto &[pair, count] : c.after)
		std::printf("recouvrements %d-%d : %zu (avant %zu)\n", pair.first, pair.second, count,
		            c.before.count(pair) ? c.before.at(pair) : 0u);
	std::printf("aretes non manifold %zu -> %zu (sur le lit %zu -> %zu) ; sommets %zu -> %zu ; bords %zu -> %zu\n",
	            c.r0.Count(MeshDefect::NonManifoldEdge), c.r1.Count(MeshDefect::NonManifoldEdge), c.bedEdges0, c.bedEdges1,
	            c.r0.Count(MeshDefect::NonManifoldVertex), c.r1.Count(MeshDefect::NonManifoldVertex),
	            c.r0.Count(MeshDefect::BoundaryEdge), c.r1.Count(MeshDefect::BoundaryEdge));
	return c;
}

std::size_t PairsOf (const std::map<std::pair<int, int>, std::size_t> &pairs, SimaLabel a, SimaLabel b)
{
	const auto it = pairs.find(std::minmax(static_cast<int>(a), static_cast<int>(b)));
	return it == pairs.end() ? 0u : it->second;
}

// Recouvrements sans sima inchanges ; aucun entre simas, ni avec l'anneau ou le comble ; bords et sommets non
// manifold inchanges.
void ExpectOnlyListedSimaContacts (const SimaContacts &c)
{
	ASSERT_FALSE(c.r1.selfIntersectionTruncated);
	for (const auto &[pair, count] : c.after)
		if (pair.second != Sima)
			EXPECT_EQ(count, c.before.count(pair) ? c.before.at(pair) : 0u) << pair.first << " " << pair.second;
	EXPECT_EQ(PairsOf(c.after, Sima, Sima), 0u);
	EXPECT_EQ(PairsOf(c.after, Ring, Sima), 0u);
	EXPECT_EQ(PairsOf(c.after, Comble, Sima), 0u);
	EXPECT_EQ(c.r1.Count(MeshDefect::BoundaryEdge), c.r0.Count(MeshDefect::BoundaryEdge));
	EXPECT_EQ(c.r1.Count(MeshDefect::NonManifoldVertex), c.r0.Count(MeshDefect::NonManifoldVertex));
}

} // namespace

namespace {

// Plan d'essai : l'Hephaisteion, porteur d'une sima dyadique de 5 sommets, haut 0,25, lit jusqu'a `front`.
MonumentBuild HephaistosWithSima (double front)
{
	MonumentData d = EmbeddedMonument("temple-hephaistos");
	d.present.roof = true;
	d.roof.sima.section.u = {0.0, front, front, 0.25, 0.0};
	d.roof.sima.section.h = {0.0, 0.0, 0.125, 0.25, 0.25};
	d.roof.sima.section.status = MonumentStatus::Measured;
	d.roof.sima.section.sources = {"S"};
	d.roof.sima.projection.value = front;
	d.roof.sima.projection.status = MonumentStatus::Measured;
	d.roof.sima.projection.sources = {"S"};
	MonumentBuild b = BuildMonumentMesh(d);
	EXPECT_EQ(ReportOf(b.report, MonumentPart::Roof).state, MonumentPartState::Built);
	EXPECT_EQ(b.parts.back().address.element, TempleElement::Sima);
	EXPECT_EQ(b.parts.back().vertexCount, 15u);
	EXPECT_EQ(b.parts.back().faceCount, 26u);
	return b;
}

// Avant du dessus plat de la corniche rampante de l'Hephaisteion, en metres, par la conversion du depot.
double HephaistosTopFront ()
{
	const std::vector<RingSectionPoint> &r = MonumentPedimentSettings(EmbeddedMonument("temple-hephaistos")).rakingSection;
	return r[r.size() - 2].u;
}

} // namespace

// Plan d'essai, lit a l'avant du dessus de la corniche (meme double que l'avant-dernier sommet de la section rampante,
// topologie du Parthenon). C46 : 16 recouvrements. Aretes non manifold 4 -> 14, toutes entre sommets du lit : par
// facade, les 2 lignes d'avant du lit, les 2 aretes basses des bouts (aussi aretes de pied de la corniche, C48) et
// l'arete de faite ; les 4 de la ligne u = 0 du dos (C47) l'etaient deja.
TEST(TEST_cgarchi_classical_roof, the_test_plan_sima_touches_only_through_its_listed_contacts)
{
	const double front = HephaistosTopFront();
	EXPECT_NEAR(front, 0.52959, 1e-12);
	const SimaContacts c = ClassifySimaContacts(HephaistosWithSima(front));
	ExpectOnlyListedSimaContacts(c);
	EXPECT_EQ(PairsOf(c.after, Raking, Sima), 16u);
	EXPECT_EQ(c.r0.Count(MeshDefect::NonManifoldEdge), 4u);
	EXPECT_EQ(c.r1.Count(MeshDefect::NonManifoldEdge), 14u);
	EXPECT_EQ(c.bedEdges0, 4u);
	EXPECT_EQ(c.bedEdges1, 14u);
	EXPECT_EQ(c.kinds0, (std::map<std::string, std::size_t>{{"dos", 4u}}));
	EXPECT_EQ(c.kinds1, (std::map<std::string, std::size_t>{{"avant", 4u}, {"bout", 4u}, {"dos", 4u}, {"faite", 2u}}));
}

// Plan d'essai, lit en retrait de l'avant du dessus (0,5 < 0,52959) : aucune arete du lit n'est une arete de la
// corniche ; recouvrements C46 seuls, aucune arete non manifold nouvelle.
TEST(TEST_cgarchi_classical_roof, the_test_plan_sima_with_a_set_back_bed_adds_no_non_manifold_edge)
{
	const SimaContacts c = ClassifySimaContacts(HephaistosWithSima(0.5));
	ExpectOnlyListedSimaContacts(c);
	EXPECT_EQ(PairsOf(c.after, Raking, Sima), 16u);
	EXPECT_EQ(c.r0.Count(MeshDefect::NonManifoldEdge), 4u);
	EXPECT_EQ(c.r1.Count(MeshDefect::NonManifoldEdge), 4u);
	EXPECT_EQ(c.kinds1, (std::map<std::string, std::size_t>{{"dos", 4u}}));
}

// Contacts C46 a C48 (plan 4, section 26.6) au Parthenon, meme classement. C46 : 16 recouvrements. Avant du lit a
// l'avant du dessus de la corniche (0,906) : 10 aretes non manifold nouvelles, classees comme au plan d'essai ; les 4
// de la ligne u = 0 (C47) l'etaient deja.
TEST(TEST_cgarchi_classical_roof, the_only_overlaps_of_the_sima_are_its_listed_contacts)
{
	const SimaContacts c = ClassifySimaContacts(BuildMonumentMesh(EmbeddedMonument("temple-parthenon")));
	ExpectOnlyListedSimaContacts(c);
	EXPECT_EQ(PairsOf(c.after, Raking, Sima), 16u);
	EXPECT_EQ(c.r0.Count(MeshDefect::NonManifoldEdge), 6u);
	EXPECT_EQ(c.r1.Count(MeshDefect::NonManifoldEdge), 16u);
	EXPECT_EQ(c.bedEdges0, 4u);
	EXPECT_EQ(c.bedEdges1, 14u);
	EXPECT_EQ(c.kinds1, (std::map<std::string, std::size_t>{{"avant", 4u}, {"bout", 4u}, {"dos", 4u}, {"faite", 2u}}));
}

// ===========================================================================
//  Couverture des pans (lot P10c)
// ===========================================================================

namespace {

std::string TileRefusal (const std::function<void (GreekRoofTileSettings &)> &edit)
{
	const MonumentData d = EmbeddedMonument("temple-parthenon");
	ParthenonPediment p = PedimentOfParthenon();
	std::optional<GreekRoofTileSettings> tiles = MonumentRoofTileSettings(d);
	edit(*tiles);
	return ThrownBy([&] { ValidateGreekRoofTileSettings(*tiles, p.pediment, p.entablature, p.layout.peristyle); });
}

std::string TileBuildRefusal (const std::function<void (GreekRoofTileSettings &)> &edit)
{
	const MonumentData d = EmbeddedMonument("temple-parthenon");
	ParthenonPediment p = PedimentOfParthenon();
	std::optional<GreekRoofTileSettings> tiles = MonumentRoofTileSettings(d);
	edit(*tiles);
	return ThrownBy([&] {
		BuildGreekRoofTilePieceMeshes(*tiles, p.pediment, p.entablature, p.layout.peristyle, p.layout.entablatureFoot);
	});
}

// Pas des rangs de tuiles du Parthenon : 2 intervalles d'antefixes (flankSpacing / 4) pour 3 rangs.
double ParthenonTilePitch ()
{
	const ParthenonPediment p = PedimentOfParthenon();
	return 2.0 * (p.layout.peristyle.flankSpacing / 4.0) / 3.0;
}

} // namespace

// MO-P14 : l'objet tiles du README, cle par cle ; la conversion recopie les valeurs en metres et les comptes.
TEST(TEST_cgarchi_classical_roof, the_parthenon_documents_its_roof_tiles)
{
	const MonumentData d = EmbeddedMonument("temple-parthenon");
	ASSERT_TRUE(d.roof.tiles);
	const MonumentRoofTiles &v = *d.roof.tiles;
	EXPECT_EQ(*v.tileThickness.value, 0.03);
	EXPECT_EQ(v.tileThickness.status, MonumentStatus::Read);
	EXPECT_EQ(v.tileThickness.sources, std::vector<std::string>({"Or"}));
	EXPECT_EQ(*v.rowCount.value, 96.0);
	EXPECT_EQ(*v.tileRows.value, 3.0);
	EXPECT_EQ(v.tileRows.sources, std::vector<std::string>({"P"}));
	EXPECT_EQ(*v.antefixIntervals.value, 2.0);
	EXPECT_EQ(v.antefixIntervals.sources, std::vector<std::string>({"P"}));
	EXPECT_EQ(*v.coverWidth.value, 0.243);
	EXPECT_EQ(*v.coverHeight.value, 0.116);
	EXPECT_EQ(*v.wideCoverWidth.value, 0.355);
	EXPECT_EQ(*v.wideCoverHeight.value, 0.136);
	EXPECT_EQ(*v.wideCoverEvery.value, 3.0);

	const std::optional<GreekRoofTileSettings> s = MonumentRoofTileSettings(d);
	ASSERT_TRUE(s);
	EXPECT_EQ(s->tileThickness, 0.03);
	EXPECT_EQ(s->rowCount, 96);
	EXPECT_EQ(s->tileRows, 3);
	EXPECT_EQ(s->antefixIntervals, 2);
	EXPECT_EQ(s->coverWidth, 0.243);
	EXPECT_EQ(s->coverHeight, 0.116);
	EXPECT_EQ(s->wideCoverWidth, 0.355);
	EXPECT_EQ(s->wideCoverHeight, 0.136);
	EXPECT_EQ(s->wideCoverEvery, 3);

	// Calepinage (plan 4, section 26.3) : pas 0,71542 ; reste 0,1152 en tout (0,115 au README), 0,0576 par bout.
	const ParthenonPediment p = PedimentOfParthenon();
	const double pitch = ParthenonTilePitch();
	EXPECT_NEAR(pitch, 0.715416, 1e-6);
	const double yT = p.layout.peristyle.halfDepth + p.pediment.tympanumFace;
	EXPECT_NEAR(2.0 * yT - 96.0 * pitch, 0.1152144, 1e-6);
}

// MO-P14 : objet facultatif ; ses cles consommees dans l'ordre du document, apres celles de la sima ; cle inconnue
// refusee ; sans lui, aucun reglage et le Parthenon du lot P10b.
TEST(TEST_cgarchi_classical_roof, the_roof_tiles_are_optional_and_consume_their_keys)
{
	const MonumentData d = EmbeddedMonument("temple-parthenon");
	MonumentData missing = d;
	missing.roof.tiles->rowCount.value.reset();
	missing.roof.tiles->rowCount.status = MonumentStatus::Missing;
	missing.roof.tiles->wideCoverEvery.value.reset();
	missing.roof.tiles->wideCoverEvery.status = MonumentStatus::Missing;
	missing.roof.sima.projection.value.reset();
	missing.roof.sima.projection.status = MonumentStatus::Missing;
	EXPECT_EQ(MissingMonumentKeys(missing, MonumentPart::Roof),
	          (std::vector<std::string>{"roof.sima.projection", "roof.tiles.rowCount", "roof.tiles.wideCoverEvery"}));
	EXPECT_EQ(ReportOf(ReportMonumentParts(missing), MonumentPart::Roof).state, MonumentPartState::Incomplete);

	json extra = ParthenonDocument();
	extra["roof"]["tiles"]["extra"] = 1;
	EXPECT_NE(RefusalOf(extra).find("roof.tiles.extra : unknown field"), std::string::npos) << RefusalOf(extra);
	json lacking = ParthenonDocument();
	lacking["roof"]["tiles"].erase("coverHeight");
	EXPECT_NE(RefusalOf(lacking).find("roof.tiles.coverHeight"), std::string::npos) << RefusalOf(lacking);
	json fraction = ParthenonDocument();
	fraction["roof"]["tiles"]["rowCount"]["value"] = 96.5;
	EXPECT_NE(RefusalOf(fraction).find("roof.tiles.rowCount"), std::string::npos) << RefusalOf(fraction);

	json noTiles = ParthenonDocument();
	noTiles["roof"].erase("tiles");
	EXPECT_EQ(RefusalOf(noTiles), "monument/v25 roof.eaves : requires object \"roof.tiles\"");
	noTiles["roof"].erase("eaves");
	EXPECT_EQ(RefusalOf(noTiles), std::string());
	const MonumentData without = ParseMonument(noTiles.dump());
	EXPECT_FALSE(without.roof.tiles);
	EXPECT_FALSE(MonumentRoofTileSettings(without));
	EXPECT_TRUE(MissingMonumentKeys(without, MonumentPart::Roof).empty());

	MonumentData noRoof = d;
	noRoof.present.roof = false;
	EXPECT_EQ(ThrownBy([&] { MonumentRoofTileSettings(noRoof); }), "Monument : 'roof' : bloc absent du document");
	MonumentData badCount = d;
	badCount.roof.tiles->tileRows.value = 0.0;
	EXPECT_EQ(ThrownBy([&] { MonumentRoofTileSettings(badCount); }), "Monument : 'roof.tiles.tileRows' n'est pas un compte");
}

// CG-24 : refus nommes, dans l'ordre de l'en-tete.
TEST(TEST_cgarchi_classical_roof, a_wrong_roof_tile_setting_is_refused_by_name)
{
	EXPECT_EQ(TileRefusal([](GreekRoofTileSettings &) {}), std::string());
	auto has = [](const std::string &message, const std::string &part) { return message.rfind(part, 0) == 0; };
	const std::string c = "Couverture : 'roof.tiles.";
	EXPECT_TRUE(has(TileRefusal([](GreekRoofTileSettings &v) { v.tileThickness = 0.0; }), c + "tileThickness' doit etre fini"));
	EXPECT_TRUE(has(TileRefusal([](GreekRoofTileSettings &v) { v.tileThickness = std::nan(""); }), c + "tileThickness'"));
	EXPECT_TRUE(has(TileRefusal([](GreekRoofTileSettings &v) { v.rowCount = 95; }), c + "rowCount' doit etre un entier pair"));
	EXPECT_TRUE(has(TileRefusal([](GreekRoofTileSettings &v) { v.rowCount = 0; }), c + "rowCount' doit etre un entier pair"));
	EXPECT_TRUE(has(TileRefusal([](GreekRoofTileSettings &v) { v.rowCount = kRoofTileMaxCount + 2; }), c + "rowCount'"));
	EXPECT_TRUE(has(TileRefusal([](GreekRoofTileSettings &v) { v.tileRows = 0; }), c + "tileRows'"));
	EXPECT_TRUE(has(TileRefusal([](GreekRoofTileSettings &v) { v.antefixIntervals = kRoofTileMaxCount + 1; }), c + "antefixIntervals'"));
	EXPECT_TRUE(has(TileRefusal([](GreekRoofTileSettings &v) { v.coverWidth = -0.1; }), c + "coverWidth' doit etre fini"));
	EXPECT_TRUE(has(TileRefusal([](GreekRoofTileSettings &v) { v.coverHeight = INFINITY; }), c + "coverHeight' doit etre fini"));
	EXPECT_TRUE(has(TileRefusal([](GreekRoofTileSettings &v) { v.wideCoverWidth = 0.0; }), c + "wideCoverWidth' doit etre fini"));
	EXPECT_TRUE(has(TileRefusal([](GreekRoofTileSettings &v) { v.wideCoverHeight = 0.0; }), c + "wideCoverHeight' doit etre fini"));
	EXPECT_TRUE(has(TileRefusal([](GreekRoofTileSettings &v) { v.wideCoverEvery = 0; }), c + "wideCoverEvery'"));
	// Couvre-joints voisins au contact : au pas exact, refuse ; juste dessous, admis. Le plus large est nomme.
	const double pitch = ParthenonTilePitch();
	EXPECT_TRUE(has(TileRefusal([&](GreekRoofTileSettings &v) { v.wideCoverWidth = pitch; }), c + "wideCoverWidth' doit etre <"));
	EXPECT_EQ(TileRefusal([&](GreekRoofTileSettings &v) { v.wideCoverWidth = std::nextafter(pitch, 0.0); }), std::string());
	EXPECT_TRUE(has(TileRefusal([&](GreekRoofTileSettings &v) { v.coverWidth = pitch; }), c + "coverWidth' doit etre <"));
	EXPECT_TRUE(has(TileRefusal([&](GreekRoofTileSettings &v) { v.coverWidth = v.wideCoverWidth = pitch; }), c + "coverWidth' doit etre <"));
	// Rangs au-dela du plan du tympan : 96 tiennent (reste 0,115), 98 non.
	EXPECT_TRUE(has(TileRefusal([](GreekRoofTileSettings &v) { v.rowCount = 98; }), c + "rowCount' met les rangs au-dela du plan du tympan"));

	// Gardes en float, a la construction seulement.
	EXPECT_TRUE(has(TileBuildRefusal([](GreekRoofTileSettings &v) { v.tileThickness = 1e-9; }), c + "tileThickness' met le dessus de la couche"));
	EXPECT_EQ(TileRefusal([](GreekRoofTileSettings &v) { v.tileThickness = 1e-9; }), std::string());
	EXPECT_TRUE(has(TileBuildRefusal([](GreekRoofTileSettings &v) { v.coverHeight = 1e-9; }), c + "coverHeight' met le sommet"));
	EXPECT_TRUE(has(TileBuildRefusal([](GreekRoofTileSettings &v) { v.wideCoverHeight = 1e-9; }), c + "wideCoverHeight' met le sommet"));
	EXPECT_TRUE(has(TileBuildRefusal([](GreekRoofTileSettings &v) { v.coverWidth = 1e-9; }), c + "coverWidth' confond"));
	EXPECT_TRUE(has(TileBuildRefusal([](GreekRoofTileSettings &v) { v.wideCoverWidth = 1e-9; }), c + "wideCoverWidth' confond"));
	// Couvre-joints voisins tous larges, juste sous le pas : admis a la validation, au contact une fois en float.
	auto adjacent = [&](GreekRoofTileSettings &v) {
		v.wideCoverEvery = 1;
		v.wideCoverWidth = std::nextafter(pitch, 0.0);
	};
	EXPECT_EQ(TileRefusal(adjacent), std::string());
	EXPECT_TRUE(has(TileBuildRefusal(adjacent), c + "wideCoverWidth' met au contact deux couvre-joints voisins"));
	EXPECT_EQ(TileBuildRefusal([&](GreekRoofTileSettings &v) {
		v.wideCoverEvery = 1;
		v.wideCoverWidth = pitch - 1e-3;
	}), std::string());
}

// CountTempleMeshFaces et BuildTempleMesh (registre CG-24) : une garde en float de la couverture n'est vue qu'a la
// construction ; ValidateTempleSettings et LayoutTemple, qui ne maillent pas, l'acceptent.
TEST(TEST_cgarchi_classical_roof, the_temple_refuses_a_float_degenerate_roof_tile_only_when_built)
{
	const MonumentData d = EmbeddedMonument("temple-parthenon");
	TempleSettings t = MonumentTempleSettings(d);
	t.sima = MonumentSimaSettings(d);
	t.roofTiles = MonumentRoofTileSettings(d);
	t.roofTiles->tileThickness = 1e-9;
	EXPECT_EQ(ThrownBy([&] { ValidateTempleSettings(t); }), std::string());
	EXPECT_EQ(ThrownBy([&] { LayoutTemple(t); }), std::string());
	const std::string refusal = "Couverture : 'roof.tiles.tileThickness' met le dessus de la couche";
	EXPECT_EQ(ThrownBy([&] { CountTempleMeshFaces(t); }).rfind(refusal, 0), 0u);
	EXPECT_EQ(ThrownBy([&] { BuildTempleMesh(t); }).rfind(refusal, 0), 0u);
}

// CG-24 : la couverture demande un fronton et refuse le raffinement.
TEST(TEST_cgarchi_classical_roof, the_temple_refuses_roof_tiles_without_pediment_or_with_refinement)
{
	const MonumentData d = EmbeddedMonument("temple-parthenon");
	TempleSettings t = MonumentTempleSettings(d);
	t.roofTiles = MonumentRoofTileSettings(d);
	EXPECT_EQ(ThrownBy([&] { LayoutTemple(t); }), std::string());
	TempleSettings noPediment = t;
	noPediment.pediment.reset();
	EXPECT_NE(ThrownBy([&] { LayoutTemple(noPediment); }).find("'roofTiles' demande un fronton"), std::string::npos);
	TempleSettings refined = t;
	refined.refinement = MonumentRefinementSettings(d);
	EXPECT_NE(ThrownBy([&] { LayoutTemple(refined); }).find("'roofTiles' et 'refinement' ne se combinent pas"), std::string::npos);
	TempleSettings wrong = t;
	wrong.roofTiles->rowCount = 98;
	EXPECT_NE(ThrownBy([&] { LayoutTemple(wrong); }).find("Couverture : 'roof.tiles.rowCount'"), std::string::npos);
}

// PA-64 a PA-67, PA-74, P10-14 a P10-17, P10-19 : couches et couvre-joints apres la sima, avant l'egout ; comptes,
// fermeture, sommets du dessous au faite sur ceux du comble au bit pres, pied au dos de la bande d'egout, dessous des
// couvre-joints sur le dessus de la couche, calepinage.
TEST(TEST_cgarchi_classical_roof, the_parthenon_builds_its_roof_tiles_before_its_eaves)
{
	const MonumentData d = EmbeddedMonument("temple-parthenon");
	const MonumentBuild b = BuildMonumentMesh(d);
	// Parties du lot P10b (639), puis les deux couches, puis les rowCount - 1 couvre-joints, puis l'egout.
	const int rowCount = MonumentRoofTileSettings(d)->rowCount;
	const std::size_t layer0 = 639u, cover0 = layer0 + 2u, end = cover0 + static_cast<std::size_t>(rowCount - 1);
	ASSERT_EQ(b.parts.size(), end + 2u + AntefixCount(*MonumentRoofTileSettings(d)));
	EXPECT_EQ(b.parts[end].address.element, TempleElement::EavesBand);
	const TempleMeshPart &right = b.parts[layer0], &left = b.parts[layer0 + 1];
	EXPECT_EQ(right.address.element, TempleElement::RoofLayer);
	EXPECT_EQ(right.address.side, PeristyleSide::Right);
	EXPECT_EQ(left.address.element, TempleElement::RoofLayer);
	EXPECT_EQ(left.address.side, PeristyleSide::Left);
	for (const TempleMeshPart *p : {&right, &left})
	{
		EXPECT_EQ(p->vertexCount, 8u);
		EXPECT_EQ(p->faceCount, 12u);
	}
	std::size_t wide = 0;
	const double pitch = ParthenonTilePitch();
	for (std::size_t k = cover0; k < end; ++k)
	{
		const TempleMeshPart &c = b.parts[k];
		EXPECT_EQ(c.address.element, TempleElement::CoverTile) << k;
		EXPECT_EQ(c.address.index, static_cast<int>(k - cover0)) << k;
		EXPECT_EQ(c.vertexCount, 9u) << k;
		EXPECT_EQ(c.faceCount, 14u) << k;
		const std::vector<std::array<float, 3>> q = PointsOf(*b.mesh, c);
		const float w = q[1][1] - q[0][1];
		wide += w > 0.3f ? 1u : 0u;
		// Joint j = k - cover0 + 1, Y = (j - rowCount / 2) p.
		EXPECT_NEAR(q[2][1], (static_cast<double>(k - cover0 + 1) - rowCount / 2) * pitch, 1e-5) << k;
	}
	EXPECT_EQ(wide, 31u);
	for (std::size_t k = layer0; k < end; ++k)
	{
		const Mesh piece = PieceOf(*b.mesh, b.parts[k]);
		MeshValidationOptions options;
		options.expectedComponents = 1u;
		const MeshValidationReport r = ValidateMesh(piece, options);
		EXPECT_TRUE(r.IsValid()) << k;
		EXPECT_GT(r.signedVolume, 0.0) << k;
	}

	// Comble : sommets du pan, par les tranches ; le dessous de la couche reprend au bit pres ceux du faite (0, 3) ;
	// ses pieds (1, 2) sont ceux du dos de la bande d'egout, sur le pan.
	std::set<std::array<float, 3>> comble, bands;
	for (const TempleMeshPart &p : b.parts)
		if (p.address.element == TempleElement::Roof)
			for (const std::array<float, 3> &q : PointsOf(*b.mesh, p))
				comble.insert(q);
		else if (p.address.element == TempleElement::EavesBand)
			for (const std::array<float, 3> &q : PointsOf(*b.mesh, p))
				bands.insert(q);
	const std::vector<std::array<float, 3>> r = PointsOf(*b.mesh, right), l = PointsOf(*b.mesh, left);
	for (std::size_t k = 0; k < 4; ++k)
	{
		const bool ridge = k == 0 || k == 3;
		EXPECT_EQ(comble.count(r[k]), ridge ? 1u : 0u) << k;
		EXPECT_EQ(comble.count(l[k]), ridge ? 1u : 0u) << k;
		EXPECT_EQ(bands.count(r[k]), ridge ? 0u : 1u) << k;
		EXPECT_EQ(bands.count(l[k]), ridge ? 0u : 1u) << k;
	}
	// Couche : du faite (x = 0) au dos de la bande (x = +-(X_e - (back - face) r)), jusqu'au plan du tympan ; dessus
	// a 0,03 s.
	const ParthenonPediment pp = PedimentOfParthenon();
	const double s = std::hypot(pp.pediment.rakingRun, 1.0) / pp.pediment.rakingRun;
	const double yT = pp.layout.peristyle.halfDepth + pp.pediment.tympanumFace;
	const double xEave = pp.layout.peristyle.halfWidth + pp.entablature.bands.back().topProjection;
	EXPECT_EQ(r[0][0], 0.0f);
	EXPECT_NEAR(r[1][0], xEave - (0.248 - 0.107) * pp.pediment.rakingRun, 1e-5);
	EXPECT_EQ(l[1][0], -r[1][0]);
	EXPECT_EQ(r[0][1], static_cast<float>(-yT));
	EXPECT_EQ(r[3][1], static_cast<float>(yT));
	EXPECT_NEAR(r[4][2] - r[0][2], 0.03 * s, 1e-5);
	EXPECT_NEAR(r[5][2] - r[1][2], 0.03 * s, 1e-5);
	// Couvre-joints : dessous sur le dessus de la couche, au faite et aux pieds, au bit pres ; sommet a h s.
	for (std::size_t k = cover0; k < end; ++k)
	{
		const std::vector<std::array<float, 3>> q = PointsOf(*b.mesh, b.parts[k]);
		const bool isWide = q[1][1] - q[0][1] > 0.3f;
		EXPECT_EQ(q[3][2], r[4][2]) << k;
		EXPECT_EQ(q[0][2], r[5][2]) << k;
		EXPECT_EQ(q[6][2], r[5][2]) << k;
		EXPECT_EQ(q[0][0], l[1][0]) << k;
		EXPECT_EQ(q[6][0], r[1][0]) << k;
		EXPECT_NEAR(q[5][2] - q[3][2], (isWide ? 0.136 : 0.116) * s, 1e-5) << k;
		EXPECT_NEAR(q[1][1] - q[0][1], isWide ? 0.355 : 0.243, 1e-5) << k;
	}
	// Bouts : le couvre-joint du premier joint interieur reste en dedans du plan du tympan.
	const std::vector<std::array<float, 3>> first = PointsOf(*b.mesh, b.parts[cover0]);
	EXPECT_GT(first[0][1], static_cast<float>(-yT));
	EXPECT_NEAR(first[2][1], (1.0 - rowCount / 2) * pitch, 1e-5);
	// Joint du milieu : large, en Y = 0.
	const std::vector<std::array<float, 3>> middle = PointsOf(*b.mesh, b.parts[cover0 + static_cast<std::size_t>(rowCount / 2 - 1)]);
	EXPECT_EQ(middle[2][1], 0.0f);
	EXPECT_GT(middle[1][1] - middle[0][1], 0.3f);
}

// PA-66 et CG-24 : les joints larges se comptent depuis le joint du milieu. Un sur 5 au Parthenon (48 n'est pas
// multiple de 5) : le joint du milieu large, 19 larges en tout (joints 3, 8 ... 93) ; pieces par Y croissants,
// couches d'abord.
TEST(TEST_cgarchi_classical_roof, the_wide_covers_are_counted_from_the_middle_joint)
{
	const MonumentData d = EmbeddedMonument("temple-parthenon");
	const ParthenonPediment p = PedimentOfParthenon();
	GreekRoofTileSettings tiles = *MonumentRoofTileSettings(d);
	tiles.wideCoverEvery = 5;
	const std::vector<std::unique_ptr<Mesh>> pieces =
		BuildGreekRoofTilePieceMeshes(tiles, p.pediment, p.entablature, p.layout.peristyle, p.layout.entablatureFoot);
	ASSERT_EQ(pieces.size(), 97u);
	std::vector<int> wide;
	for (std::size_t k = 2; k < pieces.size(); ++k)
	{
		const std::vector<float> &v = pieces[k]->GetVertices();
		EXPECT_EQ(v.size(), 27u);
		if (v[4] - v[1] > 0.3f)
			wide.push_back(static_cast<int>(k - 1));
	}
	EXPECT_EQ(wide.size(), 19u);
	ASSERT_FALSE(wide.empty());
	EXPECT_EQ(wide.front(), 3);
	EXPECT_EQ(wide.back(), 93);
	EXPECT_NE(std::find(wide.begin(), wide.end(), 48), wide.end());
}

// PA-71 (deduit) : rowCount antefixIntervals / tileRows intervalles d'antefixes (64), soit 65 antefixes centres sur
// les rangs, a l'intervalle flankSpacing / 4. Les antefixes de rang pair tombent sur les 31 joints larges, ceux des
// deux bouts (+-32) sur les joints de bout, sans couvre-joint, les impairs entre deux joints.
TEST(TEST_cgarchi_classical_roof, the_antefixes_fall_on_the_wide_covers_and_between_the_joints)
{
	const MonumentData d = EmbeddedMonument("temple-parthenon");
	const ParthenonPediment p = PedimentOfParthenon();
	const GreekRoofTileSettings tiles = *MonumentRoofTileSettings(d);
	ASSERT_EQ(tiles.rowCount * tiles.antefixIntervals % tiles.tileRows, 0);
	const int half = tiles.rowCount * tiles.antefixIntervals / tiles.tileRows / 2;
	EXPECT_EQ(2 * half + 1, 65);
	const double interval = p.layout.peristyle.flankSpacing / 4.0, pitch = ParthenonTilePitch();
	const std::vector<std::unique_ptr<Mesh>> pieces =
		BuildGreekRoofTilePieceMeshes(tiles, p.pediment, p.entablature, p.layout.peristyle, p.layout.entablatureFoot);
	std::vector<double> wideAxes;
	for (std::size_t k = 2; k < pieces.size(); ++k)
	{
		const std::vector<float> &v = pieces[k]->GetVertices();
		if (v[4] - v[1] > 0.3f)
			wideAxes.push_back(v[7]);
	}
	std::size_t onWide = 0, between = 0, onEnds = 0;
	for (int j = -half; j <= half; ++j)
	{
		const double y = j * interval, joint = y / pitch + tiles.rowCount / 2;
		const bool onAWide = std::any_of(wideAxes.begin(), wideAxes.end(), [&](double a) { return std::fabs(a - y) < 1e-5; });
		if (j % 2 != 0)
		{
			EXPECT_NEAR(joint - std::floor(joint), 0.5, 1e-9) << j;
			EXPECT_FALSE(onAWide) << j;
			++between;
		}
		else if (std::abs(j) == half)
		{
			EXPECT_NEAR(joint, j > 0 ? tiles.rowCount : 0, 1e-9) << j;
			++onEnds;
		}
		else
		{
			EXPECT_TRUE(onAWide) << j;
			++onWide;
		}
	}
	EXPECT_EQ(onWide, 31u);
	EXPECT_EQ(onWide, wideAxes.size());
	EXPECT_EQ(onEnds, 2u);
	EXPECT_EQ(between, 32u);
}

// PA-67 et README, ligne « Faitiers » ([Or] fig. 426, fragment I) : branches de 0,187 le long de la pente, portee de
// 0,366 en travers du faite ; 2 x 0,187 x cos(pente) a +-0,003 de 0,366 (tolerance par convention, D-P10-16). Le
// controle est peu sensible : il admet r de 4,04 a 6,05 ; temoin negatif, la pente 1 : 3,5 (-6,4 mm).
TEST(TEST_cgarchi_classical_roof, the_ridge_fragment_checks_the_slope)
{
	const double branch = 0.187, span = 0.366, tolerance = 0.003;
	auto spanOf = [&](double r) { return 2.0 * branch * r / std::hypot(r, 1.0); };
	const double r = PedimentOfParthenon().pediment.rakingRun;
	EXPECT_NEAR(spanOf(r), span, tolerance);
	EXPECT_NEAR(spanOf(r), 0.36354, 1e-5);
	EXPECT_GT(std::fabs(spanOf(3.5) - span), tolerance);
}

// P10c et R3 : sans les objets tiles et eaves, le Parthenon et son exterieur sont des prefixes du Parthenon et de
// l'exterieur avec couverture et egout, et ont les comptes du lot P10b. L'egalite au bit pres avec P10b est mesuree sur les GLB : avec
// CG_P10C_GLB=<prefixe>, les deux sont ecrits comme par opus, a comparer a adf6fbab... et 0aaf188f....
TEST(TEST_cgarchi_classical_roof, without_the_tiles_the_parthenon_is_a_prefix_of_the_parthenon)
{
	const MonumentData whole = EmbeddedMonument("temple-parthenon");
	MonumentData d = whole;
	d.roof.tiles.reset();
	d.roof.eaves.reset();
	MonumentBuild b = BuildMonumentMesh(d);
	EXPECT_EQ(b.mesh->GetNVertices(), 1444614u);
	EXPECT_EQ(b.mesh->GetNFaces(), 2870664u);
	EXPECT_EQ(b.parts.size(), 639u);
	MonumentBuild e = BuildMonumentMesh(MonumentExterior(d));
	EXPECT_EQ(e.mesh->GetNVertices(), 756682u);
	EXPECT_EQ(e.mesh->GetNFaces(), 1495752u);
	auto isPrefix = [](const Mesh &part, const Mesh &all) {
		const std::vector<float> &c = part.GetVertices(), &a = all.GetVertices();
		if (!(c.size() <= a.size() && std::equal(c.begin(), c.end(), a.begin())))
			return false;
		for (unsigned f = 0; f < part.GetNFaces(); ++f)
			for (unsigned j = 0; j < 3; ++j)
				if (part.GetFaceVertex(f, j) != all.GetFaceVertex(f, j))
					return false;
		return part.GetNFaces() <= all.GetNFaces();
	};
	const unsigned covers = static_cast<unsigned>(MonumentRoofTileSettings(whole)->rowCount - 1);
	const unsigned antefixes = AntefixCount(*MonumentRoofTileSettings(whole));
	{
		const MonumentBuild ew = BuildMonumentMesh(MonumentExterior(whole));
		EXPECT_EQ(ew.mesh->GetNVertices(), e.mesh->GetNVertices() + 2u * 8u + covers * 9u + 2u * 10u + antefixes * 8u);
		EXPECT_EQ(ew.mesh->GetNFaces(), e.mesh->GetNFaces() + 2u * 12u + covers * 14u + 2u * 16u + antefixes * 12u);
		EXPECT_TRUE(isPrefix(*e.mesh, *ew.mesh));
	}
	{
		const MonumentBuild w = BuildMonumentMesh(whole);
		EXPECT_TRUE(isPrefix(*b.mesh, *w.mesh));
	}
	if (const char *prefix = std::getenv("CG_P10C_GLB"))
	{
		b.mesh->scale(1000.0f);
		e.mesh->scale(1000.0f);
		EXPECT_EQ(MeshIO::export_glb(BuildCreaseSplitMesh(*b.mesh, kDefaultCreaseAngleDeg), (std::string(prefix) + "_parthenon.glb").c_str()), 0);
		EXPECT_EQ(MeshIO::export_glb(BuildCreaseSplitMesh(*e.mesh, kDefaultCreaseAngleDeg), (std::string(prefix) + "_exterieur.glb").c_str()), 0);
	}
}

namespace {

// Sous-assemblage anneau, corniches rampantes, comble, simas et couverture des pans, puis le meme sans la
// couverture : recouvrements par paire d'etiquettes ; aretes non manifold, et, parmi elles, celles dont les deux bouts
// sont des sommets d'une couche, classees par le role de leurs bouts ; jonctions en T (CountTJunctions), que
// ValidateMesh, qui soude les sommets, ne voit pas. Role d'un sommet d'une couche, par sa position (les deux couches
// partagent leurs sommets du faite) : faite ou pied, dessous ou dessus, bout y < 0 ou y > 0.
enum TileLabel { TRing, TRaking, TComble, TSima, TLayer, TCover, TEaves, TAntefix };

constexpr unsigned MaskOf (TileLabel label)
{
	return 1u << static_cast<unsigned>(label);
}

struct TileContacts
{
	std::map<std::pair<int, int>, std::size_t> before, after;
	MeshValidationReport r0, r1;
	std::map<std::string, std::size_t> kinds0, kinds1;   // aretes non manifold : sorte de couche, "bande en xTop", "autre"
	std::map<std::pair<unsigned, unsigned>, std::size_t> tJunctions;   // avec la couverture, par paire de masques
	std::size_t combleParts = 0;
	std::set<std::array<float, 3>> nonManifoldVertices0, nonManifoldVertices1;   // positions, sans et avec
	std::vector<std::array<float, 3>> eavesPoints;                                // sommets des bandes d'egout
	std::set<std::array<float, 3>> layerEndBottom;                                // sommets du dessous des couches (bouts)
};

struct LayerRole
{
	bool ridge = false, top = false, positiveY = false;
};

std::string LayerEdgeKind (const LayerRole &a, const LayerRole &b)
{
	// Cote d'un quadrilatere de la couche : faite, pied, bout (meme Y), diagonale.
	auto side = [&] {
		if (a.ridge && b.ridge && a.positiveY != b.positiveY)
			return std::string("faite");
		if (!a.ridge && !b.ridge && a.positiveY != b.positiveY)
			return std::string("pied");
		return a.positiveY == b.positiveY ? std::string("bout") : std::string("diagonale");
	};
	if (a.top == b.top)
		return side() + (a.top ? " dessus" : " dessous");
	if (a.ridge == b.ridge && a.positiveY == b.positiveY)
		return std::string(a.ridge ? "faite" : "pied") + " montant";
	return "diagonale du flanc, " + (a.positiveY == b.positiveY ? std::string("bout")
	                                                               : std::string(a.ridge ? "faite" : "pied"));
}

// Piece d'un sous-assemblage : sommets en float, triangles, masque d'etiquette.
struct TPiece
{
	std::vector<std::array<float, 3>> points;
	std::vector<std::array<unsigned, 3>> triangles;
	unsigned mask = 0;
};

// Jonctions en T : une arete d'une piece portee par une arete d'une autre piece, colineaire (distance au support
// <= 1e-6), de recouvrement de longueur > 1e-6, sans etre la meme arete. Aretes soudees par egalite des sommets en
// float, comme ValidateMesh : une arete commune a plusieurs pieces est une seule arete, de masque la reunion des
// leurs ; deux aretes d'une meme piece ne forment pas de jonction. Une paire est comptee une fois, si l'une de ses
// aretes porte un bit de `focus`, sous la cle (masque le plus petit, masque le plus grand).
std::map<std::pair<unsigned, unsigned>, std::size_t> CountTJunctions (const std::vector<TPiece> &pieces, unsigned focus)
{
	struct Edge
	{
		std::array<double, 3> a {}, b {}, lo {}, hi {};
		std::set<std::size_t> owners;
		unsigned mask = 0;
	};
	std::map<std::pair<std::array<float, 3>, std::array<float, 3>>, Edge> byKey;
	for (std::size_t p = 0; p < pieces.size(); ++p)
		for (const std::array<unsigned, 3> &t : pieces[p].triangles)
			for (int k = 0; k < 3; ++k)
			{
				std::array<float, 3> u = pieces[p].points[t[static_cast<std::size_t>(k)]];
				std::array<float, 3> v = pieces[p].points[t[static_cast<std::size_t>((k + 1) % 3)]];
				if (v < u)
					std::swap(u, v);
				Edge &e = byKey[{u, v}];
				for (int c = 0; c < 3; ++c)
				{
					e.a[c] = u[c];
					e.b[c] = v[c];
					e.lo[c] = std::min(e.a[c], e.b[c]) - 1e-6;
					e.hi[c] = std::max(e.a[c], e.b[c]) + 1e-6;
				}
				e.owners.insert(p);
				e.mask |= pieces[p].mask;
			}
	std::vector<const Edge *> focused, candidates;
	std::array<double, 3> lo {INFINITY, INFINITY, INFINITY}, hi {-INFINITY, -INFINITY, -INFINITY};
	for (const auto &[key, e] : byKey)
		if (e.mask & focus)
		{
			focused.push_back(&e);
			for (int c = 0; c < 3; ++c)
			{
				lo[c] = std::min(lo[c], e.lo[c]);
				hi[c] = std::max(hi[c], e.hi[c]);
			}
		}
	auto meets = [](const std::array<double, 3> &alo, const std::array<double, 3> &ahi,
	                const std::array<double, 3> &blo, const std::array<double, 3> &bhi) {
		for (int c = 0; c < 3; ++c)
			if (ahi[c] < blo[c] || bhi[c] < alo[c])
				return false;
		return true;
	};
	for (const auto &[key, e] : byKey)
		if (meets(e.lo, e.hi, lo, hi))
			candidates.push_back(&e);
	std::map<std::pair<unsigned, unsigned>, std::size_t> out;
	for (const Edge *e : focused)
	{
		std::array<double, 3> u {};
		double length = 0.0;
		for (int c = 0; c < 3; ++c)
		{
			u[c] = e->b[c] - e->a[c];
			length += u[c] * u[c];
		}
		length = std::sqrt(length);
		for (double &x : u)
			x /= length;
		for (const Edge *f : candidates)
		{
			if (f == e || ((f->mask & focus) && std::less<const Edge *>()(f, e)) || !meets(e->lo, e->hi, f->lo, f->hi))
				continue;
			if (std::any_of(f->owners.begin(), f->owners.end(), [&](std::size_t p) { return e->owners.count(p) > 0; }))
				continue;
			auto along = [&](const std::array<double, 3> &q, double &t) {
				double w2 = 0.0;
				t = 0.0;
				for (int c = 0; c < 3; ++c)
				{
					const double w = q[c] - e->a[c];
					t += w * u[c];
					w2 += w * w;
				}
				return std::sqrt(std::max(0.0, w2 - t * t));
			};
			double tc = 0.0, td = 0.0;
			if (along(f->a, tc) > 1e-6 || along(f->b, td) > 1e-6)
				continue;
			if (std::min(length, std::max(tc, td)) - std::max(0.0, std::min(tc, td)) > 1e-6)
				++out[std::minmax(e->mask, f->mask)];
		}
	}
	return out;
}

std::size_t TJunctionsOf (const TileContacts &c, TileLabel a, TileLabel b)
{
	const auto it = c.tJunctions.find(std::minmax(MaskOf(a), MaskOf(b)));
	return it == c.tJunctions.end() ? 0u : it->second;
}

// `later` : etiquettes absentes du premier assemblage ; `focus` : etiquettes dont les jonctions en T sont comptees ;
// `dropped` : etiquettes absentes des deux assemblages (pieces construites, mais pas classees).
TileContacts ClassifyTileContacts (const MonumentBuild &b, unsigned later = MaskOf(TLayer) | MaskOf(TCover),
                                   unsigned focus = MaskOf(TLayer) | MaskOf(TCover), unsigned dropped = 0u)
{
	std::vector<std::pair<const TempleMeshPart *, TileLabel>> chosen;
	auto choose = [&](const TempleMeshPart &p, TileLabel label) {
		if (!(MaskOf(label) & dropped))
			chosen.push_back({&p, label});
	};
	for (const TempleMeshPart &p : b.parts)
	{
		switch (p.address.element)
		{
		case TempleElement::Entablature:   choose(p, TRing); break;
		case TempleElement::RakingCornice: choose(p, TRaking); break;
		case TempleElement::Roof:          choose(p, TComble); break;
		case TempleElement::Sima:          choose(p, TSima); break;
		case TempleElement::RoofLayer:     choose(p, TLayer); break;
		case TempleElement::CoverTile:     choose(p, TCover); break;
		case TempleElement::EavesBand:     choose(p, TEaves); break;
		case TempleElement::Antefix:       choose(p, TAntefix); break;
		default: break;
		}
	}
	// Pieds des bandes d'egout en xTop : sommets du dessous (z le plus bas de la bande) en dedans de la face (|x| < X_e).
	std::set<std::array<float, 3>> bandFeet;
	for (const auto &[p, label] : chosen)
		if (label == TEaves)
		{
			const std::vector<std::array<float, 3>> pts = PointsOf(*b.mesh, *p);
			float zLow = INFINITY, xFront = 0.0f;
			for (const std::array<float, 3> &q : pts)
			{
				zLow = std::min(zLow, q[2]);
				xFront = std::max(xFront, std::fabs(q[0]));
			}
			for (const std::array<float, 3> &q : pts)
				if (q[2] == zLow && std::fabs(q[0]) < xFront)
					bandFeet.insert(q);
		}
	// Position -> role ; dans la boite, 0 .. 3 dessous, 4 .. 7 dessus, 0, 3, 4, 7 au faite.
	std::map<std::array<float, 3>, LayerRole> layer;
	std::set<std::array<float, 3>> layerEnds;
	for (const auto &[p, label] : chosen)
		if (label == TLayer)
		{
			const std::vector<std::array<float, 3>> pts = PointsOf(*b.mesh, *p);
			for (int k = 0; k < 8; ++k)
			{
				const std::array<float, 3> &q = pts[static_cast<std::size_t>(k)];
				layer[q] = {k % 4 == 0 || k % 4 == 3, k >= 4, q[1] > 0.0f};
				if (k < 4)
					layerEnds.insert(q);
			}
		}
	auto run = [&](bool withTiles, std::map<std::pair<int, int>, std::size_t> &pairs, std::map<std::string, std::size_t> &kinds,
	               std::set<std::array<float, 3>> &nonManifold) {
		std::vector<float> vertices;
		std::vector<unsigned> faces;
		std::vector<TileLabel> faceLabel;
		for (const auto &[p, label] : chosen)
		{
			if ((MaskOf(label) & later) && !withTiles)
				continue;
			const unsigned base = static_cast<unsigned>(vertices.size() / 3);
			for (const std::array<float, 3> &q : PointsOf(*b.mesh, *p))
				vertices.insert(vertices.end(), q.begin(), q.end());
			for (unsigned f = p->firstFace; f < p->firstFace + p->faceCount; ++f)
			{
				for (unsigned j = 0; j < 3; ++j)
					faces.push_back(static_cast<unsigned>(b.mesh->GetFaceVertex(f, j)) - p->firstVertex + base);
				faceLabel.push_back(label);
			}
		}
		Mesh m;
		m.SetVertices(static_cast<unsigned>(vertices.size() / 3), vertices.data());
		m.SetFaces(static_cast<unsigned>(faces.size() / 3), 3, faces.data());
		MeshValidationOptions options;
		options.maxRecordsPerKind = 1000000;
		options.maxSelfIntersectionPairs = 400000000;
		MeshValidationReport r = ValidateMesh(m, options);
		auto at = [&](unsigned v) { return std::array<float, 3>{vertices[3 * v], vertices[3 * v + 1], vertices[3 * v + 2]}; };
		for (const MeshDefectRecord &rec : r.records)
		{
			if (rec.kind == MeshDefect::SelfIntersection)
				++pairs[std::minmax(static_cast<int>(faceLabel[rec.faces[0]]), static_cast<int>(faceLabel[rec.faces[1]]))];
			else if (rec.kind == MeshDefect::NonManifoldEdge)
			{
				const auto i = layer.find(at(rec.vertices[0])), j = layer.find(at(rec.vertices[1]));
				if (i != layer.end() && j != layer.end())
					++kinds[LayerEdgeKind(i->second, j->second)];
				else if (bandFeet.count(at(rec.vertices[0])) && bandFeet.count(at(rec.vertices[1])))
					++kinds["bande en xTop"];
				else
					++kinds["autre"];
			}
			else if (rec.kind == MeshDefect::NonManifoldVertex)
				nonManifold.insert(at(rec.vertices[0]));
		}
		return r;
	};
	TileContacts c;
	c.layerEndBottom = layerEnds;
	c.r0 = run(false, c.before, c.kinds0, c.nonManifoldVertices0);
	c.r1 = run(true, c.after, c.kinds1, c.nonManifoldVertices1);
	std::vector<TPiece> pieces;
	for (const auto &[p, label] : chosen)
	{
		TPiece t;
		t.points = PointsOf(*b.mesh, *p);
		t.mask = MaskOf(label);
		for (unsigned f = p->firstFace; f < p->firstFace + p->faceCount; ++f)
			t.triangles.push_back({static_cast<unsigned>(b.mesh->GetFaceVertex(f, 0)) - p->firstVertex,
			                       static_cast<unsigned>(b.mesh->GetFaceVertex(f, 1)) - p->firstVertex,
			                       static_cast<unsigned>(b.mesh->GetFaceVertex(f, 2)) - p->firstVertex});
		if (label == TEaves)
			c.eavesPoints.insert(c.eavesPoints.end(), t.points.begin(), t.points.end());
		pieces.push_back(std::move(t));
		c.combleParts += label == TComble ? 1u : 0u;
	}
	c.tJunctions = CountTJunctions(pieces, focus);
	for (const auto &[kind, count] : c.kinds1)
		std::printf("aretes non manifold, %s : %zu (avant %zu)\n", kind.c_str(), count, c.kinds0.count(kind) ? c.kinds0.at(kind) : 0u);
	for (const auto &[pair, count] : c.after)
		std::printf("recouvrements %d-%d : %zu (avant %zu)\n", pair.first, pair.second, count,
		            c.before.count(pair) ? c.before.at(pair) : 0u);
	for (const auto &[pair, count] : c.tJunctions)
		std::printf("jonctions en T, masques %u-%u : %zu\n", pair.first, pair.second, count);
	std::printf("aretes non manifold %zu -> %zu ; sommets %zu -> %zu ; bords %zu -> %zu ; comble en %zu piece(s)\n",
	            c.r0.Count(MeshDefect::NonManifoldEdge), c.r1.Count(MeshDefect::NonManifoldEdge),
	            c.r0.Count(MeshDefect::NonManifoldVertex), c.r1.Count(MeshDefect::NonManifoldVertex),
	            c.r0.Count(MeshDefect::BoundaryEdge), c.r1.Count(MeshDefect::BoundaryEdge), c.combleParts);
	return c;
}

std::size_t TilePairs (const std::map<std::pair<int, int>, std::size_t> &pairs, TileLabel a, TileLabel b)
{
	const auto it = pairs.find(std::minmax(static_cast<int>(a), static_cast<int>(b)));
	return it == pairs.end() ? 0u : it->second;
}

// Plan d'essai : l'Hephaisteion a sima (lit a l'avant du dessus de la corniche, topologie du Parthenon), couvert de
// valeurs dyadiques dans l'ordre des cotes du Parthenon : epaisseur < hauteurs des couvre-joints < largeurs < pas ;
// epaisseur < hauteur du dos de la sima (0,03515625, comme 0,0531 au Parthenon : sous la bande d'egout, dont l'arete
// haute de la sima traverse les bouts) ; rangs pairs au plus pres du plan du tympan, comme les 96 du Parthenon.
// Sans plafonds (withCeilings faux), le comble n'a pas de poches et reste d'une piece. Avec l'egout (withEaves),
// valeurs dyadiques dans l'ordre strict du Parthenon (EaveOrderOf) : epaisseur < dos de la sima < feuillure < plinthe
// < face < hauteur verticale de la bande < hauteur du couvre-joint etroit < du large < epaisseur de l'antefixe <
// largeur du couvre-joint etroit < dos < largeur du large < largeur de l'antefixe < sa hauteur < profondeur de la
// bande < pas des rangs < intervalle d'antefixes.
MonumentData HephaistosTileData (bool withCeilings, bool withEaves)
{
	MonumentData d = EmbeddedMonument("temple-hephaistos");
	if (!withCeilings)
		d = MonumentWithoutPart(MonumentWithoutPart(d, MonumentPart::FlankCeilings), MonumentPart::EastCeiling);
	d.present.roof = true;
	const double front = HephaistosTopFront();
	d.roof.sima.section.u = {0.0, front, front, 0.25, 0.0};
	d.roof.sima.section.h = {0.0, 0.0, 0.125, 0.03515625, 0.03515625};
	d.roof.sima.section.status = MonumentStatus::Measured;
	d.roof.sima.section.sources = {"S"};
	d.roof.sima.projection.value = front;
	d.roof.sima.projection.status = MonumentStatus::Measured;
	d.roof.sima.projection.sources = {"S"};
	const TempleLayout layout = LayoutTemple(MonumentTempleSettings(d));
	const GreekPedimentSettings pediment = MonumentPedimentSettings(d);
	const double pitch = 2.0 * (layout.peristyle.flankSpacing / 4.0) / 3.0;
	const double yT = layout.peristyle.halfDepth + pediment.tympanumFace;
	const int rows = 2 * static_cast<int>(std::floor(yT / pitch));
	auto value = [](double v, MonumentUnit unit) {
		MonumentValue x;
		x.value = v;
		x.unit = unit;
		x.status = MonumentStatus::Measured;
		x.sources = {"S"};
		return x;
	};
	MonumentRoofTiles &t = d.roof.tiles.emplace();
	t.tileThickness = value(0.03125, MonumentUnit::Metre);
	t.rowCount = value(rows, MonumentUnit::One);
	t.tileRows = value(3.0, MonumentUnit::One);
	t.antefixIntervals = value(2.0, MonumentUnit::One);
	t.coverWidth = value(0.125, MonumentUnit::Metre);
	t.coverHeight = value(0.0625, MonumentUnit::Metre);
	t.wideCoverWidth = value(0.1875, MonumentUnit::Metre);
	t.wideCoverHeight = value(0.078125, MonumentUnit::Metre);
	t.wideCoverEvery = value(3.0, MonumentUnit::One);
	if (withEaves)
	{
		MonumentRoofEaves &e = d.roof.eaves.emplace();
		e.face = value(0.05078125, MonumentUnit::Metre);
		e.back = value(0.140625, MonumentUnit::Metre);
		e.rebate = value(0.0390625, MonumentUnit::Metre);
		e.antefixHeight = value(0.3125, MonumentUnit::Metre);
		e.antefixPlinthWidth = value(0.25, MonumentUnit::Metre);
		e.antefixPlinthHeight = value(0.046875, MonumentUnit::Metre);
		e.antefixDepth = value(0.09375, MonumentUnit::Metre);
	}
	EXPECT_EQ(rows, 72);
	return d;
}

MonumentBuild HephaistosWithTiles (bool withCeilings = true, bool withEaves = false)
{
	const MonumentData d = HephaistosTileData(withCeilings, withEaves);
	const int rows = MonumentRoofTileSettings(d)->rowCount;
	MonumentBuild b = BuildMonumentMesh(d);
	EXPECT_EQ(ReportOf(b.report, MonumentPart::Roof).state, MonumentPartState::Built);
	if (withEaves)
	{
		EXPECT_EQ(b.parts.back().address.element, TempleElement::Antefix);
		EXPECT_EQ(b.parts.back().address.side, PeristyleSide::Left);
		EXPECT_EQ(b.parts.back().address.index, rows * 2 / 3 - 2);
	}
	else
	{
		EXPECT_EQ(b.parts.back().address.element, TempleElement::CoverTile);
		EXPECT_EQ(b.parts.back().address.index, rows - 2);
	}
	return b;
}

// Recouvrements sans couverture inchanges ; la couche ne recouvre que le comble (C49), le dos de la sima (C50),
// l'autre couche a l'onglet du faite (C54) et les couvre-joints (C51) ; aucun couvre-joint ne recouvre autre chose que
// la couche ; bords et sommets non manifold inchanges ; aretes non manifold nouvelles : `added`, par sorte.
// Jonctions en T, sorte de contact (plan 4, section 26.6) : 3 par couvre-joint contre la couche (C51 : le pli sur
// l'arete de faite du dessus, les deux pieds sur les aretes de pied du dessus) ; 6 entre la couche et les simas (C50),
// dont `rakingEdgeTJunctions` sur l'arete commune a la corniche rampante, au comble et a la sima (lit de la sima sur le
// pan) ; `combleTJunctions` entre la couche et le comble (C49), constat de l'instrument ; aucune autre. Sommets non
// manifold nouveaux : `nonManifoldVertices`, tous des sommets du dessous de la couche a ses bouts.
void ExpectOnlyListedTileContacts (const TileContacts &c, std::size_t covers, std::size_t combleTJunctions,
                                   const std::map<std::string, std::size_t> &added, std::size_t nonManifoldVertices = 0u,
                                   std::size_t rakingEdgeTJunctions = 0u)
{
	ASSERT_FALSE(c.r1.selfIntersectionTruncated);
	for (const auto &[pair, count] : c.after)
		if (pair.second != TLayer && pair.second != TCover)
			EXPECT_EQ(count, c.before.count(pair) ? c.before.at(pair) : 0u) << pair.first << " " << pair.second;
	for (const TileLabel other : {TRing, TRaking})
		EXPECT_EQ(TilePairs(c.after, other, TLayer), 0u) << other;
	for (const TileLabel other : {TRing, TRaking, TComble, TSima, TCover})
		EXPECT_EQ(TilePairs(c.after, other, TCover), 0u) << other;
	EXPECT_EQ(TilePairs(c.after, TLayer, TLayer), 4u);
	EXPECT_EQ(TilePairs(c.after, TSima, TLayer), 14u);
	EXPECT_EQ(TilePairs(c.after, TLayer, TCover), covers * 8u);
	EXPECT_EQ(c.r1.Count(MeshDefect::BoundaryEdge), c.r0.Count(MeshDefect::BoundaryEdge));
	EXPECT_EQ(c.r1.Count(MeshDefect::NonManifoldVertex), c.r0.Count(MeshDefect::NonManifoldVertex) + nonManifoldVertices);
	for (const std::array<float, 3> &q : c.nonManifoldVertices1)
		if (!c.nonManifoldVertices0.count(q))
		{
			std::printf("sommet non manifold nouveau : %.9g %.9g %.9g\n", q[0], q[1], q[2]);
			EXPECT_EQ(c.layerEndBottom.count(q), 1u) << q[0] << " " << q[1] << " " << q[2];
		}
	std::map<std::string, std::size_t> found;
	std::size_t total = 0;
	for (const auto &[kind, count] : c.kinds1)
		if (count != (c.kinds0.count(kind) ? c.kinds0.at(kind) : 0u))
		{
			found[kind] = count - (c.kinds0.count(kind) ? c.kinds0.at(kind) : 0u);
			total += found[kind];
		}
	EXPECT_EQ(found, added);
	EXPECT_EQ(c.r1.Count(MeshDefect::NonManifoldEdge), c.r0.Count(MeshDefect::NonManifoldEdge) + total);
	EXPECT_EQ(TJunctionsOf(c, TLayer, TCover), 3u * covers);
	const unsigned rakingEdge = MaskOf(TRaking) | MaskOf(TComble) | MaskOf(TSima);
	const auto shared = c.tJunctions.find(std::minmax(rakingEdge, MaskOf(TLayer)));
	EXPECT_EQ(shared == c.tJunctions.end() ? 0u : shared->second, rakingEdgeTJunctions);
	EXPECT_EQ(TJunctionsOf(c, TLayer, TSima), 6u - rakingEdgeTJunctions);
	EXPECT_EQ(TJunctionsOf(c, TLayer, TComble), combleTJunctions);
	std::size_t listed = 0;
	for (const auto &[pair, count] : c.tJunctions)
		listed += count;
	EXPECT_EQ(listed, 3u * covers + 6u + combleTJunctions);
}

// Aretes non manifold nouvelles, comble en tranches : les quatre de l'onglet au faite, ou les deux couches se
// rejoignent (dessous sur l'arete de faite du comble, dessus, et les deux montants aux bouts) ; les quatre aretes du
// dessous aux bouts sont les lignes u = 0 du dos de la sima (C47), deja non manifold.
const std::map<std::string, std::size_t> kMitreEdges {{"faite dessous", 1u}, {"faite dessus", 1u}, {"faite montant", 2u}};

// Comble d'une piece : l'onglet, plus les aretes du pan du comble reprises par le dessous des couches, les deux pieds
// et les deux diagonales (meme decoupe des pans) ; l'arete de faite du dessous est aussi celle du comble.
const std::map<std::string, std::size_t> kOnePieceCombleEdges {
	{"diagonale dessous", 2u}, {"faite dessous", 1u}, {"faite dessus", 1u}, {"faite montant", 2u}, {"pied dessous", 2u}};

} // namespace

// CountTJunctions sur deux cas construits : deux cubes accoles face contre face, memes aretes de part et d'autre,
// aucune jonction (temoin negatif) ; un cube contre une boite deux fois plus longue, deux aretes du cube portees par
// des aretes de la boite. Triangles de BoxMesh (classical_greek_roof.cpp).
TEST(TEST_cgarchi_classical_roof, the_t_junction_counter_sees_a_partial_edge_and_not_a_shared_one)
{
	auto box = [](float x0, float x1, float y0, float y1, unsigned mask) {
		TPiece p;
		p.points = {{x0, y0, 0.0f}, {x1, y0, 0.0f}, {x1, y1, 0.0f}, {x0, y1, 0.0f},
		            {x0, y0, 1.0f}, {x1, y0, 1.0f}, {x1, y1, 1.0f}, {x0, y1, 1.0f}};
		p.triangles = {{0, 2, 1}, {0, 3, 2}, {4, 5, 6}, {4, 6, 7}};
		for (unsigned a = 0; a < 4; ++a)
		{
			const unsigned b = (a + 1) % 4;
			p.triangles.push_back({a, b, b + 4});
			p.triangles.push_back({a, b + 4, a + 4});
		}
		p.mask = mask;
		return p;
	};
	const std::pair<unsigned, unsigned> key {1u, 2u};
	EXPECT_TRUE(CountTJunctions({box(0.0f, 1.0f, 0.0f, 1.0f, 1u), box(1.0f, 2.0f, 0.0f, 1.0f, 2u)}, 3u).empty());
	const std::map<std::pair<unsigned, unsigned>, std::size_t> partial =
		CountTJunctions({box(0.0f, 1.0f, 0.0f, 1.0f, 1u), box(1.0f, 2.0f, 0.0f, 2.0f, 2u)}, 3u);
	EXPECT_EQ(partial, (std::map<std::pair<unsigned, unsigned>, std::size_t>{{key, 2u}}));
	// Le compte ne depend pas du foyer, tant qu'une des deux pieces y est.
	EXPECT_EQ(CountTJunctions({box(0.0f, 1.0f, 0.0f, 1.0f, 1u), box(1.0f, 2.0f, 0.0f, 2.0f, 2u)}, 1u), partial);
	EXPECT_TRUE(CountTJunctions({box(0.0f, 1.0f, 0.0f, 1.0f, 1u), box(1.0f, 2.0f, 0.0f, 2.0f, 2u)}, 4u).empty());
}

// Contacts C49 a C51 et C54, aretes non manifold et jonctions en T (plan 4, sections 26.6, 26.18 et 26.19) au plan
// d'essai, comble en tranches : 71 couvre-joints, 8 recouvrements chacun avec la couche (C51) et 3 jonctions en T.
// Recouvrements et jonctions en T avec le comble : constats de l'instrument.
TEST(TEST_cgarchi_classical_roof, the_test_plan_tiles_touch_only_through_their_listed_contacts)
{
	const TileContacts c = ClassifyTileContacts(HephaistosWithTiles());
	EXPECT_GT(c.combleParts, 1u);
	// Constats : 3 jonctions en T par tranche du comble (son faite et ses deux pieds sur les aretes de la couche).
	constexpr std::size_t kCombleOverlapsObserved = 70u, kCombleTJunctionsObserved = 27u;
	EXPECT_EQ(kCombleTJunctionsObserved, 3u * c.combleParts);
	ExpectOnlyListedTileContacts(c, 71u, kCombleTJunctionsObserved, kMitreEdges);
	EXPECT_EQ(TilePairs(c.after, TComble, TLayer), kCombleOverlapsObserved);
	EXPECT_EQ(c.r0.Count(MeshDefect::NonManifoldEdge), 14u);
}

// Plan d'essai sans plafonds : comble d'une piece, dont les aretes du pan sont celles du dessous de la couche ; aretes
// non manifold nouvelles en plus de l'onglet (8 au lieu de 4), aucune jonction en T ni recouvrement avec le comble :
// constats de l'instrument.
TEST(TEST_cgarchi_classical_roof, the_test_plan_tiles_on_a_one_piece_comble_share_its_edges)
{
	const TileContacts c = ClassifyTileContacts(HephaistosWithTiles(false));
	EXPECT_EQ(c.combleParts, 1u);
	constexpr std::size_t kCombleOverlapsObserved = 0u;
	ExpectOnlyListedTileContacts(c, 71u, 0u, kOnePieceCombleEdges);
	EXPECT_EQ(TilePairs(c.after, TComble, TLayer), kCombleOverlapsObserved);
}

// Memes contacts au Parthenon sans egout : 95 couvre-joints, 285 jonctions en T couche - couvre-joint ; recouvrements
// (7 tranches) et jonctions en T avec le comble : constats de l'instrument.
TEST(TEST_cgarchi_classical_roof, the_only_overlaps_of_the_tiles_are_their_listed_contacts)
{
	MonumentData d = EmbeddedMonument("temple-parthenon");
	d.roof.eaves.reset();
	const TileContacts c = ClassifyTileContacts(BuildMonumentMesh(d));
	EXPECT_GT(c.combleParts, 1u);
	constexpr std::size_t kCombleOverlapsObserved = 54u, kCombleTJunctionsObserved = 21u;
	EXPECT_EQ(kCombleTJunctionsObserved, 3u * c.combleParts);
	ExpectOnlyListedTileContacts(c, 95u, kCombleTJunctionsObserved, kMitreEdges);
	EXPECT_EQ(TJunctionsOf(c, TLayer, TCover), 285u);
	EXPECT_EQ(TilePairs(c.after, TComble, TLayer), kCombleOverlapsObserved);
	EXPECT_EQ(c.r0.Count(MeshDefect::NonManifoldEdge), 16u);
}

// ===========================================================================
//  Egout : bande d'egout et antefixes (lot P10d)
// ===========================================================================

namespace {

using EavesEdit = std::function<void (GreekRoofEavesSettings &, GreekRoofTileSettings &)>;

// Reglages du Parthenon, modifies par `edit`, et le refus de `call` (validation ou construction).
std::string EavesRefusalOf (const EavesEdit &edit,
                            const std::function<void (const GreekRoofEavesSettings &, const GreekRoofTileSettings &,
                                                      const ParthenonPediment &)> &call)
{
	const MonumentData d = EmbeddedMonument("temple-parthenon");
	const ParthenonPediment p = PedimentOfParthenon();
	GreekRoofTileSettings tiles = *MonumentRoofTileSettings(d);
	GreekRoofEavesSettings eaves = *MonumentRoofEavesSettings(d);
	edit(eaves, tiles);
	return ThrownBy([&] { call(eaves, tiles, p); });
}

std::string EavesRefusal (const EavesEdit &edit)
{
	return EavesRefusalOf(edit, [](const GreekRoofEavesSettings &e, const GreekRoofTileSettings &t, const ParthenonPediment &p) {
		ValidateGreekRoofEavesSettings(e, t, p.pediment, p.entablature, p.layout.peristyle);
	});
}

std::string EavesBuildRefusal (const EavesEdit &edit)
{
	return EavesRefusalOf(edit, [](const GreekRoofEavesSettings &e, const GreekRoofTileSettings &t, const ParthenonPediment &p) {
		BuildGreekRoofEavesPieceMeshes(e, t, p.pediment, p.entablature, p.layout.peristyle, p.layout.entablatureFoot);
	});
}

std::string CutTilesBuildRefusal (const EavesEdit &edit)
{
	return EavesRefusalOf(edit, [](const GreekRoofEavesSettings &e, const GreekRoofTileSettings &t, const ParthenonPediment &p) {
		BuildGreekRoofTilePieceMeshes(t, e, p.pediment, p.entablature, p.layout.peristyle, p.layout.entablatureFoot);
	});
}

// Plus petite valeur admise par `admitted` dans ]lo, hi], lo refusee et hi admise : dichotomie jusqu'aux doubles
// voisins.
double SmallestAdmitted (double lo, double hi, const std::function<bool (double)> &admitted)
{
	for (;;)
	{
		const double mid = lo + (hi - lo) / 2.0;
		if (!(mid > lo && mid < hi))
			return hi;
		(admitted(mid) ? hi : lo) = mid;
	}
}

// Section d'une bande d'egout, lue sur ses 5 sommets du bout y < 0, en |x| : avant (bas, haut), pied du comble, dos
// (bas, haut).
struct BandPoints
{
	float xFront = 0.0f, zBase = 0.0f, zFrontTop = 0.0f, xTop = 0.0f, zTopFoot = 0.0f, xBack = 0.0f, zBackLow = 0.0f,
	      zBackTop = 0.0f;
};

BandPoints BandOf (const std::vector<std::array<float, 3>> &points)
{
	std::vector<std::array<float, 3>> end;
	for (const std::array<float, 3> &q : points)
		if (q[1] < 0.0f)
			end.push_back({std::fabs(q[0]), q[1], q[2]});
	EXPECT_EQ(end.size(), 5u);
	std::sort(end.begin(), end.end(), [](const std::array<float, 3> &a, const std::array<float, 3> &b) {
		return a[0] != b[0] ? a[0] > b[0] : a[2] < b[2];
	});
	BandPoints s;
	if (end.size() != 5u)
		return s;
	s.xFront = end[0][0];
	s.zBase = end[0][2];
	s.zFrontTop = end[1][2];
	s.xTop = end[2][0];
	s.zTopFoot = end[2][2];
	s.xBack = end[3][0];
	s.zBackLow = end[3][2];
	s.zBackTop = end[4][2];
	EXPECT_EQ(end[1][0], s.xFront);
	EXPECT_EQ(end[4][0], s.xBack);
	return s;
}

// Cotes de la couverture et de l'egout par valeurs croissantes (leurs noms) : `overhang`, X_e - xTop, donne la
// hauteur verticale de la bande, face + overhang / r ; profondeur (back - face) r ; pas des rangs et intervalle
// d'antefixes ; `simaBack`, hauteur du dos de la sima (dernier h de sa section).
std::vector<std::string> EaveOrderOf (const GreekRoofTileSettings &t, const GreekRoofEavesSettings &e, double rakingRun,
                                      double flankSpacing, double overhang, double simaBack)
{
	const double interval = flankSpacing / 4.0;
	std::vector<std::pair<double, std::string>> v {
		{t.tileThickness, "tileThickness"},
		{simaBack, "simaBack"},
		{e.rebate, "rebate"},
		{e.antefixPlinthHeight, "antefixPlinthHeight"},
		{e.face, "face"},
		{e.face + overhang / rakingRun, "bandHeight"},
		{t.coverHeight, "coverHeight"},
		{t.wideCoverHeight, "wideCoverHeight"},
		{e.antefixDepth, "antefixDepth"},
		{t.coverWidth, "coverWidth"},
		{e.back, "back"},
		{t.wideCoverWidth, "wideCoverWidth"},
		{e.antefixPlinthWidth, "antefixPlinthWidth"},
		{e.antefixHeight, "antefixHeight"},
		{(e.back - e.face) * rakingRun, "depth"},
		{t.antefixIntervals * interval / t.tileRows, "pitch"},
		{interval, "interval"}};
	std::sort(v.begin(), v.end());
	// Aucune egalite fortuite : l'ordre est strict.
	for (std::size_t k = 1; k < v.size(); ++k)
		EXPECT_LT(v[k - 1].first, v[k].first) << v[k - 1].second << " " << v[k].second;
	std::vector<std::string> names;
	for (const auto &[value, name] : v)
		names.push_back(name);
	return names;
}

} // namespace

// MO-P15 : l'objet eaves du README, cle par cle ; la conversion recopie les valeurs en metres. Grandeurs deduites
// (plan 4, section 26.20) : profondeur (back - face) r = 0,5835 [H] ; X_e - xTop = 0,0288.
TEST(TEST_cgarchi_classical_roof, the_parthenon_documents_its_eaves)
{
	const MonumentData d = EmbeddedMonument("temple-parthenon");
	ASSERT_TRUE(d.roof.eaves);
	const MonumentRoofEaves &v = *d.roof.eaves;
	const std::vector<std::pair<const MonumentValue *, double>> read {
		{&v.face, 0.107}, {&v.back, 0.248}, {&v.rebate, 0.062}, {&v.antefixHeight, 0.52},
		{&v.antefixPlinthWidth, 0.356}, {&v.antefixPlinthHeight, 0.075}, {&v.antefixDepth, 0.23}};
	for (const auto &[value, expected] : read)
	{
		EXPECT_EQ(*value->value, expected);
		EXPECT_EQ(value->unit, MonumentUnit::Metre);
		EXPECT_EQ(value->status, MonumentStatus::Read);
		EXPECT_EQ(value->sources, std::vector<std::string>({"Or"}));
	}
	const std::optional<GreekRoofEavesSettings> s = MonumentRoofEavesSettings(d);
	ASSERT_TRUE(s);
	EXPECT_EQ(s->face, 0.107);
	EXPECT_EQ(s->back, 0.248);
	EXPECT_EQ(s->rebate, 0.062);
	EXPECT_EQ(s->antefixHeight, 0.52);
	EXPECT_EQ(s->antefixPlinthWidth, 0.356);
	EXPECT_EQ(s->antefixPlinthHeight, 0.075);
	EXPECT_EQ(s->antefixDepth, 0.23);
	const ParthenonPediment p = PedimentOfParthenon();
	EXPECT_NEAR((s->back - s->face) * p.pediment.rakingRun, 0.583458, 1e-9);
	const double xEave = p.layout.peristyle.halfWidth + p.entablature.bands.back().topProjection;
	EXPECT_NEAR(xEave - 15.9461405, 0.0288, 1e-4);
}

// MO-P15 : objet facultatif, apres tiles, qu'il demande ; ses cles consommees dans l'ordre du document ; cle
// inconnue ou absente refusee ; sans lui, aucun reglage.
TEST(TEST_cgarchi_classical_roof, the_eaves_are_optional_require_the_tiles_and_consume_their_keys)
{
	const MonumentData d = EmbeddedMonument("temple-parthenon");
	MonumentData missing = d;
	missing.roof.eaves->back.value.reset();
	missing.roof.eaves->back.status = MonumentStatus::Missing;
	missing.roof.eaves->antefixDepth.value.reset();
	missing.roof.eaves->antefixDepth.status = MonumentStatus::Missing;
	EXPECT_EQ(MissingMonumentKeys(missing, MonumentPart::Roof),
	          (std::vector<std::string>{"roof.eaves.back", "roof.eaves.antefixDepth"}));
	EXPECT_EQ(ReportOf(ReportMonumentParts(missing), MonumentPart::Roof).state, MonumentPartState::Incomplete);

	json extra = ParthenonDocument();
	extra["roof"]["eaves"]["extra"] = 1;
	EXPECT_NE(RefusalOf(extra).find("roof.eaves.extra : unknown field"), std::string::npos) << RefusalOf(extra);
	json lacking = ParthenonDocument();
	lacking["roof"]["eaves"].erase("rebate");
	EXPECT_NE(RefusalOf(lacking).find("roof.eaves.rebate"), std::string::npos) << RefusalOf(lacking);
	json noTiles = ParthenonDocument();
	noTiles["roof"].erase("tiles");
	EXPECT_EQ(RefusalOf(noTiles), "monument/v25 roof.eaves : requires object \"roof.tiles\"");

	json noEaves = ParthenonDocument();
	noEaves["roof"].erase("eaves");
	EXPECT_EQ(RefusalOf(noEaves), std::string());
	const MonumentData without = ParseMonument(noEaves.dump());
	EXPECT_FALSE(without.roof.eaves);
	EXPECT_TRUE(without.roof.tiles);
	EXPECT_FALSE(MonumentRoofEavesSettings(without));
	EXPECT_TRUE(MissingMonumentKeys(without, MonumentPart::Roof).empty());

	MonumentData noRoof = d;
	noRoof.present.roof = false;
	EXPECT_EQ(ThrownBy([&] { MonumentRoofEavesSettings(noRoof); }), "Monument : 'roof' : bloc absent du document");
	MonumentData inFeet = d;
	inFeet.roof.eaves->face.value = 1.0;
	inFeet.roof.eaves->face.unit = MonumentUnit::Foot;
	EXPECT_NEAR(MonumentRoofEavesSettings(inFeet)->face, 0.3048, 1e-12);
}

// CG-25 : refus nommes, dans l'ordre de l'en-tete, chacun avec son temoin admis.
TEST(TEST_cgarchi_classical_roof, a_wrong_eaves_setting_is_refused_by_name)
{
	using E = GreekRoofEavesSettings;
	using T = GreekRoofTileSettings;
	EXPECT_EQ(EavesRefusal([](E &, T &) {}), std::string());
	auto has = [](const std::string &message, const std::string &part) { return message.rfind(part, 0) == 0; };
	const std::string e = "Egout : 'roof.eaves.";
	const std::vector<std::pair<std::string, double E::*>> lengths {
		{"face", &E::face}, {"back", &E::back}, {"rebate", &E::rebate}, {"antefixHeight", &E::antefixHeight},
		{"antefixPlinthWidth", &E::antefixPlinthWidth}, {"antefixPlinthHeight", &E::antefixPlinthHeight},
		{"antefixDepth", &E::antefixDepth}};
	for (const auto &[key, member] : lengths)
	{
		const auto m = member;
		EXPECT_TRUE(has(EavesRefusal([m](E &v, T &) { v.*m = 0.0; }), e + key + "' doit etre fini")) << key;
		EXPECT_TRUE(has(EavesRefusal([m](E &v, T &) { v.*m = std::nan(""); }), e + key + "' doit etre fini")) << key;
		EXPECT_TRUE(has(EavesRefusal([m](E &v, T &) { v.*m = INFINITY; }), e + key + "' doit etre fini")) << key;
	}
	EXPECT_TRUE(has(EavesRefusal([](E &v, T &) { v.back = v.face; }), e + "back' doit etre >"));
	EXPECT_TRUE(has(EavesRefusal([](E &v, T &) { v.rebate = v.back; }), e + "rebate' doit etre <"));
	EXPECT_EQ(EavesRefusal([](E &v, T &) { v.rebate = std::nextafter(v.back, 0.0); }), std::string());
	EXPECT_TRUE(has(EavesRefusal([](E &v, T &) { v.antefixPlinthHeight = v.antefixHeight; }), e + "antefixPlinthHeight' doit etre <"));
	EXPECT_EQ(EavesRefusal([](E &v, T &) { v.antefixPlinthHeight = std::nextafter(v.antefixHeight, 0.0); }), std::string());
	// Dos de la bande : en dedans de xTop (profondeur > X_e - xTop = 0,0288) et en dehors du faite (< X_e).
	const ParthenonPediment p = PedimentOfParthenon();
	const double r = p.pediment.rakingRun;
	const double xEave = p.layout.peristyle.halfWidth + p.entablature.bands.back().topProjection;
	EXPECT_TRUE(has(EavesRefusal([&](E &v, T &) { v.back = v.face + 0.02 / r; }), e + "back' met le dos de la bande"));
	EXPECT_EQ(EavesRefusal([&](E &v, T &) {
		v.back = v.face + 0.04 / r;
		v.antefixDepth = 1e-3;
	}), std::string());
	EXPECT_TRUE(has(EavesRefusal([&](E &v, T &) { v.back = v.face + xEave / r; }), e + "back' met le dos de la bande"));
	EXPECT_EQ(EavesRefusal([&](E &v, T &) {
		v.back = v.face + (xEave - 0.5) / r;
		v.antefixDepth = 0.23;
	}), std::string());
	const double depth = (0.248 - 0.107) * r;
	EXPECT_TRUE(has(EavesRefusal([&](E &v, T &) { v.antefixDepth = depth; }), e + "antefixDepth' doit etre <"));
	EXPECT_EQ(EavesRefusal([&](E &v, T &) { v.antefixDepth = std::nextafter(depth, 0.0); }), std::string());
	// Hauteur de l'antefixe au-dessus de la montee du dessus de la bande sous lui (0,23 / r = 0,0556).
	EXPECT_TRUE(has(EavesRefusal([&](E &v, T &) {
		v.antefixPlinthHeight = 0.01;
		v.antefixHeight = v.antefixDepth / r;
	}), e + "antefixHeight' doit etre >"));
	EXPECT_EQ(EavesRefusal([&](E &v, T &) {
		v.antefixPlinthHeight = 0.01;
		v.antefixHeight = 1.001 * v.antefixDepth / r;
	}), std::string());
	// Intervalles d'antefixes en nombre pair : 94 rangs donnent 188 / 3, refuse ; 90 rangs, 60, admis.
	EXPECT_TRUE(has(EavesRefusal([](E &, T &t) { t.rowCount = 94; }), "Couverture : 'roof.tiles.rowCount' doit donner un nombre pair"));
	EXPECT_EQ(EavesRefusal([](E &, T &t) { t.rowCount = 90; }), std::string());
	// Intervalles d'antefixes au plus kRoofTileMaxCount : rowCount x pas <= 2 yT borne n flankSpacing / 4, pas n.
	// Entraxe des flancs de 4 mm (intervalle de 1 mm), 2 rangs d'une tuile : n = 2 antefixIntervals, a la borne
	// admis, au-dela refuse ; les autres refus restent admis (pas de 2,048 m, largeur d'antefixe de 0,5 mm).
	const auto countRefusal = [&](int antefixIntervals) {
		const MonumentData d = EmbeddedMonument("temple-parthenon");
		PeristyleLayout peristyle = p.layout.peristyle;
		peristyle.flankSpacing = 4e-3;
		GreekRoofTileSettings t = *MonumentRoofTileSettings(d);
		t.rowCount = 2;
		t.tileRows = 1;
		t.antefixIntervals = antefixIntervals;
		GreekRoofEavesSettings v = *MonumentRoofEavesSettings(d);
		v.antefixPlinthWidth = 5e-4;
		return ThrownBy([&] { ValidateGreekRoofEavesSettings(v, t, p.pediment, p.entablature, peristyle); });
	};
	EXPECT_EQ(countRefusal(kRoofTileMaxCount / 2), std::string());
	EXPECT_EQ(countRefusal(kRoofTileMaxCount / 2 + 1),
	          "Couverture : 'roof.tiles.antefixIntervals' donne n = rowCount x antefixIntervals / tileRows = " +
	              std::to_string(kRoofTileMaxCount + 2) + " intervalles d'antefixes, > " + std::to_string(kRoofTileMaxCount));
	// Antefixes voisins : largeur au plus l'intervalle flankSpacing / 4, exclu.
	const double interval = p.layout.peristyle.flankSpacing / 4.0;
	EXPECT_TRUE(has(EavesRefusal([&](E &v, T &) { v.antefixPlinthWidth = interval; }), e + "antefixPlinthWidth' doit etre <"));
	EXPECT_EQ(EavesRefusal([&](E &v, T &) { v.antefixPlinthWidth = std::nextafter(interval, 0.0); }), std::string());
}

// CG-25 : gardes en float, a la construction seulement ; chacune refusee la ou la validation admet.
TEST(TEST_cgarchi_classical_roof, a_float_degenerate_eaves_is_refused_only_when_built)
{
	using E = GreekRoofEavesSettings;
	using T = GreekRoofTileSettings;
	auto has = [](const std::string &message, const std::string &part) { return message.rfind(part, 0) == 0; };
	const std::string e = "Egout : 'roof.eaves.";
	EXPECT_EQ(EavesBuildRefusal([](E &, T &) {}), std::string());
	EXPECT_EQ(CutTilesBuildRefusal([](E &, T &) {}), std::string());
	const auto face = [](E &v, T &) { v.face = 1e-9; };
	EXPECT_EQ(EavesRefusal(face), std::string());
	EXPECT_TRUE(has(EavesBuildRefusal(face), e + "face' met le dessus de la face"));
	// Dos de la bande au plus pres de xTop, admis en double : confondu en float, refuse par la bande et par la
	// couverture coupee.
	const ParthenonPediment p = PedimentOfParthenon();
	const double r = p.pediment.rakingRun;
	const MonumentData d = EmbeddedMonument("temple-parthenon");
	const GreekRoofTileSettings tiles = *MonumentRoofTileSettings(d);
	const GreekRoofEavesSettings eaves = *MonumentRoofEavesSettings(d);
	const double backAtTop = SmallestAdmitted(eaves.face + 0.02 / r, eaves.face + 0.04 / r, [&](double back) {
		GreekRoofEavesSettings v = eaves;
		v.back = back;
		v.antefixDepth = 1e-3;
		return ThrownBy([&] { ValidateGreekRoofEavesSettings(v, tiles, p.pediment, p.entablature, p.layout.peristyle); }).empty();
	});
	const auto back = [&](E &v, T &) {
		v.back = backAtTop;
		v.antefixDepth = 1e-3;
	};
	EXPECT_EQ(EavesRefusal(back), std::string());
	EXPECT_TRUE(has(EavesBuildRefusal(back), e + "back' met le dos de la bande sur le pied du comble"));
	EXPECT_TRUE(has(CutTilesBuildRefusal(back), e + "back' met le dos de la bande sur le pied du comble"));
	// Dos de la bande au voisin float de xTop : x distincts, mais bas du dos (montee (xTop - xBack) / r) confondu en
	// float avec le dessus de l'anneau ; refuse par la bande et par la couverture coupee. Admis plus loin, des que le bas
	// du dos quitte le float de zBase (au Parthenon, au meme x float).
	const double xEave = p.layout.peristyle.halfWidth + p.entablature.bands.back().topProjection;
	std::vector<std::array<float, 3>> bandPoints;
	{
		const std::vector<std::unique_ptr<Mesh>> pieces = BuildGreekRoofEavesPieceMeshes(
			eaves, tiles, p.pediment, p.entablature, p.layout.peristyle, p.layout.entablatureFoot);
		const std::vector<float> &v = pieces[0]->GetVertices();
		for (std::size_t k = 0; k + 2 < v.size(); k += 3)
			bandPoints.push_back({v[k], v[k + 1], v[k + 2]});
	}
	const float xTop = BandOf(bandPoints).xTop;
	auto xBackOf = [&](double b) { return static_cast<float>(xEave - (b - eaves.face) * r); };
	auto backAt = [](double b) {
		return [b](E &v, T &) {
			v.back = b;
			v.antefixDepth = 1e-3;
		};
	};
	const double backAtNeighbour = SmallestAdmitted(backAtTop, eaves.face + 0.04 / r, [&](double b) { return xBackOf(b) < xTop; });
	EXPECT_EQ(xBackOf(backAtTop), xTop);
	EXPECT_EQ(xBackOf(backAtNeighbour), std::nextafter(xTop, 0.0f));
	EXPECT_EQ(EavesRefusal(backAt(backAtNeighbour)), std::string());
	EXPECT_TRUE(has(EavesBuildRefusal(backAt(backAtNeighbour)), e + "back' met le bas du dos de la bande sur le dessus de l'anneau (zBase)"));
	EXPECT_TRUE(has(CutTilesBuildRefusal(backAt(backAtNeighbour)), e + "back' met le bas du dos de la bande sur le dessus de l'anneau (zBase)"));
	const double backBuilt = SmallestAdmitted(backAtNeighbour, eaves.face + 0.04 / r,
	                                          [&](double b) { return EavesBuildRefusal(backAt(b)).empty(); });
	EXPECT_GT(backBuilt, backAtNeighbour);
	EXPECT_LE(xBackOf(backBuilt), std::nextafter(xTop, 0.0f));
	EXPECT_EQ(CutTilesBuildRefusal(backAt(backBuilt)), std::string());
	EXPECT_TRUE(has(EavesBuildRefusal(backAt(std::nextafter(backBuilt, 0.0))), e + "back' met le bas du dos de la bande sur le dessus de l'anneau (zBase)"));
	// Un seul calcul du dos : la bande et la couverture coupee refusent et admettent aux memes doubles.
	EXPECT_EQ(CutTilesBuildRefusal(backAt(std::nextafter(backBuilt, 0.0))), EavesBuildRefusal(backAt(std::nextafter(backBuilt, 0.0))));
	std::printf("xTop = %.9g, voisin float atteint pour back = %.17g, admis des back = %.17g (xBack = %.9g)\n", xTop,
	            backAtNeighbour, backBuilt, xBackOf(backBuilt));
	const auto height = [&](E &v, T &) {
		v.antefixPlinthHeight = 1e-9;
		v.antefixHeight = std::nextafter(v.antefixDepth / r, INFINITY);
	};
	EXPECT_EQ(EavesRefusal(height), std::string());
	EXPECT_TRUE(has(EavesBuildRefusal(height), e + "antefixHeight' met le dessus d'un antefixe"));
	const auto depth = [](E &v, T &) { v.antefixDepth = 1e-9; };
	EXPECT_EQ(EavesRefusal(depth), std::string());
	EXPECT_TRUE(has(EavesBuildRefusal(depth), e + "antefixDepth' met le dos d'un antefixe"));
	const auto width = [](E &v, T &) { v.antefixPlinthWidth = 1e-9; };
	EXPECT_EQ(EavesRefusal(width), std::string());
	EXPECT_TRUE(has(EavesBuildRefusal(width), e + "antefixPlinthWidth' confond les bords"));
	const double interval = p.layout.peristyle.flankSpacing / 4.0;
	const auto touching = [&](E &v, T &) { v.antefixPlinthWidth = std::nextafter(interval, 0.0); };
	EXPECT_EQ(EavesRefusal(touching), std::string());
	EXPECT_TRUE(has(EavesBuildRefusal(touching), e + "antefixPlinthWidth' met au contact deux antefixes voisins"));
	EXPECT_EQ(EavesBuildRefusal([&](E &v, T &) { v.antefixPlinthWidth = interval - 1e-3; }), std::string());
	// xTop sur l'avant de l'anneau : la plus petite saillie du couronnement admise par le fronton.
	const double topProjection = SmallestAdmitted(p.entablature.bands.back().topProjection - 0.04,
	                                              p.entablature.bands.back().topProjection, [&](double x) {
		GreekEntablatureSettings en = p.entablature;
		en.bands.back().topProjection = x;
		return ThrownBy([&] {
			       BuildGreekRoofEavesPieceMeshes(eaves, tiles, p.pediment, en, p.layout.peristyle, p.layout.entablatureFoot);
		       }).rfind("Fronton : 'pediment.rakingRun'", 0) != 0;
	});
	EXPECT_TRUE(has(ThrownBy([&] {
		                GreekEntablatureSettings en = p.entablature;
		                en.bands.back().topProjection -= 0.04;
		                BuildGreekRoofEavesPieceMeshes(eaves, tiles, p.pediment, en, p.layout.peristyle, p.layout.entablatureFoot);
	                }),
	                "Fronton : 'pediment.rakingRun'"));
	GreekEntablatureSettings flush = p.entablature;
	flush.bands.back().topProjection = topProjection;
	EXPECT_EQ(ThrownBy([&] { ValidateGreekRoofEavesSettings(eaves, tiles, p.pediment, flush, p.layout.peristyle); }), std::string());
	const std::string flushRefusal = ThrownBy([&] {
		BuildGreekRoofEavesPieceMeshes(eaves, tiles, p.pediment, flush, p.layout.peristyle, p.layout.entablatureFoot);
	});
	EXPECT_TRUE(has(flushRefusal, "Egout : le pied du comble (xTop) atteint l'avant de l'anneau")) << flushRefusal << " "
		<< topProjection << " " << p.entablature.bands.back().topProjection;
}

// CG-25 et PE10 : compte des faces du temple, egout compris ; l'egout demande la couverture des pans ; ses refus
// remontent du temple ; une garde en float n'est vue qu'a la construction (CountTempleMeshFaces, BuildTempleMesh).
TEST(TEST_cgarchi_classical_roof, the_temple_refuses_eaves_without_roof_tiles_and_degenerate_eaves_when_built)
{
	const MonumentData d = EmbeddedMonument("temple-parthenon");
	TempleSettings t = MonumentTempleSettings(d);
	t.roofTiles = MonumentRoofTileSettings(d);
	t.roofEaves = MonumentRoofEavesSettings(d);
	EXPECT_EQ(ThrownBy([&] { LayoutTemple(t); }), std::string());
	// Le compte des faces, sans assemblage, est celui du maillage, egout compris.
	EXPECT_EQ(CountTempleMeshFaces(t), static_cast<std::size_t>(BuildTempleMesh(t)->GetNFaces()));
	TempleSettings noTiles = t;
	noTiles.roofTiles.reset();
	EXPECT_NE(ThrownBy([&] { LayoutTemple(noTiles); }).find("Temple : 'roofEaves' demande 'roofTiles'"), std::string::npos);
	TempleSettings wrong = t;
	wrong.roofEaves->back = wrong.roofEaves->face;
	EXPECT_NE(ThrownBy([&] { LayoutTemple(wrong); }).find("Egout : 'roof.eaves.back'"), std::string::npos);
	TempleSettings rows = t;
	rows.roofTiles->rowCount = 94;
	EXPECT_NE(ThrownBy([&] { LayoutTemple(rows); }).find("Couverture : 'roof.tiles.rowCount' doit donner"), std::string::npos);
	TempleSettings degenerate = t;
	degenerate.roofEaves->face = 1e-9;
	EXPECT_EQ(ThrownBy([&] { ValidateTempleSettings(degenerate); }), std::string());
	EXPECT_EQ(ThrownBy([&] { LayoutTemple(degenerate); }), std::string());
	const std::string refusal = "Egout : 'roof.eaves.face' met le dessus de la face";
	EXPECT_EQ(ThrownBy([&] { CountTempleMeshFaces(degenerate); }).rfind(refusal, 0), 0u);
	EXPECT_EQ(ThrownBy([&] { BuildTempleMesh(degenerate); }).rfind(refusal, 0), 0u);
}

// PA-73 a PA-75, PE10, P10-18 a P10-22 : bandes et antefixes en fin de maillage ; adresses, comptes, fermeture ;
// bande sur l'anneau et le pan, aux sommets du pied du comble et du pied de la couche au bit pres ; antefixes au pas,
// face dans le plan X_e, dessous sur le dessus de la bande ; vide de 0,3535 entre l'antefixe et les couvre-joints.
TEST(TEST_cgarchi_classical_roof, the_parthenon_builds_its_eaves_last)
{
	const MonumentData d = EmbeddedMonument("temple-parthenon");
	const MonumentBuild b = BuildMonumentMesh(d);
	const GreekRoofTileSettings tiles = *MonumentRoofTileSettings(d);
	const GreekRoofEavesSettings eaves = *MonumentRoofEavesSettings(d);
	const std::size_t layer0 = 639u, cover0 = layer0 + 2u, band0 = cover0 + static_cast<std::size_t>(tiles.rowCount - 1);
	const std::size_t antefix0 = band0 + 2u, perFlank = AntefixCount(tiles) / 2u;
	EXPECT_EQ(perFlank, 63u);
	ASSERT_EQ(b.parts.size(), antefix0 + 2u * perFlank);
	for (std::size_t k = band0; k < b.parts.size(); ++k)
	{
		const TempleMeshPart &part = b.parts[k];
		const bool band = k < antefix0;
		const bool right = band ? k == band0 : k - antefix0 < perFlank;
		EXPECT_EQ(part.address.element, band ? TempleElement::EavesBand : TempleElement::Antefix) << k;
		EXPECT_EQ(part.address.side, right ? PeristyleSide::Right : PeristyleSide::Left) << k;
		EXPECT_EQ(part.address.index, band ? 0 : static_cast<int>((k - antefix0) % perFlank)) << k;
		EXPECT_EQ(part.vertexCount, band ? 10u : 8u) << k;
		EXPECT_EQ(part.faceCount, band ? 16u : 12u) << k;
		const Mesh piece = PieceOf(*b.mesh, part);
		MeshValidationOptions options;
		options.expectedComponents = 1u;
		const MeshValidationReport r = ValidateMesh(piece, options);
		EXPECT_TRUE(r.IsValid()) << k;
		EXPECT_GT(r.signedVolume, 0.0) << k;
	}

	const ParthenonPediment pp = PedimentOfParthenon();
	const double rr = pp.pediment.rakingRun;
	const double yT = pp.layout.peristyle.halfDepth + pp.pediment.tympanumFace;
	const double xEave = pp.layout.peristyle.halfWidth + pp.entablature.bands.back().topProjection;
	const double depth = (eaves.back - eaves.face) * rr;
	std::set<std::array<float, 3>> comble;
	for (const TempleMeshPart &p : b.parts)
		if (p.address.element == TempleElement::Roof)
			for (const std::array<float, 3> &q : PointsOf(*b.mesh, p))
				comble.insert(q);
	const std::vector<std::array<float, 3>> right = PointsOf(*b.mesh, b.parts[band0]);
	const std::vector<std::array<float, 3>> left = PointsOf(*b.mesh, b.parts[band0 + 1]);
	const std::vector<std::array<float, 3>> layer = PointsOf(*b.mesh, b.parts[layer0]);
	// Bouts dans les plans du tympan ; bande gauche, miroir de la droite au bit pres.
	for (const std::array<float, 3> &q : right)
		EXPECT_EQ(std::fabs(q[1]), static_cast<float>(yT));
	std::set<std::array<float, 3>> mirrored;
	for (const std::array<float, 3> &q : left)
		mirrored.insert({-q[0], q[1], q[2]});
	const std::set<std::array<float, 3>> rightPoints(right.begin(), right.end());
	EXPECT_EQ(mirrored, rightPoints);
	const BandPoints s = BandOf(right);
	// Face dans le plan X_e, haute de 0,107 ; dessous sur l'anneau jusqu'au pied du comble, ses sommets au bit pres.
	EXPECT_EQ(s.xFront, static_cast<float>(xEave));
	EXPECT_NEAR(s.zFrontTop - s.zBase, 0.107, 1e-5);
	EXPECT_NEAR(s.xTop, 15.9461405, 1e-5);
	EXPECT_EQ(s.zTopFoot, s.zBase);
	for (const float y : {static_cast<float>(-yT), static_cast<float>(yT)})
	{
		const std::array<float, 3> foot {s.xTop, y, s.zBase}, otherFoot {-s.xTop, y, s.zBase};
		EXPECT_EQ(comble.count(foot), 1u) << y;
		EXPECT_EQ(comble.count(otherFoot), 1u) << y;
	}
	// Dos a la profondeur (back - face) r = 0,5835 depuis X_e, sur le pan ; son bas, le pied de la couche au bit pres.
	EXPECT_NEAR(s.xFront - s.xBack, depth, 1e-5);
	EXPECT_NEAR(depth, 0.583458, 1e-9);
	EXPECT_EQ(s.xBack, layer[1][0]);
	EXPECT_EQ(s.zBackLow, layer[1][2]);
	EXPECT_NEAR(s.zBackLow - s.zBase, (s.xTop - s.xBack) / rr, 1e-5);
	// Epaisseur verticale constante, face + (X_e - xTop) / r = 0,114 ; dessus a la pente du comble.
	EXPECT_NEAR(s.zBackTop - s.zBackLow, 0.107 + (s.xFront - s.xTop) / rr, 1e-5);
	EXPECT_NEAR(s.zBackTop - s.zBackLow, 0.114, 1e-3);
	EXPECT_NEAR((s.zBackTop - s.zFrontTop) / (s.xFront - s.xBack), 1.0 / rr, 1e-6);

	// Axes des couvre-joints larges.
	std::vector<float> wideAxes;
	for (std::size_t k = cover0; k < band0; ++k)
	{
		const std::vector<std::array<float, 3>> q = PointsOf(*b.mesh, b.parts[k]);
		if (q[1][1] - q[0][1] > 0.3f)
			wideAxes.push_back(q[2][1]);
	}
	ASSERT_EQ(wideAxes.size(), 31u);
	const double interval = pp.layout.peristyle.flankSpacing / 4.0;
	for (std::size_t flank = 0; flank < 2; ++flank)
	{
		std::size_t onWide = 0, between = 0;
		const float sign = flank == 0 ? 1.0f : -1.0f;
		for (std::size_t k = 0; k < perFlank; ++k)
		{
			const int j = static_cast<int>(k) - 31;
			const std::vector<std::array<float, 3>> q = PointsOf(*b.mesh, b.parts[antefix0 + flank * perFlank + k]);
			float xMin = INFINITY, xMax = -INFINITY, yMin = INFINITY, yMax = -INFINITY;
			for (const std::array<float, 3> &v : q)
			{
				xMin = std::min(xMin, v[0] * sign);
				xMax = std::max(xMax, v[0] * sign);
				yMin = std::min(yMin, v[1]);
				yMax = std::max(yMax, v[1]);
			}
			EXPECT_EQ(xMax, s.xFront) << flank << " " << j;
			EXPECT_NEAR(xMax - xMin, 0.23, 1e-5) << flank << " " << j;
			EXPECT_NEAR((yMin + yMax) / 2.0, j * interval, 1e-5) << flank << " " << j;
			EXPECT_NEAR(yMax - yMin, 0.356, 1e-5) << flank << " " << j;
			for (std::size_t v = 0; v < 4; ++v)
			{
				if (q[v][0] * sign == s.xFront)
					EXPECT_EQ(q[v][2], s.zFrontTop) << flank << " " << j;
				else
					EXPECT_NEAR(q[v][2], s.zFrontTop + 0.23 / rr, 1e-5) << flank << " " << j;
				EXPECT_NEAR(q[v + 4][2], s.zFrontTop + 0.52, 1e-5) << flank << " " << j;
				EXPECT_EQ(q[v + 4][2], q[4][2]) << flank << " " << j;
			}
			const bool onAWide = std::any_of(wideAxes.begin(), wideAxes.end(),
			                                 [&](float a) { return std::fabs(a - j * interval) < 1e-5; });
			EXPECT_EQ(onAWide, j % 2 == 0) << flank << " " << j;
			(onAWide ? onWide : between) += 1u;
		}
		EXPECT_EQ(onWide, 31u);
		EXPECT_EQ(between, 32u);
	}
	// P10-22 : vide entre le dos de l'antefixe et le bout des couvre-joints, 0,5835 - 0,23.
	EXPECT_NEAR((s.xFront - 0.23) - s.xBack, 0.353458, 1e-5);
}

// P10-19 et R3 : sans l'objet eaves, le Parthenon et son exterieur ont les comptes du lot P10c ; les pieces d'avant la
// couverture sont celles du Parthenon complet au bit pres ; la couverture a memes pieces, memes comptes et memes
// adresses, ses pieds deplaces. L'egalite au bit pres avec P10c est mesuree sur les GLB : avec CG_P10D_GLB=<prefixe>,
// les deux sont ecrits comme par opus, a comparer a 653291ea... et 3b14229f....
TEST(TEST_cgarchi_classical_roof, without_the_eaves_the_parthenon_is_the_p10c_parthenon)
{
	const MonumentData whole = EmbeddedMonument("temple-parthenon");
	MonumentData d = whole;
	d.roof.eaves.reset();
	MonumentBuild b = BuildMonumentMesh(d);
	EXPECT_EQ(b.mesh->GetNVertices(), 1445485u);
	EXPECT_EQ(b.mesh->GetNFaces(), 2872018u);
	ASSERT_EQ(b.parts.size(), 736u);
	EXPECT_EQ(b.parts.back().address.element, TempleElement::CoverTile);
	MonumentBuild e = BuildMonumentMesh(MonumentExterior(d));
	EXPECT_EQ(e.mesh->GetNVertices(), 757553u);
	EXPECT_EQ(e.mesh->GetNFaces(), 1497106u);
	{
		const MonumentBuild w = BuildMonumentMesh(whole);
		ASSERT_GT(w.parts.size(), 736u);
		const TempleMeshPart &first = b.parts[639];
		ASSERT_EQ(w.parts[639].firstVertex, first.firstVertex);
		ASSERT_EQ(w.parts[639].firstFace, first.firstFace);
		const std::vector<float> &bv = b.mesh->GetVertices(), &wv = w.mesh->GetVertices();
		EXPECT_TRUE(std::equal(bv.begin(), bv.begin() + 3 * static_cast<std::ptrdiff_t>(first.firstVertex), wv.begin()));
		bool sameFaces = true;
		for (unsigned f = 0; f < first.firstFace; ++f)
			for (unsigned j = 0; j < 3; ++j)
				sameFaces = sameFaces && b.mesh->GetFaceVertex(f, j) == w.mesh->GetFaceVertex(f, j);
		EXPECT_TRUE(sameFaces);
		for (std::size_t k = 639; k < 736; ++k)
		{
			EXPECT_EQ(w.parts[k].address.element, b.parts[k].address.element) << k;
			EXPECT_EQ(w.parts[k].address.index, b.parts[k].address.index) << k;
			EXPECT_EQ(w.parts[k].vertexCount, b.parts[k].vertexCount) << k;
			EXPECT_EQ(w.parts[k].faceCount, b.parts[k].faceCount) << k;
		}
		// Pied de la couche : en xTop sans egout, au dos de la bande avec lui.
		EXPECT_NEAR(PointsOf(*b.mesh, b.parts[639])[1][0], 15.9461405, 1e-5);
		EXPECT_LT(PointsOf(*w.mesh, w.parts[639])[1][0], PointsOf(*b.mesh, b.parts[639])[1][0] - 0.5f);
	}
	if (const char *prefix = std::getenv("CG_P10D_GLB"))
	{
		b.mesh->scale(1000.0f);
		e.mesh->scale(1000.0f);
		EXPECT_EQ(MeshIO::export_glb(BuildCreaseSplitMesh(*b.mesh, kDefaultCreaseAngleDeg), (std::string(prefix) + "_parthenon.glb").c_str()), 0);
		EXPECT_EQ(MeshIO::export_glb(BuildCreaseSplitMesh(*e.mesh, kDefaultCreaseAngleDeg), (std::string(prefix) + "_exterieur.glb").c_str()), 0);
	}
}

// Plan d'essai de l'egout (HephaistosTileData) : ses cotes dans l'ordre de celles du Parthenon, hauteur verticale de la
// bande comprise ; temoin negatif, une face de 0,0546875 fait passer la bande (+ 0,0089) au-dessus du couvre-joint
// etroit (0,0625).
TEST(TEST_cgarchi_classical_roof, the_test_plan_eaves_follow_the_order_of_the_parthenon)
{
	auto orderOf = [](const MonumentData &d, const GreekRoofEavesSettings &eaves) {
		const TempleLayout layout = LayoutTemple(MonumentTempleSettings(d));
		const GreekPedimentSettings pediment = MonumentPedimentSettings(d);
		const GreekEntablatureSettings entablature = MonumentEntablatureSettings(d);
		const GreekRoofTileSettings tiles = *MonumentRoofTileSettings(d);
		const std::vector<std::unique_ptr<Mesh>> pieces = BuildGreekRoofEavesPieceMeshes(
			eaves, tiles, pediment, entablature, layout.peristyle, layout.entablatureFoot);
		std::vector<std::array<float, 3>> points;
		const std::vector<float> &v = pieces[0]->GetVertices();
		for (std::size_t k = 0; k + 2 < v.size(); k += 3)
			points.push_back({v[k], v[k + 1], v[k + 2]});
		const BandPoints s = BandOf(points);
		std::printf("X_e - xTop = %.9f, r = %.9f, face + (X_e - xTop) / r = %.9f, pas = %.9f, intervalle = %.9f\n",
		            static_cast<double>(s.xFront) - static_cast<double>(s.xTop), pediment.rakingRun,
		            eaves.face + (static_cast<double>(s.xFront) - static_cast<double>(s.xTop)) / pediment.rakingRun,
		            2.0 * layout.peristyle.flankSpacing / 12.0, layout.peristyle.flankSpacing / 4.0);
		std::printf("X_e = %.9g, dos de la bande x = %.9g, profondeur = %.9g\n", s.xFront, s.xBack,
		            static_cast<double>(s.xFront) - static_cast<double>(s.xBack));
		return EaveOrderOf(tiles, eaves, pediment.rakingRun, layout.peristyle.flankSpacing,
		                   static_cast<double>(s.xFront) - static_cast<double>(s.xTop), d.roof.sima.section.h.back());
	};
	const MonumentData parthenon = EmbeddedMonument("temple-parthenon");
	const std::vector<std::string> expected = orderOf(parthenon, *MonumentRoofEavesSettings(parthenon));
	EXPECT_EQ(expected, (std::vector<std::string>{"tileThickness", "simaBack", "rebate", "antefixPlinthHeight", "face",
	                                              "bandHeight", "coverHeight", "wideCoverHeight", "antefixDepth",
	                                              "coverWidth", "back", "wideCoverWidth", "antefixPlinthWidth",
	                                              "antefixHeight", "depth", "pitch", "interval"}));
	const MonumentData plan = HephaistosTileData(true, true);
	EXPECT_EQ(orderOf(plan, *MonumentRoofEavesSettings(plan)), expected);
	GreekRoofEavesSettings high = *MonumentRoofEavesSettings(plan);
	high.face = 0.0546875;
	EXPECT_NE(orderOf(plan, high), expected);
	// Temoin negatif : un dos de la sima de 0,2, au-dessus de la bande, rompt l'ordre.
	MonumentData highSima = plan;
	highSima.roof.sima.section.h[3] = 0.2;
	highSima.roof.sima.section.h[4] = 0.2;
	EXPECT_NE(orderOf(highSima, *MonumentRoofEavesSettings(highSima)), expected);
}

namespace {

// Recouvrements de l'egout, constats de l'instrument par sous-assemblage : bande - anneau et bande - pan du comble
// (C52), bande - dos de la sima a ses bouts (C56), bande - pieds des couvre-joints (C55), antefixe - bande (C53).
struct EavesOverlaps
{
	std::size_t ring = 0, comble = 0, sima = 0, cover = 0, antefix = 0;
};

// Contacts de l'egout (plan 4, section 26.21) : recouvrements sans l'egout inchanges ; la bande ne recouvre que
// l'anneau, le pan du comble, le dos de la sima, les pieds de la couche et des couvre-joints et les antefixes, jamais
// la corniche rampante ; un antefixe ne recouvre que la bande ; 8 recouvrements couche - bande (C55 : les deux
// triangles de chaque bout de la couche contre les deux du dos de la bande) ; bords inchanges ; aretes non manifold
// nouvelles : `added`, par sorte ; sommets non manifold nouveaux : `nonManifoldVertices`. Jonctions en T : 2 bande -
// anneau (arete basse de la face de chaque bande sur l'arete d'avant du dessus de l'anneau, plus longue) ; 4 couche -
// bande (montants du pied de la couche, plus courts, sur les aretes verticales du dos de la bande) ; 1 par antefixe
// (arete basse de sa face sur l'arete haute de la face de la bande) ; `combleTJunctions` comble - bande ; aucune autre.
void ExpectOnlyListedEavesContacts (const TileContacts &c, std::size_t antefixes, std::size_t combleTJunctions,
                                    const EavesOverlaps &overlaps, const std::map<std::string, std::size_t> &added,
                                    std::size_t nonManifoldVertices)
{
	ASSERT_FALSE(c.r1.selfIntersectionTruncated);
	for (const auto &[pair, count] : c.after)
		if (pair.second != TEaves && pair.second != TAntefix)
			EXPECT_EQ(count, c.before.count(pair) ? c.before.at(pair) : 0u) << pair.first << " " << pair.second;
	for (const TileLabel other : {TRing, TRaking, TComble, TSima, TLayer, TCover, TAntefix})
		EXPECT_EQ(TilePairs(c.after, other, TAntefix), 0u) << other;
	EXPECT_EQ(TilePairs(c.after, TRaking, TEaves), 0u);
	EXPECT_EQ(TilePairs(c.after, TEaves, TEaves), 0u);
	EXPECT_EQ(TilePairs(c.after, TLayer, TEaves), 8u);
	EXPECT_EQ(TilePairs(c.after, TRing, TEaves), overlaps.ring);
	EXPECT_EQ(TilePairs(c.after, TComble, TEaves), overlaps.comble);
	EXPECT_EQ(TilePairs(c.after, TSima, TEaves), overlaps.sima);
	EXPECT_EQ(TilePairs(c.after, TCover, TEaves), overlaps.cover);
	EXPECT_EQ(TilePairs(c.after, TEaves, TAntefix), overlaps.antefix);
	EXPECT_EQ(c.r1.Count(MeshDefect::BoundaryEdge), c.r0.Count(MeshDefect::BoundaryEdge));
	EXPECT_EQ(c.r1.Count(MeshDefect::NonManifoldVertex), c.r0.Count(MeshDefect::NonManifoldVertex) + nonManifoldVertices);
	// Sommets non manifold nouveaux : pieds des bandes en xTop, a leurs bouts (bas, |y| = yT, |x| < X_e).
	float xFront = 0.0f, yEnd = 0.0f, zLow = INFINITY;
	for (const std::array<float, 3> &q : c.eavesPoints)
	{
		xFront = std::max(xFront, std::fabs(q[0]));
		yEnd = std::max(yEnd, std::fabs(q[1]));
		zLow = std::min(zLow, q[2]);
	}
	const std::set<std::array<float, 3>> eavesPoints(c.eavesPoints.begin(), c.eavesPoints.end());
	for (const std::array<float, 3> &q : c.nonManifoldVertices1)
		if (!c.nonManifoldVertices0.count(q))
		{
			EXPECT_EQ(eavesPoints.count(q), 1u) << q[0] << " " << q[1] << " " << q[2];
			EXPECT_EQ(q[2], zLow) << q[0] << " " << q[1];
			EXPECT_EQ(std::fabs(q[1]), yEnd) << q[0] << " " << q[1];
			EXPECT_LT(std::fabs(q[0]), xFront) << q[0] << " " << q[1];
		}
	std::map<std::string, std::size_t> found;
	std::size_t total = 0;
	for (const auto &[kind, count] : c.kinds1)
		if (count != (c.kinds0.count(kind) ? c.kinds0.at(kind) : 0u))
		{
			found[kind] = count - (c.kinds0.count(kind) ? c.kinds0.at(kind) : 0u);
			total += found[kind];
		}
	EXPECT_EQ(found, added);
	EXPECT_EQ(c.r1.Count(MeshDefect::NonManifoldEdge), c.r0.Count(MeshDefect::NonManifoldEdge) + total);
	EXPECT_EQ(TJunctionsOf(c, TRing, TEaves), 2u);
	EXPECT_EQ(TJunctionsOf(c, TLayer, TEaves), 4u);
	EXPECT_EQ(TJunctionsOf(c, TEaves, TAntefix), antefixes);
	EXPECT_EQ(TJunctionsOf(c, TComble, TEaves), combleTJunctions);
	std::size_t listed = 0;
	for (const auto &[pair, count] : c.tJunctions)
		listed += count;
	EXPECT_EQ(listed, 2u + 4u + antefixes + combleTJunctions);
}

// Arete non manifold nouvelle, comble en tranches : les deux pieds du dessous de la couche, aussi aretes du bas du dos
// de la bande (dessous et bout de la couche, dos et dessous de la bande).
const std::map<std::string, std::size_t> kEavesEdges {{"pied dessous", 2u}};

// Comble d'une piece : en plus, ses deux aretes de pied, aussi aretes de la bande en xTop (x = +-xTop, z = zBase).
const std::map<std::string, std::size_t> kOnePieceCombleEavesEdges {{"bande en xTop", 2u}, {"pied dessous", 2u}};

} // namespace

// Contacts de l'egout au plan d'essai, comble en tranches (9) : 94 antefixes ; 2 jonctions en T par tranche du comble
// (ses pieds sur l'arete de la bande en xTop). Sommets non manifold nouveaux : 4, les pieds des bandes en xTop a leurs
// bouts, ou se touchent la bande et la tranche d'about. Recouvrements : constats de l'instrument ; bande - sima : 18,
// comme au Parthenon (dos de la sima sous la bande).
TEST(TEST_cgarchi_classical_roof, the_test_plan_eaves_touch_only_through_their_listed_contacts)
{
	const unsigned eaves = MaskOf(TEaves) | MaskOf(TAntefix);
	const TileContacts c = ClassifyTileContacts(HephaistosWithTiles(true, true), eaves, eaves);
	EXPECT_EQ(c.combleParts, 9u);
	ExpectOnlyListedEavesContacts(c, 94u, 2u * c.combleParts, {8u, 71u, 18u, 208u, 236u}, kEavesEdges, 4u);
	EXPECT_EQ(c.r0.Count(MeshDefect::NonManifoldEdge), 18u);
}

// Contacts de l'egout au plan d'essai sans plafonds, comble d'une piece : ses aretes de pied sont celles de la bande en
// xTop, aucune jonction en T comble - bande ; aucun sommet non manifold nouveau. Recouvrements : constats.
TEST(TEST_cgarchi_classical_roof, the_test_plan_eaves_on_a_one_piece_comble_touch_only_through_their_listed_contacts)
{
	const unsigned eaves = MaskOf(TEaves) | MaskOf(TAntefix);
	const TileContacts c = ClassifyTileContacts(HephaistosWithTiles(false, true), eaves, eaves);
	EXPECT_EQ(c.combleParts, 1u);
	ExpectOnlyListedEavesContacts(c, 94u, 0u, {8u, 6u, 18u, 208u, 236u}, kOnePieceCombleEavesEdges, 0u);
}

// Contacts de l'egout au Parthenon, comble en 7 tranches : 126 antefixes, 14 jonctions en T comble - bande ;
// recouvrements et sommets non manifold nouveaux : constats de l'instrument.
TEST(TEST_cgarchi_classical_roof, the_only_overlaps_of_the_eaves_are_their_listed_contacts)
{
	const unsigned eaves = MaskOf(TEaves) | MaskOf(TAntefix);
	const TileContacts c = ClassifyTileContacts(BuildMonumentMesh(EmbeddedMonument("temple-parthenon")), eaves, eaves);
	EXPECT_EQ(c.combleParts, 7u);
	ExpectOnlyListedEavesContacts(c, 126u, 2u * c.combleParts, {4u, 55u, 18u, 328u, 352u}, kEavesEdges, 4u);
	EXPECT_EQ(c.r0.Count(MeshDefect::NonManifoldEdge), 20u);
}

// Couverture coupee (PA-74), egout construit mais hors des deux assemblages : contacts de la couche et des couvre-joints
// avec le comble, la sima et entre eux (C49 a C51, C54), 3 jonctions en T par couvre-joint. Le pied de la couche est
// sur le pan, en dedans de xTop : seul le faite d'une tranche du comble touche la couche en T (1 par tranche, 3 sans
// egout) ; 4 des 6 jonctions couche - sima sont comptees contre l'arete commune a la corniche rampante, au comble et
// a la sima (lit de la sima sur le pan), plus longue que le dessous d'about de la couche coupee. Sommets non manifold
// nouveaux, constat de l'instrument : 2, les coins du dessous de la couche au faite, a ses bouts (x = 0, |y| = yT),
// avec un comble en tranches seulement. Recouvrements couche - comble : constats de l'instrument (70 sans egout).
TEST(TEST_cgarchi_classical_roof, the_test_plan_cut_tiles_touch_only_through_their_listed_contacts)
{
	const unsigned tiles = MaskOf(TLayer) | MaskOf(TCover), eaves = MaskOf(TEaves) | MaskOf(TAntefix);
	const TileContacts c = ClassifyTileContacts(HephaistosWithTiles(true, true), tiles, tiles, eaves);
	EXPECT_EQ(c.combleParts, 9u);
	ExpectOnlyListedTileContacts(c, 71u, c.combleParts, kMitreEdges, 2u, 4u);
	EXPECT_EQ(TilePairs(c.after, TComble, TLayer), 71u);
}

// Plan d'essai sans plafonds, couverture coupee : le pied de la couche quitte les aretes du pan du comble d'une piece
// (ni pied ni diagonale non manifold, a la difference de P10c) ; aucune jonction en T couche - comble ; recouvrements
// couche - comble : constat (0 sans egout).
TEST(TEST_cgarchi_classical_roof, the_test_plan_cut_tiles_on_a_one_piece_comble_touch_only_through_their_listed_contacts)
{
	const unsigned tiles = MaskOf(TLayer) | MaskOf(TCover), eaves = MaskOf(TEaves) | MaskOf(TAntefix);
	const TileContacts c = ClassifyTileContacts(HephaistosWithTiles(false, true), tiles, tiles, eaves);
	EXPECT_EQ(c.combleParts, 1u);
	ExpectOnlyListedTileContacts(c, 71u, 0u, kMitreEdges, 0u, 4u);
	EXPECT_EQ(TilePairs(c.after, TComble, TLayer), 6u);
}

// Memes contacts au Parthenon avec l'egout : 95 couvre-joints, 285 jonctions en T couche - couvre-joint, 7 couche -
// comble (faites des tranches) ; recouvrements couche - comble : constat (54 sans egout).
TEST(TEST_cgarchi_classical_roof, the_only_overlaps_of_the_cut_tiles_are_their_listed_contacts)
{
	const unsigned tiles = MaskOf(TLayer) | MaskOf(TCover), eaves = MaskOf(TEaves) | MaskOf(TAntefix);
	const TileContacts c = ClassifyTileContacts(BuildMonumentMesh(EmbeddedMonument("temple-parthenon")), tiles, tiles, eaves);
	EXPECT_EQ(c.combleParts, 7u);
	ExpectOnlyListedTileContacts(c, 95u, c.combleParts, kMitreEdges, 2u, 4u);
	EXPECT_EQ(TJunctionsOf(c, TLayer, TCover), 285u);
	EXPECT_EQ(TilePairs(c.after, TComble, TLayer), 55u);
}
