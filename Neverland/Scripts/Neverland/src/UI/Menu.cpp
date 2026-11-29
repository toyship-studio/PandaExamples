#include "UI/Menu.hpp"

#include "Game/Avatars.hpp"
#include "Generated/Packs.hpp"
#include "UI/Style.hpp"
#include "World/Starters.hpp"

#include <Bamboo/ApplicationAPI.hpp>

#include <algorithm>
#include <cmath>

namespace nl {

using namespace PandaUI;
using namespace Style;

namespace {
    constexpr float FACE = 62.f; // the face of an animal: the place to touch
    constexpr int FACES_IN_ROW = 3;
    constexpr float SIGN = 46.f;
    // A card: what it takes of the screen at most, and the room it leaves around what is on it.
    constexpr float CARD_WIDE = 94.f, CARD_HIGH = 92.f;
    constexpr float CARD_PAD = 18.f, CARD_PAD_TOP = 10.f, CARD_GAP = 4.f;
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

    // The times of day: the sun where it stands, in the color of its sky.
    struct Hour {
        Icon::Id sign;
        Color tint;
    };
    const Hour HOURS[Menu::TIMES] = {
        {Icon::MORNING, Color(1.f, 0.80f, 0.62f, 1.f)},
        {Icon::DAY, Color(1.f, 0.88f, 0.42f, 1.f)},
        {Icon::EVENING, Color(1.f, 0.62f, 0.45f, 1.f)},
        {Icon::NIGHT, Color(0.72f, 0.80f, 1.f, 1.f)},
    };
    const Color MEADOW(0.66f, 0.89f, 0.55f, 1.f);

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

    std::shared_ptr<Label> heading(const std::string &text) {
        return label(text, 13.f, INK_SOFT, FontWeight::Bold);
    }

    std::shared_ptr<Label> lines(const std::string &text, float size, Color color, int count) {
        auto words = label(text, size, color);
        words->setNumberOfLines(count);
        return words;
    }

    // A row of a list on the card: a sign, words, and — where the row leads somewhere — an arrow.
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

