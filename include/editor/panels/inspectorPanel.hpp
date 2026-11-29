#pragma once

class Scene;
class ModelManager;
class Camera;
struct Selection;

// ---------------------------------------------------------------------------
// InspectorPanel — "Inspector" window: edits the object selected in the
// HierarchyPanel (scene settings, game camera, an entity or a light). Entities
// and lights can also be duplicated (the copy gets selected) or deleted.
// The game camera can be aligned with `editorCamera` (the view), and the view
// moved to the game camera. "Focus" moves the view onto the selected entity,
// light or game camera (see CameraFocus).
// ---------------------------------------------------------------------------
class InspectorPanel
{
public:
    // Window title, also used to dock the window.
    static constexpr const char *WINDOW_NAME = "Inspector";

    void draw(Scene &scene, ModelManager &models, Selection &selection, Camera &editorCamera);
};
