//! What the swarm leaves: small stones that go out in a few seconds. The ship draws them when it is
//! near, and each makes every next point worth more.

const panda = @import("panda");
const chance = @import("../math/chance.zig");
const ease = @import("../math/ease.zig");
const vec = @import("../math/vec.zig");
const Arena = @import("../game/Arena.zig");
const Parts = @import("../game/Parts.zig");
const Pool = @import("../math/pool.zig").Pool;
const Swarm = @import("Swarm.zig");
const Vec = vec.Vec;
const Shards = @This();

const life = 7.0; // s
const magnet = 4.0; // m: from here the ship draws them
const taken_at = 0.75; // m

const Shard = struct {
    entity: panda.Entity,
    place: Vec,
    velocity: Vec,
    heading: f32,
    age: f32 = 0,
};

part: panda.c.BBWorldHandle = 0,
list: Pool(Shard, 180) = .{},

pub fn scatter(self: *Shards, place: Vec, count: usize) void {
    for (0..count) |_| {
        if (self.list.isFull()) return;
        const heading = chance.between(-3, 3);
        _ = self.list.add(.{
            .entity = Parts.make(self.part, place, heading),
            .place = place,
            .velocity = vec.times(chance.direction(), chance.between(1.5, 5)),
            .heading = heading,
        });
    }
}

/// How many the ship took in this frame.
pub fn update(self: *Shards, ship: Vec, swarm: *Swarm, delta: f32) u32 {
    var taken: u32 = 0;
    var index = self.list.count;
    while (index > 0) {
        index -= 1;
        const shard = &self.list.things[index];
        shard.age += delta;
        const way = ship - shard.place;
        const distance = vec.length(way);
        if (distance < taken_at or shard.age > life) {
            if (distance < taken_at) taken += 1;
            self.remove(index);
            continue;
        }
        const wanted = if (distance < magnet) vec.times(vec.unit(way), 15) else vec.zero;
        shard.velocity = ease.vecToward(shard.velocity, wanted, if (distance < magnet) 7 else 1.4, delta);
        shard.velocity += vec.times(swarm.pull(shard.place), delta);
        shard.place += vec.times(shard.velocity, delta);
        _ = Arena.bounce(&shard.place, &shard.velocity, 0.3);
        shard.heading += 3 * delta;
        Parts.put(shard.entity, shard.place, shard.heading);
        // The last two seconds it blinks: hurry.
        const left = life - shard.age;
        const out = left < 2 and @mod(left, 0.25) > 0.16;
        Parts.resize(shard.entity, if (out) 0.01 else @min(1, shard.age * 6));
    }
    return taken;
}

pub fn remove(self: *Shards, index: usize) void {
    panda.c.bamboo_world_api_destroy_entity(self.list.things[index].entity);
    self.list.remove(index);
}

pub fn clear(self: *Shards) void {
    while (self.list.count > 0) self.remove(self.list.count - 1);
}
