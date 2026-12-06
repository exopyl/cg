#include "ssao.h"

#include "diagnostics.h"
#include "gl_program.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <initializer_list>
#include <iterator>
#include <map>
#include <sstream>
#include <utility>

namespace cgre
{

namespace
{
	// Erreurs relevees au plus par controle : sans contexte courant, certains
	// pilotes rendent une erreur a chaque appel sans jamais vider la file.
	constexpr int kMaxGlErrorsPerCheck = 16;

	constexpr double kPi = 3.14159265358979323846;

	// Ecart minimal pour qu'un echantillon soit occulte, en fraction du
	// rayon ; le shader le porte au moins a kBiasDepthSteps pas de
	// quantification de la profondeur 24 bits au pixel.
	constexpr float kBiasRel        = 0.02f;
	constexpr float kBiasDepthSteps = 4.f;

	// Tolerance au plan tangent du flou et de la remontee, en fraction du rayon.
	constexpr float kPlaneTolRel = 0.2f;

	// ALPHA DE LA NORMALE, partage par la reduction et les passes qui lisent
	// la pre-passe : 0 sur le fond, 1 sur la geometrie.
	const char* kGeometryAlphaGlsl = R"GLSL(
const float kGeometryAlphaMin = 0.1;
bool isGeometry (float alpha)
{
    return alpha > kGeometryAlphaMin;
}
)GLSL";

	// RECONSTRUCTION DES POSITIONS, partagee par la passe AO, le flou et la
	// remontee. Position d'un texel de la source : en pleine resolution, son
	// centre ; a mi-resolution, le centre du bloc 2 x 2, avec la profondeur la
	// plus proche du bloc.
	const char* kReconstructionGlsl = R"GLSL(
uniform vec4  uInvFull;        // 1 / taille pleine resolution
uniform float uHalf;           // 1 : source a mi-resolution
uniform mat4  uInvProj;

vec2 positionUV (vec2 texel)
{
    if (uHalf < 0.5)
        return (texel + 0.5) * uInvFull.xy;
    return (2.0 * texel + 1.0) * uInvFull.xy;
}

vec3 eyePosition (vec2 uv, float depth)
{
    vec4 e = uInvProj * vec4 (uv * 2.0 - 1.0, depth * 2.0 - 1.0, 1.0);
    return e.xyz / e.w;
}
)GLSL";

	// INTENSITE, partagee par les passes qui peuvent ecrire l'AO finale : la
	// derniere passe recoit l'exposant, les autres 1 et ecrivent l'AO lineaire
	// telle quelle (pow (x, 1) n'est pas exact sur tous les pilotes).
	const char* kIntensityGlsl = R"GLSL(
uniform float uIntensity;

float withIntensity (float ao)
{
    return (uIntensity == 1.0) ? ao : pow (max (ao, 0.0), uIntensity);
}
)GLSL";

	// Source avec les fragments communs inseres apres la ligne #version :
	// le seuil alpha, puis la reconstruction et l'intensite si `pass`.
	// `define`, s'il n'est pas vide, est defini juste apres la ligne #version.
	std::string WithCommonGlsl (const char* source, bool pass, const char* define = "")
	{
		std::string s = source;
		const std::string::size_type version = s.find ("#version");
		const std::string::size_type eol = (version == std::string::npos) ? std::string::npos : s.find ('\n', version);
		if (eol != std::string::npos)
			s.insert (eol + 1, (*define ? std::string ("#define ") + define + "\n" : std::string ()) +
			                   kGeometryAlphaGlsl +
			                   (pass ? std::string (kReconstructionGlsl) + kIntensityGlsl : std::string ()));
		return s;
	}

	const char* kPrepassVertexSource = R"GLSL(
#version 120

varying vec3 vPosEye;

void main ()
{
    vec4 eye = gl_ModelViewMatrix * gl_Vertex;
    vPosEye = eye.xyz;
    // Le plan de coupe de glClipPlane, comme au programme de surface.
    gl_ClipVertex = eye;
    // La transformation exacte du pipeline fixe, donc la profondeur de la
    // passe principale.
    gl_Position = ftransform ();
}
)GLSL";

	const char* kPrepassFragmentSource = R"GLSL(
#version 120

varying vec3 vPosEye;

void main ()
{
    // Normale du plan du triangle : les derivees d'une position interpolee
    // restent dans ce plan, y compris aux pixels auxiliaires du quad 2x2.
    vec3 c = cross (dFdx (vPosEye), dFdy (vPosEye));
    float len = length (c);
    vec3 n = (len > 0.0) ? c / len : vec3 (0.0, 0.0, 1.0);
    // Tournee vers l'observateur, face avant ou arriere. La direction de
    // l'oeil est l'axe +z en projection orthographique (P[2][3] nul), et
    // -vPosEye en perspective.
    vec3 toEye = (gl_ProjectionMatrix[2][3] == 0.0) ? vec3 (0.0, 0.0, 1.0) : -vPosEye;
    if (dot (n, toEye) < 0.0)
        n = -n;
    gl_FragColor = vec4 (n * 0.5 + 0.5, 1.0);
}
)GLSL";

	// Quad plein ecran : les sommets sont donnes en NDC.
	const char* kFullscreenVertexSource = R"GLSL(
#version 120

void main ()
{
    gl_Position = vec4 (gl_Vertex.xy, 0.0, 1.0);
}
)GLSL";

	const char* kAOFragmentSource = R"GLSL(
#version 120

uniform sampler2D uDepth;      // unite 0
uniform sampler2D uNormal;     // unite 1
uniform vec4  uInvSize;        // 1 / taille de la source (et de la cible)
uniform mat4  uProj;
uniform float uRadius;         // unites oeil (= monde : la vue ne change pas l'echelle)
uniform float uBias;           // biais minimal, unites oeil
uniform float uBiasSteps;      // biais minimal en pas de quantification de la profondeur
uniform float uRamp;           // largeur des rampes du poids, unites oeil
uniform int   uSamples;
uniform vec3  uKernel[64];
uniform float uNoise[16];      // motif 4 x 4, cellule y * 4 + x
uniform float uNoiseP2[4];     // motif 2 x 2, cellule y * 2 + x
uniform int   uPeriod;         // 2 : uNoiseP2 ; 1 : uNoise[0] partout ; toute autre valeur : uNoise
#ifdef QSRC_FULL
uniform sampler2D uDepthFull;  // profondeur de la pre-passe, unite 2
#endif


