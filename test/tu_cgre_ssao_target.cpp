//
// AO en espace ecran, parties pures (src/cgre/ssao.h, src/cgre/render_target.h) :
// taille de cible, decision de reconstruction, noms de vue, profondeur lineaire.
//
// AUCUN CONTEXTE OPENGL. Le rendu (pre-passe, vue de diagnostic, completude du
// FBO, liberation) se verifie par captures dans sinaia
// (feasibility_ambient_occlusion.md §11).
//

#ifdef CG_HAS_CGRE

#include <gtest/gtest.h>

#include "../src/cgre/render_target.h"
#include "../src/cgre/ssao.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>

namespace
{

constexpr int kNoLimit = 1 << 20;

// gluPerspective, colonnes majeures.
void Perspective (float fovyDeg, float aspect, float zNear, float zFar, float m[16])
{
	const float f = 1.f / std::tan (fovyDeg * 3.14159265358979f / 360.f);
	for (int i = 0; i < 16; ++i) m[i] = 0.f;
	m[0]  = f / aspect;
	m[5]  = f;
	m[10] = (zFar + zNear) / (zNear - zFar);
	m[11] = -1.f;
	m[14] = 2.f * zFar * zNear / (zNear - zFar);
}

// glOrtho symetrique, colonnes majeures.
void Ortho (float halfWidth, float halfHeight, float zNear, float zFar, float m[16])
{
	for (int i = 0; i < 16; ++i) m[i] = 0.f;
	m[0]  = 1.f / halfWidth;
	m[5]  = 1.f / halfHeight;
	m[10] = -2.f / (zFar - zNear);
	m[14] = -(zFar + zNear) / (zFar - zNear);
	m[15] = 1.f;
}

// Profondeur NDC d'un point a la distance `d` devant l'oeil, sur l'axe.
float NdcOfDistance (const float m[16], float d)
{
	const float zEye = -d;
	const float clipZ = m[10] * zEye + m[14];
	const float clipW = m[11] * zEye + m[15];
	return clipZ / clipW;
}

} // namespace

TEST (TEST_cgre_ssao, full_resolution_target_matches_the_viewport)
{
	const cgre::TargetSize s = cgre::ScaledTargetSize (1095, 634, 1, kNoLimit);
	EXPECT_EQ (s.width, 1095);
	EXPECT_EQ (s.height, 634);
}

TEST (TEST_cgre_ssao, half_resolution_rounds_up_so_every_pixel_has_a_texel)
{
	const cgre::TargetSize s = cgre::ScaledTargetSize (1001, 667, 2, kNoLimit);
	EXPECT_EQ (s.width, 501);
	EXPECT_EQ (s.height, 334);
	const cgre::TargetSize even = cgre::ScaledTargetSize (1000, 666, 2, kNoLimit);
	EXPECT_EQ (even.width, 500);
	EXPECT_EQ (even.height, 333);
}

TEST (TEST_cgre_ssao, no_target_for_an_empty_viewport_a_bad_divisor_or_an_oversized_one)
{
	for (const cgre::TargetSize s : { cgre::ScaledTargetSize (0, 600, 1, kNoLimit),
	                                  cgre::ScaledTargetSize (800, 0, 1, kNoLimit),
	                                  cgre::ScaledTargetSize (-5, 600, 1, kNoLimit),
	                                  cgre::ScaledTargetSize (800, 600, 0, kNoLimit),
	                                  cgre::ScaledTargetSize (800, 600, -2, kNoLimit),
	                                  cgre::ScaledTargetSize (16385, 600, 1, 16384),
	                                  cgre::ScaledTargetSize (600, 16385, 1, 16384) })
	{
		EXPECT_EQ (s.width, 0);
		EXPECT_EQ (s.height, 0);
	}
	const cgre::TargetSize atLimit = cgre::ScaledTargetSize (16384, 16384, 1, 16384);
	EXPECT_EQ (atLimit.width, 16384);
	EXPECT_EQ (atLimit.height, 16384);
}

TEST (TEST_cgre_ssao, a_target_is_rebuilt_when_its_description_changes_and_only_then)
{
	cgre::RenderTargetDesc built;
	built.width = 800; built.height = 600;
	built.color = cgre::TargetColorFormat::rgba16f;
	built.depthTexture = true;

	EXPECT_TRUE  (cgre::NeedsRebuild (built, false, built));   // jamais construite
	EXPECT_FALSE (cgre::NeedsRebuild (built, true,  built));

	cgre::RenderTargetDesc w = built;  w.width = 801;
	EXPECT_TRUE (cgre::NeedsRebuild (built, true, w));
	w = built;  w.height = 599;
	EXPECT_TRUE (cgre::NeedsRebuild (built, true, w));
	w = built;  w.color = cgre::TargetColorFormat::rgba8;
	EXPECT_TRUE (cgre::NeedsRebuild (built, true, w));
	w = built;  w.depthTexture = false;
	EXPECT_TRUE (cgre::NeedsRebuild (built, true, w));
}

TEST (TEST_cgre_ssao, a_description_without_size_or_attachment_is_not_buildable)
{
	cgre::RenderTargetDesc d;
	d.width = 64; d.height = 32; d.depthTexture = true;
	EXPECT_TRUE (cgre::IsBuildable (d));
	d.depthTexture = false;
	EXPECT_FALSE (cgre::IsBuildable (d));                      // aucun attachement
	d.color = cgre::TargetColorFormat::rgba8;
	EXPECT_TRUE (cgre::IsBuildable (d));
	d.width = 0;
	EXPECT_FALSE (cgre::IsBuildable (d));
	d.width = 64; d.height = 0;
	EXPECT_FALSE (cgre::IsBuildable (d));
}

TEST (TEST_cgre_ssao, view_names_round_trip_and_unknown_names_are_refused)
{
	for (cgre::SsaoView v : { cgre::SsaoView::none, cgre::SsaoView::depth, cgre::SsaoView::normal, cgre::SsaoView::ao,
	                          cgre::SsaoView::aoraw, cgre::SsaoView::fallback })
	{
		cgre::SsaoView parsed = (v == cgre::SsaoView::none) ? cgre::SsaoView::depth : cgre::SsaoView::none;
		ASSERT_TRUE (cgre::ParseSsaoView (cgre::SsaoViewName (v), parsed)) << cgre::SsaoViewName (v);
		EXPECT_EQ (parsed, v);
	}
	cgre::SsaoView untouched = cgre::SsaoView::normal;
	EXPECT_FALSE (cgre::ParseSsaoView ("Depth", untouched));
	EXPECT_FALSE (cgre::ParseSsaoView ("", untouched));
	EXPECT_FALSE (cgre::ParseSsaoView ("blur", untouched));
	EXPECT_FALSE (cgre::ParseSsaoView ("ao ", untouched));
	EXPECT_EQ (untouched, cgre::SsaoView::normal);
	EXPECT_EQ (std::string (cgre::SsaoViewName (cgre::SsaoView::depth)), "depth");
}

