//! A box, slow and heavy. It breaks into three splinters (game/Rules.zig).

const vec = @import("../../math/vec.zig");
const Around = @import("../Around.zig");
const Body = @import("../Body.zig");
const Enemy = @import("../Enemy.zig");
const Splitter = @This();

pub const traits: Enemy.Traits = .{ .radius = 0.7, .health = 2, .points = 50 };
/// How many splinters are in it.
pub const pieces = 3;

pub fn think(_: *Splitter, body: *Body, around: Around, delta: f32) void {
    body.steer(vec.times(around.toShip(body), 3.4), 2, delta);
    body.heading += 0.9 * delta;
}
