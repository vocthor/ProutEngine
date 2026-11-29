#include "editor/panels/inspectorPanel.hpp"

#include <cfloat>
#include <cmath>
#include <cstddef>
#include <utility>

#include <imgui.h>
#include <imgui_stdlib.h>

#include "editor/cameraFocus.hpp"
#include "editor/sceneEditing.hpp"
#include "editor/selection.hpp"
#include "modelManager.hpp"
#include "scene/entity.hpp"
#include "scene/light.hpp"
#include "scene/scene.hpp"

using SceneEditing::LIGHT_TYPE_COUNT;
using SceneEditing::LIGHT_TYPE_NAMES;

namespace
{
    // Structural change requested while editing an entity or a light. Applied once
    // the object is no longer referenced, since it can move or be destroyed.
    enum class Action
    {
        None,
        Duplicate,
        Delete,
    };

    // Keeps a direction vector normalized while it is being edited (no-op if ~zero).
    void normalizeInPlace(glm::vec3 &v)
    {
        const float len2 = glm::dot(v, v);
        if (len2 > 0.0001f)
            v /= std::sqrt(len2);
    }

    Action drawDuplicateDeleteButtons(bool canDuplicate)
    {
        Action action = Action::None;
        ::ImGui::Separator();
        ::ImGui::BeginDisabled(!canDuplicate);
        if (::ImGui::Button("Duplicate"))
            action = Action::Duplicate;
        ::ImGui::EndDisabled();
        ::ImGui::SameLine();
        if (::ImGui::Button("Delete"))
            action = Action::Delete;
        return action;
    }

    // --- Property editors ------------------------------------------------------
    void drawSceneSettings(Scene &scene)
    {
        ::ImGui::SeparatorText("Scene");
        ::ImGui::ColorEdit3("Ambient", &scene.ambientColor.x);
    }

    // `camera` is the game's; `editorCamera` the one the viewport shows.
    void drawGameCamera(Camera &camera, Camera &editorCamera)
    {
        ::ImGui::SeparatorText("Game Camera");
        ::ImGui::DragFloat3("Position", &camera.position.x, 0.05f);
        ::ImGui::DragFloat3("Direction", &camera.direction.x, 0.01f, -1.0f, 1.0f);

        ::ImGui::SeparatorText("Projection");
        ::ImGui::DragFloat("FOV", &camera.fovDeg, 0.1f, Camera::MIN_FOV_DEG, Camera::MAX_FOV_DEG, "%.1f deg");
        // Each plane is bounded by the other, so near never passes far.
        ::ImGui::DragFloat("Near", &camera.nearPlane, 0.01f, Camera::MIN_NEAR_PLANE,
                           camera.farPlane - Camera::MIN_DEPTH_RANGE, "%.3f");
        ::ImGui::DragFloat("Far", &camera.farPlane, 0.5f, camera.nearPlane + Camera::MIN_DEPTH_RANGE, FLT_MAX,
                           "%.2f");
        // Also covers CTRL+Click input, which the drag limits above do not clamp.
        camera.sanitize();

        ::ImGui::Separator();
        if (::ImGui::Button("Align with view"))
        {
            camera.position = editorCamera.position;
            camera.direction = editorCamera.direction;
        }
        ::ImGui::SetItemTooltip("Moves the game camera to the current view. Its projection is kept.");
        ::ImGui::SameLine();
        if (::ImGui::Button("View from camera"))
            editorCamera = camera;
        ::ImGui::SetItemTooltip("Moves the view to the game camera, projection included.");
    }

    Action drawEntity(Entity &entity, const ModelManager &models)
    {
        ::ImGui::SeparatorText("Entity");
        ::ImGui::InputText("Name", &entity.name);
        ::ImGui::Text("Model: %s",
                      entity.model != ModelHandle::Invalid ? models.source(entity.model).c_str() : "<none>");

        ::ImGui::SeparatorText("Transform");
        ::ImGui::DragFloat3("Position", &entity.transform.position.x, 0.05f);
        ::ImGui::DragFloat3("Rotation", &entity.transform.rotation.x, 0.5f);
        ::ImGui::DragFloat3("Scale", &entity.transform.scale.x, 0.01f, 0.001f, 100.0f);
        if (::ImGui::Button("Reset Transform"))
            entity.transform = Transform{};

        return drawDuplicateDeleteButtons(true);
    }

