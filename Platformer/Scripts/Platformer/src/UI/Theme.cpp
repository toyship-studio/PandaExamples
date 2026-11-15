#include "UI/Theme.hpp"

#include <Bamboo/ApplicationAPI.hpp>
#include <Bamboo/Input.hpp>
#include <Bamboo/UI/FontAPI.hpp>

#include <algorithm>

namespace pf {

using namespace PandaUI;

namespace {
    FontFamily s_family{};
    bool s_hasFamily = false;
} // namespace

namespace Theme {

    Color faded(Color color, float alpha) {
        return Color(color.r, color.g, color.b, color.a * std::clamp(alpha, 0.f, 1.f));
    }

    void useFont(Bamboo::FontHandle font) {
        s_hasFamily = font.isValid();
        if (s_hasFamily) { s_family = Bamboo::UI::registerFont(font); }
    }

    Font title(float size) {
        return s_hasFamily ? Font(size * scale(), FontWeight::Regular, s_family) : Font(size * scale(), FontWeight::Bold);
    }

    Font print(float size, FontWeight weight) {
        return Font(size * scale(), weight);
    }

    float scale() {
        const float width = static_cast<float>(Bamboo::ApplicationAPI::getWidth());
        const float height = static_cast<float>(Bamboo::ApplicationAPI::getHeight());
        if (width <= 0.f || height <= 0.f) { return 1.f; }
        return std::clamp(std::min(width / 1100.f, height / 700.f), 0.66f, 1.25f);
    }

    std::shared_ptr<Label> label(const std::string &text, Font font, Color color, float spacing) {
        auto l = std::make_shared<Label>(text);
        l->setFont(font);
        l->setTextColor(color);
        if (spacing != 0.f) { l->setLetterSpacing(spacing * scale()); }
        l->setUserInteractionEnabled(false);
        return l;
    }

    std::shared_ptr<Panel> stack(FlexDirection direction, float gap) {
        auto panel = std::make_shared<Panel>();
        panel->setBackgroundColor(CLEAR);
        panel->setUserInteractionEnabled(true);
        panel->layout().setFlexDirection(direction);
        panel->layout().setGap(gap * scale());
        return panel;
    }

    std::shared_ptr<View> rule() {
        auto row = stack(FlexDirection::Row, 8.f);
        row->layout().setAlignItems(Align::Center);
        row->layout().setWidth(Length::percent(100.f));
        const auto line = [] {
            auto panel = std::make_shared<Panel>();
            panel->setBackgroundColor(RULE);
            panel->layout().setHeight(Length::points(1.f));
            panel->layout().setFlexGrow(1.f);
            return panel;
        };
        auto stone = std::make_shared<Panel>();
        stone->setBackgroundColor(GOLD);
        stone->layout().setWidth(Length::points(5.f));
        stone->layout().setHeight(Length::points(5.f));
        stone->layout().setFlexShrink(0.f);
        row->addSubview(line());
        row->addSubview(stone);
        row->addSubview(line());
        return row;
    }

    std::shared_ptr<Panel> spacer() {
        auto panel = std::make_shared<Panel>();
        panel->setBackgroundColor(CLEAR);
        panel->layout().setFlexGrow(1.f);
        return panel;
    }

