#include "Effects/Sounds.h"
#include "Math/Vec.h"
#include "Touch.h"

// A pad that sends the marble on: along its arrows, or up. A sensor lies over it.
typedef struct Pad {
    BBEntityHandle entity;
    // The least speed the marble leaves with, metres a second: the way the pad looks and up.
    float ahead;
    float up;

    Touch touch;
} Pad;

static void rolled_on(void *instance, BBEntityHandle marble) {
    Pad *self = instance;
    const BBVec3 turned = bamboo_transform_component_api_get_rotation_euler(self->entity);
    const BBVec3 way = vec_ahead(turned.y);
    const BBVec3 velocity = bamboo_rigidbody3d_component_api_get_linear_velocity(marble);
    const float lacks_ahead = fmaxf(self->ahead - vec_dot(velocity, way), 0);
    const float lacks_up = self->up > 0 ? fmaxf(self->up - velocity.y, 0) : 0;
    const BBVec3 gains = vec_add(vec_scale(way, lacks_ahead), vec_scale(UP, lacks_up));
    const float mass = bamboo_rigidbody3d_component_api_get_mass(marble);
    bamboo_rigidbody3d_component_api_apply_linear_impulse(marble, vec_scale(gains, mass));
    sound_play(SOUND_BOOST, 0.7f, self->up > 0 ? 1.3f : 1);
}

static void pad_start(void *instance) {
    Pad *self = instance;
    self->touch = (Touch){.sensor = self->entity, .touched = rolled_on, .self = self};
    touch_add(&self->touch);
}

static void pad_shutdown(void *instance) {
    Pad *self = instance;
    touch_remove(&self->touch);
}

PANDA_SCRIPT(Pad) {
    PANDA_FIELD(ahead, FLOAT);
    PANDA_FIELD(up, FLOAT);
    script->methods.start = pad_start;
    script->methods.shutdown = pad_shutdown;
}
