#pragma once

#include "World/Land.hpp"

#include <glm/glm.hpp>

namespace nl {

// What a player asks for this frame, from the keys, the stick on the screen and the buttons.
struct MoveIntent {
    // x — to the right, y — forward. Its length is the pace: 1 is a walk and RUN a run — the
    // stick pushed to its edge, or the keys with Control (on the ground with Shift too).
    glm::vec2 move{0.f};
    static constexpr float RUN = 2.f;
    bool jump = false;      // pressed this frame
    bool up = false;        // held: flying up
    bool down = false;      // held: flying down
    bool hold = false;      // held: stays where it is on a ladder
    bool toggleFly = false; // pressed this frame
};

// The body of a player: where it stands, how it moves, what it looks at. It walks over the
// cells, steps up half a cell by itself (a slab, a stair, a roof) — on a phone there is no
// jumping up a staircase — and flies when asked; flying down onto the ground lands it. A player
// who falls off the island is caught by a cloud and put back on the meadow.
//
// On the ground it walks on the skin (World/Land.hpp), not on the cells under it: up a slope
// as up a row of low steps, and down one without leaving the ground.
//
// A ladder (BlockInfo::climb) is climbed the way players of block games know: with the feet in
// its cell the body does not fall but slides down slowly; walked into what the ladder hangs on —
// or with the jump held — it goes up; with `hold` it stays where it is.
class Player final {
public:
    static constexpr float WALK_SPEED = 4.2f; // meters a second at the pace of a walk
    static constexpr float HALF_WIDTH = 0.3f;
    static constexpr float HEIGHT = 1.7f;
    static constexpr float EYE = 1.55f;

    void place(glm::vec3 feet, float yaw);
    void update(const VoxelWorld &world, const MoveIntent &intent, float deltaTime);
    void look(float yawDelta, float pitchDelta);

    glm::vec3 feet() const {
        return m_feet;
    }
    glm::vec3 eye() const {
        return m_feet + glm::vec3(0.f, m_sitting ? SITTING_EYE : EYE, 0.f);
    }
    // Sitting: the body is on a seat (`feet` is where the seat is under it) and looks around; a
    // step, a jump or flying stands it up in front of the seat.
    static constexpr float SITTING_EYE = 1.1f; // above the floor of the seat
    void sit(glm::vec3 seat, float yaw, glm::vec3 standAt);
    bool sitting() const {
        return m_sitting;
    }
    float yaw() const {
        return m_yaw;
    }
    float pitch() const {
        return m_pitch;
    }
    void setPitch(float pitch);
    bool flying() const {
        return m_flying;
    }
    void setFlying(bool flying) {
        m_flying = flying;
        m_velocity.y = 0.f;
    }
    bool onGround() const {
        return m_onGround;
    }
    // On a ladder, off the ground.
    bool climbing() const {
        return m_climbing;
    }
    // Forward in the plane and the view direction.
    glm::vec3 forward() const;
    glm::vec3 viewDirection() const;
    float walked() const {
        return m_walked;
    }
    // How fast the body goes over the ground, in walks: 1 is a walk, MoveIntent::RUN a run.
    float pace() const {
        return m_pace;
    }
    bool fellOff() const {
        return m_fellOff;
    }
    void clearFellOff() {
        m_fellOff = false;
    }
    // A player's body takes this box: a block is not placed inside it.
    bool overlapsCell(int x, int y, int z) const;

private:
    // Moves along one axis and stops at what is solid; true — it hit something.
    bool moveAxis(const VoxelWorld &world, int axis, float amount);
    bool collides(const VoxelWorld &world, glm::vec3 feet) const;

    mutable Land::Memory m_ground; // the skin of the ground around the body
    glm::vec3 m_feet{0.f};
    glm::vec3 m_velocity{0.f};
    float m_yaw = 0.f;   // radians, 0 looks along −Z, positive turns left
    float m_pitch = 0.f; // radians, positive looks up
    bool m_flying = false;
    bool m_onGround = false;
    bool m_climbing = false;
    bool m_fellOff = false;
    bool m_sitting = false;
    glm::vec3 m_standAt{0.f};
    float m_walked = 0.f; // meters walked: the steps of the sounds
    float m_pace = 0.f;
};

} // namespace nl
