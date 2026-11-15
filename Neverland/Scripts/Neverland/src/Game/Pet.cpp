#include "Game/Pet.hpp"

#include "Game/Avatars.hpp"
#include "World/Land.hpp"

#include <algorithm>
#include <cmath>

namespace nl {

namespace {
    constexpr float STROLL = 1.2f; // m/s about the player
    // After the player: the pace of the player and a little more the farther behind he is, up to a
    // gallop — he keeps up with a run, and comes up to a walk without stops on the way.
    constexpr float CATCH_UP = 0.8f; // m/s more for every meter he is behind
    constexpr float GALLOP = 9.f;    // m/s at most
    constexpr float TURN = 10.f;     // how quickly he turns to where he goes (1/s)
    // He keeps a few steps away: nearer, a cat on the ground is under the buttons of the screen.
    constexpr float NEAR = 3.6f;  // the distance it keeps
    constexpr float FAR = 7.f;    // farther than this it follows
    constexpr float LOST = 24.f;  // farther than this he is put down on the ground near the player
    constexpr float PI = 3.14159265f;

    float wrapAngle(float a) {
        while (a > PI) { a -= 2.f * PI; }
        while (a < -PI) { a += 2.f * PI; }
        return a;
    }

    // What he may be put down on: the ground, a floor, a step — not a tree, a hedge or furniture.
    bool standsOn(const Cell &cell) {
        if (!VoxelWorld::isSolid(cell) || cell.shape() == Shape::Model) { return false; }
        switch (cell.kind) {
            case Kinds::LEAVES:
            case Kinds::LEAVES_BLOSSOM:
            case Kinds::LEAVES_AUTUMN:
            case Kinds::LOG:
            case Kinds::HEDGE: return false;
            default: return true;
        }
    }

