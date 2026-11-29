#pragma once

#include "UI/LevelScreen.hpp"

#include <Bamboo/Bamboo.hpp>
#include <Bamboo/Script.hpp>

// Runs a chapter: begins it (the coins there are, where the knight starts), counts its time,
// shows the screen over it, lets the player rest (Escape or P: the world stands still) and ends
// it — the gate reached, the best of the chapter is remembered and the next one opens.
//
// `level` is the number of the chapter from 0; `thisWorld`, `nextWorld` and `menuWorld` are the
// worlds the lines of the cards lead to (the last chapter has no next one); `player` is the knight.
class LevelDirector final : public Bamboo::Script {
public:
    void start() override;
    void update(float deltaTime) override;
    void shutdown() override;

    int level = 0;
    Bamboo::EntityHandle player;
    Bamboo::WorldHandle thisWorld;
    Bamboo::WorldHandle nextWorld;
    Bamboo::WorldHandle menuWorld;
    Bamboo::FontHandle titleFont;

    PANDA_FIELDS_BEGIN(LevelDirector)
    PANDA_FIELD(level)
    PANDA_FIELD(player)
    PANDA_FIELD(thisWorld)
    PANDA_FIELD(nextWorld)
    PANDA_FIELD(menuWorld)
    PANDA_FIELD(titleFont)
    PANDA_FIELDS_END

private:
    void rest();
    void goOn();
    void finish();
    void leaveFor(Bamboo::WorldHandle world);

    pf::LevelScreen m_screen;
    bool m_finished = false;
    Bamboo::WorldHandle m_leaving; // the world to open when this frame is over
    bool m_leave = false;
};
