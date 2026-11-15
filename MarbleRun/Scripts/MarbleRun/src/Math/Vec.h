// The arithmetic of a BBVec3. Nothing here knows of the game.

#ifndef MARBLE_VEC_H
#define MARBLE_VEC_H

#include <PandaScript.h>

#include <math.h>

#define DEGREES 57.29577951f

static const BBVec3 UP = {0, 1, 0};

static inline BBVec3 vec_add(BBVec3 a, BBVec3 b) {
    return (BBVec3){a.x + b.x, a.y + b.y, a.z + b.z};
}

static inline BBVec3 vec_sub(BBVec3 a, BBVec3 b) {
    return (BBVec3){a.x - b.x, a.y - b.y, a.z - b.z};
}

static inline BBVec3 vec_scale(BBVec3 a, float k) {
    return (BBVec3){a.x * k, a.y * k, a.z * k};
}

static inline float vec_dot(BBVec3 a, BBVec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static inline BBVec3 vec_cross(BBVec3 a, BBVec3 b) {
    return (BBVec3){a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

static inline float vec_length(BBVec3 a) {
    return sqrtf(vec_dot(a, a));
}

static inline float vec_distance(BBVec3 a, BBVec3 b) {
    return vec_length(vec_sub(a, b));
}

// The same direction, one long; zero stays zero.
static inline BBVec3 vec_unit(BBVec3 a) {
    const float length = vec_length(a);
    return length > 0 ? vec_scale(a, 1 / length) : a;
}

// The same direction, no longer than `limit`.
static inline BBVec3 vec_limited(BBVec3 a, float limit) {
    const float length = vec_length(a);
    return length > limit ? vec_scale(a, limit / length) : a;
}

// Where an entity that is turned to `heading` looks: 0 is -z, 90 degrees is to the left of it.
static inline BBVec3 vec_ahead(float heading) {
    return (BBVec3){-sinf(heading / DEGREES), 0, -cosf(heading / DEGREES)};
}

static inline float clampf(float value, float low, float high) {
    return fminf(fmaxf(value, low), high);
}

#endif
