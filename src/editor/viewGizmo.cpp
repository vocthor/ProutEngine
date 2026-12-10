#include "editor/viewGizmo.hpp"

#include <algorithm>
#include <cmath>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <ImGuizmo.h> // after imgui.h, which it needs

#include "scene/camera.hpp"

namespace
{
    // Side of the square the cube is drawn in, in pixels.
    constexpr float SIZE = 110.0f;
    constexpr ImU32 BACKGROUND_COLOR = IM_COL32(0, 0, 0, 0);

    // The cube orbits the camera around the point this far in front of it.
    constexpr float ORBIT_DISTANCE = 5.0f;

    // Same limit as the CameraController: the camera's up vector is fixed, so
    // looking straight up or down would make its view matrix degenerate.
    constexpr float MAX_PITCH_DEG = 85.0f;

    // Moves `camera` to match a view matrix produced by the cube, keeping the
    // orbit target in place. The cube can look straight up or down (and then
    // tilts the camera's up vector): the pitch is clamped back into range.
    void applyView(Camera &camera, const glm::mat4 &view)
    {
        // Inverse view = camera transform: its columns are the camera axes and position.
        const glm::mat4 cameraTransform = glm::inverse(view);
        const glm::vec3 right(cameraTransform[0]);
        const glm::vec3 forward = -glm::vec3(cameraTransform[2]);
        const glm::vec3 eye(cameraTransform[3]);
        const glm::vec3 target = eye + forward * ORBIT_DISTANCE;

        // Horizontal direction the camera faces. Taken from its right axis, which
        // stays horizontal even when looking straight up or down.
        const glm::vec3 up = glm::normalize(camera.up);
        const glm::vec3 heading = glm::cross(up, right);
        if (glm::dot(heading, heading) < 1e-6f)
            return; // camera rolled on its side: never produced by the cube

        const float maxPitch = glm::radians(MAX_PITCH_DEG);
        const float pitch = std::clamp(std::asin(std::clamp(glm::dot(forward, up), -1.0f, 1.0f)), -maxPitch, maxPitch);

        camera.direction = std::cos(pitch) * glm::normalize(heading) + std::sin(pitch) * up;
        camera.position = target - camera.direction * ORBIT_DISTANCE;
    }
} // namespace

ViewGizmo::Interaction ViewGizmo::draw(Camera &camera, ImVec2 rectMin, ImVec2 rectMax)
{
    const glm::mat4 view = glm::lookAt(camera.position, camera.position + camera.direction, camera.up);
    // The cube only reads the projection's handedness: any OpenGL (right-handed)
    // perspective will do.
    const glm::mat4 projection = glm::perspective(glm::radians(50.0f), 1.0f, 0.1f, 100.0f);
    glm::mat4 model(1.0f); // unused by the cube, required by this overload

    ::ImGuizmo::SetDrawlist(); // the current window's
    ::ImGuizmo::SetRect(rectMin.x, rectMin.y, rectMax.x - rectMin.x, rectMax.y - rectMin.y);

    glm::mat4 newView = view;
    ::ImGuizmo::ViewManipulate(glm::value_ptr(newView), glm::value_ptr(projection), ::ImGuizmo::ROTATE,
                               ::ImGuizmo::WORLD, glm::value_ptr(model), ORBIT_DISTANCE,
                               ImVec2(rectMax.x - SIZE, rectMin.y), ImVec2(SIZE, SIZE), BACKGROUND_COLOR);

    // Only write back actual changes, so the camera does not drift from
    // matrix round trips while the cube is idle.
    if (newView != view)
        applyView(camera, newView);

    return {.hovered = ::ImGuizmo::IsViewManipulateHovered(), .active = ::ImGuizmo::IsUsingViewManipulate()};
}
