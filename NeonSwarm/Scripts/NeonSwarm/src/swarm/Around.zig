//! What a mind sees of the arena.

const vec = @import("../math/vec.zig");
const Body = @import("Body.zig");
const Shot = @import("../ship/Shots.zig").Shot;
const Around = @This();

ship: vec.Vec,
shots: []const Shot,

/// The direction from a body to the ship.
pub fn toShip(self: Around, body: *const Body) vec.Vec {
    return vec.unit(self.ship - body.place);
}
