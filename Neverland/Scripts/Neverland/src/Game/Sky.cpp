#include "Game/Sky.hpp"

#include <Bamboo/Assets/MaterialAPI.hpp>
#include <Bamboo/Components/DirectionalLightComponentAPI.hpp>
#include <Bamboo/Components/TransformComponentAPI.hpp>
#include <Bamboo/Components/SkyComponentAPI.hpp>

#include <glm/gtc/quaternion.hpp>

#include <cmath>
#include <cstdlib>

namespace nl {

namespace {
    constexpr float TRANSITION = 2.5f; // seconds
    // Where a sun or a moon is when it is down: this far under the horizon.
    constexpr float DOWN = -10.f; // degrees
    // The sun comes up where the morning has it and goes down where the evening has it.
    constexpr float EAST = 30.f, WEST = -160.f; // degrees of azimuth

    float smooth(float t) {
        t = std::fmax(0.f, std::fmin(1.f, t));
        return t * t * (3.f - 2.f * t);
    }

    float mix(float a, float b, float t) {
        return a + (b - a) * t;
    }

    // The direction toward a place of the sky (the same angles as Tools/make_sky.py).
    glm::vec3 toward(float azimuth, float elevation) {
        const float a = glm::radians(azimuth), e = glm::radians(elevation);
        return glm::vec3(std::cos(a) * std::cos(e), std::sin(e), std::sin(a) * std::cos(e));
    }

