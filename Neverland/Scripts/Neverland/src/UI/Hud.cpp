#include "UI/Hud.hpp"

#include "UI/Style.hpp"

#include <Bamboo/ApplicationAPI.hpp>

#include <algorithm>
#include <cmath>

namespace nl {

using namespace PandaUI;

using namespace Style;

namespace {
    constexpr int SLOTS = 9;
    constexpr float MAX_SLOT = 50.f; // the side of a slot of the hands; a narrow phone gets smaller ones
    constexpr float MIN_SLOT = 32.f;
    constexpr float SLOT_GAP = 3.f;
    constexpr float TRAY_PAD = 5.f;  // around the slots, inside the tray
    constexpr float DIVIDER = 9.f;   // the room of the line between the slots and the door to all the blocks
    constexpr float EDGE = 10.f;     // from an edge of the screen
    constexpr float SIGN = 44.f;     // a sign of the top rows: the place a finger touches
    constexpr float SIGN_PICTURE = 30.f; // and the sign in it
    constexpr float SHAPE = 46.f;    // a shape in the row of shapes
    constexpr float SWATCH = 32.f;   // a paint among the paints
    constexpr float SWATCH_GAP = 6.f;
    constexpr int SWATCHES_IN_ROW = 12;
    constexpr float PAINTS_WIDTH = SWATCHES_IN_ROW * SWATCH + (SWATCHES_IN_ROW - 1) * SWATCH_GAP;
    constexpr float CHOICES_PAD = 8.f; // around the choices, inside their tray
    constexpr float STICK = Controls::STICK_RADIUS;
    constexpr float THUMB = 24.f;    // the radius of the dot under the thumb
    constexpr float MARK = 14.f;     // the mark over the slot in hand

    // The kinds of blocks, in the order of their tabs: each has a sign in a color of its own.
    struct Kindred {
        Category category;
        Icon::Id sign;
        const char *name;
        Color tint;
    };
    const Kindred CATEGORIES[] = {
        {Category::Walls, Icon::WALLS, "Walls", Color(0.98f, 0.86f, 0.70f, 1.f)},
        {Category::Floors, Icon::FLOORS, "Floors", Color(0.74f, 0.87f, 0.98f, 1.f)},
        {Category::Roofs, Icon::ROOFS, "Roofs", Color(0.98f, 0.66f, 0.55f, 1.f)},
        {Category::Nature, Icon::NATURE, "Nature", Color(0.66f, 0.89f, 0.55f, 1.f)},
        {Category::Plants, Icon::PLANTS, "Garden", Color(1.f, 0.72f, 0.83f, 1.f)},
        {Category::Furniture, Icon::FURNITURE, "Furniture", Color(0.92f, 0.75f, 0.54f, 1.f)},
        {Category::Lights, Icon::LIGHTS, "Lights", Color(1.f, 0.88f, 0.45f, 1.f)},
        {Category::Decor, Icon::DECOR, "Decor", Color(0.83f, 0.76f, 0.99f, 1.f)},
    };

    // The sets of the shapes that are not in the tray, in the order of their tabs.
    struct ShapeKindred {
        ShapeSet set;
        Icon::Id sign;
        const char *name;
        Color tint;
    };
    const ShapeKindred SHAPE_SETS[] = {
        {ShapeSet::Fences, Icon::FENCE, "Walls & Fences", Color(0.98f, 0.86f, 0.70f, 1.f)},
        {ShapeSet::Columns, Icon::COLUMN, "Columns", Color(0.93f, 0.93f, 0.90f, 1.f)},
        {ShapeSet::Moldings, Icon::MOLDING, "Moldings", Color(0.74f, 0.87f, 0.98f, 1.f)},
        {ShapeSet::Arches, Icon::ARCH, "Arches & Vaults", Color(0.98f, 0.66f, 0.55f, 1.f)},
        {ShapeSet::Roofs, Icon::DOME, "Gables & Domes", Color(0.98f, 0.76f, 0.60f, 1.f)},
        {ShapeSet::Round, Icon::ROUND, "Round", Color(0.66f, 0.89f, 0.55f, 1.f)},
        {ShapeSet::Ornaments, Icon::ORNAMENT, "Ornaments", Color(1.f, 0.88f, 0.45f, 1.f)},
    };

