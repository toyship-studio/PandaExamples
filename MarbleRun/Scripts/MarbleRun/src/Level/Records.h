// The best run of every level, kept between the runs of the game.

#ifndef MARBLE_RECORDS_H
#define MARBLE_RECORDS_H

#include <stdint.h>

typedef struct Run {
    float seconds;
    int gems;
    int allGems;
} Run;

// Puts a finished run beside the best one of the level and gives the better of the two; it is
// written down when it is the new one.
Run records_better(int32_t level, Run run);

#endif
