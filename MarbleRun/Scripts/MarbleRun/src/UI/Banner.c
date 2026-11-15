#include "Banner.h"

#include "Style.h"
#include "Ui.h"

PULabel *banner_create(PUView *screen) {
    PULabel *banner = style_label("", 44, PU_FONT_WEIGHT_BOLD, WHITE);
    PUThemeColor *dark =
        pandaui_theme_color_create_with_color((PUColor){0.09f, 0.11f, 0.24f, 0.5f});
    PUTextShadow *shadow = pandaui_text_shadow_create_with_offset_color((PUPoint){0, 2}, dark);
    pandaui_label_set_text_shadow(banner, shadow);
    pandaui_text_shadow_release(shadow);
    pandaui_theme_color_release(dark);

    // In the upper third: the marble is in the middle of the screen.
    PUView *line = ui_layer();
    pandaui_layout_set_align_items(line, PU_ALIGN_CENTER);
    pandaui_layout_set_padding_edge(line, PU_EDGE_TOP, 110);
    pandaui_view_set_alpha(pandaui_as_view(banner), 0);
    ui_add(line, banner);
    ui_give(screen, line);
    return banner;
}

static void before(void *view) {
    pandaui_view_set_alpha(view, 0);
    pandaui_view_set_scale(view, 0.6f);
}

static void come(void *view) {
    pandaui_view_set_alpha(view, 1);
    pandaui_view_set_scale(view, 1);
}

static void go(void *view) {
    pandaui_view_set_alpha(view, 0);
}

void banner_say(PULabel *banner, const char *text) {
    PUView *view = pandaui_as_view(banner);
    pandaui_label_set_text(banner, PANDA_STRING(text));
    ui_at_once(view, before);
    ui_spring(view, 0, come);
    ui_animate(view, 0.5f, 1.6f, go);
}
