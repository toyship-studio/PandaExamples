//! The random numbers of the game.

const std = @import("std");
const vec = @import("vec.zig");

var source: std.Random.DefaultPrng = .init(0x9E3779B9);

/// Every game goes another way.
pub fn seed(value: u64) void {
    source = .init(value);
}

/// From 0 to 1.
pub fn share() f32 {
    return source.random().float(f32);
}

pub fn between(low: f32, high: f32) f32 {
    return low + (high - low) * share();
}

/// From 0 to `count` - 1.
pub fn index(count: usize) usize {
    return source.random().uintLessThan(usize, count);
}

pub fn direction() vec.Vec {
    return vec.ahead(between(-std.math.pi, std.math.pi));
}
