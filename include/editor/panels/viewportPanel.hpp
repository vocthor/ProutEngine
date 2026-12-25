#pragma once

#include "render/renderTarget.hpp"

class Camera;
class Scene;
struct Selection;

// ---------------------------------------------------------------------------
// ViewportPanel — "Viewport" window showing the game, rendered offscreen.
//
// Per frame:
//   applyRequestedSize();   // before the game renders into target()
//   ... game renders into target() ...
//   draw(camera, scene, selection, editorOverlays, playing);  // inside the ImGui frame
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

    // Shows the target's texture, rendered from `viewCamera`, with over it: a
    // translation gizmo on the selected object (which moves it) and the frame
    // rate in the top-left corner. With `editorOverlays` (the view is the
    // editor's), also the icons of the scene's lights and game camera (see
    // SceneIcons) and a view cube in the top-right corner (which can move
    // `viewCamera`). While `playing`, a border in PlayTint::COLOR. Records the
    // window size and hover state.
    void draw(Camera &viewCamera, Scene &scene, const Selection &selection, bool editorOverlays, bool playing);

    // True while the mouse is over the image, or while a click started on it is
    // held (e.g. during a camera drag that leaves the image).
    bool isHovered() const { return hovered_; }

private:
    OffscreenTarget target_;
    unsigned int requestedWidth_;
    unsigned int requestedHeight_;
    bool hovered_ = false;
    bool cameraDragging_ = false; // a click on the image is held (as of the last draw)
};
