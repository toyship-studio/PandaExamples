#include "UI/Cards.hpp"

namespace nl::Cards {

using namespace PandaUI;
using namespace Style;

std::shared_ptr<Surface> card(float wide) {
    auto card = std::make_shared<Surface>(22.f);
    card->layout().setWidth(Length::points(wide));
    card->layout().setMaxWidth(Length::percent(WIDE));
    card->layout().setMaxHeight(Length::percent(HIGH));
    card->layout().setFlexDirection(FlexDirection::Column);
    card->layout().setPadding(PAD);
    card->layout().setPadding(Edge::Top, PAD_TOP);
    card->layout().setGap(GAP);
    return card;
}

std::shared_ptr<Label> name(const std::string &text) {
    auto name = label(text, 22.f, INK, FontWeight::Bold);
    name->layout().setFlexGrow(1.f);
    name->layout().setFlexShrink(1.f);
    return name;
}

std::shared_ptr<Panel> top(IconRenderer &icons, const std::string &title, std::function<void()> back, std::function<void()> close,
                           std::vector<std::shared_ptr<View>> extra) {
    return top(icons, name(title), std::move(back), std::move(close), std::move(extra));
}

std::shared_ptr<Panel> top(IconRenderer &icons, std::shared_ptr<Label> name, std::function<void()> back, std::function<void()> close,
                           std::vector<std::shared_ptr<View>> extra) {
    auto top = stack(FlexDirection::Row, 2.f);
    top->layout().setAlignItems(Align::Center);
    top->layout().setMinHeight(Length::points(SIGN));
    if (back) {
        auto sign = std::make_shared<Sign>(icons.sign(Icon::BACK, 20.f), SIGN, 20.f, std::move(back));
        sign->setGround(Ground::Card);
        sign->setTint(INK_SOFT);
        sign->setAccessibilityIdentifier("back");
        sign->layout().setMargin(Edge::Left, -12.f);
        top->addSubview(sign);
    }
    top->addSubview(name);
    for (auto &view : extra) { top->addSubview(view); }
    if (close) {
        auto sign = std::make_shared<Sign>(icons.sign(Icon::CLOSE, 20.f), SIGN, 20.f, std::move(close));
        sign->setGround(Ground::Card);
        sign->setTint(INK_SOFT);
        sign->setAccessibilityIdentifier("closeMenu");
        sign->layout().setMargin(Edge::Left, 10.f);
        sign->layout().setMargin(Edge::Right, -10.f);
        top->addSubview(sign);
    }
    return top;
}

std::shared_ptr<Label> heading(const std::string &text) {
    return label(text, 13.f, INK_SOFT, FontWeight::Bold);
}

std::shared_ptr<Label> lines(const std::string &text, float size, Color color, int count) {
    auto words = label(text, size, color);
    words->setNumberOfLines(count);
    return words;
}

std::shared_ptr<Pill> row(IconRenderer &icons, Icon::Id sign, Color tint, const std::string &text, bool leads, std::function<void()> onTap) {
    auto pill = std::make_shared<Pill>(0.f, 46.f, std::move(onTap));
    pill->setGround(Ground::Card);
    pill->layout().setFlexDirection(FlexDirection::Row);
    pill->layout().setJustifyContent(Justify::Start);
    pill->layout().setPadding(Edge::Horizontal, 12.f);
    pill->layout().setGap(10.f);
    auto picture = Style::picture(icons.sign(sign, 26.f), 26.f);
    picture->setTintColor(tint);
    pill->addSubview(picture);
    auto words = label(text, 15.f, INK, FontWeight::Bold);
    words->layout().setFlexGrow(1.f);
    pill->addSubview(words);
    if (leads) {
        auto arrow = Style::picture(icons.sign(Icon::VISIT, 20.f), 20.f);
        arrow->setTintColor(ACCENT);
        pill->addSubview(arrow);
    }
    return pill;
}

} // namespace nl::Cards
