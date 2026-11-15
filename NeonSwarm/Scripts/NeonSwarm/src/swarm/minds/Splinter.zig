//! A piece of a box: it comes to the ship in loops.

const std = @import("std");
const chance = @import("../../math/chance.zig");
const vec = @import("../../math/vec.zig");
const Around = @import("../Around.zig");
const Body = @import("../Body.zig");
const Enemy = @import("../Enemy.zig");
const Splinter = @This();

pub const traits: Enemy.Traits = .{ .radius = 0.4, .points = 20 };

/// Where in its loop it began: the pieces of one box part at once.
loop: ?f32 = null,

pub fn think(self: *Splinter, body: *Body, around: Around, delta: f32) void {
    const began = self.loop orelse chance.between(-std.math.pi, std.math.pi);
    self.loop = began;
    const round = vec.ahead(began + 5.5 * body.age);
    body.steer(vec.times(around.toShip(body), 3.6) + vec.times(round, 5.5), 8, delta);
    body.heading -= 6 * delta;
}
