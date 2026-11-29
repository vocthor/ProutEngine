#pragma once

#include <string>

class Scene;
class ModelManager;
class Camera;
struct Selection;

// ---------------------------------------------------------------------------
// HierarchyPanel — "Hierarchy" window: lists the scene's objects (scene
// settings, game camera, entities and lights) and selects the one the
// InspectorPanel edits. Its "Add" menu creates entities and lights in front of
// the view camera (the editor's, not the game's), and selects them.
// ---------------------------------------------------------------------------
class HierarchyPanel
{
public:
    // Window title, also used to dock the window.
    static constexpr const char *WINDOW_NAME = "Hierarchy";

    void draw(Scene &scene, ModelManager &models, Selection &selection, const Camera &viewCamera);

private:
    void drawAddMenu(Scene &scene, ModelManager &models, Selection &selection, const Camera &viewCamera);
    void drawAddModelPopup(Scene &scene, ModelManager &models, Selection &selection, const Camera &viewCamera);
    void drawObjectList(const Scene &scene, Selection &selection);

    std::string modelPathInput_; // "Add Model" popup's path field
    std::string addModelError_;  // shown in that popup when loading failed
};
