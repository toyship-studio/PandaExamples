//! A square that steps aside from the shots it sees. It is hit from the side it does not look at,
//! or when there is nowhere to go.

const vec = @import("../../math/vec.zig");
const Around = @import("../Around.zig");
const Body = @import("../Body.zig");
const Enemy = @import("../Enemy.zig");
const Dodger = @This();

pub const traits: Enemy.Traits = .{ .radius = 0.62, .points = 50, .shards = 2 };
const speed = 5.0;
const leap = 12.5;
const sight = 4.5; // m

pub fn think(_: *Dodger, body: *Body, around: Around, delta: f32) void {
    if (danger(body, around)) |side| {
        body.steer(vec.times(side, leap), 16, delta);
        body.heading += 14 * delta;
    } else {
        body.steer(vec.times(around.toShip(body), speed), 3.5, delta);
        body.heading += 1.2 * delta;
    }
}

/// The way out of the line of the nearest shot that flies at the body.
fn danger(body: *const Body, around: Around) ?vec.Vec {
    var nearest: f32 = sight;
    var out: ?vec.Vec = null;
    for (around.shots) |shot| {
        const between = body.place - shot.place;
        const distance = vec.length(between);
        const way = vec.unit(shot.velocity);
        if (distance > nearest or vec.dot(vec.unit(between), way) < 0.86) continue;
        nearest = distance;
        const left = vec.aside(way);
        out = if (vec.dot(between, left) > 0) left else -left;
    }
    return out;
}