    std::string islandsKey(const MenuState &state) {
        std::string key = state.guest ? "guest:" + state.hostName : "home";
        key += "|";
        for (const std::string &name : state.here) { key += name + ","; }
        key += "|";
        for (const Bamboo::Net::LocalService &s : state.islands) { key += s.id + ":" + s.name + ","; }
        return key;
    }
} // namespace

const char *Menu::timeName(int index) {
    static const char *names[TIMES] = {"Morning", "Day", "Evening", "Night"};
    return index >= 0 && index < TIMES ? names[index] : "";
}

std::shared_ptr<View> Menu::card() {
    // A card is wide and low: two columns side by side fit a phone held sideways.
    auto card = std::make_shared<Surface>(22.f);
    card->layout().setWidth(Length::points(640.f));
    card->layout().setMaxWidth(Length::percent(CARD_WIDE));
    card->layout().setMaxHeight(Length::percent(CARD_HIGH));
    card->layout().setFlexDirection(FlexDirection::Column);
    card->layout().setPadding(CARD_PAD);
    card->layout().setPadding(Edge::Top, CARD_PAD_TOP);
    card->layout().setGap(CARD_GAP);
    return card;
}

std::shared_ptr<Panel> Menu::top(const std::string &title, bool leadsBack, std::vector<std::shared_ptr<View>> extra) {
    auto top = stack(FlexDirection::Row, 2.f);
    top->layout().setAlignItems(Align::Center);
    if (leadsBack) {
        auto back = std::make_shared<Sign>(m_icons->sign(Icon::BACK, 20.f), SIGN, 20.f, [this] { showPage(Page::Main); });
        back->setGround(Ground::Card);
        back->setTint(INK_SOFT);
        back->setAccessibilityId("back");
        back->layout().setMargin(Edge::Left, -12.f);
        top->addSubview(back);
    }
    auto name = label(title, 22.f, INK, FontWeight::Bold);
    name->layout().setFlexGrow(1.f);
    top->addSubview(name);
    for (auto &view : extra) { top->addSubview(view); }
    auto close = std::make_shared<Sign>(m_icons->sign(Icon::CLOSE, 20.f), SIGN, 20.f, [this] { show(false); });
    close->setGround(Ground::Card);
    close->setTint(INK_SOFT);
    close->setAccessibilityId("closeMenu");
    close->layout().setMargin(Edge::Left, 10.f);
    close->layout().setMargin(Edge::Right, -10.f);
    top->addSubview(close);
    return top;
}

void Menu::initialize(View &screen, IconRenderer &icons, MenuActions actions, std::vector<PandaUI::TextureHandle> looks) {
    m_icons = &icons;
    m_actions = std::move(actions);
    m_looks = std::move(looks);
    m_veil = std::make_shared<Veil>(VEIL, [this] { show(false); });
    m_veil->layout().setJustifyContent(Justify::Center);
    m_veil->layout().setAlignItems(Align::Center);
    m_veil->setAccessibilityId("menuView");
    buildMain();
    buildIslands();
    buildCredits();
    showPage(Page::Main);
    m_veil->setHidden(true);
    screen.addSubview(m_veil);
}

void Menu::buildMain() {
    auto card = this->card();
    // On top: the name of the game, and to the right the credits, the music, the photo and the way out.
    auto credits = std::make_shared<Sign>(m_icons->sign(Icon::INFO, 26.f), SIGN, 26.f, [this] { showPage(Page::Credits); });
    credits->setGround(Ground::Card);
    credits->setAccessibilityId("credits");
    m_music = std::make_shared<Sign>(m_icons->sign(Icon::MUSIC, 28.f), SIGN, 28.f, [this] {
        if (m_actions.setMusic) { m_actions.setMusic(!m_musicOn); }
    });
    m_music->setGround(Ground::Card);
    m_music->setAccessibilityId("music");
    auto photo = std::make_shared<Sign>(m_icons->sign(Icon::PHOTO, 28.f), SIGN, 28.f, [this] {
        show(false);
        if (m_actions.photo) { m_actions.photo(); }
    });
    photo->setGround(Ground::Card);
    photo->setAccessibilityId("photo");
    card->addSubview(top("Neverland", false, {credits, m_music, photo}));

    auto columns = stack(FlexDirection::Row, 24.f);
    auto left = stack(FlexDirection::Column, 8.f);
    left->layout().setFlexGrow(1.f);
    left->layout().setFlexBasis(0.f);
    auto right = stack(FlexDirection::Column, 8.f);
    right->layout().setFlexGrow(1.f);
    right->layout().setFlexBasis(0.f);
    columns->addSubview(left);
    columns->addSubview(right);
    card->addSubview(columns);

    // Left: who you are — a face among six.
    auto you = stack(FlexDirection::Row, 5.f);
    you->addSubview(heading("You are"));
    m_name = label("", 13.f, ACCENT, FontWeight::Bold);
    you->addSubview(m_name);
    left->addSubview(you);
    auto animals = stack(FlexDirection::Row, 3.f);
    animals->layout().setFlexWrap(Wrap::Wrap);
    animals->layout().setWidth(Length::points(FACES_IN_ROW * FACE + (FACES_IN_ROW - 1) * 3.f));
    animals->layout().setMargin(Edge::Left, -5.f);
    for (int i = 0; i < Animals::COUNT; i++) {
        auto pill = std::make_shared<Pill>(FACE, FACE, [this, i] {
            if (m_actions.chooseAnimal) { m_actions.chooseAnimal(static_cast<uint8_t>(i)); }
        });
        pill->setBare(true);
        pill->setGround(Ground::Card);
        pill->setAccessibilityId(std::string("animal.") + Animals::name(static_cast<uint8_t>(i)));
        pill->addSubview(picture(m_icons->sign(FACES[i], FACE - 10.f), FACE - 10.f));
        animals->addSubview(pill);
        m_animals.push_back(pill);
    }
    left->addSubview(animals);

    // Under it: how the blocks look — a brick of every look, with its name.
    if (m_looks.size() > 1) {
        auto blocks = heading("Blocks");
        blocks->layout().setMargin(Edge::Top, 8.f);
        left->addSubview(blocks);
        auto looks = stack(FlexDirection::Row, 6.f);
        looks->layout().setFlexWrap(Wrap::Wrap);
        looks->layout().setMargin(Edge::Left, -5.f);
        for (size_t i = 0; i < m_looks.size() && i < static_cast<size_t>(Packs::COUNT); i++) {
            auto pill = std::make_shared<Pill>(0.f, 46.f, [this, i] {
                if (m_actions.choosePack) { m_actions.choosePack(static_cast<int>(i)); }
            });
            pill->setBare(true);
            pill->setGround(Ground::Card);
            pill->setAccessibilityId(std::string("pack.") + Packs::NAMES[i]);
            pill->layout().setFlexDirection(FlexDirection::Row);
            pill->layout().setGap(6.f);
            pill->layout().setPadding(Edge::Horizontal, 8.f);
            pill->addSubview(picture(m_looks[i], 36.f));
            pill->addSubview(label(Packs::NAMES[i], 14.f, INK));
            looks->addSubview(pill);
            m_packs.push_back(pill);
        }
        left->addSubview(looks);
    }

    // Right: the islands and the time of day.
    right->addSubview(heading("Islands"));
    m_where = label("", 15.f, INK);
    m_where->setNumberOfLines(2);
    right->addSubview(m_where);
    m_islands = stack(FlexDirection::Column, 6.f);
    m_islands->setAccessibilityId("islands");
    right->addSubview(m_islands);
    right->addSubview(heading("Time of day"));
    auto times = stack(FlexDirection::Row, 6.f);
    times->layout().setMargin(Edge::Left, -7.f);
    for (int i = 0; i < TIMES; i++) {
        auto sign = std::make_shared<Sign>(m_icons->sign(HOURS[i].sign, 32.f), SIGN, 32.f, [this, i] {
            if (m_actions.chooseTime) { m_actions.chooseTime(i); }
        });
        sign->setGround(Ground::Card);
        sign->setTint(INK_SOFT);
        sign->setChosenTint(HOURS[i].tint);
        sign->setAccessibilityId(std::string("time.") + timeName(i));
        times->addSubview(sign);
        m_times.push_back(sign);
    }
    right->addSubview(times);

    m_main = card;
    m_veil->addSubview(m_main);
}

void Menu::buildIslands() {
    // The islands of this device and what a new one begins with: pictures with names, in two
    // groups one over the other. The card is as high as they are; more than fit are scrolled to.
    auto card = this->card();
    card->layout().setWidth(Length::points(ISLANDS_WIDE));
    // Beside the name of the page: what becomes of the island that is left.
    m_islandsNote = lines("", 12.f, INK_SOFT, 2);
    m_islandsNote->setTextAlignment(TextAlignment::Right);
    m_islandsNote->layout().setFlexShrink(1.f);
    card->addSubview(top("Your islands", true, {m_islandsNote}));
    m_islandsScroll = std::make_shared<ScrollView>();
    m_islandsScroll->setBackgroundColor(CLEAR);
    auto list = stack(FlexDirection::Column, ISLAND_GAP);
    list->layout().setWidth(Length::percent(100.f));
    m_yours = stack(FlexDirection::Row, ISLAND_GAP);
    m_yours->layout().setFlexWrap(Wrap::Wrap);
    m_yours->setAccessibilityId("yourIslands");
    list->addSubview(m_yours);
    auto fresh = heading("A new island");
    fresh->layout().setMargin(Edge::Top, 8.f);
    list->addSubview(fresh);
    m_starters = stack(FlexDirection::Row, ISLAND_GAP);
    m_starters->layout().setFlexWrap(Wrap::Wrap);
    m_starters->setAccessibilityId("starters");
    list->addSubview(m_starters);
    m_islandsScroll->getContentView()->addSubview(list);
    m_islandsScroll->setAutomaticallyAdjustsContentSize(true);
    card->addSubview(m_islandsScroll);
    m_islandsPage = card;
    m_veil->addSubview(m_islandsPage);
}

float Menu::islandsRoom() {
    // What the list of the islands has of the height of the screen: the card without its rim
    // and its top.
    return static_cast<float>(Bamboo::ApplicationAPI::getHeight()) * CARD_HIGH / 100.f - CARD_PAD_TOP - CARD_PAD - SIGN - CARD_GAP;
}

float Menu::islandWide() {
    // Four cards stand in a row, and two rows — the islands of this device, what a new one begins
    // with — show at once with the heading between them: on a phone held sideways too.
    const float across = std::min(ISLANDS_WIDE, static_cast<float>(Bamboo::ApplicationAPI::getWidth()) * CARD_WIDE / 100.f) - 2.f * CARD_PAD;
    const float byWidth = std::floor((across - 2.f - static_cast<float>(ISLANDS_IN_ROW - 1) * ISLAND_GAP) / static_cast<float>(ISLANDS_IN_ROW));
    const float high = (islandsRoom() - NEW_HEADING) * 0.5f;
    const float byHeight = (high - ISLAND_UNDER) * static_cast<float>(IconRenderer::SCENE_WIDTH) / static_cast<float>(IconRenderer::SCENE_HEIGHT) + 2.f * ISLAND_RIM;
    return std::floor(std::clamp(std::min(byWidth, byHeight), ISLAND_LEAST, ISLAND_MOST));
}

float Menu::islandHigh(float wide) {
    return std::round((wide - 2.f * ISLAND_RIM) * static_cast<float>(IconRenderer::SCENE_HEIGHT) / static_cast<float>(IconRenderer::SCENE_WIDTH)) + ISLAND_UNDER;
}

std::shared_ptr<View> Menu::islandCard(const IslandCard &card, bool bin, float wide) {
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
        if (chosen.current) { return; }
        show(false);
        if (chosen.starter >= 0) {
            if (m_actions.newIsland) { m_actions.newIsland(chosen.starter); }
        } else if (m_actions.openIsland) {
            m_actions.openIsland(chosen.file);
        }
    });
    pill->setBare(true);
    pill->setGround(Ground::Card);
    pill->setChosen(card.current);
    pill->setAccessibilityId((card.starter >= 0 ? "starter." : card.current ? "island.home." : "island.") + card.name);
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
        sign->setAccessibilityId((armed ? "island.yes." : "island.bin.") + card.name);
        absolute(*sign, wide - ISLAND_BIN, 0.f, ISLAND_BIN, ISLAND_BIN);
        box->addSubview(sign);
    }
    return box;
}