    // The highest place to stand on in a column, from a cell over `top` down — through the crown of
    // a tree to the ground under it —, at a point of the column: the ground is as high as its
    // skin there (World/Land.hpp); −1 — none.
    float standingIn(const VoxelWorld &world, int x, int z, float top, float pointX, float pointZ) {
        for (int y = static_cast<int>(std::floor(top + 1.2f)); y >= 0; y--) {
            if (standsOn(world.get(x, y, z)) && !VoxelWorld::isSolid(world.get(x, y + 1, z))) {
                return Land::standing(world, x, y, z, pointX, pointZ);
            }
        }
        return -1.f;
    }
} // namespace

float Pet::random() {
    m_seed = m_seed * 1664525u + 1013904223u;
    return static_cast<float>(m_seed >> 8) / static_cast<float>(1u << 24);
}

bool Pet::placeNear(const VoxelWorld &world, glm::vec3 point) {
    // The places tried: two rings around the point — from the side he was on, as he comes from
    // there — and the point itself; the one whose ground is nearest the height of the point wins
    // (the player on the ground: beside the player; up in the air: on the island below).
    const float side = m_placed ? std::atan2(m_figure.position.z - point.z, m_figure.position.x - point.x) : 0.785f;
    float best = 1e9f;
    glm::vec3 spot(0.f);
    for (int i = 0; i <= 16; i++) {
        glm::vec2 offset(0.f);
        if (i < 16) {
            const float radius = i < 8 ? 1.8f : 3.f;
            const float angle = side + static_cast<float>(i % 8) * (2.f * PI / 8.f);
            offset = glm::vec2(std::cos(angle), std::sin(angle)) * radius;
        }
        const int x = static_cast<int>(std::floor(point.x + offset.x)), z = static_cast<int>(std::floor(point.z + offset.y));
        const float ground = standingIn(world, x, z, point.y, static_cast<float>(x) + 0.5f, static_cast<float>(z) + 0.5f);
        if (ground < 0.f) { continue; }
        const float score = std::abs(ground - point.y) + (i < 8 ? 0.f : 0.3f) + (i == 16 ? 0.6f : 0.f);
        if (score < best) {
            best = score;
            spot = glm::vec3(static_cast<float>(x) + 0.5f, ground, static_cast<float>(z) + 0.5f);
        }
    }
    if (best > 1e8f) { return false; }
    if (!m_placed) {
        m_figure = RemotePlayer();
        m_figure.id = Session::PET_ID;
        m_figure.name = Animals::name(Animals::PET);
        m_figure.avatar = Animals::PET;
    }
    m_figure.position = m_figure.target = spot;
    m_figure.flying = false;
    m_figure.resting = false;
    m_target = spot;
    face(point); // he comes looking at the player
    m_figure.yaw = m_figure.targetYaw = m_heading;
    m_mood = Mood::Sit;
    m_moodLeft = 1.f;
    m_blocked = 0.f;
    m_placed = true;
    return true;
}

float Pet::groundAt(const VoxelWorld &world, glm::vec3 point) {
    const int x = static_cast<int>(std::floor(point.x)), z = static_cast<int>(std::floor(point.z));
    for (int y = static_cast<int>(std::floor(point.y + 1.2f)); y >= 0; y--) {
        if (VoxelWorld::isSolid(world.get(x, y, z))) { return Land::standing(world, x, y, z, point.x, point.z); }
    }
    return -1.f;
}

bool Pet::findBed(const VoxelWorld &world, glm::vec3 around, glm::vec3 &bed) const {
    const int cx = static_cast<int>(std::floor(around.x)), cy = static_cast<int>(std::floor(around.y)),
              cz = static_cast<int>(std::floor(around.z));
    float best = 1e9f;
    bool found = false;
    for (int y = cy - 6; y <= cy + 6; y++) {
        for (int z = cz - 16; z <= cz + 16; z++) {
            for (int x = cx - 16; x <= cx + 16; x++) {
                if (world.get(x, y, z).kind != Kinds::PET_BED) { continue; }
                const glm::vec3 c(static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.13f, static_cast<float>(z) + 0.5f);
                const float d = glm::length(c - around);
                if (d < best) {
                    best = d;
                    bed = c;
                    found = true;
                }
            }
        }
    }
    return found;
}

void Pet::face(glm::vec3 point) {
    const glm::vec2 to(point.x - m_figure.position.x, point.z - m_figure.position.z);
    if (glm::length(to) > 0.01f) { m_heading = std::atan2(-to.x, -to.y); } // a figure looks along −Z at yaw 0
}

void Pet::walkTo(const VoxelWorld &world, glm::vec3 target, float speed, float deltaTime) {
    glm::vec3 &p = m_figure.position;
    glm::vec2 to(target.x - p.x, target.z - p.z);
    const float distance = glm::length(to);
    if (distance < 0.05f) { return; }
    to /= distance;
    const float step = std::fmin(distance, speed * deltaTime);
    const glm::vec3 next = p + glm::vec3(to.x, 0.f, to.y) * step;
    const float ground = groundAt(world, next);
    // Up a step of one cell at most, down any; never off the island.
    if (ground < 0.f || ground - p.y > 1.05f) {
        m_blocked += deltaTime;
        return;
    }
    m_blocked = 0.f;
    m_figure.walked += step;
    p = glm::vec3(next.x, p.y + (ground - p.y) * std::fmin(1.f, deltaTime * 14.f), next.z);
    if (ground < p.y - 1.5f) { p.y = ground; } // fell down a ledge
    m_heading = std::atan2(-to.x, -to.y);
}

void Pet::pet(glm::vec3 player) {
    if (m_mood == Mood::Sleep) { return; } // he purrs in his sleep
    m_mood = Mood::Sit;
    m_moodLeft = 4.f;
    face(player);
}

void Pet::update(const VoxelWorld &world, glm::vec3 player, float night, float deltaTime) {
    // How fast the player goes over the ground, smoothed: he follows at that pace.
    if (m_placed && deltaTime > 0.f) {
        const float moved = glm::length(glm::vec2(player.x - m_lastPlayer.x, player.z - m_lastPlayer.z)) / deltaTime;
        m_playerSpeed += (std::fmin(moved, 20.f) - m_playerSpeed) * std::fmin(1.f, deltaTime * 5.f);
    }
    m_lastPlayer = player;
    // He comes onto the ground near the player: the first time, and when the player went far — a
    // player over the edge of the island or up in the air over nothing waits for him to come back.
    if (!m_placed) {
        placeNear(world, player);
        return;
    }
    glm::vec3 &p = m_figure.position;
    const float distance = glm::length(glm::vec2(player.x - p.x, player.z - p.z));
    if (distance > LOST && placeNear(world, player)) { return; }
    // Every few seconds at night: a bed near?
    m_sinceBedSearch += deltaTime;
    if (night > 0.6f && m_sinceBedSearch > 2.f) {
        m_sinceBedSearch = 0.f;
        m_hasBed = findBed(world, player, m_bed);
    }
    m_moodLeft -= deltaTime;
    const bool bedtime = night > 0.6f;
    const bool playerStill = m_playerSpeed < 0.5f;
    if (bedtime && m_hasBed) {
        m_mood = Mood::Sleep;
    } else if (distance > FAR) {
        m_mood = Mood::Follow;
    } else if (m_mood == Mood::Follow && distance < NEAR + 0.3f && playerStill) {
        // Come up to a player who stopped: a sit. (One who goes on, he walks along with.)
        m_mood = Mood::Sit;
        m_moodLeft = 1.5f + random() * 3.f;
    } else if (m_mood == Mood::Sleep && !(bedtime && m_hasBed)) {
        m_mood = Mood::Sit;
        m_moodLeft = 1.f;
    } else if (m_moodLeft <= 0.f && m_mood != Mood::Follow) {
        // About the player: a little stroll, then a sit — or a nap at night.
        if (bedtime || random() < 0.45f) {
            m_mood = bedtime ? Mood::Sleep : Mood::Sit;
            m_moodLeft = 2.f + random() * 4.f;
        } else {
            // A few steps away on his own side of the player: around the player, not through.
            m_mood = Mood::Wander;
            m_moodLeft = 2.f + random() * 3.f;
            const float side = std::atan2(p.z - player.z, p.x - player.x);
            const float angle = side + (random() - 0.5f) * 2.4f, radius = 3.f + random() * 2.5f;
            m_target = player + glm::vec3(std::cos(angle) * radius, 0.f, std::sin(angle) * radius);
        }
    }
    bool resting = false;
    switch (m_mood) {
        case Mood::Follow: {
            const glm::vec2 away = glm::normalize(glm::vec2(p.x - player.x, p.z - player.z) + glm::vec2(1e-4f));
            const float speed = std::clamp(m_playerSpeed + (distance - NEAR) * CATCH_UP, STROLL, GALLOP);
            walkTo(world, player + glm::vec3(away.x, 0.f, away.y) * NEAR, speed, deltaTime);
            break;
        }
        case Mood::Wander: walkTo(world, m_target, STROLL, deltaTime); break;
        case Mood::Sit: break;
        case Mood::Sleep:
            if (m_hasBed && glm::length(glm::vec2(m_bed.x - p.x, m_bed.z - p.z)) > 0.15f) {
                walkTo(world, m_bed, STROLL * 1.5f, deltaTime);
                // A wall on the way: it finds another, and is there.
                if (m_blocked > 1.5f) {
                    p = m_bed;
                    m_blocked = 0.f;
                }
            } else {
                if (m_hasBed) { p.y += (m_bed.y - p.y) * std::fmin(1.f, deltaTime * 6.f); }
                resting = true;
            }
            break;
    }
    if (m_blocked > 1.5f && m_mood == Mood::Wander) {
        m_mood = Mood::Sit;
        m_moodLeft = 1.f;
        m_blocked = 0.f;
    }
    // He turns to where he goes over a moment, not at once.
    m_figure.yaw = wrapAngle(m_figure.yaw + wrapAngle(m_heading - m_figure.yaw) * std::fmin(1.f, deltaTime * TURN));
    m_figure.flying = false;
    m_figure.resting = resting;
    m_figure.target = p;
    m_figure.targetYaw = m_figure.yaw;
}

} // namespace nl
