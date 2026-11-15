#include "Level.h"

#include "Marble/Marble.h"
#include "Math/Vec.h"
#include "Track/Touch.h"

// The ring at the end of the track: it turns. The marble that gets to it is caught: the ring turns
// faster and holds it in the air.
typedef struct Goal {
    BBEntityHandle entity;
    // What turns, and what throws the confetti: children of the goal.
    BBEntityHandle ring;
    BBEntityHandle confetti;
    // Degrees a second.
    float turns;

    Touch touch;
    bool holds;
} Goal;

// How quickly the marble is drawn to the middle of the ring, and how it turns there.
static const float DRAWS = 5;
static const BBVec3 HELD_SPIN = {0.4f, 2.5f, 0};

static const BBVec4 CONFETTI[] = {
    {1, 0.36f, 0.32f, 1},
    {1, 0.8f, 0.2f, 1},
    {0.25f, 0.8f, 0.7f, 1},
    {0.4f, 0.6f, 1, 1},
    {1, 1, 1, 1},
};

// Fifty pieces of every color from over the ring.
static void throw_confetti(const Goal *self) {
    const BBVec3 place = vec_add(
        bamboo_transform_component_api_get_position(self->entity),
        bamboo_transform_component_api_get_position(self->confetti)
    );
    for (size_t color = 0; color < sizeof(CONFETTI) / sizeof(CONFETTI[0]); color++) {
        bamboo_particle_emitter_component_api_emit_at(
            self->confetti,
            place,
            50,
            CONFETTI[color],
            bamboo_particle_emitter_component_api_texture_rect_default()
        );
    }
}

static void reached(void *instance, BBEntityHandle marble) {
    Goal *self = instance;
    (void)marble;
    if (level_is_over()) {
        return;
    }
    level_finish();
    self->holds = true;
    self->turns *= 6;
    throw_confetti(self);
}

static void goal_start(void *instance) {
    Goal *self = instance;
    self->touch = (Touch){.sensor = self->entity, .touched = reached, .self = self};
    touch_add(&self->touch);
}

static void goal_update(void *instance, float delta_time) {
    Goal *self = instance;
    bamboo_transform_component_api_rotate_euler(
        self->ring, (BBVec3){0, 0, self->turns * delta_time}
    );
}

static void goal_fixed_update(void *instance, float step) {
    Goal *self = instance;
    if (!self->holds) {
        return;
    }
    const BBEntityHandle marble = marble_entity();
    // The place of a child is told from its parent, and the ring stands right over the goal.
    const BBVec3 middle = vec_add(
        bamboo_transform_component_api_get_position(self->entity),
        bamboo_transform_component_api_get_position(self->ring)
    );
    const BBVec3 place = bamboo_transform_component_api_get_position(marble);
    const BBVec3 wanted = vec_scale(vec_sub(middle, place), DRAWS);
    const BBVec3 velocity = bamboo_rigidbody3d_component_api_get_linear_velocity(marble);
    const BBVec3 turned = vec_scale(vec_sub(wanted, velocity), fminf(step * 2 * DRAWS, 1));
    bamboo_rigidbody3d_component_api_set_linear_velocity(marble, vec_add(velocity, turned));
    bamboo_rigidbody3d_component_api_set_angular_velocity(marble, HELD_SPIN);
}

static void goal_shutdown(void *instance) {
    Goal *self = instance;
    touch_remove(&self->touch);
}

PANDA_SCRIPT(Goal) {
    PANDA_FIELD(ring, ENTITY);
    PANDA_FIELD(confetti, ENTITY);
    PANDA_FIELD(turns, FLOAT);
    script->methods.start = goal_start;
    script->methods.update = goal_update;
    script->methods.fixed_update = goal_fixed_update;
    script->methods.shutdown = goal_shutdown;
}
