#pragma once

#include <Bamboo/Base.hpp>

#include <glm/glm.hpp>

#include <array>

namespace nl {

// The time of day of the island: morning, day, evening or night. A time is a look — the map of
// the sky, where the sun stands (at night the moon), the color and the strength of its light,
// the light of the sky, how bright the lamps are.
//
// Another time comes over a few seconds, and the sky shows how: the sun is a disc in the sky
// (Assets/Shaders/sky) that stands where the light of the world comes from, and it goes there —
// from the morning to the day it climbs over the top of the sky, to the night it sets and the
// moon rises, and from an evening to a morning a night passes: the sun goes down in the west
// and comes up in the east. The map of the sky turns into the next one meanwhile, and the light
// the sky gives is carried from one map to the other without a step, so the island is never
// dark between two times of the day — only while a night passes.
class Sky final {
public:
    enum class Time : uint8_t { Morning = 0, Day = 1, Evening = 2, Night = 3 };
    static constexpr int TIMES = 4;
    using Maps = std::array<Bamboo::TextureHandle, TIMES>;

    // `sky` — the entity of the sky of the world: its environment map and its ambient light follow
    // the time. `material` — the material of the sky (Assets/Materials/sky.mat): the game gives it
    // the maps and the place of the sun.
    void initialize(
        Bamboo::EntityHandle sun, Bamboo::EntityHandle sky, Bamboo::MaterialHandle material, const Maps &maps, Time time
    );
    void set(Time time); // over a few seconds
    Time time() const {
        return m_to;
    }
    void update(float deltaTime);
    // 0 by day, 1 at night: the lamps follow it.
    float night() const {
        return m_night;
    }
    // About the light on a thing under the open sky now — the sky and the sun on it, in their
    // colors —, for what the shader of the blocks does not light: the chips of a broken block.
    glm::vec3 light() const {
        return m_light;
    }

private:
    struct Look {
        float azimuth, elevation; // of the sun (the moon at night), degrees
        glm::vec3 sunColor;
        float sunIntensity;
        glm::vec3 ambientColor;
        float ambientIntensity;
        float environment;
        float night;
        // The disc in the sky: its color, how wide it is (degrees) and how bright.
        glm::vec3 bodyColor;
        float bodySize;
        float bodyIntensity;
        // How much light the map of this time gives, the day as 1 (Tools/make_sky.py prints it).
        float skyLight;
    };
    // What shows at a moment between two times.
    struct Moment {
        Look look;           // the light, the air and the disc
        glm::vec3 body{0.f}; // toward the sun or the moon
        bool moon = false;
        float skyDip = 0.f;  // 0..1: a night passing darkens the sky
    };
    static Look lookOf(Time time);
    Moment momentAt(float progress) const;
    void apply(const Moment &moment, float progress);
    void showMaps();

    Bamboo::EntityHandle m_sun;
    Bamboo::EntityHandle m_sky;
    Bamboo::MaterialHandle m_material;
    Maps m_maps{};
    Time m_from = Time::Day, m_to = Time::Day;
    float m_progress = 1.f;
    float m_seconds = 2.5f; // how long a change of the time takes
    bool m_mapSwapped = true;
    float m_night = 0.f;
    glm::vec3 m_light{1.f};
};

} // namespace nl