    // From one place of the sky to another the short way over the sphere: two places on
    // opposite sides of the island are joined over the top of the sky.
    glm::vec3 arc(glm::vec3 a, glm::vec3 b, float t) {
        const float cosine = glm::clamp(glm::dot(a, b), -1.f, 1.f);
        const float angle = std::acos(cosine);
        if (angle < 1e-3f) { return b; }
        const float s = std::sin(angle);
        return glm::normalize(a * (std::sin((1.f - t) * angle) / s) + b * (std::sin(t * angle) / s));
    }
} // namespace

// The sun of a look stands where Tools/make_sky.py paints the glow of the air on its map.
Sky::Look Sky::lookOf(Time time) {
    switch (time) {
        case Time::Morning:
            return {EAST, 12.f, {1.f, 0.82f, 0.7f}, 2.8f, {0.85f, 0.8f, 0.95f}, 0.04f, 0.7f, 0.3f, {1.f, 0.87f, 0.68f}, 5.f, 21.f, 0.94f};
        case Time::Day:
            return {-152.f, 28.f, {1.f, 0.84f, 0.66f}, 3.f, {0.72f, 0.8f, 1.f}, 0.04f, 1.f, 0.f, {1.f, 0.95f, 0.82f}, 4.6f, 27.f, 1.f};
        case Time::Evening:
            return {WEST, 8.f, {1.f, 0.62f, 0.38f}, 2.7f, {0.95f, 0.72f, 0.8f}, 0.05f, 0.9f, 0.7f, {1.f, 0.6f, 0.32f}, 5.6f, 18.f, 0.65f};
        case Time::Night:
            return {20.f, 35.f, {0.6f, 0.7f, 1.f}, 0.4f, {0.4f, 0.5f, 0.95f}, 0.06f, 0.9f, 1.f, {0.86f, 0.9f, 1.f}, 6.f, 1.1f, 0.06f};
    }
    return lookOf(Time::Day);
}

void Sky::initialize(
    Bamboo::EntityHandle sun, Bamboo::EntityHandle sky, Bamboo::MaterialHandle material, const Maps &maps, Time time
) {
    m_sun = sun;
    m_sky = sky;
    m_material = material;
    m_maps = maps;
    m_from = m_to = time;
    m_progress = 1.f;
    m_mapSwapped = true;
    // How the sky goes from one time to another is looked at without hurrying: NEVERLAND_SKY_SECONDS
    // is how long a change takes then.
    m_seconds = TRANSITION;
    if (const char *seconds = std::getenv("NEVERLAND_SKY_SECONDS")) { m_seconds = std::fmax(0.1f, static_cast<float>(std::atof(seconds))); }
    if (m_maps[static_cast<size_t>(time)].id()) { Bamboo::SkyComponentAPI::setEnvironmentMap(m_sky, m_maps[static_cast<size_t>(time)]); }
    showMaps();
    apply(momentAt(1.f), 1.f);
}

void Sky::set(Time time) {
    if (time == m_to && m_progress >= 1.f) { return; }
    // A change of mind on the way: the sky goes on from the time it was turning into.
    if (m_progress < 1.f && !m_mapSwapped && m_maps[static_cast<size_t>(m_to)].id()) {
        Bamboo::SkyComponentAPI::setEnvironmentMap(m_sky, m_maps[static_cast<size_t>(m_to)]);
    }
    m_from = m_to;
    m_to = time;
    m_progress = 0.f;
    m_mapSwapped = false;
    showMaps();
}

// The sky shows the map of the time that goes, and over it the map of the time that comes.
void Sky::showMaps() {
    if (!m_material.id()) { return; }
    const Bamboo::TextureHandle from = m_maps[static_cast<size_t>(m_progress >= 1.f ? m_to : m_from)];
    const Bamboo::TextureHandle to = m_maps[static_cast<size_t>(m_to)];
    if (from.id()) { Bamboo::MaterialAPI::setTexture(m_material, "skyTexture", from); }
    if (to.id()) { Bamboo::MaterialAPI::setTexture(m_material, "nextTexture", to); }
}

Sky::Moment Sky::momentAt(float progress) const {
    const Look a = lookOf(m_from), b = lookOf(m_to);
    const float t = smooth(progress);
    Moment moment;
    // The air turns from one time into the other all the way.
    Look &look = moment.look;
    look = b;
    look.ambientColor = glm::mix(a.ambientColor, b.ambientColor, t);
    look.ambientIntensity = mix(a.ambientIntensity, b.ambientIntensity, t);
    look.environment = mix(a.environment, b.environment, t);
    look.night = mix(a.night, b.night, t);
    look.skyLight = mix(a.skyLight, b.skyLight, t);

    const bool fromNight = m_from == Time::Night, toNight = m_to == Time::Night;
    const glm::vec3 placeA = toward(a.azimuth, a.elevation), placeB = toward(b.azimuth, b.elevation);
    // One sun going on through the day: from where it is to where the later time has it.
    const bool onward = !fromNight && !toNight && static_cast<int>(m_to) >= static_cast<int>(m_from);
    if (onward) {
        moment.body = arc(placeA, placeB, t);
        look.sunColor = glm::mix(a.sunColor, b.sunColor, t);
        look.sunIntensity = mix(a.sunIntensity, b.sunIntensity, t);
        look.bodyColor = glm::mix(a.bodyColor, b.bodyColor, t);
        look.bodySize = mix(a.bodySize, b.bodySize, t);
        look.bodyIntensity = mix(a.bodyIntensity, b.bodyIntensity, t);
        return moment;
    }
    // One goes down, then the other comes up: the sun and the moon, or — from an evening to a
    // morning — the sun of one day and of the next, with a night passing between them.
    const bool first = progress < 0.5f;
    const float half = smooth(first ? progress * 2.f : progress * 2.f - 1.f);
    const Look &own = first ? a : b;
    look.sunColor = own.sunColor;
    look.sunIntensity = own.sunIntensity;
    look.bodyColor = own.bodyColor;
    look.bodySize = own.bodySize;
    look.bodyIntensity = own.bodyIntensity;
    moment.moon = first ? fromNight : toNight;
    if (first) {
        // The moon goes down where it stands, the sun in the west.
        moment.body = arc(placeA, toward(fromNight ? a.azimuth : WEST, DOWN), half);
    } else {
        // The moon comes up where it will stand; the sun in the east, and climbs to its place.
        moment.body = arc(toward(toNight ? b.azimuth : EAST, DOWN), placeB, half);
    }
    if (!fromNight && !toNight) { moment.skyDip = std::sin(progress * 3.14159265f); }
    return moment;
}

void Sky::update(float deltaTime) {
    if (m_progress >= 1.f) { return; }
    m_progress = std::fmin(1.f, m_progress + deltaTime / m_seconds);
    // The light of the sky is baked from one map: it is the map of the time that comes from the
    // middle on (apply carries the brightness over the change).
    if (!m_mapSwapped && m_progress >= 0.5f) {
        m_mapSwapped = true;
        const Bamboo::TextureHandle map = m_maps[static_cast<size_t>(m_to)];
        if (map.id()) { Bamboo::SkyComponentAPI::setEnvironmentMap(m_sky, map); }
    }
    if (m_progress >= 1.f) { showMaps(); }
    apply(momentAt(m_progress), m_progress);
}

void Sky::apply(const Moment &moment, float progress) {
    const Look &look = moment.look;
    // The sun lights the island while it is over the horizon; going down, its light goes.
    const float up = glm::smoothstep(-0.02f, 0.12f, moment.body.y);
    const float sunIntensity = look.sunIntensity * up;
    const float dim = 1.f - 0.6f * moment.skyDip;
    m_night = std::fmin(1.f, look.night + 0.5f * moment.skyDip);
    // The sky of the night is dark itself; the sun falls on a side at a slant, or not at all.
    m_light = look.ambientColor * (0.5f * look.environment * dim * (1.f - 0.85f * look.night)) + look.sunColor * (0.17f * sunIntensity);
    if (m_sun.isValid()) {
        // The light goes from the sun to the island (the forward of a light is −Z): turned to
        // where the sun is, and never from under the horizon — a sun that is down gives none.
        const float elevation = std::fmax(glm::degrees(std::asin(glm::clamp(moment.body.y, -1.f, 1.f))), 3.f);
        const float azimuth = glm::degrees(std::atan2(moment.body.z, moment.body.x));
        const glm::quat q = glm::angleAxis(glm::radians(90.f - azimuth), glm::vec3(0, 1, 0)) *
                            glm::angleAxis(glm::radians(-elevation), glm::vec3(1, 0, 0));
        Bamboo::TransformComponentAPI::setRotation(m_sun, Bamboo::Quat(q.x, q.y, q.z, q.w));
        Bamboo::DirectionalLightComponentAPI::setColor(m_sun, Bamboo::Color(look.sunColor.x, look.sunColor.y, look.sunColor.z, 1.f));
        Bamboo::DirectionalLightComponentAPI::setIntensity(m_sun, sunIntensity);
    }
    Bamboo::SkyComponentAPI::setAmbientColor(m_sky, Bamboo::Color(look.ambientColor.x, look.ambientColor.y, look.ambientColor.z, 1.f));
    Bamboo::SkyComponentAPI::setAmbientIntensity(m_sky, look.ambientIntensity);

    // The light of the sky comes from one map, and the map changes in the middle. The exposure
    // carries the brightness over: toward the change the map that goes is brought to the light
    // both give on average, and the map that comes starts from there.
    const Look a = lookOf(m_from), b = lookOf(m_to);
    const float lightA = a.environment * a.skyLight, lightB = b.environment * b.skyLight;
    const float middle = 0.5f * (lightA + lightB);
    float exposure = b.environment;
    if (progress < 1.f && lightA > 0.f && lightB > 0.f) {
        exposure = progress < 0.5f ? a.environment * mix(1.f, middle / lightA, smooth(progress * 2.f))
                                   : b.environment * mix(middle / lightB, 1.f, smooth(progress * 2.f - 1.f));
    }
    Bamboo::SkyComponentAPI::setEnvironmentIntensity(m_sky, exposure * dim);

    if (m_material.id()) {
        namespace Material = Bamboo::MaterialAPI;
        Material::setFloat(m_material, "blend", progress >= 1.f ? 0.f : smooth(progress));
        Material::setFloat(m_material, "exposure", look.environment * dim);
        Material::setColor(m_material, "bodyDirection", Bamboo::Color(moment.body.x, moment.body.y, moment.body.z, moment.moon ? 1.f : 0.f));
        Material::setColor(m_material, "bodyColor", Bamboo::Color(look.bodyColor.x, look.bodyColor.y, look.bodyColor.z, 1.f));
        Material::setFloat(m_material, "bodySize", look.bodySize);
        Material::setFloat(m_material, "bodyIntensity", look.bodyIntensity);
    }
}

} // namespace nl
