// Eglise gothique au catalogue (« Gothic Church », parameterized_gothic_church.h) et sa piece imprimee (gothic_church_print.h).
//
//   la forme a les parametres, les bornes et les defauts de la grammaire ; un refus vide le maillage et se nomme ;
//   a l'impression, vitrages retires, charpente retiree sous 0,8 mm, voutains epaissis vers le haut, le reste signale ;
//   la forme et son maillage ne changent pas.

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include <cgarchi/gothic_church_print.h>
#include <cgarchi/gothic_parametric_catalog.h>
#include <cgarchi/parameterized_gothic_church.h>
#include <cgarchi/romanesque_materials.h>
#include <cgarchi/shape_grammar_core_language.h>
#include <cgarchi/shape_grammar_gothic.h>

#include "../src/cgmesh/mesh.h"
#include "gothic_church_checks.h"
#include "gothic_print_checks.h"
#include "gothic_vault_checks.h"

namespace sg = cgarchi::shape_grammar;
namespace gc = gothic_checks;
using cgarchi::PrintFormat;
using cgarchi::PrintOptions;
using Church = cgarchi::ParameterizedGothicChurch;

namespace
{

PrintOptions At (double scale, bool relief = false)
{
	PrintOptions options;
	options.relief = relief;
	options.sizes.scale = scale;
	return options;
}

std::string Joined (const std::vector<std::string> &notes)
{
	std::string text;
	for (const std::string &note : notes)
		text += note + "\n";
	return text;
}

std::set<std::string> MattersOf (const Mesh &mesh)
{
	std::set<std::string> names;
	for (unsigned int i = 0; i < mesh.GetNMaterials (); ++i)
		names.insert (mesh.GetMaterial (i)->GetName ());
	return names;
}

// Part des dessous de voutain visibles sur moins de `least` metres de matiere.
double ThinShare (const gc::Model &m, double least)
{
	const gc::Solids solids (m);
	double thin = 0.0, visible = 0.0;
	for (const gc::VaultRange &v : gc::VaultsOf (m))
		for (std::size_t w = 0; w < v.Webs (); ++w)
		{
			const gc::Thickness t = gc::ThicknessOf (solids, m.pieces[v.Web (w)], least);
			thin += t.thin;
			visible += t.visible;
		}
	EXPECT_GT (visible, 100.0);
	return thin / visible;
}

} // namespace

TEST (TEST_cgarchi_gothic_church_shape, the_catalogue_entry_mirrors_the_grammar)
{
	const auto &shapes = cgarchi::GothicParametricShapes ();
	const auto entry = std::find_if (shapes.begin (), shapes.end (), [] (const ParametricShapeEntry &e) { return std::string (e.id) == "shape.gothic.church"; });
	ASSERT_NE (entry, shapes.end ());
	EXPECT_STREQ (entry->name, "Gothic Church");
	EXPECT_STREQ (entry->category, "gothic");
	std::unique_ptr<IParameterized> made = entry->make ();
	auto *church = dynamic_cast<Church *> (made.get ());
	ASSERT_NE (church, nullptr);
	EXPECT_EQ (church->LastError (), "");
	EXPECT_EQ (church->PieceCount (), 2051u);
	EXPECT_EQ (church->GetMesh ()->GetNFaces (), 109332u);

	const sg::Instance byDefault = sg::Instantiate (sg::GothicChurchGrammar (), {});
	EXPECT_EQ (cgarchi::GothicChurchGrammarParameters (Church::Settings ()), byDefault.parameters);
	EXPECT_EQ (church->GetParameters ().size (), byDefault.parameters.size ());
	sg::MeshSink sink;
	sg::Derive (byDefault, sink);
	EXPECT_EQ (church->GetMesh ()->GetVertices (), sink.Vertices ());

	// Bornes de la forme : admises par la grammaire, refusees juste au-dela.
	const auto domain = [] (const char *name, const std::string &value) {
		try { sg::Instantiate (sg::GothicChurchGrammar (), {{name, value}}); }
		catch (const sg::GrammarError &e) { return e.Category () != sg::ErrorCategory::ParametreDomaine; }
		return true;
	};
	for (const Church::FloatRange &r : Church::FloatRanges ())
	{
		EXPECT_TRUE (domain (r.grammar, std::to_string (r.min)) && domain (r.grammar, std::to_string (r.max))) << r.name;
		EXPECT_FALSE (domain (r.grammar, std::to_string (r.min - 0.005f)) || domain (r.grammar, std::to_string (r.max + 0.005f))) << r.name;
	}
	for (const Church::IntRange &r : Church::IntRanges ())
	{
		EXPECT_TRUE (domain (r.grammar, std::to_string (r.min)) && domain (r.grammar, std::to_string (r.max))) << r.name;
		EXPECT_FALSE (domain (r.grammar, std::to_string (r.min - 1)) || domain (r.grammar, std::to_string (r.max + 1))) << r.name;
	}
	for (const Church::EnumRange &r : Church::EnumRanges ())
	{
		EXPECT_EQ (r.choices.size (), r.values.size ()) << r.name;
		for (const std::string &value : r.values)
			EXPECT_TRUE (domain (r.grammar, value)) << r.name << " " << value;
	}
}

