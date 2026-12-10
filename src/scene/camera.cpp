#include "scene/camera.hpp"

#include <algorithm>

#include <glm/gtc/matrix_transform.hpp>

namespace
{
    // Below this squared length, a direction is considered zero.
    constexpr float MIN_DIRECTION_LENGTH2 = 1e-8f;
} // namespace

glm::mat4 Camera::viewMatrix() const
{
    return glm::lookAt(position, position + direction, up);
}

glm::mat4 Camera::projectionMatrix(float aspect) const
{
    return glm::perspective(glm::radians(fovDeg), aspect, nearPlane, farPlane);
}

bool Camera::sanitize()
{
    bool valid = true;

    if (glm::dot(direction, direction) < MIN_DIRECTION_LENGTH2)
    {
        direction = DEFAULT_DIRECTION;
        valid = false;
    }
    else
    {
        direction = glm::normalize(direction);
    }

    const float clampedFov = std::clamp(fovDeg, MIN_FOV_DEG, MAX_FOV_DEG);
    const float clampedNear = std::max(nearPlane, MIN_NEAR_PLANE);
    const float clampedFar = std::max(farPlane, clampedNear + MIN_DEPTH_RANGE);
    if (clampedFov != fovDeg || clampedNear != nearPlane || clampedFar != farPlane)
        valid = false;

    fovDeg = clampedFov;
    nearPlane = clampedNear;
    farPlane = clampedFar;
    return valid;
}