#include "editor/sceneEditing.hpp"

#include <algorithm>
#include <format>

#include "scene/scene.hpp"

const char *SceneEditing::lightTypeName(LightType type)
{
    const int index = static_cast<int>(type);
    return (index >= 0 && index < LIGHT_TYPE_COUNT) ? LIGHT_TYPE_NAMES[index] : "?";
}

std::string SceneEditing::uniqueEntityName(const Scene &scene, const std::string &base)
{
    auto taken = [&](const std::string &name)
    { return std::ranges::any_of(scene.getEntities(), [&](const Entity &e) { return e.name == name; }); };

    if (!taken(base))
        return base;
    for (int i = 1;; ++i)
    {
        std::string candidate = std::format("{}_{}", base, i);
        if (!taken(candidate))
            return candidate;
    }
}
