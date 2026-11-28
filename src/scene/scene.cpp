#include "scene/scene.hpp"

#include "render/shaderProgram.hpp"

void Scene::clear()
{
    entities.clear();
    lights.clear();
    ambientColor = DEFAULT_AMBIENT_COLOR;
}

void Scene::uploadLights(ShaderProgram &shader) const
{
    shader.setUniform<glm::vec3>("ambientColor", ambientColor);
    LightUtils::uploadToShader(shader, lights);
}
