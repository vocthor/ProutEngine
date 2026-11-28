#include "editor/panels/inspectorPanel.hpp"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstddef>
#include <filesystem>
#include <format>
#include <iterator>
#include <optional>
#include <string>
#include <utility>

#include <imgui.h>
#include <imgui_stdlib.h>

#include "modelManager.hpp"
#include "scene/entity.hpp"
#include "scene/light.hpp"
#include "scene/scene.hpp"

namespace
{
    // Indexed by LightType's underlying value (DIRECTIONAL = 0, POINT = 1, SPOT = 2).
    constexpr const char *LIGHT_TYPE_NAMES[] = {"DIRECTIONAL", "POINT", "SPOT"};
    constexpr int LIGHT_TYPE_COUNT = static_cast<int>(std::size(LIGHT_TYPE_NAMES));

    // New entities and lights are placed this far in front of the camera.
    constexpr float SPAWN_DISTANCE = 3.0f;

    constexpr ImVec4 ERROR_COLOR{1.0f, 0.4f, 0.4f, 1.0f};

    const char *lightTypeName(LightType type)
    {
        const int index = static_cast<int>(type);
        return (index >= 0 && index < LIGHT_TYPE_COUNT) ? LIGHT_TYPE_NAMES[index] : "?";
    }

    // Keeps a direction vector normalized while it is being edited (no-op if ~zero).
    void normalizeInPlace(glm::vec3 &v)
    {
        const float len2 = glm::dot(v, v);
        if (len2 > 0.0001f)
            v /= std::sqrt(len2);
    }

    // Returns `base`, or `base_N` with the first N no entity uses yet.
    std::string uniqueEntityName(const Scene &scene, const std::string &base)
    {
        auto taken = [&](const std::string &name)
        { return std::ranges::any_of(scene.entities, [&](const Entity &e) { return e.name == name; }); };

        if (!taken(base))
            return base;
        for (int i = 1;; ++i)
        {
            std::string candidate = std::format("{}_{}", base, i);
            if (!taken(candidate))
                return candidate;
        }
    }
} // namespace

void InspectorPanel::draw(Scene &scene, ModelManager &models)
{
    ::ImGui::Begin("Inspector");

    ::ImGui::Text("FPS: %.1f", ::ImGui::GetIO().Framerate);
    ::ImGui::Separator();

    drawSceneSection(scene);
    drawEntitiesSection(scene, models);
    drawLightsSection(scene);

    ::ImGui::End();
}

// ---------------------------------------------------------------------------
void InspectorPanel::drawSceneSection(Scene &scene)
{
    if (!::ImGui::CollapsingHeader("Scene", ::ImGuiTreeNodeFlags_DefaultOpen))
        return;

    ::ImGui::ColorEdit3("Ambient", &scene.ambientColor.x);

    ::ImGui::SeparatorText("Camera");
    ::ImGui::DragFloat3("Cam Position", &scene.camera.position.x, 0.05f);
    ::ImGui::DragFloat3("Cam Direction", &scene.camera.direction.x, 0.01f, -1.0f, 1.0f);
    normalizeInPlace(scene.camera.direction);
    ::ImGui::DragFloat("Cam Sensitivity", &scene.camera.sensitivity, 0.001f, 0.001f, 1.0f, "%.3f");
}

