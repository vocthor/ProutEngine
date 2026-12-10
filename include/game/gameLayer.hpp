#pragma once

#include <memory>

#include "core/layer.hpp"
#include "input/signal.hpp"
#include "model.hpp"
#include "render/shaderProgram.hpp"
#include "scene/cameraController.hpp"

// ---------------------------------------------------------------------------
// GameLayer — the game itself: builds the scene, moves the camera, submits the
// scene to the renderer. It draws into ctx().renderTarget, so it behaves the
// same whether that is the screen (game build) or an editor viewport.
// ---------------------------------------------------------------------------
class GameLayer final : public Layer
{
public:
    void onAttach() override;
    void onDetach() override;
    void onUpdate() override;
    void onRender() override;

private:
    std::unique_ptr<ShaderProgram> shaderProgram_;
    std::unique_ptr<CameraController> cameraController_;
    Connection escConn_;
};
