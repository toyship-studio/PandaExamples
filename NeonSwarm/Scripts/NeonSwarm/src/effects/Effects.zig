//! What is seen and heard when something happens: a function for every event of the arena, and in it
//! everything that answers — sparks, a lamp, a wave in the floor, a sound, a shake.

const panda = @import("panda");
const c = panda.c;
const chance = @import("../math/chance.zig");
const palette = @import("../game/palette.zig");
const vec = @import("../math/vec.zig");
const Clock = @import("Clock.zig");
const Floor = @import("Floor.zig");
const FollowCamera = @import("../camera/FollowCamera.zig");
const Lamps = @import("Lamps.zig");
const Sounds = @import("../sound/Sounds.zig");
const Color = palette.Color;
const Vec = vec.Vec;
const Effects = @This();

clock: Clock = .{},
floor: Floor = .{},
lamps: Lamps = .{},
/// The emitter of the sparks: its material is the shader of Assets/Sparks.
sparks: panda.Entity = 0,

/// An enemy breaks; `size` is 1 for a small one.
pub fn blast(self: *Effects, place: Vec, color: Color, size: f32) void {
    self.burst(place, color, @intFromFloat(34 * size));
    self.lamps.flash(place, color, 14 * size, 0.45);
    self.floor.shock(place, 0.4 * size);
    FollowCamera.shake(0.12 * size);
    Sounds.playAt(.blast, 0.55, chance.between(0.85, 1.2));
}

/// One of many that break at once: the sparks alone.
pub fn scrap(self: *Effects, place: Vec, color: Color) void {
    self.burst(place, color, 18);
}

/// A shot hurt something and did not break it.
pub fn hit(self: *Effects, place: Vec, color: Color) void {
    self.burst(place, color, 8);
    Sounds.playAt(.hit, 0.5, chance.between(0.9, 1.1));
}

pub fn wallHit(self: *Effects, place: Vec) void {
    self.burst(place, palette.shot, 4);
}

/// Something is about to come out of the floor.
pub fn warp(self: *Effects, place: Vec, color: Color) void {
    self.burst(place, color, 7);
    self.floor.shock(place, -0.25);
}

pub fn shardTaken(_: *Effects, multiplier: u32) void {
    // Each a little higher than the last, twelve steps and from the start again.
    const step: f32 = @floatFromInt(multiplier % 12);
    Sounds.playAt(.shard, 0.35, 0.8 + 0.05 * step);
}

pub fn wellBursts(self: *Effects, place: Vec) void {
    self.burst(place, palette.enemy(.well), 260);
    self.lamps.flash(place, palette.enemy(.well), 60, 1.1);
    self.floor.shock(place, 2.2);
    FollowCamera.shake(0.6);
    Sounds.playAt(.boom, 0.9, 1.1);
}

pub fn bomb(self: *Effects, place: Vec) void {
    self.burst(place, palette.ship, 320);
    self.lamps.flash(place, palette.ship, 80, 1.2);
    self.floor.shock(place, 2.8);
    FollowCamera.shake(0.8);
    Sounds.playAt(.boom, 1, 0.9);
    c.bamboo_haptics_play(c.BB_HAPTIC_HEAVY);
}

pub fn shipLost(self: *Effects, place: Vec) void {
    self.burst(place, palette.ship, 420);
    self.lamps.flash(place, palette.ship, 90, 1.6);
    self.floor.shock(place, 3.2);
    self.clock.slowDown();
    FollowCamera.shake(1);
    Sounds.playAt(.death, 1, 1);
    c.bamboo_haptics_play(c.BB_HAPTIC_HEAVY);
}

fn burst(self: *Effects, place: Vec, color: Color, count: i32) void {
    const whole = c.bamboo_particle_emitter_component_api_texture_rect_default();
    _ = c.bamboo_particle_emitter_component_api_emit_at(self.sparks, vec.point(place, 0.1), count, color, whole);
}
