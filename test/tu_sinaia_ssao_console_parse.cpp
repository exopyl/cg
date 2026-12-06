//
// Analyse des arguments de `ssao params` et `ssao force` (sinaia/SsaoConsoleParse.h).
//
// Chaque refus est verifie avec son effet : les reglages d'entree sont rendus
// inchanges. Le domaine des valeurs est celui de cgre::IsValidSsaoParams, sur
// les valeurs converties en float.
//

#ifdef CG_HAS_CGRE

#include <gtest/gtest.h>

#include "../sinaia/SsaoConsoleParse.h"

#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace
{

std::vector<std::string> Tokens (const std::string& line)
{
	std::istringstream in (line);
	std::vector<std::string> out;
	for (std::string t; in >> t; )
		out.push_back (t);
	return out;
}

bool SameParams (const cgre::SsaoParams& a, const cgre::SsaoParams& b)
{
	return a.samples == b.samples && a.radiusRel == b.radiusRel && a.intensity == b.intensity &&
	       a.resolution == b.resolution && a.blur == b.blur && a.noise == b.noise && a.qsrc == b.qsrc &&
	       a.psrc == b.psrc;
}

} // namespace

TEST (TEST_sinaia_ssao_console_parse, malformed_params_are_refused_and_leave_the_settings_unchanged)
{
	const char* refused[] = {
		"16 0.1 quarter", "16 0.1 half half", "16 0.1 blur", "16 0.1 blur maybe",
		"16 0.1 blur on blur off", "half 16 0.1", "16 0.0005", "16", "full extra",
		"16 0.1 1 junk", "16x 0.1", "16 0.1x", "0 0.1", "65 0.1", "16 0", "16 1.5",
		"16 0.1 0", "16 0.1 12.5", "16 nan", "blur", "full full", "16 0.1 2 3", "16 1e40",
	};
	cgre::SsaoParams start;
	start.samples = 24;
	start.radiusRel = 0.07f;
	start.resolution = cgre::SsaoResolution::half;
	start.blur = false;
	for (const char* line : refused)
	{
		cgre::SsaoParams p = start;
		std::string err;
		EXPECT_FALSE (sinaia::ParseSsaoParams (Tokens (line), p, err)) << line;
		EXPECT_TRUE (SameParams (p, start)) << line;
		EXPECT_EQ (err.compare (0, 4, "ERR "), 0) << line;
	}
}

TEST (TEST_sinaia_ssao_console_parse, the_announced_bounds_are_accepted)
{
	cgre::SsaoParams p;
	std::string err;
	ASSERT_TRUE (sinaia::ParseSsaoParams (Tokens ("16 0.001"), p, err)) << err;
	EXPECT_EQ (p.radiusRel, cgre::kSsaoMinRadiusRel);
	ASSERT_TRUE (sinaia::ParseSsaoParams (Tokens ("64 1 12"), p, err)) << err;
	EXPECT_EQ (p.samples, 64);
	EXPECT_EQ (p.radiusRel, 1.f);
	EXPECT_EQ (p.intensity, cgre::kSsaoMaxIntensity);
	ASSERT_TRUE (sinaia::ParseSsaoParams (Tokens ("1 0.5"), p, err)) << err;
	EXPECT_EQ (p.samples, 1);
	EXPECT_EQ (p.intensity, cgre::kSsaoMaxIntensity);   // non donnee : conservee
}

TEST (TEST_sinaia_ssao_console_parse, options_alone_change_only_themselves)
{
	cgre::SsaoParams p;
	p.samples = 20;
	std::string err;
	ASSERT_TRUE (sinaia::ParseSsaoParams (Tokens ("half"), p, err)) << err;
	EXPECT_EQ (p.resolution, cgre::SsaoResolution::half);
	EXPECT_EQ (p.samples, 20);
	ASSERT_TRUE (sinaia::ParseSsaoParams (Tokens ("blur off"), p, err)) << err;
	EXPECT_FALSE (p.blur);
	EXPECT_EQ (p.resolution, cgre::SsaoResolution::half);
	ASSERT_TRUE (sinaia::ParseSsaoParams (Tokens ("16 0.05 full blur on"), p, err)) << err;
	EXPECT_EQ (p.resolution, cgre::SsaoResolution::full);
	EXPECT_TRUE (p.blur);
	EXPECT_EQ (p.samples, 16);
	ASSERT_TRUE (sinaia::ParseSsaoParams (Tokens ("blur off half"), p, err)) << err;
	EXPECT_EQ (p.resolution, cgre::SsaoResolution::half);
	EXPECT_FALSE (p.blur);
	// Le motif n'est pas un argument de `params` : il traverse inchange.
	p.noise = cgre::SsaoNoise::p2;
	ASSERT_TRUE (sinaia::ParseSsaoParams (Tokens ("16 0.1 8 half blur on"), p, err)) << err;
	EXPECT_EQ (p.noise, cgre::SsaoNoise::p2);
}

