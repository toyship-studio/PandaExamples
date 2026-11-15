#pragma once

#include "Game/Player.hpp"

#include <glm/glm.hpp>

#include <vector>

namespace nl {

// What the hands did this frame.
//
// With a mouse and keys the game is played the way block games are: the cursor is locked and the
// mouse looks around, the left button breaks the block in the middle of the screen, the right one
// places a block or uses the thing there, the middle one takes the block into the hand; held, the
// buttons repeat. WASD walks, and Shift makes it a run, on the ground and in the air. Space jumps
// and — pressed twice — starts and ends the flight, in which Space rises and Control sinks. Held
// on the ground, Control puts a block against a door instead of opening it. 1..9 and the wheel
// choose a slot of the hands, E
// opens the blocks, Q the choices of what is in hand — the shapes and the paints of the block, or
// the paints of the brush —, P takes the brush and puts it away, Esc opens the menu.
//
// With fingers the left thumb walks with a stick that appears where it touches — the farther it
// is pushed, the faster: most of the way out is a walk, the rim is a run —, a drag anywhere else
// looks around, a tap uses the tool in hand on what it touches and a finger held still breaks
// it — and from then on, until it is lifted, breaks what comes under it, a block about every
// third of a second: it may stay, and digs in, or move — it looks around then, as a drag does —
// and the breaking goes on where it is. The buttons of the screen are the HUD's and come as
// `buttons`.
struct ControlFrame {
    MoveIntent intent;
    glm::vec2 look{0.f}; // radians: yaw, pitch
    // What a hand did to the world at a point of the screen.
    enum class TapKind {
        Use,   // a tap of a finger, the right button: the tool in hand works there
        Break, // the left button: the block goes, whatever the tool
        Pick,  // the middle button: the block comes into the hand
        Hold,  // a finger held still: the block goes (with the paint in hand, its paint is taken)
    };
    struct Tap {
        glm::vec2 position;
        TapKind kind;
        // The hand did not let go since its last tap: a finger that stays on the screen, a
        // button that is held. Block after block goes or comes; what is done once — a paint
        // taken, a corner of the area named — is not done again.
        bool again = false;
    };
    std::vector<Tap> taps;
    // Where the hand points: the middle of the screen while the cursor is locked, the mouse while
    // it is free; fingers point at nothing between their taps.
    bool hasAim = false;
    glm::vec2 aim{0.f};
    // The keys.
    int slot = -1;     // 1..9
    int slotStep = 0;  // the wheel: to the next slot or the one before
    bool undo = false;
    bool paintTool = false; // the brush into the hand, or out of it
    bool choices = false; // the choices of what is in hand: its shapes and paints
    bool catalog = false; // all the blocks
    bool menu = false;
    bool area = false;
    int areaStep = 0; // the height of the area: − and +
    bool cheer = false; // H: a star to everyone on the island
    bool sneak = false;      // Control is held: a block goes against a door instead of opening it
    bool freeCursor = false; // Alt is held: the cursor is let go, to press a button of the screen
    bool touched = false;    // a finger is on the screen
    bool desktop = false;    // a key or the mouse was used
    // The stick of the screen, for the HUD to draw: where it began and where the thumb is.
    bool stickActive = false;
    glm::vec2 stickOrigin{0.f};
    glm::vec2 stickThumb{0.f};
};

// The buttons of the HUD under the right thumb.
struct HudButtons {
    bool jump = false;     // pressed this frame
    bool jumpHeld = false; // held: rising in the flight
    bool down = false;     // held: sinking in the flight
};

class Controls final {
public:
    static constexpr float STICK_RADIUS = 64.f; // points from where the thumb landed to the rim: a run

    // `cursorLocked` — the mouse looks around and acts in the middle of the screen; free, it only
    // points (the buttons of the screen take its clicks). `flying` — the player is in the flight:
    // Control sinks there.
    void update(float deltaTime, float width, float height, bool cursorLocked, bool flying, const HudButtons &buttons, ControlFrame &out);

private:
    struct Pointer {
        int id = 0;
        glm::vec2 start{0.f};
        glm::vec2 last{0.f};
        float age = 0.f;
        bool moved = false;
        bool stick = false;
        bool seen = false;
        bool held = false; // held still long enough: it breaks until it is lifted, and lifting does nothing more
        float holdWait = 0.f; // until a held finger breaks the next block
    };
    // A button of the mouse that acts when pressed and again and again while held.
    struct Repeat {
        bool down = false;
        float wait = 0.f;
    };
    static bool repeats(Repeat &repeat, bool pressed, float deltaTime);

    std::vector<Pointer> m_touches;
    Repeat m_break, m_use;
    bool m_wasLocked = false;
    bool m_waitRelease = false; // the click that gave the game the mouse acts on nothing
    float m_sinceJump = 10.f;   // since the last jump was asked for: twice in a row is the flight
    float m_wheelRest = 0.f;    // until the wheel may step again
};

} // namespace nl
