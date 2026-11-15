#include "FloraTour.hpp"

#include <Bamboo/Components/TransformComponentAPI.hpp>
#include <Bamboo/Input.hpp>
#include <Bamboo/TerrainAPI.hpp>

#include <glm/gtc/quaternion.hpp>

#include <algorithm>
#include <cmath>
#include <iterator>

namespace {

using Bamboo::Input;
using Bamboo::Key;
namespace Transform = Bamboo::TransformComponentAPI;

struct View {
    Key key;
    float x, z, height;
    float yaw, pitch; // degrees, from -Z
};

constexpr View VIEWS[] = {
    {Key::KEY_2, 0.f, 9.1f, 1.66f, -94.f, -1.5f},    // the cart road
    {Key::KEY_3, 4.f, -2.f, 1.36f, -52.f, -6.f},     // willow
    {Key::KEY_4, -75.f, -105.f, 1.6f, 76.f, 3.f},    // the forest edge
    {Key::KEY_5, -86.f, -115.f, .7f, -20.f, -12.f},  // bilberry and fern
    {Key::KEY_6, -102.f, -122.f, 1.67f, 135.f, 0.f}, // pine and spruce
    {Key::KEY_7, -10.f, -12.f, 19.f, -153.f, -12.f}, // over the meadow
    {Key::KEY_8, -82.f, -96.f, 1.61f, -141.f, -6.f}, // juniper
    {Key::KEY_9, 90.f, 125.f, 1.62f, -125.f, 2.f},   // broadleaved grove
};

Bamboo::Quat rotation(float yaw, float pitch) {
    const auto q = glm::angleAxis(yaw, glm::vec3(0, 1, 0)) * glm::angleAxis(pitch, glm::vec3(1, 0, 0));
    return {q.x, q.y, q.z, q.w};
}

float axis(Key positive, Key negative) {
    return float(Input::isKeyPressed(positive)) - float(Input::isKeyPressed(negative));
}

} // namespace

void FloraTour::start() {
    m_startPosition = Transform::getPosition(getEntity());
    m_startRotation = Transform::getRotation(getEntity());
    if (sun.isValid()) { m_startSun = Transform::getRotation(sun); }
}

void FloraTour::update(float deltaTime) {
    if (sun.isValid() && Input::isKeyJustPressed(Key::T)) {
        // SunThroughAir takes care of the color. The light looks along -Z.
        const Bamboo::Quat lights[] = {
            m_startSun,
            rotation(glm::radians(67.f), glm::radians(-9.f)),
            rotation(glm::radians(57.f), glm::radians(-1.f)),
            rotation(glm::radians(130.f), glm::radians(-60.f)),
        };
        m_light = (m_light + 1) % std::size(lights);
        Transform::setRotation(sun, lights[m_light]);
    }

    const auto camera = getEntity();
    if (Input::isKeyJustPressed(Key::KEY_1)) {
        Transform::setPosition(camera, m_startPosition);
        Transform::setRotation(camera, m_startRotation);
        return;
    }
    float ground;
    Bamboo::Vec3 normal;
    for (const View &view : VIEWS) {
        if (Input::isKeyJustPressed(view.key) &&
            Bamboo::TerrainAPI::sampleSurface(land, view.x, view.z, ground, normal)) {
            Transform::setPosition(camera, {view.x, ground + view.height, view.z});
            Transform::setRotation(camera, rotation(glm::radians(view.yaw), glm::radians(view.pitch)));
            return;
        }
    }

    const glm::vec3 move(axis(Key::D, Key::A), axis(Key::E, Key::Q), -axis(Key::W, Key::S));
    glm::vec2 turn(axis(Key::LEFT, Key::RIGHT), axis(Key::UP, Key::DOWN));
    turn *= deltaTime * 1.2f;
    if (Input::isMouseButtonPressed(Bamboo::MouseButton::RIGHT)) {
        turn -= glm::vec2(Input::getMouseDeltaX(), Input::getMouseDeltaY()) * 0.004f;
    }
    if (turn == glm::vec2(0.f) && move == glm::vec3(0.f)) { return; }
    const auto q = Transform::getRotation(camera);
    const glm::vec3 forward = glm::quat(q.w, q.x, q.y, q.z) * glm::vec3(0, 0, -1);
    const float yaw = std::atan2(-forward.x, -forward.z) + turn.x;
    if (turn != glm::vec2(0.f)) {
        const float pitch = std::asin(std::clamp(forward.y, -1.f, 1.f)) + turn.y;
        Transform::setRotation(camera, rotation(yaw, std::clamp(pitch, -1.54f, 1.54f)));
    }

    if (move == glm::vec3(0.f)) { return; }
    const auto pos = Transform::getPosition(camera);
    if (!Bamboo::TerrainAPI::sampleSurface(land, pos.x, pos.z, ground, normal)) { return; }
    const bool fast = Input::isKeyPressed(Key::LEFT_SHIFT) || Input::isKeyPressed(Key::RIGHT_SHIFT);
    const float distance = speed * deltaTime * (fast ? 5.f : 1.f);
    const auto step = glm::angleAxis(yaw, glm::vec3(0, 1, 0)) * glm::normalize(move) * distance;
    const float height = std::max(0.22f, pos.y - ground + step.y);
    if (Bamboo::TerrainAPI::sampleSurface(land, pos.x + step.x, pos.z + step.z, ground, normal)) {
        Transform::setPosition(camera, {pos.x + step.x, ground + height, pos.z + step.z});
    }
}
