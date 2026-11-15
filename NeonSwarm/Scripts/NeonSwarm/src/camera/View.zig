//! The window the camera looks through: how high it stands, what of the floor it shows, and what is
//! under a point of the screen.

const std = @import("std");
const c = @import("panda").c;
const vec = @import("../math/vec.zig");
const Arena = @import("../game/Arena.zig");
const Vec = vec.Vec;
const View = @This();

/// The screen, in points.
points: Vec,
/// The tangent of half of the angle it sees, across the screen and up it.
slope: Vec,
/// How steeply it looks down, in radians.
tilt: f32,
/// From the camera to the place it looks at.
distance: f32,

/// `angle` up the screen and `tilt` in degrees; `shows`: how many meters of the floor are seen at
/// least, across the screen and up it.
pub fn of(angle: f32, tilt: f32, shows: Vec) View {
    const points: Vec = .{
        @floatFromInt(@max(1, c.bamboo_application_api_get_width())),
        @floatFromInt(@max(1, c.bamboo_application_api_get_height())),
    };
    const up = @tan(std.math.degreesToRadians(angle) / 2);
    const slope: Vec = .{ up * points[0] / points[1], up };
    const down = std.math.degreesToRadians(tilt);
    // A narrow screen stands higher to show as much across.
    const distance = @max(shows[0] / (2 * slope[0]), shows[1] * @sin(down) / (2 * slope[1]));
    return .{ .points = points, .slope = slope, .tilt = down, .distance = distance };
}

/// Where the camera stands when it looks at a place.
pub fn eye(self: View, place: Vec) c.BBVec3 {
    return .{ .x = place[0], .y = self.distance * @sin(self.tilt), .z = place[1] + self.distance * @cos(self.tilt) };
}

/// The place nearest to `target` it can look at and show no more than `margin` past the walls.
pub fn kept(self: View, target: Vec, margin: f32) Vec {
    const seen = vec.times(self.slope, self.distance) / Vec{ 1, @sin(self.tilt) };
    const room = @max(Arena.half + @as(Vec, @splat(margin)) - seen, vec.zero);
    return @min(@max(target, -room), room);
}

/// The place of the floor under a point of the screen, when the camera looks at `place`.
pub fn floorUnder(self: View, place: Vec, point: Vec) ?Vec {
    // The ray of the point in the space of the camera, then turned down by the tilt.
    const at = (point / self.points * Vec{ 2, -2 } + Vec{ -1, 1 }) * self.slope;
    const s = @sin(self.tilt);
    const k = @cos(self.tilt);
    const down = s - at[1] * k;
    if (down <= 0.01) return null; // over the horizon
    const from = self.eye(place);
    const far = from.y / down;
    return .{ from.x + at[0] * far, from.z - (at[1] * s + k) * far };
}
