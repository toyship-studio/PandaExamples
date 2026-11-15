//! Values that come to where they should be by themselves.

const std = @import("std");
const vec = @import("vec.zig");
const Vec = vec.Vec;

/// The share of the way that is gone in `delta` seconds: the same at any number of frames.
pub fn share(rate: f32, delta: f32) f32 {
    return 1 - @exp(-rate * delta);
}

pub fn toward(value: f32, target: f32, rate: f32, delta: f32) f32 {
    return value + (target - value) * share(rate, delta);
}

pub fn vecToward(value: Vec, target: Vec, rate: f32, delta: f32) Vec {
    return value + vec.times(target - value, share(rate, delta));
}

/// A heading, the short way round.
pub fn turnToward(angle: f32, target: f32, rate: f32, delta: f32) f32 {
    const way = std.math.atan2(@sin(target - angle), @cos(target - angle));
    return angle + way * share(rate, delta);
}

/// From 0 to 1 with a small swing over the end: something pops up.
pub fn pop(progress: f32) f32 {
    const left = std.math.clamp(progress, 0, 1) - 1;
    return 1 + left * left * (2.7 * left + 1.7);
}
