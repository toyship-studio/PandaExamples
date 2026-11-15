#include "Things.hpp"

#include "Game/Run.hpp"

#include <Bamboo/Components/SpriteRendererComponentAPI.hpp>
#include <Bamboo/Components/TransformComponentAPI.hpp>
#include <Bamboo/WorldAPI.hpp>

#include <algorithm>
#include <cmath>

using namespace Bamboo;

void Coin::start() {
    m_scale = sprite.isValid() ? TransformComponentAPI::getScale(sprite) : Vec3(1.f, 1.f, 1.f);
    // Coins of a row do not turn as one.
    m_time = TransformComponentAPI::getPosition(getEntity()).x * 0.37f;
}

void Coin::update(float deltaTime) {
    if (!sprite.isValid() || m_taken) { return; }
    m_time += deltaTime;
    // A flat coin turning about its upright: its width goes through nothing and back.
    const float turn = std::cos(m_time * 3.2f);
    TransformComponentAPI::setScale(sprite, Vec3(m_scale.x * std::max(0.12f, std::abs(turn)), m_scale.y, 1.f));
    TransformComponentAPI::setPosition(sprite, Vec3(0.f, 0.12f * std::sin(m_time * 2.4f), 0.f));
}

void Coin::take() {
    if (m_taken) { return; }
    m_taken = true;
    pf::Run::now().coins++;
    WorldAPI::destroyEntity(getEntity());
}

void Bonfire::start() {
    m_fire = pf::SpriteAnimation(flames, 6, 0.1f);
    m_glow = lit != 0 ? 1.f : 0.f;
}

void Bonfire::update(float deltaTime) {
    if (!sprite.isValid()) { return; }
    m_glow = lit != 0 ? std::min(1.f, m_glow + deltaTime * 2.5f) : 0.f;
    if (lit != 0) {
        m_fire.play(sprite, deltaTime);
    } else {
        m_fire.show(sprite, 0);
    }
    // A cold fire is the ash of one: dark and bluish.
    SpriteRendererComponentAPI::setColor(
        sprite, Color(0.28f + 0.72f * m_glow, 0.30f + 0.70f * m_glow, 0.42f + 0.58f * m_glow, 0.75f + 0.25f * m_glow)
    );
}

void Bonfire::reached() {
    pf::Run &run = pf::Run::now();
    const Vec3 place = TransformComponentAPI::getPosition(getEntity());
    run.checkpoint = Vec3(place.x, place.y + 0.4f, 0.f);
    if (lit == 0) {
        lit = 1;
        run.say("The fire is lit");
    }
    run.hearts = pf::MAX_HEARTS;
}

void SpriteLoop::start() {
    m_loop = pf::SpriteAnimation(sheet, std::max(1, frames), frameTime > 0.f ? frameTime : 0.2f);
}

void SpriteLoop::update(float deltaTime) {
    m_loop.play(getEntity(), deltaTime);
}

void ExitGate::update(float deltaTime) {
    if (!sprite.isValid()) { return; }
    m_time += deltaTime;
    const float breath = 0.5f + 0.5f * std::sin(m_time * 2.2f);
    SpriteRendererComponentAPI::setColor(sprite, Color(1.f, 0.62f + 0.16f * breath, 0.28f + 0.10f * breath, 0.42f + 0.30f * breath));
}

REGISTER_SCRIPT(Coin)
REGISTER_SCRIPT(Bonfire)
REGISTER_SCRIPT(ExitGate)
REGISTER_SCRIPT(SpriteLoop)
