#include "LevelDirector.hpp"

#include "Game/Run.hpp"

#include <Bamboo/Components/TransformComponentAPI.hpp>
#include <Bamboo/Input.hpp>
#include <Bamboo/WorldAPI.hpp>

#include <cstdio>

using namespace Bamboo;

namespace {
    std::string clock(float seconds) {
        const int whole = static_cast<int>(seconds);
        char text[16];
        std::snprintf(text, sizeof(text), "%d:%02d", whole / 60, whole % 60);
        return text;
    }
} // namespace

void LevelDirector::start() {
    pf::Theme::useFont(titleFont);
    const Vec3 from = player.isValid() ? TransformComponentAPI::getPosition(player) : Vec3();
    pf::Run::now().begin(level, static_cast<int>(WorldAPI::findAllByTag("Coin").size()), from);
    pf::Progress::get().entered(level);
    m_screen.open([this] {
        if (pf::Run::now().playing()) { rest(); }
    });
}

void LevelDirector::shutdown() {
    m_screen.close();
}

void LevelDirector::rest() {
    pf::Run &run = pf::Run::now();
    run.phase = pf::Phase::Paused;
    m_screen.showCard(
        "A Rest by the Road", {std::string("Chapter ") + pf::levelNumeral(run.level) + "  ·  " + pf::levelTitle(run.level)},
        {
            {"Go on", "", [this] { goOn(); }},
            {"Begin the chapter anew", "", [this] { leaveFor(thisWorld); }},
            {"Leave the wood", "", [this] { leaveFor(menuWorld); }},
        }
    );
}

void LevelDirector::goOn() {
    m_screen.hideCard();
    pf::Run::now().phase = pf::Phase::Playing;
}

void LevelDirector::finish() {
    m_finished = true;
    pf::Run &run = pf::Run::now();
    pf::Progress::get().cleared(run.level, run.coins, run.coinsOf, run.time);
    std::vector<std::string> print = {
        std::string("Coins   ") + std::to_string(run.coins) + " of " + std::to_string(run.coinsOf),
        std::string("Time   ") + clock(run.time),
        run.falls == 0 ? std::string("Not one fall") : std::string("Falls   ") + std::to_string(run.falls),
    };
    std::vector<pf::LevelScreen::Line> lines;
    const bool last = run.level + 1 >= pf::LEVEL_COUNT || !nextWorld.isValid();
    if (!last) {
        lines.push_back({"Walk on", std::string("Chapter ") + pf::levelNumeral(run.level + 1), [this] { leaveFor(nextWorld); }});
    }
    lines.push_back({"Walk it again", "", [this] { leaveFor(thisWorld); }});
    lines.push_back({last ? "Back to the fire" : "Leave the wood", "", [this] { leaveFor(menuWorld); }});
    m_screen.showCard(last ? "The Wood Lies Quiet" : "The Way Is Open", print, std::move(lines));
}

// A world is opened between two frames: a line of a card only says which.
void LevelDirector::leaveFor(WorldHandle world) {
    if (!world.isValid()) { return; }
    m_leaving = world;
    m_leave = true;
}

void LevelDirector::update(float deltaTime) {
    pf::Run &run = pf::Run::now();
    if (run.playing()) { run.time += deltaTime; }
    run.noticeLeft = std::max(0.f, run.noticeLeft - deltaTime);

    if (Input::isKeyJustPressed(Key::ESCAPE) || Input::isKeyJustPressed(Key::P)) {
        if (run.phase == pf::Phase::Playing) {
            rest();
        } else if (run.phase == pf::Phase::Paused) {
            goOn();
        }
    }
    if (run.phase == pf::Phase::Cleared && !m_finished) { finish(); }
    m_screen.update(run, deltaTime);

    if (m_leave) {
        m_leave = false;
        m_screen.close();
        WorldAPI::load(m_leaving);
    }
}

// After everything that changes the run in a frame.
REGISTER_SCRIPT(LevelDirector, 300)
