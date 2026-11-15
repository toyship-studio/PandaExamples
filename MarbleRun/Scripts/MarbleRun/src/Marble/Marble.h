// The marble as the rest of the game sees it.

#ifndef MARBLE_MARBLE_H
#define MARBLE_MARBLE_H

#include <PandaScript.h>

// The marble of the world, 0 when it has none.
BBEntityHandle marble_entity(void);

// Whether it rolls on something now: a marble in the air makes no sound of rolling.
bool marble_on_ground(void);

// Puts it down at rest: a new start, a return to a checkpoint.
void marble_place(BBVec3 position);

#endif
