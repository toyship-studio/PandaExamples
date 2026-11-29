#include "Game/Controls.hpp"

#include <Bamboo/Input.hpp>
#include <Bamboo/Key.hpp>

#include <algorithm>
#include <cmath>

namespace nl {

namespace {
    using Bamboo::Input;
    using Bamboo::Key;
    using Bamboo::MouseButton;

    constexpr float TAP_DISTANCE = 9.f;    // points a finger may move and still tap
    constexpr float TAP_TIME = 0.35f;      // seconds
    constexpr float HOLD_TIME = 0.5f;      // a finger held still this long breaks what it is on,
    constexpr float HOLD_REPEAT = 0.3f;    // and then, still or moving, what comes under it, at this pace
    constexpr float LOOK_TOUCH = 0.0062f;  // radians per point of a finger
    constexpr float LOOK_MOUSE = 0.0026f;  // radians per point of the locked mouse
    constexpr float STICK_CURVE = 1.6f;    // the pace of the stick by how far it is pushed
    constexpr float DOUBLE_TAP = 0.32f;    // two jumps this close start or end the flight
    constexpr float FIRST_REPEAT = 0.3f;   // a held button acts again after this long,
    constexpr float NEXT_REPEAT = 0.2f;    // and then at this pace
    constexpr float WHEEL_REST = 0.16f;    // between two steps of the wheel
} // namespace

bool Controls::repeats(Repeat &repeat, bool pressed, float deltaTime) {
    if (!pressed) {
        repeat.down = false;
        return false;
    }
    if (!repeat.down) {
        repeat.down = true;
        repeat.wait = FIRST_REPEAT;
        return true;
    }
    repeat.wait -= deltaTime;
    if (repeat.wait > 0.f) { return false; }
    repeat.wait += NEXT_REPEAT;
    return true;
}

void Controls::update(float deltaTime, float width, float height, bool cursorLocked, bool flying, const HudButtons &buttons,
                      ControlFrame &out) {
    out = ControlFrame();
    m_sinceJump += deltaTime;

    // ---- keys
    glm::vec2 move(0.f);
    if (Input::isKeyPressed(Key::W) || Input::isKeyPressed(Key::UP)) { move.y += 1.f; }
    if (Input::isKeyPressed(Key::S) || Input::isKeyPressed(Key::DOWN)) { move.y -= 1.f; }
    if (Input::isKeyPressed(Key::D) || Input::isKeyPressed(Key::RIGHT)) { move.x += 1.f; }
    if (Input::isKeyPressed(Key::A) || Input::isKeyPressed(Key::LEFT)) { move.x -= 1.f; }
    const bool keysMove = move.x != 0.f || move.y != 0.f;
    const bool shift = Input::isKeyPressed(Key::LEFT_SHIFT) || Input::isKeyPressed(Key::RIGHT_SHIFT);
    const bool control = Input::isKeyPressed(Key::LEFT_CONTROL) || Input::isKeyPressed(Key::RIGHT_CONTROL);
    if (keysMove) {
        // A diagonal is no faster than a side. Shift makes the walk a run, on the ground and in
        // the air; in the flight Control sinks.
        move = glm::normalize(move) * (shift ? MoveIntent::RUN : 1.f);
    }
    out.intent.down = flying && control;
    out.intent.hold = control; // on a ladder: stay
    out.sneak = control;
    for (int i = 0; i < 9; i++) {
        if (Input::isKeyJustPressed(static_cast<Key>(static_cast<int>(Key::KEY_1) + i))) { out.slot = i; }
    }
    // The wheel steps through the slots: a notch of a mouse is a step, and the stream of little
    // moves a trackpad sends is a few steps a second, not a spin of the whole row.
    const double wheel = Input::getMouseScrollY();
    m_wheelRest = std::max(0.f, m_wheelRest - deltaTime);
    if (wheel != 0.0 && m_wheelRest <= 0.f) {
        out.slotStep = wheel > 0.0 ? -1 : 1;
        m_wheelRest = WHEEL_REST;
    }
    out.undo = Input::isKeyJustPressed(Key::Z);
    out.paintTool = Input::isKeyJustPressed(Key::P);
    out.choices = Input::isKeyJustPressed(Key::Q);
    out.catalog = Input::isKeyJustPressed(Key::E);
    out.area = Input::isKeyJustPressed(Key::F);
    if (Input::isKeyJustPressed(Key::EQUAL)) { out.areaStep = 1; }
    if (Input::isKeyJustPressed(Key::MINUS)) { out.areaStep = -1; }
    out.heart = Input::isKeyJustPressed(Key::H);
    out.menu = Input::isKeyJustPressed(Key::ESCAPE);
    out.freeCursor = Input::isKeyPressed(Key::LEFT_ALT) || Input::isKeyPressed(Key::RIGHT_ALT);

    // ---- a jump, from Space or from the button of the screen: twice in a row is the flight
    if (Input::isKeyJustPressed(Key::SPACE) || buttons.jump) {
        out.intent.jump = true;
        if (m_sinceJump < DOUBLE_TAP) {
            out.intent.toggleFly = true;
            m_sinceJump = 10.f; // a third press begins a pair of its own
        } else {
            m_sinceJump = 0.f;
        }
    }
    out.intent.up = Input::isKeyPressed(Key::SPACE) || buttons.jumpHeld;
    out.intent.down = out.intent.down || buttons.down;

    // ---- fingers
    const int count = Input::touchCount();
    out.touched = count > 0;
    for (Pointer &p : m_touches) { p.seen = false; }
    for (int i = 0; i < count; i++) {
        Input::Touch touch;
        if (!Input::tryGetTouch(i, touch)) { continue; }
        const glm::vec2 position(touch.x, touch.y);
        auto it = std::find_if(m_touches.begin(), m_touches.end(), [&](const Pointer &p) { return p.id == touch.id; });
        if (it == m_touches.end()) {
            Pointer p;
            p.id = touch.id;
            p.start = p.last = position;
            // The lower left of the screen is the stick: a thumb that lands there walks.
            p.stick = position.x < width * 0.42f && position.y > height * 0.3f;
            m_touches.push_back(p);
            it = std::prev(m_touches.end());
        }
        Pointer &p = *it;
        p.seen = true;
        p.age += deltaTime;
        if (p.stick) {
            glm::vec2 offset = position - p.start;
            float length = glm::length(offset);
            if (length > STICK_RADIUS) {
                // The stick follows a thumb that went past its edge.
                p.start += offset * (1.f - STICK_RADIUS / length);
                offset = position - p.start;
                length = STICK_RADIUS;
            }
            if (length > 0.f) {
                // The pace grows toward the rim: two thirds of the way out is a walk one can aim
                // with, the rim is a run.
                const float pace = MoveIntent::RUN * std::pow(length / STICK_RADIUS, STICK_CURVE);
                move += glm::vec2(offset.x, -offset.y) * (pace / length);
            }
            out.stickActive = true;
            out.stickOrigin = p.start;
            out.stickThumb = position;
        } else {
            const glm::vec2 delta = position - p.last;
            if (glm::length(position - p.start) > TAP_DISTANCE) { p.moved = true; }
            if (p.moved) { out.look += glm::vec2(-delta.x, -delta.y) * LOOK_TOUCH; }
            // Held still, it breaks what it is on. From then on it breaks what comes under it for
            // as long as it is on the screen: it may move — and looks around then, as a finger
            // that moves does — and the breaking goes on where it is now.
            if (!p.held && !p.moved && p.age >= HOLD_TIME) {
                p.held = true;
                p.holdWait = HOLD_REPEAT;
                out.taps.push_back({position, ControlFrame::TapKind::Hold});
            } else if (p.held && (p.holdWait -= deltaTime) <= 0.f) {
                p.holdWait += HOLD_REPEAT;
                out.taps.push_back({position, ControlFrame::TapKind::Hold, true});
            }
        }
        p.last = position;
    }
    for (auto it = m_touches.begin(); it != m_touches.end();) {
        if (it->seen) {
            ++it;
            continue;
        }
        // A finger left the screen: a short touch that did not move is a tap.
        if (!it->stick && !it->moved && !it->held && it->age < TAP_TIME) { out.taps.push_back({it->last, ControlFrame::TapKind::Use}); }
        it = m_touches.erase(it);
    }

    // ---- the mouse
    const bool left = Input::isMouseButtonPressed(MouseButton::LEFT);
    const bool right = Input::isMouseButtonPressed(MouseButton::RIGHT);
    const bool middle = Input::isMouseButtonPressed(MouseButton::MIDDLE);
    if (cursorLocked) {
        // The click that gave the game the mouse — into its window, onto its screen — is not a
        // hand on a block: the buttons act from their next press on.
        if (!m_wasLocked && (left || right || middle)) { m_waitRelease = true; }
        if (m_waitRelease && !left && !right && !middle) { m_waitRelease = false; }
        out.look += glm::vec2(-static_cast<float>(Input::getMouseDeltaX()), -static_cast<float>(Input::getMouseDeltaY())) * LOOK_MOUSE;
        const glm::vec2 middleOfScreen(width * 0.5f, height * 0.5f);
        out.hasAim = true;
        out.aim = middleOfScreen;
        if (m_waitRelease) {
            m_break = m_use = Repeat();
        } else {
            // A button that was down already acts again: the tap says so.
            const bool breakHeld = m_break.down, useHeld = m_use.down;
            if (repeats(m_break, left, deltaTime)) { out.taps.push_back({middleOfScreen, ControlFrame::TapKind::Break, breakHeld}); }
            if (repeats(m_use, right, deltaTime)) { out.taps.push_back({middleOfScreen, ControlFrame::TapKind::Use, useHeld}); }
            if (Input::isMouseButtonJustPressed(MouseButton::MIDDLE)) { out.taps.push_back({middleOfScreen, ControlFrame::TapKind::Pick}); }
        }
    } else {
        m_break = m_use = Repeat();
        m_waitRelease = false;
        const glm::vec2 mouse(static_cast<float>(Input::getMousePositionX()), static_cast<float>(Input::getMousePositionY()));
        if (count == 0 && mouse.x >= 0.f && mouse.y >= 0.f && mouse.x < width && mouse.y < height) {
            out.hasAim = true;
            out.aim = mouse;
        }
    }
    m_wasLocked = cursorLocked;

    out.desktop = keysMove || left || right || middle || wheel != 0.0 || out.slot >= 0 || out.undo || out.paintTool || out.choices ||
                  out.catalog || out.area || out.heart || out.menu || out.freeCursor || Input::isKeyPressed(Key::SPACE) || shift || control;
    out.intent.move = move;
}

} // namespace nl
