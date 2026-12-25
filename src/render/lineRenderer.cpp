#include "render/lineRenderer.hpp"

#include "render/shaderProgram.hpp"

LineRenderer::LineRenderer()
    : linesShaderProgram_{Shader("resources/shaders/vs_line.glsl", ShaderType::VERTEX),
                          Shader("resources/shaders/fs_line.glsl", ShaderType::FRAGMENT)},
      vbo_{::GLsizeiptr{0}, GL_STREAM_DRAW}
{
    linesShaderProgram_.bindUniformBlock("CameraUBO", 0);

    vao_.bind();
    vao_.linkAttrib(vbo_, 0, 3, GL_FLOAT, sizeof(LineVertex), (void *)offsetof(LineVertex, position));
    vao_.linkAttrib(vbo_, 1, 4, GL_FLOAT, sizeof(LineVertex), (void *)offsetof(LineVertex, color));
    vao_.unbind();
}

void LineRenderer::addLine(const glm::vec3 &start, const glm::vec3 &end, const glm::vec4 &color)
{
    addLine(start, end, color, color);
}

void LineRenderer::addLine(const glm::vec3 &start, const glm::vec3 &end, const glm::vec4 &colorStart, const glm::vec4 &colorEnd)
{
    linesQueue_.push_back(LineVertex{start, colorStart});
    linesQueue_.push_back(LineVertex{end, colorEnd});
}

void LineRenderer::flush()
{
    if (linesQueue_.empty())
        return;

    vbo_.upload(linesQueue_, GL_STREAM_DRAW);

    // Alpha séparé : la cible doit rester opaque, ImGui la mélange à l'affichage
    ::glEnable(GL_BLEND);
    ::glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    ::glDepthMask(GL_FALSE);

    linesShaderProgram_.use();
    vao_.bind();
    ::glDrawArrays(GL_LINES, 0, static_cast<::GLsizei>(linesQueue_.size()));
    vao_.unbind();

    ::glDepthMask(GL_TRUE); // sinon le prochain glClear n'efface pas la profondeur
    ::glDisable(GL_BLEND);

    linesQueue_.clear();
}
