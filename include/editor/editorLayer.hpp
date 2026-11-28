#pragma once

#include <memory>
#include <string>

#include "core/layer.hpp"
#include "editor/imguiBackend.hpp"
#include "editor/panels/inspectorPanel.hpp"
#include "render/renderTarget.hpp"

// ---------------------------------------------------------------------------
// EditorLayer — editor UI on top of the game.
//
// Redirects the game's rendering into an offscreen viewport, then shows that
// viewport and the debug panels with ImGui on the screen.
// Must be pushed after the GameLayer.
// ---------------------------------------------------------------------------
class EditorLayer final : public Layer
{
public:
    EditorLayer();

    void onAttach() override;
    void onDetach() override;
    void onUpdate() override;
    void onRender() override;

private:
    // File popups ("New Scene" confirmation, "Open Scene", "Save Scene As").
    enum class FilePopup
    {
        None,
        New,
        Open,
        SaveAs
    };

    void setupDockSpace();
    void drawMainMenuBar();
    void handleShortcuts();
    void drawViewportPanel();
    void drawFilePopups();
    void drawNewScenePopup();
    void drawPathPopup(const char *name, FilePopup kind);

    // Asks for a file popup to be opened this frame. Path popups are pre-filled
    // with scenePath_ (or a default path for a scene never saved).
    void requestPopup(FilePopup kind, std::string error = {});

    // Replaces the scene with an empty one, not yet associated with a file.
    void newScene();

    // Save / load the scene. On success, `path` becomes the current scene file.
    bool saveScene(const std::string &path);
    bool openScene(const std::string &path);

    // Saves to the current scene file. Opens "Save Scene As" when the scene has
    // no file yet or when saving fails.
    void saveCurrentScene();

    std::unique_ptr<ImGuiBackend> imgui_;
    InspectorPanel inspectorPanel_;
    OffscreenTarget viewport_;
    RenderTarget *screenTarget_ = nullptr; // target to restore on detach

    // Size of the "Viewport" panel, applied to viewport_ at the next update
    // (avoids resizing the texture between the game render and its display).
    unsigned int requestedWidth_;
    unsigned int requestedHeight_;
    bool viewportHovered_ = false;
    bool dockLayoutChecked_ = false;

    std::string scenePath_; // current scene file, target of "Save"; empty for a new scene
    FilePopup requestedPopup_ = FilePopup::None;
    std::string popupPath_;  // path field of the file popups
    std::string popupError_; // shown in the file popups after a failure
};
