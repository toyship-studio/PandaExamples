// Everything the player sees over the world: a level makes one and tells it what to show.

#ifndef MARBLE_SCREEN_H
#define MARBLE_SCREEN_H

#include "Hud.h"
#include "LevelPicker.h"

typedef struct Screen {
    PUView *root;
    // What covers the world for a blink when the marble is brought back.
    PUView *flash;
    PULabel *banner;
    Hud hud;
    LevelPicker picker;
} Screen;

// Makes the screen and gives it to the window. It stays where it is: its buttons call it.
void screen_create(Screen *screen, LevelPicker picker);
void screen_release(Screen *screen);

void screen_show_time(Screen *screen, float seconds);
void screen_show_gems(Screen *screen, Run run);
void screen_say(Screen *screen, const char *text);
void screen_flash(Screen *screen);
void screen_finish(Screen *screen, Run run, Run best, bool next);

#endif
