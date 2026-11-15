//! The ship of the player: it goes where it is told at once, but not without a little weight.

const panda = @import("panda");
const ease = @import("../math/ease.zig");
const vec = @import("../math/vec.zig");
const Arena = @import("../game/Arena.zig");
const Order = @import("../controls/Order.zig");
const Parts = @import("../game/Parts.zig");
const Vec = vec.Vec;
const Ship = @This();

pub const radius = 0.5;
const speed = 11.5; // m/s
const response = 9.0; // 1/s

entity: panda.Entity = 0,
place: Vec = vec.zero,
velocity: Vec = vec.zero,
heading: f32 = 0,
/// Seconds it cannot be hurt for: it has just come.
safe: f32 = 0,

pub fn arrive(self: *Ship, part: panda.c.BBWorldHandle) void {
    self.* = .{ .entity = Parts.make(part, vec.zero, 0), .safe = 2.5 };
}

pub fn leave(self: *Ship) void {
    if (self.isHere()) panda.c.bamboo_world_api_destroy_entity(self.entity);
    self.entity = 0;
}

pub fn isHere(self: *const Ship) bool {
    return self.entity != 0;
}

/// `pull`: how the wells of the arena draw it, in m/s².
pub fn update(self: *Ship, order: Order, pull: Vec, delta: f32) void {
    self.velocity = ease.vecToward(self.velocity, vec.times(order.move, speed), response, delta);
    self.velocity += vec.times(pull, delta);
    self.place = Arena.nearest(self.place + vec.times(self.velocity, delta), radius);

    const looks = if (vec.length(order.fire) > 0) order.fire else order.move;
    if (vec.length(looks) > 0.1) self.heading = ease.turnToward(self.heading, vec.heading(looks), 14, delta);

    self.safe = @max(0, self.safe - delta);
    Parts.put(self.entity, self.place, self.heading);
    // It blinks while nothing can hurt it.
    const hidden = self.safe > 0 and @mod(self.safe, 0.2) > 0.12;
    Parts.resize(self.entity, if (hidden) 0.01 else 1);
}
