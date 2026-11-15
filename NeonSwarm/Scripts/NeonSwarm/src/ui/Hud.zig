//! The numbers over the game: the points and what they are multiplied by on the left, the record and
//! what is left on the right.

const c = @import("panda").c;
const style = @import("style.zig");
const ui = @import("ui.zig");
const Score = @import("../game/Score.zig");
const Stock = @import("Stock.zig");
const Hud = @This();

view: ?*c.PUView = null,
points: ?*c.PULabel = null,
multiplier: ?*c.PULabel = null,
record: ?*c.PULabel = null,
stock: Stock = .{},
shown: Score = .{ .points = 1, .multiplier = 0 },

pub fn create(self: *Hud) void {
    self.view = ui.layer();
    self.points = style.label("0", 34, style.white);
    self.multiplier = style.label("x 1", 20, style.lime);
    self.record = style.label("0", 18, style.white);
    self.stock.create();
    // It grows from its left edge: the numbers stay in line.
    c.pandaui_view_set_transform_anchor(ui.view(self.multiplier), .{ .x = 0, .y = 0.5 });

    const left = column(c.PU_ALIGN_START);
    ui.pin(left, .{ .left = 22, .top = 16 });
    ui.add(left, self.points);
    ui.add(left, self.multiplier);
    ui.give(self.view, left);

    const right = column(c.PU_ALIGN_END);
    ui.pin(right, .{ .right = 22, .top = 18 });
    ui.give(right, style.label("BEST", 12, style.pale));
    ui.add(right, self.record);
    ui.add(right, self.stock.view);
    ui.give(self.view, right);
}

fn column(alignment: c.PUAlign) ?*c.PUStackView {
    const made = c.pandaui_stack_view_vertical(2);
    c.pandaui_stack_view_set_alignment(made, alignment);
    return made;
}

/// Only what has changed is written anew: a text that is set is laid out.
pub fn show(self: *Hud, score: *const Score, record: u64) void {
    var room: [32]u8 = undefined;
    if (score.points != self.shown.points) {
        ui.print(self.points, "{s}", .{style.number(&room, score.points)});
        ui.print(self.record, "{s}", .{style.number(&room, @max(record, score.points))});
    }
    if (score.multiplier != self.shown.multiplier) {
        ui.print(self.multiplier, "x {d}", .{score.multiplier});
        ui.atOnce(self.multiplier, grown);
        ui.spring(self.multiplier, settled);
    }
    self.stock.show(score.ships, score.bombs);
    self.shown = score.*;
}

fn grown(view: ?*anyopaque) callconv(.c) void {
    c.pandaui_view_set_scale(@ptrCast(view), 1.3);
}

fn settled(view: ?*anyopaque) callconv(.c) void {
    c.pandaui_view_set_scale(@ptrCast(view), 1);
}

pub fn release(self: *Hud) void {
    ui.release(self.points);
    ui.release(self.multiplier);
    ui.release(self.record);
    ui.release(self.stock.view);
    ui.release(self.view);
}
