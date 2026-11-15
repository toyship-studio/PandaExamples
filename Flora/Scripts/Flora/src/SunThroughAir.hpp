#pragma once

#include <Bamboo/Bamboo.hpp>
#include <Bamboo/Script.hpp>

#include <glm/glm.hpp>

// The sun of Flora through the air of its sky (Assets/Sky/air.hlsli): the light that reaches the
// ground is the light of the sun above the air less what the air took on the way down — almost
// white high in the sky, warm and dim low over the horizon, none once the disc has set. The script
// gives the light of its entity that color whenever the sun has turned or the haze of the sky has
// changed; the intensity of the light stays the strength of the sun, which the sky takes for its
// own light (a sky of the night still glows over a sun that has set). On the sun of the world,
// with the material of the sky. Scripts run in Play: in the editor the light shows the color its
// world gives it — the one the script would give it there.
class SunThroughAir final : public Bamboo::Script {
public:
    Bamboo::MaterialHandle sky; // the material of the sky (Assets/Sky/air.mat): its haze

    PANDA_FIELDS_BEGIN(SunThroughAir)
    PANDA_FIELD(sky)
    PANDA_FIELDS_END

    void update(float deltaTime) override;

private:
    glm::vec3 m_toSun = glm::vec3(0.f);
    float m_haze = -1.f; // none applied yet
};

REGISTER_SCRIPT(SunThroughAir)