void main ()
{
    vec2 texel = floor (gl_FragCoord.xy);
    vec2 uv = (texel + 0.5) * uInvSize.xy;
    vec4 nt = texture2D (uNormal, uv);
    if (!isGeometry (nt.a))
    {
        gl_FragColor = vec4 (1.0);
        return;
    }
    float depth = texture2D (uDepth, uv).r;
#ifdef PSRC_SUB
    float sub = clamp (floor (nt.a * 4.0 - 0.5), 0.0, 3.0);
    vec2 puv = (2.0 * texel + vec2 (mod (sub, 2.0), floor (sub * 0.5)) + 0.5) * uInvFull.xy;
#else
    vec2 puv = positionUV (texel);
#endif
    vec3 P = eyePosition (puv, depth);
    vec3 N = normalize (nt.xyz * 2.0 - 1.0);

    float step = abs (eyePosition (puv, depth + 1.0 / 16777215.0).z - P.z);
    float bias = max (uBias, uBiasSteps * step);

    // Repere tangent continu (Duff et al. 2017), tourne de l'angle de la
    // classe du texel dans le motif : copie de cgre::TangentFrame.
    float a;
    if (uPeriod == 2)
        a = uNoiseP2[int (mod (gl_FragCoord.y, 2.0)) * 2 + int (mod (gl_FragCoord.x, 2.0))];
    else if (uPeriod == 1)
        a = uNoise[0];
    else
    {
        int cell = int (mod (gl_FragCoord.y, 4.0)) * 4 + int (mod (gl_FragCoord.x, 4.0));
        a = uNoise[cell];
    }
    float s  = (N.z >= 0.0) ? 1.0 : -1.0;
    float a_ = -1.0 / (s + N.z);
    float b_ = N.x * N.y * a_;
    vec3 T0 = vec3 (1.0 + s * N.x * N.x * a_, s * b_, -s * N.x);
    vec3 B0 = vec3 (b_, s + N.y * N.y * a_, -N.y);
    vec3 T = cos (a) * T0 + sin (a) * B0;
    vec3 B = cross (N, T);

    vec2 texelOfFull = uInvFull.xy * (uHalf < 0.5 ? 1.0 : 2.0);
    float occlusion = 0.0;
    for (int i = 0; i < 64; ++i)
    {
        if (i >= uSamples)
            break;
        vec3 k = uKernel[i];
        vec3 S = P + (T * k.x + B * k.y + N * k.z) * uRadius;
        vec4 c = uProj * vec4 (S, 1.0);
        if (c.w <= 0.0)
            continue;
        vec2 suv = c.xy / c.w * 0.5 + 0.5;
        if (suv.x < 0.0 || suv.y < 0.0 || suv.x >= 1.0 || suv.y >= 1.0)
            continue;
        // Texel de la source qui couvre la position projetee ; Q est
        // reconstruit a la position dont il porte la profondeur, sinon il sort
        // du plan d'autant que la pente de profondeur par texel (surface rasante).
#ifdef QSRC_FULL
        vec2 st = min (floor (suv / uInvFull.xy), 1.0 / uInvFull.xy - 1.0);
        vec2 tuv = (st + 0.5) * uInvFull.xy;
        float sd = texture2D (uDepthFull, tuv).r;
        if (!(sd < 1.0))
            continue;
        vec3 Q = eyePosition (tuv, sd);
#else
        vec2 st = min (floor (suv / texelOfFull), 1.0 / uInvSize.xy - 1.0);
        vec2 tuv = (st + 0.5) * uInvSize.xy;
        vec4 sn = texture2D (uNormal, tuv);
        if (!isGeometry (sn.a))
            continue;
        float sd = texture2D (uDepth, tuv).r;
        vec3 Q = eyePosition (positionUV (st), sd);
#endif
        // Poids : la surface vue cache l'echantillon ET s'eleve au-dessus du
        // plan tangent du pixel, chacune par une rampe au-dela du biais ; la
        // seconde ecarte le plan du pixel lui-meme. Copie de
        // cgre::SsaoSampleOcclusion.
        // Test d'ecart : une surface a plus d'un rayon du pixel n'occulte pas
        // (silhouette devant un fond lointain).
        float range = 1.0 - smoothstep (0.75 * uRadius, uRadius, length (Q - P));
        float hidden = clamp ((Q.z - S.z - bias) / uRamp, 0.0, 1.0) *
                       clamp ((dot (Q - P, N) - bias) / uRamp, 0.0, 1.0);
        occlusion += hidden * range;
    }
    float ao = 1.0 - occlusion / float (uSamples);
    gl_FragColor = vec4 (vec3 (withIntensity (ao)), 1.0);
}
)GLSL";

	// Reduction 2 x 2 : le texel le plus proche de l'oeil et sa normale.
	// Variante SUBTEXEL (psrc sub) : l'alpha porte l'indice du texel retenu
	// (cgre::SsaoSubTexelAlpha).
	const char* kDownsampleFragmentSource = R"GLSL(
#version 120

uniform sampler2D uDepth;      // pleine resolution, unite 0
uniform sampler2D uNormal;     // pleine resolution, unite 1
uniform vec4 uInvSrcSize;      // 1 / taille de la source

void main ()
{
    vec2 base = floor (gl_FragCoord.xy) * 2.0;
    vec2 srcSize = 1.0 / uInvSrcSize.xy;
    float best = 2.0;
    vec4 normal = vec4 (0.0);
#ifdef SUBTEXEL
    float index = 0.0;
#endif
    for (int j = 0; j < 2; ++j)
        for (int i = 0; i < 2; ++i)
        {
            vec2 t = base + vec2 (float (i), float (j));
            // Texel hors de la source (largeur ou hauteur impaire) : ignore.
            if (t.x >= srcSize.x || t.y >= srcSize.y)
                continue;
            vec2 uv = (t + 0.5) * uInvSrcSize.xy;
            float d = texture2D (uDepth, uv).r;
            if (d < best)
            {
                best = d;
                normal = texture2D (uNormal, uv);
#ifdef SUBTEXEL
                index = float (i + 2 * j);
#endif
            }
        }
    gl_FragDepth = best;
#ifdef SUBTEXEL
    gl_FragColor = vec4 (normal.rgb, isGeometry (normal.a) ? 0.25 + 0.25 * index : 0.0);
#else
    gl_FragColor = vec4 (normal.rgb, isGeometry (normal.a) ? 1.0 : 0.0);
#endif
}
)GLSL";

	// Flou centre dont la fenetre suit la periode du motif : 5 x 5 de poids
	// (1/2, 1, 1, 1, 1/2) par axe pour la periode 4, 3 x 3 de poids (1/2, 1, 1/2)
	// pour les periodes 2 et 1. Chaque classe du motif y pese le meme poids
	// total, sans le decalage d'un demi-pixel d'une fenetre paire. Poids
	// geometrique : voisin a moins de uPlaneTol du plan tangent du pixel, et
	// accord des normales ; le fond est ignore. Normalise par classe, chaque
	// classe presente pese 1 / (nombre de classes presentes) : copie de
	// cgre::SsaoBlurWeights. Accumulateurs par classe dans des mat4 (une
	// cellule par classe : x mod P, y mod P), alimentes par produit exterieur
	// de vecteurs unitaires, sans indexation dynamique. La periode 4 sans
	// normalisation a son bloc a part : les accumulateurs par classe changent
	// le dernier bit du resultat.
	const char* kBlurFragmentSource = R"GLSL(
#version 120

uniform sampler2D uAO;         // unite 0
uniform sampler2D uDepth;      // unite 1
uniform sampler2D uNormal;     // unite 2
uniform vec4  uInvSize;
uniform float uPlaneTol;
uniform int   uPeriod;         // 2 ou 1 ; toute autre valeur : 4
uniform float uNormalize;      // 1 : normalise par classe
uniform float uClassMin;       // poids total au-dessus duquel une classe est presente

vec4 oneHot (float i)
{
    return vec4 (equal (vec4 (i), vec4 (0.0, 1.0, 2.0, 3.0)));
}

// Poids geometrique du voisin `st` (coordonnees `suv`) pour le pixel (P, N) :
// 0 sur le fond ; sinon test du plan tangent x accord des normales.
float neighbourWeight (vec3 P, vec3 N, vec2 st, vec2 suv)
{
    vec4 sn = texture2D (uNormal, suv);
    if (!isGeometry (sn.a))
        return 0.0;
    vec3 Q = eyePosition (positionUV (st), texture2D (uDepth, suv).r);
    vec3 M = normalize (sn.xyz * 2.0 - 1.0);
    return (abs (dot (Q - P, N)) < uPlaneTol ? 1.0 : 0.0) * pow (max (dot (M, N), 0.0), 8.0);
}

