#include "MainMenu.hpp"

#include "Game/Run.hpp"

#include <Bamboo/ApplicationAPI.hpp>
#include <Bamboo/Input.hpp>
#include <Bamboo/Logger.hpp>
#include <Bamboo/WorldAPI.hpp>

#include <algorithm>
#include <cstdio>

using namespace Bamboo;
using namespace PandaUI;

namespace {
    std::string clock(float seconds) {
        const int whole = static_cast<int>(seconds);
        char text[16];
        std::snprintf(text, sizeof(text), "%d:%02d", whole / 60, whole % 60);
        return text;
    }
} // namespace

void MainMenu::start() {
    pf::Theme::useFont(titleFont);
    m_window = Window::main();
    if (!m_window.isValid()) {
        LOG_ERROR("The menu has no window to be shown in");
        return;
    }
    show(Page::Home);
}

void MainMenu::shutdown() {
    m_lines.clear();
    if (m_window.isValid()) { m_window.setRootView(nullptr); }
}

WorldHandle MainMenu::world(int level) const {
    return level == 0 ? level1 : level == 1 ? level2 : level3;
}

void MainMenu::enter(int level) {
    m_enter = level;
}

void MainMenu::show(Page page) {
    m_page = page;
    m_lines.clear();
    m_width = static_cast<float>(ApplicationAPI::getWidth());
    m_height = static_cast<float>(ApplicationAPI::getHeight());
    const float scale = pf::Theme::scale();
    const pf::Progress &progress = pf::Progress::get();
    const auto turnTo = [this](Page next) {
        return [this, next] {
            m_wanted = next;
            m_turn = true;
        };
    };

    auto root = std::make_shared<View>();
    root->setBackgroundColor(pf::Theme::CLEAR);
    root->layout().setWidth(Length::percent(100.f));
    root->layout().setHeight(Length::percent(100.f));
    root->layout().setFlexDirection(FlexDirection::Row);

    // The night gathers at the side the words are on; the fire burns in the rest of the picture.
    // A tall view (a phone held upright) gives the words its whole width.
    const bool tall = m_height > m_width;
    auto side = pf::Theme::stack(FlexDirection::Column, 8.f);
    side->setBackgroundColor(pf::Theme::faded(pf::Theme::NIGHT, tall ? 0.62f : 0.78f));
    side->layout().setWidth(tall ? Length::percent(100.f) : Length::points(std::max(500.f * scale, m_width * 0.4f)));
    side->layout().setHeight(Length::percent(100.f));
    side->layout().setPadding(Edge::Horizontal, 46.f * scale);
    side->layout().setPadding(Edge::Vertical, 44.f * scale);
    if (!tall) {
        side->surface().setBorderWidth(1.f);
        side->surface().setBorderColor(pf::Theme::faded(pf::Theme::RULE, 0.5f));
    }

    side->addSubview(pf::Theme::spacer());
    side->addSubview(pf::Theme::label("THE WITHERED", pf::Theme::title(34.f), pf::Theme::BONE, 7.f));
    side->addSubview(pf::Theme::label("WOOD", pf::Theme::title(62.f), pf::Theme::GOLD, 12.f));
    auto told = pf::Theme::label("A TALE TOLD BY FIRELIGHT", pf::Theme::print(11.f, FontWeight::Medium), pf::Theme::ASH, 3.5f);
    told->layout().setMargin(Edge::Bottom, 14.f * scale);
    side->addSubview(told);
    side->addSubview(pf::Theme::rule());

    auto lines = pf::Theme::stack(FlexDirection::Column, 0.f);
    lines->layout().setMargin(Edge::Top, 10.f * scale);
    lines->layout().setWidth(Length::percent(100.f));
    const auto line = [&](const std::string &word, const std::string &detail, std::function<void()> onTap) {
        auto button = m_lines.add(word, std::move(onTap));
        button->setDetail(detail);
        lines->addSubview(button);
        return button;
    };

    switch (page) {
        case Page::Home:
            if (progress.begun()) {
                line("Go on", std::string("Chapter ") + pf::levelNumeral(progress.lastLevel()), [this, &progress] { enter(progress.lastLevel()); });
                line("A new journey", "", turnTo(Page::Anew));
            } else {
                line("Begin the journey", "", [this] { enter(0); });
            }
            line("Chapters", "", turnTo(Page::Chapters));
            line("Leave", "", [] { ApplicationAPI::quit(); });
            break;
        case Page::Chapters:
            for (int level = 0; level < pf::LEVEL_COUNT; level++) {
                const pf::Record &record = progress.record(level);
                const bool open = level < progress.unlocked();
                std::string detail = "Sealed";
                if (open) {
                    detail = record.cleared ? std::to_string(record.coins) + " / " + std::to_string(record.coinsOf) + "   " + clock(record.time) : "Not walked yet";
                }
                auto button = line(std::string(pf::levelNumeral(level)) + "   " + pf::levelTitle(level), detail, [this, level] { enter(level); });
                button->setSealed(!open);
            }
            line("Back", "", turnTo(Page::Home));
            break;
        case Page::Anew: {
            auto warning = pf::Theme::label("What was won will be forgotten.", pf::Theme::print(14.f), pf::Theme::ASH, 0.4f);
            warning->layout().setMargin(Edge::Bottom, 6.f * scale);
            lines->addSubview(warning);
            line("Back", "", turnTo(Page::Home));
            line("Begin anew", "", [this] {
                pf::Progress::get().forget();
                enter(0);
            });
            break;
        }
    }
    side->addSubview(lines);
    side->addSubview(pf::Theme::spacer());
    auto keys = pf::Theme::label("ARROWS  ·  ENTER", pf::Theme::print(10.f, FontWeight::Medium), pf::Theme::faded(pf::Theme::ASH, 0.7f), 3.f);
    side->addSubview(keys);

    root->addSubview(side);
    m_window.setRootView(root);
}

void MainMenu::update(float) {
    if (!m_window.isValid()) { return; }
    m_lines.update();
    if (Bamboo::Input::isKeyJustPressed(Bamboo::Key::ESCAPE) && m_page != Page::Home) {
        m_wanted = Page::Home;
        m_turn = true;
    }
    // The view was resized (a window, a phone turned): the page is laid out for it again.
    const float width = static_cast<float>(ApplicationAPI::getWidth());
    const float height = static_cast<float>(ApplicationAPI::getHeight());
    if (!m_turn && (width != m_width || height != m_height)) {
        m_wanted = m_page;
        m_turn = true;
    }
    if (m_enter >= 0) {
        const WorldHandle next = world(m_enter);
        m_enter = -1;
        if (next.isValid()) {
            m_lines.clear();
            m_window.setRootView(nullptr);
            WorldAPI::load(next);
            return;
        }
        LOG_ERROR("The menu has no world for that chapter: set the level fields of MainMenu");
    }
    if (m_turn) {
        m_turn = false;
        show(m_wanted);
    }
}

REGISTER_SCRIPT(MainMenu)
