#include "Player.hpp"

#include "Game/Run.hpp"
#include "Mob.hpp"
#include "Things.hpp"

#include <Bamboo/ApplicationAPI.hpp>
#include <Bamboo/Components/Rigidbody2DComponentAPI.hpp>
#include <Bamboo/Components/SpriteRendererComponentAPI.hpp>
#include <Bamboo/Components/TransformComponentAPI.hpp>
#include <Bamboo/EntityAPI.hpp>
#include <Bamboo/Input.hpp>
#include <Bamboo/Logger.hpp>

#include <algorithm>
#include <cmath>
#include <cstring>

using namespace Bamboo;

namespace {
    constexpr float GROUND_GAIN = 70.f; // how fast he gathers speed on the ground, units/s²
    constexpr float AIR_GAIN = 42.f;
    constexpr float GROUND_STOP = 60.f; // how fast he stops when nothing is asked
    constexpr float AIR_STOP = 10.f;
    constexpr float WORLD_GRAVITY = 10.f; // of the physics of the engine
    constexpr float RISE_GRAVITY = 16.f;  // added on the way up while the jump is held
    constexpr float FALL_GRAVITY = 30.f;  // added on the way down, and when the jump was let go
    constexpr float MAX_FALL = 24.f;
    constexpr float COYOTE = 0.1f;  // a jump is still a jump this long after a ledge
    constexpr float BUFFER = 0.12f; // and when asked this long before the ground
    constexpr float SAFE_TIME = 1.2f;
    constexpr float THROWN_TIME = 0.28f;
    constexpr float FALLEN_TIME = 1.1f;

    float toward(float value, float target, float step) {
        return value < target ? std::min(value + step, target) : std::max(value - step, target);
    }

    bool named(EntityHandle entity, const char *name) {
        const char *is = EntityAPI::getName(entity);
        return is != nullptr && std::strcmp(is, name) == 0;
    }

    void forget(std::vector<EntityHandle> &list, EntityHandle entity) {
        list.erase(std::remove_if(list.begin(), list.end(), [&](EntityHandle e) { return e.id == entity.id; }), list.end());
    }
} // namespace

void Player::start() {
    if (!sprite.isValid()) { LOG_ERROR("Player: the sprite field must refer to the child entity with the sprite"); }
    m_runFrames = pf::SpriteAnimation(run, 10, 0.075f);
    m_restFrames = pf::SpriteAnimation(rest, 3, 0.55f);
    m_jumpFrames = pf::SpriteAnimation(jump, 3, 0.14f);
}

Player::Wish Player::readWish() {
    Wish wish;
    if (Input::isKeyPressed(Key::A) || Input::isKeyPressed(Key::LEFT)) { wish.move -= 1.f; }
    if (Input::isKeyPressed(Key::D) || Input::isKeyPressed(Key::RIGHT)) { wish.move += 1.f; }
    wish.jumpHeld = Input::isKeyPressed(Key::SPACE) || Input::isKeyPressed(Key::W) || Input::isKeyPressed(Key::UP);
    wish.jump = Input::isKeyJustPressed(Key::SPACE) || Input::isKeyJustPressed(Key::W) || Input::isKeyJustPressed(Key::UP);

    // Fingers: the left quarter of the screen walks left, the next one right, the right half jumps.
    const float width = static_cast<float>(ApplicationAPI::getWidth());
    bool touchJump = false;
    for (int i = 0; width > 0.f && i < Input::touchCount(); i++) {
        Input::Touch touch;
        if (!Input::tryGetTouch(i, touch)) { continue; }
        if (touch.x < width * 0.25f) {
            wish.move -= 1.f;
        } else if (touch.x < width * 0.5f) {
            wish.move += 1.f;
        } else {
            touchJump = true;
        }
    }
    wish.jump = wish.jump || (touchJump && !m_touchJumpHeld);
    wish.jumpHeld = wish.jumpHeld || touchJump;
    m_touchJumpHeld = touchJump;
    wish.move = std::clamp(wish.move, -1.f, 1.f);
    return wish;
}

