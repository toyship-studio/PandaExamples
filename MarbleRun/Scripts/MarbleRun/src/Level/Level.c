#include "Level.h"

#include "Camera/FollowCamera.h"
#include "Effects/Sounds.h"
#include "Marble/Marble.h"
#include "Math/Vec.h"
#include "Records.h"
#include "Track/Path.h"
#include "UI/Screen.h"

#include <stdlib.h>

// One of a level: counts its time and its gems, brings a fallen marble back, ends at the goal. The
// entity it is on is called as the level is.
typedef struct Level {
    BBEntityHandle entity;
    // The levels of the game in their order, and the place of this one among them.
    PANDA_LIST(BBWorldHandle) levels;
    int32_t number;
    // How far under the track the marble falls before it comes back.
    float depth;

    Run run;
    bool started;
    bool over;
    BBVec3 checkpoint;
    Screen screen;
} Level;

static Level *current;

void level_take_gem(void) {
    if (current != NULL) {
        // The gems of a level are a tune: each is a note higher than the one before it.
        sound_play(SOUND_GEM, 0.7f, sound_note(current->run.gems));
        current->run.gems++;
        screen_show_gems(&current->screen, current->run);
    }
}

void level_reach_checkpoint(BBVec3 place) {
    if (current != NULL) {
        current->checkpoint = place;
    }
}

void level_say(const char *text) {
    if (current != NULL) {
        screen_say(&current->screen, text);
    }
}

bool level_is_over(void) {
    return current != NULL && current->over;
}

void level_finish(void) {
    Level *self = current;
    if (self == NULL || self->over) {
        return;
    }
    self->over = true;
    const Run best = records_better(self->number, self->run);
    sound_play(SOUND_GOAL, 0.8f, 1);
    screen_finish(&self->screen, self->run, best, self->number + 1 < (int32_t)self->levels.count);
}

// A level starts anew by being loaded anew: every thing on the track is back where the world has
// it.
static void open_level(void *context, int32_t number) {
    const Level *self = context;
    if (number >= 0 && number < (int32_t)self->levels.count) {
        bamboo_world_api_load(self->levels.items[number]);
    }
}

static void bring_back(Level *self) {
    sound_play(SOUND_FALL, 0.6f, 1);
    marble_place(self->checkpoint);
    follow_camera_jump();
    screen_flash(&self->screen);
}

static void level_start(void *instance) {
    Level *self = instance;
    current = self;
    self->checkpoint = bamboo_transform_component_api_get_position(marble_entity());
    BBEntityHandleList gems = bamboo_world_api_find_all_by_tag(PANDA_TEXT("Gem"));
    self->run.allGems = (int)gems.count;
    bamboo_list_release(gems.items);

    screen_create(
        &self->screen, (LevelPicker){self, open_level, self->number, (int)self->levels.count}
    );
    screen_show_gems(&self->screen, self->run);
    BBString name = bamboo_entity_api_get_name(self->entity);
    screen_say(&self->screen, name.bytes);
    bamboo_string_release(name);
}

static void read_keys(Level *self) {
    if (bamboo_input_is_key_just_pressed(BB_KEY_R)) {
        open_level(self, self->number);
    }
    for (int32_t number = 0; number < (int32_t)self->levels.count; number++) {
        if (bamboo_input_is_key_just_pressed((BBKey)(BB_KEY_KEY_1 + number))) {
            open_level(self, number);
        }
    }
    if (self->over && bamboo_input_is_key_just_pressed(BB_KEY_ENTER)) {
        open_level(self, self->number + 1);
    }
}

static void level_update(void *instance, float delta_time) {
    Level *self = instance;
    read_keys(self);
    const BBVec3 marble = bamboo_transform_component_api_get_position(marble_entity());
    if (marble.y < path_at(path_nearest(marble)).y - self->depth && !self->over) {
        bring_back(self);
    }
    // The clock waits for the marble to set off.
    self->started |= vec_distance(marble, self->checkpoint) > 0.6f;
    if (self->started && !self->over) {
        self->run.seconds += delta_time;
    }
    screen_show_time(&self->screen, self->run.seconds);
}

static void level_shutdown(void *instance) {
    Level *self = instance;
    screen_release(&self->screen);
    if (current == self) {
        current = NULL;
    }
}

PANDA_SCRIPT(Level) {
    PANDA_LIST_FIELD(levels, WORLD);
    PANDA_FIELD(number, INTEGER);
    PANDA_FIELD(depth, FLOAT);
    script->order = 1;
    script->methods.start = level_start;
    script->methods.update = level_update;
    script->methods.shutdown = level_shutdown;
}
