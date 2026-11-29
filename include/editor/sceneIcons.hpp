#pragma once

#include <imgui.h>

class Camera;
class Scene;
struct Selection;

// ---------------------------------------------------------------------------
// SceneIcons — editor indicators for the scene objects that have no mesh:
// an icon on each light (bulb, spot or sun, tinted with its color) and on the
// game camera, an arrow along the direction of directional and spot lights,
// and the game camera's frustum while it is selected.
//
// Purely visual overlay: drawn with the current window's draw list over the
// viewport image, at a fixed size on screen and on top of the geometry.
// ---------------------------------------------------------------------------
namespace SceneIcons
{
    // Draws the indicators of `scene` as seen from `viewCamera`, over the image
    // [rectMin, rectMax] (screen coordinates) that shows that camera's view.
    void draw(const Scene &scene, const Selection &selection, const Camera &viewCamera, ImVec2 rectMin,
              ImVec2 rectMax);
} // namespace SceneIcons