TEST (TEST_cgre_ssao, perspective_depth_range_and_linear_distance_are_recovered)
{
	float m[16];
	Perspective (45.f, 1.5f, 0.25f, 400.f, m);

	const cgre::DepthRange r = cgre::DepthRangeOfProjection (m);
	ASSERT_TRUE (r.valid);
	EXPECT_NEAR (r.zNear, 0.25f, 1e-4f);
	EXPECT_NEAR (r.zFar, 400.f, 400.f * 1e-4f);

	for (float d : { 0.5f, 3.f, 37.f, 250.f })
		EXPECT_NEAR (cgre::EyeDistanceFromNdcDepth (m, NdcOfDistance (m, d)), d, d * 1e-3f) << d;
}

TEST (TEST_cgre_ssao, orthographic_depth_range_and_linear_distance_are_recovered)
{
	float m[16];
	Ortho (2.f, 1.f, 1.f, 9.f, m);

	const cgre::DepthRange r = cgre::DepthRangeOfProjection (m);
	ASSERT_TRUE (r.valid);
	EXPECT_NEAR (r.zNear, 1.f, 1e-5f);
	EXPECT_NEAR (r.zFar, 9.f, 1e-5f);
	EXPECT_NEAR (cgre::EyeDistanceFromNdcDepth (m, 0.f), 5.f, 1e-5f);
	EXPECT_NEAR (cgre::EyeDistanceFromNdcDepth (m, NdcOfDistance (m, 2.5f)), 2.5f, 1e-5f);
}

TEST (TEST_cgre_ssao, a_degenerate_projection_has_no_valid_range)
{
	float m[16] = { 0.f };
	EXPECT_FALSE (cgre::DepthRangeOfProjection (m).valid);
}


TEST (TEST_cgre_ssao, release_plan_follows_the_context_of_creation)
{
	int a = 0, b = 0;
	const void* ctxA = &a;
	const void* ctxB = &b;

	for (bool shared : { false, true })
	{
		const cgre::ReleasePlan same = cgre::PlanRelease (ctxA, ctxA, shared);
		EXPECT_TRUE (same.deleteFramebuffer);
		EXPECT_TRUE (same.deleteTextures);

		const cgre::ReleasePlan none = cgre::PlanRelease (ctxA, nullptr, shared);  // aucun contexte courant
		EXPECT_FALSE (none.deleteFramebuffer);
		EXPECT_FALSE (none.deleteTextures);

		const cgre::ReleasePlan untracked = cgre::PlanRelease (nullptr, nullptr, shared);   // hors Windows
		EXPECT_TRUE (untracked.deleteFramebuffer);
		EXPECT_TRUE (untracked.deleteTextures);
	}

	// Autre contexte : le FBO est toujours abandonne ; les textures ne sont
	// detruites que si les contextes partagent leurs objets.
	const cgre::ReleasePlan otherShared = cgre::PlanRelease (ctxA, ctxB, true);
	EXPECT_FALSE (otherShared.deleteFramebuffer);
	EXPECT_TRUE  (otherShared.deleteTextures);
	const cgre::ReleasePlan otherAlone = cgre::PlanRelease (ctxA, ctxB, false);
	EXPECT_FALSE (otherAlone.deleteFramebuffer);
	EXPECT_FALSE (otherAlone.deleteTextures);
}

TEST (TEST_cgre_ssao, objects_forgotten_without_deletion_are_counted_abandoned)
{
	int a = 0, b = 0;
	cgre::RenderTargetObjectCounts c;
	c.framebuffers = 3;
	c.textures     = 6;

	// Liberation sous le contexte de creation : rien d'abandonne.
	cgre::AccountRelease (c, cgre::PlanRelease (&a, &a, true), 1, 2);
	EXPECT_EQ (c.framebuffers, 2);
	EXPECT_EQ (c.textures, 4);
	EXPECT_EQ (c.abandonedFramebuffers, 0);
	EXPECT_EQ (c.abandonedTextures, 0);

	// Sous un autre contexte du groupe : le FBO est abandonne, pas les textures.
	cgre::AccountRelease (c, cgre::PlanRelease (&a, &b, true), 1, 2);
	EXPECT_EQ (c.framebuffers, 1);
	EXPECT_EQ (c.textures, 2);
	EXPECT_EQ (c.abandonedFramebuffers, 1);
	EXPECT_EQ (c.abandonedTextures, 0);

	// Sans contexte, ou par Abandon : tout est abandonne. Les objets vivants
	// tombent a zero alors que rien n'a ete detruit -- seul `abandoned` le dit.
	cgre::AccountRelease (c, cgre::ReleasePlan (), 1, 2);
	EXPECT_EQ (c.framebuffers, 0);
	EXPECT_EQ (c.textures, 0);
	EXPECT_EQ (c.abandonedFramebuffers, 2);
	EXPECT_EQ (c.abandonedTextures, 2);
}

TEST (TEST_cgre_ssao, params_outside_their_domain_are_refused)
{
	cgre::SsaoParams p;
	EXPECT_TRUE (cgre::IsValidSsaoParams (p));
	for (int s : { 0, -1, cgre::kSsaoMaxSamples + 1 })
	{
		cgre::SsaoParams q = p; q.samples = s;
		EXPECT_FALSE (cgre::IsValidSsaoParams (q)) << s;
	}
	for (float r : { 0.f, -0.1f, 0.0009f, 1.0001f, std::nanf ("") })
	{
		cgre::SsaoParams q = p; q.radiusRel = r;
		EXPECT_FALSE (cgre::IsValidSsaoParams (q)) << r;
	}
	for (float i : { 0.f, -1.f, cgre::kSsaoMaxIntensity + 0.01f, std::nanf ("") })
	{
		cgre::SsaoParams q = p; q.intensity = i;
		EXPECT_FALSE (cgre::IsValidSsaoParams (q)) << i;
	}
	cgre::SsaoParams edge;
	edge.samples = cgre::kSsaoMaxSamples; edge.radiusRel = 1.f; edge.intensity = cgre::kSsaoMaxIntensity;
	EXPECT_TRUE (cgre::IsValidSsaoParams (edge));
	edge.samples = 1;
	EXPECT_TRUE (cgre::IsValidSsaoParams (edge));
	edge.radiusRel = cgre::kSsaoMinRadiusRel;
	EXPECT_TRUE (cgre::IsValidSsaoParams (edge));
	edge.resolution = cgre::SsaoResolution::half;
	edge.blur = false;
	EXPECT_TRUE (cgre::IsValidSsaoParams (edge));
	cgre::SsaoParams badNoise = p;
	badNoise.noise = static_cast<cgre::SsaoNoise> (7);
	EXPECT_FALSE (cgre::IsValidSsaoParams (badNoise));
	cgre::SsaoParams badQ = p;
	badQ.qsrc = static_cast<cgre::SsaoQSource> (5);
	EXPECT_FALSE (cgre::IsValidSsaoParams (badQ));
	cgre::SsaoParams badP = p;
	badP.psrc = static_cast<cgre::SsaoPSource> (5);
	EXPECT_FALSE (cgre::IsValidSsaoParams (badP));
}

