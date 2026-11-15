//! A word over the arena: READY, GUN UP, PAUSED.

const panda = @import("panda");
const c = panda.c;
const style = @import("style.zig");
const ui = @import("ui.zig");
const Banner = @This();

view: ?*c.PUView = null,
label: ?*c.PULabel = null,

pub fn create(self: *Banner) void {
    self.view = ui.layer();
    self.label = style.label("", 40, style.white);
    c.pandaui_layout_set_align_items(self.view, c.PU_ALIGN_CENTER);
    // In the upper third: the ship is in the middle.
    c.pandaui_layout_set_padding_edge(self.view, c.PU_EDGE_TOP, 150);
    ui.add(self.view, self.label);
    ui.atOnce(self.label, small);
}

/// It goes by itself.
pub fn say(self: *Banner, text: []const u8, color: c.PUColor) void {
    self.hold(text, color);
    ui.fade(self.label, 0.4, 1.1, gone);
}

/// It stays until the next word.
pub fn hold(self: *Banner, text: []const u8, color: c.PUColor) void {
    panda.call(c.pandaui_label_set_text, .{ self.label, text });
    style.paint(self.label, color);
    ui.atOnce(self.label, small);
    ui.spring(self.label, large);
}

fn small(view: ?*anyopaque) callconv(.c) void {
    c.pandaui_view_set_alpha(@ptrCast(view), 0);
    c.pandaui_view_set_scale(@ptrCast(view), 0.5);
}

fn large(view: ?*anyopaque) callconv(.c) void {
    c.pandaui_view_set_alpha(@ptrCast(view), 1);
    c.pandaui_view_set_scale(@ptrCast(view), 1);
}

fn gone(view: ?*anyopaque) callconv(.c) void {
    c.pandaui_view_set_alpha(@ptrCast(view), 0);
}

pub fn release(self: *Banner) void {
    ui.release(self.label);
    ui.release(self.view);
}