// ---------------------------------------------------------------------------
void InspectorPanel::drawEntitiesSection(Scene &scene, ModelManager &models)
{
    if (!::ImGui::CollapsingHeader("Entities", ::ImGuiTreeNodeFlags_DefaultOpen))
        return;

    // Structural changes are applied at the end of the section: adding or erasing
    // while an `Entity &` is in use would leave that reference dangling.
    std::optional<Entity> toAdd;
    int toDelete = -1;

    const glm::vec3 spawnPosition = scene.camera.position + scene.camera.direction * SPAWN_DISTANCE;

    // --- Add -------------------------------------------------------------------
    if (::ImGui::Button("Add Cube"))
    {
        Entity cube{.name = uniqueEntityName(scene, "Cube"), .model = models.load(BUILTIN_CUBE)};
        cube.transform.position = spawnPosition;
        toAdd = std::move(cube);
    }

    const float addModelWidth = ::ImGui::CalcTextSize("Add Model").x + ::ImGui::GetStyle().FramePadding.x * 2.0f;
    ::ImGui::SetNextItemWidth(-(addModelWidth + ::ImGui::GetStyle().ItemSpacing.x));
    const bool submitted = ::ImGui::InputTextWithHint("##modelPath", "path/to/model.obj", &modelPathInput_,
                                                      ImGuiInputTextFlags_EnterReturnsTrue);
    ::ImGui::SameLine();
    if ((::ImGui::Button("Add Model") || submitted) && !modelPathInput_.empty())
    {
        const ModelHandle handle = models.load(modelPathInput_);
        if (handle == ModelHandle::Invalid)
        {
            addModelError_ = std::format("Cannot load '{}', see the log for details.", modelPathInput_);
        }
        else
        {
            const std::string stem = std::filesystem::path(modelPathInput_).stem().string();
            Entity entity{.name = uniqueEntityName(scene, stem.empty() ? "Model" : stem), .model = handle};
            entity.transform.position = spawnPosition;
            toAdd = std::move(entity);
            addModelError_.clear();
        }
    }
    if (!addModelError_.empty())
        ::ImGui::TextColored(ERROR_COLOR, "%s", addModelError_.c_str());

    // --- List ------------------------------------------------------------------
    ::ImGui::Text("Count: %d", static_cast<int>(scene.entities.size()));

    if (!scene.entities.empty())
    {
        selectedEntity_ = std::clamp(selectedEntity_, 0, static_cast<int>(scene.entities.size()) - 1);

        if (::ImGui::BeginListBox("Entity List", ImVec2(-FLT_MIN, 160.0f)))
        {
            for (int i = 0; i < static_cast<int>(scene.entities.size()); ++i)
            {
                // Names are not unique: the index keeps each row's ImGui ID unique.
                ::ImGui::PushID(i);
                const std::string &name = scene.entities[static_cast<std::size_t>(i)].name;
                const bool isSelected = (selectedEntity_ == i);
                if (::ImGui::Selectable(name.empty() ? "<unnamed>" : name.c_str(), isSelected))
                    selectedEntity_ = i;
                if (isSelected)
                    ::ImGui::SetItemDefaultFocus();
                ::ImGui::PopID();
            }
            ::ImGui::EndListBox();
        }

        // --- Selected entity ---------------------------------------------------
        Entity &entity = scene.entities[static_cast<std::size_t>(selectedEntity_)];
        ::ImGui::SeparatorText("Selected Entity");

        ::ImGui::InputText("Name", &entity.name);
        ::ImGui::Text("Model: %s",
                      entity.model != ModelHandle::Invalid ? models.source(entity.model).c_str() : "<none>");

        ::ImGui::DragFloat3("Position", &entity.transform.position.x, 0.05f);
        ::ImGui::DragFloat3("Rotation", &entity.transform.rotation.x, 0.5f);
        ::ImGui::DragFloat3("Scale", &entity.transform.scale.x, 0.01f, 0.001f, 100.0f);

        if (::ImGui::Button("Reset Transform"))
            entity.transform = Transform{};

        if (::ImGui::Button("Duplicate"))
        {
            Entity copy = entity;
            copy.name = uniqueEntityName(scene, entity.name);
            toAdd = std::move(copy);
        }
        ::ImGui::SameLine();
        if (::ImGui::Button("Delete"))
            toDelete = selectedEntity_;
    }

    // --- Apply structural changes ----------------------------------------------
    if (toDelete >= 0)
        scene.entities.erase(scene.entities.begin() + toDelete); // selection is clamped next frame
    if (toAdd)
    {
        scene.entities.push_back(std::move(*toAdd));
        selectedEntity_ = static_cast<int>(scene.entities.size()) - 1; // select the new entity
    }
}