TEST (TEST_cgarchi_gothic_church_shape, the_shape_applies_its_parameters_and_reports_refusals)
{
	Church church;
	const std::size_t count = church.GetParameters ().size ();
	for (std::size_t i = 0; i < count; ++i)
	{
		Church fresh, changed;
		// Un seul arc-boutant ne lit pas les reglages de celui du bas.
		if (church.GetParameters ()[i].GetName ().rfind ("Lower flyer", 0) == 0)
			for (Church *c : {&fresh, &changed})
			{
				Church::Settings two;
				two.flyerTiers = 1;
				c->SetSettings (two);
				c->Regenerate ();
				ASSERT_EQ (c->LastError (), "");
			}
		std::vector<Parameter> parameters = changed.GetParameters ();
		Parameter &p = parameters[i];
		if (p.GetType () == Parameter::FLOAT)
			p.SetFloat (p.GetFloat () + 0.01f * (p.GetFloat () < 0.5f * (p.GetMinFloat () + p.GetMaxFloat ()) ? 1.f : -1.f));
		else
			p.SetInt (p.GetInt () == 0 ? 1 : p.GetInt () - 1);
		const bool matters = p.GetName () == "Materials";
		changed.Regenerate ();
		EXPECT_EQ (changed.LastError (), "") << p.GetName ();
		if (!matters)
			EXPECT_NE (changed.GetMesh ()->GetVertices (), fresh.GetMesh ()->GetVertices ()) << p.GetName ();
	}

	Church::Settings s;
	s.triforiumFloor = 0.45f;
	church.SetSettings (s);
	church.Regenerate ();
	EXPECT_EQ (church.GetMesh ()->GetNFaces (), 0u);
	EXPECT_EQ (church.PieceCount (), 0u);
	EXPECT_EQ (church.LastError ().find ("contrainte (triforium) : "), 0u) << church.LastError ();
	EXPECT_NE (church.LastError ().find ("voute du bas-cote plus haute que le sol du triforium"), std::string::npos);

	s.triforiumFloor = std::numeric_limits<float>::quiet_NaN ();
	s.segments = 1 << 20;
	s.lancets = 9;
	s.materials = -4;
	church.SetSettings (s);
	church.Regenerate ();
	EXPECT_EQ (church.LastError (), "");
	EXPECT_EQ (church.GetSettings ().triforiumFloor, 0.48f);
	EXPECT_EQ (church.GetSettings ().segments, 64);
	EXPECT_EQ (church.GetSettings ().lancets, 3);
	EXPECT_EQ (church.GetSettings ().materials, 0);
	EXPECT_EQ (cgarchi::GothicChurchGrammarParameters (church.GetSettings ()).at ("lancettes"), "1");
}

