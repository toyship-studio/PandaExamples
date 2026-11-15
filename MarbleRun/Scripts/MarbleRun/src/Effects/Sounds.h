// The short sounds of the game, played from anywhere: one entity of the world holds the clips.

#ifndef MARBLE_SOUNDS_H
#define MARBLE_SOUNDS_H

typedef enum Sound {
    SOUND_KNOCK,
    SOUND_JUMP,
    SOUND_GEM,
    SOUND_BOOST,
    SOUND_BUMPER,
    SOUND_CHECKPOINT,
    SOUND_FALL,
    SOUND_GOAL,
    SOUND_COUNT,
} Sound;

// The volume from 0 to 1; the pitch 1 as recorded, 2 an octave higher.
void sound_play(Sound sound, float volume, float pitch);

// A note of the scale every melody sounds well in, counted from the clip itself.
float sound_note(int number);

#endif
