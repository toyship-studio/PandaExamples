//! The floor as the game sees it: a sheet that blasts and wells bend. The bending is the work of the
//! shader (Assets/Arena/floor.hlsli); the game writes the fields of its material.

const std = @import("std");
const panda = @import("panda");
const c = panda.c;
const vec = @import("../math/vec.zig");
const Floor = @This();

material: c.BBMaterialHandle = 0,
clock: f32 = 0,
next: usize = 0,

const shocks = names("shock", 12);
const dents = names("dent", 5);
/// The dent the ship itself makes; the others are of the wells.
pub const ship_dent = 0;
pub const well_dents = dents.len - 1;

/// The fields of the shader: shock0, shock1 and so on.
fn names(comptime prefix: []const u8, comptime count: usize) [count][]const u8 {
    var list: [count][]const u8 = undefined;
    for (&list, 0..) |*name, index| name.* = std.fmt.comptimePrint("{s}{d}", .{ prefix, index });
    return list;
}

/// A wave runs out from a place; `strength` is how far it moves the lines, in meters.
pub fn shock(self: *Floor, place: vec.Vec, strength: f32) void {
    self.write(shocks[self.next], .{ .x = place[0], .y = place[1], .z = self.clock, .w = strength });
    self.next = (self.next + 1) % shocks.len;
}

/// The lines lean to a place for as long as the dent is there: `share` 1 draws them all into it.
pub fn dent(self: *Floor, index: usize, place: vec.Vec, width: f32, share: f32) void {
    self.write(dents[index], .{ .x = place[0], .y = place[1], .z = width, .w = share });
}

pub fn update(self: *Floor, delta: f32) void {
    self.clock += delta;
    panda.call(c.bamboo_material_api_set_float, .{ self.material, "clock", self.clock });
}

/// The sheet lies flat again. A material keeps what a game wrote to it: the next one starts here.
pub fn calm(self: *Floor) void {
    for (shocks ++ dents) |name| self.write(name, .{});
}

fn write(self: *Floor, name: []const u8, value: c.BBVec4) void {
    panda.call(c.bamboo_material_api_set_color, .{ self.material, name, value });
}
