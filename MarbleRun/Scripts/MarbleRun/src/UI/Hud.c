#include "Hud.h"

#include "Style.h"
#include "Ui.h"

#include <math.h>

static const float MARGIN = 20;

// A dark plate with a small word and what it names.
static PULabel *create_counter(PUView *screen, const char *name, float left, float right) {
    PUStackView *plate = pandaui_stack_view_horizontal(10);
    PUView *view = pandaui_as_view(plate);
    pandaui_stack_view_set_alignment(plate, PU_ALIGN_CENTER);
    pandaui_layout_set_padding_insets(view, (PUEdgeInsets){10, 16, 10, 16});
    style_plate(view, GLASS, 20);
    ui_pin(view, left, MARGIN, right, NAN);

    PULabel *value = style_label("", 20, PU_FONT_WEIGHT_BOLD, WHITE);
    ui_give(plate, style_label(name, 12, PU_FONT_WEIGHT_MEDIUM, (PUColor){1, 1, 1, 0.7f}));
    ui_add(plate, value);
    ui_give(screen, plate);
    return value;
}

// The keys, for a player who has them: a phone shows its stick instead.
static PUView *create_hint(PUView *screen) {
    PULabel *hint = style_label(
        "W A S D  roll      Space  jump      R  again", 14, PU_FONT_WEIGHT_MEDIUM, WHITE
    );
    PUView *view = pandaui_as_view(hint);
    PUView *line = ui_layer();
    pandaui_layout_set_padding_insets(view, (PUEdgeInsets){9, 18, 9, 18});
    style_plate(view, GLASS, 17);
    pandaui_layout_set_align_items(line, PU_ALIGN_CENTER);
    pandaui_layout_set_justify_content(line, PU_JUSTIFY_END);
    pandaui_layout_set_padding(line, MARGIN);
    ui_give(line, hint);
    ui_add(screen, line);
    return line;
}

static void fade(void *view) {
    pandaui_view_set_alpha(view, 0);
}

void hud_create(Hud *hud, PUView *screen, const LevelPicker *picker) {
    hud->time = create_counter(screen, "TIME", MARGIN, NAN);
    hud->gems = create_counter(screen, "GEMS", NAN, MARGIN);

    PUView *top = pandaui_view_create();
    ui_pin(top, 0, MARGIN, 0, NAN);
    pandaui_layout_set_align_items(top, PU_ALIGN_CENTER);
    ui_give(top, level_picker_create(picker));
    ui_give(screen, top);

    hud->hint = create_hint(screen);
    ui_animate(hud->hint, 1, 7, fade);
}

void hud_show_time(Hud *hud, float seconds) {
    const int tenths = (int)(seconds * 10);
    ui_print(hud->time, "%d:%02d.%d", tenths / 600, tenths / 10 % 60, tenths % 10);
}

static void grow(void *view) {
    pandaui_view_set_scale(view, 1.25f);
}

static void settle(void *view) {
    pandaui_view_set_scale(view, 1);
}

void hud_show_gems(Hud *hud, Run run) {
    ui_print(hud->gems, "%d / %d", run.gems, run.allGems);
    if (run.gems > 0) {
        ui_at_once(pandaui_as_view(hud->gems), grow);
        ui_spring(pandaui_as_view(hud->gems), 0, settle);
    }
}

void hud_release(Hud *hud) {
    ui_release(hud->time);
    ui_release(hud->gems);
    ui_release(hud->hint);
}
