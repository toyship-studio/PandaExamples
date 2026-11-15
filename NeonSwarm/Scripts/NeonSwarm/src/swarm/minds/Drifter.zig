//! A pinwheel: it knows nothing of the ship and wanders from wall to wall. One is harmless, forty
//! of them are a wall themselves.

const chance = @import("../../math/chance.zig");
const vec = @import("../../math/vec.zig");
const Around = @import("../Around.zig");
const Body = @import("../Body.zig");
const Enemy = @import("../Enemy.zig");
const Drifter = @This();

pub const traits: Enemy.Traits = .{ .radius = 0.6, .points = 10 };
const speed = 2.6;

pub fn think(_: *Drifter, body: *Body, _: Around, delta: f32) void {
    if (vec.length(body.velocity) < 0.1) body.velocity = vec.times(chance.direction(), speed);
    const course = vec.turned(body.velocity, chance.between(-3, 3) * delta);
    body.steer(vec.times(vec.unit(course), speed), 4, delta);
    body.heading += 2.8 * delta;
}
