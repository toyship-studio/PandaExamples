// Who wants to know that the marble rolled into something. The engine tells the visitor of a
// sensor, not the sensor: the marble hears of it and passes it on. A gem, a checkpoint or a pad
// adds itself in its `start` and removes itself in its `shutdown`; the marble knows none of them.

#ifndef MARBLE_TOUCH_H
#define MARBLE_TOUCH_H

#include <PandaScript.h>

typedef struct Touch {
    // The entity with the sensor.
    BBEntityHandle sensor;
    // What to call, and with what.
    void (*touched)(void *self, BBEntityHandle marble);
    void *self;
    struct Touch *next;
} Touch;

// The list holds the structure itself: it is a member of the script that listens.
void touch_add(Touch *touch);
void touch_remove(Touch *touch);

// The marble has rolled into a sensor.
void touch_tell(BBEntityHandle sensor, BBEntityHandle marble);

#endif