TEST (TEST_cgre_ssao, q_and_p_source_names_round_trip)
{
	cgre::SsaoQSource q = cgre::SsaoQSource::half;
	ASSERT_TRUE (cgre::ParseSsaoQSource (cgre::SsaoQSourceName (cgre::SsaoQSource::full), q));
	EXPECT_EQ (q, cgre::SsaoQSource::full);
	ASSERT_TRUE (cgre::ParseSsaoQSource ("half", q));
	EXPECT_EQ (q, cgre::SsaoQSource::half);
	EXPECT_FALSE (cgre::ParseSsaoQSource ("Full", q));
	EXPECT_EQ (q, cgre::SsaoQSource::half);
	cgre::SsaoPSource p = cgre::SsaoPSource::center;
	ASSERT_TRUE (cgre::ParseSsaoPSource (cgre::SsaoPSourceName (cgre::SsaoPSource::sub), p));
	EXPECT_EQ (p, cgre::SsaoPSource::sub);
	ASSERT_TRUE (cgre::ParseSsaoPSource ("center", p));
	EXPECT_EQ (p, cgre::SsaoPSource::center);
	EXPECT_FALSE (cgre::ParseSsaoPSource ("centre", p));
	EXPECT_EQ (p, cgre::SsaoPSource::center);
}

TEST (TEST_cgre_ssao, ao_variant_applies_to_half_resolution_only)
{
	cgre::SsaoParams p;
	// Defauts : aucune definition, Q au texel 1/2 et P au centre du bloc.
	EXPECT_EQ (cgre::SsaoAoVariantIndex (cgre::SsaoAoVariantOf (p)), 0);
	for (cgre::SsaoQSource q : { cgre::SsaoQSource::half, cgre::SsaoQSource::full })
		for (cgre::SsaoPSource s : { cgre::SsaoPSource::center, cgre::SsaoPSource::sub })
		{
			p.qsrc = q;
			p.psrc = s;
			p.resolution = cgre::SsaoResolution::half;
			const cgre::SsaoAoVariant v = cgre::SsaoAoVariantOf (p);
			EXPECT_EQ (v.fullQ, q == cgre::SsaoQSource::full);
			EXPECT_EQ (v.subP, s == cgre::SsaoPSource::sub);
			EXPECT_EQ (cgre::SsaoAoVariantIndex (v), (v.fullQ ? 1 : 0) + (v.subP ? 2 : 0));
			p.resolution = cgre::SsaoResolution::full;
			EXPECT_EQ (cgre::SsaoAoVariantIndex (cgre::SsaoAoVariantOf (p)), 0);
		}
}

TEST (TEST_cgre_ssao, sub_texel_index_survives_the_normal_alpha)
{
	for (int i = 0; i < 4; ++i)
	{
		const float a = cgre::SsaoSubTexelAlpha (i);
		EXPECT_GT (a, 0.1f) << i;   // reste de la geometrie (isGeometry)
		EXPECT_EQ (cgre::SsaoSubTexelOfAlpha (a), i);
		// Cible 8 bits : arrondi au 1/255 le plus proche.
		const float a8 = std::round (a * 255.f) / 255.f;
		EXPECT_EQ (cgre::SsaoSubTexelOfAlpha (a8), i) << i;
	}
}

TEST (TEST_cgre_ssao, kernel_stays_in_the_hemisphere_away_from_grazing_and_within_the_unit_ball)
{
	for (int n : { 1, 8, 16, 64 })
	{
		const std::vector<float> k = cgre::MakeHemisphereKernel (n);
		ASSERT_EQ (k.size (), static_cast<std::size_t> (3 * n));
		float minLen = 2.f, maxLen = 0.f;
		for (int i = 0; i < n; ++i)
		{
			const float x = k[3 * i], y = k[3 * i + 1], z = k[3 * i + 2];
			const float len = std::sqrt (x * x + y * y + z * z);
			minLen = (std::min) (minLen, len);
			maxLen = (std::max) (maxLen, len);
			EXPECT_GE (z / len, cgre::kSsaoKernelMinZ - 1e-5f) << n << " " << i;
		}
		EXPECT_GE (minLen, 0.1f - 1e-6f);
		EXPECT_LE (maxLen, 1.f + 1e-6f);
	}
	EXPECT_EQ (cgre::MakeHemisphereKernel (16), cgre::MakeHemisphereKernel (16));
	EXPECT_TRUE (cgre::MakeHemisphereKernel (0).empty ());
}

TEST (TEST_cgre_ssao, kernel_directions_cover_all_azimuths)
{
	// Moyenne des directions horizontales proche de zero : pas de biais d'un cote.
	const std::vector<float> k = cgre::MakeHemisphereKernel (64);
	double sx = 0.0, sy = 0.0;
	for (int i = 0; i < 64; ++i)
	{
		const double h = std::hypot ((double)k[3 * i], (double)k[3 * i + 1]);
		if (h > 0.0) { sx += k[3 * i] / h; sy += k[3 * i + 1] / h; }
	}
	EXPECT_LT (std::hypot (sx, sy) / 64.0, 0.1);
}

TEST (TEST_cgre_ssao, rotation_noise_has_sixteen_distinct_angles_in_a_turn)
{
	const std::vector<float> a = cgre::MakeRotationNoise ();
	ASSERT_EQ (a.size (), 16u);
	for (std::size_t i = 0; i < a.size (); ++i)
	{
		EXPECT_GE (a[i], 0.f);
		EXPECT_LT (a[i], 6.2831853f);
		for (std::size_t j = i + 1; j < a.size (); ++j)
			EXPECT_GT (std::fabs (a[i] - a[j]), 0.1f) << i << " " << j;
	}
}

