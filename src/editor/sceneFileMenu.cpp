#include "editor/sceneFileMenu.hpp"

#include <utility>

#include <imgui.h>
#include <imgui_stdlib.h>

#include "scene/scene.hpp"
#include "scene/sceneSerializer.hpp"
#include "utils/log.hpp"

namespace
{
    constexpr const char *NEW_POPUP = "New Scene";
    constexpr const char *OPEN_POPUP = "Open Scene";
    constexpr const char *SAVE_AS_POPUP = "Save Scene As";

    // Pre-fills "Save Scene As" for a scene that was never saved.
    constexpr const char *UNTITLED_SCENE_PATH = "resources/scenes/untitled.json";

    constexpr float POPUP_PATH_WIDTH = 450.0f;
    constexpr ImVec4 ERROR_COLOR{1.0f, 0.4f, 0.4f, 1.0f};

    // Popups appear centered on the main viewport.
    void centerNextPopup()
    {
        ::ImGui::SetNextWindowPos(::ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    }
} // namespace

SceneFileMenu::SceneFileMenu(Scene &scene, ModelManager &models, TextureManager &textures, std::string scenePath)
    : scene_{scene}, models_{models}, textures_{textures}, scenePath_{std::move(scenePath)}
{
}

bool SceneFileMenu::draw()
{
    sceneReplaced_ = false;
    drawMenuBar();
    handleShortcuts();
    drawPopups();
    return sceneReplaced_;
}

// ---------------------------------------------------------------------------
void SceneFileMenu::drawMenuBar()
{
    if (!::ImGui::BeginMainMenuBar())
        return;

    if (::ImGui::BeginMenu("File"))
    {
        if (::ImGui::MenuItem("New", "Ctrl+N"))
            requestPopup(Popup::New);
        if (::ImGui::MenuItem("Open...", "Ctrl+O"))
            requestPopup(Popup::Open);
        if (::ImGui::MenuItem("Save", "Ctrl+S"))
            saveCurrentScene();
        if (::ImGui::MenuItem("Save As...", "Ctrl+Shift+S"))
            requestPopup(Popup::SaveAs);
        ::ImGui::EndMenu();
    }

    ::ImGui::TextDisabled("%s", scenePath_.empty() ? "<unsaved scene>" : scenePath_.c_str());

    ::ImGui::EndMainMenuBar();
}

void SceneFileMenu::handleShortcuts()
{
    // Ignored while a popup is open (e.g. Ctrl+S while typing a "Save As" path).
    if (::ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId))
        return;

    // RouteGlobal: the shortcuts work whichever window has the focus.
    if (::ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_S, ImGuiInputFlags_RouteGlobal))
        saveCurrentScene();
    if (::ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_S, ImGuiInputFlags_RouteGlobal))
        requestPopup(Popup::SaveAs);
    if (::ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_O, ImGuiInputFlags_RouteGlobal))
        requestPopup(Popup::Open);
    if (::ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_N, ImGuiInputFlags_RouteGlobal))
        requestPopup(Popup::New);
}

// ---------------------------------------------------------------------------
void SceneFileMenu::requestPopup(Popup kind, std::string error)
{
    requestedPopup_ = kind;
    popupPath_ = scenePath_.empty() ? UNTITLED_SCENE_PATH : scenePath_;
    popupError_ = std::move(error);
}

void SceneFileMenu::drawPopups()
{
    // OpenPopup must be called from the same ID stack as BeginPopupModal, which is
    // not the case inside the menu bar: menus and shortcuts only request it.
    switch (requestedPopup_)
    {
    case Popup::None:
        break;
    case Popup::New:
        ::ImGui::OpenPopup(NEW_POPUP);
        break;
    case Popup::Open:
        ::ImGui::OpenPopup(OPEN_POPUP);
        break;
    case Popup::SaveAs:
        ::ImGui::OpenPopup(SAVE_AS_POPUP);
        break;
    }
    requestedPopup_ = Popup::None;

    drawNewScenePopup();
    drawPathPopup(OPEN_POPUP, Popup::Open);
    drawPathPopup(SAVE_AS_POPUP, Popup::SaveAs);
}

void SceneFileMenu::drawNewScenePopup()
{
    centerNextPopup();
    if (!::ImGui::BeginPopupModal(NEW_POPUP, nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        return;

    // Always asked: there is no tracking of unsaved changes yet.
    ::ImGui::TextUnformatted("Start a new empty scene?");
    ::ImGui::TextDisabled("Unsaved changes to the current scene will be lost.");

    if (::ImGui::Button("New Scene"))
    {
        newScene();
        ::ImGui::CloseCurrentPopup();
    }
    ::ImGui::SameLine();
    if (::ImGui::Button("Cancel"))
        ::ImGui::CloseCurrentPopup();

    ::ImGui::EndPopup();
}

void SceneFileMenu::drawPathPopup(const char *name, Popup kind)
{
    centerNextPopup();
    if (!::ImGui::BeginPopupModal(name, nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        return;

    const bool isOpen = (kind == Popup::Open);

    ::ImGui::TextUnformatted("Scene file:");
    if (::ImGui::IsWindowAppearing())
        ::ImGui::SetKeyboardFocusHere();
    ::ImGui::SetNextItemWidth(POPUP_PATH_WIDTH);
    const bool submitted = ::ImGui::InputText("##scenePath", &popupPath_, ImGuiInputTextFlags_EnterReturnsTrue);

    if (!popupError_.empty())
        ::ImGui::TextColored(ERROR_COLOR, "%s", popupError_.c_str());

    if (::ImGui::Button(isOpen ? "Open" : "Save") || submitted)
    {
        if (popupPath_.empty())
            popupError_ = "The path is empty.";
        else if (isOpen ? openScene(popupPath_) : saveScene(popupPath_))
            ::ImGui::CloseCurrentPopup();
        else
            popupError_ = isOpen ? "Cannot open this scene, see the log for details."
                                 : "Cannot save the scene here, see the log for details.";
    }
    ::ImGui::SameLine();
    if (::ImGui::Button("Cancel"))
        ::ImGui::CloseCurrentPopup();

    ::ImGui::EndPopup();
}

// ---------------------------------------------------------------------------
void SceneFileMenu::newScene()
{
    scene_.clear();
    scenePath_.clear(); // no file yet: "Save" will ask for one
    sceneReplaced_ = true;
    Log::info("New empty scene");
}

bool SceneFileMenu::saveScene(const std::string &path)
{
    if (!SceneSerializer::save(scene_, path, models_, textures_))
        return false;
    scenePath_ = path;
    return true;
}

bool SceneFileMenu::openScene(const std::string &path)
{
    // On failure the scene is left untouched (see SceneSerializer::load).
    if (!SceneSerializer::load(scene_, path, models_, textures_))
        return false;
    scenePath_ = path;
    sceneReplaced_ = true;
    return true;
}

void SceneFileMenu::saveCurrentScene()
{
    if (scenePath_.empty())
        requestPopup(Popup::SaveAs);
    else if (!saveScene(scenePath_))
        requestPopup(Popup::SaveAs, "Cannot save the scene here, see the log for details.");
}
