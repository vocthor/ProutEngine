#pragma once

#include <string>

class Scene;
class ModelManager;
class TextureManager;

// ---------------------------------------------------------------------------
// SceneFileMenu — the "File" menu of the main menu bar: New / Open / Save /
// Save As, their keyboard shortcuts, their popups, and the current scene file.
//
// Per frame, inside the ImGui frame:
//   BeginMainMenuBar();  drawMenu(enabled);  ...  EndMainMenuBar();
//   drawPopups(enabled);
// Disabled (`enabled` false) while the game is playing: saving would write the
// running game, and a loaded scene would be overwritten by Stop.
// ---------------------------------------------------------------------------
class SceneFileMenu
{
public:
    // `scenePath` is the file the scene was loaded from (target of "Save").
    SceneFileMenu(Scene &scene, ModelManager &models, TextureManager &textures, std::string scenePath);

    // The "File" menu (greyed when !enabled) and the current scene file: call
    // between BeginMainMenuBar and EndMainMenuBar.
    void drawMenu(bool enabled);

    // Handles the keyboard shortcuts (ignored when !enabled) and draws the
    // popups. Returns true when the scene was replaced (New / Open) during this call.
    bool drawPopups(bool enabled);

private:
    enum class Popup
    {
        None,
        New,    // confirmation before emptying the scene
        Open,   // path field
        SaveAs, // path field
    };

    void handleShortcuts();
    void drawNewScenePopup();
    void drawPathPopup(const char *name, Popup kind);

    // Asks for a popup to be opened this frame. Path popups are pre-filled with
    // scenePath_ (or a default path for a scene never saved).
    void requestPopup(Popup kind, std::string error = {});

    // Replaces the scene with an empty one, not yet associated with a file.
    void newScene();

    // Save / load the scene. On success, `path` becomes the current scene file.
    bool saveScene(const std::string &path);
    bool openScene(const std::string &path);

    // Saves to the current scene file. Opens "Save Scene As" when the scene has
    // no file yet or when saving fails.
    void saveCurrentScene();

    Scene &scene_;
    ModelManager &models_;
    TextureManager &textures_;

    std::string scenePath_; // current scene file; empty for a new scene
    Popup requestedPopup_ = Popup::None;
    std::string popupPath_;  // path field of the Open / Save As popups
    std::string popupError_; // shown in those popups after a failure
    bool sceneReplaced_ = false; // during the current drawPopups()
};
