//
// Composition de l'AO ecran, parties sans GL (src/cgre/surface_program.h,
// src/cgre/ssao.h) : construction du fragment des variantes CG_SCREEN_AO,
// instrument de force, liaison inactive.
//
// L'EMPREINTE des fragments de base est FIGEE : elle garantit que les sources
// des programmes de base et des variantes CG_VERTEX_AO ne changent pas (l'AO
// ecran s'insere dans le seul texte de sa variante). Une modification voulue
// de ces sources impose de mettre l'empreinte a jour, et de rejouer les
// captures d'identite au pixel pres.
//

#ifdef CG_HAS_CGRE

#include <gtest/gtest.h>

#include "../src/cgre/surface_program.h"
#include "../src/cgre/ssao.h"

#include <cmath>
#include <cstdint>
#include <string>

namespace
{

std::uint64_t Fnv1a64 (const std::string& s)
{
	std::uint64_t h = 1469598103934665603ull;
	for (unsigned char c : s)
	{
		h ^= c;
		h *= 1099511628211ull;
	}
	return h;
}

std::size_t Count (const std::string& s, const std::string& what)
{
	std::size_t n = 0;
	for (std::size_t at = s.find (what); at != std::string::npos; at = s.find (what, at + 1))
		++n;
	return n;
}

std::string ToCrlf (const std::string& s)
{
	std::string out;
	for (char c : s)
	{
		if (c == '\n')
			out += '\r';
		out += c;
	}
	return out;
}

const cgre::SurfaceProgramKind kKinds[] = { cgre::SurfaceProgramKind::surface, cgre::SurfaceProgramKind::pbr,
                                            cgre::SurfaceProgramKind::phongExtras };

} // namespace

TEST (TEST_cgre_ssao_composition, base_fragment_sources_are_unchanged)
{
	EXPECT_EQ (Fnv1a64 (cgre::BaseFragmentSource (cgre::SurfaceProgramKind::surface)), 0x9917dd4386435c1cull)
		<< std::hex << Fnv1a64 (cgre::BaseFragmentSource (cgre::SurfaceProgramKind::surface));
	EXPECT_EQ (Fnv1a64 (cgre::BaseFragmentSource (cgre::SurfaceProgramKind::pbr)), 0x72f78a4d8c7c261full)
		<< std::hex << Fnv1a64 (cgre::BaseFragmentSource (cgre::SurfaceProgramKind::pbr));
	EXPECT_EQ (cgre::BaseFragmentSource (cgre::SurfaceProgramKind::phongExtras),
	           cgre::BaseFragmentSource (cgre::SurfaceProgramKind::surface));
}

TEST (TEST_cgre_ssao_composition, the_three_variants_get_exactly_one_reader_and_one_call)
{
	for (cgre::SurfaceProgramKind k : kKinds)
	{
		std::string out;
		ASSERT_TRUE (cgre::MakeScreenAOFragment (k, out)) << (int)k;
		EXPECT_EQ (Count (out, "float screenAmbientOcclusion ()"), 1u) << (int)k;
		EXPECT_EQ (Count (out, "*= screenAmbientOcclusion ();"), 1u) << (int)k;
		EXPECT_EQ (Count (out, "#version 120"), 1u) << (int)k;
		EXPECT_LT (out.find ("#version"), out.find ("float screenAmbientOcclusion ()")) << (int)k;
		// La lecture precede l'appel.
		EXPECT_LT (out.find ("float screenAmbientOcclusion ()"), out.find ("*= screenAmbientOcclusion ();")) << (int)k;
		// Rien d'autre ne change : sans les deux insertions attendues, la
		// sortie est EXACTEMENT le fragment de base.
		const std::string base = cgre::BaseFragmentSource (k);
		const std::string snippet = cgre::ScreenAOFragmentSnippet ();
		const std::string call = std::string (" ") + (k == cgre::SurfaceProgramKind::pbr ? "vertexAO" : "gVertexAO")
		                         + " *= screenAmbientOcclusion ();";
		std::string stripped = out;
		const std::size_t s = stripped.find (snippet);
		ASSERT_NE (s, std::string::npos) << (int)k;
		stripped.erase (s, snippet.size ());
		const std::size_t c = stripped.find (call);
		ASSERT_NE (c, std::string::npos) << (int)k;
		stripped.erase (c, call.size ());
		EXPECT_EQ (stripped, base) << (int)k;
	}
}

