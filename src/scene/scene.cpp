#include "scene/scene.hpp"

#include <ranges>

#include "render/shaderProgram.hpp"
#include "utils/uuid.hpp"

Entity &Scene::findEntity(EntityId id)
{
    return entities_.at(id);
}

const Entity &Scene::findEntity(EntityId id) const
{
    return entities_.at(id);
}

EntityId Scene::addEntity(Entity &&entity)
{
    while (entity.id == EntityId::Invalid || entities_.contains(entity.id))
        entity.id = static_cast<EntityId>(Uuid::generate64());
    const EntityId id = entity.id;
    entities_.emplace(id, std::move(entity));
    return id;
}

bool Scene::removeEntity(EntityId id)
{
    return entities_.erase(id);
}

void Scene::clear()
{
    entities_.clear();
    lights.clear();
    ambientColor = DEFAULT_AMBIENT_COLOR;
}

void Scene::uploadLights(ShaderProgram &shader) const
{
    shader.setUniform<glm::vec3>("ambientColor", ambientColor);
    LightUtils::uploadToShader(shader, lights);
}
