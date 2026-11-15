#include "Effects/Sounds.h"
#include "Level/Level.h"
#include "Math/Vec.h"

#include <stdio.h>

// Ten pins, set up like those of a bowling lane: counts the ones that fell.
typedef struct Pins {
    BBEntityHandle entity;
    PANDA_LIST(BBEntityHandle) pins;

    int fallen;
    // Seconds since the last one fell; the count is told when no more of them do.
    float quiet;
} Pins;

static const float SETTLED = 1;

// A pin has fallen when its top is no longer over its foot, or when it is off the track. The places
// of the pins are told from the entity they are children of.
static bool has_fallen(BBEntityHandle pin) {
    const BBVec4 turn = bamboo_transform_component_api_get_rotation(pin);
    const float upright = 1 - 2 * (turn.x * turn.x + turn.z * turn.z);
    return upright < 0.7f || bamboo_transform_component_api_get_position(pin).y < -1;
}

static void tell(const Pins *self) {
    char text[32];
    if (self->fallen == (int)self->pins.count) {
        snprintf(text, sizeof(text), "Strike!");
    } else {
        snprintf(text, sizeof(text), "%d of %zu pins", self->fallen, self->pins.count);
    }
    level_say(text);
}

static void pins_update(void *instance, float delta_time) {
    Pins *self = instance;
    int fallen = 0;
    for (size_t index = 0; index < self->pins.count; index++) {
        fallen += has_fallen(self->pins.items[index]);
    }
    if (fallen > self->fallen) {
        sound_play(SOUND_KNOCK, 0.8f, 1.5f + 0.1f * (float)(fallen % 4));
        self->fallen = fallen;
        self->quiet = 0;
        return;
    }
    const bool told = self->quiet >= SETTLED;
    self->quiet += delta_time;
    if (self->fallen > 0 && !told && self->quiet >= SETTLED) {
        tell(self);
    }
}

PANDA_SCRIPT(Pins) {
    PANDA_LIST_FIELD(pins, ENTITY);
    script->methods.update = pins_update;
}
