#pragma once

#include "UI/IconRenderer.hpp"

#include <PandaUI/PandaUI.hpp>

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace nl {

class Sign;

// What the menu of an island shows: where the player is, and who else.
struct MenuState {
    std::string island;            // the name of the island at home
    bool guest = false;            // on the island of another
    std::string hostName;          // whose island it is, when a guest
    std::vector<std::string> here; // the names of the others on this island
    int timeChoice = -1;           // the time of day chosen last (Times), −1 — none
    bool music = true;
};

struct MenuActions {
    std::function<void()> goHome;        // from the island of another, onto the one at home
    std::function<void(int)> chooseTime; // an index of Times
    std::function<void(bool)> setMusic;
    std::function<void()> photo;   // the buttons hide for a picture
    std::function<void()> toTitle; // out of the island, to the first screen of the game
};

// The menu over an island: only what belongs to standing on it. On top its name, the music and
// the photo; who is here; the time of day — the sun where it stands —; the way home from the
// island of another; the way out to the first screen of the game (`Title`), where everything
// else is chosen — another island, a friend to visit, the animal, the look of the blocks. A tap
// outside the card closes it.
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
    void build();
    void fillWays(const MenuState &state);

    IconRenderer *m_icons = nullptr;
    MenuActions m_actions;
    bool m_open = false;
    std::shared_ptr<PandaUI::View> m_veil;
    std::shared_ptr<PandaUI::Label> m_name, m_where;
    std::vector<std::shared_ptr<Sign>> m_times;
    std::shared_ptr<Sign> m_music;
    std::shared_ptr<PandaUI::Panel> m_ways;
    bool m_musicOn = true;
    // What is shown now.
    std::string m_placeShown = "-";
    int m_musicShown = -1;
    int m_timeShown = -2;
    int m_guestShown = -1;
};

} // namespace nl
