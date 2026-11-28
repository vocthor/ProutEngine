#include "scene/light.hpp"

#include <algorithm>
#include <cstddef>
#include <format>

#include <glm/trigonometric.hpp>

#include "render/shaderProgram.hpp"
#include "utils/jsonCommon.hpp"

namespace LightUtils
{
    void uploadToShader(ShaderProgram &shader, std::span<const Light> lights)
    {
        // The shader array holds MAX_LIGHTS entries: extra lights are ignored.
        const std::size_t count = std::min(lights.size(), static_cast<std::size_t>(MAX_LIGHTS));
        shader.setUniform<int>("numLights", static_cast<int>(count));

        for (std::size_t i = 0; i < count; ++i)
        {
            const auto &l = lights[i];
            const std::string base = std::format("lights[{}].", i);

            shader.setUniform<int>(base + "type", static_cast<int>(l.type));
            shader.setUniform<glm::vec3>(base + "color", l.color);
            shader.setUniform<float>(base + "intensity", l.intensity);
            shader.setUniform<glm::vec3>(base + "position", l.position);
            shader.setUniform<glm::vec3>(base + "direction", l.direction);
            shader.setUniform<float>(base + "constant", l.constant);
            shader.setUniform<float>(base + "linear", l.linear);
            shader.setUniform<float>(base + "quadratic", l.quadratic);
            shader.setUniform<float>(base + "cutOff", glm::cos(glm::radians(l.cutOff)));
            shader.setUniform<float>(base + "outerCutOff", glm::cos(glm::radians(l.outerCutOff)));
        }
    }
} // namespace LightUtils

// -----------------------------------------------------------------------------
// Serialization
// -----------------------------------------------------------------------------

// Only used by Light's serialization below, so it lives in this .cpp.
// Must stay at global scope (LightType's namespace) to be found through ADL.
// An unknown string or value falls back to the FIRST entry: POINT is listed first
// so that it matches Light's default type.
NLOHMANN_JSON_SERIALIZE_ENUM(LightType, {
                                            {LightType::POINT, "point"},
                                            {LightType::DIRECTIONAL, "directional"},
                                            {LightType::SPOT, "spot"},
                                        })

void to_json(Json &j, const Light &light)
{
    j = Json{
        {"type", light.type},
        {"color", light.color},
        {"intensity", light.intensity},
        {"position", light.position},
        {"direction", light.direction},
        {"constant", light.constant},
        {"linear", light.linear},
        {"quadratic", light.quadratic},
        {"cutOff", light.cutOff},
        {"outerCutOff", light.outerCutOff},
        {"followCamera", light.followCamera},
    };
}

void from_json(const Json &j, Light &light)
{
    const Light defaults{};
    light.type = j.value("type", defaults.type);
    light.color = j.value("color", defaults.color);
    light.intensity = j.value("intensity", defaults.intensity);
    light.position = j.value("position", defaults.position);
    light.direction = j.value("direction", defaults.direction);
    light.constant = j.value("constant", defaults.constant);
    light.linear = j.value("linear", defaults.linear);
    light.quadratic = j.value("quadratic", defaults.quadratic);
    light.cutOff = j.value("cutOff", defaults.cutOff);
    light.outerCutOff = j.value("outerCutOff", defaults.outerCutOff);
    light.followCamera = j.value("followCamera", defaults.followCamera);
}
