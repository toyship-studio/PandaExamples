//! A diamond: it flies at the ship, faster the longer it lives. It cannot turn at once — a sharp
//! turn of the ship shakes it off.

const vec = @import("../../math/vec.zig");
const Around = @import("../Around.zig");
const Body = @import("../Body.zig");
const Enemy = @import("../Enemy.zig");
const Hunter = @This();

pub const traits: Enemy.Traits = .{ .radius = 0.58, .points = 25 };

pub fn think(_: *Hunter, body: *Body, around: Around, delta: f32) void {
    const speed = @min(7.8, 4.6 + 0.16 * body.age);
    body.steer(vec.times(around.toShip(body), speed), 2.6, delta);
    body.look(body.velocity, 12, delta);
}
