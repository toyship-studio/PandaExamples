#pragma once

#include <Bamboo/Bamboo.hpp>
#include <Bamboo/Script.hpp>

// A creature of the wood. It keeps to the stretch of ground it was given (`patrolMin` ..
// `patrolMax`, in the X of the world): it never steps off a ledge, whatever it is after. Its body
// is kinematic and its collider a sensor — nothing pushes it and it pushes nothing; the knight
// finds out that he walked into one (Player::beginSensorOverlap) and asks it what happened: a jump
// onto its head hurts the creature, anything else hurts the knight.
//
// Two kinds, told by `kind`:
// - 0, the treant: walks its stretch to and fro; when the knight comes near on its ground it
//   turns and comes after him, as fast as an old tree can;
// - 1, the scarecrow: stands still until the knight is near, shivers for a moment — the warning —
//   and rushes across its stretch, then has to catch its breath.
//
// The sprite is a child entity (`sprite`): it is what turns, bobs and is squashed — a transform
// set on the entity of a body would teleport the body.
class Mob final : public Bamboo::Script {
public:
    void start() override;
    void fixedUpdate(float stepTime) override;
    void update(float deltaTime) override;

    Bamboo::EntityHandle sprite;
    int kind = 0;
    float patrolMin = 0.f;
    float patrolMax = 0.f;
    float speed = 1.6f;      // the pace of a walk
    float chaseSpeed = 2.8f; // the pace after the knight; the rush of a scarecrow
    float sight = 7.f;       // how far it notices the knight
    int health = 1;          // the jumps onto its head it takes

    PANDA_FIELDS_BEGIN(Mob)
    PANDA_FIELD(sprite)
    PANDA_FIELD(kind)
    PANDA_FIELD(patrolMin)
    PANDA_FIELD(patrolMax)
    PANDA_FIELD(speed)
    PANDA_FIELD(chaseSpeed)
    PANDA_FIELD(sight)
    PANDA_FIELD(health)
    PANDA_FIELDS_END

    bool alive() const {
        return m_state != State::Dying;
    }
    // How high its head is over the middle of its body, in the world.
    float headHeight() const {
        return m_halfHeight;
    }
    // The knight landed on its head.
    void stomped();

private:
    enum class State { Walk, Chase, Wait, Warn, Rush, Rest, Stunned, Dying };

    bool seesKnight(Bamboo::Vec3 self, Bamboo::Vec3 knight) const;
    void go(State state);
    void move(float velocity);

    State m_state = State::Walk;
    float m_stateTime = 0.f;
    float m_direction = 1.f; // +1 — toward +X
    float m_facing = 1.f;
    float m_halfHeight = 1.f;
    float m_time = 0.f;
    float m_flash = 0.f; // seconds of the red of a blow left
    Bamboo::Vec3 m_spriteScale;
    Bamboo::EntityHandle m_knight;
};
