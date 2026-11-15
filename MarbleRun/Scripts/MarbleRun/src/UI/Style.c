#include "Style.h"

PULabel *style_label(const char *text, float size, PUFontWeight weight, PUColor color) {
    PULabel *label = pandaui_label_create_with_text(PANDA_STRING(text));
    PUThemeColor *painted = pandaui_theme_color_create_with_color(color);
    pandaui_label_set_font(label, pandaui_font_system_font(size, weight));
    pandaui_label_set_text_color(label, painted);
    pandaui_label_set_text_alignment(label, PU_TEXT_ALIGNMENT_CENTER);
    pandaui_theme_color_release(painted);
    return label;
}

void style_plate(PUView *view, PUColor color, float radius) {
    PUThemeColor *painted = pandaui_theme_color_create_with_color(color);
    pandaui_layer_set_background_color(view, painted);
    pandaui_layer_set_corner_radius(view, radius);
    pandaui_theme_color_release(painted);
}

// How a button looks in one of its states.
static PUButtonAppearanceState *button_state(PUColor fill, float shade, PUColor text) {
    PUThemeColor *ground = pandaui_theme_color_create_with_color(fill);
    PUThemeColor *shaded = pandaui_theme_color_with_shade(ground, shade);
    PUThemeColor *title = pandaui_theme_color_create_with_color(text);
    PULayerStyle *layer = pandaui_layer_style_create();
    PUButtonAppearanceState *state = pandaui_button_appearance_state_create();
    pandaui_layer_style_set_background(layer, shaded);
    pandaui_button_appearance_state_set_layer(state, layer);
    pandaui_button_appearance_state_set_title_color(state, title);
    pandaui_layer_style_release(layer);
    pandaui_theme_color_release(title);
    pandaui_theme_color_release(shaded);
    pandaui_theme_color_release(ground);
    return state;
}

PUButton *
style_button(const char *title, float size, PUColor fill, PUColor text, PUButtonCallback pressed) {
    PUButtonAppearance *look = pandaui_button_default_appearance(PU_BUTTON_STYLE_NEUTRAL);
    PUButtonAppearanceState *normal = button_state(fill, 0, text);
    PUButtonAppearanceState *hovered = button_state(fill, 0.08f, text);
    PUButtonAppearanceState *held = button_state(fill, -0.1f, text);
    pandaui_button_appearance_set_normal(look, normal);
    pandaui_button_appearance_set_focused(look, normal);
    pandaui_button_appearance_set_hovered(look, hovered);
    pandaui_button_appearance_set_highlighted(look, held);
    pandaui_button_appearance_set_font(look, pandaui_font_bold_system_font(size));
    pandaui_button_appearance_set_padding(
        look, (PUEdgeInsets){size * 0.7f, size, size * 0.7f, size}
    );
    pandaui_button_appearance_set_corner_radius(look, pandaui_corner_radii_create(size * 0.8f));
    pandaui_button_appearance_set_border_width(look, 0);
    pandaui_button_appearance_set_min_height(look, size * 2.4f);

    PUButton *button = pandaui_button_create_with_title(PANDA_STRING(title));
    pandaui_button_set_appearance(button, look);
    pandaui_button_set_on_click(button, pressed);
    pandaui_button_appearance_state_release(normal);
    pandaui_button_appearance_state_release(hovered);
    pandaui_button_appearance_state_release(held);
    pandaui_button_appearance_release(look);
    return button;
}
