#include "Marble/Marble.h"
#include "Math/Vec.h"

// A tile that holds the marble for a moment and drops. After a while it is back.
typedef struct FallingTile {
    BBEntityHandle entity;
    // Seconds it holds, and seconds it is away.
    float holds;
    float away;

    // Seconds since the marble rolled onto it; under zero nobody did.
    float touched;
    BBVec3 home;
} FallingTile;

static void falling_tile_start(void *instance) {
    FallingTile *self = instance;
    self->touched = -1;
    self->home = bamboo_transform_component_api_get_position(self->entity);
}

static void falling_tile_begin_collision_touch(void *instance, BBEntityHandle other) {
    FallingTile *self = instance;
    if (other == marble_entity() && self->touched < 0) {
        self->touched = 0;
    }
}

static void falling_tile_fixed_update(void *instance, float step) {
    FallingTile *self = instance;
    if (self->touched < 0) {
        return;
    }
    self->touched += step;
    BBVec3 velocity = {0};
    if (self->touched < self->holds) {
        // It trembles: the warning.
        velocity.y = sinf(self->touched * 70) * 0.6f;
    } else if (self->touched < self->holds + self->away) {
        velocity.y = -14 * (self->touched - self->holds);
    } else {
        bamboo_transform_component_api_set_position(self->entity, self->home);
        self->touched = -1;
    }
    bamboo_rigidbody3d_component_api_set_linear_velocity(self->entity, velocity);
}

PANDA_SCRIPT(FallingTile) {
    PANDA_FIELD(holds, FLOAT);
    PANDA_FIELD(away, FLOAT);
    script->methods.start = falling_tile_start;
    script->methods.begin_collision_touch = falling_tile_begin_collision_touch;
    script->methods.fixed_update = falling_tile_fixed_update;
}
