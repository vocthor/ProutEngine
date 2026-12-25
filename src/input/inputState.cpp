#include "input/inputState.hpp"

#include <format>
#include <stdexcept>
#include <utility>

void InputState::apply(const Event &event)
{
    switch (event.getType())
    {
    case EventType::KEY_PRESS:
        keys_.press(static_cast<const KeyPressEvent &>(event).key);
        return;
    case EventType::KEY_RELEASE:
        keys_.release(static_cast<const KeyReleaseEvent &>(event).key);
        return;
    case EventType::KEY_REPEAT:
        return;
    case EventType::MOUSE_BTN_PRESS:
        mouse_.press(static_cast<const MouseButtonPressEvent &>(event).button);
        return;
    case EventType::MOUSE_BTN_RELEASE:
        mouse_.release(static_cast<const MouseButtonReleaseEvent &>(event).button);
        return;
    case EventType::MOUSE_MOVE:
    {
        const auto &mmEvent = static_cast<const MouseMoveEvent &>(event);
        mouseDelta_ += glm::vec2(mmEvent.deltaX, mmEvent.deltaY);
        mousePos_ = glm::vec2(mmEvent.xpos, mmEvent.ypos);
    }
        return;
    case EventType::MOUSE_SCROLL:
    {
        const auto &msEvent = static_cast<const MouseScrollEvent &>(event);
        scroll_ += glm::vec2(msEvent.xoffset, msEvent.yoffset);
    }
        return;
    }

    throw std::invalid_argument(std::format("Unknown event type: {}", std::to_underlying(event.getType())));
}

void InputState::endFrame()
{
    keys_.pressed.reset();
    keys_.released.reset();
    mouse_.pressed.reset();
    mouse_.released.reset();
    mouseDelta_ = {0.f, 0.f};
    scroll_ = {0.f, 0.f};
}

void InputState::releaseAll()
{
    endFrame();
    keys_.held.reset();
    mouse_.held.reset();
}
