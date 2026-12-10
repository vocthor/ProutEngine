#include "editor/sceneIcons.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <numbers>
#include <optional>
#include <vector>

#include <glm/glm.hpp>

#include "editor/selection.hpp"
#include "scene/camera.hpp"
#include "scene/light.hpp"
#include "scene/scene.hpp"

namespace
{
    // --- Look ------------------------------------------------------------------
    constexpr float ICON_RADIUS = 12.0f;      // pixels
    constexpr float BACKDROP_MARGIN = 3.0f;   // dark disc around the icon, in pixels
    constexpr float LINE_THICKNESS = 1.5f;    // arrows and frustum
    constexpr float OUTLINE_THICKNESS = 1.0f; // around the icon shapes
    constexpr float ARROW_HEAD_SIZE = 8.0f;   // pixels

    constexpr ImU32 BACKDROP_COLOR = IM_COL32(20, 20, 20, 170);
    constexpr ImU32 OUTLINE_COLOR = IM_COL32(235, 235, 235, 230);
    constexpr ImU32 CAMERA_COLOR = IM_COL32(210, 210, 210, 255);
    constexpr ImU32 FRUSTUM_COLOR = IM_COL32(210, 210, 210, 200);

    // --- World sizes -----------------------------------------------------------
    constexpr float ARROW_LENGTH = 1.0f;
    // The frustum is drawn up to the far plane, or this far if the plane is farther.
    constexpr float FRUSTUM_DISPLAY_DEPTH = 3.0f;
    // Below this squared length, a vector is considered zero.
    constexpr float MIN_LENGTH2 = 1e-6f;

    // -------------------------------------------------------------------------
    // Projector — world positions to pixel coordinates of the viewport image.
    // -------------------------------------------------------------------------
    struct ScreenPoint
    {
        ImVec2 pos;
        float depth; // distance along the view direction (clip-space w)
    };

    class Projector
    {
    public:
        Projector(const Camera &camera, ImVec2 rectMin, ImVec2 rectMax)
            : rectMin_{rectMin},
              size_{rectMax.x - rectMin.x, rectMax.y - rectMin.y},
              near_{camera.nearPlane}
        {
            viewProjection_ = camera.projectionMatrix(aspect()) * camera.viewMatrix();
        }

        // Width / height of the image (the view camera's aspect ratio).
        float aspect() const { return size_.x / std::max(size_.y, 1.0f); }

        // Where `p` appears, or nothing if it is behind the near plane.
        std::optional<ScreenPoint> point(const glm::vec3 &p) const
        {
            const glm::vec4 clip = toClip(p);
            if (clip.w < near_)
                return std::nullopt;
            return ScreenPoint{toScreen(clip), clip.w};
        }

        // End points of segment [a, b] on screen, the part behind the near plane
        // cut off. False if the whole segment is behind it.
        bool segment(const glm::vec3 &a, const glm::vec3 &b, ImVec2 &outA, ImVec2 &outB) const
        {
            glm::vec4 clipA = toClip(a);
            glm::vec4 clipB = toClip(b);
            if (clipA.w < near_ && clipB.w < near_)
                return false;

            // Clip space is linear along the segment: move the end that is behind
            // the near plane onto it.
            if (clipA.w < near_)
                clipA = glm::mix(clipA, clipB, (near_ - clipA.w) / (clipB.w - clipA.w));
            else if (clipB.w < near_)
                clipB = glm::mix(clipB, clipA, (near_ - clipB.w) / (clipA.w - clipB.w));

            outA = toScreen(clipA);
            outB = toScreen(clipB);
            return true;
        }

    private:
        glm::vec4 toClip(const glm::vec3 &p) const { return viewProjection_ * glm::vec4(p, 1.0f); }

        // NDC y is up, image y is down.
        ImVec2 toScreen(const glm::vec4 &clip) const
        {
            const float x = clip.x / clip.w;
            const float y = clip.y / clip.w;
            return ImVec2(rectMin_.x + (x * 0.5f + 0.5f) * size_.x, rectMin_.y + (0.5f - y * 0.5f) * size_.y);
        }

        ImVec2 rectMin_;
        ImVec2 size_;
        float near_;
        glm::mat4 viewProjection_;
    };

    // --- Helpers -----------------------------------------------------------------
    ImVec2 offset(ImVec2 center, float x, float y)
    {
        return ImVec2(center.x + x, center.y + y);
    }

    ImU32 lightColor(const Light &light)
    {
        const glm::vec3 c = glm::clamp(light.color, 0.0f, 1.0f);
        return ::ImGui::ColorConvertFloat4ToU32(ImVec4(c.r, c.g, c.b, 1.0f));
    }

