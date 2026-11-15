#pragma once

#include "Guide.hpp"
#include "Orbit.hpp"

#include <Bamboo/Bamboo.hpp>
#include <Bamboo/Script.hpp>

#include <memory>
#include <vector>

// On the camera: takes it from one view of the stage to the next and changes the light.
class Showcase final : public Bamboo::Script {
public:
    std::vector<Bamboo::EntityHandle> views; // where the camera stands and looks
    std::vector<Bamboo::EntityHandle> skies; // a light is a sky …
    std::vector<Bamboo::EntityHandle> suns;  // … and the sun of it

    PANDA_FIELDS_BEGIN(Showcase)
    PANDA_FIELD(views)
    PANDA_FIELD(skies)
    PANDA_FIELD(suns)
    PANDA_FIELDS_END

    void start() override;
    void update(float deltaTime) override;
    void shutdown() override;

private:
    void showView(int index);
    void showLight(int index);

    Orbit m_orbit;
    std::shared_ptr<Guide> m_guide;
    int m_view = 0;
    int m_light = 0;
};

REGISTER_SCRIPT(Showcase)
