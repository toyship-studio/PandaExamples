//! The waves of the swarm: who comes, how many, from where, and since which second of the game.

const chance = @import("../math/chance.zig");
const Kind = @import("../swarm/Enemy.zig").Kind;

pub const Where = enum { anywhere, corner, side, ring };

pub const Wave = struct { from: f32, kind: Kind, count: f32, where: Where };

const all = [_]Wave{
    .{ .from = 0, .kind = .drifter, .count = 4, .where = .anywhere },
    .{ .from = 9, .kind = .hunter, .count = 4, .where = .corner },
    .{ .from = 24, .kind = .dodger, .count = 2, .where = .anywhere },
    .{ .from = 34, .kind = .splitter, .count = 3, .where = .side },
    .{ .from = 48, .kind = .drifter, .count = 12, .where = .side },
    .{ .from = 55, .kind = .dasher, .count = 2, .where = .corner },
    .{ .from = 70, .kind = .hunter, .count = 9, .where = .ring },
    .{ .from = 80, .kind = .well, .count = 1, .where = .anywhere },
    .{ .from = 100, .kind = .dodger, .count = 6, .where = .corner },
    .{ .from = 120, .kind = .splitter, .count = 7, .where = .ring },
};

/// One of the waves that are open at this second; the later ones more often.
pub fn pick(time: f32) Wave {
    var open: usize = 0;
    while (open < all.len and all[open].from <= time) open += 1;
    const first = chance.index(open);
    return all[@max(first, chance.index(open))];
}