TEST (TEST_cgre_ssao, projection_inverse_round_trips_an_eye_point)
{
	float m[16], inv[16];
	Perspective (45.f, 1.7f, 0.5f, 300.f, m);
	// Frustum decentre (glFrustum asymetrique) : termes P[8] et P[9] non nuls.
	m[8] = 0.3f;
	m[9] = -0.2f;
	ASSERT_TRUE (cgre::InvertMatrix4 (m, inv));
	const float eye[4] = { 1.5f, -2.f, -40.f, 1.f };
	float clip[4] = { 0.f, 0.f, 0.f, 0.f };
	for (int r = 0; r < 4; ++r)
		for (int c = 0; c < 4; ++c)
			clip[r] += m[c * 4 + r] * eye[c];
	float back[4] = { 0.f, 0.f, 0.f, 0.f };
	for (int r = 0; r < 4; ++r)
		for (int c = 0; c < 4; ++c)
			back[r] += inv[c * 4 + r] * clip[c];
	for (int i = 0; i < 3; ++i)
		EXPECT_NEAR (back[i] / back[3], eye[i], 1e-3f) << i;

	float singular[16] = { 0.f };
	float untouched[16];
	for (float& v : untouched) v = 7.f;
	EXPECT_FALSE (cgre::InvertMatrix4 (singular, untouched));
	EXPECT_EQ (untouched[5], 7.f);
}

TEST (TEST_cgre_ssao, kernel_is_cosine_weighted)
{
	// Ponderation en cosinus sur l'hemisphere : E[cos] = 2/3. Le plancher de
	// 0,15 ne la deplace que de 0,013.
	const std::vector<float> k = cgre::MakeHemisphereKernel (64);
	double sum = 0.0;
	for (int i = 0; i < 64; ++i)
	{
		const double x = k[3 * i], y = k[3 * i + 1], z = k[3 * i + 2];
		sum += z / std::sqrt (x * x + y * y + z * z);
	}
	EXPECT_NEAR (sum / 64.0, 2.0 / 3.0, 0.03);
}

TEST (TEST_cgre_ssao, resolution_names_round_trip)
{
	cgre::SsaoResolution r = cgre::SsaoResolution::full;
	ASSERT_TRUE (cgre::ParseSsaoResolution ("half", r));
	EXPECT_EQ (r, cgre::SsaoResolution::half);
	ASSERT_TRUE (cgre::ParseSsaoResolution (cgre::SsaoResolutionName (cgre::SsaoResolution::full), r));
	EXPECT_EQ (r, cgre::SsaoResolution::full);
	EXPECT_FALSE (cgre::ParseSsaoResolution ("Half", r));
	EXPECT_FALSE (cgre::ParseSsaoResolution ("quarter", r));
	EXPECT_EQ (r, cgre::SsaoResolution::full);
}

namespace
{
// Frame tangent des 16 angles du motif pour une normale : unitaire, dans le
// plan tangent, et 16 directions deux a deux distinctes (ecart angulaire
// minimal en degres rendu par `minSeparationDeg`).
void CheckFrames (float nx, float ny, float nz, double& minSeparationDeg)
{
	const double len = std::sqrt ((double)nx * nx + (double)ny * ny + (double)nz * nz);
	const float n[3] = { (float)(nx / len), (float)(ny / len), (float)(nz / len) };
	const std::vector<float> angles = cgre::MakeRotationNoise ();
	std::vector<std::array<float, 3>> ts;
	for (float a : angles)
	{
		float t[3], b[3];
		cgre::TangentFrame (n, a, t, b);
		const double tl = std::sqrt ((double)t[0] * t[0] + (double)t[1] * t[1] + (double)t[2] * t[2]);
		const double bl = std::sqrt ((double)b[0] * b[0] + (double)b[1] * b[1] + (double)b[2] * b[2]);
		EXPECT_NEAR (tl, 1.0, 1e-5);
		EXPECT_NEAR (bl, 1.0, 1e-5);
		EXPECT_NEAR (t[0] * n[0] + t[1] * n[1] + t[2] * n[2], 0.f, 1e-5f);
		EXPECT_NEAR (b[0] * n[0] + b[1] * n[1] + b[2] * n[2], 0.f, 1e-5f);
		EXPECT_NEAR (t[0] * b[0] + t[1] * b[1] + t[2] * b[2], 0.f, 1e-5f);
		ts.push_back ({ t[0], t[1], t[2] });
	}
	minSeparationDeg = 360.0;
	for (std::size_t i = 0; i < ts.size (); ++i)
		for (std::size_t j = i + 1; j < ts.size (); ++j)
		{
			const double d = (std::min) (1.0, (std::max) (-1.0,
				(double)(ts[i][0] * ts[j][0] + ts[i][1] * ts[j][1] + ts[i][2] * ts[j][2])));
			minSeparationDeg = (std::min) (minSeparationDeg, std::acos (d) * 180.0 / 3.14159265358979);
		}
}
} // namespace

TEST (TEST_cgre_ssao, tangent_frames_keep_sixteen_distinct_directions_for_grazing_normals)
{
	// PORTEE : ce test couvre cgre::TangentFrame, la version C++. Le shader de la
	// passe AO en porte une COPIE textuelle, qu'il ne couvre pas ; la copie est
	// exercee par les captures (plans rasants, §11.6 du plan).
	//
	// 16 angles espaces de 22,5 degres : la rotation dans le plan tangent les
	// conserve, quelle que soit la normale, y compris perpendiculaire a l'axe
	// de vue (sol, dessus d'entablement, silhouette).
	for (const std::array<float, 3>& n : { std::array<float, 3> { 0.f, 1.f, 0.f },
	                                        std::array<float, 3> { 0.f, 0.995f, 0.105f },
	                                        std::array<float, 3> { 1.f, 0.f, 0.f },
	                                        std::array<float, 3> { 0.f, 0.f, 1.f },
	                                        std::array<float, 3> { 0.3f, -0.4f, -0.866f } })
	{
		double sep = 0.0;
		CheckFrames (n[0], n[1], n[2], sep);
		EXPECT_NEAR (sep, 22.5, 0.01) << n[0] << " " << n[1] << " " << n[2];
	}
}

