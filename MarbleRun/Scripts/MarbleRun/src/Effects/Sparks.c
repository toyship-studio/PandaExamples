#include "Sparks.h"

// On the entity with the particle emitter: how the sparks fly and fade is set there, in the
// inspector.
typedef struct Sparks {
    BBEntityHandle entity;
} Sparks;

static const Sparks *current;

void sparks_burst(BBVec3 position, BBVec4 color, int count) {
    if (current != NULL) {
        bamboo_particle_emitter_component_api_emit_at(
            current->entity,
            position,
            count,
            color,
            bamboo_particle_emitter_component_api_texture_rect_default()
        );
    }
}

static void sparks_start(void *instance) {
    current = instance;
}

static void sparks_shutdown(void *instance) {
    if (current == instance) {
        current = NULL;
    }
}

PANDA_SCRIPT(Sparks) {
    script->order = -1;
    script->methods.start = sparks_start;
    script->methods.shutdown = sparks_shutdown;
}
