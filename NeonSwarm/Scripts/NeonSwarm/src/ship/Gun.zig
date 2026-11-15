//! The gun of the ship. It grows with the shards that were collected.

const std = @import("std");
const vec = @import("../math/vec.zig");
const Shots = @import("Shots.zig");
const Gun = @This();

const Barrel = struct {
    aside: f32 = 0, // m
    turn: f32 = 0, // degrees
};

const Level = struct {
    /// How many times the points are multiplied when the gun gets it.
    from: u32,
    pause: f32, // s
    barrels: []const Barrel,
};

const levels = [_]Level{
    .{ .from = 0, .pause = 0.11, .barrels = &.{ .{ .aside = -0.17 }, .{ .aside = 0.17 } } },
    .{ .from = 25, .pause = 0.1, .barrels = &.{ .{ .turn = 5 }, .{}, .{ .turn = -5 } } },
    .{ .from = 80, .pause = 0.09, .barrels = &.{ .{ .turn = 9 }, .{ .aside = 0.17 }, .{ .aside = -0.17 }, .{ .turn = -9 } } },
    .{ .from = 200, .pause = 0.08, .barrels = &.{ .{ .turn = 12 }, .{ .turn = 5 }, .{}, .{ .turn = -5 }, .{ .turn = -12 } } },
};

/// Seconds until it can shoot again.
rest: f32 = 0,
level: usize = 0,

/// Whether it got a new level.
pub fn grow(self: *Gun, multiplier: u32) bool {
    if (self.level + 1 == levels.len or multiplier < levels[self.level + 1].from) return false;
    self.level += 1;
    return true;
}

/// `direction`: zero holds the fire. Whether it shot.
pub fn update(self: *Gun, shots: *Shots, place: vec.Vec, direction: vec.Vec, delta: f32) bool {
    self.rest = @max(0, self.rest - delta);
    if (self.rest > 0 or vec.length(direction) == 0) return false;
    const level = levels[self.level];
    self.rest = level.pause;
    for (level.barrels) |barrel| {
        const way = vec.turned(direction, std.math.degreesToRadians(barrel.turn));
        const muzzle = place + vec.times(direction, 0.7) + vec.times(vec.aside(direction), barrel.aside);
        shots.add(muzzle, way);
    }
    return true;
}
