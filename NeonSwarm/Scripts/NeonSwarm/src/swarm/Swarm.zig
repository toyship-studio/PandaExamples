//! All of them.

const std = @import("std");
const panda = @import("panda");
const vec = @import("../math/vec.zig");
const Around = @import("Around.zig");
const Enemy = @import("Enemy.zig");
const Pool = @import("../math/pool.zig").Pool;
const Well = @import("minds/Well.zig");
const Vec = vec.Vec;
const Swarm = @This();

const room = 220;

parts: std.EnumArray(Enemy.Kind, panda.c.BBWorldHandle) = .initFill(0),
list: Pool(Enemy, room) = .{},

/// Null when the arena is full.
pub fn add(self: *Swarm, kind: Enemy.Kind, place: Vec) ?*Enemy {
    if (self.list.isFull()) return null;
    return self.list.add(.create(kind, self.parts.get(kind), place));
}

pub fn remove(self: *Swarm, index: usize) void {
    panda.c.bamboo_world_api_destroy_entity(self.list.things[index].entity);
    self.list.remove(index);
}

pub fn clear(self: *Swarm) void {
    while (self.list.count > 0) self.remove(self.list.count - 1);
}

pub fn count(self: *Swarm, kind: Enemy.Kind) usize {
    var found: usize = 0;
    for (self.list.items()) |*enemy| found += @intFromBool(enemy.mind == kind);
    return found;
}

/// How the wells draw a thing at a place, in m/s².
pub fn pull(self: *Swarm, place: Vec) Vec {
    var sum = vec.zero;
    for (self.list.items()) |*enemy| {
        if (enemy.mind == .well and !enemy.isComing()) sum += Well.pull(&enemy.body, place);
    }
    return sum;
}

pub fn update(self: *Swarm, around: Around, delta: f32) void {
    self.keepApart(delta);
    for (self.list.items()) |*enemy| {
        const drawn = if (enemy.mind == .well) vec.zero else self.pull(enemy.body.place);
        enemy.update(around, drawn, delta);
    }
}

/// Two of them are never in one place: a crowd stays a crowd and is seen as one.
fn keepApart(self: *Swarm, delta: f32) void {
    const all = self.list.items();
    for (all, 0..) |*one, index| {
        if (one.mind == .well) continue;
        for (all[index + 1 ..]) |*other| {
            const between = one.body.place - other.body.place;
            const near = one.radius() + other.radius();
            const distance = vec.length(between);
            if (other.mind == .well or distance >= near) continue;
            const push = vec.times(vec.unit(between), 28 * (1 - distance / near) * delta);
            one.body.velocity += push;
            other.body.velocity -= push;
        }
    }
}
