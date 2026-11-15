#include "Marble.h"

#include "Effects/Sounds.h"
#include "Math/Vec.h"

// What the marble sounds like: a loop that rumbles as fast as it rolls, and a knock when it lands
// or runs into something.
typedef struct MarbleSounds {
    BBEntityHandle entity;
    // The entity with the loop: a child of the marble.
    BBEntityHandle rolling;
    // The speed at which the rumble is at its loudest.
    float fullSpeed;

    // Of the frame before.
    BBVec3 velocity;
    float volume;
} MarbleSounds;

// Metres a second lost at once: a knock that is just heard, and the loudest one.
static const float QUIET_KNOCK = 0.8f;
static const float LOUD_KNOCK = 9;

// Metres a second the player's own braking takes in a second: that is no knock.
static const float BRAKING = 25;

static void rumble(MarbleSounds *self, float speed, float delta_time) {
    const float loud = marble_on_ground() ? clampf(speed / self->fullSpeed, 0, 1) : 0;
    self->volume += (loud - self->volume) * clampf(delta_time * 12, 0, 1);
    bamboo_audio_source_component_api_set_volume(self->rolling, self->volume * 0.8f);
    bamboo_audio_source_component_api_set_pitch(self->rolling, 0.6f + 0.9f * self->volume);
}

static void knock(BBVec3 before, BBVec3 now, float delta_time) {
    // The speed lost of what the marble had: a jump only adds to it, a wall takes it away.
    const float lost = vec_dot(vec_sub(before, now), vec_unit(before)) - BRAKING * delta_time;
    if (lost > QUIET_KNOCK) {
        const float strength = clampf(lost / LOUD_KNOCK, 0.1f, 1);
        sound_play(SOUND_KNOCK, strength, 1.2f - 0.4f * strength);
    }
}

static void marble_sounds_update(void *instance, float delta_time) {
    MarbleSounds *self = instance;
    const BBVec3 velocity = bamboo_rigidbody3d_component_api_get_linear_velocity(self->entity);
    knock(self->velocity, velocity, delta_time);
    rumble(self, vec_length(velocity), delta_time);
    self->velocity = velocity;
}

PANDA_SCRIPT(MarbleSounds) {
    PANDA_FIELD(rolling, ENTITY);
    PANDA_FIELD(fullSpeed, FLOAT);
    script->methods.update = marble_sounds_update;
}
