#include "editor/sceneLines.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

#include <glm/glm.hpp>

#include "editor/selection.hpp"
#include "render/lineRenderer.hpp"
#include "scene/camera.hpp"
#include "scene/scene.hpp"

namespace
{
    // --- Grid (one line per unit) ------------------------------------------------
    constexpr int GRID_RADIUS = 50; // around the camera, in units
    constexpr int GRID_MAJOR_STEP = 10;
    constexpr glm::vec4 GRID_MINOR_COLOR{0.5f, 0.5f, 0.5f, 0.25f};
    constexpr glm::vec4 GRID_MAJOR_COLOR{0.6f, 0.6f, 0.6f, 0.6f};
    constexpr glm::vec4 X_AXIS_COLOR{0.9f, 0.25f, 0.25f, 0.9f};
    constexpr glm::vec4 Z_AXIS_COLOR{0.3f, 0.45f, 0.95f, 0.9f};

    // --- Frustum -----------------------------------------------------------------
    constexpr glm::vec4 FRUSTUM_COLOR{0.82f, 0.82f, 0.82f, 0.8f};
    // The frustum is drawn up to the far plane, or this far if the plane is farther.
    constexpr float FRUSTUM_DISPLAY_DEPTH = 3.0f;
    // Below this squared length, a vector is considered zero.
    constexpr float MIN_LENGTH2 = 1e-6f;

    // Color of the line at `coordinate` (its x or z); `axisColor` if it is the axis itself.
    glm::vec4 gridColor(int coordinate, const glm::vec4 &axisColor)
    {
        if (coordinate == 0)
            return axisColor;
        return coordinate % GRID_MAJOR_STEP == 0 ? GRID_MAJOR_COLOR : GRID_MINOR_COLOR;
    }

    // Line through `middle`, its point closest to the camera, fading out towards both ends.
    void addGridLine(LineRenderer &lines, const glm::vec3 &middle, const glm::vec3 &direction, float distance,
                     glm::vec4 color)
    {
        const float radius = static_cast<float>(GRID_RADIUS);
        color.a *= std::max(1.0f - distance / radius, 0.0f);
        const glm::vec4 transparent(glm::vec3(color), 0.0f);
        lines.addLine(middle, middle + direction * radius, color, transparent);
        lines.addLine(middle, middle - direction * radius, color, transparent);
    }

    void addGrid(LineRenderer &lines, const glm::vec3 &eye)
    {
        const int centerX = static_cast<int>(std::round(eye.x));
        const int centerZ = static_cast<int>(std::round(eye.z));
        for (int i = -GRID_RADIUS; i <= GRID_RADIUS; ++i)
        {
            // The grid follows the camera, but its lines stay on whole coordinates.
            const int x = centerX + i;
            const int z = centerZ + i;
            const float fx = static_cast<float>(x);
            const float fz = static_cast<float>(z);
            // The line x = 0 is the Z axis, and the line z = 0 the X axis.
            addGridLine(lines, {fx, 0.0f, eye.z}, {0.0f, 0.0f, 1.0f}, std::abs(fx - eye.x), gridColor(x, Z_AXIS_COLOR));
            addGridLine(lines, {eye.x, 0.0f, fz}, {1.0f, 0.0f, 0.0f}, std::abs(fz - eye.z), gridColor(z, X_AXIS_COLOR));
        }
    }

    // Near plane rectangle, a second one FRUSTUM_DISPLAY_DEPTH away (or at the far
    // plane if closer), and the edges joining them to the camera position.
    void addFrustum(LineRenderer &lines, const Camera &camera, float aspect)
    {
        if (glm::dot(camera.direction, camera.direction) < MIN_LENGTH2)
            return;
        const glm::vec3 forward = glm::normalize(camera.direction);
        const glm::vec3 right = glm::cross(forward, camera.up);
        if (glm::dot(right, right) < MIN_LENGTH2)
            return; // looking along its up vector: no defined orientation
        const glm::vec3 rightDir = glm::normalize(right);
        const glm::vec3 upDir = glm::cross(rightDir, forward);
        const float tanHalfFov = std::tan(glm::radians(camera.fovDeg) * 0.5f);

        // Corners of the frustum's section at `distance`, in order around it.
        auto section = [&](float distance)
        {
            const glm::vec3 center = camera.position + forward * distance;
            const glm::vec3 halfUp = upDir * (distance * tanHalfFov);
            const glm::vec3 halfRight = rightDir * (distance * tanHalfFov * aspect);
            return std::array<glm::vec3, 4>{center - halfRight + halfUp, center + halfRight + halfUp,
                                            center + halfRight - halfUp, center - halfRight - halfUp};
        };
        const auto nearCorners = section(camera.nearPlane);
        const auto farCorners = section(std::max(std::min(camera.farPlane, FRUSTUM_DISPLAY_DEPTH), camera.nearPlane));

        for (std::size_t i = 0; i < 4; ++i)
        {
            const std::size_t next = (i + 1) % 4;
            lines.addLine(nearCorners[i], nearCorners[next], FRUSTUM_COLOR);
            lines.addLine(farCorners[i], farCorners[next], FRUSTUM_COLOR);
            lines.addLine(camera.position, farCorners[i], FRUSTUM_COLOR);
        }
    }
} // namespace

void SceneLines::add(LineRenderer &lines, const Scene &scene, const Selection &selection, const Camera &viewCamera,
                     float aspect)
{
    addGrid(lines, viewCamera.position);
    if (selection.kind == Selection::Kind::Camera)
        addFrustum(lines, scene.camera, aspect);
}
