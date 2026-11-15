#include "LevelPicker.h"

#include "Style.h"
#include "Ui.h"

#include <stdio.h>
#include <stdlib.h>

// What a button of the row is given: the row and its own number in it.
typedef struct Choice {
    const LevelPicker *picker;
    int32_t number;
} Choice;

static void pressed(void *context, PUButton *button) {
    const Choice *choice = context;
    (void)button;
    choice->picker->open(choice->picker->level, choice->number);
}

static PUButton *create_button(const LevelPicker *picker, int32_t number) {
    Choice *choice = malloc(sizeof(Choice));
    *choice = (Choice){picker, number};
    char title[8];
    snprintf(title, sizeof(title), "%d", (int)number + 1);
    const bool current = number == picker->current;
    // The button owns its choice: `free` is called with it when the button goes.
    const PUButtonCallback open = {.context = choice, .invoke = pressed, .release = free};
    PUButton *button =
        style_button(title, 15, current ? PAPER : GLASS, current ? INK : WHITE, open);
    pandaui_layout_set_width(pandaui_as_view(button), pandaui_length_points(40));
    pandaui_layout_set_height(pandaui_as_view(button), pandaui_length_points(40));
    pandaui_layer_set_corner_radius(pandaui_as_view(button), 20);
    return button;
}

PUView *level_picker_create(const LevelPicker *picker) {
    PUStackView *row = pandaui_stack_view_horizontal(8);
    for (int32_t number = 0; number < picker->count; number++) {
        ui_give(row, create_button(picker, number));
    }
    return pandaui_as_view(row);
}
