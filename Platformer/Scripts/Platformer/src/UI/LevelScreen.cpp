#include "UI/LevelScreen.hpp"

#include <Bamboo/Logger.hpp>

#include <algorithm>

namespace pf {

using namespace PandaUI;

namespace {
    // A round sign that answers a tap: the rest by the road, for a finger.
    class RoundButton final : public Control {
    public:
        RoundButton(float side, std::function<void()> onTap)
            : m_onTap(std::move(onTap)) {
            layout().setWidth(Length::points(side));
            layout().setHeight(Length::points(side));
            layout().setFlexDirection(FlexDirection::Row);
            layout().setJustifyContent(Justify::Center);
            layout().setAlignItems(Align::Center);
            layout().setGap(side * 0.14f);
            surface().setCornerRadius(side * 0.5f);
            surface().setBorderWidth(1.f);
            surface().setBorderColor(Theme::RULE);
            setBackgroundColor(Theme::faded(Theme::NIGHT, 0.45f));
            for (int i = 0; i < 2; i++) {
                auto bar = std::make_shared<Panel>();
                bar->setBackgroundColor(Theme::BONE);
                bar->setUserInteractionEnabled(false);
                bar->layout().setWidth(Length::points(side * 0.1f));
                bar->layout().setHeight(Length::points(side * 0.36f));
                addSubview(bar);
            }
        }

    protected:
        void performPrimaryAction() override {
            if (m_onTap) { m_onTap(); }
        }

    private:
        std::function<void()> m_onTap;
    };

