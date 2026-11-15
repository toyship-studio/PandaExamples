//! Two thumbs on a screen: the left half is a stick that flies the ship, the right half a stick
//! that shoots. A stick stands where its finger came down. The ring in the corner is the bomb.

const panda = @import("panda");
const c = panda.c;
const vec = @import("../math/vec.zig");
const Order = @import("Order.zig");
const Thumbs = @This();

/// How far a finger goes from the middle of its stick for all of it, in points.
pub const reach = 52;
pub const bomb_radius = 34;

pub const Stick = struct {
    finger: i32 = 0, // 0 — nobody holds it
    middle: vec.Vec = vec.zero,
    /// From the middle, no longer than 1.
    lean: vec.Vec = vec.zero,

    fn follow(self: *Stick, touch: c.BBInputTouch) void {
        self.lean = vec.limited(vec.times(at(touch) - self.middle, 1.0 / @as(f32, reach)), 1);
    }
};

move: Stick = .{},
fire: Stick = .{},
/// The newest finger that was looked at: their numbers only grow.
newest: i32 = 0,
/// Somebody plays with fingers: the ring of the bomb is shown.
used: bool = false,

/// Whether there are fingers on the screen: they are read instead of the mouse.
pub fn read(self: *Thumbs, order: *Order) bool {
    var held: [2]bool = .{ false, false };
    const count = c.bamboo_input_touch_count();
    for (0..@intCast(count)) |index| {
        const touch = c.bamboo_input_get_touch(@intCast(index));
        if (touch.id > self.newest) self.comesDown(touch, order);
        for ([_]*Stick{ &self.move, &self.fire }, &held) |stick, *holds| {
            if (stick.finger != touch.id) continue;
            stick.follow(touch);
            holds.* = true;
        }
    }
    if (!held[0]) self.move = .{};
    if (!held[1]) self.fire = .{};
    order.move += self.move.lean;
    // A finger that only lies there does not aim yet.
    if (vec.length(self.fire.lean) > 0.25) order.fire += self.fire.lean;
    return count > 0;
}

fn comesDown(self: *Thumbs, touch: c.BBInputTouch, order: *Order) void {
    self.newest = touch.id;
    self.used = true;
    if (vec.distance(at(touch), bombPlace()) < bomb_radius * 1.3) {
        order.bomb = true;
        return;
    }
    const left = touch.x < @as(f32, @floatFromInt(c.bamboo_application_api_get_width())) / 2;
    const stick = if (left) &self.move else &self.fire;
    if (stick.finger == 0) stick.* = .{ .finger = touch.id, .middle = at(touch) };
}

/// The middle of the ring of the bomb, in points of the screen.
pub fn bombPlace() vec.Vec {
    const width: f32 = @floatFromInt(c.bamboo_application_api_get_width());
    const height: f32 = @floatFromInt(c.bamboo_application_api_get_height());
    return .{ width - 74, height - 210 };
}

fn at(touch: c.BBInputTouch) vec.Vec {
    return .{ touch.x, touch.y };
}
