#include "editor/editorLayer.hpp"

#include <algorithm>
#include <utility>

#include <glad/glad.h>
#include <imgui.h>
#include <imgui_internal.h> // DockBuilder API
#include <imgui_stdlib.h>

#include "core/window.hpp"
#include "scene/scene.hpp"
#include "scene/sceneSerializer.hpp"
#include "utils/log.hpp"

namespace
{
    constexpr unsigned int DEFAULT_VIEWPORT_WIDTH = 1280;
    constexpr unsigned int DEFAULT_VIEWPORT_HEIGHT = 720;

    // Default layout (used when imgui.ini has no saved dock layout):
    // the inspector is docked on the right, the viewport fills the rest.
    constexpr float INSPECTOR_WIDTH_RATIO = 0.25f;

    constexpr const char *NEW_POPUP = "New Scene";
    constexpr const char *OPEN_POPUP = "Open Scene";
    constexpr const char *SAVE_AS_POPUP = "Save Scene As";

    // Pre-fills "Save Scene As" for a scene that was never saved.
    constexpr const char *UNTITLED_SCENE_PATH = "resources/scenes/untitled.json";
    constexpr float POPUP_PATH_WIDTH = 450.0f;
    constexpr ImVec4 ERROR_COLOR{1.0f, 0.4f, 0.4f, 1.0f};
}

// ---------------------------------------------------------------------------
EditorLayer::EditorLayer()
    : viewport_(DEFAULT_VIEWPORT_WIDTH, DEFAULT_VIEWPORT_HEIGHT),
      requestedWidth_(DEFAULT_VIEWPORT_WIDTH),
      requestedHeight_(DEFAULT_VIEWPORT_HEIGHT),
      scenePath_(DEFAULT_SCENE_PATH)
{
}

void EditorLayer::onAttach()
{
    imgui_ = std::make_unique<ImGuiBackend>(ctx().window.handle());

    // The game now draws into the viewport instead of the screen.
    screenTarget_ = ctx().renderTarget;
    ctx().renderTarget = &viewport_;
}

void EditorLayer::onDetach()
{
    ctx().renderTarget = screenTarget_;
    ctx().gameInputEnabled = true;
    imgui_.reset();
}

// ---------------------------------------------------------------------------
void EditorLayer::onUpdate()
{
    // Runs after GameLayer::onUpdate and before GameLayer::onRender.
    viewport_.resize(requestedWidth_, requestedHeight_);
}

void EditorLayer::onRender()
{
    // Game has already been rendered into viewport_: draw the UI on the screen.
    screenTarget_->bind();
    ::glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    ::glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

    imgui_->beginFrame();

    // The menu bar must come before the dockspace: it shrinks the main viewport's
    // work area, which DockSpaceOverViewport then fills.
    drawMainMenuBar();
    handleShortcuts();
    setupDockSpace();

    drawViewportPanel();
    inspectorPanel_.draw(ctx().scene, ctx().modelManager);
    drawFilePopups();

    // The game only gets input while the mouse is over the viewport.
    ctx().gameInputEnabled = viewportHovered_ && !::ImGui::GetIO().WantTextInput;

    imgui_->endFrame();
}

// ---------------------------------------------------------------------------
void EditorLayer::drawMainMenuBar()
{
    if (!::ImGui::BeginMainMenuBar())
        return;

    if (::ImGui::BeginMenu("File"))
    {
        if (::ImGui::MenuItem("New", "Ctrl+N"))
            requestPopup(FilePopup::New);
        if (::ImGui::MenuItem("Open...", "Ctrl+O"))
            requestPopup(FilePopup::Open);
        if (::ImGui::MenuItem("Save", "Ctrl+S"))
            saveCurrentScene();
        if (::ImGui::MenuItem("Save As...", "Ctrl+Shift+S"))
            requestPopup(FilePopup::SaveAs);
        ::ImGui::EndMenu();
    }

    ::ImGui::TextDisabled("%s", scenePath_.empty() ? "<unsaved scene>" : scenePath_.c_str());

    ::ImGui::EndMainMenuBar();
}

void EditorLayer::handleShortcuts()
{
    // Ignored while a popup is open (e.g. Ctrl+S while typing a "Save As" path).
    if (::ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId))
        return;

    // RouteGlobal: the shortcuts work whichever window has the focus.
    if (::ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_S, ImGuiInputFlags_RouteGlobal))
        saveCurrentScene();
    if (::ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_S, ImGuiInputFlags_RouteGlobal))
        requestPopup(FilePopup::SaveAs);
    if (::ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_O, ImGuiInputFlags_RouteGlobal))
        requestPopup(FilePopup::Open);
    if (::ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_N, ImGuiInputFlags_RouteGlobal))
        requestPopup(FilePopup::New);
}

// ---------------------------------------------------------------------------
void EditorLayer::requestPopup(FilePopup kind, std::string error)
{
    requestedPopup_ = kind;
    popupPath_ = scenePath_.empty() ? UNTITLED_SCENE_PATH : scenePath_;
    popupError_ = std::move(error);
}

