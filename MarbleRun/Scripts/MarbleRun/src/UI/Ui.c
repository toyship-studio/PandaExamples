#include "Ui.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>

void ui_give_view(PUView *parent, PUView *view) {
    pandaui_view_add_subview(parent, view);
    pandaui_view_release(view);
}

void ui_print(PULabel *label, const char *format, ...) {
    char text[256];
    va_list values;
    va_start(values, format);
    vsnprintf(text, sizeof(text), format, values);
    va_end(values);
    pandaui_label_set_text(label, PANDA_STRING(text));
}

PUView *ui_layer(void) {
    PUView *view = pandaui_view_create();
    ui_pin(view, 0, 0, 0, 0);
    pandaui_view_set_user_interaction_enabled(view, false);
    return view;
}

void ui_pin(PUView *view, float left, float top, float right, float bottom) {
    const float places[] = {left, top, right, bottom};
    static const PUEdge edges[] = {PU_EDGE_LEFT, PU_EDGE_TOP, PU_EDGE_RIGHT, PU_EDGE_BOTTOM};
    pandaui_layout_set_position_type(view, PU_POSITION_TYPE_ABSOLUTE);
    for (int index = 0; index < 4; index++) {
        if (!isnan(places[index])) {
            pandaui_layout_set_position(view, edges[index], pandaui_length_points(places[index]));
        }
    }
}

static void run(PUAnimation *animation, float after, PUView *view, void (*change)(void *view)) {
    PUAnimation *later = pandaui_animation_delayed(animation, after);
    pandaui_animate(later, (PUScopedCallback){.context = view, .invoke = change}, (PUCallback){0});
    pandaui_animation_release(later);
    pandaui_animation_release(animation);
}

void ui_animate(PUView *view, float seconds, float after, void (*change)(void *view)) {
    run(pandaui_animation_ease_out(seconds), after, view, change);
}

void ui_spring(PUView *view, float after, void (*change)(void *view)) {
    run(pandaui_animation_spring(0.45f, 0.35f), after, view, change);
}

void ui_at_once(PUView *view, void (*change)(void *view)) {
    pandaui_without_animation((PUScopedCallback){.context = view, .invoke = change});
}
