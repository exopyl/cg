#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include <cgarchi/classical_monument.h>
#include <cgarchi/classical_temple.h>
#include <cgarchi/parameterized_greek_temple.h>
#include "../src/cgmesh/mesh.h"

// ===========================================================================
//  Greek Temple : monuments du depot au catalogue des formes classiques
// ===========================================================================
//
// Deux suites : TEST_cgarchi_parameterized_greek_temple construit les krepis
// d'Ares et du Parthenon (48 faces) ; TEST_cgarchi_parameterized_greek_temple_heavy
// construit l'Hephaisteion (1 016 552 et 1 639 140 faces) et s'exclut par
// --gtest_filter=-*_heavy.*

using namespace cgarchi;

namespace {

const std::string kPartialHead = "monument partiel : construit : krepis ; absentes du document : colonnes, entablement, "
                                 "fronton, cella, porches, interieur, epicranitis, prolongement est, plafond est, "
                                 "plafonds des flancs";

struct Box
{
	float lo[3] = {INFINITY, INFINITY, INFINITY};
	float hi[3] = {-INFINITY, -INFINITY, -INFINITY};
};

Box BoxOf (const Mesh &m)
{
	Box b;
	float v[3];
	for (unsigned int i = 0; i < m.GetNVertices (); ++i)
	{
		m.GetVertex (i, v);
		for (int k = 0; k < 3; ++k)
		{
			b.lo[k] = std::min (b.lo[k], v[k]);
			b.hi[k] = std::max (b.hi[k], v[k]);
		}
	}
	return b;
}

// Par pointeur : ParameterizedMesh possede un pointeur cru, une copie le
// liberait deux fois.
std::unique_ptr<ParameterizedGreekTemple> Built (GreekTempleMonument monument, bool interior)
{
	auto t = std::make_unique<ParameterizedGreekTemple> ();
	t->SetMonument (static_cast<int> (monument));
	t->SetInterior (interior);
	t->Regenerate ();
	return t;
}

// Ordonnee moyenne des sommets des colonnes du cote `side`, plages `parts`.
double MeanColumnY (const Mesh &m, const std::vector<classical::TempleMeshPart> &parts, classical::PeristyleSide side,
                    unsigned &vertices)
{
	double sum = 0.0;
	vertices = 0;
	float v[3];
	for (const classical::TempleMeshPart &p : parts)
	{
		if (p.address.element != classical::TempleElement::Column || p.address.side != side)
			continue;
		for (unsigned i = p.firstVertex; i < p.firstVertex + p.vertexCount; ++i)
		{
			m.GetVertex (i, v);
			sum += v[1];
			++vertices;
		}
	}
	return vertices ? sum / vertices : 0.0;
}

} // namespace

TEST (TEST_cgarchi_parameterized_greek_temple, the_parameters_default_to_the_complete_hephaisteion_and_nothing_is_built_before_regenerate)
{
	ParameterizedGreekTemple t;
	EXPECT_EQ (t.GetName (), "Greek Temple");
	EXPECT_EQ (t.GetMesh (), nullptr);
	const std::vector<Parameter> params = t.GetParameters ();
	ASSERT_EQ (params.size (), 2u);
	EXPECT_EQ (params[0].Id (), "Monument");
	EXPECT_EQ (params[0].GetType (), Parameter::ENUM);
	EXPECT_EQ (params[0].GetChoices (), (std::vector<std::string> {"Hephaistos", "Ares", "Parthenon"}));
	EXPECT_EQ (params[0].GetInt (), static_cast<int> (GreekTempleMonument::Hephaistos));
	EXPECT_EQ (params[1].Id (), "Interior");
	EXPECT_EQ (params[1].GetType (), Parameter::BOOL);
	EXPECT_TRUE (params[1].GetBool ());
	EXPECT_STREQ (GreekTempleDocumentName (0), "temple-hephaistos");
	EXPECT_STREQ (GreekTempleDocumentName (1), "temple-ares");
	EXPECT_STREQ (GreekTempleDocumentName (2), "temple-parthenon");
}

TEST (TEST_cgarchi_parameterized_greek_temple, ares_and_the_parthenon_build_their_krepis_and_warn_that_they_are_partial)
{
	for (const GreekTempleMonument m : {GreekTempleMonument::Ares, GreekTempleMonument::Parthenon})
		for (const bool interior : {true, false})
		{
			const std::string tag = std::string (GreekTempleDocumentName (static_cast<int> (m))) + (interior ? "" : " ext");
			const std::unique_ptr<ParameterizedGreekTemple> pt = Built (m, interior);
			ParameterizedGreekTemple &t = *pt;
			EXPECT_EQ (t.LastError (), "") << tag;
			ASSERT_NE (t.GetMesh (), nullptr) << tag;
			EXPECT_EQ (t.GetMesh ()->GetNFaces (), 48u) << tag;
			// Le rapport est celui du document entier : decocher Interior ne rend pas
			// le monument « plus partiel ».
			EXPECT_EQ (t.Warnings (), kPartialHead) << tag;
		}
	EXPECT_EQ (GreekTempleMonumentWarning ("temple-hephaistos"), "");
	EXPECT_EQ (GreekTempleMonumentWarning ("temple-parthenon"), kPartialHead);
}

