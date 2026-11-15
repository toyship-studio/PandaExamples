#include "Sounds.h"

#include <PandaScript.h>

#include <math.h>

typedef struct Sounds {
    BBEntityHandle entity;
    BBAudioClipHandle knock;
    BBAudioClipHandle jump;
    BBAudioClipHandle gem;
    BBAudioClipHandle boost;
    BBAudioClipHandle bumper;
    BBAudioClipHandle checkpoint;
    BBAudioClipHandle fall;
    BBAudioClipHandle goal;
} Sounds;

static const Sounds *current;

static BBAudioClipHandle clip_of(Sound sound) {
    switch (sound) {
        case SOUND_KNOCK:
            return current->knock;
        case SOUND_JUMP:
            return current->jump;
        case SOUND_GEM:
            return current->gem;
        case SOUND_BOOST:
            return current->boost;
        case SOUND_BUMPER:
            return current->bumper;
        case SOUND_CHECKPOINT:
            return current->checkpoint;
        case SOUND_FALL:
            return current->fall;
        case SOUND_GOAL:
            return current->goal;
        case SOUND_COUNT:
            break;
    }
    return 0;
}

void sound_play(Sound sound, float volume, float pitch) {
    if (current == NULL) {
        return;
    }
    BBAudioPlayback *playback = bamboo_audio_playback_create();
    bamboo_audio_playback_set_volume(playback, volume);
    bamboo_audio_playback_set_pitch(playback, pitch);
    bamboo_audio_api_play(clip_of(sound), playback);
    bamboo_audio_playback_release(playback);
}

float sound_note(int number) {
    static const int pentatonic[] = {0, 2, 4, 7, 9};
    const int semitones = 12 * (number / 5) + pentatonic[number % 5];
    return powf(2, (float)semitones / 12);
}

static void sounds_start(void *instance) {
    current = instance;
}

static void sounds_shutdown(void *instance) {
    if (current == instance) {
        current = NULL;
    }
}

PANDA_SCRIPT(Sounds) {
    PANDA_ASSET_FIELD(knock, BB_AUDIO_CLIP_HANDLE_ASSET_KIND);
    PANDA_ASSET_FIELD(jump, BB_AUDIO_CLIP_HANDLE_ASSET_KIND);
    PANDA_ASSET_FIELD(gem, BB_AUDIO_CLIP_HANDLE_ASSET_KIND);
    PANDA_ASSET_FIELD(boost, BB_AUDIO_CLIP_HANDLE_ASSET_KIND);
    PANDA_ASSET_FIELD(bumper, BB_AUDIO_CLIP_HANDLE_ASSET_KIND);
    PANDA_ASSET_FIELD(checkpoint, BB_AUDIO_CLIP_HANDLE_ASSET_KIND);
    PANDA_ASSET_FIELD(fall, BB_AUDIO_CLIP_HANDLE_ASSET_KIND);
    PANDA_ASSET_FIELD(goal, BB_AUDIO_CLIP_HANDLE_ASSET_KIND);
    script->order = -1;
    script->methods.start = sounds_start;
    script->methods.shutdown = sounds_shutdown;
}
