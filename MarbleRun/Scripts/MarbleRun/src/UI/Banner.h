// A word in the middle of the screen that comes, stays a moment and goes.

#ifndef MARBLE_BANNER_H
#define MARBLE_BANNER_H

#include <PandaScript.h>

PULabel *banner_create(PUView *screen);
void banner_say(PULabel *banner, const char *text);

#endif
