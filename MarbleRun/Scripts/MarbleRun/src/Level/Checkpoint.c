#include "Level.h"

#include "Effects/Sounds.h"
#include "Effects/Sparks.h"
#include "Math/Vec.h"
#include "Track/Touch.h"

// A checkpoint: the marble rolls by, the flag goes up, and a fall later on ends here.
typedef struct Checkpoint {
    BBEntityHandle entity;
    // The cloth: a child of the checkpoint that climbs its pole.
    BBEntityHandle flag;
    // How high it climbs, metres.
    float climbs;

    Touch touch;
    bool reached;
    BBVec3 low;
    BBVec3 speed;
} Checkpoint;

static const BBVec4 SPARKS = {0.4f, 1, 0.75f, 1};

static void reached(void *instance, BBEntityHandle marble) {
    Checkpoint *self = instance;
    (void)marble;
    if (self->reached) {
        return;
    }
    self->reached = true;
    const BBVec3 place = bamboo_transform_component_api_get_position(self->entity);
    level_reach_checkpoint(vec_add(place, UP));
    level_say("Checkpoint");
    sound_play(SOUND_CHECKPOINT, 0.7f, 1);
    sparks_burst(vec_add(place, vec_scale(UP, self->climbs)), SPARKS, 40);
}

static void checkpoint_start(void *instance) {
    Checkpoint *self = instance;
    self->low = bamboo_transform_component_api_get_position(self->flag);
    self->touch = (Touch){.sensor = self->entity, .touched = reached, .self = self};
    touch_add(&self->touch);
}

static void checkpoint_update(void *instance, float delta_time) {
    Checkpoint *self = instance;
    if (!self->reached) {
        return;
    }
    const BBVec3 high = vec_add(self->low, vec_scale(UP, self->climbs));
    const BBVec3 flag = bamboo_transform_component_api_get_position(self->flag);
    bamboo_transform_component_api_set_position(
        self->flag, bamboo_math_smooth_damp(flag, high, &self->speed, 0.25f, delta_time, INFINITY)
    );
}

static void checkpoint_shutdown(void *instance) {
    Checkpoint *self = instance;
    touch_remove(&self->touch);
}

PANDA_SCRIPT(Checkpoint) {
    PANDA_FIELD(flag, ENTITY);
    PANDA_FIELD(climbs, FLOAT);
    script->methods.start = checkpoint_start;
    script->methods.update = checkpoint_update;
    script->methods.shutdown = checkpoint_shutdown;
}