TEST (TEST_cgre_ssao, default_params_are_valid_and_use_the_default_intensity)
{
	const cgre::SsaoParams p;
	EXPECT_TRUE (cgre::IsValidSsaoParams (p));
	EXPECT_EQ (p.intensity, cgre::kSsaoDefaultIntensity);
	// Choix de l'utilisateur sur le temple (feasibility_ambient_occlusion.md
	// §11.13, « Reglage par defaut »), avec de la marge sous le plafond.
	EXPECT_EQ (cgre::kSsaoDefaultIntensity, 2.f);
	EXPECT_LT (cgre::kSsaoDefaultIntensity, cgre::kSsaoMaxIntensity);
	EXPECT_EQ (cgre::kSsaoMaxIntensity, 12.f);
	EXPECT_EQ (p.samples, 16);
	EXPECT_EQ (p.radiusRel, cgre::kSsaoDefaultRadiusRel);
	EXPECT_EQ (cgre::kSsaoDefaultRadiusRel, 0.05f);
	EXPECT_GT (cgre::kSsaoDefaultRadiusRel, cgre::kSsaoMinRadiusRel);
	// Pleine resolution : choix de l'utilisateur (stabilite contre cout, §11.13).
	EXPECT_EQ (p.resolution, cgre::SsaoResolution::full);
	EXPECT_TRUE (p.blur);
	EXPECT_EQ (p.noise, cgre::SsaoNoise::bayer4);
	EXPECT_EQ (p.qsrc, cgre::SsaoQSource::half);
	EXPECT_EQ (p.psrc, cgre::SsaoPSource::center);
}

TEST (TEST_cgre_ssao, published_world_radius_follows_the_current_params_and_scene_radius)
{
	// Sans contexte GL : aucune passe, seul l'etat publie est lu.
	cgre::ScreenSpaceAO ao;
	ao.SetSceneRadius (19218.5f);
	EXPECT_EQ (ao.GetStatus ().radiusWorld, cgre::SsaoRadiusWorld (cgre::kSsaoDefaultRadiusRel, 19218.5f));

	cgre::SsaoParams p;
	p.radiusRel = 0.1f;
	ASSERT_TRUE (ao.SetParams (p));
	EXPECT_EQ (ao.GetStatus ().radiusWorld, 0.1f * 19218.5f);
	p.radiusRel = 0.05f;
	ASSERT_TRUE (ao.SetParams (p));
	EXPECT_EQ (ao.GetStatus ().radiusWorld, 0.05f * 19218.5f);

	ao.SetSceneRadius (2.f);
	EXPECT_EQ (ao.GetStatus ().radiusWorld, 0.05f * 2.f);

	// Un reglage refuse ne change pas le rayon publie.
	p.radiusRel = 2.f;
	EXPECT_FALSE (ao.SetParams (p));
	EXPECT_EQ (ao.GetStatus ().radiusWorld, 0.05f * 2.f);
}

TEST (TEST_cgre_ssao, intensity_is_applied_by_the_last_pass_only)
{
	cgre::SsaoParams p;
	p.resolution = cgre::SsaoResolution::half;
	p.blur = true;
	EXPECT_EQ (cgre::SsaoIntensityPass (p), cgre::SsaoPass::upsample);
	p.blur = false;
	EXPECT_EQ (cgre::SsaoIntensityPass (p), cgre::SsaoPass::upsample);
	p.resolution = cgre::SsaoResolution::full;
	EXPECT_EQ (cgre::SsaoIntensityPass (p), cgre::SsaoPass::ao);
	p.blur = true;
	EXPECT_EQ (cgre::SsaoIntensityPass (p), cgre::SsaoPass::blur);
}

TEST (TEST_cgre_ssao, passes_run_ao_then_blur_then_upsample)
{
	using cgre::SsaoPass;
	using Seq = std::vector<SsaoPass>;
	cgre::SsaoParams p;
	p.resolution = cgre::SsaoResolution::half;
	p.blur = true;
	EXPECT_EQ (cgre::SsaoPassSequence (p), (Seq { SsaoPass::ao, SsaoPass::blur, SsaoPass::upsample }));
	p.blur = false;
	EXPECT_EQ (cgre::SsaoPassSequence (p), (Seq { SsaoPass::ao, SsaoPass::upsample }));
	p.resolution = cgre::SsaoResolution::full;
	EXPECT_EQ (cgre::SsaoPassSequence (p), (Seq { SsaoPass::ao }));
	p.blur = true;
	EXPECT_EQ (cgre::SsaoPassSequence (p), (Seq { SsaoPass::ao, SsaoPass::blur }));
	for (bool blur : { false, true })
		for (cgre::SsaoResolution r : { cgre::SsaoResolution::full, cgre::SsaoResolution::half })
		{
			p.blur = blur;
			p.resolution = r;
			EXPECT_EQ (cgre::SsaoIntensityPass (p), cgre::SsaoPassSequence (p).back ());
		}
}

TEST (TEST_cgre_ssao, sample_occlusion_ramps_from_the_bias_to_one_ramp_width_beyond)
{
	const float bias = 0.02f, ramp = 0.1f;
	// Nul jusqu'au biais, plein a biais + rampe, sur chaque facteur.
	EXPECT_EQ (cgre::SsaoSampleOcclusion (bias, 1.f, bias, ramp), 0.f);
	EXPECT_EQ (cgre::SsaoSampleOcclusion (1.f, bias, bias, ramp), 0.f);
	EXPECT_EQ (cgre::SsaoSampleOcclusion (-1.f, 1.f, bias, ramp), 0.f);
	EXPECT_EQ (cgre::SsaoSampleOcclusion (bias + ramp, bias + ramp, bias, ramp), 1.f);
	EXPECT_EQ (cgre::SsaoSampleOcclusion (10.f, 10.f, bias, ramp), 1.f);
	// Produit des deux rampes.
	EXPECT_NEAR (cgre::SsaoSampleOcclusion (bias + 0.5f * ramp, 1.f, bias, ramp), 0.5f, 1e-6f);
	EXPECT_NEAR (cgre::SsaoSampleOcclusion (bias + 0.5f * ramp, bias + 0.25f * ramp, bias, ramp), 0.125f, 1e-6f);
	// Continu et monotone : un pas de 1/1000 de rampe change le poids d'au plus 1/1000.
	float prev = 0.f;
	for (int i = 0; i <= 2000; ++i)
	{
		const float gap = bias - 0.5f * ramp + i * (ramp / 1000.f);
		const float w = cgre::SsaoSampleOcclusion (gap, 1.f, bias, ramp);
		EXPECT_GE (w, prev) << i;
		EXPECT_LE (w - prev, 1.001e-3f) << i;
		prev = w;
	}
	// Rampe nulle : le test binaire strict.
	EXPECT_EQ (cgre::SsaoSampleOcclusion (bias + 1e-4f, bias + 1e-4f, bias, 0.f), 1.f);
	EXPECT_EQ (cgre::SsaoSampleOcclusion (bias, 1.f, bias, 0.f), 0.f);
}

