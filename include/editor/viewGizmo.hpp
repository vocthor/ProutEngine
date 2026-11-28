#pragma once

#include <imgui.h>

class Camera;

// ---------------------------------------------------------------------------
// ViewGizmo — ImGuizmo's view cube, showing the camera orientation (X red,
// Y green, Z blue).
//
// Dragging the cube orbits the camera around a point in front of it; clicking
// a face, edge or corner moves the camera to look from that side. Since the
// camera's up vector is fixed, it never looks straight up or down: like the
// CameraController, its pitch is limited.
//
// Call it inside an ImGui window, before any item covering the same area (the
// cube only takes a click while no other item is active).
// ---------------------------------------------------------------------------
namespace ViewGizmo
{
    struct Interaction
    {
        bool hovered = false; // mouse over the cube
        bool active = false;  // cube being dragged, or camera moving to a clicked side
    };

    // Draws the cube in the top-right corner of the rectangle [rectMin, rectMax]
    // (screen coordinates, e.g. the viewport image) and applies its changes to `camera`.
    Interaction draw(Camera &camera, ImVec2 rectMin, ImVec2 rectMax);
} // namespace ViewGizmo
