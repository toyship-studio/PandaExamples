#include "Path.h"

#include "Math/Vec.h"

#include <stdlib.h>

typedef struct Path {
    BBEntityHandle entity;
    // The points in their order: entities of the world, to be moved in the editor like any other.
    PANDA_LIST(BBEntityHandle) points;

    // Where they are: read once, nobody moves them in the game.
    BBVec3 *places;
    size_t count;
} Path;

static Path *current;

static void path_start(void *instance) {
    Path *self = instance;
    current = self;
    self->places = malloc(self->points.count * sizeof(BBVec3));
    for (size_t index = 0; self->places != NULL && index < self->points.count; index++) {
        self->places[self->count++] =
            bamboo_transform_component_api_get_position(self->points.items[index]);
    }
}

static void path_shutdown(void *instance) {
    Path *self = instance;
    free(self->places);
    if (current == self) {
        current = NULL;
    }
}

BBVec3 path_at(float place) {
    if (current == NULL || current->count == 0) {
        return (BBVec3){0};
    }
    place = clampf(place, 0, (float)(current->count - 1));
    const size_t first = (size_t)place;
    const size_t second = first + 1 < current->count ? first + 1 : first;
    const BBVec3 way = vec_sub(current->places[second], current->places[first]);
    return vec_add(current->places[first], vec_scale(way, place - (float)first));
}

float path_nearest(BBVec3 position) {
    float nearest = 0;
    float distance = INFINITY;
    for (size_t index = 0; current != NULL && index + 1 < current->count; index++) {
        const BBVec3 way = vec_sub(current->places[index + 1], current->places[index]);
        const BBVec3 from = vec_sub(position, current->places[index]);
        const float share = clampf(vec_dot(from, way) / fmaxf(vec_dot(way, way), 1e-6f), 0, 1);
        const float here = vec_distance(from, vec_scale(way, share));
        if (here < distance) {
            distance = here;
            nearest = (float)index + share;
        }
    }
    return nearest;
}

float path_heading(float place, float ahead) {
    if (current == NULL || current->count < 2) {
        return 0;
    }
    // At the end of the path there is nothing ahead: its last stretch says where it went.
    place = clampf(place, 0, fmaxf((float)current->count - 1 - ahead, 0));
    const BBVec3 way = vec_sub(path_at(place + ahead), path_at(place));
    return atan2f(-way.x, -way.z) * DEGREES;
}

PANDA_SCRIPT(Path) {
    PANDA_LIST_FIELD(points, ENTITY);
    // Before everything that asks where the track goes.
    script->order = -1;
    script->methods.start = path_start;
    script->methods.shutdown = path_shutdown;
}
