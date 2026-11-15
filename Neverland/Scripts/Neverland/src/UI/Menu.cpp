#include "UI/Menu.hpp"

#include "UI/Cards.hpp"
#include "UI/Style.hpp"

namespace nl {

using namespace PandaUI;
using namespace Style;

namespace {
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

    std::string placeKey(const MenuState &state) {
        std::string key = state.guest ? "guest:" + state.hostName : "home:" + state.island;
        key += "|";
        for (const std::string &name : state.here) { key += name + ","; }
        return key;
    }
} // namespace

const char *Menu::timeName(int index) {
    static const char *names[TIMES] = {"Morning", "Day", "Evening", "Night"};
    return index >= 0 && index < TIMES ? names[index] : "";
}

void Menu::initialize(View &screen, IconRenderer &icons, MenuActions actions) {
    m_icons = &icons;
    m_actions = std::move(actions);
    m_veil = std::make_shared<Veil>(VEIL, [this] { show(false); });
    m_veil->layout().setJustifyContent(Justify::Center);
    m_veil->layout().setAlignItems(Align::Center);
    m_veil->setAccessibilityIdentifier("menuView");
    build();
    m_veil->setHidden(true);
    screen.addSubview(m_veil);
}

void Menu::build() {
    auto card = Cards::card(400.f);
    // On top: the name of the island, and to the right the music, the photo and the way out.
    m_music = std::make_shared<Sign>(m_icons->sign(Icon::MUSIC, 28.f), Cards::SIGN, 28.f, [this] {
        if (m_actions.setMusic) { m_actions.setMusic(!m_musicOn); }
    });
    m_music->setGround(Ground::Card);
    m_music->setAccessibilityIdentifier("music");
    auto photo = std::make_shared<Sign>(m_icons->sign(Icon::PHOTO, 28.f), Cards::SIGN, 28.f, [this] {
        show(false);
        if (m_actions.photo) { m_actions.photo(); }
    });
    photo->setGround(Ground::Card);
    photo->setAccessibilityIdentifier("photo");
    m_name = Cards::name("");
    card->addSubview(Cards::top(*m_icons, m_name, nullptr, [this] { show(false); }, {m_music, photo}));

    auto column = stack(FlexDirection::Column, 8.f);
    m_where = Cards::lines("", 15.f, INK, 2);
    column->addSubview(m_where);
    column->addSubview(Cards::heading("Time of day"));
    auto times = stack(FlexDirection::Row, 6.f);
    times->layout().setMargin(Edge::Left, -7.f);
    for (int i = 0; i < TIMES; i++) {
        auto sign = std::make_shared<Sign>(m_icons->sign(HOURS[i].sign, 32.f), Cards::SIGN, 32.f, [this, i] {
            if (m_actions.chooseTime) { m_actions.chooseTime(i); }
        });
        sign->setGround(Ground::Card);
        sign->setTint(INK_SOFT);
        sign->setChosenTint(HOURS[i].tint);
        sign->setAccessibilityIdentifier(std::string("time.") + timeName(i));
        times->addSubview(sign);
        m_times.push_back(sign);
    }
    column->addSubview(times);
    // The ways out of here: home from the island of another, and to the first screen.
    m_ways = stack(FlexDirection::Column, 6.f);
    m_ways->layout().setMargin(Edge::Top, 4.f);
    column->addSubview(m_ways);
    card->addSubview(column);
    m_veil->addSubview(card);
}

void Menu::fillWays(const MenuState &state) {
    m_ways->removeAllSubviews();
    if (state.guest) {
        auto home = Cards::row(*m_icons, Icon::HOME, INK, "Go home", true, [this] {
            show(false);
            if (m_actions.goHome) { m_actions.goHome(); }
        });
        home->setAccessibilityIdentifier("goHome");
        m_ways->addSubview(home);
    }
    auto leave = Cards::row(*m_icons, Icon::LEAVE, INK, "Main menu", true, [this] {
        show(false);
        if (m_actions.toTitle) { m_actions.toTitle(); }
    });
    leave->setAccessibilityIdentifier("toTitle");
    m_ways->addSubview(leave);
}

void Menu::shutdown() {
    m_veil.reset();
    m_name.reset();
    m_where.reset();
    m_times.clear();
    m_music.reset();
    m_ways.reset();
}

void Menu::show(bool shown) {
    m_open = shown;
    if (!m_veil) { return; }
    m_veil->setHidden(!shown);
    m_placeShown = "-";
}

void Menu::update(const MenuState &state) {
    if (!m_open || !m_veil) { return; }
    const std::string place = placeKey(state);
    if (place != m_placeShown) {
        m_placeShown = place;
        m_name->setText(state.guest ? state.hostName + "'s island" : state.island);
        std::string where = state.guest ? "You are a guest here" : "Your island";
        if (!state.here.empty()) {
            where += state.guest ? ", with " : " · with ";
            for (size_t i = 0; i < state.here.size(); i++) { where += (i ? ", " : "") + state.here[i]; }
        }
        m_where->setText(where);
        fillWays(state);
        m_veil->setNeedsLayout();
    }
    if (state.timeChoice != m_timeShown) {
        m_timeShown = state.timeChoice;
        for (size_t i = 0; i < m_times.size(); i++) { m_times[i]->setChosen(static_cast<int>(i) == state.timeChoice); }
    }
    if (m_musicShown < 0 || state.music != m_musicOn) {
        m_musicShown = 1;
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
}

} // namespace nl
