#include "Effects/Sounds.h"
#include "Effects/Sparks.h"
#include "Marble/Marble.h"
#include "Math/Vec.h"

// A post that kicks the marble away and swells for a moment.
typedef struct Bumper {
    BBEntityHandle entity;
    // The least speed the marble leaves with, metres a second.
    float kick;
    // The model that swells, and how much: 0.3 is by a third. (The body itself keeps its size: a
    // body that is scaled gets a new shape, and the marble would touch it anew.)
    BBEntityHandle post;
    float swells;

    // From 1 at the kick down to 0.
    float swelling;
} Bumper;

static const BBVec4 SPARKS = {1, 0.45f, 0.4f, 1};

static void bumper_begin_collision_touch(void *instance, BBEntityHandle other) {
    Bumper *self = instance;
    if (other != marble_entity()) {
        return;
    }
    const BBVec3 own = bamboo_transform_component_api_get_position(self->entity);
    const BBVec3 marble = bamboo_transform_component_api_get_position(other);
    BBVec3 away = vec_sub(marble, own);
    away.y = 0;
    away = vec_unit(away);
    const BBVec3 velocity = bamboo_rigidbody3d_component_api_get_linear_velocity(other);
    const float lacks = fmaxf(self->kick - vec_dot(velocity, away), 0);
    const float mass = bamboo_rigidbody3d_component_api_get_mass(other);
    bamboo_rigidbody3d_component_api_apply_linear_impulse(other, vec_scale(away, lacks * mass));
    self->swelling = 1;
    sound_play(SOUND_BUMPER, 0.8f, 1);
    sparks_burst(vec_scale(vec_add(own, marble), 0.5f), SPARKS, 14);
}

static void bumper_update(void *instance, float delta_time) {
    Bumper *self = instance;
    if (self->swelling <= 0) {
        return;
    }
    self->swelling = fmaxf(self->swelling - delta_time * 4, 0);
    const float size = 1 + self->swells * self->swelling * self->swelling;
    bamboo_transform_component_api_set_scale(self->post, (BBVec3){size, 1, size});
}

PANDA_SCRIPT(Bumper) {
    PANDA_FIELD(kick, FLOAT);
    PANDA_FIELD(post, ENTITY);
    PANDA_FIELD(swells, FLOAT);
    script->methods.begin_collision_touch = bumper_begin_collision_touch;
    script->methods.update = bumper_update;
}