    void fill(View &view) {
        view.layout().setPositionType(PositionType::Absolute);
        view.layout().setPosition(Edge::Left, Length::points(0.f));
        view.layout().setPosition(Edge::Top, Length::points(0.f));
        view.layout().setWidth(Length::percent(100.f));
        view.layout().setHeight(Length::percent(100.f));
    }

} // namespace Theme

MenuButton::MenuButton(const std::string &text, std::function<void()> onTap)
    : m_onTap(std::move(onTap)) {
    const float scale = Theme::scale();
    setBackgroundColor(Theme::CLEAR);
    layout().setFlexDirection(FlexDirection::Row);
    layout().setAlignItems(Align::Center);
    layout().setGap(12.f * scale);
    layout().setHeight(Length::points(44.f * scale));
    layout().setWidth(Length::percent(100.f));
    layout().setFlexShrink(0.f);

    m_ember = std::make_shared<Panel>();
    m_ember->layout().setWidth(Length::points(7.f * scale));
    m_ember->layout().setHeight(Length::points(7.f * scale));
    m_ember->layout().setFlexShrink(0.f);
    m_ember->setUserInteractionEnabled(false);
    addSubview(m_ember);

    // The word, and under it what there is to say of it.
    auto words = Theme::stack(FlexDirection::Column, 3.f);
    words->setUserInteractionEnabled(false);
    words->layout().setFlexGrow(1.f);
    words->layout().setFlexShrink(1.f);
    m_word = Theme::label(text, Theme::title(20.f), Theme::BONE, 2.2f);
    words->addSubview(m_word);
    m_detail = Theme::label("", Theme::print(12.f), Theme::ASH, 0.6f);
    m_detail->layout().setDisplay(Display::None);
    words->addSubview(m_detail);
    addSubview(words);
    restyle();
}

void MenuButton::setDetail(const std::string &text) {
    m_detail->setText(text);
    m_detail->layout().setDisplay(text.empty() ? Display::None : Display::Flex);
    layout().setHeight(Length::points((text.empty() ? 44.f : 60.f) * Theme::scale()));
}

void MenuButton::setChosen(bool chosen) {
    if (m_chosen == chosen) { return; }
    m_chosen = chosen;
    restyle();
}

void MenuButton::setSealed(bool sealed) {
    m_sealed = sealed;
    restyle();
}

void MenuButton::tap() {
    if (!m_sealed && m_onTap) { m_onTap(); }
}

void MenuButton::performPrimaryAction() {
    tap();
}

void MenuButton::controlStateChanged(ControlState, ControlState) {
    restyle();
}

void MenuButton::restyle() {
    const bool burns = !m_sealed && (m_chosen || pointed());
    m_ember->setBackgroundColor(burns ? Theme::EMBER : Theme::CLEAR);
    Color word = Theme::BONE;
    if (m_sealed) {
        word = Theme::faded(Theme::ASH, 0.55f);
    } else if (isHighlighted()) {
        word = Theme::EMBER;
    } else if (burns) {
        word = Theme::GOLD;
    }
    m_word->setTextColor(word);
    m_detail->setTextColor(m_sealed ? Theme::faded(Theme::ASH, 0.55f) : Theme::ASH);
}

std::shared_ptr<MenuButton> MenuList::add(const std::string &text, std::function<void()> onTap) {
    auto button = std::make_shared<MenuButton>(text, std::move(onTap));
    m_buttons.push_back(button);
    if (m_chosen < 0) { choose(0); }
    return button;
}

void MenuList::clear() {
    m_buttons.clear();
    m_chosen = -1;
}

void MenuList::choose(int index) {
    m_chosen = index;
    for (int i = 0; i < static_cast<int>(m_buttons.size()); i++) { m_buttons[static_cast<size_t>(i)]->setChosen(i == index); }
}

// The next line that can be chosen, from `from` by steps of `by`; the lines go round.
int MenuList::step(int from, int by) const {
    const int count = static_cast<int>(m_buttons.size());
    int index = from;
    for (int i = 0; i < count; i++) {
        index = (index + by + count) % count;
        if (!m_buttons[static_cast<size_t>(index)]->sealed()) { return index; }
    }
    return from;
}

void MenuList::update() {
    if (m_buttons.empty()) { return; }
    using Bamboo::Input;
    using Bamboo::Key;
    // A line that became sealed, or was the first while sealed, gives the ember to the next one.
    if (m_chosen < 0 || m_buttons[static_cast<size_t>(m_chosen)]->sealed()) { choose(step(std::max(m_chosen, 0) - 1, 1)); }
    for (int i = 0; i < static_cast<int>(m_buttons.size()); i++) {
        const auto &button = m_buttons[static_cast<size_t>(i)];
        if (button->pointed() && !button->sealed() && i != m_chosen) { choose(i); }
    }
    if (Input::isKeyJustPressed(Key::DOWN) || Input::isKeyJustPressed(Key::S)) { choose(step(m_chosen, 1)); }
    if (Input::isKeyJustPressed(Key::UP) || Input::isKeyJustPressed(Key::W)) { choose(step(m_chosen, -1)); }
    if (Input::isKeyJustPressed(Key::ENTER) || Input::isKeyJustPressed(Key::KP_ENTER) || Input::isKeyJustPressed(Key::SPACE)) {
        // A copy: the line may open another page, and this list goes with the old one.
        const std::shared_ptr<MenuButton> button = m_buttons[static_cast<size_t>(m_chosen)];
        button->tap();
    }
}

} // namespace pf
