// What is under the marble.

#ifndef MARBLE_GROUND_H
#define MARBLE_GROUND_H

#include <PandaScript.h>

typedef struct Ground {
    // The marble stands on something now.
    bool touches;
    // Seconds since it last did: a jump pressed a moment after the edge is still a jump.
    float left;
} Ground;

// Once a step: asks the physics what lies right under a marble of this radius.
void ground_look(Ground *ground, BBEntityHandle marble, float radius, float step);

#endif
