#include "Sounds.h"

#include <PandaScript.h>

#include <math.h>

// The music of a level: one note of a kalimba, played at the pitches of a tune. The tune is a table
// here, the tempo and the key are the level's.
typedef struct Music {
    BBEntityHandle entity;
    BBAudioClipHandle note;
    // Seconds between two steps of the tune.
    float beat;
    // Semitones up or down from the note as recorded.
    int32_t key;
    float volume;

    float waits;
    int step;
} Music;

enum { REST = -1, STEPS = 32 };

// The notes of the five-note scale, by their numbers from below: whatever sounds together is in
// tune.
static const int ACCOMPANIMENT[STEPS] = {
    0, 3, 5, 7, 8, 7, 5, 3, 4, 5, 7, 9,  10, 9, 7, 5, //
    1, 4, 6, 8, 9, 8, 6, 4, 3, 6, 8, 10, 8,  6, 3, REST,
};
static const int MELODY[STEPS] = {
    12, REST, REST, 13, REST, REST, 10,   REST, 12, REST, REST, REST, REST, REST, 14,   13, //
    11, REST, REST, 13, REST, 11,   REST, REST, 10, REST, REST, REST, REST, REST, REST, REST,
};

static void play(const Music *self, int number, float volume) {
    if (number == REST) {
        return;
    }
    // An octave down: the clip is the middle of the range.
    const float pitch = sound_note(number) * powf(2, (float)(self->key - 12) / 12);
    BBAudioPlayback *playback = bamboo_audio_playback_create();
    bamboo_audio_playback_set_volume(playback, volume * self->volume);
    bamboo_audio_playback_set_pitch(playback, pitch);
    bamboo_audio_api_play(self->note, playback);
    bamboo_audio_playback_release(playback);
}

static void music_update(void *instance, float delta_time) {
    Music *self = instance;
    self->waits -= delta_time;
    if (self->waits > 0) {
        return;
    }
    self->waits += self->beat;
    // The first step of a bar is a little louder than the rest.
    const float accent = self->step % 8 == 0 ? 1 : 0.7f;
    play(self, ACCOMPANIMENT[self->step], accent);
    play(self, MELODY[self->step], 0.8f);
    self->step = (self->step + 1) % STEPS;
}

PANDA_SCRIPT(Music) {
    PANDA_ASSET_FIELD(note, BB_AUDIO_CLIP_HANDLE_ASSET_KIND);
    PANDA_FIELD(beat, FLOAT);
    PANDA_FIELD(key, INTEGER);
    PANDA_FIELD(volume, FLOAT);
    script->methods.update = music_update;
}
