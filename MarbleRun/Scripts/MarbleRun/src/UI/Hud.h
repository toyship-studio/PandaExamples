// What the player keeps an eye on: the time, the gems, the levels to go to.

#ifndef MARBLE_HUD_H
#define MARBLE_HUD_H

#include "Level/Records.h"
#include "LevelPicker.h"

typedef struct Hud {
    PULabel *time;
    PULabel *gems;
    PUView *hint;
} Hud;

void hud_create(Hud *hud, PUView *screen, const LevelPicker *picker);
void hud_show_time(Hud *hud, float seconds);
void hud_show_gems(Hud *hud, Run run);
void hud_release(Hud *hud);

#endif
