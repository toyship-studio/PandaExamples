#include "UI/Title.hpp"

#include "Game/Avatars.hpp"
#include "Generated/Packs.hpp"
#include "UI/Cards.hpp"
#include "UI/Style.hpp"
#include "World/Starters.hpp"

#include <Bamboo/ApplicationAPI.hpp>

#include <algorithm>
#include <cmath>

namespace nl {

using namespace PandaUI;
using namespace Style;

namespace {
    constexpr float PANEL_WIDE = 304.f;  // the first page, across
    constexpr float PANEL_MOST = 46.f;   // and what it takes of the screen at most, in percent
    constexpr float LOW_SCREEN = 380.f;  // a screen lower than this is a phone held sideways
    constexpr float FACE = 62.f;         // the face of an animal: the place to touch
    constexpr float CORNER_SIGN = 46.f;
    // The page of the islands. A card of an island is its picture over its name: four in a row,
    // as wide as the screen lets them.
    constexpr float ISLANDS_WIDE = 760.f;
    constexpr int ISLANDS_IN_ROW = 4;
    constexpr float ISLAND_MOST = 164.f, ISLAND_LEAST = 104.f; // how wide a card of an island is
    constexpr float ISLAND_GAP = 6.f;
    constexpr float ISLAND_RIM = 8.f;    // of the card around its picture
    constexpr float ISLAND_UNDER = 30.f; // of the card under and over its picture: the name, the rim
    constexpr float ISLAND_BIN = 40.f;
    constexpr float NEW_HEADING = 38.f; // the heading over what a new island begins with, and the room around it

    // The faces of the animals, in their order (Animals).
    const Icon::Id FACES[Animals::COUNT] = {Icon::BUNNY, Icon::FOX, Icon::BEAR, Icon::CAT, Icon::OWL, Icon::DEER};
    const Color MEADOW(0.66f, 0.89f, 0.55f, 1.f);
    const Color SKY(0.70f, 0.85f, 1.f, 1.f);

    // Whose music plays, as its makers ask to be named (CREDITS.md of the project has the same,
    // with the pieces and where they come from).
    const char *const MUSIC_CREDITS[] = {
        "Contains music (c)2025 Retro Indie Josh (https://retroindiejosh.itch.io)\n"
        "Licensed under Creative Commons Attribution 4.0 International",
        "\"Menu Soundtrack\" by Chiphead64, before that Cactusdude (https://chiphead64.itch.io)\n"
        "Licensed under Creative Commons Attribution 4.0 International",
    };
    const char *const LICENSE_NOTE = "The license in full: https://creativecommons.org/licenses/by/4.0/\n"
                                     "The music is played as its makers recorded it; the game only sets how loud each piece is.";

