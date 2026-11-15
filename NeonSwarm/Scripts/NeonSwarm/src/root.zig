//! The scripts of the game: what stands on the entities of the arena. Everything else in these
//! folders is plain Zig that the scripts use.

pub const scripts = .{
    @import("Game.zig"),
    @import("camera/FollowCamera.zig"),
    @import("effects/NeonSign.zig"),
    @import("sound/Music.zig"),
    @import("sound/Sounds.zig"),
};
