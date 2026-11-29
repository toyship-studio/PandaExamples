#include "UI/Style.hpp"

#include <algorithm>

namespace nl {

using namespace PandaUI;

namespace {
    class PassThrough final : public View {
    public:
        View *hitTest(Point position) override {
            View *hit = View::hitTest(position);
            return hit == this ? nullptr : hit;
        }
    };

    Color plateOf(Ground ground) {
        switch (ground) {
            case Ground::Tray: return Style::TRAY_PLATE;
            case Ground::Card: return Style::CARD_PLATE_SELECTED;
            case Ground::World: break;
        }
        return Style::PLATE;
    }

    Color pressedOf(Ground ground) {
        switch (ground) {
            case Ground::Tray: return Style::TRAY_PLATE_PRESSED;
            case Ground::Card: return Style::CARD_PLATE_PRESSED;
            case Ground::World: break;
        }
        return Style::PLATE_PRESSED;
    }
} // namespace

namespace Style {

    std::shared_ptr<Label> label(const std::string &text, float size, Color color, FontWeight weight) {
        auto l = std::make_shared<Label>(text);
        l->setFont(Font(size, weight));
        l->setTextColor(color);
        l->setUserInteractionEnabled(false);
        return l;
    }

    void onTheWorld(Label &label) {
        // The rim of the signs, for words.
        label.setTextOutline(TextOutline(1.f, Color(0.f, 0.f, 0.f, 0.5f)));
        label.setTextShadow(TextShadow(Point(0.f, 1.f), Color(0.f, 0.f, 0.f, 0.5f)));
    }

    std::shared_ptr<ImageView> picture(TextureHandle texture, float side) {
        auto view = std::make_shared<ImageView>();
        view->setUserInteractionEnabled(false);
        view->setTexture(texture);
        resize(*view, side);
        return view;
    }

    void resize(ImageView &picture, float side) {
        picture.layout().setWidth(Length::points(side));
        picture.layout().setHeight(Length::points(side));
    }

    std::shared_ptr<View> passThrough() {
        auto view = std::make_shared<PassThrough>();
        view->setBackgroundColor(CLEAR);
        return view;
    }

    std::shared_ptr<Panel> stack(FlexDirection direction, float gap) {
        auto panel = std::make_shared<Panel>();
        panel->setBackgroundColor(CLEAR);
        panel->layout().setFlexDirection(direction);
        panel->layout().setGap(gap);
        return panel;
    }

    void absolute(View &view, float left, float top, float width, float height) {
        view.layout().setPositionType(PositionType::Absolute);
        if (left >= 0.f) { view.layout().setPosition(Edge::Left, Length::points(left)); }
        if (top >= 0.f) { view.layout().setPosition(Edge::Top, Length::points(top)); }
        if (width > 0.f) { view.layout().setWidth(Length::points(width)); }
        if (height > 0.f) { view.layout().setHeight(Length::points(height)); }
    }

    void fill(View &view) {
        view.layout().setPositionType(PositionType::Absolute);
        view.layout().setPosition(Edge::Left, Length::points(0.f));
        view.layout().setPosition(Edge::Top, Length::points(0.f));
        view.layout().setWidth(Length::percent(100.f));
        view.layout().setHeight(Length::percent(100.f));
    }

