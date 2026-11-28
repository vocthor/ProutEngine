#pragma once

#include "render/renderTarget.hpp"

class Camera;

// ---------------------------------------------------------------------------
// ViewportPanel — "Viewport" window showing the game, rendered offscreen.
//
// Per frame:
//   applyRequestedSize();   // before the game renders into target()
//   ... game renders into target() ...
//   draw(camera);           // inside the ImGui frame
// ---------------------------------------------------------------------------
class ViewportPanel
{
public:
    // Window title, also used to dock the window.
    static constexpr const char *WINDOW_NAME = "Viewport";

    ViewportPanel();

    // The offscreen target the game draws into.
    RenderTarget &target() { return target_; }

    // Resizes the target to the size the window had at the last draw().
    // Done between frames, so the texture is never resized between the game
    // render and its display.
    void applyRequestedSize();

    // Shows the target's texture, with the frame rate in its top-left corner and
    // a view cube for `camera` in its top-right corner (which can move the
    // camera), and records the window size and hover state.
    void draw(Camera &camera);

    // True while the mouse is over the image, or while a click started on it is
    // held (e.g. during a camera drag that leaves the image).
    bool isHovered() const { return hovered_; }

private:
    OffscreenTarget target_;
    unsigned int requestedWidth_;
    unsigned int requestedHeight_;
    bool hovered_ = false;
};
