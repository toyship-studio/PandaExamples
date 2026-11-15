#include "Game/Player.hpp"

#include "World/Shapes.hpp"
#include "World/VoxelWorld.hpp"

#include <algorithm>
#include <cmath>

namespace nl {

namespace {
    constexpr float FLY_SPEED = 7.5f; // at the pace of a walk, as WALK_SPEED is
    constexpr float GRAVITY = 24.f;
    constexpr float JUMP_SPEED = 7.6f; // a little over one cell
    constexpr float STEP_UP = 0.55f;
    constexpr float SLOPE = 1.1f; // the steepest fall of the ground a walking body follows: a cell down a cell along, and a little
    constexpr float MAX_FALL = 30.f;
    constexpr float PITCH_LIMIT = 1.52f;
    constexpr float CLIMB_UP = 2.4f;    // meters a second up a ladder
    constexpr float CLIMB_SLIDE = 3.f;  // and down it with nothing held; sideways no faster either

    // The cell the feet are in is a ladder. A body that stands has its soles a hair under the
    // top of the ground: the cell is the one just over them.
    bool onLadder(const VoxelWorld &world, glm::vec3 feet) {
        const Cell cell = world.get(static_cast<int>(std::floor(feet.x)), static_cast<int>(std::floor(feet.y + 0.002f)),
                                    static_cast<int>(std::floor(feet.z)));
        return !cell.isAir() && Blocks::info(cell.kind).climb;
    }
} // namespace

void Player::place(glm::vec3 feet, float yaw) {
    m_feet = feet;
    m_velocity = glm::vec3(0.f);
    m_yaw = yaw;
    m_sitting = false;
}

void Player::sit(glm::vec3 seat, float yaw, glm::vec3 standAt) {
    m_feet = seat;
    m_velocity = glm::vec3(0.f);
    m_yaw = yaw;
    m_flying = false;
    m_sitting = true;
    m_standAt = standAt;
}

void Player::look(float yawDelta, float pitchDelta) {
    m_yaw += yawDelta;
    if (m_yaw > 3.14159265f) { m_yaw -= 6.2831853f; }
    if (m_yaw < -3.14159265f) { m_yaw += 6.2831853f; }
    setPitch(m_pitch + pitchDelta);
}

void Player::setPitch(float pitch) {
    m_pitch = std::clamp(pitch, -PITCH_LIMIT, PITCH_LIMIT);
}

glm::vec3 Player::forward() const {
    return glm::vec3(-std::sin(m_yaw), 0.f, -std::cos(m_yaw));
}

glm::vec3 Player::viewDirection() const {
    const float c = std::cos(m_pitch);
    return glm::vec3(-std::sin(m_yaw) * c, std::sin(m_pitch), -std::cos(m_yaw) * c);
}

bool Player::overlapsCell(int x, int y, int z) const {
    return m_feet.x + HALF_WIDTH > static_cast<float>(x) && m_feet.x - HALF_WIDTH < static_cast<float>(x + 1) &&
           m_feet.z + HALF_WIDTH > static_cast<float>(z) && m_feet.z - HALF_WIDTH < static_cast<float>(z + 1) &&
           m_feet.y + HEIGHT > static_cast<float>(y) && m_feet.y < static_cast<float>(y + 1);
}

bool Player::collides(const VoxelWorld &world, glm::vec3 feet) const {
    const glm::vec3 mn(feet.x - HALF_WIDTH, feet.y, feet.z - HALF_WIDTH);
    const glm::vec3 mx(feet.x + HALF_WIDTH, feet.y + HEIGHT, feet.z + HALF_WIDTH);
    std::vector<Box> boxes;
    // From the cell under the feet: the skin of the ground may rise out of the cell it is the top of.
    for (int y = static_cast<int>(std::floor(mn.y)) - 1; y <= static_cast<int>(std::floor(mx.y)); y++) {
        for (int z = static_cast<int>(std::floor(mn.z)); z <= static_cast<int>(std::floor(mx.z)); z++) {
            for (int x = static_cast<int>(std::floor(mn.x)); x <= static_cast<int>(std::floor(mx.x)); x++) {
                const Cell cell = world.get(x, y, z);
                if (!VoxelWorld::isSolid(cell)) { continue; }
                // The ground under the open air is as high as its skin: the body stands on the
                // highest of it under its feet.
                Land::Top top;
                if (m_ground.top(world, x, y, z, top)) {
                    const float u0 = std::clamp(mn.x - static_cast<float>(x), 0.f, 1.f), u1 = std::clamp(mx.x - static_cast<float>(x), 0.f, 1.f);
                    const float v0 = std::clamp(mn.z - static_cast<float>(z), 0.f, 1.f), v1 = std::clamp(mx.z - static_cast<float>(z), 0.f, 1.f);
                    if (u1 - u0 > 1e-4f && v1 - v0 > 1e-4f && mx.y > static_cast<float>(y) + 1e-4f &&
                        mn.y < static_cast<float>(y) + Land::topOver(top, u0, v0, u1, v1) - 1e-4f) {
                        return true;
                    }
                    continue;
                }
                cellBoxesAt(world, x, y, z, boxes);
                for (const Box &b : boxes) {
                    const glm::vec3 bmin = b.min + glm::vec3(x, y, z), bmax = b.max + glm::vec3(x, y, z);
                    if (mx.x > bmin.x + 1e-4f && mn.x < bmax.x - 1e-4f && mx.y > bmin.y + 1e-4f && mn.y < bmax.y - 1e-4f &&
                        mx.z > bmin.z + 1e-4f && mn.z < bmax.z - 1e-4f) {
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

bool Player::moveAxis(const VoxelWorld &world, int axis, float amount) {
    if (amount == 0.f) { return false; }
    // Small steps: a fast fall never passes through a slab.
    const int steps = static_cast<int>(std::ceil(std::abs(amount) / 0.2f));
    const float part = amount / static_cast<float>(steps);
    for (int i = 0; i < steps; i++) {
        glm::vec3 next = m_feet;
        next[axis] += part;
        if (!collides(world, next)) {
            m_feet = next;
            continue;
        }
        // Bisect to the contact.
        float lo = 0.f, hi = part;
        for (int k = 0; k < 8; k++) {
            const float mid = (lo + hi) * 0.5f;
            glm::vec3 probe = m_feet;
            probe[axis] += mid;
            if (collides(world, probe)) {
                hi = mid;
            } else {
                lo = mid;
            }
        }
        m_feet[axis] += lo;
        return true;
    }
    return false;
}

void Player::update(const VoxelWorld &world, const MoveIntent &intent, float deltaTime) {
    deltaTime = std::min(deltaTime, 0.05f);
    if (m_sitting) {
        // A seat that is gone, or a wish to move, stands the body up.
        const Cell seat = world.get(static_cast<int>(std::floor(m_feet.x)), static_cast<int>(std::floor(m_feet.y)),
                                    static_cast<int>(std::floor(m_feet.z)));
        const bool wantsUp = glm::length(intent.move) > 0.3f || intent.jump || intent.toggleFly || intent.up;
        if (!wantsUp && !seat.isAir()) { return; }
        m_sitting = false;
        m_feet = m_standAt;
        m_velocity = glm::vec3(0.f);
        if (intent.toggleFly) { setFlying(true); }
        return;
    }
    if (intent.toggleFly) { setFlying(!m_flying); }
    const glm::vec3 fwd = forward();
    const glm::vec3 right(-fwd.z, 0.f, fwd.x);
    glm::vec2 move = intent.move;
    m_pace = glm::length(move);
    if (m_pace > MoveIntent::RUN) {
        move *= MoveIntent::RUN / m_pace;
        m_pace = MoveIntent::RUN;
    }
    glm::vec3 horizontal = (right * move.x + fwd * move.y) * (m_flying ? FLY_SPEED : WALK_SPEED);
    const bool ladder = !m_flying && onLadder(world, m_feet);
    // Hanging on a ladder one moves sideways no faster than one slides down it.
    if (ladder && !m_onGround && glm::length(horizontal) > CLIMB_SLIDE) { horizontal *= CLIMB_SLIDE / glm::length(horizontal); }

    if (m_flying) {
        // Rising and sinking keep up with a run.
        const float lift = FLY_SPEED * 0.8f * std::max(1.f, m_pace);
        float vertical = 0.f;
        if (intent.up || intent.jump) { vertical += lift; }
        if (intent.down) { vertical -= lift; }
        m_velocity = glm::vec3(horizontal.x, vertical, horizontal.z);
    } else {
        m_velocity.x = horizontal.x;
        m_velocity.z = horizontal.z;
        m_velocity.y = std::max(m_velocity.y - GRAVITY * deltaTime, -MAX_FALL);
        if (ladder) {
            m_velocity.y = std::max(m_velocity.y, -CLIMB_SLIDE);
            if (intent.hold && m_velocity.y < 0.f) { m_velocity.y = 0.f; }
        }
        if (intent.jump && m_onGround) { m_velocity.y = JUMP_SPEED; }
    }

    // A body inside something solid — a friend built there, a save put it there — is lifted to
    // the first free height above: it would not move otherwise.
    if (collides(world, m_feet)) {
        for (int lift = 1; lift <= VoxelWorld::SIZE_Y; lift++) {
            const glm::vec3 up = m_feet + glm::vec3(0.f, static_cast<float>(lift) * 0.25f, 0.f);
            if (!collides(world, up)) {
                m_feet = up;
                m_velocity.y = 0.f;
                break;
            }
        }
    }

    const glm::vec3 before = m_feet;
    const bool stood = m_onGround;
    // Horizontal moves step up what is low enough: a stair, a slab, a roof.
    bool stopped = false; // walked into something
    for (int axis : {0, 2}) {
        const float amount = m_velocity[axis] * deltaTime;
        if (amount == 0.f) { continue; }
        const glm::vec3 start = m_feet;
        const bool hitSide = moveAxis(world, axis, amount);
        stopped = stopped || hitSide;
        if (hitSide && (m_onGround || m_flying)) {
            // The step is as high as the ceiling lets it be: a slope is walked up under a roof
            // that leaves the body no more than its own height.
            const glm::vec3 kept = m_feet;
            m_feet = start;
            moveAxis(world, 1, STEP_UP);
            const float raised = m_feet.y - start.y;
            if (raised > 1e-3f &&
                (!moveAxis(world, axis, amount) || std::abs(m_feet[axis] - start[axis]) > std::abs(kept[axis] - start[axis]) + 1e-3f)) {
                // Settle on what was stepped onto.
                moveAxis(world, 1, -raised);
            } else {
                m_feet = kept;
            }
        }
    }
    // Up the ladder: walked into the wall it hangs on, or with the jump held.
    if (ladder && (stopped || intent.up) && !intent.hold) { m_velocity.y = CLIMB_UP; }
    const float vertical = m_velocity.y * deltaTime;
    const bool hit = moveAxis(world, 1, vertical);
    m_onGround = false;
    if (hit) {
        if (vertical < 0.f) {
            m_onGround = true;
            // Flying down onto the ground is a landing: the flight is over, as players expect.
            if (m_flying && intent.down) { m_flying = false; }
        }
        m_velocity.y = 0.f;
    }
    if (!m_flying && !hit && stood && m_velocity.y <= 0.f) {
        // The ground that falls away under a step no faster than the step goes — a slope — is
        // followed: the body walks down it, it does not hop from one height to the next.
        const glm::vec3 moved = m_feet - before;
        const glm::vec3 kept = m_feet;
        if (moveAxis(world, 1, -(std::sqrt(moved.x * moved.x + moved.z * moved.z) * SLOPE + 0.02f))) {
            m_onGround = true;
            m_velocity.y = 0.f;
        } else {
            m_feet = kept;
        }
    }
    if (!m_flying && !hit && !m_onGround) {
        // Standing still on the ground: a probe a little below keeps the state steady.
        glm::vec3 probe = m_feet;
        probe.y -= 0.02f;
        m_onGround = collides(world, probe) && m_velocity.y <= 0.f;
    }
    m_climbing = ladder && !m_onGround;
    if (m_onGround) {
        const glm::vec3 d = m_feet - before;
        m_walked += std::sqrt(d.x * d.x + d.z * d.z);
    }
    // Below the clouds: caught and brought back (the game puts the player on the meadow).
    if (m_feet.y < -12.f) { m_fellOff = true; }
}

} // namespace nl
