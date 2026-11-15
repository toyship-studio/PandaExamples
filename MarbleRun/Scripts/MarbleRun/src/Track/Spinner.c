#include "Math/Vec.h"

// An arm that sweeps the floor: a kinematic body that turns and never tires.
typedef struct Spinner {
    BBEntityHandle entity;
    // Degrees a second, to the left when above zero.
    float turns;
} Spinner;

static void spinner_fixed_update(void *instance, float step) {
    Spinner *self = instance;
    (void)step;
    bamboo_rigidbody3d_component_api_set_angular_velocity(
        self->entity, vec_scale(UP, self->turns / DEGREES)
    );
}

PANDA_SCRIPT(Spinner) {
    PANDA_FIELD(turns, FLOAT);
    script->methods.fixed_update = spinner_fixed_update;
}
