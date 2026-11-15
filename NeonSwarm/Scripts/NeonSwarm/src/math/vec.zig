//! Places and directions on the floor of the arena: x to the right, then z, toward the camera.
//! Zig adds, subtracts and multiplies such vectors by itself; here is the rest.

const std = @import("std");
const c = @import("panda").c;

pub const Vec = @Vector(2, f32);
pub const zero: Vec = @splat(0);

pub fn times(v: Vec, k: f32) Vec {
    return v * @as(Vec, @splat(k));
}

pub fn dot(a: Vec, b: Vec) f32 {
    return @reduce(.Add, a * b);
}

pub fn length(v: Vec) f32 {
    return @sqrt(dot(v, v));
}

pub fn distance(a: Vec, b: Vec) f32 {
    return length(a - b);
}

/// The direction of a vector; zero has none and stays zero.
pub fn unit(v: Vec) Vec {
    const size = length(v);
    return if (size > 0.0001) times(v, 1 / size) else zero;
}

pub fn limited(v: Vec, most: f32) Vec {
    const size = length(v);
    return if (size > most) times(v, most / size) else v;
}

pub fn turned(v: Vec, angle: f32) Vec {
    const s = @sin(angle);
    const k = @cos(angle);
    return .{ v[0] * k + v[1] * s, v[1] * k - v[0] * s };
}

/// To the left of a direction.
pub fn aside(v: Vec) Vec {
    return .{ v[1], -v[0] };
}

/// The turn around the vertical of a thing that looks along `v`: its nose is to -z at zero.
pub fn heading(v: Vec) f32 {
    return std.math.atan2(-v[0], -v[1]);
}

/// The direction a thing with this heading looks in.
pub fn ahead(angle: f32) Vec {
    return .{ -@sin(angle), -@cos(angle) };
}

/// The point of the world over a place of the floor.
pub fn point(v: Vec, height: f32) c.BBVec3 {
    return .{ .x = v[0], .y = height, .z = v[1] };
}

/// The rotation of an entity with this heading.
pub fn rotation(angle: f32) c.BBVec4 {
    return .{ .y = @sin(angle / 2), .w = @cos(angle / 2) };
}
