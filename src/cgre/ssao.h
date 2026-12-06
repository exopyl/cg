#pragma once

#include "render_target.h"
#include "surface_program.h"

#include <functional>
#include <string>
#include <vector>

//
// OCCLUSION AMBIANTE EN ESPACE ECRAN (feasibility_ambient_occlusion.md §11).
//
// PRE-PASSE hors ecran, mono-echantillon : la geometrie de la passe principale
// (memes matrices, memes maillages, meme plan de coupe) dans une cible a deux
// textures :
//   - profondeur, GL_DEPTH_COMPONENT24, la valeur fenetre de la passe ;
//   - normale GEOMETRIQUE en espace oeil, encodee n * 0,5 + 0,5, tournee vers
//     l'observateur ; alpha 1 sur la geometrie, 0 sur le fond. Geometrique et
//     non la normale d'ombrage : elle vaut celle du plan du triangle quel que
//     soit le lissage ; un hemisphere oriente par une normale lissee plongerait
//     sous la surface reelle d'une facette.
//
// MI-RESOLUTION (option) : la profondeur et la normale sont reduites par bloc
// 2 x 2, en gardant le texel le plus proche de l'oeil (minimum de profondeur)
// et sa normale ; la position d'un texel reduit est le centre de son bloc. L'AO
// et le flou se calculent alors a mi-resolution, puis une remontee sensible a
// la geometrie (joint bilateral upsampling) les ramene en pleine resolution.
//
// PASSE AO : pour chaque pixel de geometrie, N echantillons d'un noyau
// d'hemisphere deterministe, tourne autour de la normale par un motif en tuile
// (4 x 4 par defaut, SsaoNoise), dans un rayon en unites monde. Le poids d'occultation d'un echantillon
// (SsaoSampleOcclusion) croit continument avec l'avance de la surface vue sur
// lui et avec sa hauteur au-dessus du plan tangent du pixel, chacune comptee
// au-dela du biais (max de 0,02 rayon et de 4 pas de quantification de la
// profondeur) ; il s'eteint quand cette surface est a plus d'un rayon du pixel
// (test d'ecart, contre les halos). AO lineaire = 1 - somme des poids / N ; le
// fond vaut 1.
//
// FLOU (option) : fenetre centree (5 x 5, 3 x 3 selon le motif), ou chaque
// rotation du motif pese le meme poids total, ponderee par la distance du
// voisin au plan tangent du pixel et par l'accord des normales ; le fond est
// ignore. Normalise par classe (SsaoBlurWeights), il rend ce meme poids a
// chaque classe restante quand des voisins sont rejetes.
//
// INTENSITE : l'AO finale vaut (AO lineaire filtree) ^ intensite. L'exposant est
// applique une seule fois, par la derniere passe (SsaoIntensityPass) ; les
// passes qui la precedent ecrivent l'AO lineaire, en R16F quand le coeur 3.0
// est la (l'exposant amplifierait le pas de 1/255 d'une cible R8).
//
// La passe principale reste rendue dans le framebuffer par defaut (MSAA
// conserve) ; les variantes CG_SCREEN_AO des programmes de surface y composent
// l'AO finale (surface_program.h, CompositionBinding). Desactivee, l'AO ecran
// ne cree aucun objet GL et n'emet aucun appel : l'image est celle d'avant.
//
// Une instance par canvas : les cibles contiennent des FBO, propres a leur
// contexte. Les programmes, objets partages, sont construits une fois par
// processus.
//
namespace cgre
{

// VUE DE DIAGNOSTIC : la texture designee remplace l'image de la scene.
enum class SsaoView
{
	none,     // rendu nominal
	depth,    // distance a l'oeil, lineaire de near (noir) a far (blanc) ; fond blanc
	normal,   // normale oeil encodee n * 0,5 + 0,5
	ao,       // AO finale (floutee, remontee en pleine resolution, intensite appliquee), 1 blanc
	aoraw,    // AO lineaire de la passe AO, a sa resolution, avant flou et intensite ;
	          // en pleine resolution sans flou, la passe AO est la derniere : l'AO finale
	fallback  // mi-resolution : 0 (noir) ou la remontee n'a aucun voisin compatible et
	          // prend le texel le plus proche du plan tangent, 1 ailleurs et sur le fond ;
	          // non dessinee en pleine resolution (pas de remontee)
};

const char* SsaoViewName (SsaoView view);
// Faux, et `out` inchange, pour un nom inconnu.
bool        ParseSsaoView (const std::string& name, SsaoView& out);

enum class SsaoResolution
{
	full,
	half
};

const char* SsaoResolutionName (SsaoResolution r);
bool        ParseSsaoResolution (const std::string& name, SsaoResolution& out);

// MOTIF DE ROTATION de la passe AO et flou qui l'accompagne
// (feasibility_ambient_occlusion.md §11.13, E5c). Le motif est lie a l'ecran,
// en texels de la source (grille 1/2 en mi-resolution) ; la CLASSE d'un texel
// est sa cellule dans le motif.
enum class SsaoNoise
{
	bayer4,    // motif 4 x 4 (Bayer, MakeRotationNoise), flou 5 x 5 de poids (1/2, 1, 1, 1, 1/2) ; defaut
	bayer4n,   // le meme motif, flou 5 x 5 normalise par classe
	p2,        // motif 2 x 2, angles entrelaces avec les azimuts du noyau, flou 3 x 3 (1/2, 1, 1/2)
	           // normalise par classe
	flat       // un angle unique (la cellule 0 du motif de Bayer), flou 3 x 3 : diagnostic
};

const char* SsaoNoiseName (SsaoNoise noise);
bool        ParseSsaoNoise (const std::string& name, SsaoNoise& out);

// LECTURE DE Q ET POSITION DE P EN MI-RESOLUTION (feasibility_ambient_occlusion.md
// §11.13, E5c-1). Sans effet en pleine resolution.
enum class SsaoQSource
{
	half,     // Q au texel 1/2, profondeur reduite (pas de 2 pixels pleins) ; defaut
	full      // Q au texel plein, profondeur de la pre-passe ; fond : profondeur 1
};
enum class SsaoPSource
{
	center,   // P au centre du bloc 2 x 2, a la profondeur minimale ; defaut
	sub       // P au centre du texel plein que la reduction a retenu
};
const char* SsaoQSourceName (SsaoQSource q);
bool        ParseSsaoQSource (const std::string& name, SsaoQSource& out);
const char* SsaoPSourceName (SsaoPSource p);
bool        ParseSsaoPSource (const std::string& name, SsaoPSource& out);

// Variante du programme de la passe AO (et de la reduction, pour `subP`) que
// ces reglages demandent : toutes deux fausses en pleine resolution.
struct SsaoAoVariant
{
	bool fullQ = false;   // QSRC_FULL
	bool subP  = false;   // PSRC_SUB ; la reduction encode alors le sous-texel
};
struct SsaoParams;
SsaoAoVariant SsaoAoVariantOf (const SsaoParams& p);
// Rang de la variante, 0 a 3 (0 : aucune definition, Q au texel 1/2 et P au
// centre du bloc).
int SsaoAoVariantIndex (const SsaoAoVariant& v);

// SOUS-TEXEL RETENU PAR LA REDUCTION (variante PSRC_SUB), encode dans l'alpha
// de la normale reduite : 0,25 + 0,25 x indice (indice = i + 2 j dans le bloc),
// 0 sur le fond, de sorte que le test de geometrie (alpha > 0,1) ne change pas.
// Copies des formules GLSL ; le decodage tolere l'arrondi d'une cible 8 bits.
float SsaoSubTexelAlpha (int index);
int   SsaoSubTexelOfAlpha (float alpha);
// Periode du motif en texels de la source : 4, 4, 2, 1.
int  SsaoNoisePeriod (SsaoNoise noise);
// Vrai si le flou rend a chaque classe presente le meme poids total.
bool SsaoNoiseNormalizesBlur (SsaoNoise noise);
// Demi-largeur de la fenetre du flou : 2 (5 x 5) pour la periode 4, 1 (3 x 3)
// sinon. Le shader la tire de la periode.
int  SsaoBlurRadius (SsaoNoise noise);
// Poids nominal du voisin (dx, dy) dans la fenetre du flou, produit de poids
// par axe ; 0 hors de la fenetre. Toutes les classes du motif y pesent autant
// (1 pour les periodes 4 et 2).
float SsaoBlurTapWeight (SsaoNoise noise, int dx, int dy);
// Classe du texel (x, y) de la source : (y mod P) * P + (x mod P), P la periode.
int  SsaoNoiseClass (SsaoNoise noise, int x, int y);
// ANGLES DE ROTATION, un par classe, en radians dans [0, 2 pi[. bayer4 et
// bayer4n : MakeRotationNoise ; flat : son premier angle ; p2 : la classe de
// rang k (k = 0, 2, 3, 1 sur les cellules 0 a 3) recoit 2 pi (k + 1/2) / (4 N),
// N = `samples`, entre les azimuts du noyau (multiples de 2 pi / N quand N est
// une puissance de 2) : 4 N azimuts distincts au lieu de N.
std::vector<float> MakeRotationAngles (SsaoNoise noise, int samples);
// PRESENCE D'UNE CLASSE dans le flou normalise : poids total (nominal x
// geometrique) au-dessus de ce seuil. Un voisin de l'autre cote d'un pli
// garde un poids de normale infime mais non nul ; sans seuil, il donnerait a
// sa classe une part entiere.
constexpr float kSsaoClassMinWeight = 1e-3f;
// POIDS EFFECTIFS DU FLOU du texel (px, py) d'une source `width` x `height`,
// copie de la passe GLSL : `geom` est le poids geometrique de chaque voisin de
// la fenetre 5 x 5 (geom[dy + 2][dx + 2], 0 pour un voisin rejete). Comme le
// shader, un voisin hors de la source est serre sur son bord, et sa classe est
// celle du texel serre. Sans normalisation : poids nominal x geom, rapporte
// a leur somme ; avec : chaque classe presente pese 1 / (nombre de classes
// presentes), repartie entre ses voisins au prorata de poids nominal x geom.
// `out` somme a 1 ; tout a 0 si aucun voisin n'a de poids, ou, normalise, si
// aucune classe n'est presente (le shader garde alors l'AO du texel).
void SsaoBlurWeights (SsaoNoise noise, int px, int py, int width, int height, const float geom[5][5],
                      float out[5][5]);

// REGLAGES DE L'AO. Defauts choisis par l'utilisateur sur le temple
// (feasibility_ambient_occlusion.md §11.13, « Reglage par defaut ») : rayon
// 0,05 et intensite 2, une AO discrete, concentree pres des plis, qui ne
// charge pas le pied des colonnes ; pleine resolution (§11.13, cloture d'E5) :
// instabilite temporelle deux fois moindre qu'en mi-resolution, au prix d'un
// cout de x 2,9 sur l'image sans AO. Le plafond de l'intensite garde de la
// marge pour une AO plus marquee, reglee a la console.
constexpr float kSsaoDefaultRadiusRel = 0.05f;
constexpr float kSsaoDefaultIntensity = 2.f;
constexpr float kSsaoMaxIntensity     = 12.f;
struct SsaoParams
{
	int   samples   = 16;      // [1, kSsaoMaxSamples]
	float radiusRel = kSsaoDefaultRadiusRel;   // rayon / rayon de la sphere de profondeur, [kSsaoMinRadiusRel, 1]
	float intensity = kSsaoDefaultIntensity;   // exposant applique a l'AO filtree, ]0, kSsaoMaxIntensity]
	SsaoResolution resolution = SsaoResolution::full;
	bool  blur      = true;
	SsaoNoise noise = SsaoNoise::bayer4;
	SsaoQSource qsrc = SsaoQSource::half;
	SsaoPSource psrc = SsaoPSource::center;
};
constexpr int   kSsaoMaxSamples   = 64;
constexpr float kSsaoMinRadiusRel = 0.001f;
// Faux si un champ sort de son domaine (NaN compris).
bool IsValidSsaoParams (const SsaoParams& p);
// Rayon de l'AO en unites monde : `radiusRel` x rayon de la sphere de
// profondeur. Non positif ou non fini : pas de passe AO.
inline float SsaoRadiusWorld (float radiusRel, float sceneRadius) { return radiusRel * sceneRadius; }

// PASSES de l'AO apres la reduction 2 x 2 (mi-resolution).
enum class SsaoPass
{
	ao,         // AO lineaire, a la resolution de la source
	blur,       // flou bilateral, a la resolution de la source
	upsample    // remontee en pleine resolution
};
// Passes executees pour ces reglages, dans l'ordre : la passe AO, le flou
// (option), la remontee (mi-resolution). Chacune lit l'AO de la precedente ;
// ScreenSpaceAO les execute dans cet ordre.
std::vector<SsaoPass> SsaoPassSequence (const SsaoParams& p);
// La derniere passe de la sequence : la seule qui applique l'intensite.
SsaoPass SsaoIntensityPass (const SsaoParams& p);

// POIDS D'OCCULTATION d'un echantillon S du pixel P, par la surface vue Q au
// point ou S se projette, dans [0, 1] : produit de deux rampes de largeur
// `ramp`, l'une sur l'avance de Q sur S vers l'oeil (`depthGap` = Q.z - S.z,
// unites oeil), l'autre sur la hauteur de Q au-dessus du plan tangent de P
// (`height` = (Q - P) . N), chacune nulle jusqu'au biais `bias` et pleine a
// `bias + ramp`. Le test d'ecart (portee d'un rayon) s'y multiplie a part. La
// passe AO en est la copie GLSL ; `ramp` <= 0 rend le test binaire (strict).
float SsaoSampleOcclusion (float depthGap, float height, float bias, float ramp);

// LARGEUR DES RAMPES, en fraction du rayon : la plus courte longueur du noyau
// (MakeHemisphereKernel). Un echantillon que la surface vue cache d'au moins sa
// propre longueur compte en entier ; une rampe plus etroite revient a un seuil
// a l'echelle du pas de profondeur entre pixels voisins, que le glissement
// sous-pixel fait basculer.
constexpr float kSsaoRampRel = 0.1f;

// NOYAU : `n` points de l'hemisphere z > 0 (repere tangent, z = la normale),
// 3 flottants par point. Directions de Hammersley ponderees en cosinus,
// composante z >= kSsaoKernelMinZ (pas d'echantillon rasant), longueurs
// croissantes de 0,1 a 1 (densite plus forte pres du point). Deterministe.
constexpr float kSsaoKernelMinZ = 0.15f;
std::vector<float> MakeHemisphereKernel (int n);

// ROTATION : 16 angles en radians, un par pixel d'un motif 4 x 4 en tuile
// (matrice de Bayer), dans [0, 2 pi[ et deux a deux distincts.
std::vector<float> MakeRotationNoise ();

// REPERE TANGENT d'une normale unitaire `n`, tourne de `angle` autour d'elle :
// base orthonormee continue (Duff et al., 2017), puis rotation dans le plan
// tangent. `t` et `b` sont unitaires et orthogonaux a `n`, et b = n x t. Le
// shader de la passe AO en est la copie.
void TangentFrame (const float n[3], float angle, float t[3], float b[3]);

struct TargetSize
{
	int width  = 0;
	int height = 0;
};

// Taille d'une cible pour un viewport, divisee par `divisor` (1 : pleine
// resolution, 2 : mi-resolution) et ARRONDIE PAR EXCES, pour que chaque pixel
// du viewport ait son texel. {0, 0} -- aucune cible -- si le viewport est vide,
// si le diviseur n'est pas positif, ou si une dimension depasse `maxSize`.
TargetSize ScaledTargetSize (int viewportWidth, int viewportHeight, int divisor, int maxSize);

// PROFONDEUR. `projection` est une matrice OpenGL (colonnes majeures), en
// perspective ou orthographique. La profondeur NDC z, dans [-1, 1], donne la
// distance a l'oeil le long de l'axe de vue (-z_oeil).
float EyeDistanceFromNdcDepth (const float projection[16], float ndcZ);

struct DepthRange
{
	float zNear = 0.f;
	float zFar  = 0.f;
	bool  valid = false;   // faux : matrice degeneree, ou near >= far
};
DepthRange DepthRangeOfProjection (const float projection[16]);

// Inverse d'une matrice 4 x 4 (colonnes majeures). Faux, `out` inchange, si
// la matrice est singuliere.
bool InvertMatrix4 (const float m[16], float out[16]);

class ScreenSpaceAO
{
public:
	// Releve sur le contexte courant, une fois par instance.
	struct Support
	{
		bool        queried     = false;
		bool        available   = false;   // FBO du coeur 3.0
		bool        floatColor  = false;   // RGBA16F et R8 (coeur 3.0)
		bool        blit        = false;   // glBlitFramebuffer resolu
		int         maxTextureSize = 0;
		std::string glVersion;
		std::string reason;                // motif quand `available` est faux
	};

