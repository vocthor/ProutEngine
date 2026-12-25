#include "editor/playMode.hpp"

#include <algorithm>
#include <utility>

#include <imgui.h>

#include "input/inputManager.hpp"
#include "utils/log.hpp"

namespace
{
    enum class Icon
    {
        Play,
        Pause,
        Stop,
    };

    constexpr int BUTTON_COUNT = 2;
    constexpr float ICON_RATIO = 0.25f; // half-size of the icon, relative to the button size

    // A square button the height of the menu bar, with `icon` drawn on it.
    // `active` draws it pressed: it shows the current state.
    bool iconButton(const char *id, Icon icon, bool enabled, bool active, const char *tooltip)
    {
        const float size = ::ImGui::GetFrameHeight();

        ::ImGui::BeginDisabled(!enabled);
        if (active)
            ::ImGui::PushStyleColor(ImGuiCol_Button, ::ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
        const bool clicked = ::ImGui::Button(id, ImVec2(size, size));
        if (active)
            ::ImGui::PopStyleColor();
        ::ImGui::SetItemTooltip("%s", tooltip);

        // Drawn before EndDisabled: the text color then has the disabled alpha.
        const ImVec2 min = ::ImGui::GetItemRectMin();
        const ImVec2 max = ::ImGui::GetItemRectMax();
        const ImVec2 c((min.x + max.x) * 0.5f, (min.y + max.y) * 0.5f);
        const float r = size * ICON_RATIO;
        const ImU32 color = ::ImGui::GetColorU32(ImGuiCol_Text);
        ImDrawList *drawList = ::ImGui::GetWindowDrawList();
        switch (icon)
        {
        case Icon::Play:
            drawList->AddTriangleFilled(ImVec2(c.x - r * 0.8f, c.y - r), ImVec2(c.x - r * 0.8f, c.y + r),
                                        ImVec2(c.x + r, c.y), color);
            break;
        case Icon::Pause:
        {
            const float barWidth = r * 0.7f;
            drawList->AddRectFilled(ImVec2(c.x - r, c.y - r), ImVec2(c.x - r + barWidth, c.y + r), color);
            drawList->AddRectFilled(ImVec2(c.x + r - barWidth, c.y - r), ImVec2(c.x + r, c.y + r), color);
            break;
        }
        case Icon::Stop:
            drawList->AddRectFilled(ImVec2(c.x - r, c.y - r), ImVec2(c.x + r, c.y + r), color);
            break;
        }
        ::ImGui::EndDisabled();

        return clicked;
    }
} // namespace

PlayModeController::PlayModeController(EngineContext &ctx) : ctx_{ctx}
{
}

// ---------------------------------------------------------------------------
void PlayModeController::drawToolbar()
{
    // Centered in the bar, but never over what is already drawn on its left.
    const float size = ::ImGui::GetFrameHeight();
    const float width = BUTTON_COUNT * size + (BUTTON_COUNT - 1) * ::ImGui::GetStyle().ItemSpacing.x;
    ::ImGui::SetCursorPosX(std::max(::ImGui::GetCursorPosX(), (::ImGui::GetWindowWidth() - width) * 0.5f));

    const State state = ctx_.simulationState;
    const bool editing = state == State::Editing;
    // const bool paused = state == State::Paused;

    if (iconButton("##play", Icon::Play, true, state == State::Playing, /*paused ? "Resume" :*/ "Play"))
        /*paused ? resume() :*/ play();
    // if (iconButton("##pause", Icon::Pause, !editing, paused, paused ? "Resume" : "Pause"))
    //     paused ? resume() : pause();
    if (iconButton("##stop", Icon::Stop, !editing, false, "Stop: restores the scene as it was at Play"))
        stop();
}

// ---------------------------------------------------------------------------
void PlayModeController::play()
{
    if (ctx_.simulationState != State::Editing)
        return;
    snapshot_ = ctx_.scene;
    ctx_.simulationState = State::Playing;
    ctx_.inputManager.gameInputState().releaseAll();
    Log::info("Play");
}

// void PlayModeController::pause()
// {
//     if (ctx_.simulationState == State::Playing)
//         ctx_.simulationState = State::Paused;
// }

// void PlayModeController::resume()
// {
//     if (ctx_.simulationState == State::Paused)
//         ctx_.simulationState = State::Playing;
// }

void PlayModeController::stop()
{
    if (ctx_.simulationState == State::Editing)
        return;
    // Assigned, not replaced: the scene keeps its address, which the renderer
    // and the engine context hold.
    if (snapshot_)
        ctx_.scene = std::move(*snapshot_);
    snapshot_.reset();
    ctx_.simulationState = State::Editing;
    ctx_.inputManager.gameInputState().releaseAll();
    Log::info("Stop: scene restored");
}
