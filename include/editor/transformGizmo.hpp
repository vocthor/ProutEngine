#pragma once

#include <imgui.h>

class Camera;
class Scene;
struct Selection;

// ---------------------------------------------------------------------------
// TransformGizmo — ImGuizmo's translation gizmo (world axes) on the selected
// object: an entity (at its position), a light or the game camera. Dragging a
// handle moves the object.
//
// Nothing is drawn for the other selections, nor for a light that follows the
// camera (its position is overwritten every frame).
//
// ImGuizmo only takes a click while no ImGui item is hovered, in this frame or
// the previous one: items covering the gizmo must be left out while it
// owns the mouse.
// ---------------------------------------------------------------------------
namespace TransformGizmo
{
    // Draws the gizmo over the image [rectMin, rectMax] (screen coordinates)
    // that shows `viewCamera`'s view, and applies its changes to the scene.
    // Returns true while the gizmo owns the mouse: hovering a handle (as of the
    // previous frame) or dragging one.
    bool draw(Scene &scene, const Selection &selection, const Camera &viewCamera, ImVec2 rectMin, ImVec2 rectMax);
} // namespace TransformGizmo
