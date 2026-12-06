#include "render_target.h"

#include "diagnostics.h"

#include <cassert>
#include <utility>

namespace cgre
{

namespace
{
	RenderTargetObjectCounts g_counts;

	// Rend la liaison GL_TEXTURE_2D de l'unite active telle qu'elle etait : une
	// cible peut etre (re)construite au milieu d'une image.
	class TextureBindingGuard
	{
	public:
		TextureBindingGuard ()  { glGetIntegerv (GL_TEXTURE_BINDING_2D, &m_previous); }
		~TextureBindingGuard () { glBindTexture (GL_TEXTURE_2D, (GLuint)m_previous); }
		TextureBindingGuard (const TextureBindingGuard&)            = delete;
		TextureBindingGuard& operator= (const TextureBindingGuard&) = delete;
	private:
		GLint m_previous = 0;
	};

	class FramebufferBindingGuard
	{
	public:
		FramebufferBindingGuard ()
		{
			glGetIntegerv (GL_DRAW_FRAMEBUFFER_BINDING, &m_draw);
			glGetIntegerv (GL_READ_FRAMEBUFFER_BINDING, &m_read);
		}
		~FramebufferBindingGuard ()
		{
			glBindFramebuffer (GL_DRAW_FRAMEBUFFER, (GLuint)m_draw);
			glBindFramebuffer (GL_READ_FRAMEBUFFER, (GLuint)m_read);
		}
		FramebufferBindingGuard (const FramebufferBindingGuard&)            = delete;
		FramebufferBindingGuard& operator= (const FramebufferBindingGuard&) = delete;
	private:
		GLint m_draw = 0;
		GLint m_read = 0;
	};

	GLuint NewTexture ()
	{
		GLuint tex = 0;
		glGenTextures (1, &tex);
		if (tex != 0)
			++g_counts.textures;
		glBindTexture (GL_TEXTURE_2D, tex);
		// Lecture texel a texel par gl_FragCoord : aucun filtrage, aucun
		// mipmap (une texture sans niveaux et filtree en mipmap serait
		// incomplete).
		glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		return tex;
	}

	struct ColorFormatGl
	{
		GLint  internalFormat;
		GLenum format;
	};

