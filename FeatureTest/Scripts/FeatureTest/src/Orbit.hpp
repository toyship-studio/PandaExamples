#pragma once

#include <Bamboo/Base.hpp>
#include <glm/glm.hpp>

// The way of the camera: it turns around the point it looks at and glides to where it is sent.
class Orbit final {
public:
    // To the place and the look of an entity.
    void lookFrom(Bamboo::EntityHandle view);
    // Radians around the point; a share of the distance to it.
    void turn(float yaw, float pitch);
    void zoom(float share);
    // Once a frame: some of the way.
    void move(Bamboo::EntityHandle camera, float deltaTime);

private:
    struct Look {
        glm::vec3 center = glm::vec3(0.f);
        float yaw = 0.f;
        float pitch = 0.f;
        float distance = 0.f;
    };

    Look m_wanted;
    Look m_now;
    float m_farthest = 0.f; // of the view: a zoom goes nearer, not away
    bool m_started = false;
};
