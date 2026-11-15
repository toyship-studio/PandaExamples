//! The interface of the game: its parts one over the other, inside of the safe area of the screen.

const c = @import("panda").c;
const ui = @import("ui.zig");
const Banner = @import("Banner.zig");
const GameOver = @import("GameOver.zig");
const Hud = @import("Hud.zig");
const Thumbs = @import("../controls/Thumbs.zig");
const ThumbsView = @import("ThumbsView.zig");
const Title = @import("Title.zig");
const Screen = @This();

hud: Hud = .{},
banner: Banner = .{},
title: Title = .{},
over: GameOver = .{},

/// The parts keep pointers into `self`: it stays where it is until `release`.
pub fn create(self: *Screen, thumbs: *const Thumbs) void {
    self.hud.create();
    self.banner.create();
    self.title.create();
    self.over.create();

    const safe = c.pandaui_safe_area_view_create();
    defer ui.release(safe);
    for ([_]?*c.PUView{ self.hud.view, self.banner.view, self.title.view, self.over.view }) |part| ui.add(safe, part);
    // The fingers are where they are, also under a notch: over the whole window.
    const root = c.pandaui_view_create();
    defer ui.release(root);
    c.pandaui_layout_set_flex_grow(ui.view(safe), 1);
    ui.add(root, safe);
    ui.give(root, ThumbsView.create(thumbs));
    give(root);
}

/// The title has the screen to itself.
pub fn showTitle(self: *Screen, visible: bool, record: u64) void {
    self.title.show(visible, record);
    c.pandaui_view_set_hidden(self.hud.view, visible);
}

pub fn release(self: *Screen) void {
    give(null);
    self.hud.release();
    self.banner.release();
    self.title.release();
    self.over.release();
}

/// The window of the game is given a view to show, or none.
fn give(root: ?*c.PUView) void {
    const window = c.pandaui_window_main();
    defer c.pandaui_window_release(window);
    c.pandaui_window_set_root_view(window, root);
}