TEST (TEST_sinaia_ssao_console_parse, qsrc_and_psrc_accept_exactly_one_known_name)
{
	cgre::SsaoQSource q = cgre::SsaoQSource::half;
	ASSERT_TRUE (sinaia::ParseSsaoQSourceArgs (Tokens ("full"), q));
	EXPECT_EQ (q, cgre::SsaoQSource::full);
	cgre::SsaoPSource p = cgre::SsaoPSource::center;
	ASSERT_TRUE (sinaia::ParseSsaoPSourceArgs (Tokens ("sub"), p));
	EXPECT_EQ (p, cgre::SsaoPSource::sub);
	for (const char* line : { "", "Full", "half half", "sub", "center", "quarter" })
	{
		cgre::SsaoQSource qq = cgre::SsaoQSource::full;
		EXPECT_FALSE (sinaia::ParseSsaoQSourceArgs (Tokens (line), qq)) << line;
		EXPECT_EQ (qq, cgre::SsaoQSource::full) << line;
	}
	for (const char* line : { "", "Sub", "sub sub", "half", "full", "centre" })
	{
		cgre::SsaoPSource pp = cgre::SsaoPSource::sub;
		EXPECT_FALSE (sinaia::ParseSsaoPSourceArgs (Tokens (line), pp)) << line;
		EXPECT_EQ (pp, cgre::SsaoPSource::sub) << line;
	}
}

TEST (TEST_sinaia_ssao_console_parse, noise_accepts_exactly_one_known_pattern_name)
{
	const std::pair<const char*, cgre::SsaoNoise> known[] = {
		{ "bayer4", cgre::SsaoNoise::bayer4 }, { "bayer4n", cgre::SsaoNoise::bayer4n },
		{ "p2", cgre::SsaoNoise::p2 }, { "flat", cgre::SsaoNoise::flat } };
	for (const auto& k : known)
	{
		cgre::SsaoNoise n = (k.second == cgre::SsaoNoise::flat) ? cgre::SsaoNoise::bayer4 : cgre::SsaoNoise::flat;
		ASSERT_TRUE (sinaia::ParseSsaoNoiseArgs (Tokens (k.first), n)) << k.first;
		EXPECT_EQ (n, k.second) << k.first;
	}
	for (const char* line : { "", "Bayer4", "bayer", "p3", "p2 p2", "flat x", "bayer4n,", "2", "on" })
	{
		cgre::SsaoNoise n = cgre::SsaoNoise::bayer4n;
		EXPECT_FALSE (sinaia::ParseSsaoNoiseArgs (Tokens (line), n)) << line;
		EXPECT_EQ (n, cgre::SsaoNoise::bayer4n) << line;
	}
}

TEST (TEST_sinaia_ssao_console_parse, float_tokens_outside_the_float_range_are_refused_unchanged)
{
	float f = 0.75f;
	EXPECT_FALSE (sinaia::ParseFloatToken ("1e40", f));
	EXPECT_EQ (f, 0.75f);
	EXPECT_FALSE (sinaia::ParseFloatToken ("-1e40", f));
	EXPECT_EQ (f, 0.75f);
	EXPECT_FALSE (sinaia::ParseFloatToken ("nan", f));
	EXPECT_EQ (f, 0.75f);
	ASSERT_TRUE (sinaia::ParseFloatToken ("1e30", f));
	EXPECT_EQ (f, 1e30f);
}

TEST (TEST_sinaia_ssao_console_parse, force_accepts_the_unit_interval_and_off)
{
	float v = 0.3f;
	ASSERT_TRUE (sinaia::ParseSsaoForce (Tokens ("0"), v));
	EXPECT_EQ (v, 0.f);
	ASSERT_TRUE (sinaia::ParseSsaoForce (Tokens ("1"), v));
	EXPECT_EQ (v, 1.f);
	ASSERT_TRUE (sinaia::ParseSsaoForce (Tokens ("0.5"), v));
	EXPECT_EQ (v, 0.5f);
	ASSERT_TRUE (sinaia::ParseSsaoForce (Tokens ("off"), v));
	EXPECT_LT (v, 0.f);
	for (const char* line : { "", "1.01", "-0.1", "x", "0.5 1", "0.5x", "nan", "on" })
	{
		float w = 0.25f;
		EXPECT_FALSE (sinaia::ParseSsaoForce (Tokens (line), w)) << line;
		EXPECT_EQ (w, 0.25f) << line;
	}
}

#endif // CG_HAS_CGRE
