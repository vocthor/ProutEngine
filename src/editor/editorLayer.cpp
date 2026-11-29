#include "editor/editorLayer.hpp"

#include <algorithm>
#include <array>

#include <glad/glad.h>
#include <imgui.h>
#include <imgui_internal.h> // DockBuilder API

#include "core/timer.hpp"
#include "core/window.hpp"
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
    fileMenu_ = std::make_unique<SceneFileMenu>(ctx().scene, ctx().modelManager, ctx().textureManager,
                                                DEFAULT_SCENE_PATH);

    // The game now draws into the viewport instead of the screen.
    screenTarget_ = ctx().renderTarget;
    ctx().renderTarget = &viewportPanel_.target();
    editorCamera_ = ctx().scene.camera;
    editorCameraController_ = std::make_unique<CameraController>(editorCamera_, ctx().inputManager);
    ctx().renderCamera = &editorCamera_;
    ctx().gameInputEnabled = false;
}

void EditorLayer::onDetach()
{
    ctx().renderCamera = &ctx().scene.camera;
    ctx().renderTarget = screenTarget_;
    ctx().gameInputEnabled = true;
    editorCameraController_.release();
    fileMenu_.reset();
    imgui_.reset();
}

// ---------------------------------------------------------------------------
void EditorLayer::onUpdate()
{
    // Runs after GameLayer::onUpdate and before GameLayer::onRender.
    if (viewportInputEnabled_)
        editorCameraController_->update(ctx().timer.deltaTime());
    else
        editorCameraController_->release();
    viewportPanel_.applyRequestedSize();
}

void EditorLayer::onRender()
{
    // Game has already been rendered into the viewport: draw the UI on the screen.
    screenTarget_->bind();
    ::glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    ::glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

    imgui_->beginFrame();

    // The menu bar must come before the dockspace: it shrinks the main viewport's
    // work area, which DockSpaceOverViewport then fills.
    if (fileMenu_->draw())
        selection_ = {}; // indices into the old scene's lists
    setupDockSpace();

    viewportPanel_.draw(editorCamera_, ctx().scene, selection_);
    hierarchyPanel_.draw(ctx().scene, ctx().modelManager, selection_, editorCamera_);
    inspectorPanel_.draw(ctx().scene, ctx().modelManager, selection_, editorCamera_);

    // The editor camera only gets input while the mouse is over the viewport.
    viewportInputEnabled_ = viewportPanel_.isHovered() && !::ImGui::GetIO().WantTextInput;

    imgui_->endFrame();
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
