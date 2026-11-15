//! The music follows the game: four loops of one tempo play from the start to the end, and only
//! their volumes change. Nothing begins or ends — the tune grows with the swarm.

const panda = @import("panda");
const c = panda.c;
const ease = @import("../math/ease.zig");
const Music = @This();

entity: panda.Entity = 0,
/// The audio sources of the loops.
pad: panda.Entity = 0,
bass: panda.Entity = 0,
drums: panda.Entity = 0,
lead: panda.Entity = 0,

/// What is heard now.
heard: Mix = .{},

pub const fields = .{ .pad = panda.entity, .bass = panda.entity, .drums = panda.entity, .lead = panda.entity };

/// The volumes of the loops, from 0 to 1.
pub const Mix = struct { pad: f32 = 0, bass: f32 = 0, drums: f32 = 0, lead: f32 = 0 };

pub const title: Mix = .{ .pad = 0.75, .lead = 0.22 };
pub const quiet: Mix = .{ .pad = 0.5, .bass = 0.75 };
pub const chase: Mix = .{ .pad = 0.4, .bass = 0.8, .drums = 0.8 };
pub const storm: Mix = .{ .pad = 0.35, .bass = 0.85, .drums = 0.9, .lead = 0.5 };
pub const lost: Mix = .{ .pad = 0.6 };

var wanted: Mix = title;

pub fn play(mix: Mix) void {
    wanted = mix;
}

pub fn start(_: *Music) void {
    wanted = title;
}

pub fn update(self: *Music, delta_time: f32) void {
    inline for (.{ "pad", "bass", "drums", "lead" }) |name| {
        const volume = &@field(self.heard, name);
        volume.* = ease.toward(volume.*, @field(wanted, name), 1.8, delta_time);
        c.bamboo_audio_source_component_api_set_volume(@field(self, name), volume.*);
    }
}
