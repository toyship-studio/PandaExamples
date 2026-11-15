#pragma once

#include "Game/SpriteAnimation.hpp"

#include <Bamboo/Bamboo.hpp>
#include <Bamboo/Script.hpp>

// The things of a level the knight walks into: each is a sensor, and the knight tells it that he
// came (Player::beginSensorOverlap). The sprite of a thing is a child entity, so it can turn and
// glow without moving the sensor.

// A coin: turns in the air until it is taken.
class Coin final : public Bamboo::Script {
public:
    void start() override;
    void update(float deltaTime) override;

    Bamboo::EntityHandle sprite;

    PANDA_FIELDS_BEGIN(Coin)
    PANDA_FIELD(sprite)
    PANDA_FIELDS_END

    void take();

private:
    Bamboo::Vec3 m_scale;
    float m_time = 0.f;
    bool m_taken = false;
};

// A fire by the road. Cold until the knight comes to it; lit, it is where he comes back to after
// a fall, and it mends his hearts.
class Bonfire final : public Bamboo::Script {
public:
    void start() override;
    void update(float deltaTime) override;

    Bamboo::EntityHandle sprite;
    Bamboo::TextureHandle flames; // the sheet of the fire: six frames in a row
    int lit = 0;                  // 1 — burns from the start (the fire of the menu)

    PANDA_FIELDS_BEGIN(Bonfire)
    PANDA_FIELD(sprite)
    PANDA_FIELD(flames)
    PANDA_FIELD(lit)
    PANDA_FIELDS_END

    void reached();

private:
    pf::SpriteAnimation m_fire;
    float m_glow = 0.f; // 0 cold .. 1 burning
};

// A sheet of frames played in a loop on the sprite of the entity: the knight who rests by the fire
// of the menu.
class SpriteLoop final : public Bamboo::Script {
public:
    void start() override;
    void update(float deltaTime) override;

    Bamboo::TextureHandle sheet;
    int frames = 1;
    float frameTime = 0.2f;

    PANDA_FIELDS_BEGIN(SpriteLoop)
    PANDA_FIELD(sheet)
    PANDA_FIELD(frames)
    PANDA_FIELD(frameTime)
    PANDA_FIELDS_END

private:
    pf::SpriteAnimation m_loop;
};

// The way out of a chapter: a doorway of light at its end.
class ExitGate final : public Bamboo::Script {
public:
    void update(float deltaTime) override;

    Bamboo::EntityHandle sprite;

    PANDA_FIELDS_BEGIN(ExitGate)
    PANDA_FIELD(sprite)
    PANDA_FIELDS_END

private:
    float m_time = 0.f;
};
