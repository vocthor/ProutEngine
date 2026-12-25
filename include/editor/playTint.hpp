#pragma once

#include <array>

#include <imgui.h>

// ---------------------------------------------------------------------------
// PlayTint — tints the editor UI while the game plays, as a reminder that
// changes made then are lost at Stop.
//
// Only the backgrounds, title bars and tabs are tinted: texts and widgets keep
// their colors. The viewport draws its own border, with COLOR.
// ---------------------------------------------------------------------------
class PlayTint
{
public:
    static constexpr ImVec4 COLOR{1.0f, 0.55f, 0.0f, 1.0f};

    // Saves the current style's colors, to restore them after Play: call once the
    // ImGui style is set.
    PlayTint();

    // Changes the global ImGui style: call it between frames, before beginFrame.
    // ImGui draws the tabs of floating windows docked together as soon as the
    // frame begins, and a frame must not mix both sets of colors.
    void apply(bool playing);

private:
    static constexpr std::array TINTED_COLORS = {
        ImGuiCol_WindowBg,         ImGuiCol_PopupBg,     ImGuiCol_MenuBarBg,
        ImGuiCol_DockingEmptyBg,   ImGuiCol_TitleBg,     ImGuiCol_TitleBgActive,
        ImGuiCol_TitleBgCollapsed, ImGuiCol_Tab,         ImGuiCol_TabSelected,
        ImGuiCol_TabDimmed,        ImGuiCol_TabDimmedSelected,
    };

    std::array<ImVec4, TINTED_COLORS.size()> originalColors_;
    bool applied_ = false;
};