	struct TargetStatus
	{
		RenderTargetDesc desc;             // vide si la cible n'existe pas
		bool complete = false;
	};

	struct Status
	{
		Support  support;
		bool     enabled = false;
		SsaoView view    = SsaoView::none;
		SsaoParams params;
		float    sceneRadius = 0.f;         // derniere valeur posee par l'hote
		float    radiusWorld = 0.f;         // SsaoRadiusWorld (params.radiusRel, sceneRadius) : celui de la prochaine passe AO
		RenderTargetDesc target;           // cible de la pre-passe construite ; vide si aucune
		bool     complete = false;
		GLenum   framebufferStatus = 0;
		GLuint   framebuffer = 0, normalTexture = 0, depthTexture = 0;
		TargetStatus halfTarget, aoTarget, blurTarget, finalTarget;
		// Programmes : -1 jamais demande, 0 echec de construction, 1 construit.
		int      prepassProgram = -1;
		int      aoProgram      = -1;
		int      downsampleProgram = -1;
		int      blurProgram    = -1;
		int      upsampleProgram = -1;
		int      upsampleFallbackProgram = -1;   // variante de la vue fallback
		// aoProgram et downsampleProgram : la variante que les reglages demandent.
		std::string aoVariant;             // nom du programme AO (ssao-ao, ssao-ao-qfull, ...)
		std::string aoSkip;                // motif quand l'AO de la derniere image n'est pas rendue
		float    force = -1.f;             // AO ecran imposee (instrument) ; < 0 : aucune
		unsigned builds    = 0;
		unsigned prepasses = 0;            // pre-passes rendues depuis l'activation
		unsigned aoPasses  = 0;            // AO finales rendues depuis l'activation
		// Erreurs GL relevees apres chaque passe, en vue de diagnostic seulement.
		unsigned glErrors  = 0;
		std::string lastGlError;           // "etiquette 0xCODE"
		unsigned foreignGlErrors = 0;      // deja en file avant la pre-passe, videes par elle
		DepthRange depthRange;             // projection de la derniere pre-passe
	};

