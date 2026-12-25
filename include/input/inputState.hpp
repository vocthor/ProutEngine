#pragma once

#include <cstddef>
#include <bitset>

#include <glm/glm.hpp>

#include "core/events/keyEvents.hpp"
#include "core/events/mouseEvents.hpp"

class InputState
{
public:
    void apply(const Event &event);
    void endFrame();   // clears pressed, released, delta and scroll
    void releaseAll(); // same, plus the held keys and buttons

    // Key statuses
    bool isKeyHeld(KeyCode key) const { return keys_.held.test(key); }
    bool wasKeyPressed(KeyCode key) const { return keys_.pressed.test(key); }
    bool wasKeyReleased(KeyCode key) const { return keys_.released.test(key); }

    // Mouse statuses
    bool isMouseHeld(MouseCode key) const { return mouse_.held.test(key); }
    bool wasMousePressed(MouseCode key) const { return mouse_.pressed.test(key); }
    bool wasMouseReleased(MouseCode key) const { return mouse_.released.test(key); }
    glm::vec2 mousePos() const { return mousePos_; }
    glm::vec2 mouseDelta() const { return mouseDelta_; }
    glm::vec2 scroll() const { return scroll_; }

private:
    template <std::size_t N>
    struct Buttons
    {
        std::bitset<N> held, pressed, released;
        void press(std::size_t i)
        {
            held.set(i);
            pressed.set(i);
        }
        void release(std::size_t i)
        {
            if (!held.test(i))
                return; // the press was consumed by the editor
            held.reset(i);
            released.set(i);
        }
    };
    Buttons<Key::MENU + 1> keys_;
    Buttons<Mouse::MOUSE_BUTTON_8 + 1> mouse_;
    glm::vec2 mousePos_{0.f}, mouseDelta_{0.f}, scroll_{0.f};
};