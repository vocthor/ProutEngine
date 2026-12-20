#include "editor/panels/hierarchyPanel.hpp"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <format>
#include <string>
#include <utility>

#include <imgui.h>
#include <imgui_stdlib.h>

#include "editor/sceneEditing.hpp"
#include "editor/selection.hpp"
#include "modelManager.hpp"
#include "scene/scene.hpp"

using SceneEditing::LIGHT_TYPE_COUNT;
using SceneEditing::LIGHT_TYPE_NAMES;

namespace
{
    constexpr const char *ADD_MENU_POPUP = "##addMenu";
    constexpr const char *ADD_MODEL_POPUP = "Add Model";

    constexpr float POPUP_PATH_WIDTH = 450.0f;
    constexpr ImVec4 ERROR_COLOR{1.0f, 0.4f, 0.4f, 1.0f};

    // New entities and lights are placed this far in front of the view camera.
    constexpr float SPAWN_DISTANCE = 3.0f;

    glm::vec3 spawnPosition(const Camera &viewCamera)
    {
        return viewCamera.position + viewCamera.direction * SPAWN_DISTANCE;
    }

    // Adds `entity` in front of the view camera and selects it.
    void addEntity(Scene &scene, Selection &selection, const Camera &viewCamera, Entity entity)
    {
        entity.transform.position = spawnPosition(viewCamera);
        selection = {.kind = Selection::Kind::Entity, .entity = scene.addEntity(std::move(entity))};
    }

    // One row of the list: shows `label` as is, and selects `target` when clicked.
    void drawRow(const char *label, Selection &selection, const Selection &target)
    {
        // The row's ID comes from its target: labels are neither unique nor free of "##".
        // The 64-bit EntityId does not fit in an int: its bytes are hashed instead.
        const auto entityId = static_cast<std::uint64_t>(target.entity);
        const char *entityIdBytes = reinterpret_cast<const char *>(&entityId);
        ::ImGui::PushID(static_cast<int>(target.kind));
        ::ImGui::PushID(static_cast<int>(target.index));
        ::ImGui::PushID(entityIdBytes, entityIdBytes + sizeof(entityId));

        ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen |
                                   ImGuiTreeNodeFlags_SpanAvailWidth;
        if (selection == target)
            flags |= ImGuiTreeNodeFlags_Selected;
        ::ImGui::TreeNodeEx("##row", flags, "%s", label);
        if (::ImGui::IsItemClicked())
            selection = target;

        ::ImGui::PopID();
        ::ImGui::PopID();
        ::ImGui::PopID();
    }
} // namespace

void HierarchyPanel::draw(Scene &scene, ModelManager &models, Selection &selection, const Camera &viewCamera)
{
    ::ImGui::Begin(WINDOW_NAME);

    drawAddMenu(scene, models, selection, viewCamera);
    drawAddModelPopup(scene, models, selection, viewCamera);
    ::ImGui::Separator();
    drawObjectList(scene, selection);

    // Clicking the empty space of the window clears the selection.
    if (::ImGui::IsWindowHovered() && ::ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !::ImGui::IsAnyItemHovered())
        selection = {};

    ::ImGui::End();
}

// ---------------------------------------------------------------------------
void HierarchyPanel::drawAddMenu(Scene &scene, ModelManager &models, Selection &selection, const Camera &viewCamera)
{
    if (::ImGui::Button("Add"))
        ::ImGui::OpenPopup(ADD_MENU_POPUP);

    bool openAddModelPopup = false;
    if (::ImGui::BeginPopup(ADD_MENU_POPUP))
    {
        if (::ImGui::MenuItem("Cube"))
            addEntity(scene, selection, viewCamera,
                      Entity{.name = SceneEditing::uniqueEntityName(scene, "Cube"), .model = models.load(BUILTIN_CUBE)});
        if (::ImGui::MenuItem("Model..."))
            openAddModelPopup = true;

        ::ImGui::Separator();
        const bool lightsFull = scene.lights.size() >= static_cast<std::size_t>(MAX_LIGHTS);
        for (int i = 0; i < LIGHT_TYPE_COUNT; ++i)
        {
            const std::string label = std::format("{} Light", LIGHT_TYPE_NAMES[i]);
            if (::ImGui::MenuItem(label.c_str(), nullptr, false, !lightsFull))
            {
                scene.lights.push_back(Light{
                    .type = static_cast<LightType>(i),
                    .position = spawnPosition(viewCamera),
                    .direction = viewCamera.direction,
                });
                selection = {Selection::Kind::Light, scene.lights.size() - 1};
            }
        }
        if (lightsFull)
            ::ImGui::TextDisabled("Light limit reached (%d)", MAX_LIGHTS);

        ::ImGui::EndPopup();
    }

    // OpenPopup must be called from the same ID stack as BeginPopupModal, which
    // is not the case inside the menu popup.
    if (openAddModelPopup)
    {
        addModelError_.clear();
        ::ImGui::OpenPopup(ADD_MODEL_POPUP);
    }
}

