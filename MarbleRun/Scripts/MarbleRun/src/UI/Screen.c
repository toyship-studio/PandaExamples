#include "Screen.h"

#include "Banner.h"
#include "FinishCard.h"
#include "Style.h"
#include "TouchStick.h"
#include "Ui.h"

static void show(PUView *root) {
    PUWindow *window = pandaui_window_main();
    pandaui_window_set_root_view(window, root);
    pandaui_window_release(window);
}

static void clear(void *view) {
    pandaui_view_set_alpha(view, 0);
}

static void cover(void *view) {
    pandaui_view_set_alpha(view, 1);
}

void screen_create(Screen *screen, LevelPicker picker) {
    screen->picker = picker;
    screen->root = pandaui_view_create();
    screen->flash = ui_layer();
    style_plate(screen->flash, WHITE, 0);
    ui_add(screen->root, screen->flash);
    ui_give_view(screen->root, touch_stick_create());
    hud_create(&screen->hud, screen->root, &screen->picker);
    screen->banner = banner_create(screen->root);
    show(screen->root);
    // The world comes out of the white.
    screen_flash(screen);
}

void screen_release(Screen *screen) {
    // The buttons call the screen: they go before it does.
    show(NULL);
    hud_release(&screen->hud);
    ui_release(screen->banner);
    pandaui_view_release(screen->flash);
    pandaui_view_release(screen->root);
}

void screen_show_time(Screen *screen, float seconds) {
    hud_show_time(&screen->hud, seconds);
}

void screen_show_gems(Screen *screen, Run run) {
    hud_show_gems(&screen->hud, run);
}

void screen_say(Screen *screen, const char *text) {
    banner_say(screen->banner, text);
}

void screen_flash(Screen *screen) {
    ui_at_once(screen->flash, cover);
    ui_animate(screen->flash, 0.6f, 0, clear);
}

void screen_finish(Screen *screen, Run run, Run best, bool next) {
    finish_card_show(screen->root, &screen->picker, run, best, next);
}
