#pragma once

#include <span>

#include <glad/glad.h>

#include "utils/autoRelease.hpp"

// ---------------------------------------------------------------------------
// Framebuffer — thin RAII wrapper around an OpenGL FBO.
// Attaches already-created textures; it does not own them.
// Pass the same texture as depth and stencil for a combined D24S8 texture.
// ---------------------------------------------------------------------------
class Framebuffer
{
public:
    Framebuffer(std::span<::GLuint> color_textures,
                ::GLuint depth_texture = 0,
                ::GLuint stencil_textures = 0);

    void bind() const;
    void unbind() const;

private:
    AutoRelease<::GLuint> handle_;
};
