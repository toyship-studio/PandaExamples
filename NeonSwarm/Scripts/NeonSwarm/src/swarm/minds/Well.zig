//! A mouth in the floor: everything is drawn to it — the ship, the shots, the swarm and the grid.
//! It grows with what falls in (game/Rules.zig), and bursts when it had too much.

const vec = @import("../../math/vec.zig");
const Around = @import("../Around.zig");
const Body = @import("../Body.zig");
const Enemy = @import("../Enemy.zig");
const Well = @This();

pub const traits: Enemy.Traits = .{ .radius = 0.95, .health = 14, .points = 150, .shards = 8 };

/// How many it has swallowed.
eaten: u8 = 0,

/// How many it takes.
pub const enough = 9;

pub fn eat(self: *Well) void {
    self.eaten += 1;
}

pub fn think(self: *Well, body: *Body, _: Around, delta: f32) void {
    body.velocity = vec.zero;
    const breath = 0.05 * @sin(5 * body.age);
    body.size = 1 + 0.1 * @as(f32, @floatFromInt(self.eaten)) + breath;
    body.heading += (2.4 + 0.5 * @as(f32, @floatFromInt(self.eaten))) * delta;
}

/// How a thing at a place is drawn to it, in m/s².
pub fn pull(body: *const Body, place: vec.Vec) vec.Vec {
    const way = body.place - place;
    const distance = vec.length(way);
    const reach = 9 * body.size;
    if (distance > reach or distance < 0.05) return vec.zero;
    const share = 1 - distance / reach;
    return vec.times(way, 34 * body.size * share * share / distance);
}
