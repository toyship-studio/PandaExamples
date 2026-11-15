//! Sends the waves: the longer the game goes on, the shorter the pauses and the larger the waves.

const std = @import("std");
const chance = @import("../math/chance.zig");
const palette = @import("palette.zig");
const vec = @import("../math/vec.zig");
const waves = @import("waves.zig");
const Arena = @import("Arena.zig");
const Effects = @import("../effects/Effects.zig");
const Sounds = @import("../sound/Sounds.zig");
const Swarm = @import("../swarm/Swarm.zig");
const Vec = vec.Vec;
const Director = @This();

/// Nobody comes nearer to the ship than this, in meters.
const fair = 7.5;

time: f32 = 0,
pause: f32 = 0.6,

pub fn update(self: *Director, swarm: *Swarm, effects: *Effects, ship: Vec, delta: f32) void {
    self.time += delta;
    self.pause -= delta;
    const crowd = 30 + self.time * 0.9;
    if (self.pause > 0 or @as(f32, @floatFromInt(swarm.list.count)) > crowd) return;
    self.pause = @max(0.8, 2.4 - self.time / 75);
    const wave = waves.pick(self.time);
    if (wave.kind == .well and swarm.count(.well) >= 2) return;
    self.send(wave, swarm, effects, ship);
}

fn send(self: *Director, wave: waves.Wave, swarm: *Swarm, effects: *Effects, ship: Vec) void {
    const grown = if (wave.kind == .well) 1 else wave.count * (1 + self.time / 150);
    const count: usize = @intFromFloat(grown);
    const from = chance.index(4);
    for (0..count) |index| {
        const share = (@as(f32, @floatFromInt(index)) + 0.5) / @as(f32, @floatFromInt(count));
        const place = keepAway(placeOf(wave.where, from, share, ship), ship);
        if (swarm.add(wave.kind, place) == null) break;
        effects.warp(place, palette.enemy(wave.kind));
    }
    Sounds.playAt(.warp, 0.4, chance.between(0.8, 1.2));
}

/// `from`: which corner or side; `share`: how far along the wave, from 0 to 1.
fn placeOf(where: waves.Where, from: usize, share: f32, ship: Vec) Vec {
    const room = Arena.half - Vec{ 1.5, 1.5 };
    const right: f32 = if (from % 2 == 0) 1 else -1;
    const near: f32 = if (from < 2) 1 else -1;
    return switch (where) {
        .anywhere => Vec{ chance.between(-1, 1), chance.between(-1, 1) } * room,
        .corner => Vec{ right, near } * room - Vec{ right * chance.between(0, 4), near * chance.between(0, 4) },
        .side => if (from < 2) .{ room[0] * (2 * share - 1), room[1] * right } else .{ room[0] * right, room[1] * (2 * share - 1) },
        .ring => ship + vec.times(vec.ahead(share * std.math.tau), 9),
    };
}

/// A place too near to the ship moves away from it — or, when a wall is behind, to its other side.
fn keepAway(place: Vec, ship: Vec) Vec {
    const inside = Arena.nearest(place, 1);
    if (vec.distance(inside, ship) >= fair) return inside;
    const way = if (vec.distance(inside, ship) > 0.1) vec.unit(inside - ship) else chance.direction();
    const away = Arena.nearest(ship + vec.times(way, fair), 1);
    return if (vec.distance(away, ship) > 0.7 * fair) away else Arena.nearest(ship - vec.times(way, fair), 1);
}
