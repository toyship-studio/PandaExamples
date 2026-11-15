#pragma once

#include "World/Blocks.hpp"

#include <PandaUI/PandaUI.hpp>

#include <functional>
#include <memory>
#include <string>

namespace nl {

// The look of the screens of the game. The island is the picture: what lies over it is signs —
// white, with a dark rim of their own, and no plate under them — and a few trays and cards of
// smoky glass where things are chosen from: the hands, the paints, all the blocks, the menu. What
// is chosen is honey: the sign itself, or a ring around a picture.
namespace Style {
    inline const PandaUI::Color PLATE(0.10f, 0.11f, 0.13f, 0.52f);
    inline const PandaUI::Color PLATE_PRESSED(0.26f, 0.27f, 0.30f, 0.72f);
    inline const PandaUI::Color PLATE_SELECTED(0.24f, 0.25f, 0.28f, 0.74f);
    // A tray lies over the island and lets it through: the hands, the paints, the shapes.
    inline const PandaUI::Color TRAY(0.09f, 0.10f, 0.12f, 0.58f);
    inline const PandaUI::Color TRAY_PLATE(1.f, 1.f, 1.f, 0.16f);
    inline const PandaUI::Color TRAY_PLATE_PRESSED(1.f, 1.f, 1.f, 0.26f);
    inline const PandaUI::Color CARD(0.11f, 0.12f, 0.14f, 0.88f);
    // A plate that lies on a card is lighter than the card, not darker.
    inline const PandaUI::Color CARD_PLATE(1.f, 1.f, 1.f, 0.08f);
    inline const PandaUI::Color CARD_PLATE_PRESSED(1.f, 1.f, 1.f, 0.22f);
    inline const PandaUI::Color CARD_PLATE_SELECTED(1.f, 1.f, 1.f, 0.14f);
    inline const PandaUI::Color RIM(1.f, 1.f, 1.f, 0.10f);
    // A button under a thumb, and the stick: a ring that shows where it is.
    inline const PandaUI::Color GHOST(1.f, 1.f, 1.f, 0.10f);
    inline const PandaUI::Color GHOST_RIM(1.f, 1.f, 1.f, 0.50f);
    inline const PandaUI::Color INK(0.97f, 0.97f, 0.95f, 1.f);
    inline const PandaUI::Color INK_SOFT(0.74f, 0.75f, 0.76f, 1.f);
    inline const PandaUI::Color ACCENT(0.99f, 0.78f, 0.42f, 1.f);
    inline const PandaUI::Color SHADOW(0.f, 0.f, 0.f, 0.22f);
    inline const PandaUI::Color VEIL(0.f, 0.f, 0.f, 0.32f);
    inline const PandaUI::Color CLEAR(0.f, 0.f, 0.f, 0.f);

    std::shared_ptr<PandaUI::Label> label(const std::string &text, float size, PandaUI::Color color,
                                          PandaUI::FontWeight weight = PandaUI::FontWeight::Medium);
    // Words that lie on the island itself, without a plate: a dark edge keeps them readable.
    void onTheWorld(PandaUI::Label &label);
    // A picture of a side in points that takes no touch: a sign, a block.
    std::shared_ptr<PandaUI::ImageView> picture(PandaUI::TextureHandle texture, float side);
    void resize(PandaUI::ImageView &picture, float side);
    // A view that takes no touch itself: what no button takes goes on to the game.
    std::shared_ptr<PandaUI::View> passThrough();
    // A clear panel laid out in a row or a column.
    std::shared_ptr<PandaUI::Panel> stack(PandaUI::FlexDirection direction, float gap);
    // Out of the flow at a place in its parent; a negative coordinate or a zero size is left as it is.
    void absolute(PandaUI::View &view, float left, float top, float width, float height);
    // Out of the flow over the whole of its parent.
    void fill(PandaUI::View &view);
    PandaUI::Color display(const Palette::Color &color);
} // namespace Style

// Where a button lies: over the island itself, on a tray, or on a card. Its plate — while it is
// pressed, when it is chosen — is of that ground.
enum class Ground { World, Tray, Card };

// What the screens of the game are made of answers a hand — a finger, a click — and never a key:
// the keys are the island's. A control of PandaUI that was pressed keeps the keyboard, and Space
// presses it again; here Space is a jump. So nothing of the game takes the keyboard: every
// control of its screens is one of these.
class Tappable : public PandaUI::Control {
protected:
    Tappable();
};

// A plate that answers a tap. It is lighter while pressed and ringed in honey while chosen. A
// bare one has no plate of its own: it shows only while the button is pressed or chosen — a slot
// on the tray of the hands, a block among all the blocks.
class Pill final : public Tappable {
public:
    // A width of zero is as wide as what the plate holds.
    Pill(float width, float height, std::function<void()> onTap);

    void setGround(Ground ground);
    void setBare(bool bare);
    void setTint(PandaUI::Color color);
    void setChosen(bool chosen);
    void resize(float width, float height);

protected:
    void performPrimaryAction() override;
    void controlStateChanged(PandaUI::ControlState, PandaUI::ControlState) override;

private:
    void restyle();

    std::function<void()> m_onTap;
    PandaUI::Color m_tint;
    bool m_hasTint = false;
    bool m_chosen = false;
    bool m_bare = false;
    Ground m_ground = Ground::World;
};

// A sign as a button, with no plate under it: a round place to touch with the sign in its
// middle. The sign is white, or of a tint of its own, and honey when chosen — then a round plate
// shows under it. A ghost one is under a thumb: a ring shows where it is.
class Sign final : public Tappable {
public:
    Sign(PandaUI::TextureHandle sign, float side, float signSide, std::function<void()> onTap);

    void setGround(Ground ground);
    void setGhost(bool ghost);
    void setTint(PandaUI::Color color);
    void setChosenTint(PandaUI::Color color);
    void setChosen(bool chosen);
    // Nothing to do with it now: it is pale.
    void setPale(bool pale);
    void resize(float side, float signSide);
    bool held() const {
        return isHighlighted();
    }

protected:
    void performPrimaryAction() override;
    void controlStateChanged(PandaUI::ControlState, PandaUI::ControlState) override;

private:
    void restyle();

    std::function<void()> m_onTap;
    std::shared_ptr<PandaUI::ImageView> m_picture;
    PandaUI::Color m_tint = Style::INK;
    PandaUI::Color m_chosenTint = Style::ACCENT;
    bool m_chosen = false;
    bool m_ghost = false;
    bool m_pale = false;
    Ground m_ground = Ground::World;
};

// What lies under a window of the game — a card of the catalog, the menu, a row of choices — over
// the whole screen: a tap on it, outside the window, closes the window. The window itself is a
// Surface: it takes the taps that fall on it between its buttons, so they do not close it.
class Veil final : public Tappable {
public:
    Veil(PandaUI::Color color, std::function<void()> onTap);

protected:
    void performPrimaryAction() override;

private:
    std::function<void()> m_onTap;
};

class Surface final : public Tappable {
public:
    // A card of the game, or — `tray` — a tray over the island.
    explicit Surface(float cornerRadius, bool tray = false);
};

} // namespace nl
