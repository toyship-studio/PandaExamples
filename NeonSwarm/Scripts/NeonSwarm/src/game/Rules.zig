//! Who breaks whom, and what it is worth.

const chance = @import("../math/chance.zig");
const palette = @import("palette.zig");
const vec = @import("../math/vec.zig");
const Enemy = @import("../swarm/Enemy.zig");
const Shots = @import("../ship/Shots.zig");
const Ship = @import("../ship/Ship.zig");
const Splitter = @import("../swarm/minds/Splitter.zig");
const Stage = @import("Stage.zig");
const Well = @import("../swarm/minds/Well.zig");

/// Whether the ship was hit.
pub fn apply(stage: *Stage) bool {
    shotsHitSwarm(stage);
    wellsEat(stage);
    return swarmHitsShip(stage);
}

fn shotsHitSwarm(stage: *Stage) void {
    var index = stage.shots.list.count;
    while (index > 0) {
        index -= 1;
        const shot = stage.shots.list.things[index];
        const target = whoIsAt(stage, shot.place, Shots.radius) orelse continue;
        stage.shots.remove(index);
        const enemy = &stage.swarm.list.things[target];
        enemy.health -= 1;
        if (enemy.health == 0) {
            breaks(stage, target);
        } else {
            stage.effects.hit(shot.place, palette.enemy(enemy.mind));
        }
    }
}

fn whoIsAt(stage: *Stage, place: vec.Vec, radius: f32) ?usize {
    for (stage.swarm.list.items(), 0..) |*enemy, index| {
        if (!enemy.isComing() and vec.distance(enemy.body.place, place) < enemy.radius() + radius) return index;
    }
    return null;
}

/// An enemy is broken by the player: points, shards, and what was in it.
fn breaks(stage: *Stage, index: usize) void {
    const enemy = stage.swarm.list.things[index];
    const traits = Enemy.traits(enemy.mind);
    const place = enemy.body.place;
    stage.swarm.remove(index);
    stage.score.reward(traits.points);
    stage.shards.scatter(place, traits.shards);
    switch (enemy.mind) {
        .well => stage.effects.wellBursts(place),
        .splitter => {
            stage.effects.blast(place, palette.enemy(.splitter), 1.2);
            for (0..Splitter.pieces) |_| addWhole(stage, .splinter, place);
        },
        else => stage.effects.blast(place, palette.enemy(enemy.mind), 1),
    }
}

/// Someone who does not come from nowhere: it is there at once.
fn addWhole(stage: *Stage, kind: Enemy.Kind, place: vec.Vec) void {
    const near = place + vec.times(chance.direction(), 0.5);
    if (stage.swarm.add(kind, near)) |enemy| enemy.body.age = 0.5;
}

/// What comes into the mouth of a well is gone; a well that had enough bursts into splinters.
fn wellsEat(stage: *Stage) void {
    var index = stage.swarm.list.count;
    while (index > 0) {
        index -= 1;
        const enemy = &stage.swarm.list.things[index];
        if (enemy.mind != .well or enemy.isComing()) continue;
        const prey = preyOf(stage, index) orelse continue;
        const place = stage.swarm.list.things[prey].body.place;
        stage.effects.hit(place, palette.enemy(stage.swarm.list.things[prey].mind));
        enemy.mind.well.eat();
        enemy.health +|= 1;
        const full = enemy.mind.well.eaten >= Well.enough;
        const mouth = enemy.body.place;
        stage.swarm.remove(prey);
        if (!full) return; // the list has changed: the others eat in the next frame
        stage.effects.wellBursts(mouth);
        stage.swarm.remove(whoIsAt(stage, mouth, 0) orelse return);
        for (0..Well.enough) |_| addWhole(stage, .splinter, mouth);
        return;
    }
}

fn preyOf(stage: *Stage, well: usize) ?usize {
    const mouth = &stage.swarm.list.things[well];
    for (stage.swarm.list.items(), 0..) |*enemy, index| {
        if (enemy.mind == .well or enemy.isComing()) continue;
        if (vec.distance(enemy.body.place, mouth.body.place) < 0.6 * mouth.body.size) return index;
    }
    return null;
}

fn swarmHitsShip(stage: *Stage) bool {
    if (!stage.ship.isHere() or stage.ship.safe > 0) return false;
    // A little less than what is seen: a near miss is a miss.
    return whoIsAt(stage, stage.ship.place, 0.7 * Ship.radius) != null;
}