// ---------------------------------------------------------------------------
void InspectorPanel::drawLightsSection(Scene &scene)
{
    if (!::ImGui::CollapsingHeader("Lights", ::ImGuiTreeNodeFlags_DefaultOpen))
        return;

    // Same as entities: structural changes are applied at the end of the section.
    std::optional<Light> toAdd;
    int toDelete = -1;

    // --- Add -------------------------------------------------------------------
    ::ImGui::SetNextItemWidth(150.0f);
    ::ImGui::Combo("##newLightType", &newLightTypeIndex_, LIGHT_TYPE_NAMES, LIGHT_TYPE_COUNT);
    ::ImGui::SameLine();
    ::ImGui::BeginDisabled(scene.lights.size() >= static_cast<std::size_t>(MAX_LIGHTS));
    if (::ImGui::Button("Add Light"))
    {
        toAdd = Light{
            .type = static_cast<LightType>(newLightTypeIndex_),
            .position = scene.camera.position + scene.camera.direction * SPAWN_DISTANCE,
            .direction = scene.camera.direction,
        };
    }
    ::ImGui::EndDisabled();

    // --- List ------------------------------------------------------------------
    ::ImGui::Text("Count: %d / %d", static_cast<int>(scene.lights.size()), MAX_LIGHTS);
    for (int i = 0; i < static_cast<int>(scene.lights.size()); ++i)
    {
        Light &light = scene.lights[static_cast<std::size_t>(i)];
        ::ImGui::PushID(i);

        // "###light": the ID ignores the visible label, so the node stays open
        // when the light's type (and thus its label) changes.
        const std::string header = std::format("Light {} ({})###light", i, lightTypeName(light.type));
        if (::ImGui::TreeNode(header.c_str()))
        {
            int typeIndex = static_cast<int>(light.type);
            if (::ImGui::Combo("Type", &typeIndex, LIGHT_TYPE_NAMES, LIGHT_TYPE_COUNT))
                light.type = static_cast<LightType>(typeIndex);

            ::ImGui::Checkbox("Follow camera", &light.followCamera);

            ::ImGui::ColorEdit3("Color", &light.color.x);
            ::ImGui::DragFloat("Intensity", &light.intensity, 0.01f, 0.0f, 50.0f);

            // Overwritten every frame when the light follows the camera.
            ::ImGui::BeginDisabled(light.followCamera);
            if (light.type != LightType::DIRECTIONAL)
                ::ImGui::DragFloat3("Position", &light.position.x, 0.05f);
            if (light.type != LightType::POINT)
            {
                ::ImGui::DragFloat3("Direction", &light.direction.x, 0.01f, -1.0f, 1.0f);
                normalizeInPlace(light.direction);
            }
            ::ImGui::EndDisabled();

            if (light.type != LightType::DIRECTIONAL)
            {
                ::ImGui::DragFloat("Constant", &light.constant, 0.001f, 0.0f, 2.0f, "%.3f");
                ::ImGui::DragFloat("Linear", &light.linear, 0.001f, 0.0f, 2.0f, "%.3f");
                ::ImGui::DragFloat("Quadratic", &light.quadratic, 0.001f, 0.0f, 2.0f, "%.3f");
            }

            if (light.type == LightType::SPOT)
            {
                ::ImGui::DragFloat("CutOff", &light.cutOff, 0.1f, 0.0f, 90.0f, "%.1f deg");
                ::ImGui::DragFloat("OuterCutOff", &light.outerCutOff, 0.1f, 0.0f, 90.0f, "%.1f deg");
                if (light.outerCutOff < light.cutOff)
                    light.outerCutOff = light.cutOff;
            }

            if (::ImGui::Button("Delete"))
                toDelete = i;

            ::ImGui::TreePop();
        }

        ::ImGui::PopID();
    }

    // --- Apply structural changes ----------------------------------------------
    if (toDelete >= 0)
        scene.lights.erase(scene.lights.begin() + toDelete);
    if (toAdd)
        scene.lights.push_back(*toAdd);
}
