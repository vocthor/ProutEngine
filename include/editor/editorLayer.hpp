#pragma once

#include <memory>

#include "core/layer.hpp"
#include "editor/imguiBackend.hpp"
#include "editor/panels/hierarchyPanel.hpp"
#include "editor/panels/inspectorPanel.hpp"
#include "editor/panels/viewportPanel.hpp"
#include "editor/sceneFileMenu.hpp"
#include "editor/selection.hpp"
#include "scene/cameraController.hpp"

class RenderTarget;

// ---------------------------------------------------------------------------
// EditorLayer — editor UI on top of the game.
//
// Redirects the game's rendering into the viewport panel, then draws the editor
// UI (menu bar, dockspace, panels) with ImGui on the screen. It only
// orchestrates: each feature lives in its own component.
// Must be pushed after the GameLayer.
// ---------------------------------------------------------------------------
class EditorLayer final : public Layer
{
public:
    void onAttach() override;
    void onDetach() override;
    void onUpdate() override;
    void onRender() override;

private:
    void setupDockSpace();

    std::unique_ptr<ImGuiBackend> imgui_;
    std::unique_ptr<SceneFileMenu> fileMenu_; // needs the engine context: created in onAttach
    ViewportPanel viewportPanel_;
    HierarchyPanel hierarchyPanel_;
    InspectorPanel inspectorPanel_;
    Selection selection_; // shared by the hierarchy and the inspector

    RenderTarget *screenTarget_ = nullptr; // target to restore on detach
    Camera editorCamera_;
    std::unique_ptr<CameraController> editorCameraController_;
    bool viewportInputEnabled_ = false;
    bool dockLayoutChecked_ = false;
};
