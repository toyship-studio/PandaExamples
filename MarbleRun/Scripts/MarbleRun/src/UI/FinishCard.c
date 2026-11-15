#include "FinishCard.h"

#include "Style.h"
#include "Ui.h"

#include <stdio.h>

static void next_pressed(void *context, PUButton *button) {
    const LevelPicker *picker = context;
    (void)button;
    picker->open(picker->level, picker->current + 1);
}

static void again_pressed(void *context, PUButton *button) {
    const LevelPicker *picker = context;
    (void)button;
    picker->open(picker->level, picker->current);
}

// A number with its name under it.
static PUView *create_figure(const char *value, const char *name) {
    PUStackView *column = pandaui_stack_view_vertical(2);
    pandaui_stack_view_set_alignment(column, PU_ALIGN_CENTER);
    pandaui_layout_set_min_width(pandaui_as_view(column), pandaui_length_points(92));
    ui_give(column, style_label(value, 26, PU_FONT_WEIGHT_BOLD, INK));
    ui_give(column, style_label(name, 12, PU_FONT_WEIGHT_MEDIUM, PALE_INK));
    return pandaui_as_view(column);
}

static PUView *create_figures(Run run, Run best) {
    char time[16];
    char gems[16];
    char record[16];
    snprintf(time, sizeof(time), "%.1f s", run.seconds);
    snprintf(gems, sizeof(gems), "%d / %d", run.gems, run.allGems);
    snprintf(record, sizeof(record), "%.1f s", best.seconds);
    PUStackView *row = pandaui_stack_view_horizontal(12);
    ui_give(row, create_figure(time, "TIME"));
    ui_give(row, create_figure(gems, "GEMS"));
    ui_give(row, create_figure(record, "BEST"));
    return pandaui_as_view(row);
}

static PUView *create_buttons(const LevelPicker *picker, bool next) {
    PUStackView *row = pandaui_stack_view_horizontal(12);
    const PUButtonCallback again = {.context = (void *)picker, .invoke = again_pressed};
    const PUButtonCallback onward = {.context = (void *)picker, .invoke = next_pressed};
    ui_give(row, style_button("Again", 17, MIST, INK, again));
    if (next) {
        ui_give(row, style_button("Next level", 17, CORAL, WHITE, onward));
    }
    return pandaui_as_view(row);
}

static void below(void *card) {
    pandaui_view_set_alpha(card, 0);
    pandaui_view_set_scale(card, 0.8f);
}

static void in_place(void *card) {
    pandaui_view_set_alpha(card, 1);
    pandaui_view_set_scale(card, 1);
}

void finish_card_show(PUView *screen, const LevelPicker *picker, Run run, Run best, bool next) {
    PUStackView *card = pandaui_stack_view_vertical(22);
    PUView *view = pandaui_as_view(card);
    pandaui_stack_view_set_alignment(card, PU_ALIGN_CENTER);
    pandaui_layout_set_padding_insets(view, (PUEdgeInsets){28, 34, 28, 34});
    style_plate(view, PAPER, 30);
    pandaui_layer_set_shadow(
        view, (PUShadowStyle){.color = {0, 0, 0.1f, 0.3f}, .offset = {0, 12}, .radius = 36}
    );
    const char *title = run.gems == run.allGems ? "Every gem!" : "You made it!";
    ui_give(card, style_label(title, 30, PU_FONT_WEIGHT_BOLD, INK));
    ui_give_view(view, create_figures(run, best));
    ui_give_view(view, create_buttons(picker, next));

    // Under the plates of the HUD, above the ring that holds the marble.
    PUView *place = pandaui_view_create();
    ui_pin(place, 0, 84, 0, 0);
    pandaui_layout_set_align_items(place, PU_ALIGN_CENTER);
    ui_add(place, card);
    ui_give(screen, place);
    ui_at_once(view, below);
    ui_spring(view, 0.7f, in_place);
    pandaui_view_release(view);
}
