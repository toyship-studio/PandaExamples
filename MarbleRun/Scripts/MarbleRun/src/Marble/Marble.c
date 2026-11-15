#include "Marble.h"

#include "Controls.h"
#include "Ground.h"
#include "Camera/FollowCamera.h"
#include "Effects/Sounds.h"
#include "Level/Level.h"
#include "Math/Vec.h"
#include "Rolling.h"
#include "Track/Touch.h"

// The marble: a dynamic body the player rolls. It is never moved by hand — the script turns it and
// the friction of the floor does the rest, so it climbs, slides and bounces the way a ball does.
typedef struct Marble {
    BBEntityHandle entity;
    float radius;
    // Metres a second it rolls to by itself; a slope takes it further.
    float speed;
    // Metres a second it gains in a second: on the ground and in the air.
    float push;
    float airPush;
    // Metres a second upwards.
    float jump;

    Ground ground;
    // Read once a frame, used by every step of the physics until the next one.
    Controls controls;
    // Seconds a pressed jump still waits for the ground.
    float jumpWaits;
} Marble;

static const float JUMP_WAITS = 0.12f;

static Marble *current;

BBEntityHandle marble_entity(void) {
    return current != NULL ? current->entity : 0;
}

bool marble_on_ground(void) {
    return current != NULL && current->ground.touches;
}

void marble_place(BBVec3 position) {
    if (current == NULL) {
        return;
    }
    // A body that is put somewhere loses its speed: it is a move, not a motion.
    bamboo_transform_component_api_set_position(current->entity, position);
    current->jumpWaits = 0;
}

static void marble_start(void *instance) {
    Marble *self = instance;
    current = self;
}

static void marble_update(void *instance, float delta_time) {
    Marble *self = instance;
    self->controls = level_is_over() ? (Controls){0} : controls_read();
    self->jumpWaits = self->controls.jump ? JUMP_WAITS : self->jumpWaits - delta_time;
}

static void jump_up(Marble *self) {
    const BBVec3 velocity = bamboo_rigidbody3d_component_api_get_linear_velocity(self->entity);
    const float mass = bamboo_rigidbody3d_component_api_get_mass(self->entity);
    const float gains = self->jump - fmaxf(velocity.y, 0);
    bamboo_rigidbody3d_component_api_apply_linear_impulse(
        self->entity, vec_scale(UP, gains * mass)
    );
    sound_play(SOUND_JUMP, 0.5f, 1);
    // One jump for one touch of the ground.
    self->jumpWaits = 0;
    self->ground.left = JUMP_WAITS;
}

static void marble_fixed_update(void *instance, float step) {
    Marble *self = instance;
    ground_look(&self->ground, self->entity, self->radius, step);

    const BBVec3 ahead = vec_ahead(follow_camera_heading());
    const BBVec3 right = vec_cross(ahead, UP);
    const BBVec3 way =
        vec_add(vec_scale(right, self->controls.right), vec_scale(ahead, self->controls.ahead));
    const Rolling rolling = {.radius = self->radius, .speed = self->speed, .push = self->push};
    rolling_turn(&rolling, self->entity, way);
    if (!self->ground.touches) {
        const float mass = bamboo_rigidbody3d_component_api_get_mass(self->entity);
        bamboo_rigidbody3d_component_api_apply_force(
            self->entity, vec_scale(way, self->airPush * mass)
        );
    }
    if (self->jumpWaits > 0 && self->ground.left < JUMP_WAITS) {
        jump_up(self);
    }
}

static void marble_begin_sensor_overlap(void *instance, BBEntityHandle sensor) {
    Marble *self = instance;
    touch_tell(sensor, self->entity);
}

static void marble_shutdown(void *instance) {
    if (current == instance) {
        current = NULL;
    }
}

PANDA_SCRIPT(Marble) {
    PANDA_FIELD(radius, FLOAT);
    PANDA_FIELD(speed, FLOAT);
    PANDA_FIELD(push, FLOAT);
    PANDA_FIELD(airPush, FLOAT);
    PANDA_FIELD(jump, FLOAT);
    script->methods.start = marble_start;
    script->methods.update = marble_update;
    script->methods.fixed_update = marble_fixed_update;
    script->methods.begin_sensor_overlap = marble_begin_sensor_overlap;
    script->methods.shutdown = marble_shutdown;
}