	ScreenSpaceAO () = default;
	~ScreenSpaceAO () = default;
	ScreenSpaceAO (const ScreenSpaceAO&)            = delete;
	ScreenSpaceAO& operator= (const ScreenSpaceAO&) = delete;

	// Contexte courant requis.
	const Support& QuerySupport ();

	// Le contexte de l'instance partage-t-il ses objets (textures) avec les
	// autres contextes de l'hote ? Decide de la liberation sous un contexte
	// etranger (PlanRelease).
	void SetSharedGroup (bool shared);

	// Activer exige le support (QuerySupport) : faux sinon, et rien ne change.
	// Desactiver libere aussitot les objets GL : contexte de l'instance courant.
	bool SetEnabled (bool enabled);
	// Desactive sans appel GL : les objets sont abandonnes (contexte perdu).
	void DisableAndAbandon ();

	// L'hote renonce a l'AO de cette image (pipeline fixe, eclairage coupe) :
	// aucune passe, motif publie dans Status::aoSkip.
	void SkipFrame (const char* reason);

	// INSTRUMENT : AO ecran imposee a `value` dans [0, 1] a la composition, a la
	// place de la texture ; negatif : aucune. Faux, rien ne change, hors domaine.
	bool  SetForce (float value);
	float Force () const { return m_force; }