TEST (TEST_cgarchi_gothic_church_shape, the_shape_carries_the_matters_of_the_pieces)
{
	Church church;
	EXPECT_EQ (MattersOf (*church.GetMesh ()), (std::set<std::string> {"ardoise", "bois", "dallage", "enduit", "moellon", "pierre_taillee"}));
	Church::Settings s;
	s.glazing = 0;
	s.roofFraming = 1;
	church.SetSettings (s);
	church.Regenerate ();
	EXPECT_EQ (MattersOf (*church.GetMesh ()), (std::set<std::string> {"ardoise", "dallage", "enduit", "fer", "moellon", "pierre_taillee", "verre"}));
	s.materials = 1;
	church.SetSettings (s);
	church.Regenerate ();
	EXPECT_EQ (church.GetMesh ()->GetNMaterials (), 0u);
}

TEST (TEST_cgarchi_gothic_church_shape, the_print_settings_follow_the_scale)
{
	const auto plan = [] (const sg::GrammarParameters &given, double scale) { return cgarchi::PlanGothicPrint (given, scale); };
	const auto at100 = plan ({{"charpente", "non"}}, 100);
	EXPECT_TRUE (at100.notes.empty ()) << Joined (at100.notes);
	EXPECT_EQ (at100.grammar, sg::GothicChurchGrammar ());
	EXPECT_EQ (at100.parameters, sg::Instantiate (sg::GothicChurchGrammar (), {{"charpente", "non"}}).parameters);

	const auto glazed = plan ({{"vitrages", "oui"}}, 100);
	EXPECT_EQ (glazed.parameters.at ("vitrages"), "non");
	EXPECT_EQ (glazed.parameters.at ("charpente"), "non");
	ASSERT_EQ (glazed.notes.size (), 2u) << Joined (glazed.notes);
	EXPECT_NE (glazed.notes[0].find ("vitrages et barlotieres retires"), std::string::npos);
	// Le motif de la charpente vaut a toute echelle : aucune n'y est dite trop mince.
	for (const double scale : {1.0, 50.0, 100.0, 113.0, 200.0, 1000.0})
	{
		const auto framed = plan ({}, scale);
		EXPECT_EQ (framed.parameters.at ("charpente"), "non") << scale;
		ASSERT_FALSE (framed.notes.empty ()) << scale;
		EXPECT_EQ (framed.notes[0], "charpente retiree a toute echelle : elle ne se voit que par les jours de la facade") << scale;
	}

	const auto at200 = plan ({}, 200);
	EXPECT_NEAR (std::stod (at200.parameters.at ("voutain")), 0.16, 1e-9);
	ASSERT_EQ (at200.notes.size (), 3u) << Joined (at200.notes);
	EXPECT_NE (at200.notes[1].find ("voutains epaissis de 0.12 a 0.16 m"), std::string::npos);
	EXPECT_EQ (at200.notes[2], "toit de la nef epaissi par-dessous de 0.132 a 0.16 m, soit 0.8 mm imprimes");

	// La limite est a 0,8 mm : voutains du 1/150, toit du 1/165,6 ; au plus 0,20 m, soit le 1/250.
	EXPECT_EQ (plan ({}, 150).parameters.at ("voutain"), "0.12");
	EXPECT_EQ (plan ({}, 151).parameters.at ("voutain"), "0.1208");
	EXPECT_EQ (Joined (plan ({}, 165).notes).find ("toit"), std::string::npos);
	EXPECT_NE (Joined (plan ({}, 166).notes).find ("toit de la nef epaissi"), std::string::npos);
	EXPECT_EQ (Joined (plan ({}, 250).notes).find ("toit de la nef 0."), std::string::npos);
	EXPECT_NE (Joined (plan ({}, 251).notes).find ("voutains 0.797 mm, toit de la nef 0.797 mm"), std::string::npos) << Joined (plan ({}, 251).notes);
	const auto at400 = plan ({}, 400);
	EXPECT_EQ (at400.parameters.at ("voutain"), "0.2");
	EXPECT_NE (Joined (at400.notes).find ("par-dessous de 0.132 a 0.2 m, soit 0.5 mm"), std::string::npos) << Joined (at400.notes);
	EXPECT_NE (at400.notes.back ().find ("voutains 0.5 mm, toit de la nef 0.5 mm"), std::string::npos) << Joined (at400.notes);
	EXPECT_NE (at400.notes.back ().find ("meneaux 0.4 mm"), std::string::npos) << Joined (at400.notes);

	EXPECT_NE (at400.notes.back ().find ("colonnettes 0.55 mm, ogives 0.57 mm"), std::string::npos) << Joined (at400.notes);
	EXPECT_EQ (Joined (plan ({}, 274).notes).find ("colonnettes"), std::string::npos);
	EXPECT_NE (Joined (plan ({}, 276).notes).find ("colonnettes"), std::string::npos);
	EXPECT_EQ (Joined (plan ({}, 287).notes).find ("ogives"), std::string::npos);
	EXPECT_NE (Joined (plan ({}, 288).notes).find ("ogives"), std::string::npos);

	// Ce qui est sous le seuil s'ecrit sous le seuil, et deux epaisseurs differentes s'ecrivent differentes.
	EXPECT_NE (Joined (plan ({}, 150.1).notes).find ("voutains epaissis de 0.12 a 0.1201 m, soit 0.8 mm"), std::string::npos) << Joined (plan ({}, 150.1).notes);
	EXPECT_NE (Joined (plan ({}, 251).notes).find ("a 0.2 m, soit 0.797 mm"), std::string::npos) << Joined (plan ({}, 251).notes);
	for (double scale = 100.0; scale < 420.0; scale += 0.3)
		for (const std::string &note : plan ({}, scale).notes)
		{
			if (note.rfind ("sous 0.8 mm", 0) == 0)
				EXPECT_EQ (note.find (" 0.8 mm", 6), std::string::npos) << scale << " " << note;
		}
	// Le verre se retire aussi la ou il s'imprimerait.
	EXPECT_EQ (plan ({{"vitrages", "oui"}}, 1).notes.at (0), "vitrages et barlotieres retires a toute echelle : 10 et 22 mm imprimes");

	// Une voute epaissie qui ne tient plus sous le triforium : refus, et sa cause.
	const sg::GrammarParameters tight = {{"voutain", "0.1"}, {"triforium", "0.4715"}};
	EXPECT_NO_THROW (plan (tight, 100));
	try
	{
		plan (tight, 200);
		FAIL ();
	}
	catch (const sg::GrammarError &e)
	{
		EXPECT_EQ (e.Subject (), "triforium");
		EXPECT_NE (std::string (e.what ()).find ("une fois les voutains epaissis de 0.1 a 0.16 m pour l'impression au 1/200"), std::string::npos) << e.what ();
	}
	EXPECT_THROW (plan ({}, 0), std::invalid_argument);
	EXPECT_THROW (plan ({{"triforium", "0.45"}}, 100), sg::GrammarError);
}