TEST (TEST_cgre_ssao, ramp_width_is_the_shortest_kernel_length)
{
	const std::vector<float> k = cgre::MakeHemisphereKernel (cgre::kSsaoMaxSamples);
	float minLen = 2.f;
	for (std::size_t i = 0; i + 2 < k.size (); i += 3)
		minLen = (std::min) (minLen, std::sqrt (k[i] * k[i] + k[i + 1] * k[i + 1] + k[i + 2] * k[i + 2]));
	EXPECT_GE (minLen, cgre::kSsaoRampRel);
	EXPECT_LT (minLen, 1.01f * cgre::kSsaoRampRel);
}

TEST (TEST_cgre_ssao, color_format_names_are_distinct)
{
	const cgre::TargetColorFormat all[] = { cgre::TargetColorFormat::none, cgre::TargetColorFormat::rgba8,
	                                        cgre::TargetColorFormat::rgba16f, cgre::TargetColorFormat::r8,
	                                        cgre::TargetColorFormat::r16f };
	for (std::size_t i = 0; i < 5; ++i)
		for (std::size_t j = i + 1; j < 5; ++j)
			EXPECT_STRNE (cgre::TargetColorFormatName (all[i]), cgre::TargetColorFormatName (all[j]));
	EXPECT_STREQ (cgre::TargetColorFormatName (cgre::TargetColorFormat::r16f), "r16f");
}

namespace
{
const cgre::SsaoNoise kNoises[] = { cgre::SsaoNoise::bayer4, cgre::SsaoNoise::bayer4n, cgre::SsaoNoise::p2,
                                    cgre::SsaoNoise::flat };

int ClassCount (cgre::SsaoNoise noise)
{
	const int p = cgre::SsaoNoisePeriod (noise);
	return p * p;
}

// Source assez grande pour que la fenetre du texel interieur (8 + px, 8 + py)
// n'atteigne aucun bord ; 8 est un multiple de toutes les periodes.
constexpr int kSrc = 64, kInner = 8;

// Poids effectif total de chaque classe pour le texel interieur de phase
// (px, py), voisins acceptes selon `accepted (dx, dy)`.
template <class Accept>
std::vector<double> ClassTotals (cgre::SsaoNoise noise, int px, int py, Accept accepted)
{
	float geom[5][5], w[5][5];
	for (int dy = -2; dy <= 2; ++dy)
		for (int dx = -2; dx <= 2; ++dx)
			geom[dy + 2][dx + 2] = accepted (dx, dy) ? 1.f : 0.f;
	cgre::SsaoBlurWeights (noise, kInner + px, kInner + py, kSrc, kSrc, geom, w);
	std::vector<double> totals (static_cast<std::size_t> (ClassCount (noise)), 0.0);
	for (int dy = -2; dy <= 2; ++dy)
		for (int dx = -2; dx <= 2; ++dx)
			totals[static_cast<std::size_t> (cgre::SsaoNoiseClass (noise, px + dx, py + dy))] += w[dy + 2][dx + 2];
	return totals;
}

// Azimuts distincts, sur un tour, des echantillons du noyau tournes par les
// angles des classes.
std::size_t DistinctAzimuths (cgre::SsaoNoise noise, int samples)
{
	const std::vector<float> k = cgre::MakeHemisphereKernel (samples);
	const std::vector<float> angles = cgre::MakeRotationAngles (noise, samples);
	const double turn = 2.0 * 3.14159265358979323846;
	std::vector<double> az;
	for (int i = 0; i < samples; ++i)
		for (float a : angles)
		{
			double v = std::fmod (std::atan2 ((double)k[3 * i + 1], (double)k[3 * i]) + a, turn);
			if (v < 0.0)
				v += turn;
			az.push_back (v);
		}
	std::sort (az.begin (), az.end ());
	std::size_t distinct = 0;
	for (std::size_t i = 0; i < az.size (); ++i)
		if (i == 0 || az[i] - az[i - 1] > 1e-4)
			++distinct;
	if (distinct > 1 && az.front () + turn - az.back () <= 1e-4)
		--distinct;
	return distinct;
}
} // namespace

TEST (TEST_cgre_ssao, noise_names_round_trip_and_set_period_window_and_normalisation)
{
	for (cgre::SsaoNoise n : kNoises)
	{
		cgre::SsaoNoise parsed = (n == cgre::SsaoNoise::flat) ? cgre::SsaoNoise::bayer4 : cgre::SsaoNoise::flat;
		ASSERT_TRUE (cgre::ParseSsaoNoise (cgre::SsaoNoiseName (n), parsed)) << cgre::SsaoNoiseName (n);
		EXPECT_EQ (parsed, n);
	}
	cgre::SsaoNoise untouched = cgre::SsaoNoise::p2;
	EXPECT_FALSE (cgre::ParseSsaoNoise ("Bayer4", untouched));
	EXPECT_FALSE (cgre::ParseSsaoNoise ("", untouched));
	EXPECT_EQ (untouched, cgre::SsaoNoise::p2);

	EXPECT_EQ (cgre::SsaoNoisePeriod (cgre::SsaoNoise::bayer4), 4);
	EXPECT_EQ (cgre::SsaoNoisePeriod (cgre::SsaoNoise::bayer4n), 4);
	EXPECT_EQ (cgre::SsaoNoisePeriod (cgre::SsaoNoise::p2), 2);
	EXPECT_EQ (cgre::SsaoNoisePeriod (cgre::SsaoNoise::flat), 1);
	EXPECT_EQ (cgre::SsaoBlurRadius (cgre::SsaoNoise::bayer4), 2);
	EXPECT_EQ (cgre::SsaoBlurRadius (cgre::SsaoNoise::bayer4n), 2);
	EXPECT_EQ (cgre::SsaoBlurRadius (cgre::SsaoNoise::p2), 1);
	EXPECT_EQ (cgre::SsaoBlurRadius (cgre::SsaoNoise::flat), 1);
	EXPECT_FALSE (cgre::SsaoNoiseNormalizesBlur (cgre::SsaoNoise::bayer4));
	EXPECT_TRUE (cgre::SsaoNoiseNormalizesBlur (cgre::SsaoNoise::bayer4n));
	EXPECT_TRUE (cgre::SsaoNoiseNormalizesBlur (cgre::SsaoNoise::p2));
	EXPECT_FALSE (cgre::SsaoNoiseNormalizesBlur (cgre::SsaoNoise::flat));
	// Classe : cellule du motif, negatifs compris.
	EXPECT_EQ (cgre::SsaoNoiseClass (cgre::SsaoNoise::p2, 3, 2), 1);
	EXPECT_EQ (cgre::SsaoNoiseClass (cgre::SsaoNoise::p2, -1, -1), 3);
	EXPECT_EQ (cgre::SsaoNoiseClass (cgre::SsaoNoise::bayer4, 5, 6), 2 * 4 + 1);
	EXPECT_EQ (cgre::SsaoNoiseClass (cgre::SsaoNoise::flat, 7, -3), 0);
}

