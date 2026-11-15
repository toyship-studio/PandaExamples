// What the player asks of the marble: the keys, a stick under a finger.

#ifndef MARBLE_CONTROLS_H
#define MARBLE_CONTROLS_H

#include <PandaScript.h>

typedef struct Controls {
    // To the right and ahead, as the camera looks: together no longer than 1.
    float right;
    float ahead;
    // Jump was pressed in this frame.
    bool jump;
} Controls;

// Once a frame.
Controls controls_read(void);

#endif