    Color display(const Palette::Color &c) {
        return Color(c.r, c.g, c.b, 1.f);
    }

} // namespace Style

Tappable::Tappable() {
    setFocusable(false);
}

Pill::Pill(float width, float height, std::function<void()> onTap)
    : m_onTap(std::move(onTap)) {
    layout().setFlexShrink(0.f);
    layout().setJustifyContent(Justify::Center);
    layout().setAlignItems(Align::Center);
    resize(width, height);
    restyle();
}

void Pill::resize(float width, float height) {
    if (width > 0.f) { layout().setWidth(Length::points(width)); }
    layout().setHeight(Length::points(height));
    surface().setCornerRadius((width > 0.f ? std::min(width, height) : height) * 0.28f);
}

void Pill::setTint(Color color) {
    m_tint = color;
    m_hasTint = true;
    restyle();
}

void Pill::setGround(Ground ground) {
    m_ground = ground;
    restyle();
}

void Pill::setBare(bool bare) {
    m_bare = bare;
    restyle();
}

void Pill::setChosen(bool chosen) {
    if (m_chosen == chosen) { return; }
    m_chosen = chosen;
    restyle();
}

void Pill::performPrimaryAction() {
    if (m_onTap) { m_onTap(); }
}

void Pill::controlStateChanged(ControlState, ControlState) {
    restyle();
}

void Pill::restyle() {
    Color fill = m_bare ? Style::CLEAR : m_ground == Ground::World ? Style::PLATE : Style::CARD_PLATE;
    if (m_hasTint) { fill = m_tint; }
    if (m_chosen && !m_hasTint) { fill = m_ground == Ground::World ? Style::PLATE_SELECTED : plateOf(m_ground); }
    if (isHighlighted()) {
        fill = m_hasTint ? Color(m_tint.r * 0.85f, m_tint.g * 0.85f, m_tint.b * 0.85f, m_tint.a) : pressedOf(m_ground);
    }
    setBackgroundColor(fill);
    // A hair of light around a plate keeps it seen over a dark sky; what is chosen is ringed.
    surface().setBorderWidth(m_chosen ? 2.5f : m_bare ? 0.f : 1.f);
    surface().setBorderColor(m_chosen ? Style::ACCENT : Style::RIM);
}

Sign::Sign(TextureHandle sign, float side, float signSide, std::function<void()> onTap)
    : m_onTap(std::move(onTap)) {
    layout().setFlexShrink(0.f);
    layout().setJustifyContent(Justify::Center);
    layout().setAlignItems(Align::Center);
    m_picture = Style::picture(sign, signSide);
    addSubview(m_picture);
    resize(side, signSide);
    restyle();
}

void Sign::resize(float side, float signSide) {
    layout().setWidth(Length::points(side));
    layout().setHeight(Length::points(side));
    surface().setCornerRadius(side * 0.5f);
    Style::resize(*m_picture, signSide);
}

void Sign::setGround(Ground ground) {
    m_ground = ground;
    restyle();
}

void Sign::setGhost(bool ghost) {
    m_ghost = ghost;
    restyle();
}

void Sign::setTint(Color color) {
    m_tint = color;
    restyle();
}

void Sign::setChosenTint(Color color) {
    m_chosenTint = color;
    restyle();
}

void Sign::setChosen(bool chosen) {
    if (m_chosen == chosen) { return; }
    m_chosen = chosen;
    restyle();
}

void Sign::setPale(bool pale) {
    if (m_pale == pale) { return; }
    m_pale = pale;
    restyle();
}

void Sign::performPrimaryAction() {
    if (m_onTap) { m_onTap(); }
}

void Sign::controlStateChanged(ControlState, ControlState) {
    restyle();
}

void Sign::restyle() {
    Color fill = m_ghost ? Style::GHOST : Style::CLEAR;
    if (m_chosen) { fill = plateOf(m_ground); }
    if (isHighlighted()) { fill = pressedOf(m_ground); }
    setBackgroundColor(fill);
    surface().setBorderWidth(m_ghost ? 2.f : 0.f);
    surface().setBorderColor(m_ghost && m_chosen ? Style::ACCENT : Style::GHOST_RIM);
    m_picture->setTintColor(m_chosen ? m_chosenTint : m_tint);
    // A pale sign is seen through.
    setOpacity(m_pale ? 0.4f : 1.f);
}

Veil::Veil(Color color, std::function<void()> onTap)
    : m_onTap(std::move(onTap)) {
    setBackgroundColor(color);
    Style::fill(*this);
}

void Veil::performPrimaryAction() {
    if (m_onTap) { m_onTap(); }
}

Surface::Surface(float cornerRadius, bool tray) {
    setBackgroundColor(tray ? Style::TRAY : Style::CARD);
    surface().setCornerRadius(cornerRadius);
    if (tray) {
        surface().setBorderWidth(1.f);
        surface().setBorderColor(Style::RIM);
    } else {
        surface().setShadow(ShadowStyle{Style::SHADOW, Point(0.f, 4.f), 18.f, 0.f});
    }
}

} // namespace nl
