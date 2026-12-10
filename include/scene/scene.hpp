#pragma once

#include <vector>

#include <glm/glm.hpp>

#include "scene/camera.hpp"
#include "scene/entity.hpp"
#include "scene/light.hpp"

class ShaderProgram;

class Scene
{
public:
    static constexpr glm::vec4 DEFAULT_AMBIENT_COLOR{0.1f, 0.1f, 0.1f, 1.0f};

    Camera camera;

    std::vector<Entity> entities;

    std::vector<Light> lights;
    glm::vec4 ambientColor = DEFAULT_AMBIENT_COLOR;

    explicit Scene(Camera cam) : camera(cam) {}

    // Empties the scene: removes all entities and lights and restores the default
    // ambient color. The camera is kept as is.
    void clear();

    void uploadLights(ShaderProgram &shader) const;
};