//! What the ship has shot and has not hit anything yet.

const panda = @import("panda");
const vec = @import("../math/vec.zig");
const Arena = @import("../game/Arena.zig");
const Effects = @import("../effects/Effects.zig");
const Parts = @import("../game/Parts.zig");
const Pool = @import("../math/pool.zig").Pool;
const Swarm = @import("../swarm/Swarm.zig");
const Vec = vec.Vec;
const Shots = @This();

pub const radius = 0.22;
const speed = 27.0; // m/s

pub const Shot = struct {
    entity: panda.Entity,
    place: Vec,
    velocity: Vec,
};

part: panda.c.BBWorldHandle = 0,
list: Pool(Shot, 160) = .{},

pub fn add(self: *Shots, place: Vec, direction: Vec) void {
    if (self.list.isFull()) return;
    const entity = Parts.make(self.part, place, vec.heading(direction));
    _ = self.list.add(.{ .entity = entity, .place = place, .velocity = vec.times(direction, speed) });
}

pub fn update(self: *Shots, swarm: *Swarm, effects: *Effects, delta: f32) void {
    var index = self.list.count;
    while (index > 0) {
        index -= 1;
        const shot = &self.list.things[index];
        // A well bends their way.
        shot.velocity += vec.times(swarm.pull(shot.place), 2.5 * delta);
        shot.place += vec.times(shot.velocity, delta);
        if (Arena.holds(shot.place, 0)) {
            Parts.put(shot.entity, shot.place, vec.heading(shot.velocity));
        } else {
            effects.wallHit(Arena.nearest(shot.place, 0));
            self.remove(index);
        }
    }
}

pub fn remove(self: *Shots, index: usize) void {
    panda.c.bamboo_world_api_destroy_entity(self.list.things[index].entity);
    self.list.remove(index);
}

pub fn clear(self: *Shots) void {
    while (self.list.count > 0) self.remove(self.list.count - 1);
}
