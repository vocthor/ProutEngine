#include "editor/editorLayer.hpp"

#include <algorithm>
#include <array>

#include <glad/glad.h>
#include <imgui.h>
#include <imgui_internal.h> // DockBuilder API

#include "core/engineContext.hpp"
#include "core/events/keyEvents.hpp"
#include "core/timer.hpp"
#include "core/window.hpp"
#include "editor/sceneLines.hpp"
#include "input/inputManager.hpp"
#include "render/renderTarget.hpp"
#include "scene/scene.hpp"
#include "scene/sceneSerializer.hpp" // DEFAULT_SCENE_PATH

namespace
{
    // Default layout: the hierarchy is docked on the left, the inspector on the
    // right, and the viewport fills the rest.
    constexpr float INSPECTOR_WIDTH_RATIO = 0.25f; // of the dockspace
    constexpr float HIERARCHY_WIDTH_RATIO = 0.25f; // of what the inspector leaves

    // Windows docked by the default layout.
    constexpr std::array<const char *, 3> PANEL_NAMES = {
        ViewportPanel::WINDOW_NAME,
        HierarchyPanel::WINDOW_NAME,
        InspectorPanel::WINDOW_NAME,
    };

    // True if imgui.ini has settings for this window, i.e. it existed when the layout was saved.
    bool hasSavedSettings(const char *windowName)
    {
        return ::ImGui::FindWindowSettingsByID(::ImHashStr(windowName)) != nullptr;
    }
} // namespace

// ---------------------------------------------------------------------------
void EditorLayer::onAttach()
{
    imgui_ = std::make_unique<ImGuiBackend>(ctx().window.handle());
    playTint_ = std::make_unique<PlayTint>();
    fileMenu_ = std::make_unique<SceneFileMenu>(ctx().scene, ctx().modelManager, ctx().textureManager,
                                                DEFAULT_SCENE_PATH);

    lineRenderer_ = std::make_unique<LineRenderer>();

    // The game now draws into the viewport instead of the screen.
    screenTarget_ = ctx().renderTarget;
    ctx().renderTarget = &viewportPanel_.target();
    editorCamera_ = ctx().scene.camera;
    editorCameraController_ = std::make_unique<CameraController>(editorCamera_, editorInput_, ctx().inputManager);
    ctx().renderCamera = &editorCamera_;
    ctx().simulationState = EngineContext::SimulationState::Editing;
    playMode_ = std::make_unique<PlayModeController>(ctx());
}

void EditorLayer::onDetach()
{
    // Leaving the editor ends the play session; without the editor, the game plays.
    playMode_->stop();
    playMode_.reset();
    ctx().simulationState = EngineContext::SimulationState::Playing;

    ctx().renderCamera = &ctx().scene.camera;
    ctx().renderTarget = screenTarget_;
    editorCameraController_.reset();
    lineRenderer_.reset();
    fileMenu_.reset();
    playTint_.reset();
    imgui_.reset();
}

// ---------------------------------------------------------------------------
void EditorLayer::onUpdate()
{
    // Runs after GameLayer::onUpdate and before GameLayer::onRender.
    // Editing: the viewport shows the editor camera, moved by the user. Playing
    // or paused: it shows the game camera, as the player sees it.
    const bool editing = playMode_->isEditing();
    ctx().renderCamera = editing ? &editorCamera_ : &ctx().scene.camera;

    if (editing && viewportInputEnabled_)
        editorCameraController_->update(ctx().timer.deltaTime());
    else
        editorCameraController_->release();
    viewportPanel_.applyRequestedSize();
}

