//! What the game makes copies of while it runs: small worlds of Assets/Parts, chosen in the
//! inspector of the entity Game.

const std = @import("std");
const panda = @import("panda");
const vec = @import("../math/vec.zig");
const Kind = @import("../swarm/Enemy.zig").Kind;
const c = panda.c;

ship: c.BBWorldHandle = 0,
shot: c.BBWorldHandle = 0,
shard: c.BBWorldHandle = 0,
enemies: std.EnumArray(Kind, c.BBWorldHandle) = .initFill(0),

/// A copy of a part on the floor of the arena.
pub fn make(part: c.BBWorldHandle, place: vec.Vec, heading: f32) panda.Entity {
    return c.bamboo_world_api_instantiate_world_position_rotation(part, vec.point(place, 0), vec.rotation(heading));
}

/// Puts a copy where the game has it now.
pub fn put(entity: panda.Entity, place: vec.Vec, heading: f32) void {
    c.bamboo_transform_component_api_set_position(entity, vec.point(place, 0));
    c.bamboo_transform_component_api_set_rotation(entity, vec.rotation(heading));
}

pub fn resize(entity: panda.Entity, size: f32) void {
    c.bamboo_transform_component_api_set_scale(entity, .{ .x = size, .y = size, .z = size });
}