void Menu::fillIslands(const MenuState &state, float wide) {
    m_yours->removeAllSubviews();
    for (const IslandCard &card : state.yours) { m_yours->addSubview(islandCard(card, !card.current, wide)); }
    m_starters->removeAllSubviews();
    for (const IslandCard &card : state.starters) { m_starters->addSubview(islandCard(card, false, wide)); }
    // What becomes of the island there is now, and of who visits it.
    std::string note = state.islandBuilt ? "The island you leave is kept." : "Nothing is built here yet: this island is not kept.";
    if (!state.here.empty()) { note += " Visitors go home."; }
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

void Menu::buildCredits() {
    auto card = this->card();
    card->addSubview(top("Credits", true));
    auto text = stack(FlexDirection::Column, 10.f);
    text->setAccessibilityId("creditsText");
    text->addSubview(heading("Music"));
    for (const char *credit : MUSIC_CREDITS) { text->addSubview(lines(credit, 14.f, INK, 3)); }
    text->addSubview(lines(LICENSE_NOTE, 12.5f, INK_SOFT, 4));
    card->addSubview(text);
    m_credits = card;
    m_veil->addSubview(m_credits);
}

void Menu::showPage(Page page) {
    // A page out of sight takes no room: the one shown stands in the middle.
    m_main->setCollapsed(page != Page::Main);
    m_islandsPage->setCollapsed(page != Page::Islands);
    m_credits->setCollapsed(page != Page::Credits);
    m_armed.clear();
    m_cardsShown = "-";
    m_veil->setNeedsLayout();
}

void Menu::shutdown() {
    m_veil.reset();
    m_main.reset();
    m_islandsPage.reset();
    m_credits.reset();
    m_islandsNote.reset();
    m_islandsScroll.reset();
    m_yours.reset();
    m_starters.reset();
    m_animals.clear();
    m_times.clear();
    m_music.reset();
    m_name.reset();
    m_islands.reset();
    m_where.reset();
}

void Menu::show(bool shown) {
    m_open = shown;
    if (!m_veil) { return; }
    m_veil->setHidden(!shown);
    if (shown) { showPage(Page::Main); }
    m_islandsShown = "-";
}

void Menu::rebuildIslands(const MenuState &state) {
    m_islands->removeAllSubviews();
    if (state.guest) {
        m_where->setText("On " + state.hostName + "'s island");
        auto home = row(*m_icons, Icon::HOME, INK, "Go home", true, [this] {
            if (m_actions.goHome) { m_actions.goHome(); }
            show(false);
        });
        home->setAccessibilityId("goHome");
        m_islands->addSubview(home);
        return;
    }
    std::string where = "On your island";
    if (!state.here.empty()) {
        where += " with ";
        for (size_t i = 0; i < state.here.size(); i++) { where += (i ? ", " : "") + state.here[i]; }
    }
    m_where->setText(where);
    if (state.islands.empty()) {
        m_islands->addSubview(label("No other islands nearby yet", 14.f, INK_SOFT));
        // What keeps two phones from seeing each other, most of the time.
        auto hint = label("Same Wi-Fi? Local Network allowed in Settings?", 12.f, INK_SOFT);
        hint->setNumberOfLines(2);
        m_islands->addSubview(hint);
    }
    for (const Bamboo::Net::LocalService &island : state.islands) {
        auto visit = row(*m_icons, Icon::ISLAND, MEADOW, island.name, true, [this, island] {
            if (m_actions.visit) { m_actions.visit(island); }
            show(false);
        });
        visit->setAccessibilityId("visit." + island.name);
        m_islands->addSubview(visit);
    }
    // At home: the islands of this device, and the way to a new one.
    auto yours = row(*m_icons, Icon::SPROUT, MEADOW, "Your islands", true, [this] {
        if (m_actions.listIslands) { m_actions.listIslands(); }
        showPage(Page::Islands);
    });
    yours->setAccessibilityId("yourIslands");
    m_islands->addSubview(yours);
}

void Menu::update(const MenuState &state) {
    if (!m_open || !m_veil) { return; }
    if (state.animal != m_animalShown) {
        m_animalShown = state.animal;
        for (size_t i = 0; i < m_animals.size(); i++) { m_animals[i]->setChosen(i == state.animal); }
        m_name->setText(Animals::name(state.animal));
    }
    if (state.pack != m_packShown) {
        m_packShown = state.pack;
        for (size_t i = 0; i < m_packs.size(); i++) { m_packs[i]->setChosen(static_cast<int>(i) == state.pack); }
    }
    if (state.timeChoice != m_timeShown) {
        m_timeShown = state.timeChoice;
        for (size_t i = 0; i < m_times.size(); i++) { m_times[i]->setChosen(static_cast<int>(i) == state.timeChoice); }
    }
    if (!m_musicShown || state.music != m_musicOn) {
        m_musicShown = true;
        m_musicOn = state.music;
        // Honey while it plays, pale when it is off.
        m_music->setChosen(state.music);
        m_music->setPale(!state.music);
    }
    // A guest does not set the time: it is the host's sky.
    if (static_cast<int>(state.guest) != m_guestShown) {
        m_guestShown = static_cast<int>(state.guest);
        for (auto &sign : m_times) { sign->setPale(state.guest); }
    }
    const std::string key = islandsKey(state);
    if (key != m_islandsShown) {
        m_islandsShown = key;
        rebuildIslands(state);
        m_veil->setNeedsLayout();
    }
    // The page of the islands: drawn again when an island or a picture of one changed, when the
    // bin of one was tapped, when the screen is another.
    const float wide = islandWide();
    std::string cards = std::to_string(state.islandCards) + (state.islandBuilt ? "t" : "-") + (state.here.empty() ? "-" : "g") +
                        "|" + std::to_string(static_cast<int>(wide)) + "x" +
                        std::to_string(static_cast<int>(islandsRoom())) + "|" + m_armed;
    if (cards != m_cardsShown) {
        m_cardsShown = cards;
        fillIslands(state, wide);
    }
}

} // namespace nl
