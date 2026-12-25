#pragma once

#include <cstdint>

#include "core/event.hpp"

using MouseCode = uint16_t;
namespace Mouse
{

    enum : MouseCode
    {
        // From glfw3.h
        MOUSE_BUTTON_1 = 0,
        MOUSE_BUTTON_2 = 1,
        MOUSE_BUTTON_3 = 2,
        MOUSE_BUTTON_4 = 3,
        MOUSE_BUTTON_5 = 4,
        MOUSE_BUTTON_6 = 5,
        MOUSE_BUTTON_7 = 6,
        MOUSE_BUTTON_8 = 7,
        MOUSE_LEFT = MOUSE_BUTTON_1,
        MOUSE_RIGHT = MOUSE_BUTTON_2,
        MOUSE_MIDDLE = MOUSE_BUTTON_3
    };
}

struct MouseMoveEvent : public Event
{
    double xpos, ypos, deltaX, deltaY;

    MouseMoveEvent(double x, double y, double dx, double dy)
        : xpos(x), ypos(y), deltaX(dx), deltaY(dy) {}

    inline EventType getType() const override { return EventType::MOUSE_MOVE; }
};

struct MouseButtonPressEvent : public Event
{
    MouseCode button;

    MouseButtonPressEvent(MouseCode btn)
        : button(btn) {}

    inline EventType getType() const override { return EventType::MOUSE_BTN_PRESS; }
};

struct MouseButtonReleaseEvent : public Event
{
    MouseCode button;

    MouseButtonReleaseEvent(MouseCode btn)
        : button(btn) {}

    inline EventType getType() const override { return EventType::MOUSE_BTN_RELEASE; }
};

struct MouseScrollEvent : public Event
{
    double xoffset, yoffset;

    MouseScrollEvent(double xoff, double yoff)
        : xoffset(xoff), yoffset(yoff) {}

    inline EventType getType() const override { return EventType::MOUSE_SCROLL; }
};