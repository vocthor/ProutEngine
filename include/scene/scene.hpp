#pragma once

#include <map>
#include <ranges>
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

    std::vector<Light> lights;
    glm::vec4 ambientColor = DEFAULT_AMBIENT_COLOR;

    explicit Scene(Camera cam) : camera(cam) {}

    Entity &findEntity(EntityId id);
    const Entity &findEntity(EntityId id) const;
    bool hasEntity(EntityId id) const { return entities_.contains(id); }
    EntityId addEntity(Entity &&entity);
    bool removeEntity(EntityId id);

    // Views on the entities, by increasing ID. No copy.
    auto getEntities() { return std::views::values(entities_); }
    auto getEntities() const { return std::views::values(entities_); }

    /**
     * Empties the scene (entites, lights), and resets the ambient color. The camera is kept as is.
     */
    void clear();

    void uploadLights(ShaderProgram &shader) const;

private:
    std::map<EntityId, Entity> entities_;
};