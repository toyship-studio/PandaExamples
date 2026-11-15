//! The game: the title, a play, the end of it, and the title again. The script stands on the entity
//! Game of the arena; its fields are the parts the game is put together from.

const std = @import("std");
const panda = @import("panda");
const c = panda.c;
const chance = @import("math/chance.zig");
const record = @import("game/record.zig");
const style = @import("ui/style.zig");
const Controls = @import("controls/Controls.zig");
const FollowCamera = @import("camera/FollowCamera.zig");
const Music = @import("sound/Music.zig");
const NeonSign = @import("effects/NeonSign.zig");
const Screen = @import("ui/Screen.zig");
const Sounds = @import("sound/Sounds.zig");
const Stage = @import("game/Stage.zig");
const Game = @This();

entity: panda.Entity = 0,
/// The parts: worlds of Assets/Parts.
ship: c.BBWorldHandle = 0,
shot: c.BBWorldHandle = 0,
shard: c.BBWorldHandle = 0,
drifter: c.BBWorldHandle = 0,
hunter: c.BBWorldHandle = 0,
dodger: c.BBWorldHandle = 0,
splitter: c.BBWorldHandle = 0,
splinter: c.BBWorldHandle = 0,
dasher: c.BBWorldHandle = 0,
well: c.BBWorldHandle = 0,
/// What answers to them: the floor, the sparks, the lamps.
floor: c.BBMaterialHandle = 0,
sparks: panda.Entity = 0,
lamps: []const panda.Entity = &.{},
font: c.BBFontHandle = 0,

state: union(enum) {
    title,
    plays,
    paused,
    /// Seconds since the last ship was lost.
    over: f32,
} = .title,
stage: Stage = .{},
controls: Controls = .{},
screen: Screen = .{},
best: u64 = 0,

pub const fields = .{
    .ship = panda.world,
    .shot = panda.world,
    .shard = panda.world,
    .drifter = panda.world,
    .hunter = panda.world,
    .dodger = panda.world,
    .splitter = panda.world,
    .splinter = panda.world,
    .dasher = panda.world,
    .well = panda.world,
    .floor = panda.material,
    .sparks = panda.entity,
    .lamps = panda.list(panda.entity),
    .font = panda.font,
};

pub fn start(self: *Game) void {
    chance.seed(@bitCast(std.Io.Timestamp.now(std.Io.Threaded.global_single_threaded.io(), .real).toMilliseconds()));
    style.face = self.font;
    self.best = record.load();
    self.stage.parts = .{
        .ship = self.ship,
        .shot = self.shot,
        .shard = self.shard,
        .enemies = .init(.{
            .drifter = self.drifter,
            .hunter = self.hunter,
            .dodger = self.dodger,
            .splitter = self.splitter,
            .splinter = self.splinter,
            .dasher = self.dasher,
            .well = self.well,
        }),
    };
    self.stage.effects.sparks = self.sparks;
    self.stage.effects.floor.material = self.floor;
    self.stage.effects.lamps.entities = self.lamps;
    self.stage.effects.floor.calm();
    self.screen.create(&self.controls.thumbs);
    self.screen.showTitle(true, self.best);
}

pub fn shutdown(self: *Game) void {
    self.stage.effects.floor.calm();
    self.screen.release();
}

pub fn update(self: *Game, delta_time: f32) void {
    const delta = self.stage.effects.clock.step(delta_time);
    const order = self.controls.read(self.stage.ship.place);
    switch (self.state) {
        .title => {
            self.stage.idle(delta);
            self.screen.title.update(delta_time);
            if (startsNow()) self.begin();
        },
        .plays => {
            self.report(self.stage.play(order, delta));
            self.screen.hud.show(&self.stage.score, self.best);
            Music.play(self.mood());
            if (pausesNow()) self.pause();
        },
        .paused => if (pausesNow() or startsNow()) self.goOn(),
        .over => |*time| {
            time.* += delta_time;
            // The first moment belongs to the blast: a key that was held is no answer.
            if (time.* < 1.2) {
                _ = self.stage.play(.{}, delta);
            } else {
                self.stage.idle(delta);
                if (startsNow()) self.begin();
            }
        },
    }
    FollowCamera.follow(self.stage.ship.place);
}

/// The game was left for another window: it waits.
pub fn onApplicationFocus(self: *Game, focused: bool) void {
    if (!focused and self.state == .plays) self.pause();
}

fn begin(self: *Game) void {
    self.state = .plays;
    self.stage.begin();
    self.screen.showTitle(false, self.best);
    self.screen.over.hide();
    self.screen.banner.say("READY", style.cyan);
    NeonSign.show(false);
    Sounds.playAt(.start, 0.8, 1);
}

fn pause(self: *Game) void {
    self.state = .paused;
    self.screen.banner.hold("PAUSED", style.white);
}

fn goOn(self: *Game) void {
    self.state = .plays;
    self.screen.banner.say("READY", style.cyan);
}

fn report(self: *Game, news: Stage.News) void {
    switch (news) {
        .nothing => {},
        .gun_grew => self.screen.banner.say("GUN UP", style.lime),
        .gift => self.screen.banner.say("ONE MORE SHIP", style.cyan),
        .ship_lost => self.screen.banner.say("SHIP LOST", style.pink),
        .over => self.finish(),
    }
}

fn finish(self: *Game) void {
    const points = self.stage.score.points;
    self.state = .{ .over = 0 };
    self.screen.over.show(points, self.best);
    Music.play(Music.lost);
    Sounds.playAt(.over, 0.8, 1);
    if (points > self.best) {
        self.best = points;
        record.save(points);
    }
}

/// The more of them there are, the more there is of the music.
fn mood(self: *Game) Music.Mix {
    const crowd = self.stage.swarm.list.count;
    if (crowd > 26) return Music.storm;
    return if (self.stage.director.time > 10) Music.chase else Music.quiet;
}

fn startsNow() bool {
    return c.bamboo_input_is_key_just_pressed(c.BB_KEY_ENTER) or
        c.bamboo_input_is_mouse_button_just_pressed(c.BB_MOUSE_BUTTON_LEFT) or
        c.bamboo_input_touch_count() > 0;
}

fn pausesNow() bool {
    return c.bamboo_input_is_key_just_pressed(c.BB_KEY_ESCAPE) or c.bamboo_input_is_key_just_pressed(c.BB_KEY_P);
}