    std::string friendsKey(const TitleState &state) {
        std::string key;
        for (const Bamboo::Net::LocalService &s : state.islands) { key += s.id + ":" + s.name + ","; }
        return key;
    }
} // namespace

Title::Way Title::way(TextureHandle sign, Color tint, const std::string &name, const std::string &id, std::function<void()> onTap) {
    Way way;
    way.pill = std::make_shared<Pill>(0.f, 48.f, std::move(onTap));
    way.pill->setGround(Ground::Tray);
    way.pill->setBare(true);
    way.pill->setAccessibilityIdentifier(id);
    way.pill->layout().setFlexDirection(FlexDirection::Row);
    way.pill->layout().setJustifyContent(Justify::Start);
    way.pill->layout().setPadding(Edge::Horizontal, 10.f);
    way.pill->layout().setGap(12.f);
    way.picture = picture(sign, 30.f);
    way.picture->setTintColor(tint);
    way.pill->addSubview(way.picture);
    way.name = label(name, 17.f, INK, FontWeight::Bold);
    way.pill->addSubview(way.name);
    way.detail = label("", 13.f, INK_SOFT, FontWeight::Medium);
    way.detail->setTextAlignment(TextAlignment::Right);
    way.detail->layout().setFlexGrow(1.f);
    way.detail->layout().setFlexShrink(1.f);
    way.pill->addSubview(way.detail);
    m_ways.push_back(way);
    return way;
}

void Title::initialize(View &screen, IconRenderer &icons, TitleActions actions, std::vector<TextureHandle> looks) {
    m_icons = &icons;
    m_actions = std::move(actions);
    m_looks = std::move(looks);
    m_layer = passThrough();
    fill(*m_layer);
    m_layer->setAccessibilityIdentifier("title");
    buildMain();
    m_veil = std::make_shared<Veil>(VEIL, [this] { showPage(Page::Main); });
    m_veil->layout().setJustifyContent(Justify::Center);
    m_veil->layout().setAlignItems(Align::Center);
    m_layer->addSubview(m_veil);
    buildIslands();
    buildFriends();
    buildYou();
    buildCredits();
    showPage(Page::Main);
    m_layer->setHidden(true);
    screen.addSubview(m_layer);
}

void Title::buildMain() {
    // The first page stands on the left and leaves the island to be seen: the name of the game
    // and the ways into it.
    m_main = passThrough();
    fill(*m_main);
    m_main->layout().setFlexDirection(FlexDirection::Row);
    m_main->layout().setAlignItems(Align::Center);
    auto panel = std::make_shared<Surface>(26.f, true);
    panel->setAccessibilityIdentifier("titlePanel");
    panel->layout().setWidth(Length::points(PANEL_WIDE));
    panel->layout().setMaxWidth(Length::percent(PANEL_MOST));
    panel->layout().setFlexDirection(FlexDirection::Column);
    panel->layout().setPadding(16.f);
    panel->layout().setGap(2.f);
    m_panel = panel;

    m_gameName = label("Neverland", 38.f, INK, FontWeight::Bold);
    m_gameName->layout().setMargin(Edge::Left, 8.f);
    panel->addSubview(m_gameName);
    m_gameLine = Cards::lines("An island in the clouds to build with friends", 13.f, INK_SOFT, 2);
    m_gameLine->layout().setMargin(Edge::Left, 9.f);
    m_gameLine->layout().setMargin(Edge::Bottom, 8.f);
    panel->addSubview(m_gameLine);

    m_play = way(m_icons->sign(Icon::PLAY, 30.f), ACCENT, "Play", "play", [this] {
        if (m_actions.play) { m_actions.play(); }
    });
    // The way onto the island is the one a thumb looks for: it has a plate of its own.
    m_play.pill->setBare(false);
    m_yoursWay = way(m_icons->sign(Icon::SPROUT, 30.f), MEADOW, "Islands", "yourIslands", [this] {
        if (m_actions.listIslands) { m_actions.listIslands(); }
        showPage(Page::Islands);
    });
    m_friendsWay = way(m_icons->sign(Icon::FRIENDS, 30.f), SKY, "Friends", "friends", [this] { showPage(Page::Friends); });
    m_you = way(m_icons->sign(FACES[0], 34.f), Color(1.f, 1.f, 1.f, 1.f), "You", "you", [this] { showPage(Page::You); });
    for (const Way &w : m_ways) { panel->addSubview(w.pill); }

    // What just happened on a way: the island of a friend is not there any more.
    m_notice = Cards::lines("", 12.5f, ACCENT, 2);
    m_notice->layout().setMargin(Edge::Left, 9.f);
    m_notice->layout().setMargin(Edge::Top, 4.f);
    m_notice->setCollapsed(true);
    panel->addSubview(m_notice);
    m_main->addSubview(panel);
    m_layer->addSubview(m_main);

    // The upper right corner: the music and the credits.
    m_corner = passThrough();
    m_corner->layout().setPositionType(PositionType::Absolute);
    m_corner->layout().setFlexDirection(FlexDirection::Row);
    m_corner->layout().setAlignItems(Align::Center);
    m_music = std::make_shared<Sign>(m_icons->sign(Icon::MUSIC, 28.f), CORNER_SIGN, 28.f, [this] {
        if (m_actions.setMusic) { m_actions.setMusic(!m_musicOn); }
    });
    m_music->setAccessibilityIdentifier("music");
    m_corner->addSubview(m_music);
    auto credits = std::make_shared<Sign>(m_icons->sign(Icon::INFO, 26.f), CORNER_SIGN, 26.f, [this] { showPage(Page::Credits); });
    credits->setAccessibilityIdentifier("credits");
    m_corner->addSubview(credits);
    m_layer->addSubview(m_corner);
}

void Title::buildIslands() {
    // The islands of this device and what a new one begins with: pictures with names, in two
    // groups one over the other. The card is as high as they are; more than fit are scrolled to.
    auto card = Cards::card(ISLANDS_WIDE);
    // Beside the name of the page: what becomes of the island that is left.
    m_islandsNote = Cards::lines("", 12.f, INK_SOFT, 2);
    m_islandsNote->setTextAlignment(TextAlignment::Right);
    m_islandsNote->layout().setFlexShrink(1.f);
    card->addSubview(Cards::top(*m_icons, "Islands", [this] { showPage(Page::Main); }, nullptr, {m_islandsNote}));
    m_islandsScroll = std::make_shared<ScrollView>();
    m_islandsScroll->setBackgroundColor(CLEAR);
    auto list = stack(FlexDirection::Column, ISLAND_GAP);
    list->layout().setWidth(Length::percent(100.f));
    m_yours = stack(FlexDirection::Row, ISLAND_GAP);
    m_yours->layout().setFlexWrap(Wrap::Wrap);
    m_yours->setAccessibilityIdentifier("yourIslands");
    list->addSubview(m_yours);
    auto fresh = Cards::heading("A new island");
    fresh->layout().setMargin(Edge::Top, 8.f);
    list->addSubview(fresh);
    m_starters = stack(FlexDirection::Row, ISLAND_GAP);
    m_starters->layout().setFlexWrap(Wrap::Wrap);
    m_starters->setAccessibilityIdentifier("starters");
    list->addSubview(m_starters);
    m_islandsScroll->addSubview(list);
    m_islandsScroll->setAutomaticallyAdjustsContentSize(true);
    card->addSubview(m_islandsScroll);
    m_islandsPage = card;
    m_veil->addSubview(m_islandsPage);
}

void Title::buildFriends() {
    auto card = Cards::card(440.f);
    card->addSubview(Cards::top(*m_icons, "Friends", [this] { showPage(Page::Main); }, nullptr));
    auto text = stack(FlexDirection::Column, 8.f);
    text->addSubview(Cards::heading("Islands in this Wi-Fi"));
    m_friends = stack(FlexDirection::Column, 6.f);
    m_friends->setAccessibilityIdentifier("islands");
    text->addSubview(m_friends);
    // How a friend comes here: the same page of their game.
    auto open = Cards::lines("Your island is open to them too: it is on this page of their game.", 12.5f, INK_SOFT, 2);
    open->layout().setMargin(Edge::Top, 6.f);
    text->addSubview(open);
    card->addSubview(text);
    m_friendsPage = card;
    m_veil->addSubview(m_friendsPage);
}

void Title::buildYou() {
    auto card = Cards::card(440.f);
    card->addSubview(Cards::top(*m_icons, "You", [this] { showPage(Page::Main); }, nullptr));
    auto column = stack(FlexDirection::Column, 8.f);
    // Who you are — a face among six.
    auto you = stack(FlexDirection::Row, 5.f);
    you->addSubview(Cards::heading("You are"));
    m_animalName = label("", 13.f, ACCENT, FontWeight::Bold);
    you->addSubview(m_animalName);
    column->addSubview(you);
    auto animals = stack(FlexDirection::Row, 3.f);
    animals->layout().setFlexWrap(Wrap::Wrap);
    animals->layout().setMargin(Edge::Left, -5.f);
    for (int i = 0; i < Animals::COUNT; i++) {
        auto pill = std::make_shared<Pill>(FACE, FACE, [this, i] {
            if (m_actions.chooseAnimal) { m_actions.chooseAnimal(static_cast<uint8_t>(i)); }
        });
        pill->setBare(true);
        pill->setGround(Ground::Card);
        pill->setAccessibilityIdentifier(std::string("animal.") + Animals::name(static_cast<uint8_t>(i)));
        pill->addSubview(picture(m_icons->sign(FACES[i], FACE - 10.f), FACE - 10.f));
        animals->addSubview(pill);
        m_animals.push_back(pill);
    }
    column->addSubview(animals);

    // Under it: how the blocks look — a brick of every look, with its name.
    if (m_looks.size() > 1) {
        auto blocks = Cards::heading("Blocks");
        blocks->layout().setMargin(Edge::Top, 8.f);
        column->addSubview(blocks);
        auto looks = stack(FlexDirection::Row, 6.f);
        looks->layout().setFlexWrap(Wrap::Wrap);
        looks->layout().setMargin(Edge::Left, -5.f);
        for (size_t i = 0; i < m_looks.size() && i < static_cast<size_t>(Packs::COUNT); i++) {
            auto pill = std::make_shared<Pill>(0.f, 46.f, [this, i] {
                if (m_actions.choosePack) { m_actions.choosePack(static_cast<int>(i)); }
            });
            pill->setBare(true);
            pill->setGround(Ground::Card);
            pill->setAccessibilityIdentifier(std::string("pack.") + Packs::NAMES[i]);
            pill->layout().setFlexDirection(FlexDirection::Row);
            pill->layout().setGap(6.f);
            pill->layout().setPadding(Edge::Horizontal, 8.f);
            pill->addSubview(picture(m_looks[i], 36.f));
            pill->addSubview(label(Packs::NAMES[i], 14.f, INK));
            looks->addSubview(pill);
            m_packs.push_back(pill);
        }
        column->addSubview(looks);
    }
    card->addSubview(column);
    m_youPage = card;
    m_veil->addSubview(m_youPage);
}

void Title::buildCredits() {
    auto card = Cards::card(640.f);
    card->addSubview(Cards::top(*m_icons, "Credits", [this] { showPage(Page::Main); }, nullptr));
    auto text = stack(FlexDirection::Column, 10.f);
    text->setAccessibilityIdentifier("creditsText");
    text->addSubview(Cards::heading("Music"));
    for (const char *credit : MUSIC_CREDITS) { text->addSubview(Cards::lines(credit, 14.f, INK, 3)); }
    text->addSubview(Cards::lines(LICENSE_NOTE, 12.5f, INK_SOFT, 4));
    card->addSubview(text);
    m_credits = card;
    m_veil->addSubview(m_credits);
}

float Title::islandsRoom() {
    // What the list of the islands has of the height of the screen: the card without its rim
    // and its top.
    return static_cast<float>(Bamboo::ApplicationAPI::getHeight()) * Cards::HIGH / 100.f - Cards::PAD_TOP - Cards::PAD - Cards::SIGN - Cards::GAP;
}

float Title::islandWide() {
    // Four cards stand in a row, and two rows — the islands of this device, what a new one begins
    // with — show at once with the heading between them: on a phone held sideways too.
    const float across = std::min(ISLANDS_WIDE, static_cast<float>(Bamboo::ApplicationAPI::getWidth()) * Cards::WIDE / 100.f) - 2.f * Cards::PAD;
    const float byWidth = std::floor((across - 2.f - static_cast<float>(ISLANDS_IN_ROW - 1) * ISLAND_GAP) / static_cast<float>(ISLANDS_IN_ROW));
    const float high = (islandsRoom() - NEW_HEADING) * 0.5f;
    const float byHeight = (high - ISLAND_UNDER) * static_cast<float>(IconRenderer::SCENE_WIDTH) / static_cast<float>(IconRenderer::SCENE_HEIGHT) + 2.f * ISLAND_RIM;
    return std::floor(std::clamp(std::min(byWidth, byHeight), ISLAND_LEAST, ISLAND_MOST));
}

float Title::islandHigh(float wide) {
    return std::round((wide - 2.f * ISLAND_RIM) * static_cast<float>(IconRenderer::SCENE_HEIGHT) / static_cast<float>(IconRenderer::SCENE_WIDTH)) + ISLAND_UNDER;
}

std::shared_ptr<View> Title::islandCard(const IslandCard &card, bool bin, float wide) {
    const float high = islandHigh(wide), pictureWide = wide - 2.f * ISLAND_RIM, pictureHigh = high - ISLAND_UNDER;
    const Color WARNING(0.97f, 0.50f, 0.42f, 1.f);
    const bool armed = bin && !m_armed.empty() && m_armed == card.file;
    auto box = std::make_shared<Panel>();
    box->setBackgroundColor(CLEAR);
    box->layout().setWidth(Length::points(wide));
    box->layout().setHeight(Length::points(high));
    const IslandCard chosen = card;
    auto pill = std::make_shared<Pill>(wide, high, [this, chosen, armed] {
        // A tap beside the question takes it back.
        if (!m_armed.empty()) {
            m_armed.clear();
            m_cardsShown = "-";
            if (armed) { return; }
        }
        if (chosen.current) {
            if (m_actions.play) { m_actions.play(); }
        } else if (chosen.starter >= 0) {
            if (m_actions.newIsland) { m_actions.newIsland(chosen.starter); }
        } else if (m_actions.openIsland) {
            m_actions.openIsland(chosen.file);
        }
    });
    pill->setBare(true);
    pill->setGround(Ground::Card);
    pill->setChosen(card.current);
    pill->setAccessibilityIdentifier((card.starter >= 0 ? "starter." : card.current ? "island.home." : "island.") + card.name);
    pill->layout().setFlexDirection(FlexDirection::Column);
    pill->layout().setGap(2.f);
    if (card.picture.isValid()) {
        auto view = picture(card.picture, pictureWide);
        view->layout().setHeight(Length::points(pictureHigh));
        pill->addSubview(view);
    } else {
        // Its picture is being drawn: the sign of an island in its place.
        auto waits = stack(FlexDirection::Column, 0.f);
        waits->layout().setWidth(Length::points(pictureWide));
        waits->layout().setHeight(Length::points(pictureHigh));
        waits->layout().setJustifyContent(Justify::Center);
        waits->layout().setAlignItems(Align::Center);
        auto sign = picture(m_icons->sign(Icon::ISLAND, 44.f), 44.f);
        sign->setTintColor(INK_SOFT);
        waits->addSubview(sign);
        pill->addSubview(waits);
    }
    auto name = label(armed ? "Give it up?" : card.name, 13.f, armed ? WARNING : card.current ? ACCENT : INK, FontWeight::Bold);
    name->setTextAlignment(TextAlignment::Center);
    name->layout().setWidth(Length::points(wide - 8.f));
    pill->addSubview(name);
    absolute(*pill, 0.f, 0.f, wide, high);
    box->addSubview(pill);
    if (bin) {
        const std::string file = card.file;
        auto sign = std::make_shared<Sign>(m_icons->sign(armed ? Icon::CHECK : Icon::TRASH, 18.f), ISLAND_BIN, 18.f, [this, file, armed] {
            if (armed) {
                m_armed.clear();
                if (m_actions.dropIsland) { m_actions.dropIsland(file); }
            } else {
                m_armed = file;
            }
            m_cardsShown = "-";
        });
        sign->setGround(Ground::Card);
        sign->setTint(armed ? WARNING : INK_SOFT);
        sign->setAccessibilityIdentifier((armed ? "island.yes." : "island.bin.") + card.name);
        absolute(*sign, wide - ISLAND_BIN, 0.f, ISLAND_BIN, ISLAND_BIN);
        box->addSubview(sign);
    }
    return box;
}

void Title::fillIslands(const TitleState &state, float wide) {
    m_yours->removeAllSubviews();
    for (const IslandCard &card : state.yours) { m_yours->addSubview(islandCard(card, !card.current, wide)); }
    m_starters->removeAllSubviews();
    for (const IslandCard &card : state.starters) { m_starters->addSubview(islandCard(card, false, wide)); }
    // What becomes of the island at home when another takes its place, and of who visits it.
    std::string note = state.islandBuilt ? "The island you leave is kept." : "Nothing is built at home yet: that island is not kept.";
    if (state.visitors) { note += " Visitors go home."; }
    m_islandsNote->setText(note);
    // The list is as high as what is on it, and no higher than the screen lets it be.
    const auto rows = [&](size_t count) {
        const float lines = std::ceil(static_cast<float>(count) / static_cast<float>(ISLANDS_IN_ROW));
        return lines * islandHigh(wide) + std::max(0.f, lines - 1.f) * ISLAND_GAP;
    };
    const float all = rows(state.yours.size()) + NEW_HEADING + rows(state.starters.size());
    m_islandsScroll->layout().setHeight(Length::points(std::min(all, islandsRoom())));
    m_veil->setNeedsLayout();
}

void Title::fillFriends(const TitleState &state) {
    m_friends->removeAllSubviews();
    if (state.islands.empty()) {
        m_friends->addSubview(label("No other islands nearby yet", 14.f, INK_SOFT));
        // What keeps two devices from seeing each other, most of the time.
        m_friends->addSubview(Cards::lines("Same Wi-Fi? Local Network allowed in Settings?", 12.f, INK_SOFT, 2));
    }
    for (const Bamboo::Net::LocalService &island : state.islands) {
        auto visit = Cards::row(*m_icons, Icon::ISLAND, MEADOW, island.name, true, [this, island] {
            showPage(Page::Main);
            if (m_actions.visit) { m_actions.visit(island); }
        });
        visit->setAccessibilityIdentifier("visit." + island.name);
        m_friends->addSubview(visit);
    }
    m_veil->setNeedsLayout();
}

void Title::showPage(Page page) {
    m_page = page;
    if (!m_layer) { return; }
    // The first page and the cards take turns: a card stands in the middle, where the first
    // page would show under it.
    m_main->setHidden(page != Page::Main);
    m_corner->setHidden(page != Page::Main);
    m_veil->setHidden(page == Page::Main);
    // A card out of sight takes no room: the one shown stands in the middle.
    m_islandsPage->setCollapsed(page != Page::Islands);
    m_friendsPage->setCollapsed(page != Page::Friends);
    m_youPage->setCollapsed(page != Page::You);
    m_credits->setCollapsed(page != Page::Credits);
    m_armed.clear();
    m_cardsShown = "-";
    m_layer->setNeedsLayout();
}

bool Title::back() {
    if (!m_open || m_page == Page::Main) { return false; }
    showPage(Page::Main);
    return true;
}

void Title::shutdown() {
    m_layer.reset();
    m_main.reset();
    m_corner.reset();
    m_panel.reset();
    m_gameName.reset();
    m_gameLine.reset();
    m_notice.reset();
    m_ways.clear();
    m_play = m_yoursWay = m_friendsWay = m_you = Way();
    m_music.reset();
    m_veil.reset();
    m_islandsPage.reset();
    m_friendsPage.reset();
    m_youPage.reset();
    m_credits.reset();
    m_islandsNote.reset();
    m_islandsScroll.reset();
    m_yours.reset();
    m_starters.reset();
    m_friends.reset();
    m_animals.clear();
    m_animalName.reset();
    m_packs.clear();
}

void Title::show(bool shown) {
    m_open = shown;
    if (!m_layer) { return; }
    m_layer->setHidden(!shown);
    if (shown) { showPage(Page::Main); }
    m_friendsShown = "-";
}

void Title::applyMetrics(float width, float height, const EdgeInsets &insets) {
    // A phone held sideways is low: the name and the ways are smaller there, and the page keeps
    // out of the notch.
    const bool low = height < LOW_SCREEN;
    m_gameName->setFont(Font(low ? 30.f : 38.f, FontWeight::Bold));
    m_gameLine->setCollapsed(low && height < 330.f);
    for (const Way &w : m_ways) { w.pill->resize(0.f, low ? 42.f : 48.f); }
    m_panel->layout().setPadding(low ? 12.f : 16.f);
    m_main->layout().setPadding(Edge::Left, std::max(0.f, insets.left) + (low ? 14.f : std::max(28.f, width * 0.04f)));
    m_main->layout().setPadding(Edge::Top, std::max(0.f, insets.top));
    m_main->layout().setPadding(Edge::Bottom, std::max(0.f, insets.bottom));
    m_corner->layout().setPosition(Edge::Top, Length::points(std::max(0.f, insets.top) + 8.f));
    m_corner->layout().setPosition(Edge::Right, Length::points(std::max(0.f, insets.right) + 10.f));
    m_layer->setNeedsLayout();
}

void Title::update(const TitleState &state) {
    if (!m_open || !m_layer) { return; }
    const EdgeInsets insets = PandaUI::Window::main().getSafeAreaInsets();
    const float width = static_cast<float>(Bamboo::ApplicationAPI::getWidth());
    const float height = static_cast<float>(Bamboo::ApplicationAPI::getHeight());
    if (!(insets == m_safeArea) || width != m_width || height != m_height) {
        m_safeArea = insets;
        m_width = width;
        m_height = height;
        applyMetrics(width, height, insets);
    }
    if (state.island != m_islandShown) {
        m_islandShown = state.island;
        m_play.detail->setText(state.island);
    }
    const int nearby = static_cast<int>(state.islands.size());
    if (nearby != m_nearbyShown) {
        m_nearbyShown = nearby;
        m_friendsWay.detail->setText(nearby == 0 ? std::string() : std::to_string(nearby) + " nearby");
        m_friendsWay.detail->setTextColor(ACCENT);
    }
    if (static_cast<int>(state.animal) != m_animalShown) {
        m_animalShown = state.animal;
        for (size_t i = 0; i < m_animals.size(); i++) { m_animals[i]->setChosen(i == state.animal); }
        m_animalName->setText(Animals::name(state.animal));
        m_you.detail->setText(Animals::name(state.animal));
        if (state.animal < Animals::COUNT) { m_you.picture->setImage(m_icons->sign(FACES[state.animal], 34.f)); }
    }
    if (state.pack != m_packShown) {
        m_packShown = state.pack;
        for (size_t i = 0; i < m_packs.size(); i++) { m_packs[i]->setChosen(static_cast<int>(i) == state.pack); }
    }
    if (m_musicShown < 0 || state.music != m_musicOn) {
        m_musicShown = 1;
        m_musicOn = state.music;
        // Honey while it plays, pale when it is off.
        m_music->setChosen(state.music);
        m_music->setPale(!state.music);
    }
    if (state.notice != m_noticeShown) {
        m_noticeShown = state.notice;
        m_notice->setText(state.notice);
        m_notice->setCollapsed(state.notice.empty());
        m_layer->setNeedsLayout();
    }
    const std::string friends = friendsKey(state);
    if (friends != m_friendsShown) {
        m_friendsShown = friends;
        fillFriends(state);
    }
    // The page of the islands: drawn again when an island or a picture of one changed, when the
    // bin of one was tapped, when the screen is another.
    if (m_page == Page::Islands) {
        const float wide = islandWide();
        const std::string cards = std::to_string(state.islandCards) + (state.islandBuilt ? "t" : "-") + (state.visitors ? "g" : "-") + "|" +
                                  std::to_string(static_cast<int>(wide)) + "x" + std::to_string(static_cast<int>(islandsRoom())) + "|" + m_armed;
        if (cards != m_cardsShown) {
            m_cardsShown = cards;
            fillIslands(state, wide);
        }
    }
}

} // namespace nl
