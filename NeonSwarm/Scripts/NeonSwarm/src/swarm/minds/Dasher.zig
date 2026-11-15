//! An arrow: it aims at the ship, then flies where it aimed until it meets a wall. A tagged union
//! is the whole of its state: while it aims it has a time and no more, while it flies a direction.

const vec = @import("../../math/vec.zig");
const Around = @import("../Around.zig");
const Body = @import("../Body.zig");
const Enemy = @import("../Enemy.zig");
const Sounds = @import("../../sound/Sounds.zig");
const Dasher = @This();

pub const traits: Enemy.Traits = .{ .radius = 0.62, .points = 75, .shards = 2 };
const speed = 19.0;
const aims_for = 1.1; // s
const flies_for = 1.3; // s

state: union(enum) {
    aims: f32,
    flies: struct { way: vec.Vec, time: f32 },
} = .{ .aims = 0 },

pub fn think(self: *Dasher, body: *Body, around: Around, delta: f32) void {
    switch (self.state) {
        .aims => |*time| {
            time.* += delta;
            // It draws back as an arrow on a string.
            const way = around.toShip(body);
            body.look(way, 10, delta);
            body.steer(vec.times(way, -1.6 * time.*), 5, delta);
            if (time.* < aims_for) return;
            self.state = .{ .flies = .{ .way = vec.ahead(body.heading), .time = 0 } };
            Sounds.playAt(.dash, 0.5, 1);
        },
        .flies => |*flight| {
            flight.time += delta;
            // A wall has turned it: the flight is over.
            const met_wall = flight.time > 0.15 and vec.dot(body.velocity, flight.way) < 0;
            body.steer(vec.times(flight.way, speed), 9, delta);
            if (met_wall or flight.time > flies_for) self.state = .{ .aims = 0 };
        },
    }
}
