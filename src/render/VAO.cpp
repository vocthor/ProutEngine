#include "render/VAO.hpp"

// Constructor that generates a VAO ID
VAO::VAO()
    : handle_{0z, [](::GLuint h)
              { ::glDeleteVertexArrays(1, &h); }}
{
    ::glGenVertexArrays(1, &handle_);
}

// Binds the VAO
void VAO::bind()
{
    ::glBindVertexArray(handle_);
}

// Unbinds the VAO
void VAO::unbind()
{
    ::glBindVertexArray(0);
}