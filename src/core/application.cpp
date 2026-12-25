#include "core/application.hpp"

#include <algorithm>

#include <glad/glad.h>

#include "core/event.hpp"

namespace
{
    constexpr unsigned int WINDOW_WIDTH = 1920;
    constexpr unsigned int WINDOW_HEIGHT = 1080;

    constexpr float FIXED_DT = 1.0f / 60.0f;
    // A longer frame is simulated as if it lasted MAX_FRAME_DT: after a hitch (breakpoint,
    // loading), the game slows down instead of chaining steps to catch up (spiral of death).
    constexpr float MAX_FRAME_DT = 0.25f;
}

// ---------------------------------------------------------------------------
Application::Application()
    : window_(WINDOW_WIDTH, WINDOW_HEIGHT, "ProutEngine"),
      inputManager_(window_.handle()),
      modelManager_(textureManager_),
      scene_(Camera{}),
      renderer_(scene_, textureManager_, modelManager_),
      screenTarget_(window_),
      ctx_{.window = window_,
           .timer = timer_,
           .inputManager = inputManager_,
           .textureManager = textureManager_,
           .modelManager = modelManager_,
           .scene = scene_,
           .renderer = renderer_,
           .renderTarget = &screenTarget_,
           .renderCamera = &scene_.camera}
{
    ::glEnable(GL_DEPTH_TEST);
    ::glDepthFunc(GL_LESS);
    ::glEnable(GL_STENCIL_TEST);
}

Application::~Application()
{
    for (auto it = layers_.rbegin(); it != layers_.rend(); ++it)
        (*it)->detach();
    layers_.clear();
}

// ---------------------------------------------------------------------------
void Application::pushLayer(std::unique_ptr<Layer> layer)
{
    layer->attach(ctx_);
    layers_.push_back(std::move(layer));
}

// ---------------------------------------------------------------------------
void Application::run()
{
    while (!window_.shouldClose())
    {
        timer_.update();

        inputManager_.dispatchEvents(
            [this](const Event &event)
            {
                // looping layers in correct order
                for (auto it = layers_.rbegin(); it != layers_.rend(); ++it)
                    // onEvents returning true means event consumed
                    if ((*it)->onEvent(event))
                        return true;
                return false;
            });

        if (ctx_.simulationState == EngineContext::SimulationState::Playing)
            accumulator_ += std::min(timer_.deltaTime(), MAX_FRAME_DT);
        else
            accumulator_ = 0.0f;
        while (accumulator_ >= FIXED_DT)
        {
            for (auto &layer : layers_)
                layer->onFixedUpdate(FIXED_DT);
            accumulator_ -= FIXED_DT;
        }

        for (auto &layer : layers_)
            layer->onUpdate();

        for (auto &layer : layers_)
            layer->onRender();

        inputManager_.gameInputState().endFrame();
        window_.swapBuffers();
        Window::pollEvents();
    }
}