    void drawLine(ImDrawList &drawList, const Projector &projector, const glm::vec3 &a, const glm::vec3 &b,
                  ImU32 color)
    {
        ImVec2 screenA;
        ImVec2 screenB;
        if (projector.segment(a, b, screenA, screenB))
            drawList.AddLine(screenA, screenB, color, LINE_THICKNESS);
    }

    // --- Lines -------------------------------------------------------------------
    // Arrow from `from` along `direction`, ARROW_LENGTH long.
    void drawArrow(ImDrawList &drawList, const Projector &projector, const glm::vec3 &from,
                   const glm::vec3 &direction, ImU32 color)
    {
        if (glm::dot(direction, direction) < MIN_LENGTH2)
            return;
        const glm::vec3 tip = from + glm::normalize(direction) * ARROW_LENGTH;

        ImVec2 a;
        ImVec2 b;
        if (!projector.segment(from, tip, a, b))
            return;
        drawList.AddLine(a, b, color, LINE_THICKNESS);

        // Head: only on a visible tip (otherwise `b` is where the segment was cut),
        // and only if the arrow does not point (almost) straight at the view.
        const float dx = b.x - a.x;
        const float dy = b.y - a.y;
        const float length = std::sqrt(dx * dx + dy * dy);
        if (!projector.point(tip) || length < 1.0f)
            return;

        const float size = std::min(ARROW_HEAD_SIZE, length);
        const ImVec2 dir(dx / length, dy / length);
        const ImVec2 base(b.x - dir.x * size, b.y - dir.y * size);
        const ImVec2 side(-dir.y * size * 0.5f, dir.x * size * 0.5f);
        drawList.AddTriangleFilled(b, offset(base, side.x, side.y), offset(base, -side.x, -side.y), color);
    }

    // Near plane rectangle, a second one FRUSTUM_DISPLAY_DEPTH away (or at the far
    // plane if closer), and the edges joining them to the camera position.
    void drawFrustum(ImDrawList &drawList, const Projector &projector, const Camera &camera, float aspect)
    {
        if (glm::dot(camera.direction, camera.direction) < MIN_LENGTH2)
            return;
        const glm::vec3 forward = glm::normalize(camera.direction);
        const glm::vec3 right = glm::cross(forward, camera.up);
        if (glm::dot(right, right) < MIN_LENGTH2)
            return; // looking along its up vector: no defined orientation
        const glm::vec3 rightDir = glm::normalize(right);
        const glm::vec3 upDir = glm::cross(rightDir, forward);
        const float tanHalfFov = std::tan(glm::radians(camera.fovDeg) * 0.5f);

        // Corners of the frustum's section at `distance`, in order around it.
        auto section = [&](float distance)
        {
            const glm::vec3 center = camera.position + forward * distance;
            const glm::vec3 halfUp = upDir * (distance * tanHalfFov);
            const glm::vec3 halfRight = rightDir * (distance * tanHalfFov * aspect);
            return std::array<glm::vec3, 4>{center - halfRight + halfUp, center + halfRight + halfUp,
                                            center + halfRight - halfUp, center - halfRight - halfUp};
        };
        const auto nearCorners = section(camera.nearPlane);
        const auto farCorners = section(std::max(std::min(camera.farPlane, FRUSTUM_DISPLAY_DEPTH), camera.nearPlane));

        for (std::size_t i = 0; i < 4; ++i)
        {
            const std::size_t next = (i + 1) % 4;
            drawLine(drawList, projector, nearCorners[i], nearCorners[next], FRUSTUM_COLOR);
            drawLine(drawList, projector, farCorners[i], farCorners[next], FRUSTUM_COLOR);
            drawLine(drawList, projector, camera.position, farCorners[i], FRUSTUM_COLOR);
        }
    }

    // --- Icons -------------------------------------------------------------------
    enum class IconShape
    {
        PointLight,
        SpotLight,
        DirectionalLight,
        Camera,
    };

    struct Icon
    {
        ScreenPoint at;
        IconShape shape;
        ImU32 color;
    };

    IconShape iconShape(LightType type)
    {
        switch (type)
        {
        case LightType::DIRECTIONAL:
            return IconShape::DirectionalLight;
        case LightType::SPOT:
            return IconShape::SpotLight;
        case LightType::POINT:
            break;
        }
        return IconShape::PointLight;
    }