void HierarchyPanel::drawAddModelPopup(Scene &scene, ModelManager &models, Selection &selection,
                                       const Camera &viewCamera)
{
    ::ImGui::SetNextWindowPos(::ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    if (!::ImGui::BeginPopupModal(ADD_MODEL_POPUP, nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        return;

    ::ImGui::TextUnformatted("Model file:");
    if (::ImGui::IsWindowAppearing())
        ::ImGui::SetKeyboardFocusHere();
    ::ImGui::SetNextItemWidth(POPUP_PATH_WIDTH);
    const bool submitted = ::ImGui::InputTextWithHint("##modelPath", "path/to/model.obj", &modelPathInput_,
                                                      ImGuiInputTextFlags_EnterReturnsTrue);

    if (!addModelError_.empty())
        ::ImGui::TextColored(ERROR_COLOR, "%s", addModelError_.c_str());

    if (::ImGui::Button("Add") || submitted)
    {
        if (modelPathInput_.empty())
        {
            addModelError_ = "The path is empty.";
        }
        else if (const ModelHandle handle = models.load(modelPathInput_); handle == ModelHandle::Invalid)
        {
            addModelError_ = std::format("Cannot load '{}', see the log for details.", modelPathInput_);
        }
        else
        {
            const std::string stem = std::filesystem::path(modelPathInput_).stem().string();
            addEntity(scene, selection, viewCamera,
                      Entity{.name = SceneEditing::uniqueEntityName(scene, stem.empty() ? "Model" : stem),
                             .model = handle});
            ::ImGui::CloseCurrentPopup();
        }
    }
    ::ImGui::SameLine();
    if (::ImGui::Button("Cancel"))
        ::ImGui::CloseCurrentPopup();

    ::ImGui::EndPopup();
}

// ---------------------------------------------------------------------------
void HierarchyPanel::drawObjectList(const Scene &scene, Selection &selection)
{
    using Kind = Selection::Kind;

    drawRow("Scene", selection, {Kind::Scene});
    drawRow("Game Camera", selection, {Kind::Camera});

    // "###": the ID ignores the count, so the node stays open when it changes.
    constexpr ImGuiTreeNodeFlags GROUP_FLAGS = ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_SpanAvailWidth;

    const std::string entitiesLabel = std::format("Entities ({})###entities", std::ranges::size(scene.getEntities()));
    if (::ImGui::TreeNodeEx(entitiesLabel.c_str(), GROUP_FLAGS))
    {
        for (const Entity &entity : scene.getEntities())
            drawRow(entity.name.empty() ? "<unnamed>" : entity.name.c_str(), selection,
                    {.kind = Kind::Entity, .entity = entity.id});
        ::ImGui::TreePop();
    }

    const std::string lightsLabel = std::format("Lights ({} / {})###lights", scene.lights.size(), MAX_LIGHTS);
    if (::ImGui::TreeNodeEx(lightsLabel.c_str(), GROUP_FLAGS))
    {
        for (std::size_t i = 0; i < scene.lights.size(); ++i)
        {
            const std::string label =
                std::format("{} Light {}", SceneEditing::lightTypeName(scene.lights[i].type), i);
            drawRow(label.c_str(), selection, {Kind::Light, i});
        }
        ::ImGui::TreePop();
    }
}