    Action drawLight(Light &light, bool canDuplicate)
    {
        ::ImGui::SeparatorText("Light");

        int typeIndex = static_cast<int>(light.type);
        if (::ImGui::Combo("Type", &typeIndex, LIGHT_TYPE_NAMES, LIGHT_TYPE_COUNT))
            light.type = static_cast<LightType>(typeIndex);

        ::ImGui::Checkbox("Follow camera", &light.followCamera);

        ::ImGui::ColorEdit3("Color", &light.color.x);
        ::ImGui::DragFloat("Intensity", &light.intensity, 0.01f, 0.0f, 50.0f);

        // Overwritten every frame when the light follows the camera.
        ::ImGui::BeginDisabled(light.followCamera);
        ::ImGui::DragFloat3("Position", &light.position.x, 0.05f);
        if (light.type == LightType::DIRECTIONAL)
            ::ImGui::SetItemTooltip("Only places the light's icon in the editor: "
                                    "a directional light lights the whole scene.");
        if (light.type != LightType::POINT)
        {
            ::ImGui::DragFloat3("Direction", &light.direction.x, 0.01f, -1.0f, 1.0f);
            normalizeInPlace(light.direction);
        }
        ::ImGui::EndDisabled();

        if (light.type != LightType::DIRECTIONAL)
        {
            ::ImGui::SeparatorText("Attenuation");
            ::ImGui::DragFloat("Constant", &light.constant, 0.001f, 0.0f, 2.0f, "%.3f");
            ::ImGui::DragFloat("Linear", &light.linear, 0.001f, 0.0f, 2.0f, "%.3f");
            ::ImGui::DragFloat("Quadratic", &light.quadratic, 0.001f, 0.0f, 2.0f, "%.3f");
        }

        if (light.type == LightType::SPOT)
        {
            ::ImGui::SeparatorText("Cone");
            ::ImGui::DragFloat("CutOff", &light.cutOff, 0.1f, 0.0f, 90.0f, "%.1f deg");
            ::ImGui::DragFloat("OuterCutOff", &light.outerCutOff, 0.1f, 0.0f, 90.0f, "%.1f deg");
            if (light.outerCutOff < light.cutOff)
                light.outerCutOff = light.cutOff;
        }

        return drawDuplicateDeleteButtons(canDuplicate);
    }

    // --- Structural changes ------------------------------------------------------
    // The copy is added at the end of the list and selected; a deleted object
    // leaves nothing selected.
    void applyEntityAction(Scene &scene, Selection &selection, Action action)
    {
        if (action == Action::Duplicate)
        {
            Entity copy = scene.entities[selection.index];
            copy.name = SceneEditing::uniqueEntityName(scene, copy.name);
            scene.entities.push_back(std::move(copy));
            selection.index = scene.entities.size() - 1;
        }
        else if (action == Action::Delete)
        {
            scene.entities.erase(scene.entities.begin() + static_cast<std::ptrdiff_t>(selection.index));
            selection = {};
        }
    }

    void applyLightAction(Scene &scene, Selection &selection, Action action)
    {
        if (action == Action::Duplicate)
        {
            const Light copy = scene.lights[selection.index];
            scene.lights.push_back(copy);
            selection.index = scene.lights.size() - 1;
        }
        else if (action == Action::Delete)
        {
            scene.lights.erase(scene.lights.begin() + static_cast<std::ptrdiff_t>(selection.index));
            selection = {};
        }
    }
} // namespace

void InspectorPanel::draw(Scene &scene, ModelManager &models, Selection &selection, Camera &editorCamera)
{
    using Kind = Selection::Kind;

    ::ImGui::Begin(WINDOW_NAME);

    // An index left out of range by a removal elsewhere selects nothing.
    if ((selection.kind == Kind::Entity && selection.index >= scene.entities.size()) ||
        (selection.kind == Kind::Light && selection.index >= scene.lights.size()))
        selection = {};

    // Objects placed in the scene: the view can be moved onto them.
    if (selection.kind == Kind::Entity || selection.kind == Kind::Light || selection.kind == Kind::Camera)
    {
        if (::ImGui::Button("Focus"))
            CameraFocus::focus(editorCamera, scene, models, selection);
        ::ImGui::SetItemTooltip("Moves the view onto this object, keeping the view direction.");
    }

    switch (selection.kind)
    {
    case Kind::None:
        ::ImGui::TextDisabled("Select an object in the Hierarchy.");
        break;
    case Kind::Scene:
        drawSceneSettings(scene);
        break;
    case Kind::Camera:
        drawGameCamera(scene.camera, editorCamera);
        break;
    case Kind::Entity:
    {
        const Action action = drawEntity(scene.entities[selection.index], models);
        applyEntityAction(scene, selection, action);
        break;
    }
    case Kind::Light:
    {
        const bool canDuplicate = scene.lights.size() < static_cast<std::size_t>(MAX_LIGHTS);
        const Action action = drawLight(scene.lights[selection.index], canDuplicate);
        applyLightAction(scene, selection, action);
        break;
    }
    }

    ::ImGui::End();
}
