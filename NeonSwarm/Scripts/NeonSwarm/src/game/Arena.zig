//! The arena: a flat floor with the middle at zero and a wall around it. The tools that made the
//! floor and the frame have the same numbers (Tools/make_shapes.py).

const vec = @import("../math/vec.zig");
const Vec = vec.Vec;

/// From the middle to the walls, in meters.
pub const half: Vec = .{ 22, 14 };

/// Whether a thing of such a radius is inside.
pub fn holds(place: Vec, radius: f32) bool {
    return @reduce(.And, @abs(place) <= half - @as(Vec, @splat(radius)));
}

/// The nearest place where a thing of such a radius is inside.
pub fn nearest(place: Vec, radius: f32) Vec {
    const room = half - @as(Vec, @splat(radius));
    return @min(@max(place, -room), room);
}

/// A thing that flew into a wall flies back from it. Whether it did.
pub fn bounce(place: *Vec, velocity: *Vec, radius: f32) bool {
    if (holds(place.*, radius)) return false;
    const kept = nearest(place.*, radius);
    inline for (0..2) |axis| {
        const over = place.*[axis] - kept[axis];
        if (over * velocity.*[axis] > 0) velocity.*[axis] = -velocity.*[axis];
    }
    place.* = kept;
    return true;
}
