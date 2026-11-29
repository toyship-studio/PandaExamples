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

// An island on the screen of the islands: one of this device, or what a new one begins with.
struct IslandCard {
    std::string file; // a kept island: its file; empty — the island at home, a starter
    std::string name;
    PandaUI::TextureHandle picture; // not there — it is being drawn
    bool current = false;           // the island at home now
    int starter = -1;               // what a new island begins with (a Starter)
};

// What the menu shows: who this player is, where it is, and the islands around.
struct MenuState {
    uint8_t animal = 0;
    bool guest = false;            // on the island of another
    std::string hostName;          // whose island it is, when a guest
    std::vector<std::string> here; // the names of the others on this island
    std::vector<Bamboo::Net::LocalService> islands;
    int timeChoice = -1; // the time of day chosen last (Times), −1 — none
    bool music = true;
    int pack = 0; // the look of the blocks that is chosen (Generated/Packs.hpp)
    // The islands of this device — the one at home first — and what a new one begins with; both
    // are as they were when the count below changed last.
    std::vector<IslandCard> yours, starters;
    uint32_t islandCards = 0;
    bool islandBuilt = false; // somebody built on the island at home: it is kept when it is left
};

struct MenuActions {
    std::function<void(uint8_t)> chooseAnimal;
    std::function<void(const Bamboo::Net::LocalService &)> visit;
    std::function<void()> goHome;
    std::function<void(int)> chooseTime; // an index of Times
    std::function<void(bool)> setMusic;
    std::function<void(int)> choosePack; // a look of the blocks, by its number
    std::function<void()> photo; // the buttons hide for a picture
    std::function<void()> listIslands;  // the screen of the islands is opened: what it shows is looked up
    std::function<void(int)> newIsland; // a Starter: what the new island begins with
    std::function<void(const std::string &)> openIsland; // a kept island, by its file, comes back
    std::function<void(const std::string &)> dropIsland; // a kept island is given up
};

// The card of the menu over the game: on top the credits, the music and the photo; the animal of
// the player — six faces —, the look of the blocks — a brick of each look with its name —, the
// islands of the local network to visit, the way home and the way to the islands of this device,
// the time of day — the sun where it stands. A tap outside the card closes it.
//
// Two more pages open from it and lead back. The islands: those of this device, each with its
// picture and its name — a tap goes there, and the island that is left is kept —, and under them
// what a new island can begin with. A kept island is given up by its bin, and a second tap that
// says yes. The credits: whose music plays and under what license.
class Menu final {
public:
    static constexpr int TIMES = 4;
    static const char *timeName(int index);

    // `looks` — a picture of every look of the blocks, in their order; with one look (or none)
    // there is nothing to choose and the card does not offer it.
    void initialize(PandaUI::View &screen, IconRenderer &icons, MenuActions actions, std::vector<PandaUI::TextureHandle> looks = {});
    void shutdown();
    void show(bool shown);
    bool isOpen() const {
        return m_open;
    }
    void update(const MenuState &state);

private:
    enum class Page { Main, Islands, Credits };
    void buildMain();
    void buildIslands();
    void buildCredits();
    void fillIslands(const MenuState &state, float wide);
    // A card of an island, `wide` points across: its picture over its name; `bin` — it can be
    // given up.
    std::shared_ptr<PandaUI::View> islandCard(const IslandCard &card, bool bin, float wide);
    // How wide a card of an island is on this screen, how high one of that width is, and the
    // height the list of the islands has.
    static float islandWide();
    static float islandHigh(float wide);
    static float islandsRoom();
    void showPage(Page page);
    void rebuildIslands(const MenuState &state);
    // The top of a page: the way back (but for the first page), its name, the way out; what the
    // page adds stands before the way out.
    std::shared_ptr<PandaUI::Panel> top(const std::string &title, bool leadsBack, std::vector<std::shared_ptr<PandaUI::View>> extra = {});
    std::shared_ptr<PandaUI::View> card();

    IconRenderer *m_icons = nullptr;
    MenuActions m_actions;
    bool m_open = false;
    std::shared_ptr<PandaUI::View> m_veil;
    std::shared_ptr<PandaUI::View> m_main, m_islandsPage, m_credits;
    std::shared_ptr<PandaUI::Label> m_islandsNote;
    std::shared_ptr<PandaUI::ScrollView> m_islandsScroll;
    std::shared_ptr<PandaUI::Panel> m_yours, m_starters;
    std::string m_cardsShown = "-";
    std::string m_armed; // the kept island whose bin was tapped: one more tap gives it up
    std::vector<std::shared_ptr<Pill>> m_animals;
    std::shared_ptr<PandaUI::Label> m_name;
    std::vector<std::shared_ptr<Sign>> m_times;
    std::vector<PandaUI::TextureHandle> m_looks;
    std::vector<std::shared_ptr<Pill>> m_packs;
    int m_packShown = -1;
    std::shared_ptr<Sign> m_music;
    bool m_musicShown = false;
    bool m_musicOn = true;
    std::shared_ptr<PandaUI::Label> m_where;
    std::shared_ptr<PandaUI::Panel> m_islands;
    std::string m_islandsShown = "-";
    uint8_t m_animalShown = 255;
    int m_timeShown = -2;
    int m_guestShown = -1;
};

} // namespace nl