	// Ce que la passe principale doit lire pour composer l'AO de la derniere
	// image (cgre::SetScreenAOBinding). Faux, `out` inactif, si l'AO ecran est
	// eteinte, si la pre-passe n'a pas ete rendue, ou si l'AO manque sans force.
	bool CompositionBinding (ScreenAOBinding& out) const;
	bool IsEnabled () const { return m_enabled; }

	void     SetView (SsaoView view) { m_view = view; }
	SsaoView View () const           { return m_view; }

	// Faux, reglages inchanges, si IsValidSsaoParams refuse.
	bool              SetParams (const SsaoParams& params);
	const SsaoParams& Params () const { return m_params; }

	// Rayon de la sphere de profondeur de l'hote, en unites monde : pour
	// sinaia, celle que MyGLCanvas recalcule au cadrage et aux changements de
	// la scene visible, pas a chaque image. Le rayon de l'AO en est une
	// fraction (SsaoParams::radiusRel). Non positif : pas de passe AO.
	void SetSceneRadius (float radius) { m_sceneRadius = radius; }

	// PRE-PASSE puis AO, a appeler avec les matrices de la passe principale en
	// place. `drawGeometry` dessine les surfaces : le programme de la pre-passe
	// est lie, et chaque dessin ne lie que positions et indices. Les liaisons
	// de framebuffer, le viewport, le programme courant et les attributs GL
	// sont rendus inchanges. Faux si l'AO est inactive ou si la pre-passe n'a
	// pas pu etre rendue ; l'AO elle-meme peut manquer (Status::aoSkip).
	bool RenderPrepass (const std::function<void ()>& drawGeometry);

