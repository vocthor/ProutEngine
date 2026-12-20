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
#include "render/textureManager.hpp"
#include "scene/light.hpp"
#include "scene/scene.hpp"
#include "scene/sceneSerializer.hpp"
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
    ctx().scene.clear();
}

// ---------------------------------------------------------------------------
void GameLayer::onUpdate()
{
    Scene &scene = ctx().scene;

    if (ctx().gameInputEnabled)
        cameraController_->update(ctx().timer.deltaTime());
    else
        cameraController_->release();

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
    float aspect = static_cast<float>(target.width()) / target.height();

    ctx().renderer.beginFrame(*ctx().renderCamera, aspect);
    for (const Entity &entity : scene.getEntities())
        ctx().renderer.submit(entity, *shaderProgram_);
    ctx().renderer.endFrame();
}
