// The run of a level: what the things on the track tell it.

#ifndef MARBLE_LEVEL_H
#define MARBLE_LEVEL_H

#include <PandaScript.h>

// The marble took a gem.
void level_take_gem(void);

// From here on a fallen marble comes back to this place.
void level_reach_checkpoint(BBVec3 place);

// The marble went through the goal.
void level_finish(void);

// The marble is at the goal: the player no longer drives it.
bool level_is_over(void);

// A word to the player over the game, for a moment.
void level_say(const char *text);

#endif
