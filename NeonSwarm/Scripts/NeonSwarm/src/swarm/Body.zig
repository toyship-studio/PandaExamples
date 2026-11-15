//! The body of an enemy: where it is on the floor and how it moves. A mind changes it.

const ease = @import("../math/ease.zig");
const vec = @import("../math/vec.zig");
const Vec = vec.Vec;
const Body = @This();

place: Vec,
velocity: Vec = vec.zero,
heading: f32 = 0,
/// 1 — as large as its shape was drawn.
size: f32 = 1,
/// Seconds since it came.
age: f32 = 0,

/// Comes to a velocity; `rate` is how fast it does, 1/s.
pub fn steer(self: *Body, wanted: Vec, rate: f32, delta: f32) void {
    self.velocity = ease.vecToward(self.velocity, wanted, rate, delta);
}

/// Turns its nose to a direction.
pub fn look(self: *Body, direction: Vec, rate: f32, delta: f32) void {
    self.heading = ease.turnToward(self.heading, vec.heading(direction), rate, delta);
}
