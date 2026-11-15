//! One of the swarm: a body and a mind. The kinds differ in their minds alone — a structure each,
//! in the folder minds, with the numbers of its kind and a function `think`. A new kind is a new
//! file there and a line in `Mind`: the compiler names every other place that has to know of it.

const std = @import("std");
const panda = @import("panda");
const vec = @import("../math/vec.zig");
const ease = @import("../math/ease.zig");
const Arena = @import("../game/Arena.zig");
const Around = @import("Around.zig");
const Body = @import("Body.zig");
const Parts = @import("../game/Parts.zig");
const Enemy = @This();

pub const Mind = union(enum) {
    drifter: @import("minds/Drifter.zig"),
    hunter: @import("minds/Hunter.zig"),
    dodger: @import("minds/Dodger.zig"),
    splitter: @import("minds/Splitter.zig"),
    splinter: @import("minds/Splinter.zig"),
    dasher: @import("minds/Dasher.zig"),
    well: @import("minds/Well.zig"),
};

pub const Kind = std.meta.Tag(Mind);

/// What is the same for everyone of a kind.
pub const Traits = struct {
    radius: f32, // m
    /// Shots it takes to break it.
    health: u8 = 1,
    points: u32,
    /// How many shards it leaves.
    shards: u8 = 1,
};

/// Seconds an enemy takes to come: it hurts nobody and nothing hurts it.
const coming = 0.7;

entity: panda.Entity,
body: Body,
mind: Mind,
health: u8,

pub fn create(kind: Kind, part: panda.c.BBWorldHandle, place: vec.Vec) Enemy {
    var enemy: Enemy = .{
        .entity = Parts.make(part, place, 0),
        .body = .{ .place = place },
        .mind = switch (kind) {
            inline else => |tag| @unionInit(Mind, @tagName(tag), .{}),
        },
        .health = traits(kind).health,
    };
    enemy.show();
    return enemy;
}

pub fn traits(kind: Kind) Traits {
    return switch (kind) {
        inline else => |tag| @FieldType(Mind, @tagName(tag)).traits,
    };
}

pub fn radius(self: *const Enemy) f32 {
    return traits(self.mind).radius * self.body.size;
}

pub fn isComing(self: *const Enemy) bool {
    return self.body.age < coming;
}

pub fn update(self: *Enemy, around: Around, pull: vec.Vec, delta: f32) void {
    const body = &self.body;
    body.age += delta;
    if (!self.isComing()) {
        switch (self.mind) {
            inline else => |*mind| mind.think(body, around, delta),
        }
        body.velocity += vec.times(pull, delta);
        body.place += vec.times(body.velocity, delta);
        _ = Arena.bounce(&body.place, &body.velocity, self.radius());
    }
    self.show();
}

fn show(self: *Enemy) void {
    Parts.put(self.entity, self.body.place, self.body.heading);
    Parts.resize(self.entity, self.body.size * @max(0.01, ease.pop(self.body.age / coming)));
}
