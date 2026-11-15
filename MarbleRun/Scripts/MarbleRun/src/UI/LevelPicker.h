// The levels of the game as the screens see them: how many there are, which is played and how
// another one is opened.

#ifndef MARBLE_LEVEL_PICKER_H
#define MARBLE_LEVEL_PICKER_H

#include <PandaScript.h>

typedef struct LevelPicker {
    void *level;
    void (*open)(void *level, int32_t number);
    int32_t current;
    int count;
} LevelPicker;

// A row of round buttons, one for a level. The buttons call `picker`, which has to outlive them.
PUView *level_picker_create(const LevelPicker *picker);

#endif
