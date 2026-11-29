#pragma once

#include <Bamboo/Bamboo.hpp>
#include <Bamboo/Script.hpp>

// The camera of a level: follows the knight softly, looks a little ahead of him, and does not
// look past the ends of the level (`minX` .. `maxX` is what it may show, `minY` the lowest middle
// of the picture). `viewHeight` is the height of what the camera shows — the orthoSize of its
// camera component.
class FollowCamera final : public Bamboo::Script {
public:
    void start() override;
    void lateUpdate(float deltaTime) override;

    Bamboo::EntityHandle target;
    float minX = -1000.f;
    float maxX = 1000.f;
    float minY = -1000.f;
    float viewHeight = 15.f;

    PANDA_FIELDS_BEGIN(FollowCamera)
    PANDA_FIELD(target)
    PANDA_FIELD(minX)
    PANDA_FIELD(maxX)
    PANDA_FIELD(minY)
    PANDA_FIELD(viewHeight)
    PANDA_FIELDS_END

private:
    Bamboo::Vec3 aim() const;

    Bamboo::Vec3 m_velocity;
    float m_ahead = 0.f;
    float m_lastX = 0.f;
};

// A layer of the far wood: it goes after the camera at a share of its way (`speed` 1 — with it,
// as the sky does; 0 — stays in the world, as the ground does), which is what makes the wood deep.
class Parallax final : public Bamboo::Script {
public:
    void start() override;
    void lateUpdate(float deltaTime) override;

    Bamboo::EntityHandle target;
    float speed = 1.f;

    PANDA_FIELDS_BEGIN(Parallax)
    PANDA_FIELD(target)
    PANDA_FIELD(speed)
    PANDA_FIELDS_END

private:
    Bamboo::Vec3 m_origin;
    Bamboo::Vec3 m_targetOrigin;
};
