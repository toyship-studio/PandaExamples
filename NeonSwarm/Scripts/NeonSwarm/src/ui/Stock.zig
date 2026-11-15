//! The ships and the bombs that are left, as small drawings: a view that draws itself. A view of
//! one's own is a table of methods and what they are given — here the numbers it shows.

const c = @import("panda").c;
const style = @import("style.zig");
const Stock = @This();

const step = 24; // points from one drawing to the next

ships: u8 = 0,
bombs: u8 = 0,
view: ?*c.PUView = null,

const methods: c.PUViewMethods = .{ .draw = draw, .intrinsic_content_size = size };

/// The view keeps a pointer to `self`: it stays where it is for as long as the view lives.
pub fn create(self: *Stock) void {
    self.view = c.pandaui_view_create_with_methods(&methods, self, null);
}

pub fn show(self: *Stock, ships: u8, bombs: u8) void {
    if (ships == self.ships and bombs == self.bombs) return;
    self.ships = ships;
    self.bombs = bombs;
    c.pandaui_view_set_needs_display(self.view);
}

fn size(_: ?*anyopaque, _: ?*c.PUView) callconv(.c) c.PUSize {
    return .{ .width = 6 * step, .height = 2 * step + 6 };
}

fn draw(context: ?*anyopaque, view: ?*c.PUView, bounds: c.PURect) callconv(.c) void {
    const self: *Stock = @ptrCast(@alignCast(context));
    const canvas = c.pandaui_view_get_context(view);
    const right = bounds.origin.x + bounds.size.width - step / 2;
    const top = bounds.origin.y + step / 2;
    for (0..self.ships) |index| drawShip(canvas, right - step * @as(f32, @floatFromInt(index)), top);
    for (0..self.bombs) |index| drawBomb(canvas, right - step * @as(f32, @floatFromInt(index)), top + step + 4);
}

/// The outline of the ship: the same corners as its model has.
fn drawShip(canvas: ?*c.PUContext, x: f32, y: f32) void {
    const corners = [_][2]f32{ .{ 0, -9 }, .{ 3.2, -1.5 }, .{ 7.6, 6 }, .{ 0, 3.2 }, .{ -7.6, 6 }, .{ -3.2, -1.5 } };
    for (corners, 0..) |from, index| {
        const to = corners[(index + 1) % corners.len];
        c.pandaui_ui_renderer_draw_line(canvas, .{ .x = x + from[0], .y = y + from[1] }, .{ .x = x + to[0], .y = y + to[1] }, 1.8, style.cyan);
    }
}

fn drawBomb(canvas: ?*c.PUContext, x: f32, y: f32) void {
    const ring: c.PURect = .{ .origin = .{ .x = x - 7, .y = y - 7 }, .size = .{ .width = 14, .height = 14 } };
    const core: c.PURect = .{ .origin = .{ .x = x - 2.5, .y = y - 2.5 }, .size = .{ .width = 5, .height = 5 } };
    c.pandaui_ui_renderer_draw_rounded_rect_border(canvas, ring, c.pandaui_corner_radii_create(7), 1.8, style.pink);
    c.pandaui_ui_renderer_draw_rounded_rect(canvas, core, c.pandaui_corner_radii_create(2.5), style.pink);
}
