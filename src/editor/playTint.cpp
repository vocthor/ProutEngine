#include "editor/playTint.hpp"

#include <cmath>
#include <cstddef>

namespace
{
    constexpr float STRENGTH = 0.15f; // 0: original color, 1: PlayTint::COLOR

    // Keeps the opacity of `color`.
    ImVec4 tinted(const ImVec4 &color)
    {
        return {std::lerp(color.x, PlayTint::COLOR.x, STRENGTH), std::lerp(color.y, PlayTint::COLOR.y, STRENGTH),
                std::lerp(color.z, PlayTint::COLOR.z, STRENGTH), color.w};
    }
} // namespace

PlayTint::PlayTint()
{
    const ImGuiStyle &style = ::ImGui::GetStyle();
    for (std::size_t i = 0; i < TINTED_COLORS.size(); ++i)
        originalColors_[i] = style.Colors[TINTED_COLORS[i]];
}

void PlayTint::apply(bool playing)
{
    if (playing == applied_)
        return;
    applied_ = playing;

    ImGuiStyle &style = ::ImGui::GetStyle();
    for (std::size_t i = 0; i < TINTED_COLORS.size(); ++i)
        style.Colors[TINTED_COLORS[i]] = playing ? tinted(originalColors_[i]) : originalColors_[i];
}
