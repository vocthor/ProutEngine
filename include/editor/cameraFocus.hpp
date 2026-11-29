#pragma once

class Camera;
class Scene;
class ModelManager;
struct Selection;

// ---------------------------------------------------------------------------
// CameraFocus — moves the view (editor camera) onto the selected object,
// keeping the view direction:
//   - an entity is framed whole, from its model's bounds (its position if it
//     has no model);
//   - a light or the game camera is centered, a few units away.
// ---------------------------------------------------------------------------
namespace CameraFocus
{
    // Returns false, leaving `viewCamera` untouched, if the selection has no
    // place in the scene (nothing, scene settings) or is out of range.
    bool focus(Camera &viewCamera, const Scene &scene, ModelManager &models, const Selection &selection);
} // namespace CameraFocus