    Cell cellOf(const Brush &brush) {
        Cell cell;
        cell.kind = brush.kind;
        cell.paint = brush.paint;
        // A cornice is shown the way it is under a roof, its shelf up: as it stands it is the foot
        // of a wall, and looks like a stair. A shutter is shown standing: lying, it is a board.
        cell.set(brush.shape, Facing::South, brush.shape == Shape::Cornice, Blocks::info(brush.kind).opening == Opening::Shutter);
        return cell;
    }
} // namespace

void Hud::initialize(IconRenderer &icons, HudActions actions) {
    m_icons = &icons;
    m_actions = std::move(actions);
    build();
}

void Hud::shutdown() {
    m_pins.clear();
    PandaUI::Window::main().setRootView(nullptr);
    m_root.reset();
    m_slots.clear();
    m_slotIcons.clear();
    m_slotMarks.clear();
    m_tools.clear();
    m_categoryTabs.clear();
    m_setTabs.clear();
    m_tags.clear();
    m_floating.clear();
}

void Hud::build() {
    m_root = passThrough();
    m_root->layout().setWidth(Length::percent(100.f));
    m_root->layout().setHeight(Length::percent(100.f));

    // Under everything: the names over the other players.
    m_tagLayer = passThrough();
    fill(*m_tagLayer);
    m_root->addSubview(m_tagLayer);

    // The name of the game in the middle of the sky as it starts.
    m_title = passThrough();
    m_title->setUserInteractionEnabled(false);
    m_title->layout().setFlexDirection(FlexDirection::Column);
    m_title->layout().setAlignItems(Align::Center);
    absolute(*m_title, 0.f, -1.f, 0.f, 0.f);
    m_title->layout().setWidth(Length::percent(100.f));
    m_title->layout().setPosition(Edge::Top, Length::percent(16.f));
    m_titlePlate = std::make_shared<Panel>();
    m_titlePlate->setUserInteractionEnabled(false);
    m_titlePlate->setBackgroundColor(Color(0.10f, 0.11f, 0.13f, 0.38f));
    m_titlePlate->surface().setCornerRadius(22.f);
    m_titlePlate->layout().setPadding(Edge::Horizontal, 28.f);
    m_titlePlate->layout().setPadding(Edge::Vertical, 10.f);
    m_titlePlate->layout().setFlexDirection(FlexDirection::Column);
    m_titlePlate->layout().setAlignItems(Align::Center);
    m_titleName = label("Neverland", 40.f, INK, FontWeight::Bold);
    m_titleLine = label("a little island for two", 17.f, INK_SOFT, FontWeight::Medium);
    m_titlePlate->addSubview(m_titleName);
    m_titlePlate->addSubview(m_titleLine);
    m_title->addSubview(m_titlePlate);
    m_title->setHidden(true);
    m_root->addSubview(m_title);

    // Top middle, under the row of the signs: what just happened — a friend came, the island is
    // saved.
    m_notice = std::make_shared<Panel>();
    m_notice->setUserInteractionEnabled(false);
    m_notice->setBackgroundColor(CARD);
    m_notice->surface().setCornerRadius(15.f);
    m_notice->layout().setPadding(Edge::Horizontal, 16.f);
    m_notice->layout().setPadding(Edge::Vertical, 7.f);
    m_noticeText = label("", 15.f, INK, FontWeight::Bold);
    m_notice->addSubview(m_noticeText);
    m_notice->setHidden(true);
    auto noticeRow = passThrough();
    noticeRow->setUserInteractionEnabled(false);
    noticeRow->layout().setFlexDirection(FlexDirection::Row);
    noticeRow->layout().setJustifyContent(Justify::Center);
    absolute(*noticeRow, 0.f, 0.f, 0.f, 0.f);
    noticeRow->layout().setWidth(Length::percent(100.f));
    pin(*noticeRow, Edge::Top, EDGE + SIGN + 6.f);
    noticeRow->addSubview(m_notice);
    m_root->addSubview(noticeRow);

    // Over the hands: how to play, until the first block is built.
    m_hint = std::make_shared<Panel>();
    m_hint->setUserInteractionEnabled(false);
    m_hint->setBackgroundColor(PLATE);
    m_hint->surface().setCornerRadius(13.f);
    m_hint->layout().setPadding(Edge::Horizontal, 14.f);
    m_hint->layout().setPadding(Edge::Vertical, 7.f);
    m_hint->layout().setMaxWidth(Length::percent(92.f));
    m_hintText = label("", 13.5f, INK, FontWeight::Medium);
    m_hintText->setTextAlignment(TextAlignment::Center);
    m_hintText->setNumberOfLines(2);
    m_hint->addSubview(m_hintText);
    m_hint->setHidden(true);
    m_hintRow = passThrough();
    m_hintRow->setUserInteractionEnabled(false);
    m_hintRow->layout().setFlexDirection(FlexDirection::Row);
    m_hintRow->layout().setJustifyContent(Justify::Center);
    absolute(*m_hintRow, 0.f, -1.f, 0.f, 0.f);
    m_hintRow->layout().setWidth(Length::percent(100.f));
    m_hintRow->addSubview(m_hint);
    m_root->addSubview(m_hintRow);

    buildTop();
    buildHotbar();
    buildTouch();

    // The stick: a ring where the thumb landed — its rim is a run — and a dot where the thumb is.
    m_stickRing = std::make_shared<Panel>();
    m_stickRing->setUserInteractionEnabled(false);
    m_stickRing->setBackgroundColor(GHOST);
    m_stickRing->surface().setCornerRadius(STICK);
    m_stickRing->surface().setBorderWidth(2.f);
    m_stickRing->surface().setBorderColor(GHOST_RIM);
    absolute(*m_stickRing, 0.f, 0.f, STICK * 2.f, STICK * 2.f);
    m_stickRing->setHidden(true);
    m_root->addSubview(m_stickRing);
    m_stickThumb = std::make_shared<Panel>();
    m_stickThumb->setUserInteractionEnabled(false);
    m_stickThumb->setBackgroundColor(Color(INK.r, INK.g, INK.b, 0.7f));
    m_stickThumb->surface().setCornerRadius(THUMB);
    absolute(*m_stickThumb, 0.f, 0.f, THUMB * 2.f, THUMB * 2.f);
    m_stickThumb->setHidden(true);
    m_root->addSubview(m_stickThumb);

    // The middle of the screen while the cursor is locked: where the hand reaches.
    m_crosshair = passThrough();
    m_crosshair->setUserInteractionEnabled(false);
    absolute(*m_crosshair, -1.f, -1.f, 18.f, 18.f);
    m_crosshair->layout().setPosition(Edge::Left, Length::percent(50.f));
    m_crosshair->layout().setPosition(Edge::Top, Length::percent(50.f));
    m_crosshair->layout().setMargin(Edge::Left, -9.f);
    m_crosshair->layout().setMargin(Edge::Top, -9.f);
    for (int bar = 0; bar < 2; bar++) {
        auto line = std::make_shared<Panel>();
        line->setUserInteractionEnabled(false);
        line->setBackgroundColor(Color(1.f, 1.f, 1.f, 0.82f));
        line->surface().setShadow(ShadowStyle{Color(0.f, 0.f, 0.f, 0.5f), Point(0.f, 0.f), 2.f, 0.f});
        if (bar == 0) {
            absolute(*line, 0.f, 8.f, 18.f, 2.f);
        } else {
            absolute(*line, 8.f, 0.f, 2.f, 18.f);
        }
        m_crosshair->addSubview(line);
    }
    m_crosshair->setHidden(true);
    m_root->addSubview(m_crosshair);

    buildChoices();
    buildCatalog();
    buildShapes();
    PandaUI::Window::main().setRootView(m_root);
}

void Hud::buildTop() {
    const auto sign = [this](Icon::Id id, const char *name, std::function<void()> onTap) {
        auto button = std::make_shared<Sign>(m_icons->sign(id, SIGN_PICTURE), SIGN, SIGN_PICTURE, std::move(onTap));
        button->setAccessibilityId(name);
        return button;
    };

    // The tools: a row of signs in the upper left corner. The middle of the top stays the island's.
    auto row = passThrough();
    row->layout().setFlexDirection(FlexDirection::Row);
    row->layout().setAlignItems(Align::Center);
    absolute(*row, 0.f, 0.f, 0.f, 0.f);
    pin(*row, Edge::Left, EDGE - 4.f);
    pin(*row, Edge::Top, EDGE - 4.f);
    row->setAccessibilityId("tools");
    const std::tuple<Tool, Icon::Id, const char *> tools[] = {
        {Tool::Build, Icon::BUILD, "Build"}, {Tool::Erase, Icon::ERASE, "Erase"}, {Tool::Paint, Icon::PAINT, "Paint"}};
    for (const auto &[tool, id, name] : tools) {
        auto button = sign(id, name, [this, tool = tool] { tapTool(tool); });
        row->addSubview(button);
        m_tools.push_back(button);
    }
    // The brush carries a drop of its paint: in hand, a tap on it opens the paints.
    m_paintDot = std::make_shared<Panel>();
    m_paintDot->setUserInteractionEnabled(false);
    m_paintDot->surface().setCornerRadius(7.f);
    m_paintDot->surface().setBorderWidth(1.5f);
    m_paintDot->surface().setBorderColor(INK);
    absolute(*m_paintDot, SIGN - 17.f, SIGN - 17.f, 14.f, 14.f);
    m_paintDot->setHidden(true);
    m_tools.back()->addSubview(m_paintDot);

    // Area: the tool works on a box between two taps — a wall, a floor, a field of flowers. How
    // high the box goes is set next to it, in the same row.
    m_area = sign(Icon::AREA, "area", [this] {
        if (m_actions.toggleArea) { m_actions.toggleArea(); }
    });
    m_area->layout().setMargin(Edge::Left, 8.f);
    row->addSubview(m_area);
    m_stepper = passThrough();
    m_stepper->layout().setFlexDirection(FlexDirection::Row);
    m_stepper->layout().setAlignItems(Align::Center);
    auto lower = std::make_shared<Sign>(m_icons->sign(Icon::MINUS, 20.f), 36.f, 20.f, [this] {
        if (m_actions.areaHeight) { m_actions.areaHeight(-1); }
    });
    lower->setAccessibilityId("areaLower");
    auto height = passThrough();
    height->setUserInteractionEnabled(false);
    height->layout().setFlexDirection(FlexDirection::Row);
    height->layout().setAlignItems(Align::Center);
    height->layout().setJustifyContent(Justify::Center);
    height->layout().setGap(4.f);
    height->layout().setMinWidth(Length::points(44.f));
    height->addSubview(picture(m_icons->sign(Icon::LAYERS, 20.f), 20.f));
    m_heightLabel = label("1", 16.f, INK, FontWeight::Bold);
    onTheWorld(*m_heightLabel);
    height->addSubview(m_heightLabel);
    auto higher = std::make_shared<Sign>(m_icons->sign(Icon::PLUS, 20.f), 36.f, 20.f, [this] {
        if (m_actions.areaHeight) { m_actions.areaHeight(1); }
    });
    higher->setAccessibilityId("areaHigher");
    m_stepper->addSubview(lower);
    m_stepper->addSubview(height);
    m_stepper->addSubview(higher);
    m_stepper->setHidden(true);
    row->addSubview(m_stepper);
    m_root->addSubview(row);

    // Under the tools: whose island it is and who is here.
    m_status = label("", 13.f, INK, FontWeight::Bold);
    onTheWorld(*m_status);
    absolute(*m_status, 0.f, 0.f, 0.f, 0.f);
    pin(*m_status, Edge::Left, EDGE + 4.f);
    pin(*m_status, Edge::Top, EDGE + SIGN - 2.f);
    m_root->addSubview(m_status);

    // The upper right corner: a heart for the other, the undo, the menu.
    auto right = passThrough();
    right->layout().setFlexDirection(FlexDirection::Row);
    right->layout().setAlignItems(Align::Center);
    right->layout().setPositionType(PositionType::Absolute);
    pin(*right, Edge::Right, EDGE - 4.f);
    pin(*right, Edge::Top, EDGE - 4.f);
    m_heart = sign(Icon::HEART, "heart", [this] {
        if (m_actions.sendHeart) { m_actions.sendHeart(); }
    });
    right->addSubview(m_heart);
    m_undo = sign(Icon::UNDO, "undo", [this] {
        if (m_actions.undo) { m_actions.undo(); }
    });
    right->addSubview(m_undo);
    right->addSubview(sign(Icon::MENU, "menu", [this] {
        if (m_actions.openMenu) { m_actions.openMenu(); }
    }));
    m_root->addSubview(right);
}

void Hud::buildHotbar() {
    // At the bottom, in the middle: the tray of the hands — nine slots and, past a line, the door
    // to all the blocks. Beside the tray the row lets a touch through to the island.
    m_bar = passThrough();
    m_bar->layout().setFlexDirection(FlexDirection::Row);
    m_bar->layout().setJustifyContent(Justify::Center);
    m_bar->layout().setAlignItems(Align::Center);
    absolute(*m_bar, 0.f, -1.f, 0.f, 0.f);
    m_bar->layout().setWidth(Length::percent(100.f));
    pin(*m_bar, Edge::Bottom, EDGE - 2.f);

    auto hands = std::make_shared<Surface>(TRAY_PAD + MAX_SLOT * 0.28f, true);
    hands->layout().setFlexDirection(FlexDirection::Row);
    hands->layout().setAlignItems(Align::Center);
    hands->layout().setPadding(TRAY_PAD);
    hands->layout().setGap(SLOT_GAP);
    hands->setAccessibilityId("hotbar");
    for (int i = 0; i < SLOTS; i++) {
        auto slot = std::make_shared<Pill>(MAX_SLOT, MAX_SLOT, [this, i] { tapSlot(i); });
        slot->setBare(true);
        slot->setGround(Ground::Tray);
        slot->setAccessibilityId("slot" + std::to_string(i));
        auto icon = picture(PandaUI::TextureHandle(), MAX_SLOT - 10.f);
        slot->addSubview(icon);
        // Over the block in hand, when it has shapes: a tap on it opens them.
        auto mark = picture(m_icons->sign(Icon::UP, MARK), MARK);
        mark->setTintColor(ACCENT);
        mark->layout().setPositionType(PositionType::Absolute);
        mark->layout().setPosition(Edge::Top, Length::points(-(TRAY_PAD + MARK + 1.f)));
        mark->setHidden(true);
        slot->addSubview(mark);
        hands->addSubview(slot);
        m_slots.push_back(slot);
        m_slotIcons.push_back(icon);
        m_slotMarks.push_back(mark);
    }
    m_divider = std::make_shared<Panel>();
    m_divider->setUserInteractionEnabled(false);
    m_divider->setBackgroundColor(Color(1.f, 1.f, 1.f, 0.16f));
    m_divider->layout().setWidth(Length::points(1.f));
    m_divider->layout().setMargin(Edge::Horizontal, (DIVIDER - 1.f) * 0.5f - SLOT_GAP);
    hands->addSubview(m_divider);
    m_more = std::make_shared<Sign>(m_icons->sign(Icon::BLOCKS, 28.f), MAX_SLOT, 28.f, [this] { toggleCatalog(); });
    m_more->setGround(Ground::Tray);
    m_more->setTint(ACCENT);
    m_more->setAccessibilityId("catalog");
    hands->addSubview(m_more);
    m_bar->addSubview(hands);
    m_root->addSubview(m_bar);
}

void Hud::buildTouch() {
    // Under the right thumb, over the hands: a jump — twice, the flight; flying, it rises and the
    // button next to it sinks.
    m_touchButtons = passThrough();
    m_touchButtons->layout().setPositionType(PositionType::Absolute);
    pin(*m_touchButtons, Edge::Right, EDGE + 8.f);
    m_touchButtons->layout().setWidth(Length::points(136.f));
    m_touchButtons->layout().setHeight(Length::points(72.f));
    m_touchButtons->setAccessibilityId("move");
    m_down = std::make_shared<Sign>(m_icons->sign(Icon::DOWN, 28.f), 56.f, 28.f, nullptr);
    m_down->setGhost(true);
    m_down->setAccessibilityId("down");
    absolute(*m_down, 0.f, 16.f, 0.f, 0.f);
    m_down->setHidden(true);
    m_touchButtons->addSubview(m_down);
    m_jump = std::make_shared<Sign>(m_icons->sign(Icon::UP, 34.f), 72.f, 34.f, nullptr);
    m_jump->setGhost(true);
    m_jump->setAccessibilityId("jump");
    absolute(*m_jump, 64.f, 0.f, 0.f, 0.f);
    m_touchButtons->addSubview(m_jump);
    m_touchButtons->setHidden(true);
    m_root->addSubview(m_touchButtons);
}

void Hud::buildChoices() {
    // The choices of what is in hand: a tray next to it — the shapes of the block in a row, the
    // paints under them. A tap anywhere else closes it.
    auto veil = std::make_shared<Veil>(CLEAR, [this] { showChoices(Choices::None); });
    veil->setAccessibilityId("choicesView");
    auto card = std::make_shared<Surface>(17.f, true);
    card->layout().setFlexDirection(FlexDirection::Column);
    card->layout().setAlignItems(Align::Center);
    card->layout().setPadding(CHOICES_PAD);
    card->layout().setGap(CHOICES_PAD);
    card->layout().setPositionType(PositionType::Absolute);
    m_shapesRow = stack(FlexDirection::Row, SLOT_GAP);
    m_shapesRow->setAccessibilityId("shapes");
    card->addSubview(m_shapesRow);
    m_paintsGrid = stack(FlexDirection::Row, SWATCH_GAP);
    m_paintsGrid->layout().setFlexWrap(Wrap::Wrap);
    m_paintsGrid->layout().setWidth(Length::points(PAINTS_WIDTH));
    m_paintsGrid->setAccessibilityId("paints");
    card->addSubview(m_paintsGrid);
    veil->addSubview(card);
    veil->setHidden(true);
    m_choicesCard = card;
    m_choicesVeil = veil;
    m_root->addSubview(m_choicesVeil);
}

void Hud::buildCatalog() {
    // A card over a veil: the kinds on top — signs, the one that is open with its name —, the
    // things of that kind below. A tap on the veil, outside the card, closes it.
    auto veil = std::make_shared<Veil>(VEIL, [this] { showCatalog(false); });
    veil->layout().setJustifyContent(Justify::Center);
    veil->layout().setAlignItems(Align::Center);
    veil->setAccessibilityId("catalogView");
    auto card = std::make_shared<Surface>(22.f);
    card->layout().setWidth(Length::percent(88.f));
    card->layout().setHeight(Length::percent(84.f));
    card->layout().setFlexDirection(FlexDirection::Column);
    card->layout().setPadding(14.f);
    card->layout().setGap(8.f);
    auto top = stack(FlexDirection::Row, 6.f);
    top->layout().setAlignItems(Align::Start);
    auto tabs = stack(FlexDirection::Row, 3.f);
    tabs->layout().setFlexWrap(Wrap::Wrap);
    tabs->layout().setFlexGrow(1.f);
    tabs->layout().setFlexShrink(1.f);
    tabs->layout().setFlexBasis(0.f);
    for (const Kindred &kindred : CATEGORIES) {
        auto tab = std::make_shared<Pill>(0.f, 40.f, [this, category = kindred.category] { fillCatalog(category); });
        tab->setBare(true);
        tab->setGround(Ground::Card);
        tab->setAccessibilityId(std::string("category.") + kindred.name);
        tab->layout().setFlexDirection(FlexDirection::Row);
        tab->layout().setGap(7.f);
        tab->layout().setPadding(Edge::Horizontal, 9.f);
        auto sign = picture(m_icons->sign(kindred.sign, 26.f), 26.f);
        sign->setTintColor(kindred.tint);
        tab->addSubview(sign);
        auto name = label(kindred.name, 14.f, INK, FontWeight::Bold);
        name->setCollapsed(true);
        tab->addSubview(name);
        tabs->addSubview(tab);
        m_categoryTabs.push_back({tab, name});
    }
    top->addSubview(tabs);
    auto close = std::make_shared<Sign>(m_icons->sign(Icon::CLOSE, 20.f), 40.f, 20.f, [this] { showCatalog(false); });
    close->setGround(Ground::Card);
    close->setTint(INK_SOFT);
    close->setAccessibilityId("closeCatalog");
    top->addSubview(close);
    card->addSubview(top);
    auto scroll = std::make_shared<ScrollView>();
    scroll->layout().setFlexGrow(1.f);
    scroll->setBackgroundColor(CLEAR);
    m_catalogGrid = stack(FlexDirection::Row, 4.f);
    m_catalogGrid->layout().setFlexWrap(Wrap::Wrap);
    m_catalogGrid->layout().setWidth(Length::percent(100.f));
    m_catalogGrid->setAccessibilityId("catalogItems");
    scroll->getContentView()->addSubview(m_catalogGrid);
    scroll->setAutomaticallyAdjustsContentSize(true);
    card->addSubview(scroll);
    veil->addSubview(card);
    veil->setHidden(true);
    m_catalog = veil;
    m_root->addSubview(m_catalog);
}

void Hud::buildShapes() {
    // A card like the one of all the blocks: on top what the shapes are of and their sets — signs,
    // the one that is open with its name —, below them the shapes of that set, each with its
    // picture and its name.
    auto veil = std::make_shared<Veil>(VEIL, [this] { showShapes(false); });
    veil->layout().setJustifyContent(Justify::Center);
    veil->layout().setAlignItems(Align::Center);
    veil->setAccessibilityId("shapesView");
    auto card = std::make_shared<Surface>(22.f);
    card->layout().setWidth(Length::percent(88.f));
    // Two rows of shapes under the row of the sets: no set has more on a phone.
    card->layout().setHeight(Length::points(278.f));
    card->layout().setMaxHeight(Length::percent(84.f));
    card->layout().setFlexDirection(FlexDirection::Column);
    card->layout().setPadding(14.f);
    card->layout().setGap(8.f);
    auto top = stack(FlexDirection::Row, 8.f);
    top->layout().setAlignItems(Align::Start);
    m_shapesBlock = picture(PandaUI::TextureHandle(), 36.f);
    m_shapesBlock->layout().setMargin(Edge::Top, 2.f);
    top->addSubview(m_shapesBlock);
    auto tabs = stack(FlexDirection::Row, 3.f);
    tabs->layout().setFlexWrap(Wrap::Wrap);
    tabs->layout().setFlexGrow(1.f);
    tabs->layout().setFlexShrink(1.f);
    tabs->layout().setFlexBasis(0.f);
    for (const ShapeKindred &kindred : SHAPE_SETS) {
        auto tab = std::make_shared<Pill>(0.f, 40.f, [this, set = kindred.set] { fillShapes(set); });
        tab->setBare(true);
        tab->setGround(Ground::Card);
        tab->setAccessibilityId(std::string("shapeSet.") + kindred.name);
        tab->layout().setFlexDirection(FlexDirection::Row);
        tab->layout().setGap(7.f);
        tab->layout().setPadding(Edge::Horizontal, 9.f);
        auto sign = picture(m_icons->sign(kindred.sign, 26.f), 26.f);
        sign->setTintColor(kindred.tint);
        tab->addSubview(sign);
        auto name = label(kindred.name, 14.f, INK, FontWeight::Bold);
        name->setCollapsed(true);
        tab->addSubview(name);
        tabs->addSubview(tab);
        m_setTabs.push_back({kindred.set, tab, name});
    }
    top->addSubview(tabs);
    auto close = std::make_shared<Sign>(m_icons->sign(Icon::CLOSE, 20.f), 40.f, 20.f, [this] { showShapes(false); });
    close->setGround(Ground::Card);
    close->setTint(INK_SOFT);
    close->setAccessibilityId("closeShapes");
    top->addSubview(close);
    card->addSubview(top);
    auto scroll = std::make_shared<ScrollView>();
    scroll->layout().setFlexGrow(1.f);
    scroll->setBackgroundColor(CLEAR);
    m_shapesGrid = stack(FlexDirection::Row, 4.f);
    m_shapesGrid->layout().setFlexWrap(Wrap::Wrap);
    m_shapesGrid->layout().setWidth(Length::percent(100.f));
    m_shapesGrid->setAccessibilityId("shapeItems");
    scroll->getContentView()->addSubview(m_shapesGrid);
    scroll->setAutomaticallyAdjustsContentSize(true);
    card->addSubview(scroll);
    veil->addSubview(card);
    veil->setHidden(true);
    m_shapes = veil;
    m_root->addSubview(m_shapes);
}

bool Hud::hasChoices(const Brush &brush) {
    return Builder::shapesOf(brush.kind).size() > 1 || Blocks::info(brush.kind).paintable;
}

void Hud::tapSlot(int slot) {
    // The slot in hand, tapped again, opens the choices of its block; any other comes into the hand.
    if (slot == m_shown.slot && m_shown.tool == Tool::Build && !m_catalogShown) {
        toggleChoices();
        return;
    }
    showChoices(Choices::None);
    if (m_actions.selectSlot) { m_actions.selectSlot(slot); }
}

void Hud::tapTool(Tool tool) {
    // The brush in hand, tapped again, opens its paints; any other tool comes into the hand.
    if (tool == Tool::Paint && m_shown.tool == Tool::Paint && !m_catalogShown) {
        toggleChoices();
        return;
    }
    showChoices(Choices::None);
    if (m_actions.selectTool) { m_actions.selectTool(tool); }
}

void Hud::toggleCatalog() {
    showChoices(Choices::None);
    showShapes(false);
    showCatalog(!m_catalogShown);
}

void Hud::toggleChoices() {
    showCatalog(false);
    if (m_shapesShown) {
        showShapes(false);
        return;
    }
    if (m_choices != Choices::None) {
        showChoices(Choices::None);
        return;
    }
    // The brush has its paints; a block its shapes and paints — a flower has neither.
    if (m_shown.tool == Tool::Paint) {
        showChoices(Choices::Brush);
    } else if (m_shown.tool == Tool::Build && hasChoices(m_shown.brush)) {
        showChoices(Choices::Block);
    }
}

void Hud::closeOverlays() {
    showCatalog(false);
    showShapes(false);
    showChoices(Choices::None);
}

void Hud::blocksChanged() {
    if (!m_root) { return; }
    for (size_t i = 0; i < m_slotIcons.size(); i++) {
        m_slotIcons[i]->setTexture(i < m_shown.hotbar.size() ? m_icons->icon(cellOf(m_shown.hotbar[i])) : PandaUI::TextureHandle());
    }
    // What is closed is filled as it opens: until then it keeps no picture that is gone.
    if (m_catalogShown) {
        fillCatalog(m_category);
    } else {
        m_catalogGrid->removeAllSubviews();
    }
    if (m_choices != Choices::None) {
        fillChoices();
    } else {
        m_shapesRow->removeAllSubviews();
    }
    if (m_shapesShown) {
        fillShapes(m_shapeSet);
    } else {
        m_shapesGrid->removeAllSubviews();
        m_shapesBlock->setTexture(PandaUI::TextureHandle());
    }
}

void Hud::showCatalog(bool shown) {
    if (m_catalogShown == shown) { return; }
    m_catalogShown = shown;
    m_catalog->setHidden(!shown);
    if (shown) { fillCatalog(m_category); }
}

void Hud::showShapes(bool shown) {
    if (m_shapesShown == shown) { return; }
    m_shapesShown = shown;
    m_shapes->setHidden(!shown);
    if (shown) { fillShapes(m_shapeSet); }
}

void Hud::fillShapes(ShapeSet set) {
    const Brush &brush = m_shown.brush;
    const std::vector<Shape> shapes = Builder::shapesOf(brush.kind);
    const auto has = [&](ShapeSet of) {
        return std::any_of(shapes.begin(), shapes.end(), [&](Shape shape) { return Blocks::shape(shape).set == of; });
    };
    // The set of the shape in hand opens first; a set the block does not take gives way to one it does.
    const ShapeSet inHand = Blocks::shape(brush.shape).set;
    if (!m_shapesFilled && has(inHand) && inHand != ShapeSet::Basic) { set = inHand; }
    if (!has(set)) {
        for (const SetTab &tab : m_setTabs) {
            if (has(tab.set)) {
                set = tab.set;
                break;
            }
        }
    }
    m_shapeSet = set;
    m_shapesFilled = true;
    Brush plain = brush;
    plain.shape = Builder::defaultShape(brush.kind);
    m_shapesBlock->setTexture(m_icons->icon(cellOf(plain)));
    for (const SetTab &tab : m_setTabs) {
        const bool open = tab.set == set;
        tab.pill->setCollapsed(!has(tab.set));
        tab.pill->setChosen(open);
        tab.name->setCollapsed(!open);
    }
    m_shapesGrid->removeAllSubviews();
    for (Shape shape : shapes) {
        if (Blocks::shape(shape).set != set) { continue; }
        auto item = std::make_shared<Pill>(88.f, 94.f, [this, shape] {
            if (m_actions.selectShape) { m_actions.selectShape(shape); }
            showShapes(false);
        });
        item->setBare(true);
        item->setGround(Ground::Card);
        item->setAccessibilityId(std::string("shape.") + Blocks::shapeName(shape));
        item->layout().setFlexDirection(FlexDirection::Column);
        item->layout().setGap(2.f);
        Brush shaped = brush;
        shaped.shape = shape;
        item->addSubview(picture(m_icons->icon(cellOf(shaped)), 58.f));
        auto name = label(Blocks::shapeName(shape), 11.f, INK_SOFT);
        name->setTextAlignment(TextAlignment::Center);
        name->setNumberOfLines(2);
        name->layout().setWidth(Length::points(84.f));
        item->addSubview(name);
        item->setChosen(shape == brush.shape);
        m_shapesGrid->addSubview(item);
    }
    m_shapes->setNeedsLayout();
}

void Hud::showChoices(Choices choices) {
    if (m_choices == choices) { return; }
    m_choices = choices;
    m_choicesVeil->setHidden(choices == Choices::None);
    if (choices != Choices::None) { fillChoices(); }
}

void Hud::fillCatalog(Category category) {
    m_category = category;
    for (size_t i = 0; i < m_categoryTabs.size(); i++) {
        const bool open = CATEGORIES[i].category == category;
        m_categoryTabs[i].pill->setChosen(open);
        m_categoryTabs[i].name->setCollapsed(!open);
    }
    m_catalogGrid->removeAllSubviews();
    for (Kind kind : Blocks::catalog()) {
        const BlockInfo &info = Blocks::info(kind);
        if (info.category != category) { continue; }
        auto item = std::make_shared<Pill>(88.f, 94.f, [this, kind] {
            if (m_actions.chooseKind) { m_actions.chooseKind(kind); }
            showCatalog(false);
        });
        item->setBare(true);
        item->setGround(Ground::Card);
        item->setAccessibilityId(std::string("item.") + info.name);
        item->layout().setFlexDirection(FlexDirection::Column);
        item->layout().setGap(2.f);
        Brush brush;
        brush.kind = kind;
        brush.shape = Builder::defaultShape(kind);
        item->addSubview(picture(m_icons->icon(cellOf(brush)), 58.f));
        auto name = label(info.name, 11.f, INK_SOFT);
        name->setTextAlignment(TextAlignment::Center);
        name->setNumberOfLines(2);
        name->layout().setWidth(Length::points(84.f));
        item->addSubview(name);
        m_catalogGrid->addSubview(item);
    }
    m_catalog->setNeedsLayout();
}

void Hud::fillChoices() {
    const bool block = m_choices == Choices::Block;
    const Brush &brush = m_shown.brush;
    // The row: the plain shapes, the shape in hand when it is another, and the door to the rest.
    std::vector<Shape> shapes;
    bool more = false;
    if (block) {
        const std::vector<Shape> all = Builder::shapesOf(brush.kind);
        for (Shape shape : all) {
            if (Blocks::shape(shape).set == ShapeSet::Basic || all.size() == 1) {
                shapes.push_back(shape);
            } else {
                more = true;
            }
        }
        if (more && std::find(shapes.begin(), shapes.end(), brush.shape) == shapes.end() &&
            std::find(all.begin(), all.end(), brush.shape) != all.end()) {
            shapes.push_back(brush.shape);
        }
    }
    const bool showShapes = shapes.size() > 1 || more;
    const bool showPaints = !block || Blocks::info(brush.kind).paintable;

    // The shapes stand in one row, as wide as the screen lets them: on a narrow phone they are
    // smaller, as the slots of the hands are.
    const float count = static_cast<float>(shapes.size() + (more ? 1 : 0));
    const float left = std::max(0.f, m_safeArea.left) + EDGE, right = m_width - std::max(0.f, m_safeArea.right) - EDGE;
    const float fits = count > 0.f ? std::floor((right - left - 2.f * CHOICES_PAD - (count - 1.f) * SLOT_GAP) / count) : SHAPE;
    const float side = m_width > 0.f ? std::clamp(fits, 24.f, SHAPE) : SHAPE;

    m_shapesRow->removeAllSubviews();
    m_shapesRow->setCollapsed(!showShapes);
    if (showShapes) {
        for (Shape shape : shapes) {
            auto pill = std::make_shared<Pill>(side, side, [this, shape] {
                if (m_actions.selectShape) { m_actions.selectShape(shape); }
                showChoices(Choices::None);
            });
            pill->setBare(true);
            pill->setGround(Ground::Tray);
            pill->setAccessibilityId(std::string("shape.") + Blocks::shapeName(shape));
            Brush shaped = brush;
            shaped.shape = shape;
            pill->addSubview(picture(m_icons->icon(cellOf(shaped)), side - 8.f));
            pill->setChosen(shape == brush.shape);
            m_shapesRow->addSubview(pill);
        }
        if (more) {
            auto door = std::make_shared<Sign>(m_icons->sign(Icon::SHAPES, side - 18.f), side, side - 18.f, [this] {
                showChoices(Choices::None);
                m_shapesFilled = false; // it opens on the set of the shape in hand
                this->showShapes(true);
            });
            door->setGround(Ground::Tray);
            door->setTint(ACCENT);
            door->setAccessibilityId("moreShapes");
            m_shapesRow->addSubview(door);
        }
    }

    m_paintsGrid->removeAllSubviews();
    m_paintsGrid->setCollapsed(!showPaints);
    if (showPaints) {
        const uint8_t current = block ? brush.paint : m_shown.paint;
        for (int i = 0; i < Palette::COUNT; i++) {
            const uint8_t paint = static_cast<uint8_t>(i);
            const auto choose = [this, paint, block] {
                const std::function<void(uint8_t)> &take = block ? m_actions.paintBlock : m_actions.selectPaint;
                if (take) { take(paint); }
                showChoices(Choices::None);
            };
            std::shared_ptr<View> swatch;
            if (i == 0) {
                // No paint: the thing as it is.
                auto none = std::make_shared<Sign>(m_icons->sign(Icon::NOPAINT, 26.f), SWATCH, 26.f, choose);
                none->setGround(Ground::Tray);
                none->setChosen(current == 0);
                swatch = none;
            } else {
                auto pill = std::make_shared<Pill>(SWATCH, SWATCH, choose);
                pill->surface().setCornerRadius(SWATCH * 0.5f);
                pill->setTint(display(Palette::color(paint)));
                pill->setChosen(current == paint);
                swatch = pill;
            }
            swatch->setAccessibilityId(std::string("paint.") + Palette::color(paint).name);
            m_paintsGrid->addSubview(swatch);
        }
    }

    // The tray stands next to what it is of — over the slot in hand, under the brush — and stays
    // on the screen.
    const float shapesWidth = showShapes ? count * side + (count - 1.f) * SLOT_GAP : 0.f;
    const float width = std::max(shapesWidth, showPaints ? PAINTS_WIDTH : 0.f) + 2.f * CHOICES_PAD;
    const float height = 2.f * CHOICES_PAD + (showShapes ? side : 0.f) + (showShapes && showPaints ? CHOICES_PAD : 0.f) +
                         (showPaints ? 2.f * SWATCH + SWATCH_GAP : 0.f);
    float x = left - 4.f, y = std::max(0.f, m_safeArea.top) + EDGE + SIGN + 2.f;
    if (block) {
        const float slot = (m_width - m_trayWidth) * 0.5f + TRAY_PAD + (static_cast<float>(m_shown.slot) + 0.5f) * m_slotSize +
                           static_cast<float>(m_shown.slot) * SLOT_GAP;
        x = slot - width * 0.5f;
        y = m_height - std::max(0.f, m_safeArea.bottom) - (EDGE - 2.f + m_slotSize + 2.f * TRAY_PAD) - 6.f - height;
    }
    m_choicesCard->layout().setPosition(Edge::Left, Length::points(std::clamp(x, left, std::max(left, right - width))));
    m_choicesCard->layout().setPosition(Edge::Top, Length::points(std::max(0.f, y)));
    m_choicesVeil->setNeedsLayout();
}

void Hud::setHidden(bool hidden) {
    if (m_root) { m_root->setOpacity(hidden ? 0.f : 1.f); }
}

void Hud::pin(View &view, Edge edge, float distance) {
    float inset = 0.f;
    switch (edge) {
        case Edge::Left: inset = m_safeArea.left; break;
        case Edge::Right: inset = m_safeArea.right; break;
        case Edge::Top: inset = m_safeArea.top; break;
        case Edge::Bottom: inset = m_safeArea.bottom; break;
        default: break;
    }
    view.layout().setPosition(edge, Length::points(distance + std::max(0.f, inset)));
    for (Pin &p : m_pins) {
        if (p.view == &view && p.edge == edge) {
            p.distance = distance;
            return;
        }
    }
    m_pins.push_back({&view, edge, distance});
}

void Hud::applyMetrics() {
    // The pins follow the notch and the home bar.
    const std::vector<Pin> pins = m_pins;
    for (const Pin &p : pins) { pin(*p.view, p.edge, p.distance); }

    // The tray of the hands takes the width there is: ten buttons, smaller on a narrow phone.
    const float left = std::max(0.f, m_safeArea.left), right = std::max(0.f, m_safeArea.right);
    const float fixed = 2.f * TRAY_PAD + static_cast<float>(SLOTS - 1) * SLOT_GAP + DIVIDER;
    const float room = m_width - left - right - 2.f * EDGE - fixed;
    const float slot = std::clamp(std::floor(room / static_cast<float>(SLOTS + 1)), MIN_SLOT, MAX_SLOT);
    m_slotSize = slot;
    m_trayWidth = fixed + static_cast<float>(SLOTS + 1) * slot;
    for (size_t i = 0; i < m_slots.size(); i++) {
        m_slots[i]->resize(slot, slot);
        resize(*m_slotIcons[i], slot - 10.f);
        m_slotMarks[i]->layout().setPosition(Edge::Left, Length::points((slot - MARK) * 0.5f));
    }
    m_divider->layout().setHeight(Length::points(slot - 16.f));
    m_more->resize(slot, std::min(28.f, slot - 12.f));
    // What stands on the tray of the hands.
    const float above = EDGE - 2.f + slot + 2.f * TRAY_PAD;
    pin(*m_hintRow, Edge::Bottom, above + 10.f);
    pin(*m_touchButtons, Edge::Bottom, above + 14.f);
    if (m_choices != Choices::None) { fillChoices(); }
    m_root->setNeedsLayout();
}

void Hud::burstHearts() {
    for (int i = 0; i < 4; i++) {
        Floating f;
        f.view = picture(m_icons->sign(Icon::HEART, 30.f), 30.f);
        f.view->layout().setPositionType(PositionType::Absolute);
        f.age = -0.12f * static_cast<float>(i); // one after another
        f.drift = (static_cast<float>(i % 2) * 2.f - 1.f) * (10.f + 6.f * static_cast<float>(i));
        f.view->setHidden(true);
        m_tagLayer->addSubview(f.view);
        m_floating.push_back(f);
    }
}

void Hud::update(const HudState &state, HudButtons &buttons) {
    const EdgeInsets insets = PandaUI::Window::main().getSafeAreaInsets();
    const float width = static_cast<float>(Bamboo::ApplicationAPI::getWidth());
    const float screenHeight = static_cast<float>(Bamboo::ApplicationAPI::getHeight());
    if (!(insets == m_safeArea) || width != m_width || screenHeight != m_height) {
        m_safeArea = insets;
        m_width = width;
        m_height = screenHeight;
        applyMetrics();
    }
    // The hearts rise from the middle of the screen, sway and fade.
    if (!m_floating.empty()) {
        const float height = m_root->getFrame().size.height;
        for (Floating &f : m_floating) {
            f.age += 1.f / 60.f;
            if (f.age < 0.f) { continue; }
            const float t = f.age / 1.4f;
            f.view->setHidden(false);
            f.view->layout().setPosition(Edge::Left, Length::points(width * 0.5f - 15.f + f.drift * t + 8.f * std::sin(t * 9.f)));
            f.view->layout().setPosition(Edge::Top, Length::points(height * 0.55f - 150.f * t));
            f.view->setOpacity(std::clamp(1.f - t * t, 0.01f, 1.f));
        }
        std::erase_if(m_floating, [this](const Floating &f) {
            if (f.age < 1.4f) { return false; }
            m_tagLayer->removeSubview(f.view);
            return true;
        });
        m_root->setNeedsLayout();
    }

    // The buttons of the right thumb.
    if (m_first || state.touch != m_shown.touch) { m_touchButtons->setHidden(!state.touch); }
    const bool jumpHeld = state.touch && m_jump->held();
    buttons.jump = jumpHeld && !m_jumpWasHeld;
    buttons.jumpHeld = jumpHeld;
    m_jumpWasHeld = jumpHeld;
    buttons.down = state.touch && state.flying && m_down->held();
    if (m_first || state.flying != m_shown.flying) {
        m_down->setHidden(!state.flying);
        m_jump->setChosen(state.flying);
    }

    if (m_first || state.status != m_shown.status) { m_status->setText(state.status); }
    if (m_first || state.title != m_shown.title) {
        // The title fades as a whole: its plate and its words.
        m_title->setHidden(state.title <= 0.f);
        m_title->setOpacity(state.title);
    }
    if (m_first || state.notice != m_shown.notice) {
        m_noticeText->setText(state.notice);
        m_notice->setHidden(state.notice.empty());
    }
    // A tag per player, made as players come; the tags of players that left hide.
    while (m_tags.size() < state.tags.size()) {
        auto tag = std::make_shared<Panel>();
        tag->setUserInteractionEnabled(false);
        tag->setBackgroundColor(PLATE);
        tag->surface().setCornerRadius(9.f);
        tag->layout().setPadding(Edge::Horizontal, 8.f);
        tag->layout().setPadding(Edge::Vertical, 2.f);
        tag->layout().setPositionType(PositionType::Absolute);
        tag->addSubview(label("", 13.f, INK, FontWeight::Bold));
        m_tagLayer->addSubview(tag);
        m_tags.push_back(tag);
    }
    for (size_t i = 0; i < m_tags.size(); i++) {
        const bool shown = i < state.tags.size();
        m_tags[i]->setHidden(!shown);
        if (!shown) { continue; }
        const HudState::Tag &t = state.tags[i];
        auto text = std::static_pointer_cast<Label>(m_tags[i]->getSubviews()[0]);
        if (text->getText() != t.text) { text->setText(t.text); }
        // Centered over the point: the width of a tag is about its text.
        const float tagWidth = 16.f + 7.5f * static_cast<float>(t.text.size());
        m_tags[i]->layout().setPosition(Edge::Left, Length::points(t.position.x - tagWidth * 0.5f));
        m_tags[i]->layout().setPosition(Edge::Top, Length::points(t.position.y - 22.f));
    }
    if (!state.tags.empty() || !m_shown.tags.empty()) { m_root->setNeedsLayout(); }

    // The hands.
    const bool build = state.tool == Tool::Build;
    if (m_first || state.hotbar != m_shown.hotbar || state.slot != m_shown.slot || build != (m_shown.tool == Tool::Build)) {
        for (size_t i = 0; i < m_slots.size(); i++) {
            const bool inHand = static_cast<int>(i) == state.slot;
            m_slots[i]->setChosen(inHand);
            const bool held = i < state.hotbar.size();
            m_slotIcons[i]->setTexture(held ? m_icons->icon(cellOf(state.hotbar[i])) : PandaUI::TextureHandle());
            // The slot in hand, tapped again, opens the choices of its block: a mark says so.
            m_slotMarks[i]->setHidden(!(inHand && build && held && hasChoices(state.hotbar[i])));
        }
    }
    // The window of the shapes is of the block in hand: it closes with another tool and follows another block.
    if (m_shapesShown) {
        if (state.tool != Tool::Build) {
            showShapes(false);
        } else if (!(state.brush == m_shown.brush)) {
            m_shown.brush = state.brush;
            fillShapes(m_shapeSet);
        }
    }
    // The choices follow what is in hand, and close when it is another tool.
    if (m_choices != Choices::None) {
        const Tool theirs = m_choices == Choices::Block ? Tool::Build : Tool::Paint;
        if (state.tool != theirs) {
            showChoices(Choices::None);
        } else if (!(state.brush == m_shown.brush) || state.slot != m_shown.slot || state.paint != m_shown.paint) {
            m_shown.brush = state.brush;
            m_shown.slot = state.slot;
            m_shown.paint = state.paint;
            fillChoices();
        }
    }

    // The tools.
    if (m_first || state.tool != m_shown.tool) {
        for (size_t i = 0; i < m_tools.size(); i++) { m_tools[i]->setChosen(static_cast<int>(i) == static_cast<int>(state.tool)); }
    }
    if (m_first || state.area != m_shown.area) {
        m_area->setChosen(state.area);
        m_stepper->setHidden(!state.area);
        m_root->setNeedsLayout();
    }
    if (m_first || state.areaHeight != m_shown.areaHeight) { m_heightLabel->setText(std::to_string(state.areaHeight)); }
    if (m_first || state.canUndo != m_shown.canUndo) { m_undo->setPale(!state.canUndo); }

    // The drop of paint on the brush: its paint — an empty ring when it takes the paint off —,
    // ringed in honey while the brush is in hand: a tap on the brush opens its paints then.
    const bool painting = state.tool == Tool::Paint;
    if (m_first || painting != (m_shown.tool == Tool::Paint) || state.paint != m_shown.paint) {
        m_paintDot->setHidden(state.paint == 0 && !painting);
        m_paintDot->setBackgroundColor(state.paint == 0 ? Color(0.f, 0.f, 0.f, 0.35f) : display(Palette::color(state.paint)));
        m_paintDot->surface().setBorderColor(painting ? ACCENT : INK);
    }
    // The words of the first start give way to the choices.
    const std::string hint = m_choices != Choices::None ? std::string() : state.hint;
    if (m_first || hint != m_hintText->getText()) {
        m_hintText->setText(hint);
        m_hint->setHidden(hint.empty());
    }

    if (m_first || state.crosshair != m_shown.crosshair) { m_crosshair->setHidden(!state.crosshair); }

    m_stickRing->setHidden(!state.stickActive);
    m_stickThumb->setHidden(!state.stickActive);
    if (state.stickActive) {
        m_stickRing->layout().setPosition(Edge::Left, Length::points(state.stickOrigin.x - STICK));
        m_stickRing->layout().setPosition(Edge::Top, Length::points(state.stickOrigin.y - STICK));
        m_stickThumb->layout().setPosition(Edge::Left, Length::points(state.stickThumb.x - THUMB));
        m_stickThumb->layout().setPosition(Edge::Top, Length::points(state.stickThumb.y - THUMB));
        // A run is honey: the dot under the thumb and the rim it reached.
        const bool runs = state.pace > 1.25f;
        if (m_first || runs != m_stickRuns) {
            m_stickRuns = runs;
            m_stickThumb->setBackgroundColor(runs ? Color(ACCENT.r, ACCENT.g, ACCENT.b, 0.85f) : Color(INK.r, INK.g, INK.b, 0.7f));
            m_stickRing->surface().setBorderColor(runs ? ACCENT : GHOST_RIM);
        }
        m_root->setNeedsLayout();
    }
    m_shown = state;
    m_first = false;
}

} // namespace nl