	// Vue de diagnostic plein ecran, dans le framebuffer lie, sur le viewport
	// courant. Vrai si elle a dessine ; faux hors vue de diagnostic, sans
	// pre-passe valide, sans plage de profondeur (vue depth) ou sans AO rendue
	// (vues ao et aoraw).
	bool DrawView ();

	// Libere les objets GL (contexte de l'instance courant), ou les oublie.
	void Release ();
	void Abandon ();

	Status GetStatus () const;

	bool HasObjects () const;

private:
	void CheckGlErrors (const char* label);
	bool RenderAO ();
	void ForEachTarget (const std::function<void (RenderTarget&)>& fn);

	Support      m_support;
	bool         m_sharedGroup = false;
	bool         m_enabled = false;
	SsaoView     m_view    = SsaoView::none;
	SsaoParams   m_params;
	float        m_sceneRadius = 0.f;
	float        m_force = -1.f;
	float        m_radiusWorld = 0.f;
	RenderTarget m_target;        // pre-passe, pleine resolution
	RenderTarget m_halfTarget;    // profondeur et normale reduites (mi-resolution)
	RenderTarget m_aoTarget;      // AO brute
	RenderTarget m_blurTarget;    // AO floutee
	RenderTarget m_finalTarget;   // AO remontee en pleine resolution (mi-resolution)
	const RenderTarget* m_rawAO   = nullptr;
	const RenderTarget* m_finalAO = nullptr;
	bool         m_prepassValid = false;
	std::string  m_aoSkip;
	unsigned     m_prepasses = 0;
	unsigned     m_aoPasses  = 0;
	unsigned     m_glErrors  = 0;
	unsigned     m_foreignGlErrors = 0;
	std::string  m_lastGlError;
	float        m_projection[16] = { 0.f };
	DepthRange   m_depthRange;
};

} // namespace cgre