void main ()
{
    vec2 texel = floor (gl_FragCoord.xy);
    vec2 uv = (texel + 0.5) * uInvSize.xy;
    vec4 nt = texture2D (uNormal, uv);
    if (!isGeometry (nt.a))
    {
        gl_FragColor = vec4 (1.0);
        return;
    }
    vec3 P = eyePosition (positionUV (texel), texture2D (uDepth, uv).r);
    vec3 N = normalize (nt.xyz * 2.0 - 1.0);
    if (uNormalize < 0.5 && uPeriod != 1 && uPeriod != 2)
    {
        float sum = 0.0, wsum = 0.0;
        for (int y = -2; y <= 2; ++y)
            for (int x = -2; x <= 2; ++x)
            {
                vec2 st = clamp (texel + vec2 (float (x), float (y)), vec2 (0.0), 1.0 / uInvSize.xy - 1.0);
                vec2 suv = (st + 0.5) * uInvSize.xy;
                float g = neighbourWeight (P, N, st, suv);
                if (g == 0.0)
                    continue;
                float wt = (abs (x) == 2 ? 0.5 : 1.0) * (abs (y) == 2 ? 0.5 : 1.0);
                float w = wt * g;
                sum  += texture2D (uAO, suv).r * w;
                wsum += w;
            }
        float ao = (wsum > 0.0) ? sum / wsum : texture2D (uAO, uv).r;
        gl_FragColor = vec4 (vec3 (withIntensity (ao)), 1.0);
        return;
    }
    float period = (uPeriod == 1 || uPeriod == 2) ? float (uPeriod) : 4.0;
    bool wide = (period > 3.0);
    float sum = 0.0, wsum = 0.0;
    mat4 csum = mat4 (0.0), cw = mat4 (0.0);
    for (int y = -2; y <= 2; ++y)
        for (int x = -2; x <= 2; ++x)
        {
            float wt;
            if (wide)
                wt = (abs (x) == 2 ? 0.5 : 1.0) * (abs (y) == 2 ? 0.5 : 1.0);
            else
                wt = (abs (x) == 2 || abs (y) == 2) ? 0.0 : (abs (x) == 1 ? 0.5 : 1.0) * (abs (y) == 1 ? 0.5 : 1.0);
            if (wt == 0.0)
                continue;
            vec2 st = clamp (texel + vec2 (float (x), float (y)), vec2 (0.0), 1.0 / uInvSize.xy - 1.0);
            vec2 suv = (st + 0.5) * uInvSize.xy;
            float g = neighbourWeight (P, N, st, suv);
            if (g == 0.0)
                continue;
            float w = wt * g;
            float v = texture2D (uAO, suv).r;
            sum  += v * w;
            wsum += w;
            vec2 c = mod (st, period);
            mat4 m = outerProduct (oneHot (c.x), oneHot (c.y));
            csum += m * (v * w);
            cw   += m * w;
        }
    float ao;
    if (uNormalize > 0.5)
    {
        vec4 means = vec4 (0.0), present = vec4 (0.0);
        for (int i = 0; i < 4; ++i)
        {
            vec4 has = vec4 (greaterThan (cw[i], vec4 (uClassMin)));
            means   += has * csum[i] / max (cw[i], vec4 (uClassMin));
            present += has;
        }
        float classes = dot (present, vec4 (1.0));
        ao = (classes > 0.0) ? dot (means, vec4 (1.0)) / classes : texture2D (uAO, uv).r;
    }
    else
        ao = (wsum > 0.0) ? sum / wsum : texture2D (uAO, uv).r;
    gl_FragColor = vec4 (vec3 (withIntensity (ao)), 1.0);
}
)GLSL";

	// Remontee mi -> pleine resolution : les quatre texels voisins, ponderes
	// bilineairement et par l'accord geometrique avec le pixel plein ; sans
	// voisin compatible, le texel le plus proche du plan tangent. Variante
	// SHOW_FALLBACK (vue fallback) : 0 sur ce repli, 1 ailleurs ; le programme
	// du rendu ne la compile pas.
	const char* kUpsampleFragmentSource = R"GLSL(
#version 120

uniform sampler2D uAO;          // mi-resolution, unite 0
uniform sampler2D uHalfDepth;   // unite 1
uniform sampler2D uHalfNormal;  // unite 2
uniform sampler2D uDepth;       // pleine resolution, unite 3
uniform sampler2D uNormal;      // unite 4
uniform vec4  uInvSize;         // 1 / taille pleine
uniform vec4  uInvHalfSize;     // 1 / taille mi-resolution
uniform float uPlaneTol;


void main ()
{
    vec2 uv = gl_FragCoord.xy * uInvSize.xy;
    vec4 nt = texture2D (uNormal, uv);
    if (!isGeometry (nt.a))
    {
        gl_FragColor = vec4 (1.0);
        return;
    }
    vec3 P = eyePosition (uv, texture2D (uDepth, uv).r);
    vec3 N = normalize (nt.xyz * 2.0 - 1.0);

    vec2 base = floor (gl_FragCoord.xy * 0.5 - 0.5);
    float sum = 0.0, wsum = 0.0;
    float bestDist = 1e30, bestAO = 1.0;
    for (int j = 0; j < 2; ++j)
        for (int i = 0; i < 2; ++i)
        {
            vec2 hc = clamp (base + vec2 (float (i), float (j)), vec2 (0.0), 1.0 / uInvHalfSize.xy - 1.0);
            vec2 huv = (hc + 0.5) * uInvHalfSize.xy;
            vec4 hn = texture2D (uHalfNormal, huv);
            if (!isGeometry (hn.a))
                continue;
            vec3 Q = eyePosition (positionUV (hc), texture2D (uHalfDepth, huv).r);
            float dist = abs (dot (Q - P, N));
            float ao = texture2D (uAO, huv).r;
            if (dist < bestDist)
            {
                bestDist = dist;
                bestAO = ao;
            }
            // Poids de distance au centre du bloc, ou la valeur d'AO est
            // reputee calculee, y compris quand la passe AO place P au
            // sous-texel (PSRC_SUB).
            vec2 sub = 2.0 * hc + 1.0;
            vec2 dp = sub - gl_FragCoord.xy;
            float wb = 1.0 / (0.25 + dot (dp, dp));
            float w = wb * (dist < uPlaneTol ? 1.0 : 0.0) *
                      pow (max (dot (normalize (hn.xyz * 2.0 - 1.0), N), 0.0), 8.0);
            sum  += ao * w;
            wsum += w;
        }
#ifdef SHOW_FALLBACK
    gl_FragColor = vec4 (vec3 ((wsum > 1e-4) ? 1.0 : 0.0), 1.0);
    return;
#endif
    float ao = (wsum > 1e-4) ? sum / wsum : bestAO;
    gl_FragColor = vec4 (vec3 (withIntensity (ao)), 1.0);
}
)GLSL";

	const char* kViewFragmentSource = R"GLSL(
#version 120

uniform sampler2D uTexture;
uniform int  uMode;        // 1 profondeur, 2 normale, 3 AO
uniform vec4 uInvSize;     // 1 / largeur, 1 / hauteur du viewport
uniform vec4 uProj;        // P[10], P[11], P[14], P[15] (colonnes majeures)
uniform vec4 uRange;       // near, far

