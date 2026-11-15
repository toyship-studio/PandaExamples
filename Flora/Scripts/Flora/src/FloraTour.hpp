#pragma once

#include <Bamboo/Bamboo.hpp>
#include <Bamboo/Script.hpp>

// On the main camera, under the world root along with the sun. The view in the world
// stays the opening view. All controls are optional and only run in Play.
class FloraTour final : public Bamboo::Script {
public:
    Bamboo::EntityHandle land;
    Bamboo::EntityHandle sun;
    float speed = 3.5f; // meters per second

    PANDA_FIELDS_BEGIN(FloraTour)
    PANDA_FIELD(land)
    PANDA_FIELD(sun)
    PANDA_FIELD(speed)
    PANDA_FIELDS_END

    void start() override;
    void update(float deltaTime) override;

private:
    Bamboo::Vec3 m_startPosition;
    Bamboo::Quat m_startRotation;
    Bamboo::Quat m_startSun;
    int m_light = 0;
};

REGISTER_SCRIPT(FloraTour)
