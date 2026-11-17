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

// What the menu shows: who this player is, where it is, and the islands around.
struct MenuState {
    uint8_t animal = 0;
    bool guest = false;            // on the island of another
    std::string hostName;          // whose island it is, when a guest
    std::vector<std::string> here; // the names of the others on this island
    std::vector<Bamboo::Net::LocalService> islands;
    int timeChoice = -1; // the time of day chosen last (Times), −1 — none
    bool music = true;
    bool islandBefore = false; // an island was put away for a new one: it can come back
    bool islandBuilt = false;  // somebody built on the island at home: a new island puts it away
    // The island at home is of the first, narrower shape and all that is built stands on its
    // meadow: the island can grow around the house.
    bool islandWidens = false;
};

struct MenuActions {
    std::function<void(uint8_t)> chooseAnimal;
    std::function<void(const Bamboo::Net::LocalService &)> visit;
    std::function<void()> goHome;
    std::function<void(int)> chooseTime; // an index of Times
    std::function<void(bool)> setMusic;
    std::function<void()> photo; // the buttons hide for a picture
    std::function<void(int)> newIsland; // a Starter: what the new island begins with
    std::function<void()> islandBefore; // the island that was put away comes back
    std::function<void()> widenIsland;  // the island at home in the wide shape, with everything built on it
};

// The card of the menu over the game: on top the credits, the music and the photo; the animal of
// the player — six faces —, the islands of the local network to visit, the way home and the way
// to a new island, the time of day — the sun where it stands. A tap outside the card closes it.
//
// Two more pages open from it and lead back: a new island — what it begins with, and the way
// back to the island that was left for it —, and the credits: whose music plays and under what
// license.
class Menu final {
public:
    static constexpr int TIMES = 4;
    static const char *timeName(int index);

    void initialize(PandaUI::View &screen, IconRenderer &icons, MenuActions actions);
    void shutdown();
    void show(bool shown);
    bool isOpen() const {
        return m_open;
    }
    void update(const MenuState &state);

private:
    enum class Page { Main, Fresh, Credits };
    void buildMain();
    void buildFresh();
    void buildCredits();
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
    std::shared_ptr<PandaUI::View> m_main, m_fresh, m_credits;
    std::shared_ptr<PandaUI::View> m_beforeRow;
    std::shared_ptr<PandaUI::View> m_widerRow; // the island at home in the wide shape: shown when it can grow
    std::shared_ptr<PandaUI::Label> m_freshNote;
    std::string m_freshShown = "-";
    std::vector<std::shared_ptr<Pill>> m_animals;
    std::shared_ptr<PandaUI::Label> m_name;
    std::vector<std::shared_ptr<Sign>> m_times;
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