    std::string clock(float seconds) {
        const int whole = static_cast<int>(seconds);
        char text[16];
        std::snprintf(text, sizeof(text), "%d:%02d", whole / 60, whole % 60);
        return text;
    }
} // namespace

void LevelScreen::open(std::function<void()> onPause) {
    m_window = Window::main();
    if (!m_window.isValid()) {
        LOG_ERROR("The screen of the chapter has no window to be shown in");
        return;
    }
    const float scale = Theme::scale();
    m_root = std::make_shared<View>();
    m_root->setBackgroundColor(Theme::CLEAR);
    m_root->layout().setWidth(Length::percent(100.f));
    m_root->layout().setHeight(Length::percent(100.f));

    // The hearts and the coins, in the corner.
    auto corner = Theme::stack(FlexDirection::Row, 9.f);
    corner->setUserInteractionEnabled(false);
    corner->layout().setAlignItems(Align::Center);
    corner->layout().setPositionType(PositionType::Absolute);
    corner->layout().setPosition(Edge::Left, Length::points(18.f * scale));
    corner->layout().setPosition(Edge::Top, Length::points(16.f * scale));
    for (int i = 0; i < MAX_HEARTS; i++) {
        auto heart = std::make_shared<Panel>();
        const float side = 15.f * scale;
        heart->layout().setWidth(Length::points(side));
        heart->layout().setHeight(Length::points(side));
        heart->surface().setCornerRadius(side * 0.5f);
        heart->surface().setBorderWidth(1.5f);
        corner->addSubview(heart);
        m_hearts.push_back(heart);
    }
    auto coin = std::make_shared<Panel>();
    coin->setBackgroundColor(Theme::GOLD);
    coin->layout().setWidth(Length::points(11.f * scale));
    coin->layout().setHeight(Length::points(11.f * scale));
    coin->layout().setMargin(Edge::Left, 14.f * scale);
    coin->surface().setCornerRadius(5.5f * scale);
    corner->addSubview(coin);
    m_coins = Theme::label("0", Theme::print(15.f, FontWeight::Medium), Theme::BONE, 0.5f);
    m_coins->setTextShadow(TextShadow(Point(0.f, 1.f), Color(0.f, 0.f, 0.f, 0.6f)));
    corner->addSubview(m_coins);
    m_root->addSubview(corner);

    auto pause = std::make_shared<RoundButton>(38.f * scale, std::move(onPause));
    pause->layout().setPositionType(PositionType::Absolute);
    pause->layout().setPosition(Edge::Right, Length::points(16.f * scale));
    pause->layout().setPosition(Edge::Top, Length::points(12.f * scale));
    m_root->addSubview(pause);

    // The name of the chapter, for its first moments.
    auto banner = Theme::stack(FlexDirection::Column, 4.f);
    banner->setUserInteractionEnabled(false);
    banner->layout().setAlignItems(Align::Center);
    banner->layout().setPositionType(PositionType::Absolute);
    banner->layout().setPosition(Edge::Left, Length::points(0.f));
    banner->layout().setPosition(Edge::Top, Length::percent(16.f));
    banner->layout().setWidth(Length::percent(100.f));
    m_numeral = Theme::label("", Theme::title(18.f), Theme::GOLD, 6.f);
    m_title = Theme::label("", Theme::title(34.f), Theme::BONE, 4.f);
    for (const auto &line : {m_numeral, m_title}) {
        line->setTextAlignment(TextAlignment::Center);
        line->setTextShadow(TextShadow(Point(0.f, 2.f), Color(0.f, 0.f, 0.f, 0.7f)));
        banner->addSubview(line);
    }
    m_root->addSubview(banner);

    m_notice = Theme::label("", Theme::title(17.f), Theme::GOLD, 3.f);
    m_notice->setTextAlignment(TextAlignment::Center);
    m_notice->setTextShadow(TextShadow(Point(0.f, 2.f), Color(0.f, 0.f, 0.f, 0.7f)));
    m_notice->layout().setPositionType(PositionType::Absolute);
    m_notice->layout().setPosition(Edge::Left, Length::points(0.f));
    m_notice->layout().setPosition(Edge::Bottom, Length::percent(14.f));
    m_notice->layout().setWidth(Length::percent(100.f));
    m_root->addSubview(m_notice);

    // The dark of a fall.
    m_dark = std::make_shared<Panel>();
    m_dark->setUserInteractionEnabled(false);
    m_dark->setBackgroundColor(Theme::CLEAR);
    m_dark->layout().setJustifyContent(Justify::Center);
    m_dark->layout().setAlignItems(Align::Center);
    Theme::fill(*m_dark);
    m_darkWords = Theme::label("The ember fades", Theme::title(26.f), Theme::CLEAR, 5.f);
    m_dark->addSubview(m_darkWords);
    m_root->addSubview(m_dark);

    m_window.setRootView(m_root);
}

void LevelScreen::close() {
    m_lines.clear();
    m_card.reset();
    m_root.reset();
    if (m_window.isValid()) { m_window.setRootView(nullptr); }
}

void LevelScreen::update(const Run &run, float deltaTime) {
    if (!m_root) { return; }
    m_age += deltaTime;
    for (int i = 0; i < static_cast<int>(m_hearts.size()); i++) {
        const bool beats = i < run.hearts;
        m_hearts[static_cast<size_t>(i)]->setBackgroundColor(beats ? Theme::EMBER : Theme::faded(Theme::COLD, 0.7f));
        m_hearts[static_cast<size_t>(i)]->surface().setBorderColor(beats ? Theme::GOLD : Theme::faded(Theme::ASH, 0.5f));
    }
    m_coins->setText(std::to_string(run.coins) + " / " + std::to_string(run.coinsOf));

    // The name comes, stays and goes.
    const float shown = std::clamp(m_age / 0.8f, 0.f, 1.f) * std::clamp((4.2f - m_age) / 1.2f, 0.f, 1.f);
    m_numeral->setText(std::string("CHAPTER ") + levelNumeral(run.level));
    m_title->setText(levelTitle(run.level));
    // The shadow of the words is a color of its own: it goes with them.
    const auto fade = [](Label &label, Color color, float alpha) {
        label.setTextColor(Theme::faded(color, alpha));
        label.setTextShadow(TextShadow(Point(0.f, 2.f), Color(0.f, 0.f, 0.f, 0.7f * alpha)));
    };
    fade(*m_numeral, Theme::GOLD, shown);
    fade(*m_title, Theme::BONE, shown);

    m_notice->setText(run.notice);
    fade(*m_notice, Theme::GOLD, std::min(1.f, run.noticeLeft / 0.6f));

    const float dark = run.phase == Phase::Fallen ? std::clamp(run.fallen / 0.45f, 0.f, 1.f) : 0.f;
    m_dark->setBackgroundColor(Theme::faded(Theme::NIGHT, dark * 0.9f));
    m_darkWords->setTextColor(Theme::faded(Theme::BONE, dark));

    m_lines.update();
}

void LevelScreen::showCard(const std::string &title, const std::vector<std::string> &print, std::vector<Line> lines) {
    hideCard();
    if (!m_root) { return; }
    const float scale = Theme::scale();
    auto veil = std::make_shared<Panel>();
    veil->setBackgroundColor(Theme::VEIL);
    veil->layout().setJustifyContent(Justify::Center);
    veil->layout().setAlignItems(Align::Center);
    Theme::fill(*veil);

    auto card = Theme::stack(FlexDirection::Column, 10.f);
    card->setBackgroundColor(Theme::CARD);
    card->surface().setBorderWidth(1.f);
    card->surface().setBorderColor(Theme::RULE);
    card->layout().setWidth(Length::points(430.f * scale));
    card->layout().setMaxWidth(Length::percent(88.f));
    card->layout().setPadding(Edge::Horizontal, 34.f * scale);
    card->layout().setPadding(Edge::Vertical, 30.f * scale);

    auto heading = Theme::label(title, Theme::title(28.f), Theme::GOLD, 5.f);
    heading->setTextAlignment(TextAlignment::Center);
    heading->layout().setWidth(Length::percent(100.f));
    card->addSubview(heading);
    card->addSubview(Theme::rule());
    for (const std::string &text : print) {
        auto line = Theme::label(text, Theme::print(15.f), Theme::ASH, 0.4f);
        line->setTextAlignment(TextAlignment::Center);
        line->layout().setWidth(Length::percent(100.f));
        card->addSubview(line);
    }
    if (!print.empty()) { card->addSubview(Theme::rule()); }
    for (Line &line : lines) {
        auto button = m_lines.add(line.word, std::move(line.onTap));
        button->setDetail(line.detail);
        card->addSubview(button);
    }
    veil->addSubview(card);
    m_root->addSubview(veil);
    m_card = veil;
}

void LevelScreen::hideCard() {
    m_lines.clear();
    if (m_card) {
        m_card->removeFromSuperview();
        m_card.reset();
    }
}

} // namespace pf
