#include "Orbit.hpp"

#include <Bamboo/ApplicationAPI.hpp>
#include <Bamboo/Components/TransformComponentAPI.hpp>

#include <glm/gtc/quaternion.hpp>

#include <algorithm>
#include <cmath>

namespace {

namespace Transform = Bamboo::TransformComponentAPI;

constexpr float LOWEST = -1.4f, HIGHEST = -0.02f; // radians: never under the ground
constexpr float NEAREST = 1.2f, FARTHEST = 8.f;   // meters to the point
constexpr float HEIGHT = 0.4f;                    // of what stands on the stage
constexpr float QUICKNESS = 5.f;

glm::quat rotation(float yaw, float pitch) {
    return glm::angleAxis(yaw, glm::vec3(0, 1, 0)) * glm::angleAxis(pitch, glm::vec3(1, 0, 0));
}

// A narrow screen shows a slice of what a wide one does: the camera steps back from it.
float stepBack() {
    const float width = float(Bamboo::ApplicationAPI::getWidth());
    const float height = float(Bamboo::ApplicationAPI::getHeight());
    return width > 0.f ? std::clamp(1.5f * height / width, 1.f, 2.4f) : 1.f;
}

} // namespace

void Orbit::lookFrom(Bamboo::EntityHandle view) {
    const Bamboo::Vec3 place = Transform::getPosition(view);
    const Bamboo::Quat q = Transform::getRotation(view);
    const glm::vec3 position(place.x, place.y, place.z);
    const glm::vec3 forward = glm::quat(q.w, q.x, q.y, q.z) * glm::vec3(0, 0, -1);
    m_wanted.yaw = std::atan2(-forward.x, -forward.z);
    m_wanted.pitch = std::asin(std::clamp(forward.y, -1.f, 1.f));
    // The point is where the look comes down to the things on the stage.
    const float down = std::max(-forward.y, 0.001f);
    m_wanted.distance = std::clamp((position.y - HEIGHT) / down, NEAREST, FARTHEST);
    m_wanted.center = position + forward * m_wanted.distance;
    m_farthest = m_wanted.distance * 1.3f;
}

void Orbit::turn(float yaw, float pitch) {
    m_wanted.yaw += yaw;
    m_wanted.pitch = std::clamp(m_wanted.pitch + pitch, LOWEST, HIGHEST);
}

void Orbit::zoom(float share) {
    m_wanted.distance = std::clamp(m_wanted.distance * share, NEAREST, m_farthest);
}

void Orbit::move(Bamboo::EntityHandle camera, float deltaTime) {
    const float share = m_started ? 1.f - std::exp(-deltaTime * QUICKNESS) : 1.f;
    m_started = true;
    m_now.center = glm::mix(m_now.center, m_wanted.center, share);
    m_now.yaw = glm::mix(m_now.yaw, m_wanted.yaw, share);
    m_now.pitch = glm::mix(m_now.pitch, m_wanted.pitch, share);
    m_now.distance = glm::mix(m_now.distance, m_wanted.distance, share);

    const glm::quat q = rotation(m_now.yaw, m_now.pitch);
    const glm::vec3 position = m_now.center - q * glm::vec3(0, 0, -m_now.distance * stepBack());
    Transform::setPosition(camera, {position.x, position.y, position.z});
    Transform::setRotation(camera, {q.x, q.y, q.z, q.w});
}
