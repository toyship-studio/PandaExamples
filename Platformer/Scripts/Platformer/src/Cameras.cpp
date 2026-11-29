#include "Cameras.hpp"

#include <Bamboo/ApplicationAPI.hpp>
#include <Bamboo/Components/TransformComponentAPI.hpp>
#include <Bamboo/Math.hpp>

#include <algorithm>

using namespace Bamboo;

Vec3 FollowCamera::aim() const {
    const Vec3 knight = TransformComponentAPI::getPosition(target);
    const float width = static_cast<float>(ApplicationAPI::getWidth());
    const float height = static_cast<float>(ApplicationAPI::getHeight());
    const float halfWidth = height > 0.f ? viewHeight * 0.5f * width / height : viewHeight;
    Vec3 point(knight.x + m_ahead, knight.y + viewHeight * 0.12f, 0.f);
    // A level narrower than the picture is shown from its middle.
    const float left = minX + halfWidth, right = maxX - halfWidth;
    point.x = left <= right ? std::clamp(point.x, left, right) : (minX + maxX) * 0.5f;
    point.y = std::max(point.y, minY);
    return point;
}

void FollowCamera::start() {
    if (!target.isValid()) { return; }
    m_lastX = TransformComponentAPI::getPosition(target).x;
    // The first picture of a level is of the knight, not of the way to him.
    const Vec3 point = aim();
    const Vec3 position = TransformComponentAPI::getPosition(getEntity());
    TransformComponentAPI::setPosition(getEntity(), Vec3(point.x, point.y, position.z));
}

void FollowCamera::lateUpdate(float deltaTime) {
    if (!target.isValid() || deltaTime <= 0.f) { return; }
    // Where he goes, the picture shows more of.
    const float x = TransformComponentAPI::getPosition(target).x;
    const float pace = (x - m_lastX) / deltaTime;
    m_lastX = x;
    const float wanted = std::clamp(pace * 0.32f, -2.4f, 2.4f);
    m_ahead += (wanted - m_ahead) * std::min(1.f, deltaTime * 2.5f);

    const Vec3 point = aim();
    const Vec3 position = TransformComponentAPI::getPosition(getEntity());
    const Vec3 next = Math::smoothDamp(position, Vec3(point.x, point.y, position.z), m_velocity, 0.16f, deltaTime);
    TransformComponentAPI::setPosition(getEntity(), Vec3(next.x, next.y, position.z));
}

void Parallax::start() {
    if (!target.isValid()) { return; }
    m_origin = TransformComponentAPI::getPosition(getEntity());
    m_targetOrigin = TransformComponentAPI::getPosition(target);
}

void Parallax::lateUpdate(float) {
    if (!target.isValid()) { return; }
    const Vec3 now = TransformComponentAPI::getPosition(target);
    TransformComponentAPI::setPosition(
        getEntity(), Vec3(m_origin.x + (now.x - m_targetOrigin.x) * speed, m_origin.y + (now.y - m_targetOrigin.y) * speed, m_origin.z)
    );
}

// After the knight has moved (0), the camera (100), then what follows the camera (200).
REGISTER_SCRIPT(FollowCamera, 100)
REGISTER_SCRIPT(Parallax, 200)
