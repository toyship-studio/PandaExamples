//! The time of the game. It slows down when the ship is lost, and comes back by itself.

const ease = @import("../math/ease.zig");
const Clock = @This();

/// 1 — as fast as the time of the player.
pace: f32 = 1,

pub fn slowDown(self: *Clock) void {
    self.pace = 0.12;
}

/// The step of the game for a frame. A frame that took too long is not made up for: nothing may
/// jump over a wall.
pub fn step(self: *Clock, delta_time: f32) f32 {
    self.pace = ease.toward(self.pace, 1, 1.4, delta_time);
    return @min(delta_time, 0.04) * self.pace;
}
