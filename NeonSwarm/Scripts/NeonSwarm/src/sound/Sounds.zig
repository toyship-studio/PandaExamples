//! The sounds of the game. The clips are chosen in the inspector; everyone else says what happened:
//! `Sounds.playAt(.blast, 0.6, 1)`.

const panda = @import("panda");
const c = panda.c;
const Sounds = @This();

pub const Sound = enum { shot, blast, boom, shard, warp, dash, hit, death, start, power, over };

entity: panda.Entity = 0,
shot: c.BBAudioClipHandle = 0,
blast: c.BBAudioClipHandle = 0,
boom: c.BBAudioClipHandle = 0,
shard: c.BBAudioClipHandle = 0,
warp: c.BBAudioClipHandle = 0,
dash: c.BBAudioClipHandle = 0,
hit: c.BBAudioClipHandle = 0,
death: c.BBAudioClipHandle = 0,
start_clip: c.BBAudioClipHandle = 0,
power: c.BBAudioClipHandle = 0,
over: c.BBAudioClipHandle = 0,

const clip = panda.asset(c.BB_AUDIO_CLIP_HANDLE_ASSET_KIND);

pub const fields = .{
    .shot = clip,
    .blast = clip,
    .boom = clip,
    .shard = clip,
    .warp = clip,
    .dash = clip,
    .hit = clip,
    .death = clip,
    .start_clip = clip,
    .power = clip,
    .over = clip,
};

var current: ?*Sounds = null;

pub fn start(self: *Sounds) void {
    current = self;
}

pub fn shutdown(self: *Sounds) void {
    if (current == self) current = null;
}

/// `volume` from 0 to 1; `pitch` 1 is the sound as it was made.
pub fn playAt(sound: Sound, volume: f32, pitch: f32) void {
    const self = current orelse return;
    const handle = switch (sound) {
        .start => self.start_clip,
        inline else => |name| @field(self, @tagName(name)),
    };
    const playback = c.bamboo_audio_playback_create();
    defer c.bamboo_audio_playback_release(playback);
    panda.call(c.bamboo_audio_playback_set_bus, .{ playback, "sfx" });
    c.bamboo_audio_playback_set_volume(playback, volume);
    c.bamboo_audio_playback_set_pitch(playback, pitch);
    _ = c.bamboo_audio_api_play(handle, playback);
}
