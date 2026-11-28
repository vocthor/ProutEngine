#pragma once

#include <glm/glm.hpp>
#include <span>

class ShaderProgram;

// -----------------------------------------------------------------------------
// Unified light model — color × intensity instead of ambient/diffuse/specular.
// Prepares the transition to PBR (6.11): the shader receives radiance directly.
// -----------------------------------------------------------------------------

inline constexpr int MAX_LIGHTS = 16;

enum class LightType : int
{
    DIRECTIONAL = 0,
    POINT = 1,
    SPOT = 2
};

struct Light
{
    LightType type = LightType::POINT;

    glm::vec3 color = glm::vec3(1.0f);
    float intensity = 1.0f;

    // Position (POINT/SPOT) — ignored for DIRECTIONAL
    glm::vec3 position = glm::vec3(0.0f);
    // Direction (DIRECTIONAL/SPOT) — ignored for POINT
    glm::vec3 direction = glm::vec3(0.0f, -1.0f, 0.0f);

    // Attenuation (POINT/SPOT only)
    float constant = 1.0f;
    float linear = 0.09f;
    float quadratic = 0.032f;

    // SPOT cone half-angles in degrees (converted to cosines on upload)
    float cutOff = 12.5f;
    float outerCutOff = 17.5f;

    // When true, position and direction are copied from the camera every frame
    // (e.g. a flashlight). Applied by GameLayer::onUpdate.
    // TODO : rework how objects can be "linked" to other and follow them
    bool followCamera = false;
};

// -----------------------------------------------------------------------------
// LightUtils — upload lights to shader uniforms.
// The shader must already be active (use() called beforehand).
// -----------------------------------------------------------------------------
namespace LightUtils
{
    void uploadToShader(ShaderProgram &shader, std::span<const Light> lights);
} // namespace LightUtils

#pragma region LightSerialization

#include "utils/jsonFwd.hpp"

// Defined in light.cpp. nlohmann finds them through ADL (argument-dependent
// lookup): they must stay in Light's namespace, i.e. the global one.
// Missing keys keep the field's default value; an unknown "type" string reads as POINT.
void to_json(Json &j, const Light &light);
void from_json(const Json &j, Light &light);

#pragma endregion LightSerialization