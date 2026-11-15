//! Everything that is in the arena, and a step of its time.

const chance = @import("../math/chance.zig");
const palette = @import("palette.zig");
const vec = @import("../math/vec.zig");
const Director = @import("Director.zig");
const Effects = @import("../effects/Effects.zig");
const Enemy = @import("../swarm/Enemy.zig");
const Floor = @import("../effects/Floor.zig");
const Gun = @import("../ship/Gun.zig");
const Order = @import("../controls/Order.zig");
const Parts = @import("Parts.zig");
const Rules = @import("Rules.zig");
const Score = @import("Score.zig");
const Shards = @import("../swarm/Shards.zig");
const Ship = @import("../ship/Ship.zig");
const Shots = @import("../ship/Shots.zig");
const Sounds = @import("../sound/Sounds.zig");
const Swarm = @import("../swarm/Swarm.zig");
const Stage = @This();

/// What the player should be told of.
pub const News = enum { nothing, gun_grew, gift, ship_lost, over };

parts: Parts = .{},
effects: Effects = .{},
ship: Ship = .{},
gun: Gun = .{},
shots: Shots = .{},
swarm: Swarm = .{},
shards: Shards = .{},
score: Score = .{},
director: Director = .{},
/// Seconds until the next ship comes.
absent: f32 = 0,

pub fn begin(self: *Stage) void {
    self.clear();
    self.score = .{};
    self.gun = .{};
    self.director = .{};
    self.shots.part = self.parts.shot;
    self.shards.part = self.parts.shard;
    self.swarm.parts = self.parts.enemies;
    self.ship.arrive(self.parts.ship);
}

pub fn clear(self: *Stage) void {
    self.swarm.clear();
    self.shots.clear();
    self.shards.clear();
    self.ship.leave();
}

/// Nobody plays: a few of the swarm wander around.
pub fn idle(self: *Stage, delta: f32) void {
    self.swarm.parts = self.parts.enemies;
    if (self.swarm.list.count < 14) {
        const place = vec.times(chance.direction(), chance.between(3, 12));
        const kind: Enemy.Kind = if (chance.share() < 0.7) .drifter else .splitter;
        if (self.swarm.add(kind, place)) |_| self.effects.warp(place, palette.enemy(kind));
    }
    // They follow a ship that is not there, round the arena.
    const ghost = vec.times(vec.ahead(0.4 * self.effects.floor.clock), 9);
    self.swarm.update(.{ .ship = ghost, .shots = &.{} }, delta);
    self.light(delta);
}

pub fn play(self: *Stage, order: Order, delta: f32) News {
    if (self.ship.isHere()) {
        self.ship.update(order, self.swarm.pull(self.ship.place), delta);
        if (self.gun.update(&self.shots, self.ship.place, order.fire, delta)) {
            Sounds.playAt(.shot, 0.22, chance.between(0.92, 1.08));
        }
        self.director.update(&self.swarm, &self.effects, self.ship.place, delta);
    }
    self.shots.update(&self.swarm, &self.effects, delta);
    self.swarm.update(.{ .ship = self.ship.place, .shots = self.shots.list.items() }, delta);
    var news = self.collect(delta);
    if (order.bomb and self.ship.isHere() and self.score.bombs > 0) self.dropBomb();
    if (Rules.apply(self)) news = self.loseShip();
    if (!self.ship.isHere()) self.waitForShip(delta);
    if (news == .nothing and self.score.takeGift()) {
        Sounds.playAt(.power, 0.8, 1.2);
        news = .gift;
    }
    self.light(delta);
    return news;
}

fn collect(self: *Stage, delta: f32) News {
    const taken = self.shards.update(self.ship.place, &self.swarm, delta);
    if (taken == 0) return .nothing;
    self.score.multiplier += taken;
    self.effects.shardTaken(self.score.multiplier);
    if (!self.gun.grow(self.score.multiplier)) return .nothing;
    Sounds.playAt(.power, 0.8, 1);
    return .gun_grew;
}

fn dropBomb(self: *Stage) void {
    self.score.bombs -= 1;
    self.effects.bomb(self.ship.place);
    self.breakAll();
}

fn loseShip(self: *Stage) News {
    self.effects.shipLost(self.ship.place);
    self.ship.leave();
    self.breakAll();
    self.shots.clear();
    self.score.ships -= 1;
    if (self.score.ships == 0) self.shards.clear();
    self.absent = 1.2;
    return if (self.score.ships == 0) .over else .ship_lost;
}

/// The wave of a bomb, or of the ship itself, takes everyone with it: for nothing.
fn breakAll(self: *Stage) void {
    for (self.swarm.list.items()) |*enemy| self.effects.scrap(enemy.body.place, palette.enemy(enemy.mind));
    self.swarm.clear();
}

fn waitForShip(self: *Stage, delta: f32) void {
    self.absent -= delta;
    if (self.absent > 0 or self.score.ships == 0) return;
    self.ship.arrive(self.parts.ship);
    self.effects.warp(self.ship.place, palette.ship);
}

/// The floor and the lamps follow what is on the stage.
fn light(self: *Stage, delta: f32) void {
    const floor = &self.effects.floor;
    floor.dent(Floor.ship_dent, self.ship.place, 1.6, if (self.ship.isHere()) 0.3 else 0);
    var next: usize = 1;
    for (self.swarm.list.items()) |*enemy| {
        if (enemy.mind != .well or next > Floor.well_dents) continue;
        const grown = @min(1, enemy.body.age);
        floor.dent(next, enemy.body.place, 2.6 * enemy.body.size, 0.85 * grown);
        next += 1;
    }
    while (next <= Floor.well_dents) : (next += 1) floor.dent(next, vec.zero, 1, 0);
    floor.update(delta);
    self.effects.lamps.update(&self.ship, &self.shots, delta);
}
