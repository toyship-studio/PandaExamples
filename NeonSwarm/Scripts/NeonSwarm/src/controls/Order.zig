//! What the player wants of the ship in a frame, whatever they play with.

const vec = @import("../math/vec.zig");

/// Where to go, and how fast: 1 is as fast as it can.
move: vec.Vec = vec.zero,
/// Where to shoot; zero — hold the fire.
fire: vec.Vec = vec.zero,
bomb: bool = false,
