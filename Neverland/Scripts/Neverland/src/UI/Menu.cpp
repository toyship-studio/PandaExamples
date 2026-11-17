#include "UI/Menu.hpp"

#include "Game/Avatars.hpp"
#include "UI/Style.hpp"
#include "World/Starters.hpp"

namespace nl {

using namespace PandaUI;
using namespace Style;

namespace {
    constexpr float FACE = 62.f; // the face of an animal: the place to touch
    constexpr int FACES_IN_ROW = 3;
    constexpr float SIGN = 46.f;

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
    card->layout().setMaxWidth(Length::percent(94.f));
    card->layout().setMaxHeight(Length::percent(92.f));
    card->layout().setFlexDirection(FlexDirection::Column);
    card->layout().setPadding(18.f);
    card->layout().setPadding(Edge::Top, 10.f);
    card->layout().setGap(4.f);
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

void Menu::initialize(View &screen, IconRenderer &icons, MenuActions actions) {
    m_icons = &icons;
    m_actions = std::move(actions);
    m_veil = std::make_shared<Veil>(VEIL, [this] { show(false); });
    m_veil->layout().setJustifyContent(Justify::Center);
    m_veil->layout().setAlignItems(Align::Center);
    m_veil->setAccessibilityId("menuView");
    buildMain();
    buildFresh();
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

void Menu::buildFresh() {
    // A new island: what it begins with. The island there is now is put away — one tap is not
    // the loss of a house — and the way back to it is the last row.
    auto card = this->card();
    card->layout().setWidth(Length::points(460.f));
    card->addSubview(top("A new island", true));
    m_freshNote = lines("", 14.f, INK_SOFT, 3);
    m_freshNote->layout().setMargin(Edge::Bottom, 6.f);
    card->addSubview(m_freshNote);
    auto list = stack(FlexDirection::Column, 6.f);
    list->setAccessibilityId("starters");
    const auto begin = [this](Starter starter) {
        return [this, starter] {
            show(false);
            if (m_actions.newIsland) { m_actions.newIsland(static_cast<int>(starter)); }
        };
    };
    auto empty = row(*m_icons, Icon::MEADOW, MEADOW, "An empty island", true, begin(Starter::Empty));
    empty->setAccessibilityId("starter.empty");
    list->addSubview(empty);
    auto cottage = row(*m_icons, Icon::HOME, Color(0.98f, 0.80f, 0.62f, 1.f), "An island with a little house", true, begin(Starter::Cottage));
    cottage->setAccessibilityId("starter.cottage");
    list->addSubview(cottage);
    // An island of the first, narrower shape whose house stands on its meadow: the same house on
    // the wider island of today.
    auto wider = row(*m_icons, Icon::ISLAND, MEADOW, "This island, wider", true, [this] {
        show(false);
        if (m_actions.widenIsland) { m_actions.widenIsland(); }
    });
    wider->setAccessibilityId("island.wider");
    m_widerRow = wider;
    list->addSubview(wider);
    auto before = row(*m_icons, Icon::UNDO, INK, "Back to the island before", true, [this] {
        show(false);
        if (m_actions.islandBefore) { m_actions.islandBefore(); }
    });
    before->setAccessibilityId("islandBefore");
    m_beforeRow = before;
    list->addSubview(before);
    card->addSubview(list);
    m_fresh = card;
    m_veil->addSubview(m_fresh);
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
    m_fresh->setCollapsed(page != Page::Fresh);
    m_credits->setCollapsed(page != Page::Credits);
    m_veil->setNeedsLayout();
}

void Menu::shutdown() {
    m_veil.reset();
    m_main.reset();
    m_fresh.reset();
    m_credits.reset();
    m_beforeRow.reset();
    m_freshNote.reset();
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
    // At home an island can be begun anew.
    auto fresh = row(*m_icons, Icon::SPROUT, MEADOW, "A new island", true, [this] { showPage(Page::Fresh); });
    fresh->setAccessibilityId("newIsland");
    m_islands->addSubview(fresh);
}

void Menu::update(const MenuState &state) {
    if (!m_open || !m_veil) { return; }
    if (state.animal != m_animalShown) {
        m_animalShown = state.animal;
        for (size_t i = 0; i < m_animals.size(); i++) { m_animals[i]->setChosen(i == state.animal); }
        m_name->setText(Animals::name(state.animal));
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
    // The page of a new island: what becomes of the island there is, and of who visits it.
    const std::string fresh = std::string(state.islandBefore ? "b" : "-") + (state.islandBuilt ? "t" : "-") +
                              (state.here.empty() ? "-" : "g") + (state.islandWidens ? "w" : "-");
    if (fresh != m_freshShown) {
        m_freshShown = fresh;
        // One island is kept besides the one played on, and only an island somebody built on.
        std::string note;
        if (state.islandBuilt) {
            note = "The island you have now is put away: you can come back to it.";
            if (state.islandBefore) { note += " The one put away before it is gone then."; }
        } else {
            note = "Nothing is built on this island yet, so it is not kept.";
        }
        if (!state.here.empty()) { note += "\nWho is visiting goes home."; }
        m_freshNote->setText(note);
        m_beforeRow->setCollapsed(!state.islandBefore);
        m_widerRow->setCollapsed(!state.islandWidens);
        m_veil->setNeedsLayout();
    }
}

} // namespace nl
