// How a ball is driven: by a torque. The floor holds the ball by its friction, so what turns it
// carries it along.

#ifndef MARBLE_ROLLING_H
#define MARBLE_ROLLING_H

#include <PandaScript.h>

typedef struct Rolling {
    float radius;
    // The speed the ball is turned up to, metres a second.
    float speed;
    // How quickly: metres a second in a second.
    float push;
} Rolling;

// Once a step. `way` is where to roll, level with the ground: 1 long for the whole speed, zero to
// come to rest.
void rolling_turn(const Rolling *rolling, BBEntityHandle ball, BBVec3 way);

#endif