	ColorFormatGl ColorFormatOf (TargetColorFormat f)
	{
		switch (f)
		{
		case TargetColorFormat::rgba16f: return { GL_RGBA16F, GL_RGBA };
		case TargetColorFormat::r8:      return { GL_R8, GL_RED };
		case TargetColorFormat::r16f:    return { GL_R16F, GL_RED };
		case TargetColorFormat::rgba8:
		case TargetColorFormat::none:    break;
		}
		return { GL_RGBA8, GL_RGBA };
	}
}

const char* TargetColorFormatName (TargetColorFormat format)
{
	switch (format)
	{
	case TargetColorFormat::none:    return "none";
	case TargetColorFormat::rgba8:   return "rgba8";
	case TargetColorFormat::rgba16f: return "rgba16f";
	case TargetColorFormat::r8:      return "r8";
	case TargetColorFormat::r16f:    return "r16f";
	}
	return "?";
}

bool operator== (const RenderTargetDesc& a, const RenderTargetDesc& b)
{
	return a.width == b.width && a.height == b.height &&
	       a.color == b.color && a.depthTexture == b.depthTexture;
}

bool operator!= (const RenderTargetDesc& a, const RenderTargetDesc& b)
{
	return !(a == b);
}

bool IsBuildable (const RenderTargetDesc& desc)
{
	return desc.width > 0 && desc.height > 0 &&
	       (desc.color != TargetColorFormat::none || desc.depthTexture);
}

bool NeedsRebuild (const RenderTargetDesc& built, bool hasBuilt, const RenderTargetDesc& wanted)
{
	return !hasBuilt || built != wanted;
}

bool FramebufferObjectsAvailable ()
{
	return GLAD_GL_VERSION_3_0 != 0 &&
	       glGenFramebuffers != nullptr && glDeleteFramebuffers != nullptr &&
	       glBindFramebuffer != nullptr && glFramebufferTexture2D != nullptr &&
	       glCheckFramebufferStatus != nullptr;
}

const void* CurrentGlContextToken ()
{
#ifdef _WIN32
	return (const void*)wglGetCurrentContext ();
#else
	return nullptr;
#endif
}

ReleasePlan PlanRelease (const void* createdIn, const void* current, bool sharedGroup)
{
	ReleasePlan plan;
	if (current == createdIn)
	{
		plan.deleteFramebuffer = true;
		plan.deleteTextures    = true;
	}
	else if (current != nullptr)
	{
		plan.deleteTextures = sharedGroup;
	}
	return plan;
}

void AccountRelease (RenderTargetObjectCounts& counts, const ReleasePlan& plan,
                     int framebuffers, int textures)
{
	counts.framebuffers -= framebuffers;
	counts.textures     -= textures;
	if (!plan.deleteFramebuffer)
		counts.abandonedFramebuffers += framebuffers;
	if (!plan.deleteTextures)
		counts.abandonedTextures += textures;
}

RenderTargetObjectCounts LiveRenderTargetObjects ()
{
	return g_counts;
}

RenderTarget::~RenderTarget ()
{
	Release ();
}

RenderTarget::RenderTarget (RenderTarget&& other) noexcept
	: m_desc     (std::exchange (other.m_desc, RenderTargetDesc ()))
	, m_hasBuilt (std::exchange (other.m_hasBuilt, false))
	, m_fbo      (std::exchange (other.m_fbo, 0u))
	, m_color    (std::exchange (other.m_color, 0u))
	, m_depth    (std::exchange (other.m_depth, 0u))
	, m_status   (std::exchange (other.m_status, 0u))
	, m_context  (std::exchange (other.m_context, nullptr))
	, m_sharedGroup (other.m_sharedGroup)
	, m_builds   (other.m_builds)
{
}

RenderTarget& RenderTarget::operator= (RenderTarget&& other) noexcept
{
	if (this != &other)
	{
		Release ();
		m_desc     = std::exchange (other.m_desc, RenderTargetDesc ());
		m_hasBuilt = std::exchange (other.m_hasBuilt, false);
		m_fbo      = std::exchange (other.m_fbo, 0u);
		m_color    = std::exchange (other.m_color, 0u);
		m_depth    = std::exchange (other.m_depth, 0u);
		m_status   = std::exchange (other.m_status, 0u);
		m_context  = std::exchange (other.m_context, nullptr);
		m_sharedGroup = other.m_sharedGroup;
		m_builds   = other.m_builds;
	}
	return *this;
}

bool RenderTarget::Ensure (const RenderTargetDesc& desc)
{
	if (!NeedsRebuild (m_desc, m_hasBuilt, desc))
		return IsComplete ();

	Release ();
	m_desc     = desc;
	m_hasBuilt = true;
	m_status   = 0;

	if (!IsBuildable (desc) || !FramebufferObjectsAvailable ())
		return false;

	++m_builds;
	m_context = CurrentGlContextToken ();

	{
		const TextureBindingGuard textureGuard;

		if (desc.color != TargetColorFormat::none)
		{
			m_color = NewTexture ();
			const ColorFormatGl gl = ColorFormatOf (desc.color);
			glTexImage2D (GL_TEXTURE_2D, 0, gl.internalFormat, desc.width, desc.height, 0,
			              gl.format, GL_UNSIGNED_BYTE, nullptr);
		}
		if (desc.depthTexture)
		{
			m_depth = NewTexture ();
			// Lecture de la valeur brute dans le shader, pas une comparaison.
			glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_NONE);
			glTexImage2D (GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, desc.width, desc.height, 0,
			              GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr);
		}
	}

