#include "input/inputManager.hpp"

#include "core/event.hpp"
#include <utility>

InputManager::InputManager(GLFWwindow *window)
    : window_{window}
{
    ::glfwSetWindowUserPointer(window_, this);
    ::glfwSetKeyCallback(window_, keyCallback);
    ::glfwSetMouseButtonCallback(window_, mouseButtonCallback);
    ::glfwSetCursorPosCallback(window_, cursorPosCallback);
    ::glfwSetScrollCallback(window_, scrollCallback);
}

InputManager::~InputManager()
{
    ::glfwSetWindowUserPointer(window_, nullptr);
    ::glfwSetKeyCallback(window_, nullptr);
    ::glfwSetMouseButtonCallback(window_, nullptr);
    ::glfwSetCursorPosCallback(window_, nullptr);
    ::glfwSetScrollCallback(window_, nullptr);
}

void InputManager::setCursorMode(int mode)
{
    ::glfwSetInputMode(window_, GLFW_CURSOR, mode);
}

void InputManager::dispatchEvents(const std::function<bool(const Event &)> &handler)
{
    const auto events = std::exchange(events_, {});
    for (const auto &event : events)
        if (!handler(*event))
            gameInputState_.apply(*event);
}

void InputManager::keyCallback(GLFWwindow *w, int key, int /*scancode*/, int action, int mods)
{
    if (key < 0 || key > GLFW_KEY_LAST)
        return;

    auto *self = static_cast<InputManager *>(::glfwGetWindowUserPointer(w));

    KeyCode k = static_cast<KeyCode>(key);
    bool ctrl = (mods & GLFW_MOD_CONTROL) != 0;
    bool shift = (mods & GLFW_MOD_SHIFT) != 0;
    bool alt = (mods & GLFW_MOD_ALT) != 0;
    bool super = (mods & GLFW_MOD_SUPER) != 0;

    switch (action)
    {
    case GLFW_PRESS:
        self->events_.push_back(std::make_unique<KeyPressEvent>(k, ctrl, shift, alt, super));
        return;
    case GLFW_RELEASE:
        self->events_.push_back(std::make_unique<KeyReleaseEvent>(k, ctrl, shift, alt, super));
        return;
    case GLFW_REPEAT:
        self->events_.push_back(std::make_unique<KeyRepeatEvent>(k, ctrl, shift, alt, super));
        return;
    }
}

void InputManager::mouseButtonCallback(GLFWwindow *w, int button, int action, int /*mods*/)
{
    if (button < 0 || button > GLFW_MOUSE_BUTTON_LAST)
        return;

    auto *self = static_cast<InputManager *>(::glfwGetWindowUserPointer(w));

    MouseCode b = static_cast<MouseCode>(button);

    switch (action)
    {
    case GLFW_PRESS:
        self->events_.push_back(std::make_unique<MouseButtonPressEvent>(b));
        return;
    case GLFW_RELEASE:
        self->events_.push_back(std::make_unique<MouseButtonReleaseEvent>(b));
        return;
    }
}

void InputManager::cursorPosCallback(GLFWwindow *w, double x, double y)
{
    auto *self = static_cast<InputManager *>(::glfwGetWindowUserPointer(w));

    glm::dvec2 newPos = {x, y};
    const glm::dvec2 delta = self->firstCursorEvent_ ? glm::dvec2{0.0} : newPos - self->prevMousePos_;
    self->prevMousePos_ = newPos;
    self->firstCursorEvent_ = false;

    self->events_.push_back(std::make_unique<MouseMoveEvent>(newPos.x, newPos.y, delta.x, delta.y));
}

void InputManager::scrollCallback(GLFWwindow *w, double xoffset, double yoffset)
{
    auto *self = static_cast<InputManager *>(::glfwGetWindowUserPointer(w));
    self->events_.push_back(std::make_unique<MouseScrollEvent>(xoffset, yoffset));
}
