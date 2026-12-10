#pragma once

#define GLM_ENABLE_EXPERIMENTAL

#include <glm/glm.hpp>

class Camera
{
public:
    static constexpr glm::vec3 DEFAULT_DIRECTION{0.0f, 0.0f, -1.0f};

    // Limits keeping the projection valid, enforced by sanitize().
    static constexpr float MIN_FOV_DEG = 1.0f;
    static constexpr float MAX_FOV_DEG = 179.0f;
    static constexpr float MIN_NEAR_PLANE = 0.001f;
    static constexpr float MIN_DEPTH_RANGE = 0.01f; // smallest farPlane - nearPlane

    glm::vec3 position{0, 0, 2};
    glm::vec3 direction = DEFAULT_DIRECTION;
    glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f);

    float fovDeg = 50.0f;
    float nearPlane = 0.1f;
    float farPlane = 100.0f;

    glm::mat4 viewMatrix() const;
    glm::mat4 projectionMatrix(float aspect) const;

    // Fixes the values that would break the view or projection matrix: the
    // direction is normalized (reset to DEFAULT_DIRECTION if zero), the FOV
    // clamped, nearPlane kept >= MIN_NEAR_PLANE and farPlane beyond it.
    // Returns false if a value had to be replaced or clamped (normalizing alone
    // does not count).
    bool sanitize();
};