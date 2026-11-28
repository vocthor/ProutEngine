#pragma once

#include <cstddef>

// ---------------------------------------------------------------------------
// Selection — the scene object selected in the HierarchyPanel and edited in the
// InspectorPanel. Owned by the EditorLayer, shared by both panels.
//
// Entities and lights are referred to by their index in the scene's lists. The
// index goes out of range when objects are removed: check it before use.
// ---------------------------------------------------------------------------
struct Selection
{
    enum class Kind
    {
        None,
        Scene, // scene-wide settings (ambient color)
        Camera,
        Entity, // scene.entities[index]
        Light,  // scene.lights[index]
    };

    Kind kind = Kind::None;
    std::size_t index = 0; // only meaningful for Entity and Light

    bool operator==(const Selection &) const = default;
};
