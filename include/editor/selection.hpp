#pragma once

#include <cstddef>

#include "scene/entity.hpp" // EntityId

// ---------------------------------------------------------------------------
// Selection — the scene object selected in the HierarchyPanel and edited in the
// InspectorPanel. Owned by the EditorLayer, shared by both panels.
//
// Entities are referred to by their EntityId, lights by their index in the
// scene's list. Both can go stale when objects are removed or another scene is
// loaded: check them before use (Scene::hasEntity, index < lights.size()).
// ---------------------------------------------------------------------------
struct Selection
{
    enum class Kind
    {
        None,
        Scene, // scene-wide settings (ambient color)
        Camera,
        Entity, // scene.findEntity(entity)
        Light,  // scene.lights[index]
    };

    Kind kind = Kind::None;
    std::size_t index = 0;               // only meaningful for Light
    EntityId entity = EntityId::Invalid; // only meaningful for Entity

    bool operator==(const Selection &) const = default;
};