// L'epaisseur annoncee des voutains est celle de la piece, sondee a part ; rien n'est annonce des 0,8 mm.
TEST (TEST_cgarchi_gothic_church_shape, the_thinnest_web_is_measured_on_the_piece)
{
	const std::string label = "voutains de ";
	for (const auto &[given, scale] : std::vector<std::pair<sg::GrammarParameters, double>> {
	         {{}, 100}, {{}, 130}, {{}, 200}, {{{"segments", "16"}}, 200}, {{{"voutain", "0.18"}, {"brisure", "0.7"}}, 180}, {{{"largeur", "14.7"}, {"elancement", "1.9"}}, 260}})
	{
		sg::GrammarParameters params = given;
		params["travees"] = "3";
		const cgarchi::GothicPrintPlan plan = cgarchi::PlanGothicPrint (params, scale);
		const gc::Model m = gc::ModelOf (plan.grammar, plan.parameters);
		const gc::Solids solids (m);
		const double limit = 0.8 * scale / 1000.0;
		double probed = 1.25 * limit;
		for (const gc::VaultRange &v : gc::VaultsOf (m))
			for (std::size_t w = 0; w < v.Webs (); ++w)
				probed = gc::LeastUnder (solids, m.pieces[v.Web (w)], probed, 24);
		const std::vector<std::string> notes = cgarchi::DeriveGothicChurchForPrint (params, At (scale)).notes;
		const auto note = std::find_if (notes.begin (), notes.end (), [&] (const std::string &n) { return n.rfind (label, 0) == 0; });
		ASSERT_EQ (note != notes.end (), probed < limit) << scale << "\n" << Joined (notes);
		if (note != notes.end ())
		{
			// La sonde, a pas fini, ne trouve jamais moins.
			const double printed = std::stod (note->substr (label.size ())), found = probed * 1000.0 / scale;
			EXPECT_LT (printed, found + 0.005) << scale;
			EXPECT_GT (printed, found - 0.03) << scale;
		}
	}
}

