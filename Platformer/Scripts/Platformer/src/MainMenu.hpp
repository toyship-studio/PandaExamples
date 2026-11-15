#pragma once

#include "UI/Theme.hpp"

#include <Bamboo/Bamboo.hpp>
#include <Bamboo/Script.hpp>

#include <PandaUI/PandaUI.hpp>

// The first screen of the game: its name over a fire in the night wood, and the lines of the
// menu — go on with the journey, begin a new one, choose a chapter among those reached, leave.
// The arrows (or W and S) and Enter work as the pointer does; Escape goes back a page.
//
// `level1`..`level3` are the worlds of the chapters, `titleFont` the font of the tale.
class MainMenu final : public Bamboo::Script {
public:
    void start() override;
    void update(float deltaTime) override;
    void shutdown() override;

    Bamboo::WorldHandle level1;
    Bamboo::WorldHandle level2;
    Bamboo::WorldHandle level3;
    Bamboo::FontHandle titleFont;

    PANDA_FIELDS_BEGIN(MainMenu)
    PANDA_FIELD(level1)
    PANDA_FIELD(level2)
    PANDA_FIELD(level3)
    PANDA_FIELD(titleFont)
    PANDA_FIELDS_END

private:
    enum class Page { Home, Chapters, Anew };

    void show(Page page);
    void enter(int level);
    Bamboo::WorldHandle world(int level) const;

    PandaUI::Window m_window;
    pf::MenuList m_lines;
    Page m_page = Page::Home;
    Page m_wanted = Page::Home;
    bool m_turn = false;  // another page is asked for: shown when this frame is over
    int m_enter = -1;     // the chapter to open when this frame is over
    float m_width = 0.f;  // of the view the page was laid out for
    float m_height = 0.f;
};
