#pragma once

#include "gl_wrapper.h"

//
// CIBLE DE RENDU HORS ECRAN : un framebuffer object mono-echantillon, avec une
// texture couleur et/ou une texture de profondeur.
//
// EXIGE GL 3.0. Le chargeur glad du depot est genere sans extension
// (`--api='gl:compatibility=4.6' --extensions=''`) : les FBO n'y sont
// accessibles que par le coeur 3.0, jamais par ARB_framebuffer_object ni
// EXT_framebuffer_object. FramebufferObjectsAvailable le verifie sur le
// contexte courant.
//
// UN FBO EST PROPRE A SON CONTEXTE. Les textures appartiennent au groupe de
// partage de sinaia, le framebuffer non (voir MyGLCanvas::SetSharedContext) :
// une cible appartient donc a UN canvas, et se libere avec le contexte de sa
// creation courant. Ailleurs, PlanRelease decide ce qui est detruit et ce qui
// est abandonne ; les objets abandonnes sont comptes a part.
//
namespace cgre
{

enum class TargetColorFormat
{
	none,      // pas d'attachement couleur
	rgba8,
	rgba16f,   // GL 3.0
	r8,        // GL 3.0
	r16f       // GL 3.0
};

const char* TargetColorFormatName (TargetColorFormat format);

struct RenderTargetDesc
{
	int               width  = 0;
	int               height = 0;
	TargetColorFormat color  = TargetColorFormat::none;
	bool              depthTexture = false;   // GL_DEPTH_COMPONENT24
};

bool operator== (const RenderTargetDesc& a, const RenderTargetDesc& b);
bool operator!= (const RenderTargetDesc& a, const RenderTargetDesc& b);

// Une description sans aucun attachement, ou de taille nulle, ne decrit aucune
// cible : Ensure la refuse.
bool IsBuildable (const RenderTargetDesc& desc);

// Recreer les objets GL ? Vrai des que la description change ; faux sinon, y
// compris quand la construction precedente a echoue (une cible incomplete ne
// le deviendra pas davantage a l'image suivante).
bool NeedsRebuild (const RenderTargetDesc& built, bool hasBuilt, const RenderTargetDesc& wanted);

// GL 3.0 et points d'entree des FBO resolus. Contexte courant requis.
bool FramebufferObjectsAvailable ();

// Jeton opaque du contexte GL courant (wglGetCurrentContext sous Windows) ;
// nullptr sans contexte courant, et toujours nullptr hors Windows, ou la
// verification d'appartenance est inoperante.
const void* CurrentGlContextToken ();

// LIBERATION : que detruire, selon le contexte de creation et le contexte
// courant.
//   - meme contexte : tout est detruit ;
//   - aucun contexte courant (jeton nul, cible creee sous un contexte) : rien
//     n'est detruit, tout est abandonne ;
//   - autre contexte : le FBO, objet du contexte de creation, est abandonne ;
//     les textures sont detruites si les deux contextes partagent leurs
//     objets (`sharedGroup`), abandonnees sinon.
struct ReleasePlan
{
	bool deleteFramebuffer = false;
	bool deleteTextures    = false;
};
ReleasePlan PlanRelease (const void* createdIn, const void* current, bool sharedGroup);

// Objets GL de toutes les RenderTarget du processus. `live` : possedes par une
// cible. `abandoned` : oublies sans destruction (fuite tant que leur contexte
// ou leur groupe de partage vit). Instrument de fuite, lu par la console.
struct RenderTargetObjectCounts
{
	int framebuffers = 0;
	int textures     = 0;
	int abandonedFramebuffers = 0;
	int abandonedTextures     = 0;
};
RenderTargetObjectCounts LiveRenderTargetObjects ();

// Met a jour `counts` pour la sortie de `framebuffers` FBO et `textures`
// textures selon `plan` : chaque objet quitte `live`, et rejoint `abandoned`
// s'il n'est pas detruit. Abandon est le plan vide.
void AccountRelease (RenderTargetObjectCounts& counts, const ReleasePlan& plan,
                     int framebuffers, int textures);

class RenderTarget
{
public:
	RenderTarget () = default;
	~RenderTarget ();

	RenderTarget (const RenderTarget&)            = delete;
	RenderTarget& operator= (const RenderTarget&) = delete;
	RenderTarget (RenderTarget&& other) noexcept;
	RenderTarget& operator= (RenderTarget&& other) noexcept;

	// Construit ou reconstruit la cible si `desc` differe de la derniere
	// construction. Contexte courant requis ; les liaisons de framebuffer et de
	// texture du contexte sont rendues inchangees. Rend IsComplete ().
	bool Ensure (const RenderTargetDesc& desc);

	// Le contexte de creation partage-t-il ses objets avec les autres
	// contextes susceptibles d'etre courants a la liberation ? Faux par
	// defaut : une liberation sous un autre contexte abandonne alors tout.
	void SetSharedGroup (bool shared) { m_sharedGroup = shared; }

	// Detruit ce que PlanRelease autorise, abandonne le reste.
	void Release ();
	// Oublie les noms sans appel GL : tout est compte abandonne.
	void Abandon ();

	bool   IsComplete ()     const { return m_fbo != 0 && m_status == GL_FRAMEBUFFER_COMPLETE; }
	bool   HasObjects ()     const { return m_fbo != 0 || m_color != 0 || m_depth != 0; }
	GLenum Status ()         const { return m_status; }
	const RenderTargetDesc& Desc () const { return m_desc; }
	GLuint Framebuffer ()    const { return m_fbo; }
	GLuint ColorTexture ()   const { return m_color; }
	GLuint DepthTexture ()   const { return m_depth; }
	// Nombre de constructions effectives depuis la creation de l'objet.
	unsigned Builds ()       const { return m_builds; }

private:
	void Forget (const ReleasePlan& plan);

	RenderTargetDesc m_desc;
	bool        m_hasBuilt = false;
	GLuint      m_fbo   = 0;
	GLuint      m_color = 0;
	GLuint      m_depth = 0;
	GLenum      m_status = 0;
	const void* m_context = nullptr;
	bool        m_sharedGroup = false;
	unsigned    m_builds = 0;
};

// LIAISON A PORTEE : lie la cible en lecture et en ecriture et pose le viewport
// a sa taille ; le destructeur rend les framebuffers de lecture et d'ecriture
// et le viewport d'avant. Une cible incomplete n'est pas liee (Bound faux) et
// l'etat n'est pas touche.
class RenderTargetBinding
{
public:
	explicit RenderTargetBinding (const RenderTarget& target);
	~RenderTargetBinding ();

	RenderTargetBinding (const RenderTargetBinding&)            = delete;
	RenderTargetBinding& operator= (const RenderTargetBinding&) = delete;
	RenderTargetBinding (RenderTargetBinding&&)                 = delete;
	RenderTargetBinding& operator= (RenderTargetBinding&&)      = delete;

	bool Bound () const { return m_bound; }

private:
	bool  m_bound = false;
	GLint m_drawFramebuffer = 0;
	GLint m_readFramebuffer = 0;
	GLint m_viewport[4] = { 0, 0, 0, 0 };
};

} // namespace cgre
