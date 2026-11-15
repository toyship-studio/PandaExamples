// Two thumbs instead of the keys: a finger on the left half of the screen is a stick that stands
// where it came down, a tap on the right half is a jump.

#ifndef MARBLE_TOUCH_STICK_H
#define MARBLE_TOUCH_STICK_H

#include <PandaScript.h>

typedef struct TouchStick {
    // From -1 to 1.
    float right;
    float ahead;
    bool tapped;
} TouchStick;

// Once a frame.
TouchStick touch_stick_read(void);

// What is seen of it: a ring and a knob under the finger, nothing while there is none.
PUView *touch_stick_create(void);

#endif