void main ()
{
    vec4 t = texture2D (uTexture, gl_FragCoord.xy * uInvSize.xy);
    if (uMode == 1)
    {
        float d = t.r;
        if (d >= 1.0)
        {
            gl_FragColor = vec4 (1.0);
            return;
        }
        float ndc  = d * 2.0 - 1.0;
        float zEye = (uProj.z - ndc * uProj.w) / (ndc * uProj.y - uProj.x);
        float v    = clamp ((-zEye - uRange.x) / (uRange.y - uRange.x), 0.0, 1.0);
        gl_FragColor = vec4 (vec3 (v), 1.0);
    }
    else if (uMode == 3)
    {
        gl_FragColor = vec4 (vec3 (t.r), 1.0);
    }
    else
    {
        gl_FragColor = vec4 (t.rgb, 1.0);
    }
}
)GLSL";

	struct LazyProgram
	{
		bool      attempted = false;
		GlProgram program;
	};
	LazyProgram g_prepass;
	// PASSE AO : une variante du preprocesseur par rang de SsaoAoVariant
	// (0 : sans definition), chacune avec les tableaux d'uniformes deja
	// televerses (un uniforme est un etat du programme).
	struct AoProgram
	{
		LazyProgram lazy;
		int  kernelSamples  = -1;
		bool noiseUploaded  = false;
		int  noiseP2Samples = -1;   // N des angles du motif 2 x 2 televerses
	};
	AoProgram g_ao[4];
	const char* const kAoDefines[4] = { "", "QSRC_FULL", "PSRC_SUB", "QSRC_FULL\n#define PSRC_SUB" };
	const char* const kAoNames[4]   = { "ssao-ao", "ssao-ao-qfull", "ssao-ao-psub", "ssao-ao-qfull-psub" };
	LazyProgram g_downsample;
	LazyProgram g_downsampleSub;
	LazyProgram g_blur;
	LazyProgram g_upsample;
	LazyProgram g_upsampleFallback;
	LazyProgram g_view;


	const GlProgram* BuildOnce (LazyProgram& p, const char* vertex, const char* fragment, const char* name)
	{
		if (p.attempted)
			return p.program.IsValid () ? &p.program : nullptr;
		p.attempted = true;
		std::map<GLenum, std::string> sources;
		sources[GL_VERTEX_SHADER]   = vertex;
		sources[GL_FRAGMENT_SHADER] = fragment;
		if (!p.program.Build (sources, name))
		{
			Logf ("Programme %s indisponible : AO ecran inactive.", name);
			return nullptr;
		}
		return &p.program;
	}

	int ProgramState (const LazyProgram& p)
	{
		if (!p.attempted)
			return -1;
		return p.program.IsValid () ? 1 : 0;
	}

	// Rend le programme courant d'avant, quel qu'il soit.
	class ProgramGuard
	{
	public:
		ProgramGuard ()  { glGetIntegerv (GL_CURRENT_PROGRAM, &m_previous); }
		~ProgramGuard () { glUseProgram ((GLuint)m_previous); }
		ProgramGuard (const ProgramGuard&)            = delete;
		ProgramGuard& operator= (const ProgramGuard&) = delete;
	private:
		GLint m_previous = 0;
	};

	// Tous les attributs serveur et client, rendus a la sortie.
	class AttribGuard
	{
	public:
		AttribGuard ()
		{
			glPushAttrib (GL_ALL_ATTRIB_BITS);
			glPushClientAttrib (GL_CLIENT_ALL_ATTRIB_BITS);
		}
		~AttribGuard ()
		{
			glPopClientAttrib ();
			glPopAttrib ();
		}
		AttribGuard (const AttribGuard&)            = delete;
		AttribGuard& operator= (const AttribGuard&) = delete;
	};

	void DrawFullscreenQuad ()
	{
		glBegin (GL_TRIANGLE_STRIP);
		glVertex2f (-1.f, -1.f);
		glVertex2f ( 1.f, -1.f);
		glVertex2f (-1.f,  1.f);
		glVertex2f ( 1.f,  1.f);
		glEnd ();
	}

	// Etat commun des passes plein ecran.
	void FullscreenPassState ()
	{
		glDisable (GL_DEPTH_TEST);
		glDepthMask (GL_FALSE);
		glDisable (GL_BLEND);
		glDisable (GL_LIGHTING);
		glDisable (GL_CULL_FACE);
		glDisable (GL_CLIP_PLANE0);
		glDisable (GL_POLYGON_OFFSET_FILL);
		glDisable (GL_SCISSOR_TEST);
		glDisable (GL_DITHER);
	}

	void BindTextures (std::initializer_list<GLuint> textures)
	{
		GLenum unit = GL_TEXTURE0;
		for (GLuint t : textures)
		{
			glActiveTexture (unit++);
			glBindTexture (GL_TEXTURE_2D, t);
		}
		glActiveTexture (GL_TEXTURE0);
	}

	void SetInvSize (const GlProgram* p, const char* name, const RenderTargetDesc& d)
	{
		const float v[4] = { 1.f / (float)d.width, 1.f / (float)d.height, 0.f, 0.f };
		p->SetVec4 (name, v);
	}

	double RadicalInverse (unsigned i, unsigned base)
	{
		double inv = 1.0 / base, f = inv, r = 0.0;
		while (i > 0)
		{
			r += f * (i % base);
			i /= base;
			f *= inv;
		}
		return r;
	}

	RenderTargetDesc DescOf (int w, int h, TargetColorFormat color, bool depth)
	{
		RenderTargetDesc d;
		d.width = w;
		d.height = h;
		d.color = color;
		d.depthTexture = depth;
		return d;
	}
}

const char* SsaoViewName (SsaoView view)
{
	switch (view)
	{
	case SsaoView::none:   return "none";
	case SsaoView::depth:  return "depth";
	case SsaoView::normal: return "normal";
	case SsaoView::ao:     return "ao";
	case SsaoView::aoraw:  return "aoraw";
	case SsaoView::fallback: return "fallback";
	}
	return "?";
}

bool ParseSsaoView (const std::string& name, SsaoView& out)
{
	for (SsaoView v : { SsaoView::none, SsaoView::depth, SsaoView::normal, SsaoView::ao, SsaoView::aoraw,
	                    SsaoView::fallback })
	{
		if (name == SsaoViewName (v))
		{
			out = v;
			return true;
		}
	}
	return false;
}

const char* SsaoResolutionName (SsaoResolution r)
{
	return r == SsaoResolution::half ? "half" : "full";
}

bool ParseSsaoResolution (const std::string& name, SsaoResolution& out)
{
	if (name == "full") { out = SsaoResolution::full; return true; }
	if (name == "half") { out = SsaoResolution::half; return true; }
	return false;
}

namespace
{
	constexpr SsaoNoise kAllNoises[] = { SsaoNoise::bayer4, SsaoNoise::bayer4n, SsaoNoise::p2, SsaoNoise::flat };

	bool IsKnownNoise (SsaoNoise noise)
	{
		return std::find (std::begin (kAllNoises), std::end (kAllNoises), noise) != std::end (kAllNoises);
	}

	int PositiveMod (int v, int m)
	{
		const int r = v % m;
		return (r < 0) ? r + m : r;
	}
}

const char* SsaoNoiseName (SsaoNoise noise)
{
	switch (noise)
	{
	case SsaoNoise::bayer4:  return "bayer4";
	case SsaoNoise::bayer4n: return "bayer4n";
	case SsaoNoise::p2:      return "p2";
	case SsaoNoise::flat:    return "flat";
	}
	return "?";
}

bool ParseSsaoNoise (const std::string& name, SsaoNoise& out)
{
	for (SsaoNoise n : kAllNoises)
	{
		if (name == SsaoNoiseName (n))
		{
			out = n;
			return true;
		}
	}
	return false;
}

int SsaoNoisePeriod (SsaoNoise noise)
{
	switch (noise)
	{
	case SsaoNoise::p2:   return 2;
	case SsaoNoise::flat: return 1;
	default:              return 4;
	}
}

bool SsaoNoiseNormalizesBlur (SsaoNoise noise)
{
	return noise == SsaoNoise::bayer4n || noise == SsaoNoise::p2;
}

int SsaoBlurRadius (SsaoNoise noise)
{
	return SsaoNoisePeriod (noise) == 4 ? 2 : 1;
}

float SsaoBlurTapWeight (SsaoNoise noise, int dx, int dy)
{
	const int r = SsaoBlurRadius (noise);
	if (std::abs (dx) > r || std::abs (dy) > r)
		return 0.f;
	auto axis = [r] (int d) { return std::abs (d) == r ? 0.5f : 1.f; };
	return axis (dx) * axis (dy);
}

int SsaoNoiseClass (SsaoNoise noise, int x, int y)
{
	const int p = SsaoNoisePeriod (noise);
	return PositiveMod (y, p) * p + PositiveMod (x, p);
}

std::vector<float> MakeRotationAngles (SsaoNoise noise, int samples)
{
	switch (noise)
	{
	case SsaoNoise::p2:
	{
		static const int kRank[4] = { 0, 2, 3, 1 };
		const int n = (std::max) (samples, 1);
		std::vector<float> a (4);
		for (int c = 0; c < 4; ++c)
			a[static_cast<std::size_t> (c)] = (float)(2.0 * kPi * (kRank[c] + 0.5) / (4.0 * n));
		return a;
	}
	case SsaoNoise::flat:
		return { MakeRotationNoise ().front () };
	default:
		return MakeRotationNoise ();
	}
}

