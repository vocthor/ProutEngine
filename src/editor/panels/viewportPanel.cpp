#include "editor/panels/viewportPanel.hpp"

#include <algorithm>
#include <format>
#include <string>

#include <imgui.h>

#include "editor/playTint.hpp"
#include "editor/sceneIcons.hpp"
#include "editor/transformGizmo.hpp"
#include "editor/viewGizmo.hpp"

namespace
{
    // Size of the target until the window reports its own.
    constexpr unsigned int DEFAULT_WIDTH = 1280;
    constexpr unsigned int DEFAULT_HEIGHT = 720;

    // Frame rate overlay, in the image's top-left corner.
    constexpr float OVERLAY_MARGIN = 8.0f;
    constexpr float OVERLAY_PADDING = 4.0f;
    constexpr ImU32 OVERLAY_BACKGROUND = IM_COL32(0, 0, 0, 120);
    constexpr ImU32 OVERLAY_TEXT = IM_COL32(255, 255, 255, 230);

    // Border of the image while the game plays.
    constexpr float PLAY_BORDER_THICKNESS = 3.0f;

    void drawFrameRate(ImVec2 imageMin)
    {
        const std::string text = std::format("{:.1f} FPS", ::ImGui::GetIO().Framerate);
        const ImVec2 textSize = ::ImGui::CalcTextSize(text.c_str());
        const ImVec2 textPos(imageMin.x + OVERLAY_MARGIN + OVERLAY_PADDING, imageMin.y + OVERLAY_MARGIN + OVERLAY_PADDING);

        ImDrawList *drawList = ::ImGui::GetWindowDrawList();
        drawList->AddRectFilled(ImVec2(textPos.x - OVERLAY_PADDING, textPos.y - OVERLAY_PADDING),
                                ImVec2(textPos.x + textSize.x + OVERLAY_PADDING, textPos.y + textSize.y + OVERLAY_PADDING),
                                OVERLAY_BACKGROUND, OVERLAY_PADDING);
        drawList->AddText(textPos, OVERLAY_TEXT, text.c_str());
    }

    // Inside the image, over its edges: the image keeps its size.
    void drawPlayBorder(ImVec2 imageMin, ImVec2 imageMax)
    {
        constexpr float INSET = PLAY_BORDER_THICKNESS * 0.5f; // AddRect centers the line on the rectangle
        ::ImGui::GetWindowDrawList()->AddRect(ImVec2(imageMin.x + INSET, imageMin.y + INSET),
                                              ImVec2(imageMax.x - INSET, imageMax.y - INSET),
                                              ::ImGui::ColorConvertFloat4ToU32(PlayTint::COLOR), 0.0f,
                                              PLAY_BORDER_THICKNESS);
    }
} // namespace

ViewportPanel::ViewportPanel()
    : target_(DEFAULT_WIDTH, DEFAULT_HEIGHT),
      requestedWidth_(DEFAULT_WIDTH),
      requestedHeight_(DEFAULT_HEIGHT)
{
}

void ViewportPanel::applyRequestedSize()
{
    target_.resize(requestedWidth_, requestedHeight_);
}

void ViewportPanel::draw(Camera &viewCamera, Scene &scene, const Selection &selection, bool editorOverlays,
                         bool playing)
{
    ::ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ::ImGui::Begin(WINDOW_NAME, nullptr, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

    const ImVec2 avail = ::ImGui::GetContentRegionAvail();
    requestedWidth_ = static_cast<unsigned int>(std::max(avail.x, 1.0f));
    requestedHeight_ = static_cast<unsigned int>(std::max(avail.y, 1.0f));

    // OpenGL textures are bottom-up: flip V.
    ::ImGui::Image(static_cast<ImTextureID>(target_.colorTexture()),
                   ImVec2(static_cast<float>(target_.width()), static_cast<float>(target_.height())),
                   ImVec2(0.0f, 1.0f), ImVec2(1.0f, 0.0f));
    const ImVec2 imageMin = ::ImGui::GetItemRectMin();
    const ImVec2 imageMax = ::ImGui::GetItemRectMax();

    // Overlays, each drawn over the previous ones. Without the editor ones, the
    // view is the game's: it shows what the player sees, and the view cube
    // would move the game camera.
    if (editorOverlays)
        SceneIcons::draw(scene, viewCamera, imageMin, imageMax);
    const bool transformGizmoOwnsMouse = TransformGizmo::draw(scene, selection, viewCamera, imageMin, imageMax);
    drawFrameRate(imageMin);
    if (playing)
        drawPlayBorder(imageMin, imageMax);

    // Before the button below: the cube only takes a click while no item is active.
    const ViewGizmo::Interaction viewGizmo =
        editorOverlays ? ViewGizmo::draw(viewCamera, imageMin, imageMax) : ViewGizmo::Interaction{};

    // Invisible button over the image: it owns the clicks made on the viewport
    // (the title bar stays free for moving the window), and stays active while
    // the mouse is held, even if it leaves the image during a camera drag.
    // It is left out while the transform gizmo owns the mouse, which only takes a
    // click while no item is hovered; but never during a camera drag, which
    // would end it.
    if (cameraDragging_ || !transformGizmoOwnsMouse)
    {
        ::ImGui::SetCursorScreenPos(imageMin);
        ::ImGui::InvisibleButton("##viewport_input", ImVec2(imageMax.x - imageMin.x, imageMax.y - imageMin.y),
                                 ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);
        cameraDragging_ = ::ImGui::IsItemActive();

        // The view camera gets no input while the cube is used, or hovered
        // (unless a camera drag started elsewhere is passing over it).
        hovered_ = !viewGizmo.active &&
                   (::ImGui::IsItemActive() || (::ImGui::IsItemHovered() && !viewGizmo.hovered));
    }
    else
    {
        cameraDragging_ = false;
        hovered_ = false;
    }

    ::ImGui::End();
    ::ImGui::PopStyleVar();
}
