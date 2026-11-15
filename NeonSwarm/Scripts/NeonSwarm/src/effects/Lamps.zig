//! The lamps of the arena. Eight of them light a frame, so there are eight: one goes with the ship,
//! two with its newest shots, and the rest flash where something breaks.

const panda = @import("panda");
const c = panda.c;
const palette = @import("../game/palette.zig");
const vec = @import("../math/vec.zig");
const Shots = @import("../ship/Shots.zig");
const Ship = @import("../ship/Ship.zig");
const Lamps = @This();

const for_shots = 2;
const first_flash = 1 + for_shots;

const Flash = struct {
    place: vec.Vec = vec.zero,
    color: palette.Color = .{},
    intensity: f32 = 0,
    left: f32 = 0, // seconds
    seconds: f32 = 1,
};

entities: []const panda.Entity = &.{},
flashes: [5]Flash = @splat(.{}),

/// The flash that is nearest to its end gives its lamp away.
pub fn flash(self: *Lamps, place: vec.Vec, color: palette.Color, intensity: f32, seconds: f32) void {
    var dimmest = &self.flashes[0];
    for (&self.flashes) |*one| {
        if (light(one.*) < light(dimmest.*)) dimmest = one;
    }
    dimmest.* = .{ .place = place, .color = color, .intensity = intensity, .left = seconds, .seconds = seconds };
}

fn light(one: Flash) f32 {
    const share = one.left / one.seconds;
    return one.intensity * share * share;
}

pub fn update(self: *Lamps, ship: *const Ship, shots: *Shots, delta: f32) void {
    if (self.entities.len < first_flash + self.flashes.len) return;
    self.set(0, ship.place, 1.3, palette.ship, if (ship.isHere()) 4.5 else 0, 11);
    const flying = shots.list.items();
    for (0..for_shots) |index| {
        // The newest are at the end; one of each salvo.
        const back = 1 + 3 * index;
        const there = flying.len >= back;
        const place = if (there) flying[flying.len - back].place else vec.zero;
        self.set(1 + index, place, 0.7, palette.shot, if (there) 3.5 else 0, 7);
    }
    for (&self.flashes, first_flash..) |*one, index| {
        one.left = @max(0, one.left - delta);
        self.set(index, one.place, 1.5, one.color, light(one.*), 13);
    }
}

fn set(self: *Lamps, index: usize, place: vec.Vec, height: f32, color: palette.Color, intensity: f32, radius: f32) void {
    c.bamboo_transform_component_api_set_position(self.entities[index], vec.point(place, height));
    c.bamboo_point_light_component_api_set(self.entities[index], color, intensity, radius, intensity > 0.01);
}
