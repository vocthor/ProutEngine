#pragma once

#include "input/inputManager.hpp"
#include "scene/camera.hpp"

class CameraController
{
public:
    CameraController(Camera &camera, InputManager &input);

    void update(float deltaTime);
    void release();

private:
    void processKeyboard(float deltaTime);
    void processMouseLook();

    Camera &camera_;
    InputManager &input_;

    bool looking_ = false;
    float sensitivity_ = 0.1f;

    float baseSpeed_ = 0.5f;
    float sprintSpeed_ = 2.f;
};