void SsaoBlurWeights (SsaoNoise noise, int px, int py, int width, int height, const float geom[5][5],
                      float out[5][5])
{
	constexpr int kClasses = 16;
	auto classOf = [noise, px, py, width, height] (int dx, int dy) {
		const int x = (std::min) ((std::max) (px + dx, 0), (std::max) (width - 1, 0));
		const int y = (std::min) ((std::max) (py + dy, 0), (std::max) (height - 1, 0));
		return SsaoNoiseClass (noise, x, y);
	};
	double classWeight[kClasses] = { 0.0 };
	double total = 0.0;
	for (int dy = -2; dy <= 2; ++dy)
		for (int dx = -2; dx <= 2; ++dx)
		{
			const double w = (double)SsaoBlurTapWeight (noise, dx, dy) * geom[dy + 2][dx + 2];
			out[dy + 2][dx + 2] = (float)w;
			classWeight[classOf (dx, dy)] += w;
			total += w;
		}
	int present = 0;
	for (double w : classWeight)
		if (w > kSsaoClassMinWeight)
			++present;
	for (int dy = -2; dy <= 2; ++dy)
		for (int dx = -2; dx <= 2; ++dx)
		{
			float& o = out[dy + 2][dx + 2];
			if (!(total > 0.0))
				o = 0.f;
			else if (SsaoNoiseNormalizesBlur (noise))
			{
				const double cw = classWeight[classOf (dx, dy)];
				o = (cw > kSsaoClassMinWeight) ? (float)(o / cw / present) : 0.f;
			}
			else
				o = (float)(o / total);
		}
}

const char* SsaoQSourceName (SsaoQSource q)
{
	return q == SsaoQSource::full ? "full" : "half";
}

bool ParseSsaoQSource (const std::string& name, SsaoQSource& out)
{
	if (name == "half") { out = SsaoQSource::half; return true; }
	if (name == "full") { out = SsaoQSource::full; return true; }
	return false;
}

const char* SsaoPSourceName (SsaoPSource p)
{
	return p == SsaoPSource::sub ? "sub" : "center";
}

bool ParseSsaoPSource (const std::string& name, SsaoPSource& out)
{
	if (name == "center") { out = SsaoPSource::center; return true; }
	if (name == "sub")    { out = SsaoPSource::sub; return true; }
	return false;
}

SsaoAoVariant SsaoAoVariantOf (const SsaoParams& p)
{
	SsaoAoVariant v;
	const bool half = (p.resolution == SsaoResolution::half);
	v.fullQ = half && p.qsrc == SsaoQSource::full;
	v.subP  = half && p.psrc == SsaoPSource::sub;
	return v;
}

int SsaoAoVariantIndex (const SsaoAoVariant& v)
{
	return (v.fullQ ? 1 : 0) + (v.subP ? 2 : 0);
}

float SsaoSubTexelAlpha (int index)
{
	return 0.25f + 0.25f * (float)index;
}

int SsaoSubTexelOfAlpha (float alpha)
{
	const int i = (int)std::floor (alpha * 4.f - 0.5f);
	return (std::min) ((std::max) (i, 0), 3);
}

bool IsValidSsaoParams (const SsaoParams& p)
{
	return p.samples >= 1 && p.samples <= kSsaoMaxSamples &&
	       p.radiusRel >= kSsaoMinRadiusRel && p.radiusRel <= 1.f &&
	       p.intensity > 0.f && p.intensity <= kSsaoMaxIntensity &&
	       (p.resolution == SsaoResolution::full || p.resolution == SsaoResolution::half) &&
	       IsKnownNoise (p.noise) &&
	       (p.qsrc == SsaoQSource::half || p.qsrc == SsaoQSource::full) &&
	       (p.psrc == SsaoPSource::center || p.psrc == SsaoPSource::sub);
}

std::vector<SsaoPass> SsaoPassSequence (const SsaoParams& p)
{
	std::vector<SsaoPass> passes { SsaoPass::ao };
	if (p.blur)
		passes.push_back (SsaoPass::blur);
	if (p.resolution == SsaoResolution::half)
		passes.push_back (SsaoPass::upsample);
	return passes;
}

SsaoPass SsaoIntensityPass (const SsaoParams& p)
{
	return SsaoPassSequence (p).back ();
}

float SsaoSampleOcclusion (float depthGap, float height, float bias, float ramp)
{
	if (!(ramp > 0.f))
		return (depthGap > bias && height > bias) ? 1.f : 0.f;
	auto rampOf = [bias, ramp] (float x) { return (std::min) (1.f, (std::max) (0.f, (x - bias) / ramp)); };
	return rampOf (depthGap) * rampOf (height);
}

std::vector<float> MakeHemisphereKernel (int n)
{
	std::vector<float> k;
	if (n <= 0)
		return k;
	k.reserve (static_cast<std::size_t> (n) * 3);
	const double zMin2 = (double)kSsaoKernelMinZ * kSsaoKernelMinZ;
	for (int i = 0; i < n; ++i)
	{
		// Ponderation en cosinus : z = sqrt (1 - u), u limite pour z >= zMin.
		const double u   = (i + 0.5) / n * (1.0 - zMin2);
		const double z   = std::sqrt (1.0 - u);
		const double rxy = std::sqrt ((std::max) (0.0, 1.0 - z * z));
		const double phi = 2.0 * kPi * RadicalInverse ((unsigned)i, 2);
		// Longueur decorrelee de la direction (suite de base 3).
		const double s     = RadicalInverse ((unsigned)i + 1, 3);
		const double scale = 0.1 + 0.9 * s * s;
		k.push_back ((float)(rxy * std::cos (phi) * scale));
		k.push_back ((float)(rxy * std::sin (phi) * scale));
		k.push_back ((float)(z * scale));
	}
	return k;
}

