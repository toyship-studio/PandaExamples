//! What the screens of the game are written with. The interface is the C form of PandaUI
//! (`panda.c`): a reference is released by hand, a color of the interface and an animation too.
//! These few lines keep a screen about the screen.

const std = @import("std");
const panda = @import("panda");
const c = panda.c;

/// A reference to any class of views as a reference to a view.
pub fn view(object: anytype) ?*c.PUView {
    return panda.as(c.PUView, object);
}

pub fn add(parent: anytype, child: anytype) void {
    c.pandaui_view_add_subview(view(parent), view(child));
}

/// Lets go of the reference a view was made with: what holds the view — its superview, the
/// window — keeps it alive from here.
pub fn release(object: anytype) void {
    c.pandaui_view_release(view(object));
}

/// Adds a view that was just made and lets go of it: the parent is its only owner.
pub fn give(parent: anytype, child: anytype) void {
    add(parent, child);
    release(child);
}

/// The text of a label, written as `std.fmt` writes it: as much of it as there is room for.
pub fn print(target: ?*c.PULabel, comptime format: []const u8, arguments: anytype) void {
    var room: [256]u8 = undefined;
    const text = std.fmt.bufPrint(&room, format, arguments) catch &room;
    panda.call(c.pandaui_label_set_text, .{ target, text });
}

/// How far a view is from the edges of its parent; an edge that is left out is free.
pub const Edges = struct { left: ?f32 = null, top: ?f32 = null, right: ?f32 = null, bottom: ?f32 = null };

pub fn pin(target: anytype, edges: Edges) void {
    c.pandaui_layout_set_position_type(view(target), c.PU_POSITION_TYPE_ABSOLUTE);
    const places = [_]?f32{ edges.left, edges.top, edges.right, edges.bottom };
    const sides = [_]c.PUEdge{ c.PU_EDGE_LEFT, c.PU_EDGE_TOP, c.PU_EDGE_RIGHT, c.PU_EDGE_BOTTOM };
    for (places, sides) |place, side| {
        if (place) |points| c.pandaui_layout_set_position(view(target), side, c.pandaui_length_points(points));
    }
}

/// A view over the whole of its parent that lets the pointer through.
pub fn layer() ?*c.PUView {
    const made = c.pandaui_view_create();
    pin(made, .{ .left = 0, .top = 0, .right = 0, .bottom = 0 });
    c.pandaui_view_set_user_interaction_enabled(made, false);
    return made;
}

const Change = fn (?*anyopaque) callconv(.c) void;

/// Runs a change of a view at once, also inside another animation.
pub fn atOnce(target: anytype, change: *const Change) void {
    c.pandaui_without_animation(.{ .context = view(target), .invoke = change });
}

pub fn spring(target: anytype, change: *const Change) void {
    run(c.pandaui_animation_spring(0.4, 0.4), 0, target, change);
}

pub fn fade(target: anytype, seconds: f32, after: f32, change: *const Change) void {
    run(c.pandaui_animation_ease_out(seconds), after, target, change);
}

fn run(animation: ?*c.PUAnimation, after: f32, target: anytype, change: *const Change) void {
    const later = c.pandaui_animation_delayed(animation, after);
    c.pandaui_animate(later, .{ .context = view(target), .invoke = change }, .{});
    c.pandaui_animation_release(later);
    c.pandaui_animation_release(animation);
}
