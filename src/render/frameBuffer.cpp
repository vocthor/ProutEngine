#include "render/frameBuffer.hpp"

#include <cassert>
#include <vector>

Framebuffer::Framebuffer(std::span<::GLuint> color_textures,
                         ::GLuint depth_texture,
                         ::GLuint stencil_textures)
    : handle_{0u, [](::GLuint h)
              { ::glDeleteFramebuffers(1, &h); }}
{
    ::GLint maxColorAttachments = 0;
    ::glGetIntegerv(GL_MAX_COLOR_ATTACHMENTS, &maxColorAttachments);
    assert(static_cast<::GLint>(color_textures.size()) <= maxColorAttachments && "Too many attachments in framebuffer");

    ::glGenFramebuffers(1, &handle_);
    ::glBindFramebuffer(GL_FRAMEBUFFER, handle_);

    // Attach color, depth, and stencil textures to the framebuffer
    std::vector<::GLenum> drawBuffers;
    for (std::size_t i = 0; i < color_textures.size(); ++i)
    {
        const auto attachment = static_cast<::GLenum>(GL_COLOR_ATTACHMENT0 + i);
        ::glFramebufferTexture2D(GL_FRAMEBUFFER, attachment, GL_TEXTURE_2D, color_textures[i], 0);
        drawBuffers.push_back(attachment);
    }

    if (depth_texture != 0)
        ::glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depth_texture, 0);

    if (stencil_textures != 0)
        ::glFramebufferTexture2D(GL_FRAMEBUFFER, GL_STENCIL_ATTACHMENT, GL_TEXTURE_2D, stencil_textures, 0);

    // Specify the list of color attachments to draw to
    ::glDrawBuffers(static_cast<::GLsizei>(drawBuffers.size()), drawBuffers.data());

    assert(::glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE && "Framebuffer is not complete");

    ::glBindFramebuffer(GL_FRAMEBUFFER, 0u);
}

void Framebuffer::bind() const
{
    ::glBindFramebuffer(GL_FRAMEBUFFER, handle_);
}

void Framebuffer::unbind() const
{
    ::glBindFramebuffer(GL_FRAMEBUFFER, 0u);
}