std::vector<float> MakeRotationNoise ()
{
	static const int kBayer[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
	std::vector<float> a (16);
	for (int i = 0; i < 16; ++i)
		a[static_cast<std::size_t> (i)] = (float)(2.0 * kPi * (kBayer[i] + 0.5) / 16.0);
	return a;
}

void TangentFrame (const float n[3], float angle, float t[3], float b[3])
{
	const float s  = (n[2] >= 0.f) ? 1.f : -1.f;
	const float a_ = -1.f / (s + n[2]);
	const float b_ = n[0] * n[1] * a_;
	const float t0[3] = { 1.f + s * n[0] * n[0] * a_, s * b_, -s * n[0] };
	const float b0[3] = { b_, s + n[1] * n[1] * a_, -n[1] };
	const float c = std::cos (angle), si = std::sin (angle);
	for (int i = 0; i < 3; ++i)
		t[i] = c * t0[i] + si * b0[i];
	b[0] = n[1] * t[2] - n[2] * t[1];
	b[1] = n[2] * t[0] - n[0] * t[2];
	b[2] = n[0] * t[1] - n[1] * t[0];
}

TargetSize ScaledTargetSize (int viewportWidth, int viewportHeight, int divisor, int maxSize)
{
	if (viewportWidth <= 0 || viewportHeight <= 0 || divisor <= 0)
		return {};
	TargetSize size;
	size.width  = (viewportWidth  + divisor - 1) / divisor;
	size.height = (viewportHeight + divisor - 1) / divisor;
	if (size.width > maxSize || size.height > maxSize)
		return {};
	return size;
}

float EyeDistanceFromNdcDepth (const float projection[16], float ndcZ)
{
	const float p10 = projection[10], p11 = projection[11];
	const float p14 = projection[14], p15 = projection[15];
	const float zEye = (p14 - ndcZ * p15) / (ndcZ * p11 - p10);
	return -zEye;
}

DepthRange DepthRangeOfProjection (const float projection[16])
{
	DepthRange r;
	r.zNear = EyeDistanceFromNdcDepth (projection, -1.f);
	r.zFar  = EyeDistanceFromNdcDepth (projection,  1.f);
	r.valid = std::isfinite (r.zNear) && std::isfinite (r.zFar) && r.zFar > r.zNear;
	return r;
}

bool InvertMatrix4 (const float m[16], float out[16])
{
	double a[4][8];
	for (int r = 0; r < 4; ++r)
		for (int c = 0; c < 4; ++c)
		{
			a[r][c]     = m[c * 4 + r];
			a[r][c + 4] = (r == c) ? 1.0 : 0.0;
		}
	for (int col = 0; col < 4; ++col)
	{
		int pivot = col;
		for (int r = col + 1; r < 4; ++r)
			if (std::fabs (a[r][col]) > std::fabs (a[pivot][col]))
				pivot = r;
		if (!(std::fabs (a[pivot][col]) > 1e-300))
			return false;
		if (pivot != col)
			for (int c = 0; c < 8; ++c)
				std::swap (a[pivot][c], a[col][c]);
		const double inv = 1.0 / a[col][col];
		for (int c = 0; c < 8; ++c)
			a[col][c] *= inv;
		for (int r = 0; r < 4; ++r)
		{
			if (r == col)
				continue;
			const double f = a[r][col];
			for (int c = 0; c < 8; ++c)
				a[r][c] -= f * a[col][c];
		}
	}
	for (int r = 0; r < 4; ++r)
		for (int c = 0; c < 4; ++c)
			out[c * 4 + r] = (float)a[r][c + 4];
	return true;
}

const ScreenSpaceAO::Support& ScreenSpaceAO::QuerySupport ()
{
	if (m_support.queried)
		return m_support;
	m_support.queried = true;

	const GLubyte* version = glGetString (GL_VERSION);
	m_support.glVersion = version ? (const char*)version : "(null)";
	glGetIntegerv (GL_MAX_TEXTURE_SIZE, &m_support.maxTextureSize);
	m_support.available  = FramebufferObjectsAvailable ();
	m_support.floatColor = GLAD_GL_VERSION_3_0 != 0;
	m_support.blit       = GLAD_GL_VERSION_3_0 != 0 && glBlitFramebuffer != nullptr;
	if (!m_support.available)
		m_support.reason = "OpenGL 3.0 framebuffer objects unavailable (glad is generated without extensions)";
	return m_support;
}

void ScreenSpaceAO::ForEachTarget (const std::function<void (RenderTarget&)>& fn)
{
	for (RenderTarget* t : { &m_target, &m_halfTarget, &m_aoTarget, &m_blurTarget, &m_finalTarget })
		fn (*t);
}

void ScreenSpaceAO::SetSharedGroup (bool shared)
{
	m_sharedGroup = shared;
	ForEachTarget ([shared] (RenderTarget& t) { t.SetSharedGroup (shared); });
}

bool ScreenSpaceAO::HasObjects () const
{
	return m_target.HasObjects () || m_halfTarget.HasObjects () || m_aoTarget.HasObjects () ||
	       m_blurTarget.HasObjects () || m_finalTarget.HasObjects ();
}

bool ScreenSpaceAO::SetEnabled (bool enabled)
{
	if (!enabled)
	{
		Release ();
		m_enabled = false;
		return true;
	}
	if (!QuerySupport ().available)
		return false;
	if (!m_enabled)
	{
		m_prepasses = 0;
		m_aoPasses = 0;
		m_glErrors = 0;
		m_foreignGlErrors = 0;
		m_lastGlError.clear ();
		m_aoSkip.clear ();
	}
	m_enabled = true;
	return true;
}

void ScreenSpaceAO::SkipFrame (const char* reason)
{
	m_prepassValid = false;
	m_rawAO = m_finalAO = nullptr;
	m_aoSkip = reason;
}

bool ScreenSpaceAO::SetForce (float value)
{
	if (!(value < 0.f || (value >= 0.f && value <= 1.f)))
		return false;
	m_force = (value < 0.f) ? -1.f : value;
	return true;
}

bool ScreenSpaceAO::CompositionBinding (ScreenAOBinding& out) const
{
	out = ScreenAOBinding ();
	if (!m_enabled || !m_prepassValid)
		return false;
	const bool forced = (m_force >= 0.f);
	if (!forced && (!m_finalAO || !m_depthRange.valid))
		return false;
	const RenderTargetDesc& d = m_target.Desc ();
	out.active       = true;
	out.aoTexture    = m_finalAO ? m_finalAO->ColorTexture () : 0;
	out.depthTexture = m_target.DepthTexture ();
	out.invWidth     = 1.f / (float)d.width;
	out.invHeight    = 1.f / (float)d.height;
	out.proj[0] = m_projection[10];
	out.proj[1] = m_projection[11];
	out.proj[2] = m_projection[14];
	out.proj[3] = m_projection[15];
	out.force = m_force;
	out.maxTolerance = kPlaneTolRel * m_radiusWorld;
	return true;
}

void ScreenSpaceAO::DisableAndAbandon ()
{
	Abandon ();
	m_enabled = false;
}

bool ScreenSpaceAO::SetParams (const SsaoParams& params)
{
	if (!IsValidSsaoParams (params))
		return false;
	m_params = params;
	return true;
}

void ScreenSpaceAO::CheckGlErrors (const char* label)
{
	for (int i = 0; i < kMaxGlErrorsPerCheck; ++i)
	{
		const GLenum e = glGetError ();
		if (e == GL_NO_ERROR)
			break;
		++m_glErrors;
		std::ostringstream os;
		os << label << " 0x" << std::hex << (unsigned)e;
		m_lastGlError = os.str ();
		Logf ("AO ecran : erreur GL 0x%04X apres %s.", (unsigned)e, label);
	}
}

bool ScreenSpaceAO::RenderPrepass (const std::function<void ()>& drawGeometry)
{
	m_prepassValid = false;
	m_rawAO = m_finalAO = nullptr;
	if (!m_enabled)
	{
		m_aoSkip = "disabled";
		return false;
	}
	if (!m_support.available)
	{
		m_aoSkip = "framebuffer objects unavailable";
		return false;
	}

	const bool diagnostic = (m_view != SsaoView::none);
	if (diagnostic)
	{
		for (int i = 0; i < kMaxGlErrorsPerCheck && glGetError () != GL_NO_ERROR; ++i)
			++m_foreignGlErrors;
	}

	const GlProgram* program = BuildOnce (g_prepass, kPrepassVertexSource, kPrepassFragmentSource,
	                                      "ssao-prepass");
	if (!program)
	{
		m_aoSkip = "prepass program failed to build";
		return false;
	}

	GLint viewport[4] = { 0, 0, 0, 0 };
	glGetIntegerv (GL_VIEWPORT, viewport);
	const TargetSize size = ScaledTargetSize (viewport[2], viewport[3], 1, m_support.maxTextureSize);
	const TargetColorFormat normalFormat =
		m_support.floatColor ? TargetColorFormat::rgba16f : TargetColorFormat::rgba8;

	const bool ready = m_target.Ensure (DescOf (size.width, size.height, normalFormat, true));
	if (diagnostic)
		CheckGlErrors ("ssao target");
	if (!ready)
	{
		std::ostringstream os;
		os << "prepass target incomplete (" << size.width << "x" << size.height << ")";
		m_aoSkip = os.str ();
		return false;
	}

	glGetFloatv (GL_PROJECTION_MATRIX, m_projection);
	m_depthRange = DepthRangeOfProjection (m_projection);

	{
		const ProgramGuard programGuard;
		const AttribGuard attribGuard;
		const RenderTargetBinding binding (m_target);

		glDisable (GL_BLEND);
		glDisable (GL_SCISSOR_TEST);
		// Le tramage deplacerait l'encodage de la normale en RGBA8.
		glDisable (GL_DITHER);
		glEnable (GL_DEPTH_TEST);
		glDepthFunc (GL_LESS);
		glDepthMask (GL_TRUE);
		glColorMask (GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
		glClearColor (0.f, 0.f, 0.f, 0.f);
		glClearDepth (1.0);
		glClear (GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		program->Use ();
		if (drawGeometry)
			drawGeometry ();
	}

	++m_prepasses;
	m_prepassValid = true;
	if (diagnostic)
		CheckGlErrors ("ssao prepass");

	if (RenderAO ())
		++m_aoPasses;
	if (diagnostic)
		CheckGlErrors ("ssao ao passes");

	CGRE_CHECK_GL ("ScreenSpaceAO::RenderPrepass");
	return true;
}

bool ScreenSpaceAO::RenderAO ()
{
	const bool half = (m_params.resolution == SsaoResolution::half);
	// Cibles a la resolution de la source (AO, flou) : R16F ; remontee : R8.
	const TargetColorFormat aoFormat =
		m_support.floatColor ? TargetColorFormat::r16f : TargetColorFormat::rgba8;
	const TargetColorFormat finalFormat =
		m_support.floatColor ? TargetColorFormat::r8 : TargetColorFormat::rgba8;
	const TargetColorFormat normalFormat =
		m_support.floatColor ? TargetColorFormat::rgba16f : TargetColorFormat::rgba8;

	const std::vector<SsaoPass> passes = SsaoPassSequence (m_params);
	const bool blur     = std::find (passes.begin (), passes.end (), SsaoPass::blur) != passes.end ();
	const bool upsample = std::find (passes.begin (), passes.end (), SsaoPass::upsample) != passes.end ();

	// Cibles inutiles dans ce mode : liberees, pour que les objets vivants
	// decrivent le mode courant.
	if (!half)
		m_halfTarget.Release ();
	if (!upsample)
		m_finalTarget.Release ();
	if (!blur)
		m_blurTarget.Release ();

	m_radiusWorld = SsaoRadiusWorld (m_params.radiusRel, m_sceneRadius);
	if (!(m_radiusWorld > 0.f) || !std::isfinite (m_radiusWorld))
	{
		m_aoSkip = "radius not positive (no scene bounds)";
		return false;
	}
	float invProj[16];
	if (!InvertMatrix4 (m_projection, invProj))
	{
		m_aoSkip = "singular projection";
		return false;
	}

	const SsaoAoVariant variant = SsaoAoVariantOf (m_params);
	AoProgram& ao = g_ao[SsaoAoVariantIndex (variant)];
	const GlProgram* aoProgram   = BuildOnce (ao.lazy, kFullscreenVertexSource,
	                                          WithCommonGlsl (kAOFragmentSource, true,
	                                                          kAoDefines[SsaoAoVariantIndex (variant)]).c_str (),
	                                          kAoNames[SsaoAoVariantIndex (variant)]);
	const GlProgram* downProgram = !half ? nullptr
		: variant.subP ? BuildOnce (g_downsampleSub, kFullscreenVertexSource,
		                            WithCommonGlsl (kDownsampleFragmentSource, false, "SUBTEXEL").c_str (),
		                            "ssao-downsample-subtexel")
		               : BuildOnce (g_downsample, kFullscreenVertexSource,
		                            WithCommonGlsl (kDownsampleFragmentSource, false).c_str (), "ssao-downsample");
	const GlProgram* blurProgram = blur ? BuildOnce (g_blur, kFullscreenVertexSource,
	                                                          WithCommonGlsl (kBlurFragmentSource, true).c_str (), "ssao-blur") : nullptr;
	const bool fallbackView = (m_view == SsaoView::fallback);
	const GlProgram* upProgram   = !upsample ? nullptr
		: fallbackView ? BuildOnce (g_upsampleFallback, kFullscreenVertexSource,
		                            WithCommonGlsl (kUpsampleFragmentSource, true, "SHOW_FALLBACK").c_str (),
		                            "ssao-upsample-fallback")
		               : BuildOnce (g_upsample, kFullscreenVertexSource,
		                            WithCommonGlsl (kUpsampleFragmentSource, true).c_str (), "ssao-upsample");
	if (!aoProgram || (half && !downProgram) || (upsample && !upProgram) || (blur && !blurProgram))
	{
		m_aoSkip = "an AO program failed to build";
		return false;
	}

	const RenderTargetDesc& full = m_target.Desc ();
	const RenderTarget* source = &m_target;
	if (half)
	{
		const TargetSize hs = ScaledTargetSize (full.width, full.height, 2, m_support.maxTextureSize);
		if (!m_halfTarget.Ensure (DescOf (hs.width, hs.height, normalFormat, true)))
		{
			m_aoSkip = "half-resolution target incomplete";
			return false;
		}
		source = &m_halfTarget;
	}
	const RenderTargetDesc& src = source->Desc ();
	if (!m_aoTarget.Ensure (DescOf (src.width, src.height, aoFormat, false)))
	{
		m_aoSkip = "AO target incomplete";
		return false;
	}
	if (blur && !m_blurTarget.Ensure (DescOf (src.width, src.height, aoFormat, false)))
	{
		m_aoSkip = "blur target incomplete";
		return false;
	}
	if (upsample && !m_finalTarget.Ensure (DescOf (full.width, full.height, finalFormat, false)))
	{
		m_aoSkip = "full-resolution AO target incomplete";
		return false;
	}

	const float planeTol = kPlaneTolRel * m_radiusWorld;
	const ProgramGuard programGuard;
	const AttribGuard attribGuard;
	FullscreenPassState ();

	if (half)
	{
		const RenderTargetBinding binding (m_halfTarget);
		glEnable (GL_DEPTH_TEST);
		glDepthFunc (GL_ALWAYS);
		glDepthMask (GL_TRUE);
		BindTextures ({ m_target.DepthTexture (), m_target.ColorTexture () });
		downProgram->Use ();
		downProgram->SetInt ("uDepth", 0);
		downProgram->SetInt ("uNormal", 1);
		SetInvSize (downProgram, "uInvSrcSize", full);
		DrawFullscreenQuad ();
		glDisable (GL_DEPTH_TEST);
		glDepthMask (GL_FALSE);
	}

	// Chaque passe lit l'AO de la precedente ; la derniere applique
	// l'intensite et ecrit l'AO finale.
	const RenderTarget* current = nullptr;
	for (SsaoPass pass : passes)
	{
		const float intensity = (pass == passes.back ()) ? m_params.intensity : 1.f;
		switch (pass)
		{
		case SsaoPass::ao:
		{
			const RenderTargetBinding binding (m_aoTarget);
			if (variant.fullQ)
				BindTextures ({ source->DepthTexture (), source->ColorTexture (), m_target.DepthTexture () });
			else
				BindTextures ({ source->DepthTexture (), source->ColorTexture () });
			aoProgram->Use ();
			aoProgram->SetInt ("uDepth", 0);
			aoProgram->SetInt ("uNormal", 1);
			if (variant.fullQ)
				aoProgram->SetInt ("uDepthFull", 2);
			SetInvSize (aoProgram, "uInvSize", src);
			SetInvSize (aoProgram, "uInvFull", full);
			aoProgram->SetFloat ("uHalf", half ? 1.f : 0.f);
			aoProgram->SetMat4 ("uProj", m_projection);
			aoProgram->SetMat4 ("uInvProj", invProj);
			aoProgram->SetFloat ("uRadius", m_radiusWorld);
			aoProgram->SetFloat ("uBias", kBiasRel * m_radiusWorld);
			aoProgram->SetFloat ("uBiasSteps", kBiasDepthSteps);
			aoProgram->SetFloat ("uRamp", kSsaoRampRel * m_radiusWorld);
			aoProgram->SetFloat ("uIntensity", intensity);
			aoProgram->SetInt ("uSamples", m_params.samples);
			if (ao.kernelSamples != m_params.samples)
			{
				const std::vector<float> kernel = MakeHemisphereKernel (m_params.samples);
				const GLint loc = aoProgram->UniformLocation ("uKernel");
				if (loc >= 0)
					glUniform3fv (loc, m_params.samples, kernel.data ());
				ao.kernelSamples = m_params.samples;
			}
			if (!ao.noiseUploaded)
			{
				static const std::vector<float> noise = MakeRotationNoise ();
				const GLint loc = aoProgram->UniformLocation ("uNoise");
				if (loc >= 0)
					glUniform1fv (loc, 16, noise.data ());
				ao.noiseUploaded = true;
			}
			if (m_params.noise == SsaoNoise::p2 && ao.noiseP2Samples != m_params.samples)
			{
				const std::vector<float> angles = MakeRotationAngles (SsaoNoise::p2, m_params.samples);
				const GLint loc = aoProgram->UniformLocation ("uNoiseP2");
				if (loc >= 0)
					glUniform1fv (loc, (GLsizei)angles.size (), angles.data ());
				ao.noiseP2Samples = m_params.samples;
			}
			aoProgram->SetInt ("uPeriod", SsaoNoisePeriod (m_params.noise));
			DrawFullscreenQuad ();
			current = &m_aoTarget;
			break;
		}
		case SsaoPass::blur:
		{
			const RenderTargetBinding binding (m_blurTarget);
			BindTextures ({ current->ColorTexture (), source->DepthTexture (), source->ColorTexture () });
			blurProgram->Use ();
			blurProgram->SetInt ("uAO", 0);
			blurProgram->SetInt ("uDepth", 1);
			blurProgram->SetInt ("uNormal", 2);
			SetInvSize (blurProgram, "uInvSize", src);
			SetInvSize (blurProgram, "uInvFull", full);
			blurProgram->SetFloat ("uHalf", half ? 1.f : 0.f);
			blurProgram->SetMat4 ("uInvProj", invProj);
			blurProgram->SetFloat ("uPlaneTol", planeTol);
			blurProgram->SetFloat ("uIntensity", intensity);
			blurProgram->SetInt ("uPeriod", SsaoNoisePeriod (m_params.noise));
			blurProgram->SetFloat ("uNormalize", SsaoNoiseNormalizesBlur (m_params.noise) ? 1.f : 0.f);
			blurProgram->SetFloat ("uClassMin", kSsaoClassMinWeight);
			DrawFullscreenQuad ();
			current = &m_blurTarget;
			break;
		}
		case SsaoPass::upsample:
		{
			const RenderTargetBinding binding (m_finalTarget);
			BindTextures ({ current->ColorTexture (), m_halfTarget.DepthTexture (), m_halfTarget.ColorTexture (),
			                m_target.DepthTexture (), m_target.ColorTexture () });
			upProgram->Use ();
			upProgram->SetInt ("uAO", 0);
			upProgram->SetInt ("uHalfDepth", 1);
			upProgram->SetInt ("uHalfNormal", 2);
			upProgram->SetInt ("uDepth", 3);
			upProgram->SetInt ("uNormal", 4);
			SetInvSize (upProgram, "uInvSize", full);
			SetInvSize (upProgram, "uInvHalfSize", src);
			SetInvSize (upProgram, "uInvFull", full);
			upProgram->SetFloat ("uHalf", 1.f);
			upProgram->SetMat4 ("uInvProj", invProj);
			upProgram->SetFloat ("uPlaneTol", planeTol);
			upProgram->SetFloat ("uIntensity", intensity);
			DrawFullscreenQuad ();
			current = &m_finalTarget;
			break;
		}
		}
	}

	m_rawAO   = &m_aoTarget;
	m_finalAO = current;
	m_aoSkip.clear ();
	return true;
}

bool ScreenSpaceAO::DrawView ()
{
	if (m_view == SsaoView::none || !m_prepassValid)
		return false;
	if (m_view == SsaoView::depth && !m_depthRange.valid)
		return false;
	const bool fallbackView = (m_view == SsaoView::fallback);
	if (fallbackView && (m_finalAO == nullptr || SsaoIntensityPass (m_params) != SsaoPass::upsample))
		return false;
	const bool aoView = (m_view == SsaoView::ao || m_view == SsaoView::aoraw || fallbackView);
	const RenderTarget* aoTarget = (m_view == SsaoView::aoraw) ? m_rawAO : m_finalAO;
	if (aoView && !aoTarget)
		return false;
	const GlProgram* program = BuildOnce (g_view, kFullscreenVertexSource, kViewFragmentSource, "ssao-view");
	if (!program)
		return false;

	GLuint texture = m_target.ColorTexture ();
	int mode = 2;
	if (m_view == SsaoView::depth)
	{
		texture = m_target.DepthTexture ();
		mode = 1;
	}
	else if (aoView)
	{
		texture = aoTarget->ColorTexture ();
		mode = 3;
	}
	GLint viewport[4] = { 0, 0, 0, 0 };
	glGetIntegerv (GL_VIEWPORT, viewport);
	if (viewport[2] <= 0 || viewport[3] <= 0)
		return false;
	{
		const ProgramGuard programGuard;
		const AttribGuard attribGuard;

		FullscreenPassState ();
		BindTextures ({ texture });
		program->Use ();
		program->SetInt ("uTexture", 0);
		program->SetInt ("uMode", mode);
		const float invSize[4] = { 1.f / (float)viewport[2], 1.f / (float)viewport[3], 0.f, 0.f };
		program->SetVec4 ("uInvSize", invSize);
		const float proj[4] = { m_projection[10], m_projection[11], m_projection[14], m_projection[15] };
		program->SetVec4 ("uProj", proj);
		const float range[4] = { m_depthRange.zNear, m_depthRange.zFar, 0.f, 0.f };
		program->SetVec4 ("uRange", range);

		DrawFullscreenQuad ();
	}
	CheckGlErrors ("ssao view");
	return true;
}

void ScreenSpaceAO::Release ()
{
	ForEachTarget ([] (RenderTarget& t) { t.Release (); });
	m_prepassValid = false;
	m_rawAO = m_finalAO = nullptr;
}

void ScreenSpaceAO::Abandon ()
{
	ForEachTarget ([] (RenderTarget& t) { t.Abandon (); });
	m_prepassValid = false;
	m_rawAO = m_finalAO = nullptr;
}

ScreenSpaceAO::Status ScreenSpaceAO::GetStatus () const
{
	auto targetStatus = [] (const RenderTarget& t) {
		TargetStatus s;
		s.desc = t.Desc ();
		s.complete = t.IsComplete ();
		return s;
	};
	Status s;
	s.support           = m_support;
	s.enabled           = m_enabled;
	s.view              = m_view;
	s.params            = m_params;
	s.sceneRadius       = m_sceneRadius;
	s.radiusWorld       = SsaoRadiusWorld (m_params.radiusRel, m_sceneRadius);
	s.target            = m_target.Desc ();
	s.complete          = m_target.IsComplete ();
	s.framebufferStatus = m_target.Status ();
	s.framebuffer       = m_target.Framebuffer ();
	s.normalTexture     = m_target.ColorTexture ();
	s.depthTexture      = m_target.DepthTexture ();
	s.halfTarget        = targetStatus (m_halfTarget);
	s.aoTarget          = targetStatus (m_aoTarget);
	s.blurTarget        = targetStatus (m_blurTarget);
	s.finalTarget       = targetStatus (m_finalTarget);
	s.prepassProgram    = ProgramState (g_prepass);
	const SsaoAoVariant variant = SsaoAoVariantOf (m_params);
	s.aoProgram         = ProgramState (g_ao[SsaoAoVariantIndex (variant)].lazy);
	s.aoVariant         = kAoNames[SsaoAoVariantIndex (variant)];
	s.downsampleProgram = ProgramState (variant.subP ? g_downsampleSub : g_downsample);
	s.blurProgram       = ProgramState (g_blur);
	s.upsampleProgram   = ProgramState (g_upsample);
	s.upsampleFallbackProgram = ProgramState (g_upsampleFallback);
	s.aoSkip            = m_aoSkip;
	s.force             = m_force;
	s.builds            = m_target.Builds ();
	s.prepasses         = m_prepasses;
	s.aoPasses          = m_aoPasses;
	s.glErrors          = m_glErrors;
	s.lastGlError       = m_lastGlError;
	s.foreignGlErrors   = m_foreignGlErrors;
	s.depthRange        = m_depthRange;
	return s;
}

} // namespace cgre