    void drawIcon(ImDrawList &drawList, const Icon &icon)
    {
        const ImVec2 c = icon.at.pos;
        const float r = ICON_RADIUS;
        drawList.AddCircleFilled(c, r + BACKDROP_MARGIN, BACKDROP_COLOR);

        switch (icon.shape)
        {
        case IconShape::PointLight: // bulb: glass and screw base
        {
            const ImVec2 glass = offset(c, 0.0f, -0.2f * r);
            drawList.AddCircleFilled(glass, 0.5f * r, icon.color);
            drawList.AddCircle(glass, 0.5f * r, OUTLINE_COLOR, 0, OUTLINE_THICKNESS);
            drawList.AddRectFilled(offset(c, -0.25f * r, 0.32f * r), offset(c, 0.25f * r, 0.65f * r), OUTLINE_COLOR,
                                   1.0f);
            break;
        }
        case IconShape::SpotLight: // projector body and its beam
        {
            const ImVec2 beam[4] = {offset(c, -0.3f * r, -0.25f * r), offset(c, 0.3f * r, -0.25f * r),
                                    offset(c, 0.65f * r, 0.6f * r), offset(c, -0.65f * r, 0.6f * r)};
            drawList.AddQuadFilled(beam[0], beam[1], beam[2], beam[3], icon.color);
            drawList.AddQuad(beam[0], beam[1], beam[2], beam[3], OUTLINE_COLOR, OUTLINE_THICKNESS);
            drawList.AddRectFilled(offset(c, -0.35f * r, -0.7f * r), offset(c, 0.35f * r, -0.25f * r),
                                   OUTLINE_COLOR, 1.5f);
            break;
        }
        case IconShape::DirectionalLight: // sun: disc and rays
        {
            drawList.AddCircleFilled(c, 0.38f * r, icon.color);
            drawList.AddCircle(c, 0.38f * r, OUTLINE_COLOR, 0, OUTLINE_THICKNESS);
            for (int i = 0; i < 8; ++i)
            {
                const float angle = static_cast<float>(i) * std::numbers::pi_v<float> / 4.0f;
                const float x = std::cos(angle);
                const float y = std::sin(angle);
                drawList.AddLine(offset(c, x * 0.55f * r, y * 0.55f * r), offset(c, x * 0.85f * r, y * 0.85f * r),
                                 icon.color, LINE_THICKNESS);
            }
            break;
        }
        case IconShape::Camera: // movie camera: body, lens and two reels
        {
            drawList.AddCircleFilled(offset(c, -0.42f * r, -0.42f * r), 0.22f * r, icon.color);
            drawList.AddCircleFilled(offset(c, 0.02f * r, -0.42f * r), 0.22f * r, icon.color);
            drawList.AddRectFilled(offset(c, -0.7f * r, -0.18f * r), offset(c, 0.25f * r, 0.45f * r), icon.color,
                                   1.5f);
            drawList.AddTriangleFilled(offset(c, 0.2f * r, 0.13f * r), offset(c, 0.72f * r, -0.15f * r),
                                       offset(c, 0.72f * r, 0.41f * r), icon.color);
            break;
        }
        }
    }
} // namespace

void SceneIcons::draw(const Scene &scene, const Selection &selection, const Camera &viewCamera, ImVec2 rectMin,
                      ImVec2 rectMax)
{
    const Projector projector(viewCamera, rectMin, rectMax);
    ImDrawList &drawList = *::ImGui::GetWindowDrawList();
    drawList.PushClipRect(rectMin, rectMax, true);

    // Lines first: the icons are drawn over them.
    if (selection.kind == Selection::Kind::Camera)
        drawFrustum(drawList, projector, scene.camera, projector.aspect());
    for (const Light &light : scene.lights)
    {
        if (light.type != LightType::POINT)
            drawArrow(drawList, projector, light.position, light.direction, lightColor(light));
    }

    // Icons, farthest first so that the nearest ones end up on top.
    std::vector<Icon> icons;
    icons.reserve(scene.lights.size() + 1);
    for (const Light &light : scene.lights)
    {
        if (const std::optional<ScreenPoint> at = projector.point(light.position))
            icons.push_back({*at, iconShape(light.type), lightColor(light)});
    }
    if (const std::optional<ScreenPoint> at = projector.point(scene.camera.position))
        icons.push_back({*at, IconShape::Camera, CAMERA_COLOR});

    std::ranges::sort(icons, std::ranges::greater{}, [](const Icon &icon)
                      { return icon.at.depth; });
    for (const Icon &icon : icons)
        drawIcon(drawList, icon);

    drawList.PopClipRect();
}
