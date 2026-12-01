#include <gtest/gtest.h>

#include <sstream>
#include <string>

#include "../src/cgmath/cgmath.h"

// ===========================================================================
//  Hygiene de l'en-tete cgmath (debt_cgmath.md n° 4)
// ===========================================================================
//
// cgmath.h diffusait des macros globales (MIN, MAX, CLAMP, EPSILON...) dans la
// plupart des unites de cgmesh, cgimg et cgarchi, ou elles reecrivaient tout
// identifiant homonyme. Elles ont ete retirees le 2026-12-01 : ce test casse
// la compilation si l'une d'elles reapparait.

#if defined(MIN) || defined(MAX) || defined(MIN3) || defined(MAX3) || defined(ABS) || defined(CLAMP) || \
    defined(SWAP) || defined(EPSILON) || defined(DEGTORAD) || defined(RADTODEG) || defined(SAFE_DELETE) || \
    defined(SAFE_FREE) || defined(SAFE_ARRAY_DELETE) || defined(DASSERT) || defined(DPRINTF)
#error "cgmath.h ne doit plus definir de macro globale (debt_cgmath.md n° 4)"
#endif

// Les operator<< des gabarits ne tirent plus <iostream> (seulement <iosfwd>) :
// leur corps n'est compile qu'a l'usage. Ce test verifie qu'ils produisent
// toujours le meme texte des qu'un flux complet est disponible.
TEST(TEST_cgmath_header_hygiene, StreamOperatorsStillPrint)
{
	std::ostringstream v;
	v << Vector3f (1.f, 2.f, 3.f);
	EXPECT_EQ (v.str (), "( 1 , 2 , 3 )");

	std::ostringstream m;
	Matrix2f id;
	id.SetIdentity ();
	m << id;
	EXPECT_EQ (m.str (), "( 1 , 0 )\n( 0 , 1 )");

	std::istringstream in ("4 5 6");
	Vector3f r;
	in >> r;
	EXPECT_FLOAT_EQ (r.y, 5.f);
}
