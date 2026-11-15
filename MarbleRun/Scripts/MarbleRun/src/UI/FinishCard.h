// The card at the end of a level: how it went, the best run so far, where to go from here.

#ifndef MARBLE_FINISH_CARD_H
#define MARBLE_FINISH_CARD_H

#include "Level/Records.h"
#include "LevelPicker.h"

// Shows the card over the screen. `next`: there is a level after this one.
void finish_card_show(PUView *screen, const LevelPicker *picker, Run run, Run best, bool next);

#endif
