//! What is seen of the two sticks: a ring where a finger came down and a knob under it, and the
//! ring of the bomb. It only draws — the fingers are read by controls/Thumbs.zig.

const c = @import("panda").c;
const style = @import("style.zig");
const ui = @import("ui.zig");
const vec = @import("../math/vec.zig");
const Thumbs = @import("../controls/Thumbs.zig");

const methods: c.PUViewMethods = .{ .draw = draw, .update = update };

pub fn create(thumbs: *const Thumbs) ?*c.PUView {
    const view = c.pandaui_view_create_with_methods(&methods, @constCast(thumbs), null);
    ui.pin(view, .{ .left = 0, .top = 0, .right = 0, .bottom = 0 });
    c.pandaui_view_set_user_interaction_enabled(view, false);
    return view;
}

fn update(_: ?*anyopaque, view: ?*c.PUView, _: f64) callconv(.c) void {
    c.pandaui_view_set_needs_display(view);
}

fn draw(context: ?*anyopaque, view: ?*c.PUView, _: c.PURect) callconv(.c) void {
    const thumbs: *const Thumbs = @ptrCast(@alignCast(context));
    if (!thumbs.used) return;
    const canvas = c.pandaui_view_get_context(view);
    for ([_]*const Thumbs.Stick{ &thumbs.move, &thumbs.fire }, [_]c.PUColor{ style.cyan, style.pink }) |stick, color| {
        if (stick.finger == 0) continue;
        ring(canvas, stick.middle, Thumbs.reach + 14, faint(color, 0.5));
        disc(canvas, stick.middle + vec.times(stick.lean, Thumbs.reach), 24, faint(color, 0.55));
    }
    ring(canvas, Thumbs.bombPlace(), Thumbs.bomb_radius, faint(style.pink, 0.8));
    disc(canvas, Thumbs.bombPlace(), 10, faint(style.pink, 0.8));
}

fn faint(color: c.PUColor, alpha: f32) c.PUColor {
    return .{ .r = color.r, .g = color.g, .b = color.b, .a = alpha };
}

fn square(middle: vec.Vec, radius: f32) c.PURect {
    return .{ .origin = .{ .x = middle[0] - radius, .y = middle[1] - radius }, .size = .{ .width = 2 * radius, .height = 2 * radius } };
}

fn ring(canvas: ?*c.PUContext, middle: vec.Vec, radius: f32, color: c.PUColor) void {
    c.pandaui_ui_renderer_draw_rounded_rect_border(canvas, square(middle, radius), c.pandaui_corner_radii_create(radius), 2, color);
}

fn disc(canvas: ?*c.PUContext, middle: vec.Vec, radius: f32, color: c.PUColor) void {
    c.pandaui_ui_renderer_draw_rounded_rect(canvas, square(middle, radius), c.pandaui_corner_radii_create(radius), color);
}
