#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <vector>

#include "../src/cgmesh/DiffParamEvaluator.h"
#include "../src/cgmesh/mesh.h"
#include "../src/cgmesh/mesh_half_edge.h"
#include "../src/cgmesh/normals.h"
#include "../src/cgmesh/surface_parametric.h"

//
// Estimateur de Goldfeather sur des sommets ou le systeme n'a pas de solution :
// un sommet sans plan tangent, ou dont un voisin n'en a pas, ne porte pas de
// tenseur, comme un sommet de bord. Les autres sommets ne sont pas affectes.
//

namespace
{

void Load (Mesh_half_edge &he, std::vector<float> &v, std::vector<unsigned int> &f)
{
	he.m_pMesh->SetVertices ((unsigned int)(v.size () / 3), v.data ());
	he.m_pMesh->SetFaces ((unsigned int)(f.size () / 3), 3, f.data ());
	he.create_half_edge ();
	he.m_pMesh->InitVertexNormals ();
	Normals normals;
	normals.EvalOnVertices (&he, Normals::THURMER);
}

// Disque plat ferme, a deux nappes : centres 0 et 1, anneau hexagonal 2..7. Les
// normales de l'anneau sont posees nulles : les contributions des deux nappes ne
// s'annulent au bit pres que sans contraction FMA.
void MakeTwoSidedDisk (Mesh_half_edge &he)
{
	std::vector<float> v (6, 0.f);
	std::vector<unsigned int> f;
	for (unsigned int i = 0; i < 6; i++)
	{
		const double angle = 3.14159265358979 * i / 3.;
		v.insert (v.end (), { (float)std::cos (angle), (float)std::sin (angle), 0.f });
		const unsigned int a = 2 + i, b = 2 + (i + 1) % 6;
		f.insert (f.end (), { 0u, a, b, 1u, b, a });
	}
	Load (he, v, f);
	for (unsigned int i = 2; i < 8; i++)
		he.m_pMesh->SetVertexNormal (i, 0.f, 0.f, 0.f);
}

// Tore de rayons 30 et 10 : toutes ses courbures sont inferieures a 1, au-dela
// duquel l'estimateur ecarte le sommet.
void MakeTorus (Mesh_half_edge &he)
{
	ParametricTorus torus (24, 12, 30.f, 10.f);
	ASSERT_TRUE (torus.Generate ());
	std::vector<float> v (3 * (size_t)torus.GetNVertices ());
	for (unsigned int i = 0; i < torus.GetNVertices (); i++)
		torus.GetVertex (i, &v[3 * (size_t)i]);
	std::vector<unsigned int> f;
	for (unsigned int i = 0; i < torus.GetNFaces (); i++)
		for (int k = 0; k < 3; k++)
			f.push_back ((unsigned int)torus.GetFaceVertex (i, k));
	Load (he, v, f);
}

bool AreAdjacent (Mesh_half_edge &he, int a, int b)
{
	for (unsigned int f = 0; f < he.m_pMesh->GetNFaces (); f++)
	{
		bool hasA = false, hasB = false;
		for (int k = 0; k < 3; k++)
		{
			hasA |= he.m_pMesh->GetFaceVertex (f, k) == a;
			hasB |= he.m_pMesh->GetFaceVertex (f, k) == b;
		}
		if (hasA && hasB)
			return true;
	}
	return false;
}

} // namespace

TEST (TEST_cgmesh_goldfeather_degenerate, null_normals_give_no_tensor)
{
	Mesh_half_edge he;
	MakeTwoSidedDisk (he);

	MeshAlgoTensorEvaluator evaluator;
	ASSERT_TRUE (evaluator.Init (&he));
	ASSERT_TRUE (evaluator.Evaluate (TENSOR_GOLDFEATHER));

	for (int i = 0; i < (int)he.m_pMesh->GetNVertices (); i++)
		EXPECT_EQ (evaluator.GetDiffParam (i), nullptr) << i;
	float extremum = 0.f;
	EXPECT_FALSE (evaluator.GetExtremalCurvature (CurvatureType::Mean, 0, &extremum));
}

// Une normale inutilisable n'ecarte que son sommet et les voisins de celui-ci.
TEST (TEST_cgmesh_goldfeather_degenerate, broken_normal_only_discards_its_neighbourhood)
{
	Mesh_half_edge he;
	ASSERT_NO_FATAL_FAILURE (MakeTorus (he));
	const int n = (int)he.m_pMesh->GetNVertices ();

	MeshAlgoTensorEvaluator evaluator;
	ASSERT_TRUE (evaluator.Init (&he));
	ASSERT_TRUE (evaluator.Evaluate (TENSOR_GOLDFEATHER));
	std::vector<float> reference;
	for (int i = 0; i < n; i++)
	{
		ASSERT_NE (evaluator.GetDiffParam (i), nullptr) << i;
		reference.push_back (evaluator.GetDiffParam (i)->GetKappaMax ());
	}

	const int broken = 100;
	for (float value : { 0.f, std::numeric_limits<float>::quiet_NaN () })
	{
		SCOPED_TRACE (value);
		he.m_pMesh->SetVertexNormal (broken, value, value, value);
		ASSERT_TRUE (evaluator.Init (&he));
		ASSERT_TRUE (evaluator.Evaluate (TENSOR_GOLDFEATHER));

		for (int i = 0; i < n; i++)
		{
			SCOPED_TRACE (i);
			Tensor *tensor = evaluator.GetDiffParam (i);
			if (i == broken || AreAdjacent (he, i, broken))
				EXPECT_EQ (tensor, nullptr);
			else
			{
				ASSERT_NE (tensor, nullptr);
				EXPECT_EQ (tensor->GetKappaMax (), reference[i]);
			}
		}
	}
}

// Les coefficients du systeme varient comme des puissances de la longueur d'arete :
// leur produit sort des flottants sur un maillage fin, sans que le systeme soit
// singulier. Les courbures d'un maillage dix fois plus petit sont dix fois plus
// grandes.
TEST (TEST_cgmesh_goldfeather_degenerate, tensors_exist_on_a_fine_mesh)
{
	Mesh_half_edge he;
	ASSERT_NO_FATAL_FAILURE (MakeTorus (he));
	const int n = (int)he.m_pMesh->GetNVertices ();
	const std::vector<float> v = he.m_pMesh->GetVertices ();

	const float scales[2] = { 1e-3f, 1e-4f };
	std::vector<float> kappa[2];
	for (int k = 0; k < 2; k++)
	{
		std::vector<float> scaled (v);
		for (float &x : scaled)
			x *= scales[k];
		he.m_pMesh->SetVertices ((unsigned int)n, scaled.data ());

		MeshAlgoTensorEvaluator evaluator;
		ASSERT_TRUE (evaluator.Init (&he));
		ASSERT_TRUE (evaluator.Evaluate (TENSOR_GOLDFEATHER));
		for (int i = 0; i < n; i++)
		{
			Tensor *tensor = evaluator.GetDiffParam (i);
			kappa[k].push_back (tensor ? tensor->GetKappaMin () * scales[k] : std::nanf (""));
		}
	}

	// L'estimateur ecarte un sommet de courbure superieure a 1 : la comparaison porte
	// sur les sommets que les deux echelles conservent.
	int nCompared = 0;
	for (int i = 0; i < n; i++)
		if (!std::isnan (kappa[0][i]) && !std::isnan (kappa[1][i]))
		{
			EXPECT_NEAR (kappa[0][i], kappa[1][i], 1e-3f) << i;
			nCompared++;
		}
	EXPECT_GT (nCompared, 0);
}
