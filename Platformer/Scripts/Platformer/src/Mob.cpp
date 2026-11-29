#include "Mob.hpp"

#include "Game/Run.hpp"

#include <Bamboo/Components/Rigidbody2DComponentAPI.hpp>
#include <Bamboo/Components/SpriteRendererComponentAPI.hpp>
#include <Bamboo/Components/TransformComponentAPI.hpp>
#include <Bamboo/WorldAPI.hpp>

#include <algorithm>
#include <cmath>

using namespace Bamboo;

namespace {
    constexpr int SCARECROW = 1;
    constexpr float SAME_GROUND = 2.4f; // the knight is on the ground of the creature when no higher or lower than this
    constexpr float WARN_TIME = 0.45f;
    constexpr float RUSH_TIME = 1.3f;
    constexpr float REST_TIME = 1.0f;
    constexpr float STUN_TIME = 0.55f;
    constexpr float DYING_TIME = 0.35f;
} // namespace

void Mob::start() {
    if (patrolMax < patrolMin) { std::swap(patrolMin, patrolMax); }
    if (health < 1) { health = 1; }
    m_knight = WorldAPI::findByTag("Player");
    m_spriteScale = sprite.isValid() ? TransformComponentAPI::getScale(sprite) : Vec3(1.f, 1.f, 1.f);
    m_halfHeight = m_spriteScale.y * 0.5f;
    go(kind == SCARECROW ? State::Wait : State::Walk);
}

bool Mob::seesKnight(Vec3 self, Vec3 knight) const {
    return std::abs(knight.x - self.x) < sight && std::abs(knight.y - self.y) < SAME_GROUND &&
           knight.x > patrolMin - 1.5f && knight.x < patrolMax + 1.5f;
}

void Mob::go(State state) {
    m_state = state;
    m_stateTime = 0.f;
}

void Mob::move(float velocity) {
    Rigidbody2DComponentAPI::setLinearVelocity(getEntity(), Vec2(velocity, 0.f));
    if (velocity > 0.01f) { m_facing = 1.f; }
    if (velocity < -0.01f) { m_facing = -1.f; }
}

void Mob::stomped() {
    if (!alive()) { return; }
    health--;
    m_flash = 0.25f;
    go(health <= 0 ? State::Dying : State::Stunned);
}

// The body is driven before every physics step.
void Mob::fixedUpdate(float stepTime) {
    if (!pf::Run::now().playing()) {
        move(0.f);
        return;
    }
    m_stateTime += stepTime;
    const Vec3 self = TransformComponentAPI::getPosition(getEntity());
    const Vec3 knight = m_knight.isValid() ? TransformComponentAPI::getPosition(m_knight) : self;
    const bool sees = m_knight.isValid() && seesKnight(self, knight);
    const float toward = knight.x >= self.x ? 1.f : -1.f;
    // A step that would leave the stretch is not taken.
    const auto within = [&](float direction) {
        return direction > 0.f ? self.x < patrolMax : self.x > patrolMin;
    };

    switch (m_state) {
        case State::Walk:
            if (sees) {
                go(State::Chase);
                break;
            }
            if (!within(m_direction)) { m_direction = -m_direction; }
            move(m_direction * speed);
            break;
        case State::Chase:
            if (!sees) {
                m_direction = toward;
                go(State::Walk);
                break;
            }
            m_facing = toward;
            // At the end of its ground it stands and waits: the knight is out of reach.
            move(within(toward) && std::abs(knight.x - self.x) > 0.3f ? toward * chaseSpeed : 0.f);
            break;
        case State::Wait:
            move(0.f);
            if (sees) {
                m_facing = toward;
                go(State::Warn);
            }
            break;
        case State::Warn:
            move(0.f);
            if (m_stateTime >= WARN_TIME) {
                m_direction = toward;
                go(State::Rush);
            }
            break;
        case State::Rush:
            if (!within(m_direction) || m_stateTime >= RUSH_TIME) {
                go(State::Rest);
                break;
            }
            move(m_direction * chaseSpeed);
            break;
        case State::Rest:
            move(0.f);
            if (m_stateTime >= REST_TIME) { go(State::Wait); }
            break;
        case State::Stunned:
            move(0.f);
            if (m_stateTime >= STUN_TIME) { go(kind == SCARECROW ? State::Wait : State::Walk); }
            break;
        case State::Dying:
            move(0.f);
            if (m_stateTime >= DYING_TIME) { WorldAPI::destroyEntity(getEntity()); }
            break;
    }
}

// The sprite: which way it looks, how it moves as it walks, what a blow does to it.
void Mob::update(float deltaTime) {
    if (!sprite.isValid()) { return; }
    if (pf::Run::now().playing()) { m_time += deltaTime; }
    m_flash = std::max(0.f, m_flash - deltaTime);

    float stretch = 1.f; // of its height
    float lean = 0.f;    // degrees
    float shift = 0.f;   // sideways, in the world
    switch (m_state) {
        case State::Walk:
        case State::Chase: stretch = 1.f + 0.035f * std::sin(m_time * (m_state == State::Chase ? 11.f : 7.f)); break;
        case State::Wait: stretch = 1.f + 0.015f * std::sin(m_time * 2.f); break;
        case State::Warn: shift = 0.07f * std::sin(m_time * 60.f); break;
        case State::Rush: lean = -9.f * m_facing; break;
        case State::Rest: stretch = 0.94f + 0.03f * std::sin(m_time * 9.f); break;
        case State::Stunned: stretch = 0.72f + 0.28f * std::min(1.f, m_stateTime / STUN_TIME); break;
        case State::Dying: stretch = std::max(0.08f, 1.f - m_stateTime / DYING_TIME); break;
    }
    // Squashed from the top: the feet stay on the ground.
    TransformComponentAPI::setScale(sprite, Vec3(m_spriteScale.x * (2.f - stretch) * 0.5f + m_spriteScale.x * 0.5f, m_spriteScale.y * stretch, 1.f));
    TransformComponentAPI::setPosition(sprite, Vec3(shift, -m_spriteScale.y * (1.f - stretch) * 0.5f, 0.f));
    TransformComponentAPI::setRotationEuler(sprite, Vec3(0.f, m_facing < 0.f ? 180.f : 0.f, lean));
    const float red = std::min(1.f, m_flash / 0.25f);
    const float alpha = m_state == State::Dying ? std::max(0.f, 1.f - m_stateTime / DYING_TIME) : 1.f;
    SpriteRendererComponentAPI::setColor(sprite, Color(1.f, 1.f - 0.65f * red, 1.f - 0.65f * red, alpha));
}

REGISTER_SCRIPT(Mob)