// His feet are on the top of a platform he touches. A platform is a box as wide and as high as
// the scale of its entity.
bool Player::onTheGround(Vec3 position, Vec2 velocity) const {
    if (velocity.y > 0.6f) { return false; }
    const float feet = position.y - HALF_HEIGHT;
    for (EntityHandle platform : m_ground) {
        const Vec3 middle = TransformComponentAPI::getPosition(platform);
        const Vec3 size = TransformComponentAPI::getScale(platform);
        const float top = middle.y + size.y * 0.5f;
        if (std::abs(feet - top) < 0.16f && std::abs(position.x - middle.x) < size.x * 0.5f + HALF_WIDTH - 0.02f) { return true; }
    }
    return false;
}

void Player::beginCollisionTouch(EntityHandle other) {
    if (named(other, "Ground")) { m_ground.push_back(other); }
}

void Player::endCollisionTouch(EntityHandle other) {
    forget(m_ground, other);
}

void Player::beginSensorOverlap(EntityHandle sensor) {
    pf::Run &game = pf::Run::now();
    if (!game.playing()) { return; }
    if (auto coin = EntityAPI::getScript<Coin>(sensor)) {
        coin->take();
    } else if (auto fire = EntityAPI::getScript<Bonfire>(sensor)) {
        fire->reached();
    } else if (EntityAPI::getScript<ExitGate>(sensor)) {
        game.phase = pf::Phase::Cleared;
    } else if (EntityAPI::getScript<Mob>(sensor)) {
        m_creatures.push_back(sensor);
        meet(sensor);
    } else if (named(sensor, "Abyss")) {
        fall();
    }
}

void Player::endSensorOverlap(EntityHandle sensor) {
    forget(m_creatures, sensor);
}

// He and a creature are in one place: from above and falling, it is a blow to the creature.
void Player::meet(EntityHandle creature) {
    auto mob = EntityAPI::getScript<Mob>(creature);
    if (!mob || !mob->alive()) { return; }
    const Vec3 mine = TransformComponentAPI::getPosition(getEntity());
    const Vec3 its = TransformComponentAPI::getPosition(creature);
    Vec2 velocity = Rigidbody2DComponentAPI::getLinearVelocity(getEntity());
    const float feet = mine.y - HALF_HEIGHT;
    if (velocity.y < -0.5f && feet > its.y + mob->headHeight() * 0.2f) {
        mob->stomped();
        const bool held = Input::isKeyPressed(Key::SPACE) || Input::isKeyPressed(Key::W) || Input::isKeyPressed(Key::UP) || m_touchJumpHeld;
        velocity.y = held ? jumpSpeed : jumpSpeed * 0.7f;
        m_rising = held;
        Rigidbody2DComponentAPI::setLinearVelocity(getEntity(), velocity);
        m_safe = std::max(m_safe, 0.25f);
    } else if (m_safe <= 0.f) {
        hurt(mine.x >= its.x ? 1.f : -1.f);
    }
}

void Player::hurt(float away) {
    pf::Run &game = pf::Run::now();
    game.hearts--;
    if (game.hearts <= 0) {
        fall();
        return;
    }
    m_safe = SAFE_TIME;
    m_thrown = THROWN_TIME;
    m_rising = false;
    Rigidbody2DComponentAPI::setLinearVelocity(getEntity(), Vec2(away * 5.2f, 8.f));
}

void Player::fall() {
    pf::Run &game = pf::Run::now();
    if (game.phase == pf::Phase::Fallen) { return; }
    game.phase = pf::Phase::Fallen;
    game.fallen = 0.f;
    game.falls++;
    game.hearts = 0;
}

void Player::comeBack() {
    pf::Run &game = pf::Run::now();
    TransformComponentAPI::setPosition(getEntity(), game.checkpoint);
    Rigidbody2DComponentAPI::setLinearVelocity(getEntity(), Vec2(0.f, 0.f));
    m_ground.clear();
    m_creatures.clear();
    m_held = false;
    m_rising = false;
    m_thrown = 0.f;
    m_safe = 1.f;
    m_sinceGround = 1.f;
    m_jumpAsked = 1.f;
    game.hearts = pf::MAX_HEARTS;
    game.phase = pf::Phase::Playing;
}

// The world stands still (a pause, a fall, the end of the chapter): he hangs where he is.
void Player::hold() {
    if (!m_held) {
        m_keptVelocity = Rigidbody2DComponentAPI::getLinearVelocity(getEntity());
        m_held = true;
    }
    Rigidbody2DComponentAPI::setLinearVelocity(getEntity(), Vec2(0.f, 0.f));
    Rigidbody2DComponentAPI::applyForce(getEntity(), Vec2(0.f, Rigidbody2DComponentAPI::getMass(getEntity()) * WORLD_GRAVITY));
}

