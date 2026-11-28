#include "game/gameLayer.hpp"

#include <string>

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

#include "core/timer.hpp"
#include "core/window.hpp"
#include "input/inputManager.hpp"
#include "modelBuilder.hpp"
#include "render/material.hpp"
#include "render/renderTarget.hpp"
#include "render/renderer.hpp"
#include "render/shader.hpp"
#include "scene/light.hpp"
#include "scene/scene.hpp"
#include "scene/sceneSerializer.hpp"
#include "textureManager.hpp"
#include "utils/log.hpp"

// ---------------------------------------------------------------------------
void GameLayer::onAttach()
{
    TextureManager &textureManager = ctx().textureManager;
    ModelManager &modelManager = ctx().modelManager;
    Scene &scene = ctx().scene;

    // --- Scene --------------------------------------------------------------
    SceneSerializer::load(scene, "resources/scenes/default.json", modelManager, textureManager);

    // --- Shaders ------------------------------------------------------------
    Shader vs("resources/shaders/vs_default.glsl", ShaderType::VERTEX);
    Shader fs("resources/shaders/fs_default.glsl", ShaderType::FRAGMENT);
    shaderProgram_ = std::make_unique<ShaderProgram>(vs, fs);
    Log::info("Default shader program created.");

    // --- Input --------------------------------------------------------------
    cameraController_ = std::make_unique<CameraController>(scene.camera, ctx().inputManager);

    GLFWwindow *window = ctx().window.handle();
    escConn_ = ctx().inputManager.key(GLFW_KEY_ESCAPE).pressed.connect([window]
                                                                       { ::glfwSetWindowShouldClose(window, true); });
}

void GameLayer::onDetach()
{
    escConn_.disconnect();
    cameraController_.reset();
    ctx().scene.entities.clear();
}

// ---------------------------------------------------------------------------
void GameLayer::onUpdate()
{
    Scene &scene = ctx().scene;

    if (ctx().gameInputEnabled)
        cameraController_->update(ctx().timer.deltaTime());
    else
        ctx().inputManager.setCursorMode(GLFW_CURSOR_NORMAL);

    // Lights flagged followCamera (e.g. the flashlight) stick to the camera.
    for (Light &light : scene.lights)
    {
        if (!light.followCamera)
            continue;
        light.position = scene.camera.position;
        light.direction = scene.camera.direction;
    }
}

void GameLayer::onRender()
{
    Scene &scene = ctx().scene;
    RenderTarget &target = *ctx().renderTarget;

    target.bind();
    scene.camera.width = static_cast<int>(target.width());
    scene.camera.height = static_cast<int>(target.height());

    ctx().renderer.beginFrame();
    for (auto &entity : scene.entities)
        ctx().renderer.submit(entity, *shaderProgram_);
    ctx().renderer.endFrame();
}