void EditorLayer::onRender()
{
    // Read once: Play or Stop may be clicked below, which only shows next frame.
    const bool playing = !playMode_->isEditing();

    // The game has already been rendered into the viewport: add the editor's lines
    // to it, then draw the UI on the screen.
    if (!playing)
        drawSceneLines();

    screenTarget_->bind();
    ::glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    ::glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

    playTint_->apply(playing);
    imgui_->beginFrame();

    // The menu bar must come before the dockspace: it shrinks the main viewport's
    // work area, which DockSpaceOverViewport then fills.
    if (::ImGui::BeginMainMenuBar())
    {
        fileMenu_->drawMenu(playMode_->isEditing());
        playMode_->drawToolbar(); // Stop keeps the selection: the restored entities have the same IDs
        ::ImGui::EndMainMenuBar();
    }
    if (fileMenu_->drawPopups(playMode_->isEditing()))
        selection_ = {}; // IDs and indices of the old scene
    setupDockSpace();

    // The camera the viewport image was rendered from this frame (set in onUpdate,
    // before Play or Stop may have been clicked above).
    Camera &viewCamera = *ctx().renderCamera;
    viewportPanel_.draw(viewCamera, ctx().scene, selection_, &viewCamera == &editorCamera_, playing);
    hierarchyPanel_.draw(ctx().scene, ctx().modelManager, selection_, viewCamera); // spawns in front of it
    inspectorPanel_.draw(ctx().scene, ctx().modelManager, selection_, editorCamera_);

    // The cameras only get input while the mouse is over the viewport: the editor's
    // in onUpdate, the game's through onEvent.
    viewportInputEnabled_ = viewportPanel_.isHovered() && !::ImGui::GetIO().WantTextInput;

    imgui_->endFrame();
    editorInput_.endFrame();
}

// ---------------------------------------------------------------------------
bool EditorLayer::onEvent(const Event &event)
{
    editorInput_.apply(event);

    // Releases always reach the game, or a key could stay held forever.
    const EventType type = event.getType();
    if (type == EventType::KEY_RELEASE || type == EventType::MOUSE_BTN_RELEASE)
        return false;

    if (playMode_->isEditing())
        return true;

    if (type == EventType::KEY_PRESS && static_cast<const KeyPressEvent &>(event).key == Key::ESCAPE)
    {
        if (!::ImGui::GetIO().WantTextInput) // otherwise Escape cancels the text edit
            playMode_->stop();
        return true;
    }

    return !viewportInputEnabled_;
}

// ---------------------------------------------------------------------------
void EditorLayer::drawSceneLines()
{
    RenderTarget &target = *ctx().renderTarget;
    const float aspect = static_cast<float>(target.width()) / static_cast<float>(target.height());

    target.bind();
    SceneLines::add(*lineRenderer_, ctx().scene, selection_, *ctx().renderCamera, aspect);
    lineRenderer_->flush();
}

// ---------------------------------------------------------------------------
void EditorLayer::setupDockSpace()
{
    const ImGuiID dockspaceId = ::ImGui::DockSpaceOverViewport(0, ::ImGui::GetMainViewport());

    // Only build the default layout once, and only if imgui.ini did not restore
    // one. A saved layout that misses a panel (added since it was saved) is
    // replaced too, or that panel would float over the others.
    if (dockLayoutChecked_)
        return;
    dockLayoutChecked_ = true;

    const ImGuiDockNode *node = ::ImGui::DockBuilderGetNode(dockspaceId);
    if (node != nullptr && node->IsSplitNode() && std::ranges::all_of(PANEL_NAMES, hasSavedSettings))
        return;

    const ImGuiViewport *main = ::ImGui::GetMainViewport();
    ::ImGui::DockBuilderRemoveNode(dockspaceId);
    ::ImGui::DockBuilderAddNode(dockspaceId, ImGuiDockNodeFlags_DockSpace);
    ::ImGui::DockBuilderSetNodeSize(dockspaceId, main->WorkSize);

    ImGuiID viewportId = dockspaceId;
    const ImGuiID inspectorId =
        ::ImGui::DockBuilderSplitNode(viewportId, ImGuiDir_Right, INSPECTOR_WIDTH_RATIO, nullptr, &viewportId);
    const ImGuiID hierarchyId =
        ::ImGui::DockBuilderSplitNode(viewportId, ImGuiDir_Left, HIERARCHY_WIDTH_RATIO, nullptr, &viewportId);
    ::ImGui::DockBuilderDockWindow(ViewportPanel::WINDOW_NAME, viewportId);
    ::ImGui::DockBuilderDockWindow(HierarchyPanel::WINDOW_NAME, hierarchyId);
    ::ImGui::DockBuilderDockWindow(InspectorPanel::WINDOW_NAME, inspectorId);
    ::ImGui::DockBuilderFinish(dockspaceId);
}
