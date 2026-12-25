#pragma once

#include <glad/glad.h>

#include "render/gpuBuffer.hpp"
#include "utils/autoRelease.hpp"

class VAO
{
public:
    AutoRelease<::GLuint> handle_;
    // Constructor that generates a VAO ID
    VAO();

    // Links a VBO Attribute such as a position or color to the VAO
    template <typename VertexType>
    void linkAttrib(VBO<VertexType> &vbo, ::GLuint layout, ::GLuint numComponents, ::GLenum type, ::GLsizeiptr stride, void *offset)
    {
        vbo.bind();
        ::glVertexAttribPointer(layout, numComponents, type, GL_FALSE, stride, offset);
        ::glEnableVertexAttribArray(layout);
        vbo.unbind();
    }

    // Binds the VAO
    void bind();
    // Unbinds the VAO
    void unbind();
};