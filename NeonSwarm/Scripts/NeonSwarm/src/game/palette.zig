//! The colors of the light: what the sparks and the lamps of a thing have. The tubes themselves are
//! painted with the same ones (Tools/make_pictures.py).

const c = @import("panda").c;
const Kind = @import("../swarm/Enemy.zig").Kind;

pub const Color = c.BBVec4;

pub const ship = rgb(0.55, 0.95, 1.0);
pub const shot = rgb(1.0, 0.72, 0.16);
pub const shard = rgb(0.75, 1.0, 0.2);
pub const wall = rgb(0.42, 0.24, 1.0);

pub fn enemy(kind: Kind) Color {
    return switch (kind) {
        .drifter => rgb(0.62, 0.22, 1.0),
        .hunter => rgb(0.08, 0.55, 1.0),
        .dodger => rgb(0.12, 1.0, 0.42),
        .splitter, .splinter => rgb(1.0, 0.16, 0.62),
        .dasher => rgb(1.0, 0.38, 0.08),
        .well => rgb(1.0, 0.1, 0.12),
    };
}

fn rgb(r: f32, g: f32, b: f32) Color {
    return .{ .x = r, .y = g, .z = b, .w = 1 };
}
