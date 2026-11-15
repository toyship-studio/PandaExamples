#include "Level.h"

#include "Effects/Sparks.h"
#include "Math/Vec.h"
#include "Track/Touch.h"

// A gem: turns and sways over the track until the marble takes it.
typedef struct Gem {
    BBEntityHandle entity;
    // What is seen of it: a child. The sensor around it is the gem itself and stays in its place.
    BBEntityHandle stone;
    // Degrees a second.
    float turns;
    // Metres up and down.
    float sways;

    Touch touch;
    BBVec3 place;
} Gem;

static const BBVec4 SPARKS = {1, 0.85f, 0.35f, 1};

static void taken(void *instance, BBEntityHandle marble) {
    Gem *self = instance;
    (void)marble;
    sparks_burst(self->place, SPARKS, 24);
    level_take_gem();
    // Nothing of the script runs after the entity is gone.
    bamboo_world_api_destroy_entity(self->entity);
}

static void gem_start(void *instance) {
    Gem *self = instance;
    self->place = bamboo_transform_component_api_get_position(self->entity);
    self->touch = (Touch){.sensor = self->entity, .touched = taken, .self = self};
    touch_add(&self->touch);
}

static void gem_update(void *instance, float delta_time) {
    Gem *self = instance;
    bamboo_transform_component_api_rotate_euler(
        self->stone, (BBVec3){0, self->turns * delta_time, 0}
    );
    // Neighbours sway one after another: a wave runs along a row of gems.
    const float phase = self->place.x * 0.5f + self->place.z * 0.5f;
    const float sway = sinf(bamboo_application_api_get_time() * 2.5f + phase) * self->sways;
    // The place of a child is told from its parent.
    bamboo_transform_component_api_set_position(self->stone, vec_scale(UP, sway));
}

static void gem_shutdown(void *instance) {
    Gem *self = instance;
    touch_remove(&self->touch);
}

PANDA_SCRIPT(Gem) {
    PANDA_FIELD(stone, ENTITY);
    PANDA_FIELD(turns, FLOAT);
    PANDA_FIELD(sways, FLOAT);
    script->methods.start = gem_start;
    script->methods.update = gem_update;
    script->methods.shutdown = gem_shutdown;
}
