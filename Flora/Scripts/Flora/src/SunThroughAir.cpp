#include "SunThroughAir.hpp"

#include <Bamboo/Assets/MaterialAPI.hpp>
#include <Bamboo/Components/DirectionalLightComponentAPI.hpp>
#include <Bamboo/Components/TransformComponentAPI.hpp>

#include <glm/gtc/quaternion.hpp>

#include <algorithm>
#include <cmath>

namespace {

// The air of the Earth, kilometers: the numbers of Assets/Sky/air.hlsli, where they are told about.
constexpr double GROUND = 6360.0;
constexpr double TOP = 6460.0;
const glm::dvec3 RAYLEIGH(5.802e-3, 13.558e-3, 33.1e-3);
constexpr double RAYLEIGH_HEIGHT = 8.0;
constexpr double MIE_SCATTERING = 3.996e-3;
constexpr double MIE_ABSORPTION = 4.40e-3;
constexpr double MIE_HEIGHT = 1.2;
const glm::dvec3 OZONE(0.650e-3, 1.881e-3, 0.085e-3);
constexpr double OZONE_CENTER = 25.0;
constexpr double OZONE_HALF_WIDTH = 15.0;
constexpr double EYE_HEIGHT = 0.2;      // AIR_EYE_HEIGHT
constexpr double SUN_ABOVE = 1.1414840; // AIR_SUN_ABOVE
constexpr double SUN_RADIUS = 0.004625; // AIR_SUN_RADIUS

// What the air leaves of the sun at the eye: `sine` — of the height of the sun over the horizon.
glm::dvec3 throughAir(double sine, double haze) {
    const double r = GROUND + EYE_HEIGHT;
    const double toTop = -r * sine + std::sqrt(std::max(r * r * (sine * sine - 1.0) + TOP * TOP, 0.0));
    constexpr int STEPS = 48;
    const double stride = toTop / STEPS;
    double molecules = 0.0;
    double particles = 0.0;
    double ozone = 0.0;
    for (int index = 0; index < STEPS; ++index) {
        const double along = (index + 0.5) * stride;
        const double height = std::max(std::sqrt(r * r + along * along + 2.0 * r * sine * along) - GROUND, 0.0);
        molecules += std::exp(-height / RAYLEIGH_HEIGHT) * stride;
        particles += std::exp(-height / MIE_HEIGHT) * stride;
        ozone += std::max(1.0 - std::abs(height - OZONE_CENTER) / OZONE_HALF_WIDTH, 0.0) * stride;
    }
    const glm::dvec3 depth = RAYLEIGH * molecules + glm::dvec3((MIE_SCATTERING + MIE_ABSORPTION) * haze * particles) + OZONE * ozone;
    // The disc goes behind the land over its own height.
    const double shown = glm::smoothstep(-SUN_RADIUS, SUN_RADIUS, std::asin(sine));
    return glm::exp(-depth) * (shown * SUN_ABOVE);
}

// The color of a light is written as the eye sees it (sRGB); the air acts on the light itself.
float toSrgb(double linear) {
    linear = std::max(linear, 0.0);
    return static_cast<float>(linear <= 0.0031308 ? linear * 12.92 : 1.055 * std::pow(linear, 1.0 / 2.4) - 0.055);
}

} // namespace

void SunThroughAir::update(float) {
    const Bamboo::EntityHandle sun = getEntity();
    // A light shines along the -Z of its entity, the sun is the other way. The rotation is that of
    // the entity in its parent: the sun of a world stands under its root, which does not turn.
    const Bamboo::Quat rotation = Bamboo::TransformComponentAPI::getRotation(sun);
    const glm::vec3 toSun = glm::quat(rotation.w, rotation.x, rotation.y, rotation.z) * glm::vec3(0.f, 0.f, 1.f);
    const float haze = sky.id() != 0 ? std::max(Bamboo::MaterialAPI::getFloat(sky, "haze", 1.f), 0.f) : 1.f;
    if (haze == m_haze && glm::distance(toSun, m_toSun) < 1.0e-5f) { return; }
    m_toSun = toSun;
    m_haze = haze;
    const glm::dvec3 light = throughAir(glm::clamp(static_cast<double>(toSun.y), -1.0, 1.0), haze);
    Bamboo::DirectionalLightComponentAPI::setColor(sun, Bamboo::Color(toSrgb(light.x), toSrgb(light.y), toSrgb(light.z), 1.f));
}
