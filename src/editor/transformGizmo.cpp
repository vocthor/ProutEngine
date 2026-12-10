#include "editor/transformGizmo.hpp"

#include <algorithm>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <ImGuizmo.h> // after imgui.h, which it needs

#include "editor/selection.hpp"
#include "scene/camera.hpp"
#include "scene/scene.hpp"

namespace
{
    // The position the gizmo moves, or nullptr if the selection has none that
    // can be moved.
    glm::vec3 *selectedPosition(Scene &scene, const Selection &selection)
    {
        switch (selection.kind)
        {
        case Selection::Kind::Entity:
            if (selection.index < scene.entities.size())
                return &scene.entities[selection.index].transform.position;
            break;
        case Selection::Kind::Light:
            if (selection.index < scene.lights.size() && !scene.lights[selection.index].followCamera)
                return &scene.lights[selection.index].position;
            break;
        case Selection::Kind::Camera:
            return &scene.camera.position;
        case Selection::Kind::None:
        case Selection::Kind::Scene:
            break;
        }
        return nullptr;
    }
} // namespace

bool TransformGizmo::draw(Scene &scene, const Selection &selection, const Camera &viewCamera, ImVec2 rectMin,
                          ImVec2 rectMax)
{
    glm::vec3 *position = selectedPosition(scene, selection);
    if (position == nullptr)
        return false;

    const float width = rectMax.x - rectMin.x;
    const float height = rectMax.y - rectMin.y;
    const glm::mat4 view = viewCamera.viewMatrix();
    const glm::mat4 projection = viewCamera.projectionMatrix(width / std::max(height, 1.0f));
    // Translation only: with world axes, the object's rotation and scale do not matter.
    glm::mat4 matrix = glm::translate(glm::mat4(1.0f), *position);

    ::ImGuizmo::SetDrawlist(); // the current window's
    ::ImGuizmo::SetRect(rectMin.x, rectMin.y, width, height);
    if (::ImGuizmo::Manipulate(glm::value_ptr(view), glm::value_ptr(projection), ::ImGuizmo::TRANSLATE,
                               ::ImGuizmo::WORLD, glm::value_ptr(matrix)))
        *position = glm::vec3(matrix[3]);

    return ::ImGuizmo::IsOver();
}
