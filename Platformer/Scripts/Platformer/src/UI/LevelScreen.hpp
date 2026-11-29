#pragma once

#include "Game/Run.hpp"
#include "UI/Theme.hpp"

#include <PandaUI/PandaUI.hpp>

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace pf {

// What the screen shows over a chapter: the hearts of the knight and his coins, the name of the
// chapter as it begins, a line when something is worth saying, the dark of a fall — and a card
// over all of it when the game stands still: the rest by the road (a pause) and the end of the
// chapter.
class LevelScreen final {
public:
    struct Line {
        std::string word;
        std::string detail;
        std::function<void()> onTap;
    };

    void open(std::function<void()> onPause);
    void close();

    // Once a frame.
    void update(const Run &run, float deltaTime);

    // A card with a title, a few lines of print and the lines to choose from.
    void showCard(const std::string &title, const std::vector<std::string> &print, std::vector<Line> lines);
    void hideCard();
    bool hasCard() const {
        return m_card != nullptr;
    }

private:
    PandaUI::Window m_window;
    std::shared_ptr<PandaUI::View> m_root;
    std::vector<std::shared_ptr<PandaUI::Panel>> m_hearts;
    std::shared_ptr<PandaUI::Label> m_coins;
    std::shared_ptr<PandaUI::Label> m_numeral;
    std::shared_ptr<PandaUI::Label> m_title;
    std::shared_ptr<PandaUI::Label> m_notice;
    std::shared_ptr<PandaUI::Panel> m_dark;
    std::shared_ptr<PandaUI::Label> m_darkWords;
    std::shared_ptr<PandaUI::View> m_card;
    MenuList m_lines;
    float m_age = 0.f; // seconds the chapter is shown
};

} // namespace pf
