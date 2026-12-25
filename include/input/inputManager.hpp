#pragma once

#include <functional>
#include <memory>
#include <vector>

// GLFW must not pull the system OpenGL header: glad, possibly included after
// this file, refuses to be included after it.
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

#include "input/inputState.hpp"

struct Event;

class InputManager
{
public:
    explicit InputManager(GLFWwindow *window);
    ~InputManager();

    void setCursorMode(int mode);

    InputState &gameInputState() { return gameInputState_; }
    void dispatchEvents(const std::function<bool(const Event &)> &handler);

private:
    static void keyCallback(GLFWwindow *, int key, int scancode, int action, int mods);
    static void mouseButtonCallback(GLFWwindow *, int button, int action, int mods);
    static void cursorPosCallback(GLFWwindow *, double x, double y);
    static void scrollCallback(GLFWwindow *, double xoffset, double yoffset);

    std::vector<std::unique_ptr<Event>> events_;
    InputState gameInputState_;

    GLFWwindow *window_;

    glm::dvec2 prevMousePos_ = {0.0, 0.0};
    bool firstCursorEvent_ = true;
};