// Toit de la nef imprime : le dessus ne bouge pas, le dessous descend, sans toucher les voutes ni partager un plan avec une autre piece.
TEST (TEST_cgarchi_gothic_church_shape, the_thickened_roof_grows_downwards_only)
{
	for (const auto &[slope, scale] : {std::pair {"1.6", 200.0}, std::pair {"1.19", 250.0}, std::pair {"2.15", 250.0}, std::pair {"2.15", 400.0}})
	{
		const sg::GrammarParameters params = {{"travees", "3"}, {"comble", slope}, {"teteRampant", "0.7"}};
		const cgarchi::GothicPrintPlan plan = cgarchi::PlanGothicPrint (params, scale);
		const gc::Model shown = gc::ModelOf (sg::GothicChurchGrammar (), plan.parameters), printed = gc::ModelOf (plan.grammar, plan.parameters);
		ASSERT_EQ (shown.pieces.size (), printed.pieces.size ());
		const double thick = std::min (0.8 * scale / 1000.0, 0.2), sink = thick * std::hypot (1.0, std::stod (slope)) - 0.25;
		EXPECT_GT (sink, 0.0);
		std::size_t roofs = 0;
		for (std::size_t i = 0; i < shown.pieces.size (); ++i)
		{
			const gc::Piece &a = shown.pieces[i], &b = printed.pieces[i];
			if (a.terminal != "gothique.croupe")
			{
				EXPECT_EQ (a.v, b.v) << a.terminal;
				continue;
			}
			++roofs;
			EXPECT_EQ (gc::Defect (b), "");
			ASSERT_EQ (a.v.size (), 16u);
			for (std::size_t k = 0; k < 16; ++k)
				EXPECT_NEAR (a.v[k][2] - b.v[k][2], k < 8 ? 0.0 : sink, 1e-5) << k;
			EXPECT_NEAR ((b.v[7][2] - b.v[15][2]) / std::hypot (1.0, std::stod (slope)), thick, 1e-5);
			// Les sommets des voutes restent sous le toit : aucun n'y est, et chacun a le toit au-dessus de lui.
			gc::Model alone;
			alone.pieces = {b};
			const gc::Solids roof (alone);
			for (const gc::VaultRange &v : gc::VaultsOf (printed))
				for (std::size_t p = v.first; p < v.first + v.Size (); ++p)
					for (const gc::V3 &q : printed.pieces[p].v)
						EXPECT_EQ (roof.At ({q[0] + 1e-4, q[1] + 2e-4, q[2]}), 0);
		}
		EXPECT_EQ (roofs, 1u);
		EXPECT_EQ (gc::OverlapsOf (printed).visible, 0.0) << slope;
	}
}

