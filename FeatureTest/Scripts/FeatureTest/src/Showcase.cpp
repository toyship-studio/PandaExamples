#include "Showcase.hpp"

#include <Bamboo/Components/DirectionalLightComponentAPI.hpp>
#include <Bamboo/Components/SkyComponentAPI.hpp>
#include <Bamboo/Input.hpp>

#include <algorithm>
#include <cmath>

using Bamboo::Input;
using Bamboo::Key;

void Showcase::start() {
    m_guide = std::make_shared<Guide>();
    m_guide->onStep = [this](int step) { showView(m_view + step); };
    m_guide->onLight = [this](int index) { showLight(index); };
    m_guide->onDrag = [this](PandaUI::Point way) { m_orbit.turn(-way.x * 0.005f, -way.y * 0.005f); };
    m_guide->onScroll = [this](float points) { m_orbit.zoom(std::exp(-points * 0.005f)); };
    PandaUI::Window::main().setRootView(m_guide);
    showView(0);
}

void Showcase::shutdown() {
    PandaUI::Window::main().setRootView(nullptr);
}

void Showcase::update(float deltaTime) {
    for (int i = 0; i < int(views.size()) && i < 9; i++) {
        if (Input::isKeyJustPressed(Key(int(Key::KEY_1) + i))) { showView(i); }
    }
    if (Input::isKeyJustPressed(Key::RIGHT)) { showView(m_view + 1); }
    if (Input::isKeyJustPressed(Key::LEFT)) { showView(m_view - 1); }
    if (Input::isKeyJustPressed(Key::L)) { showLight(m_light + 1); }
    m_orbit.move(getEntity(), deltaTime);
}

void Showcase::showView(int index) {
    const int count = int(views.size());
    if (count == 0) { return; }
    m_view = (index + count) % count;
    m_orbit.lookFrom(views[m_view]);
    m_guide->showStop(m_view);
}

void Showcase::showLight(int index) {
    const int count = int(std::min(skies.size(), suns.size()));
    if (count == 0) { return; }
    m_light = (index + count) % count;
    // The main sky and the main sun light the world, the others wait for their turn.
    Bamboo::SkyComponentAPI::setMain(skies[m_light]);
    Bamboo::DirectionalLightComponentAPI::setMain(suns[m_light]);
    m_guide->showLight(m_light);
}
