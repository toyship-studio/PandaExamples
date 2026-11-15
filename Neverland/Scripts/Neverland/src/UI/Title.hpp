#pragma once

#include "UI/IconRenderer.hpp"

#include <Bamboo/Net.hpp>

#include <PandaUI/PandaUI.hpp>

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace nl {

class Pill;
class Sign;

// An island on the page of the islands: one of this device, or what a new one begins with.
struct IslandCard {
    std::string file; // a kept island: its file; empty — the island at home, a starter
    std::string name;
    PandaUI::TextureHandle picture; // not there — it is being drawn
    bool current = false;           // the island at home now
    int starter = -1;               // what a new island begins with (a Starter)
};

// What the first screen shows: who this player is, the island at home, the islands around.
struct TitleState {
    std::string island; // the name of the island at home
    uint8_t animal = 0;
    int pack = 0; // the look of the blocks that is chosen (Generated/Packs.hpp)
    bool music = true;
    std::vector<Bamboo::Net::LocalService> islands; // of the local network, to visit
    std::string notice;                             // what just happened — a way that failed —, empty — nothing
    // The islands of this device — the one at home first — and what a new one begins with; both
    // are as they were when the count below changed last.
    std::vector<IslandCard> yours, starters;
    uint32_t islandCards = 0;
    bool islandBuilt = false; // somebody built on the island at home: it is kept when it is left
    bool visitors = false;    // somebody is on the island at home
};

struct TitleActions {
    std::function<void()> play;                                  // onto the island at home
    std::function<void(int)> newIsland;                          // a Starter: what the new island begins with
    std::function<void(const std::string &)> openIsland;         // a kept island, by its file, comes back
    std::function<void(const std::string &)> dropIsland;         // a kept island is given up
    std::function<void()> listIslands;                           // the page of the islands is opened: what it shows is looked up
    std::function<void(const Bamboo::Net::LocalService &)> visit; // the island of a friend
    std::function<void(uint8_t)> chooseAnimal;
    std::function<void(int)> choosePack; // a look of the blocks, by its number
    std::function<void(bool)> setMusic;
};

// The first screen of the game, and the one the menu of an island leads back to: everything that
// is chosen before one stands on an island. The island at home is seen behind it, from the air.
//
// On the left the name of the game and the ways into it — onto the island at home, to the
// islands of this device and what a new one begins with, to the islands of the friends around,
// to who the player is —; in the upper right corner the music and the credits. A way with more
// to choose opens a card in the middle of the screen that leads back: the islands — each with
// its picture and its name; a tap goes there, and the island that is left is kept; a kept island
// is given up by its bin, and a second tap that says yes —, the friends — the islands of the
// local network —, the player — an animal among six, and the look of the blocks —, the credits.
//
// A mode of the game that is not the building of an island — a journey through worlds — gets a
// way of its own here, next to "Play".
class Title final {
public:
    // `looks` — a picture of every look of the blocks, in their order; with one look (or none)
    // there is nothing to choose and the page of the player does not offer it.
    void initialize(PandaUI::View &screen, IconRenderer &icons, TitleActions actions, std::vector<PandaUI::TextureHandle> looks = {});
    void shutdown();
    void show(bool shown);
    bool isOpen() const {
        return m_open;
    }
    // A card that is open leads back to the first page. False — none was open.
    bool back();
    void update(const TitleState &state);

private:
    enum class Page { Main, Islands, Friends, You, Credits };
    void buildMain();
    void buildIslands();
    void buildFriends();
    void buildYou();
    void buildCredits();
    void showPage(Page page);
    void fillIslands(const TitleState &state, float wide);
    void fillFriends(const TitleState &state);
    // A card of an island, `wide` points across: its picture over its name; `bin` — it can be
    // given up.
    std::shared_ptr<PandaUI::View> islandCard(const IslandCard &card, bool bin, float wide);
    // How wide a card of an island is on this screen, how high one of that width is, and the
    // height the list of the islands has.
    static float islandWide();
    static float islandHigh(float wide);
    static float islandsRoom();
    // The sizes that follow the screen: a phone held sideways is low.
    void applyMetrics(float width, float height, const PandaUI::EdgeInsets &insets);

    // A way of the first page: a sign or a picture, its name, and what it leads to in a word.
    struct Way {
        std::shared_ptr<Pill> pill;
        std::shared_ptr<PandaUI::ImageView> picture;
        std::shared_ptr<PandaUI::Label> name, detail;
    };
    Way way(PandaUI::TextureHandle sign, PandaUI::Color tint, const std::string &name, const std::string &id, std::function<void()> onTap);

    IconRenderer *m_icons = nullptr;
    TitleActions m_actions;
    bool m_open = false;
    Page m_page = Page::Main;
    std::shared_ptr<PandaUI::View> m_layer; // the whole screen
    // The first page.
    std::shared_ptr<PandaUI::View> m_main, m_corner;
    std::shared_ptr<PandaUI::View> m_panel;
    std::shared_ptr<PandaUI::Label> m_gameName, m_gameLine, m_notice;
    std::vector<Way> m_ways;
    Way m_play, m_yoursWay, m_friendsWay, m_you;
    std::shared_ptr<Sign> m_music;
    // The cards.
    std::shared_ptr<PandaUI::View> m_veil;
    std::shared_ptr<PandaUI::View> m_islandsPage, m_friendsPage, m_youPage, m_credits;
    std::shared_ptr<PandaUI::Label> m_islandsNote;
    std::shared_ptr<PandaUI::ScrollView> m_islandsScroll;
    std::shared_ptr<PandaUI::Panel> m_yours, m_starters;
    std::shared_ptr<PandaUI::Panel> m_friends;
    std::vector<std::shared_ptr<Pill>> m_animals;
    std::shared_ptr<PandaUI::Label> m_animalName;
    std::vector<PandaUI::TextureHandle> m_looks;
    std::vector<std::shared_ptr<Pill>> m_packs;
    // What is shown now: the pieces are set again only when what they show changed.
    std::string m_cardsShown = "-";
    std::string m_armed; // the kept island whose bin was tapped: one more tap gives it up
    std::string m_friendsShown = "-";
    std::string m_islandShown = "-", m_noticeShown = "-";
    int m_nearbyShown = -1;
    int m_packShown = -1;
    int m_animalShown = -1;
    int m_musicShown = -1;
    bool m_musicOn = true;
    PandaUI::EdgeInsets m_safeArea{-1.f, -1.f, -1.f, -1.f};
    float m_width = -1.f, m_height = -1.f;
};

} // namespace nl
