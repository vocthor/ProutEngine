#pragma once

#include "input/inputManager.hpp"
#include "input/inputState.hpp"
#include "scene/camera.hpp"

class CameraController
{
public:
    CameraController(Camera &camera, const InputState &inputState, InputManager &input);

    void update(float deltaTime);
    void release();

private:
    void processKeyboard(float deltaTime);
    void processMouseLook();

    Camera &camera_;
    const InputState &inputState_;
    InputManager &input_;

    bool looking_ = false;
    float sensitivity_ = 0.1f;

    float baseSpeed_ = 1.f;
    float sprintSpeed_ = 3.f;
};