TEST (TEST_cgarchi_parameterized_greek_temple, the_parthenon_is_the_monument_build_in_millimetres)
{
	const std::unique_ptr<ParameterizedGreekTemple> pt = Built (GreekTempleMonument::Parthenon, true);
	ParameterizedGreekTemple &t = *pt;
	const Mesh &m = *t.GetMesh ();
	const Box b = BoxOf (m);
	EXPECT_NEAR (b.hi[0] - b.lo[0], 33928.0f, 1.0f);
	EXPECT_NEAR (b.hi[1] - b.lo[1], 72576.0f, 1.0f);

	const classical::MonumentBuild ref = classical::BuildMonumentMesh (classical::EmbeddedMonument ("temple-parthenon"));
	ASSERT_EQ (m.GetNVertices (), ref.mesh->GetNVertices ());
	ASSERT_EQ (m.GetNFaces (), ref.mesh->GetNFaces ());
	float a[3], r[3];
	for (unsigned int i = 0; i < m.GetNVertices (); ++i)
	{
		m.GetVertex (i, a);
		ref.mesh->GetVertex (i, r);
		for (int k = 0; k < 3; ++k)
			ASSERT_EQ (a[k], r[k] * 1000.0f) << i << " " << k;
	}
	for (unsigned int f = 0; f < m.GetNFaces (); ++f)
		for (unsigned int k = 0; k < 3; ++k)
			ASSERT_EQ (m.GetFaceVertex (f, k), ref.mesh->GetFaceVertex (f, k)) << f;
}

TEST (TEST_cgarchi_parameterized_greek_temple, an_unknown_monument_fails_with_an_empty_mesh_and_a_named_error)
{
	ParameterizedGreekTemple t;
	t.SetMonument (kGreekTempleMonumentCount);
	t.Regenerate ();
	ASSERT_NE (t.GetMesh (), nullptr);
	EXPECT_EQ (t.GetMesh ()->GetNFaces (), 0u);
	EXPECT_EQ (t.LastError (), "Greek Temple : monument 3 hors de [0, 3)");
	EXPECT_EQ (t.Warnings (), "");

	t.SetMonument (-1);
	t.Regenerate ();
	EXPECT_EQ (t.LastError (), "Greek Temple : monument -1 hors de [0, 3)");

	// L'echec ne laisse rien : la generation suivante reussit.
	t.SetMonument (static_cast<int> (GreekTempleMonument::Ares));
	t.Regenerate ();
	EXPECT_EQ (t.LastError (), "");
	EXPECT_EQ (t.GetMesh ()->GetNFaces (), 48u);

	EXPECT_THROW (GreekTempleDocumentName (3), std::invalid_argument);
	EXPECT_THROW (GreekTempleMonumentWarning ("temple-inconnu"), std::invalid_argument);
}

TEST (TEST_cgarchi_parameterized_greek_temple_heavy, the_exterior_hephaisteion_has_its_native_face_count_and_its_facade_toward_negative_y)
{
	// Plages des colonnes du maillage de reference, puis maillage de la forme :
	// un seul des deux maillages vit a la fois.
	std::vector<classical::TempleMeshPart> parts;
	unsigned refVertices = 0;
	{
		const classical::MonumentBuild ref =
			classical::BuildMonumentMesh (classical::MonumentExterior (classical::EmbeddedMonument ("temple-hephaistos")));
		parts = ref.parts;
		refVertices = ref.mesh->GetNVertices ();
	}

	const auto t0 = std::chrono::steady_clock::now ();
	const std::unique_ptr<ParameterizedGreekTemple> pt = Built (GreekTempleMonument::Hephaistos, false);
	ParameterizedGreekTemple &t = *pt;
	RecordProperty ("exterior_ms", static_cast<int> (std::chrono::duration_cast<std::chrono::milliseconds> (
	                                   std::chrono::steady_clock::now () - t0).count ()));
	EXPECT_EQ (t.LastError (), "");
	const Mesh &m = *t.GetMesh ();
	EXPECT_EQ (m.GetNFaces (), 1016552u);
	ASSERT_EQ (m.GetNVertices (), refVertices);
	EXPECT_EQ (t.Warnings (), "maillage lourd : 1016552 faces (au-dela de 300000) : temple exterieur seul, sans reglage plus leger");

	// Facade d'entree (colonnes Front) en Y < 0, facade arriere en Y > 0 : la
	// facade que les consommateurs tournent vers le spectateur.
	unsigned front = 0, back = 0;
	const double yFront = MeanColumnY (m, parts, classical::PeristyleSide::Front, front);
	const double yBack = MeanColumnY (m, parts, classical::PeristyleSide::Back, back);
	ASSERT_GT (front, 0u);
	ASSERT_GT (back, 0u);
	EXPECT_LT (yFront, -1000.0);
	EXPECT_GT (yBack, 1000.0);
}

TEST (TEST_cgarchi_parameterized_greek_temple_heavy, the_complete_hephaisteion_is_the_default_and_advises_unchecking_interior)
{
	ParameterizedGreekTemple t;
	const auto t0 = std::chrono::steady_clock::now ();
	t.Regenerate ();
	RecordProperty ("complete_ms", static_cast<int> (std::chrono::duration_cast<std::chrono::milliseconds> (
	                                   std::chrono::steady_clock::now () - t0).count ()));
	EXPECT_EQ (t.LastError (), "");
	EXPECT_EQ (t.GetMesh ()->GetNFaces (), 1639140u);
	EXPECT_EQ (t.GetMesh ()->GetNVertices (), 826574u);
	EXPECT_EQ (t.Warnings (), "maillage lourd : 1639140 faces (au-dela de 300000) : decocher Interior pour le temple exterieur seul");
}
