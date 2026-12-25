#pragma once

#include <vector>

#include <glm/glm.hpp>

#include "render/gpuBuffer.hpp"
#include "render/shaderProgram.hpp"
#include "render/VAO.hpp"

struct LineVertex
{
    glm::vec3 position;
    glm::vec4 color;
};

class LineRenderer
{
public:
    LineRenderer();
    void addLine(const glm::vec3 &start, const glm::vec3 &end, const glm::vec4 &color);
    void addLine(const glm::vec3 &start, const glm::vec3 &end, const glm::vec4 &colorStart, const glm::vec4 &colorEnd);
    void flush();

private:
    std::vector<LineVertex> linesQueue_;

    ShaderProgram linesShaderProgram_;
    VAO vao_;
    VBO<LineVertex> vbo_;
};