// Voutains imprimes au 1/200 : quatre cinquiemes de 0,8 mm au moins sous presque tout leur dessous, qui reste a sa place ; le reste de l'edifice est celui sans charpente.
TEST (TEST_cgarchi_gothic_church_shape, thickened_webs_grow_upwards_only)
{
	const gc::Model shown = gc::ModelOf (sg::GothicChurchGrammar (), {{"travees", "3"}, {"charpente", "non"}});
	const gc::Model printed = gc::ModelOf (sg::GothicChurchGrammar (), cgarchi::PlanGothicPrint ({{"travees", "3"}}, 200).parameters);   // au toit de l'affichage
	EXPECT_LT (ThinShare (shown, 0.095), 0.01);
	EXPECT_GT (ThinShare (shown, 0.127), 0.5);
	EXPECT_LT (ThinShare (printed, 0.127), 0.01);
	ASSERT_EQ (shown.pieces.size (), printed.pieces.size ());
	std::set<std::size_t> webs;
	for (const gc::VaultRange &v : gc::VaultsOf (shown))
		for (std::size_t w = 0; w < v.Webs (); ++w)
			webs.insert (v.Web (w));
	std::set<std::string> moved;
	for (std::size_t i = 0; i < shown.pieces.size (); ++i)
	{
		const auto &a = shown.pieces[i], &b = printed.pieces[i];
		EXPECT_EQ (gc::Defect (b), "") << i;
		double low = 1e30, printedLow = 1e30;
		for (const auto &p : a.v)
			low = std::min (low, p[2]);
		for (const auto &p : b.v)
			printedLow = std::min (printedLow, p[2]);
		if (webs.count (i))
			EXPECT_NEAR (low, printedLow, 1e-6) << i;
		else if (a.v != b.v)
			moved.insert (a.terminal);
	}
	for (const std::string &terminal : moved)
		EXPECT_EQ (terminal.rfind ("gothique.voute", 0), 0u) << terminal;
}

TEST (TEST_cgarchi_gothic_church_shape, the_print_file_leaves_the_shape_alone)
{
	Church church;
	Church::Settings s;
	s.bays = 3;
	s.glazing = 0;
	church.SetSettings (s);
	church.Regenerate ();
	const Mesh *mesh = church.GetMesh ();
	const std::vector<float> before = mesh->GetVertices ();
	const unsigned int faces = mesh->GetNFaces ();

	const cgarchi::PrintFile stl = cgarchi::BuildPrintFile (church, PrintFormat::Stl, At (200), "eglise");
	std::uint32_t written = 0;
	ASSERT_GT (stl.bytes.size (), 84u);
	std::memcpy (&written, stl.bytes.data () + 80, 4);
	EXPECT_EQ (written, stl.triangles);
	EXPECT_LT (stl.triangles, faces);
	ASSERT_EQ (stl.notes.size (), 5u) << Joined (stl.notes);
	EXPECT_NE (stl.notes.back ().find (" mm au plus mince, entre deux facettes"), std::string::npos) << stl.notes.back ();
	const cgarchi::PrintFile coarse = cgarchi::BuildPrintFile (church, PrintFormat::ThreeMf, At (100), "eglise");
	std::set<std::string> matters;
	for (const auto &m : coarse.matters)
		matters.insert (m.name);
	EXPECT_EQ (matters, (std::set<std::string> {"ardoise", "dallage", "enduit", "moellon", "pierre_taillee"}));
	EXPECT_EQ (coarse.triangles, stl.triangles);
	EXPECT_EQ (coarse.notes.size (), 2u) << Joined (coarse.notes);   // vitrages, charpente

	EXPECT_EQ (church.GetMesh (), mesh);
	EXPECT_EQ (mesh->GetVertices (), before);
	EXPECT_EQ (church.LastError (), "");
	EXPECT_THROW (cgarchi::BuildPrintFile (church, PrintFormat::Stl, At (100, true), "eglise"), std::invalid_argument);   // aucun relief
}