TEST (TEST_cgre_ssao_composition, the_call_follows_the_vertex_ao_statement)
{
	std::string out;
	ASSERT_TRUE (cgre::MakeScreenAOFragment (cgre::SurfaceProgramKind::surface, out));
	EXPECT_NE (out.find ("gVertexAO = clamp (vAmbientOcclusion, 0.0, 1.0); gVertexAO *= screenAmbientOcclusion ();"),
	           std::string::npos);
	ASSERT_TRUE (cgre::MakeScreenAOFragment (cgre::SurfaceProgramKind::pbr, out));
	EXPECT_NE (out.find ("float vertexAO = clamp (vAmbientOcclusion, 0.0, 1.0); vertexAO *= screenAmbientOcclusion ();"),
	           std::string::npos);
}

TEST (TEST_cgre_ssao_composition, insertion_survives_crlf_and_indentation_but_not_a_missing_or_repeated_anchor)
{
	const char* anchor = "float vertexAO = clamp (vAmbientOcclusion, 0.0, 1.0);";
	const std::string base = cgre::BaseFragmentSource (cgre::SurfaceProgramKind::pbr);
	std::string out = "unchanged";
	EXPECT_TRUE (cgre::MakeScreenAOFragmentFrom (ToCrlf (base), anchor, "vertexAO", out));
	EXPECT_EQ (Count (out, "*= screenAmbientOcclusion ();"), 1u);

	std::string indented = base;
	const std::size_t at = indented.find (anchor);
	ASSERT_NE (at, std::string::npos);
	indented.insert (at, "\t\t");
	EXPECT_TRUE (cgre::MakeScreenAOFragmentFrom (indented, anchor, "vertexAO", out));

	std::string none = "#version 120\nvoid main () {}\n";
	out = "unchanged";
	EXPECT_FALSE (cgre::MakeScreenAOFragmentFrom (none, anchor, "vertexAO", out));
	EXPECT_EQ (out, "unchanged");

	std::string twice = base + "\n" + anchor + "\n";
	EXPECT_FALSE (cgre::MakeScreenAOFragmentFrom (twice, anchor, "vertexAO", out));
	EXPECT_EQ (out, "unchanged");

	std::string noVersion = std::string ("void f () { ") + anchor + " }\n";
	EXPECT_FALSE (cgre::MakeScreenAOFragmentFrom (noVersion, anchor, "vertexAO", out));
}

TEST (TEST_cgre_ssao_composition, force_accepts_the_unit_interval_and_negative_as_off)
{
	cgre::ScreenSpaceAO ao;
	EXPECT_LT (ao.Force (), 0.f);
	EXPECT_TRUE (ao.SetForce (0.5f));
	EXPECT_EQ (ao.Force (), 0.5f);
	EXPECT_FALSE (ao.SetForce (std::nanf ("")));
	EXPECT_EQ (ao.Force (), 0.5f);
	EXPECT_FALSE (ao.SetForce (1.5f));
	EXPECT_EQ (ao.Force (), 0.5f);
	EXPECT_TRUE (ao.SetForce (-0.3f));     // negatif : aucune force
	EXPECT_EQ (ao.Force (), -1.f);
	EXPECT_TRUE (ao.SetForce (0.f));
	EXPECT_EQ (ao.Force (), 0.f);
	EXPECT_TRUE (ao.SetForce (1.f));
	EXPECT_EQ (ao.Force (), 1.f);
}

TEST (TEST_cgre_ssao_composition, binding_is_inactive_while_the_ao_is_off_even_when_forced)
{
	cgre::ScreenSpaceAO ao;
	cgre::ScreenAOBinding b;
	b.active = true;
	EXPECT_FALSE (ao.CompositionBinding (b));
	EXPECT_FALSE (b.active);
	ASSERT_TRUE (ao.SetForce (0.5f));
	b.active = true;
	EXPECT_FALSE (ao.CompositionBinding (b));
	EXPECT_FALSE (b.active);
}

TEST (TEST_cgre_ssao_composition, binding_scope_clears_the_binding)
{
	cgre::ScreenAOBinding b;
	b.active = true;
	b.force = 0.25f;
	{
		const cgre::ScreenAOBindingScope scope (b);
		EXPECT_TRUE (cgre::GetScreenAOBinding ().active);
		EXPECT_EQ (cgre::GetScreenAOBinding ().force, 0.25f);
	}
	EXPECT_FALSE (cgre::GetScreenAOBinding ().active);
}

#endif // CG_HAS_CGRE
