#include "Rolling.h"

#include "Math/Vec.h"

// Seconds in which a ball would take the spin that is asked of it, were its push not limited.
static const float ANSWER = 0.08f;

// A ball at rest wants a softer hand than a ball that is driven.
static const float REST = 0.6f;

// What the spin lacks to roll along `way` with the whole speed.
static BBVec3 lacking(const Rolling *rolling, BBVec3 spin, BBVec3 way) {
    // A ball rolls along `way` when it turns around the axis across it.
    const BBVec3 axis = vec_unit(vec_cross(UP, way));
    const float wanted = vec_length(way) * rolling->speed / rolling->radius;
    const float along = vec_dot(spin, axis);
    BBVec3 lacks = vec_sub(vec_scale(axis, wanted), spin);
    // Faster than it is asked to: a slope did it, and it is not braked for that.
    if (wanted > 0 && along > wanted) {
        lacks = vec_add(lacks, vec_scale(axis, along - wanted));
    }
    return lacks;
}

void rolling_turn(const Rolling *rolling, BBEntityHandle ball, BBVec3 way) {
    const float mass = bamboo_rigidbody3d_component_api_get_mass(ball);
    const BBVec3 spin = bamboo_rigidbody3d_component_api_get_angular_velocity(ball);
    const BBVec3 lacks = lacking(rolling, spin, way);
    const float push = vec_length(way) > 0 ? rolling->push : rolling->push * REST;
    const BBVec3 gains = vec_limited(vec_scale(lacks, 1 / ANSWER), push / rolling->radius);
    // To turn a ball that also has to move takes 7/5 of m·r²: 2/5 for the ball itself and one for
    // the way it goes.
    const float inertia = 1.4f * mass * rolling->radius * rolling->radius;
    bamboo_rigidbody3d_component_api_apply_torque(ball, vec_scale(gains, inertia));
}
