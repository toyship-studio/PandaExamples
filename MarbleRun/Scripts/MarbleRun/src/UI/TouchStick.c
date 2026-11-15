#include "TouchStick.h"

#include "Ui.h"

#include <math.h>

// The way of the knob from the middle, in points.
static const float REACH = 56;

// The fingers of now. The view only draws them.
static struct {
    // The finger on the stick, 0 when there is none, and where it came down.
    int32_t finger;
    PUPoint middle;
    PUPoint knob;
    // The latest finger that jumped: the ids only grow.
    int32_t jumped;
} state;

static void hold(BBInputTouch touch) {
    const float x = touch.x - state.middle.x;
    const float y = touch.y - state.middle.y;
    const float length = hypotf(x, y);
    const float kept = length > REACH ? REACH / length : 1;
    state.knob = (PUPoint){x * kept, y * kept};
}

TouchStick touch_stick_read(void) {
    const float half = (float)bamboo_application_api_get_width() / 2;
    TouchStick stick = {0};
    bool held = false;
    for (int32_t index = 0; index < bamboo_input_touch_count(); index++) {
        const BBInputTouch touch = bamboo_input_get_touch(index);
        if (touch.id == state.finger) {
            held = true;
        } else if (touch.x < half && state.finger == 0) {
            state.finger = touch.id;
            state.middle = (PUPoint){touch.x, touch.y};
            held = true;
        } else if (touch.x >= half && touch.id > state.jumped) {
            state.jumped = touch.id;
            stick.tapped = true;
        }
        if (touch.id == state.finger) {
            hold(touch);
        }
    }
    if (!held) {
        state.finger = 0;
        state.knob = (PUPoint){0};
    }
    stick.right = state.knob.x / REACH;
    stick.ahead = -state.knob.y / REACH;
    return stick;
}

static void circle(PUView *view, PUPoint middle, float radius, float alpha) {
    const PURect rect = {
        .origin = {middle.x - radius, middle.y - radius}, .size = {2 * radius, 2 * radius}
    };
    pandaui_ui_renderer_draw_rounded_rect(
        pandaui_view_get_context(view),
        rect,
        pandaui_corner_radii_create(radius),
        (PUColor){1, 1, 1, alpha}
    );
}

static void draw(void *self, PUView *view, PURect bounds) {
    (void)self, (void)bounds;
    if (state.finger != 0) {
        const PUPoint knob = {state.middle.x + state.knob.x, state.middle.y + state.knob.y};
        circle(view, state.middle, REACH + 14, 0.18f);
        circle(view, knob, 26, 0.6f);
    }
}

static void update(void *self, PUView *view, double delta_time) {
    (void)self, (void)delta_time;
    pandaui_view_set_needs_display(view);
}

PUView *touch_stick_create(void) {
    static const PUViewMethods methods = {.draw = draw, .update = update};
    PUView *view = pandaui_view_create_with_methods(&methods, NULL, NULL);
    ui_pin(view, 0, 0, 0, 0);
    pandaui_view_set_user_interaction_enabled(view, false);
    return view;
}
