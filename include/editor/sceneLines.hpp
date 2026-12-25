#pragma once

class Camera;
class LineRenderer;
class Scene;
struct Selection;

// ---------------------------------------------------------------------------
// SceneLines — editor indicators drawn as lines in the scene, hidden by the
// geometry in front of them: the ground grid (plane y = 0) and the game camera's
// frustum while it is selected.
// ---------------------------------------------------------------------------
namespace SceneLines
{
    // Adds the lines to `lines` (the caller flushes). `aspect` is the viewport's.
    void add(LineRenderer &lines, const Scene &scene, const Selection &selection, const Camera &viewCamera,
             float aspect);
} // namespace SceneLines
