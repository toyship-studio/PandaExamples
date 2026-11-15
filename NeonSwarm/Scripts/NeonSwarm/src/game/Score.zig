//! What the player has: points, ships and bombs. A shard makes every next point worth more.

const Score = @This();

points: u64 = 0,
multiplier: u32 = 1,
ships: u8 = 3,
bombs: u8 = 3,
/// So many points bring one more ship and one more bomb.
next_gift: u64 = 50_000,

pub fn reward(self: *Score, worth: u32) void {
    self.points += @as(u64, worth) * self.multiplier;
}

/// Whether the points have brought a gift.
pub fn takeGift(self: *Score) bool {
    if (self.points < self.next_gift) return false;
    self.next_gift *= 3;
    self.ships = @min(self.ships + 1, 6);
    self.bombs = @min(self.bombs + 1, 6);
    return true;
}