TEST (TEST_cgre_ssao, blur_window_gives_every_class_the_same_nominal_weight)
{
	// Fenetre entiere acceptee : toutes les classes pesent autant, a toute
	// phase du texel.
	for (cgre::SsaoNoise n : kNoises)
	{
		const int r = cgre::SsaoBlurRadius (n);
		EXPECT_EQ (cgre::SsaoBlurTapWeight (n, r + 1, 0), 0.f);
		EXPECT_EQ (cgre::SsaoBlurTapWeight (n, 0, -r - 1), 0.f);
		EXPECT_EQ (cgre::SsaoBlurTapWeight (n, 0, 0), 1.f);
		EXPECT_EQ (cgre::SsaoBlurTapWeight (n, r, r), 0.25f);
		const int p = cgre::SsaoNoisePeriod (n);
		for (int py = 0; py < p; ++py)
			for (int px = 0; px < p; ++px)
			{
				std::vector<double> nominal (static_cast<std::size_t> (ClassCount (n)), 0.0);
				for (int dy = -2; dy <= 2; ++dy)
					for (int dx = -2; dx <= 2; ++dx)
						nominal[static_cast<std::size_t> (cgre::SsaoNoiseClass (n, px + dx, py + dy))] +=
							cgre::SsaoBlurTapWeight (n, dx, dy);
				// 1 par classe pour les periodes 4 et 2 ; la classe unique de
				// flat porte toute la fenetre 3 x 3 (2 x 2).
				const double expected = (p == 1) ? 4.0 : 1.0;
				for (double w : nominal)
					EXPECT_DOUBLE_EQ (w, expected) << cgre::SsaoNoiseName (n) << " " << px << " " << py;
				const std::vector<double> eff = ClassTotals (n, px, py, [] (int, int) { return true; });
				for (double w : eff)
					EXPECT_NEAR (w, 1.0 / ClassCount (n), 1e-6) << cgre::SsaoNoiseName (n);
			}
	}
}

TEST (TEST_cgre_ssao, p2_normalised_blur_keeps_every_class_at_one_quarter_on_any_half_plane_through_the_pixel)
{
	// Demi-plan ferme contenant le pixel, 8 orientations (pas de 45 degres) :
	// les voisins de l'autre cote d'un pli sont rejetes. Chaque classe du
	// motif 2 x 2 garde un poids de 1/4, a toute phase du texel.
	const double kPiD = 3.14159265358979323846;
	for (int o = 0; o < 8; ++o)
	{
		const double c = std::cos (o * kPiD / 4.0), s = std::sin (o * kPiD / 4.0);
		auto side = [c, s] (int dx, int dy) { return dx * c + dy * s >= -1e-9; };
		for (int py = 0; py < 2; ++py)
			for (int px = 0; px < 2; ++px)
			{
				const std::vector<double> t = ClassTotals (cgre::SsaoNoise::p2, px, py, side);
				ASSERT_EQ (t.size (), 4u);
				double sum = 0.0;
				for (double w : t)
				{
					EXPECT_NEAR (w, 0.25, 1e-6) << o << " " << px << " " << py;
					sum += w;
				}
				EXPECT_NEAR (sum, 1.0, 1e-6);
			}
	}
}

TEST (TEST_cgre_ssao, bayer4_blur_loses_the_class_balance_on_some_half_plane)
{
	// Temoin : le meme demi-plan desequilibre le motif 4 x 4, normalise
	// (classes manquantes) ou non (poids inegaux).
	const double kPiD = 3.14159265358979323846;
	bool missing = false, unequal = false;
	for (int o = 0; o < 8; ++o)
	{
		const double c = std::cos (o * kPiD / 4.0), s = std::sin (o * kPiD / 4.0);
		auto side = [c, s] (int dx, int dy) { return dx * c + dy * s >= -1e-9; };
		for (int py = 0; py < 4; ++py)
			for (int px = 0; px < 4; ++px)
			{
				for (double w : ClassTotals (cgre::SsaoNoise::bayer4n, px, py, side))
					missing = missing || w == 0.0;
				const std::vector<double> t = ClassTotals (cgre::SsaoNoise::bayer4, px, py, side);
				const auto mm = std::minmax_element (t.begin (), t.end ());
				unequal = unequal || (*mm.second - *mm.first > 1e-3);
			}
	}
	EXPECT_TRUE (missing);
	EXPECT_TRUE (unequal);
}

TEST (TEST_cgre_ssao, blur_without_normalisation_rescales_the_accepted_nominal_weights)
{
	// Voisins x >= 0 acceptes avec un poids geometrique 0,5 a x = 1 : le flou
	// non normalise rend poids nominal x geom / somme.
	float geom[5][5], w[5][5];
	for (int dy = -2; dy <= 2; ++dy)
		for (int dx = -2; dx <= 2; ++dx)
			geom[dy + 2][dx + 2] = (dx < 0) ? 0.f : (dx == 1 ? 0.5f : 1.f);
	cgre::SsaoBlurWeights (cgre::SsaoNoise::bayer4, kInner + 1, kInner + 2, kSrc, kSrc, geom, w);
	double sum = 0.0, expected = 0.0;
	for (int dy = -2; dy <= 2; ++dy)
		for (int dx = -2; dx <= 2; ++dx)
			expected += cgre::SsaoBlurTapWeight (cgre::SsaoNoise::bayer4, dx, dy) * geom[dy + 2][dx + 2];
	for (int dy = -2; dy <= 2; ++dy)
		for (int dx = -2; dx <= 2; ++dx)
		{
			EXPECT_NEAR (w[dy + 2][dx + 2],
			             cgre::SsaoBlurTapWeight (cgre::SsaoNoise::bayer4, dx, dy) * geom[dy + 2][dx + 2] / expected,
			             1e-6);
			sum += w[dy + 2][dx + 2];
		}
	EXPECT_NEAR (sum, 1.0, 1e-6);
	// Aucun voisin : tous les poids a 0.
	float none[5][5] = {};
	cgre::SsaoBlurWeights (cgre::SsaoNoise::p2, kInner, kInner, kSrc, kSrc, none, w);
	for (int dy = 0; dy < 5; ++dy)
		for (int dx = 0; dx < 5; ++dx)
			EXPECT_EQ (w[dy][dx], 0.f);
}

