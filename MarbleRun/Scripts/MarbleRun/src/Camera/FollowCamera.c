#include "FollowCamera.h"

#include "Marble/Marble.h"
#include "Math/Vec.h"
#include "Track/Path.h"

// The camera: behind the marble and above it, turned the way the track goes. The player never has
// to think of it — up on the screen is always on along the track.
typedef struct FollowCamera {
    BBEntityHandle entity;
    // From the marble: metres back and metres up.
    float distance;
    float height;
    // How far on it looks to know where the track turns, in points of the path.
    float lookAhead;
    // Seconds it takes to come after the marble, and to turn.
    float follows;
    float turns;

    BBVec3 focus;
    BBVec3 focusSpeed;
    float heading;
    float headingSpeed;
} FollowCamera;

static FollowCamera *current;

float follow_camera_heading(void) {
    return current != NULL ? current->heading : 0;
}

static float wanted_heading(const FollowCamera *self, BBVec3 marble) {
    return path_heading(path_nearest(marble), self->lookAhead);
}

static void place(const FollowCamera *self) {
    const BBVec3 back = vec_scale(vec_ahead(self->heading), -self->distance);
    const BBVec3 position = vec_add(vec_add(self->focus, back), vec_scale(UP, self->height));
    // It looks over the marble, so the screen shows more of what comes than of what is behind.
    const float down = atan2f(self->height - 1.5f, self->distance + 1.5f) * DEGREES;
    bamboo_transform_component_api_set_position(self->entity, position);
    bamboo_transform_component_api_set_rotation_euler(
        self->entity, (BBVec3){-down, self->heading, 0}
    );
}

void follow_camera_jump(void) {
    if (current == NULL || marble_entity() == 0) {
        return;
    }
    current->focus = bamboo_transform_component_api_get_position(marble_entity());
    current->focusSpeed = (BBVec3){0};
    current->heading = wanted_heading(current, current->focus);
    current->headingSpeed = 0;
    place(current);
}

static void follow_camera_start(void *instance) {
    current = instance;
    follow_camera_jump();
}

// The heading comes after the track the way the focus comes after the marble, the short way round.
static void turn(FollowCamera *self, float wanted, float delta_time) {
    const BBVec3 between = {remainderf(wanted - self->heading, 360), 0, 0};
    BBVec3 speed = {self->headingSpeed, 0, 0};
    const BBVec3 turned =
        bamboo_math_smooth_damp((BBVec3){0}, between, &speed, self->turns, delta_time, INFINITY);
    self->heading += turned.x;
    self->headingSpeed = speed.x;
}

// After every script has moved what it moves.
static void follow_camera_late_update(void *instance, float delta_time) {
    FollowCamera *self = instance;
    if (marble_entity() == 0) {
        return;
    }
    const BBVec3 marble = bamboo_transform_component_api_get_position(marble_entity());
    self->focus = bamboo_math_smooth_damp(
        self->focus, marble, &self->focusSpeed, self->follows, delta_time, INFINITY
    );
    turn(self, wanted_heading(self, marble), delta_time);
    place(self);
}

static void follow_camera_shutdown(void *instance) {
    if (current == instance) {
        current = NULL;
    }
}

PANDA_SCRIPT(FollowCamera) {
    PANDA_FIELD(distance, FLOAT);
    PANDA_FIELD(height, FLOAT);
    PANDA_FIELD(lookAhead, FLOAT);
    PANDA_FIELD(follows, FLOAT);
    PANDA_FIELD(turns, FLOAT);
    // The scripts of a lower order start first: the marble is there when the camera looks for it.
    script->order = 1;
    script->methods.start = follow_camera_start;
    script->methods.late_update = follow_camera_late_update;
    script->methods.shutdown = follow_camera_shutdown;
}
