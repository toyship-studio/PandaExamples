#pragma once

#include "Game/Builder.hpp"
#include "Game/Controls.hpp"
#include "UI/IconRenderer.hpp"

#include <PandaUI/PandaUI.hpp>

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace nl {

class Pill;
class Sign;

// What the screen shows of the game. The game fills it every frame; the HUD changes only what
// changed since the last one.
struct HudState {
    Tool tool = Tool::Build;
    std::vector<Brush> hotbar;
    int slot = 0;
    Brush brush;
    uint8_t paint = 0; // the paint on the brush: what the Paint tool paints with
    bool flying = false;
    bool area = false; // two taps name the corners of a box the tool fills
    int areaHeight = 1; // the box goes this many cells up from its higher corner
    bool canUndo = false;
    bool touch = false;     // fingers are in use: the buttons of the right thumb are shown
    bool crosshair = false; // the cursor is locked: the middle of the screen is the hand
    std::string status;
    std::string notice; // a short line on top in the middle, empty — none
    std::string hint;   // how to play, over the hotbar on the first start; empty — none
    // The names over the other players, at their points of the screen.
    struct Tag {
        std::string text;
        glm::vec2 position{0.f};
    };
    std::vector<Tag> tags;
    bool stickActive = false;
    glm::vec2 stickOrigin{0.f};
    glm::vec2 stickThumb{0.f};
    float pace = 0.f; // how fast the player asks to go: 1 is a walk, MoveIntent::RUN a run
};

// What the player asks for on the screen.
struct HudActions {
    std::function<void(int)> selectSlot;
    std::function<void(Tool)> selectTool;
    std::function<void(Shape)> selectShape;  // of the block in hand
    std::function<void(uint8_t)> paintBlock; // the paint the block in hand is placed in
    std::function<void(uint8_t)> selectPaint; // the paint on the brush
    std::function<void(Kind)> chooseKind; // from the catalog, into the hands
    std::function<void()> undo;
    std::function<void()> openMenu;
    std::function<void()> cheer;
    std::function<void()> toggleArea;
    std::function<void(int)> areaHeight; // +1 or −1
};

// The screen of the game over the island. Signs without plates: the tools in the upper left
// corner, the star, the undo and the menu in the upper right one. At the bottom the tray of the
// hands: nine slots and the door to all the blocks.
//
// What is in hand, tapped again, opens its choices next to it: the slot in hand — the shapes and
// the paints of its block (a block that takes no paint has none to choose); the brush — the
// paints it paints with. A choice is made by one tap and the tray closes. The tray shows the
// plain shapes — a block, a slab, stairs, a roof — and the shape in hand; the last button of the
// row opens all the others in a window like the one of the blocks: the sets on top — the walls
// and fences, and for a material they suit the sets of architecture —, the shapes of the open
// set below, each with its picture and its name. What opens over the island — the blocks, the
// choices, the shapes — closes by a tap outside of it.
class Hud final {
public:
    void initialize(IconRenderer &icons, HudActions actions);
    void shutdown();
    void update(const HudState &state, HudButtons &buttons);
    // Stars float up the screen: one was sent to the others.
    void burstStars();
    // Nothing of the screen is drawn or touched: a picture of the island without buttons.
    void setHidden(bool hidden);
    // Nobody stands on the island — the first screen of the game is shown: the screen of the
    // island is not there, what the menus lay over the whole screen is.
    void setPlaying(bool playing);
    // The pictures of the blocks are other ones — the blocks got another look: every one on the
    // screen is asked for again.
    void blocksChanged();
    // A window is open over the game: all the blocks, or the choices of what is in hand.
    bool overlayOpen() const {
        return m_catalogShown || m_shapesShown || m_choices != Choices::None;
    }
    void toggleCatalog();
    // The choices of what is in hand: of the block with the Build tool, of the brush with Paint.
    void toggleChoices();
    void closeOverlays();
    // The view of the whole screen: the menus lay their cards over it.
    PandaUI::View &root() {
        return *m_screen;
    }

private:
    void build();
    void buildTop();
    void buildHotbar();
    void buildTouch();
    void buildChoices();
    void buildCatalog();
    void buildShapes();
    // A view kept at a distance from an edge of the screen, out of the notch and the home bar:
    // the distance grows by the safe area of that edge. Pinned again, it moves.
    void pin(PandaUI::View &view, PandaUI::Edge edge, float distance);
    // The sizes that follow the width of the screen: the slots shrink until the tray of the hands
    // fits a small phone.
    void applyMetrics();
    // Whose choices are open.
    enum class Choices { None, Block, Brush };
    void showCatalog(bool shown);
    void showShapes(bool shown);
    void fillShapes(ShapeSet set);
    void showChoices(Choices choices);
    void fillCatalog(Category category);
    void fillChoices();
    void tapSlot(int slot);
    void tapTool(Tool tool);
    // The block in hand has something to choose: more shapes than one, or paints.
    static bool hasChoices(const Brush &brush);

    IconRenderer *m_icons = nullptr;
    HudActions m_actions;
    HudState m_shown;
    bool m_first = true;
    std::shared_ptr<PandaUI::View> m_screen; // the whole screen
    std::shared_ptr<PandaUI::View> m_root;   // the screen of the island, in it
    // The hands.
    std::shared_ptr<PandaUI::View> m_bar;
    std::vector<std::shared_ptr<Pill>> m_slots;
    std::vector<std::shared_ptr<PandaUI::ImageView>> m_slotIcons;
    std::vector<std::shared_ptr<PandaUI::ImageView>> m_slotMarks; // the slot in hand has something to choose
    std::shared_ptr<PandaUI::Panel> m_divider;
    std::shared_ptr<Sign> m_more;
    float m_slotSize = 0.f;
    float m_trayWidth = 0.f;
    // The tools.
    std::vector<std::shared_ptr<Sign>> m_tools;
    std::shared_ptr<PandaUI::Panel> m_paintDot; // the paint on the brush
    std::shared_ptr<Sign> m_area;
    std::shared_ptr<PandaUI::View> m_stepper;
    std::shared_ptr<PandaUI::Label> m_heightLabel;
    std::shared_ptr<Sign> m_undo;
    std::shared_ptr<Sign> m_cheer;
    // The right thumb.
    std::shared_ptr<PandaUI::View> m_touchButtons;
    std::shared_ptr<Sign> m_jump, m_down;
    bool m_jumpWasHeld = false;
    // The words.
    std::shared_ptr<PandaUI::Label> m_status;
    std::shared_ptr<PandaUI::Panel> m_notice;
    std::shared_ptr<PandaUI::Label> m_noticeText;
    std::shared_ptr<PandaUI::View> m_hintRow;
    std::shared_ptr<PandaUI::Panel> m_hint;
    std::shared_ptr<PandaUI::Label> m_hintText;
    std::shared_ptr<PandaUI::View> m_tagLayer;
    std::vector<std::shared_ptr<PandaUI::Panel>> m_tags;
    std::shared_ptr<PandaUI::View> m_crosshair;
    struct Floating {
        std::shared_ptr<PandaUI::ImageView> view;
        float age = 0.f;
        float drift = 0.f;
    };
    std::vector<Floating> m_floating;
    std::shared_ptr<PandaUI::Panel> m_stickRing, m_stickThumb;
    bool m_stickRuns = false;
    // The choices of what is in hand: the shapes and the paints of a block, the paints of the brush.
    std::shared_ptr<PandaUI::View> m_choicesVeil;
    std::shared_ptr<PandaUI::View> m_choicesCard;
    std::shared_ptr<PandaUI::Panel> m_shapesRow;
    std::shared_ptr<PandaUI::Panel> m_paintsGrid;
    Choices m_choices = Choices::None;
    // All the shapes of the block in hand that are not in the tray: a window.
    std::shared_ptr<PandaUI::View> m_shapes;
    std::shared_ptr<PandaUI::Panel> m_shapesGrid;
    std::shared_ptr<PandaUI::ImageView> m_shapesBlock; // what the shapes are of
    struct SetTab {
        ShapeSet set;
        std::shared_ptr<Pill> pill;
        std::shared_ptr<PandaUI::Label> name;
    };
    std::vector<SetTab> m_setTabs;
    ShapeSet m_shapeSet = ShapeSet::Fences;
    bool m_shapesFilled = false; // since the window was opened
    bool m_shapesShown = false;
    // All the blocks.
    std::shared_ptr<PandaUI::View> m_catalog;
    std::shared_ptr<PandaUI::Panel> m_catalogGrid;
    struct Tab {
        std::shared_ptr<Pill> pill;
        std::shared_ptr<PandaUI::Label> name;
    };
    std::vector<Tab> m_categoryTabs;
    Category m_category = Category::Walls;
    bool m_catalogShown = false;
    struct Pin {
        PandaUI::View *view;
        PandaUI::Edge edge;
        float distance;
    };
    std::vector<Pin> m_pins;
    PandaUI::EdgeInsets m_safeArea{-1.f, -1.f, -1.f, -1.f};
    float m_width = -1.f;
    float m_height = -1.f;
};

} // namespace nl