TEST (TEST_cgre_ssao, a_class_carried_only_by_a_negligible_weight_is_absent_from_the_normalised_blur)
{
	// p2, texel interieur de phase (0, 0) : colonne dx = 0 acceptee (classes 0
	// et 2) ; colonne dx = -1 (classes 1 et 3) au poids geometrique g.
	auto run = [] (float g) {
		float geom[5][5] = {}, w[5][5];
		for (int dy = -2; dy <= 2; ++dy)
		{
			geom[dy + 2][2] = 1.f;
			geom[dy + 2][1] = g;
		}
		cgre::SsaoBlurWeights (cgre::SsaoNoise::p2, kInner, kInner, kSrc, kSrc, geom, w);
		std::vector<double> t (4, 0.0);
		for (int dy = -2; dy <= 2; ++dy)
			for (int dx = -2; dx <= 2; ++dx)
				t[static_cast<std::size_t> (cgre::SsaoNoiseClass (cgre::SsaoNoise::p2, dx, dy))] += w[dy + 2][dx + 2];
		return t;
	};
	const std::vector<double> negligible = run (1e-4f);
	EXPECT_NEAR (negligible[0], 0.5, 1e-6);
	EXPECT_NEAR (negligible[2], 0.5, 1e-6);
	EXPECT_EQ (negligible[1], 0.0);
	EXPECT_EQ (negligible[3], 0.0);
	const std::vector<double> present = run (0.1f);
	for (double v : present)
		EXPECT_NEAR (v, 0.25, 1e-6);
}

TEST (TEST_cgre_ssao, blur_taps_beyond_the_border_are_clamped_and_take_the_class_of_the_border_texel)
{
	// p2, texel (0, 0) d'une source 8 x 8, fenetre entiere acceptee : les taps
	// dx = -1 et dy = -1 relisent la colonne et la ligne 0, donc la classe 0.
	// La classe 3 (x et y impairs) ne garde que le tap (1, 1) : il porte 1/4.
	float geom[5][5], w[5][5];
	for (auto& row : geom)
		for (float& g : row)
			g = 1.f;
	cgre::SsaoBlurWeights (cgre::SsaoNoise::p2, 0, 0, 8, 8, geom, w);
	EXPECT_NEAR (w[3][3], 0.25, 1e-6);
	// Classe 0 : taps (-1|0, -1|0), poids nominaux 0,25 + 0,5 + 0,5 + 1 = 2,25.
	EXPECT_NEAR (w[1][1], 0.25 * 0.25 / 2.25, 1e-6);
	EXPECT_NEAR (w[2][2], 0.25 * 1.0 / 2.25, 1e-6);
	double sum = 0.0;
	for (const auto& row : w)
		for (float v : row)
			sum += v;
	EXPECT_NEAR (sum, 1.0, 1e-6);
	// Coin oppose (7, 7) : symetrique.
	cgre::SsaoBlurWeights (cgre::SsaoNoise::p2, 7, 7, 8, 8, geom, w);
	EXPECT_NEAR (w[1][1], 0.25, 1e-6);
	// Le meme texel au milieu d'une grande source : les quatre taps diagonaux
	// se partagent la classe 3.
	cgre::SsaoBlurWeights (cgre::SsaoNoise::p2, kInner, kInner, kSrc, kSrc, geom, w);
	EXPECT_NEAR (w[3][3], 0.0625, 1e-6);
}

TEST (TEST_cgre_ssao, rotation_angles_per_pattern)
{
	EXPECT_EQ (cgre::MakeRotationAngles (cgre::SsaoNoise::bayer4, 16), cgre::MakeRotationNoise ());
	EXPECT_EQ (cgre::MakeRotationAngles (cgre::SsaoNoise::bayer4n, 16), cgre::MakeRotationNoise ());
	const std::vector<float> flat = cgre::MakeRotationAngles (cgre::SsaoNoise::flat, 16);
	ASSERT_EQ (flat.size (), 1u);
	EXPECT_EQ (flat[0], cgre::MakeRotationNoise ()[0]);
	// p2 : 2 pi (k + 1/2) / (4 N), rangs k = 0, 2, 3, 1 sur les cellules 0 a 3,
	// tous dans le premier intervalle entre deux azimuts du noyau.
	for (int n : { 1, 8, 16, 64 })
	{
		const std::vector<float> a = cgre::MakeRotationAngles (cgre::SsaoNoise::p2, n);
		ASSERT_EQ (a.size (), 4u);
		const int rank[4] = { 0, 2, 3, 1 };
		for (int c = 0; c < 4; ++c)
		{
			const float ac = a[static_cast<std::size_t> (c)];
			EXPECT_NEAR (ac, 2.0 * 3.14159265358979323846 * (rank[c] + 0.5) / (4.0 * n), 1e-6) << n << " " << c;
			EXPECT_LT (ac, 2.0 * 3.14159265358979323846 / n);
		}
	}
}

TEST (TEST_cgre_ssao, p2_angles_interleave_with_the_kernel_azimuths)
{
	// Le motif 4 x 4 d'aujourd'hui decale les 16 azimuts du noyau de multiples
	// de 2 pi / 16 : ses 16 classes echantillonnent les memes 16 azimuts.
	EXPECT_EQ (DistinctAzimuths (cgre::SsaoNoise::bayer4, 16), 16u);
	// p2 : K N azimuts distincts (K = 4 classes), pour toute puissance de 2.
	for (int n : { 1, 2, 4, 8, 16, 32, 64 })
		EXPECT_EQ (DistinctAzimuths (cgre::SsaoNoise::p2, n), static_cast<std::size_t> (4 * n)) << n;
	// Hors puissances de 2, les azimuts du noyau (suite de van der Corput) ne
	// sont plus equidistants : seuls N = 3 x 2^j perdent des azimuts, 10 N / 3
	// au lieu de 4 N.
	for (int n = 1; n <= cgre::kSsaoMaxSamples; ++n)
	{
		const bool threeTimesPow2 = (n % 3 == 0) && (((n / 3) & (n / 3 - 1)) == 0);
		const std::size_t expected = threeTimesPow2 ? static_cast<std::size_t> (10 * n / 3)
		                                            : static_cast<std::size_t> (4 * n);
		EXPECT_EQ (DistinctAzimuths (cgre::SsaoNoise::p2, n), expected) << n;
	}
}

#endif // CG_HAS_CGRE
