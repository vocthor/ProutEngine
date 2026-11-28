#pragma once

class Scene;
class ModelManager;
struct Selection;

// ---------------------------------------------------------------------------
// InspectorPanel — "Inspector" window: edits the object selected in the
// HierarchyPanel (scene settings, camera, an entity or a light). Entities and
// lights can also be duplicated (the copy gets selected) or deleted.
// ---------------------------------------------------------------------------
class InspectorPanel
{
public:
    // Window title, also used to dock the window.
    static constexpr const char *WINDOW_NAME = "Inspector";

    void draw(Scene &scene, ModelManager &models, Selection &selection);
};
