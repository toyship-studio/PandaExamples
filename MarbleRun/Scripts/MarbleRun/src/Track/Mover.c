#include "Math/Vec.h"

// A platform that goes there and back. Its body is kinematic: it goes with the velocity the script
// gives it, nothing pushes it aside, and the marble on it is carried along by the friction. (A body
// put to a new place every step would slip away from under the marble.)
typedef struct Mover {
    BBEntityHandle entity;
    // How far it goes from where it stands: along its own sides, metres.
    float right;
    float up;
    float ahead;
    // Seconds one way, and at each end.
    float travels;
    float rests;
    // Seconds it is ahead of the others.
    float early;

    BBVec3 home;
    BBVec3 way;
    float time;
} Mover;

static void mover_start(void *instance) {
    Mover *self = instance;
    const BBVec3 turned = bamboo_transform_component_api_get_rotation_euler(self->entity);
    const BBVec3 ahead = vec_ahead(turned.y);
    const BBVec3 right = vec_cross(ahead, UP);
    self->home = bamboo_transform_component_api_get_position(self->entity);
    self->way = vec_add(
        vec_add(vec_scale(right, self->right), vec_scale(ahead, self->ahead)),
        vec_scale(UP, self->up)
    );
    self->time = self->early;
}

// Where it is on its way at a time: 0 at home, 1 at the far end, slow to leave and slow to come.
static float share_at(const Mover *self, float time) {
    const float leg = self->travels + self->rests;
    const float in_round = fmodf(time, 2 * leg);
    const float in_leg = fmodf(in_round, leg);
    const float share = clampf((in_leg - self->rests) / self->travels, 0, 1);
    const float eased = share * share * (3 - 2 * share);
    return in_round < leg ? eased : 1 - eased;
}

static void mover_fixed_update(void *instance, float step) {
    Mover *self = instance;
    self->time += step;
    const BBVec3 next = vec_add(self->home, vec_scale(self->way, share_at(self, self->time)));
    const BBVec3 now = bamboo_transform_component_api_get_position(self->entity);
    // The velocity that brings it to the next place by the end of this step.
    bamboo_rigidbody3d_component_api_set_linear_velocity(
        self->entity, vec_scale(vec_sub(next, now), 1 / step)
    );
}

PANDA_SCRIPT(Mover) {
    PANDA_FIELD(right, FLOAT);
    PANDA_FIELD(up, FLOAT);
    PANDA_FIELD(ahead, FLOAT);
    PANDA_FIELD(travels, FLOAT);
    PANDA_FIELD(rests, FLOAT);
    PANDA_FIELD(early, FLOAT);
    script->methods.start = mover_start;
    script->methods.fixed_update = mover_fixed_update;
}
