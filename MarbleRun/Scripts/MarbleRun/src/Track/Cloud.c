#include "Math/Vec.h"

// A cloud that drifts on the wind and comes back from the other side.
typedef struct Cloud {
    BBEntityHandle entity;
    // Metres a second along x, and how far from its place it goes.
    float speed;
    float range;

    float home;
} Cloud;

static void cloud_start(void *instance) {
    Cloud *self = instance;
    self->home = bamboo_transform_component_api_get_position(self->entity).x;
}

static void cloud_update(void *instance, float delta_time) {
    Cloud *self = instance;
    BBVec3 position = bamboo_transform_component_api_get_position(self->entity);
    position.x += self->speed * delta_time;
    if (position.x > self->home + self->range) {
        position.x -= 2 * self->range;
    }
    bamboo_transform_component_api_set_position(self->entity, position);
}

PANDA_SCRIPT(Cloud) {
    PANDA_FIELD(speed, FLOAT);
    PANDA_FIELD(range, FLOAT);
    script->methods.start = cloud_start;
    script->methods.update = cloud_update;
}
