#pragma once

#include <iterator>
#include <string>

#include "scene/light.hpp"

class Scene;

// ---------------------------------------------------------------------------
// Helpers shared by the editor panels that edit the scene.
// ---------------------------------------------------------------------------
namespace SceneEditing
{
    // Indexed by LightType's underlying value (DIRECTIONAL = 0, POINT = 1, SPOT = 2).
    inline constexpr const char *LIGHT_TYPE_NAMES[] = {"Directional", "Point", "Spot"};
    inline constexpr int LIGHT_TYPE_COUNT = static_cast<int>(std::size(LIGHT_TYPE_NAMES));

    const char *lightTypeName(LightType type);

    // Returns `base`, or `base_N` with the first N no entity uses yet.
    std::string uniqueEntityName(const Scene &scene, const std::string &base);
} // namespace SceneEditing
