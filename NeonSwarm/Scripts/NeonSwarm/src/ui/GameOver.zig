//! The end of a game: the points, and whether they are a record.

const c = @import("panda").c;
const style = @import("style.zig");
const ui = @import("ui.zig");
const GameOver = @This();

view: ?*c.PUView = null,
points: ?*c.PULabel = null,
record: ?*c.PULabel = null,

pub fn create(self: *GameOver) void {
    self.view = ui.layer();
    c.pandaui_layout_set_align_items(self.view, c.PU_ALIGN_CENTER);
    c.pandaui_layout_set_justify_content(self.view, c.PU_JUSTIFY_CENTER);
    c.pandaui_layout_set_gap(self.view, 12);
    self.points = style.label("", 54, style.white);
    self.record = style.label("", 20, style.lime);
    ui.give(self.view, style.label("GAME OVER", 30, style.pink));
    ui.add(self.view, self.points);
    ui.add(self.view, self.record);
    ui.give(self.view, style.label("ENTER OR TAP  ONCE MORE", 14, style.pale));
    c.pandaui_view_set_hidden(self.view, true);
}

pub fn show(self: *GameOver, points: u64, record: u64) void {
    var room: [32]u8 = undefined;
    ui.print(self.points, "{s}", .{style.number(&room, points)});
    if (points > record) {
        ui.print(self.record, "A NEW RECORD", .{});
    } else {
        ui.print(self.record, "BEST  {s}", .{style.number(&room, record)});
    }
    c.pandaui_view_set_hidden(self.view, false);
    ui.atOnce(self.view, below);
    ui.spring(self.view, inPlace);
}

pub fn hide(self: *GameOver) void {
    c.pandaui_view_set_hidden(self.view, true);
}

fn below(view: ?*anyopaque) callconv(.c) void {
    c.pandaui_view_set_alpha(@ptrCast(view), 0);
    c.pandaui_view_set_scale(@ptrCast(view), 0.7);
}

fn inPlace(view: ?*anyopaque) callconv(.c) void {
    c.pandaui_view_set_alpha(@ptrCast(view), 1);
    c.pandaui_view_set_scale(@ptrCast(view), 1);
}

pub fn release(self: *GameOver) void {
    ui.release(self.points);
    ui.release(self.record);
    ui.release(self.view);
}
