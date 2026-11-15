#pragma once

#include "Game/SpriteAnimation.hpp"

#include <Bamboo/Bamboo.hpp>
#include <Bamboo/Script.hpp>

#include <vector>

// The knight. A dynamic body driven by its velocity before every physics step, with the sprite on
// a child entity (`sprite`): the sprite is what is animated and turned to face the way he goes —
// a transform set on the entity of the body would teleport the body.
//
// How he moves: he gathers speed and loses it (faster on the ground than in the air); a jump
// asked for a moment before he lands, or a moment after he left a ledge, is still a jump; a key
// let go on the way up cuts the jump short; he falls faster than he rises. He stands on a
// platform only when his feet are on its top — its side is a wall.
//
// What happens to him: a creature he walks into costs a heart and throws him back (then nothing
// hurts him for a moment); a jump onto its head hurts the creature and bounces him. Without
// hearts, or in the abyss, he falls — and comes back at the last fire he lit, whole.
//
// The collider of the body is a box of HALF_WIDTH x HALF_HEIGHT around the entity (the same
// numbers are in the box collider of the world: Tools/make_levels.py).
class Player final : public Bamboo::Script {
public:
    static constexpr float HALF_WIDTH = 0.35f;
    static constexpr float HALF_HEIGHT = 1.25f;

    void start() override;
    void fixedUpdate(float stepTime) override;
    void update(float deltaTime) override;

    void beginCollisionTouch(Bamboo::EntityHandle other) override;
    void endCollisionTouch(Bamboo::EntityHandle other) override;
    void beginSensorOverlap(Bamboo::EntityHandle sensor) override;
    void endSensorOverlap(Bamboo::EntityHandle sensor) override;

    Bamboo::EntityHandle sprite;
    Bamboo::TextureHandle run;  // ten frames in a row
    Bamboo::TextureHandle rest; // three
    Bamboo::TextureHandle jump; // three
    float speed = 7.f;
    float jumpSpeed = 14.f;

    PANDA_FIELDS_BEGIN(Player)
    PANDA_FIELD(sprite)
    PANDA_FIELD(run)
    PANDA_FIELD(rest)
    PANDA_FIELD(jump)
    PANDA_FIELD(speed)
    PANDA_FIELD(jumpSpeed)
    PANDA_FIELDS_END

private:
    enum class Pose { Rest, Run, Jump };

    struct Wish {
        float move = 0.f; // -1 left .. +1 right
        bool jump = false;     // asked for now
        bool jumpHeld = false; // still asked for
    };

    Wish readWish();
    bool onTheGround(Bamboo::Vec3 position, Bamboo::Vec2 velocity) const;
    void meet(Bamboo::EntityHandle creature);
    void hurt(float away);
    void fall();
    void comeBack();
    void hold();

    pf::SpriteAnimation m_runFrames;
    pf::SpriteAnimation m_restFrames;
    pf::SpriteAnimation m_jumpFrames;
    Pose m_pose = Pose::Rest;
    float m_facing = 1.f;

    std::vector<Bamboo::EntityHandle> m_ground;    // the platforms he touches
    std::vector<Bamboo::EntityHandle> m_creatures; // the creatures he stands in
    float m_sinceGround = 1.f; // seconds since his feet left the ground
    float m_jumpAsked = 1.f;   // seconds since a jump was asked for
    bool m_rising = false;     // on the way up of a jump of his own
    float m_safe = 0.f;        // seconds nothing hurts him
    float m_thrown = 0.f;      // seconds he does not steer: thrown back by a blow
    bool m_touchJumpHeld = false;
    bool m_held = false;       // the world stands still: his velocity is kept for when it goes on
    Bamboo::Vec2 m_keptVelocity;
};
