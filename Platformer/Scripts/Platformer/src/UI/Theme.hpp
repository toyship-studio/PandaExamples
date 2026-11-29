#pragma once

#include <Bamboo/Base.hpp>
#include <PandaUI/PandaUI.hpp>

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace pf {

// The look of the screens: a tale told by a fire at night. Near-black grounds, words the color of
// old bone, thin rules of worn gold, and the ember of the fire for what is chosen. Titles are set
// in the font of the tale (a font asset: the scripts of the screens have it as a field) in spaced
// capitals; small print is the font of the engine.
namespace Theme {
    inline const PandaUI::Color NIGHT(0.030f, 0.026f, 0.040f, 1.f);
    inline const PandaUI::Color VEIL(0.020f, 0.016f, 0.030f, 0.74f);
    inline const PandaUI::Color CARD(0.058f, 0.050f, 0.066f, 0.94f);
    inline const PandaUI::Color RULE(0.80f, 0.66f, 0.38f, 0.45f);
    inline const PandaUI::Color GOLD(0.86f, 0.72f, 0.44f, 1.f);
    inline const PandaUI::Color BONE(0.91f, 0.88f, 0.80f, 1.f);
    inline const PandaUI::Color ASH(0.58f, 0.55f, 0.52f, 1.f);
    inline const PandaUI::Color EMBER(0.95f, 0.44f, 0.16f, 1.f);
    inline const PandaUI::Color COLD(0.20f, 0.19f, 0.23f, 1.f);
    inline const PandaUI::Color CLEAR(0.f, 0.f, 0.f, 0.f);

    PandaUI::Color faded(PandaUI::Color color, float alpha);

    // The font of the titles; without one (the field is empty) the bold font of the engine.
    void useFont(Bamboo::FontHandle font);
    PandaUI::Font title(float size);
    PandaUI::Font print(float size, PandaUI::FontWeight weight = PandaUI::FontWeight::Regular);

    // How large the screens are drawn: 1 on a desktop window, smaller on a narrow view.
    float scale();

    std::shared_ptr<PandaUI::Label> label(const std::string &text, PandaUI::Font font, PandaUI::Color color, float spacing = 0.f);
    std::shared_ptr<PandaUI::Panel> stack(PandaUI::FlexDirection direction, float gap);
    // A thin line of worn gold with a stone in its middle.
    std::shared_ptr<PandaUI::View> rule();
    std::shared_ptr<PandaUI::Panel> spacer();
    // Out of the flow, over the whole of its parent.
    void fill(PandaUI::View &view);
} // namespace Theme

// A line of a menu: a word in the font of the tale, and to its right what there is to say of it.
// The line the keys are on — or the pointer — burns: an ember before it, the word in gold. A
// sealed line is pale and cannot be chosen.
class MenuButton final : public PandaUI::Control {
public:
    MenuButton(const std::string &text, std::function<void()> onTap);

    void setDetail(const std::string &text);
    void setChosen(bool chosen);
    void setSealed(bool sealed);
    bool sealed() const {
        return m_sealed;
    }
    bool pointed() const {
        return hasControlState(PandaUI::ControlState::Hovered);
    }
    void tap();

protected:
    void performPrimaryAction() override;
    void controlStateChanged(PandaUI::ControlState, PandaUI::ControlState) override;

private:
    void restyle();

    std::function<void()> m_onTap;
    std::shared_ptr<PandaUI::Panel> m_ember;
    std::shared_ptr<PandaUI::Label> m_word;
    std::shared_ptr<PandaUI::Label> m_detail;
    bool m_chosen = false;
    bool m_sealed = false;
};

// The lines of a menu and the one that is chosen: the arrows (or W and S) move it, Enter or
// Space takes it, the pointer chooses what it is over.
class MenuList final {
public:
    std::shared_ptr<MenuButton> add(const std::string &text, std::function<void()> onTap);
    // Once a frame.
    void update();
    void clear();
    bool empty() const {
        return m_buttons.empty();
    }

private:
    void choose(int index);
    int step(int from, int by) const;

    std::vector<std::shared_ptr<MenuButton>> m_buttons;
    int m_chosen = -1;
};

} // namespace pf