	{
		const FramebufferBindingGuard framebufferGuard;

		glGenFramebuffers (1, &m_fbo);
		if (m_fbo != 0)
			++g_counts.framebuffers;
		glBindFramebuffer (GL_FRAMEBUFFER, m_fbo);
		if (m_color != 0)
			glFramebufferTexture2D (GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_color, 0);
		if (m_depth != 0)
			glFramebufferTexture2D (GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, m_depth, 0);
		// Etat du FRAMEBUFFER lie : sans couleur, aucun tampon de dessin ni de
		// lecture, sinon la cible est incomplete.
		const GLenum buffer = (m_color != 0) ? GL_COLOR_ATTACHMENT0 : GL_NONE;
		glDrawBuffer (buffer);
		glReadBuffer (buffer);
		m_status = glCheckFramebufferStatus (GL_FRAMEBUFFER);
	}

	if (m_status != GL_FRAMEBUFFER_COMPLETE)
	{
		Logf ("Cible hors ecran %dx%d (%s%s) incomplete : statut 0x%04X.",
		      desc.width, desc.height, TargetColorFormatName (desc.color),
		      desc.depthTexture ? " + profondeur" : "", (unsigned)m_status);
		const GLenum status = m_status;
		Forget (PlanRelease (m_context, CurrentGlContextToken (), m_sharedGroup));
		m_status = status;
		return false;
	}

	CGRE_CHECK_GL ("RenderTarget::Ensure");
	return true;
}

void RenderTarget::Forget (const ReleasePlan& plan)
{
	const int framebuffers = (m_fbo != 0) ? 1 : 0;
	const int textures     = (m_color != 0 ? 1 : 0) + (m_depth != 0 ? 1 : 0);
	if (plan.deleteFramebuffer && m_fbo != 0)
		glDeleteFramebuffers (1, &m_fbo);
	if (plan.deleteTextures)
	{
		if (m_color != 0) glDeleteTextures (1, &m_color);
		if (m_depth != 0) glDeleteTextures (1, &m_depth);
	}
	AccountRelease (g_counts, plan, framebuffers, textures);
	m_fbo = m_color = m_depth = 0;
	m_context = nullptr;
}

void RenderTarget::Release ()
{
	if (HasObjects ())
	{
		const ReleasePlan plan = PlanRelease (m_context, CurrentGlContextToken (), m_sharedGroup);
		if (!plan.deleteFramebuffer || !plan.deleteTextures)
			Log ("RenderTarget::Release hors du contexte de creation : objets abandonnes.");
		Forget (plan);
	}
	m_desc     = RenderTargetDesc ();
	m_hasBuilt = false;
	m_status   = 0;
}

void RenderTarget::Abandon ()
{
	if (HasObjects ())
		Forget (ReleasePlan ());
	m_desc     = RenderTargetDesc ();
	m_hasBuilt = false;
	m_status   = 0;
}

RenderTargetBinding::RenderTargetBinding (const RenderTarget& target)
{
	assert (target.IsComplete ());
	if (!target.IsComplete ())
		return;
	glGetIntegerv (GL_DRAW_FRAMEBUFFER_BINDING, &m_drawFramebuffer);
	glGetIntegerv (GL_READ_FRAMEBUFFER_BINDING, &m_readFramebuffer);
	glGetIntegerv (GL_VIEWPORT, m_viewport);
	glBindFramebuffer (GL_FRAMEBUFFER, target.Framebuffer ());
	glViewport (0, 0, target.Desc ().width, target.Desc ().height);
	m_bound = true;
}

RenderTargetBinding::~RenderTargetBinding ()
{
	if (!m_bound)
		return;
	glBindFramebuffer (GL_DRAW_FRAMEBUFFER, (GLuint)m_drawFramebuffer);
	glBindFramebuffer (GL_READ_FRAMEBUFFER, (GLuint)m_readFramebuffer);
	glViewport (m_viewport[0], m_viewport[1], m_viewport[2], m_viewport[3]);
}

} // namespace cgre