void EditorLayer::drawFilePopups()
{
    // OpenPopup must be called from the same ID stack as BeginPopupModal, which is
    // not the case inside the menu bar: menus and shortcuts only request it.
    switch (requestedPopup_)
    {
    case FilePopup::None:
        break;
    case FilePopup::New:
        ::ImGui::OpenPopup(NEW_POPUP);
        break;
    case FilePopup::Open:
        ::ImGui::OpenPopup(OPEN_POPUP);
        break;
    case FilePopup::SaveAs:
        ::ImGui::OpenPopup(SAVE_AS_POPUP);
        break;
    }
    requestedPopup_ = FilePopup::None;

    drawNewScenePopup();
    drawPathPopup(OPEN_POPUP, FilePopup::Open);
    drawPathPopup(SAVE_AS_POPUP, FilePopup::SaveAs);
}

void EditorLayer::drawNewScenePopup()
{
    ::ImGui::SetNextWindowPos(::ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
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

void EditorLayer::drawPathPopup(const char *name, FilePopup kind)
{
    ::ImGui::SetNextWindowPos(::ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    if (!::ImGui::BeginPopupModal(name, nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        return;

    const bool isOpen = (kind == FilePopup::Open);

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
void EditorLayer::newScene()
{
    ctx().scene.clear();
    scenePath_.clear(); // no file yet: "Save" will ask for one
    Log::info("New empty scene");
}

bool EditorLayer::saveScene(const std::string &path)
{
    if (!SceneSerializer::save(ctx().scene, path, ctx().modelManager, ctx().textureManager))
        return false;
    scenePath_ = path;
    return true;
}

bool EditorLayer::openScene(const std::string &path)
{
    // On failure the scene is left untouched (see SceneSerializer::load).
    if (!SceneSerializer::load(ctx().scene, path, ctx().modelManager, ctx().textureManager))
        return false;
    scenePath_ = path;
    return true;
}

void EditorLayer::saveCurrentScene()
{
    if (scenePath_.empty())
        requestPopup(FilePopup::SaveAs);
    else if (!saveScene(scenePath_))
        requestPopup(FilePopup::SaveAs, "Cannot save the scene here, see the log for details.");
}

// ---------------------------------------------------------------------------
void EditorLayer::drawViewportPanel()
{
    ::ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ::ImGui::Begin("Viewport", nullptr, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

    const ImVec2 avail = ::ImGui::GetContentRegionAvail();
    requestedWidth_ = static_cast<unsigned int>(std::max(avail.x, 1.0f));
    requestedHeight_ = static_cast<unsigned int>(std::max(avail.y, 1.0f));

    // OpenGL textures are bottom-up: flip V.
    ::ImGui::Image(static_cast<ImTextureID>(viewport_.colorTexture()),
                   ImVec2(static_cast<float>(viewport_.width()), static_cast<float>(viewport_.height())),
                   ImVec2(0.0f, 1.0f), ImVec2(1.0f, 0.0f));

    // Invisible button over the image: it owns the clicks made on the viewport
    // (the title bar stays free for moving the window), and stays active while
    // the mouse is held, even if it leaves the image during a camera drag.
    ::ImGui::SetCursorScreenPos(::ImGui::GetItemRectMin());
    ::ImGui::InvisibleButton("##viewport_input", ::ImGui::GetItemRectSize(),
                             ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);
    viewportHovered_ = ::ImGui::IsItemHovered() || ::ImGui::IsItemActive();

    ::ImGui::End();
    ::ImGui::PopStyleVar();
}

// ---------------------------------------------------------------------------
void EditorLayer::setupDockSpace()
{
    const ImGuiID dockspaceId = ::ImGui::DockSpaceOverViewport(0, ::ImGui::GetMainViewport());

    // Only build the default layout once, and only if imgui.ini did not restore one.
    if (dockLayoutChecked_)
        return;
    dockLayoutChecked_ = true;

    const ImGuiDockNode *node = ::ImGui::DockBuilderGetNode(dockspaceId);
    if (node != nullptr && node->IsSplitNode())
        return;

    const ImGuiViewport *main = ::ImGui::GetMainViewport();
    ::ImGui::DockBuilderRemoveNode(dockspaceId);
    ::ImGui::DockBuilderAddNode(dockspaceId, ImGuiDockNodeFlags_DockSpace);
    ::ImGui::DockBuilderSetNodeSize(dockspaceId, main->WorkSize);

    ImGuiID inspectorId = 0;
    ImGuiID viewportId = 0;
    ::ImGui::DockBuilderSplitNode(dockspaceId, ImGuiDir_Right, INSPECTOR_WIDTH_RATIO, &inspectorId, &viewportId);
    ::ImGui::DockBuilderDockWindow("Viewport", viewportId);
    ::ImGui::DockBuilderDockWindow("Inspector", inspectorId);
    ::ImGui::DockBuilderFinish(dockspaceId);
}