void Player::fixedUpdate(float stepTime) {
    pf::Run &game = pf::Run::now();
    if (game.phase == pf::Phase::Fallen) {
        hold();
        game.fallen += stepTime;
        if (game.fallen >= FALLEN_TIME) { comeBack(); }
        return;
    }
    if (!game.playing()) {
        hold();
        return;
    }
    if (m_held) {
        Rigidbody2DComponentAPI::setLinearVelocity(getEntity(), m_keptVelocity);
        m_held = false;
    }

    const Wish wish = readWish();
    const Vec3 position = TransformComponentAPI::getPosition(getEntity());
    Vec2 velocity = Rigidbody2DComponentAPI::getLinearVelocity(getEntity());
    const bool grounded = onTheGround(position, velocity);

    m_sinceGround = grounded ? 0.f : m_sinceGround + stepTime;
    m_jumpAsked = wish.jump ? 0.f : m_jumpAsked + stepTime;
    m_safe = std::max(0.f, m_safe - stepTime);
    m_thrown = std::max(0.f, m_thrown - stepTime);

    // Along the ground.
    if (m_thrown <= 0.f) {
        if (wish.move != 0.f) {
            velocity.x = toward(velocity.x, wish.move * speed, (grounded ? GROUND_GAIN : AIR_GAIN) * stepTime);
            m_facing = wish.move;
        } else {
            velocity.x = toward(velocity.x, 0.f, (grounded ? GROUND_STOP : AIR_STOP) * stepTime);
        }
    }

    // Up and down.
    if (m_jumpAsked <= BUFFER && m_sinceGround <= COYOTE) {
        velocity.y = jumpSpeed;
        m_rising = true;
        m_jumpAsked = 1.f;
        m_sinceGround = 1.f;
    } else if (m_rising && !wish.jumpHeld && velocity.y > 0.f) {
        velocity.y *= 0.5f; // let go on the way up: a short hop
        m_rising = false;
    }
    if (velocity.y <= 0.f) { m_rising = false; }
    if (!grounded) {
        velocity.y -= (m_rising ? RISE_GRAVITY : FALL_GRAVITY) * stepTime;
        velocity.y = std::max(velocity.y, -MAX_FALL);
    }
    Rigidbody2DComponentAPI::setLinearVelocity(getEntity(), velocity);

    m_pose = !grounded ? Pose::Jump : std::abs(velocity.x) > 0.6f ? Pose::Run : Pose::Rest;

    // A creature he still stands in hurts again when the moment of safety is over.
    if (m_safe <= 0.f && !m_creatures.empty()) {
        const std::vector<EntityHandle> creatures = m_creatures;
        for (EntityHandle creature : creatures) {
            if (m_safe > 0.f || !game.playing()) { break; }
            auto mob = EntityAPI::getScript<Mob>(creature);
            if (!mob || !mob->alive()) {
                forget(m_creatures, creature);
                continue;
            }
            hurt(position.x >= TransformComponentAPI::getPosition(creature).x ? 1.f : -1.f);
        }
    }
}

void Player::update(float deltaTime) {
    if (!sprite.isValid()) { return; }
    const pf::Run &game = pf::Run::now();
    const float step = game.playing() ? deltaTime : 0.f;
    switch (m_pose) {
        case Pose::Run: m_runFrames.play(sprite, step); break;
        case Pose::Jump: m_jumpFrames.play(sprite, step); break;
        case Pose::Rest: m_restFrames.play(sprite, step); break;
    }
    TransformComponentAPI::setRotationEuler(sprite, Vec3(0.f, m_facing < 0.f ? 180.f : 0.f, 0.f));
    // Unhurt for a moment after a blow: he flickers. Fallen: he fades.
    float alpha = 1.f;
    if (game.phase == pf::Phase::Fallen) {
        alpha = std::max(0.f, 1.f - game.fallen * 2.5f);
    } else if (m_safe > 0.f && game.playing()) {
        alpha = std::fmod(m_safe, 0.16f) < 0.08f ? 0.35f : 1.f;
    }
    SpriteRendererComponentAPI::setColor(sprite, Color(1.f, 1.f, 1.f, alpha));
}

REGISTER_SCRIPT(Player)
