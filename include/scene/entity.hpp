#pragma once

#include <string>
#include <cstdint>

#include "model.hpp"
#include "modelManager.hpp"
#include "scene/transform.hpp"

enum class EntityId : std::uint64_t
{
    Invalid = 0
};

struct Entity
{
    // Set by Scene::addEntity only: never change it afterwards.
    // Declared first so that `Entity{.name = ...}` can leave it out.
    EntityId id = EntityId::Invalid;
    std::string name;
    Transform transform{};
    ModelHandle model = ModelHandle::Invalid;
    // TODO overridable material ?
};

#pragma region EntitySerialization

#include "utils/jsonFwd.hpp"

// Defined in entity.cpp. Not ADL to_json/from_json: they need the ModelManager
// to turn the model handle into its source and back, so they are called explicitly.
namespace serialization
{
    // The id is written as 16 hex digits. The model is written as its ModelManager
    // source (file path or builtin id), and omitted if the entity has none.
    Json entityToJson(const Entity &entity, const ModelManager &models);

    // Missing keys keep Entity's defaults. A missing or invalid id (warning logged if
    // invalid) is left Invalid: Scene::addEntity then generates one. A model that fails
    // to load is not fatal: a warning is logged and the entity is kept without a model.
    Entity entityFromJson(const Json &j, ModelManager &models);
} // namespace serialization

#pragma endregion EntitySerialization