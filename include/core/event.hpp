#pragma once

enum class EventType
{
    KEY_PRESS,
    KEY_RELEASE,
    KEY_REPEAT,

    MOUSE_MOVE,
    MOUSE_BTN_PRESS,
    MOUSE_BTN_RELEASE,
    MOUSE_SCROLL
};

struct Event
{
    virtual ~Event() = default;
    virtual EventType getType() const = 0;
};
