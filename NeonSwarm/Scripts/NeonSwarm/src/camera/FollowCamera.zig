//! The camera: it looks down at the arena, goes after the ship and shakes when something breaks.
//! It stands as high as it takes to show enough of the floor, on a wide screen and on a narrow one.

const panda = @import("panda");
const c = panda.c;
const ease = @import("../math/ease.zig");
const vec = @import("../math/vec.zig");
const View = @import("View.zig");
const Vec = vec.Vec;
const FollowCamera = @This();

entity: panda.Entity = 0,
/// How many meters of the floor are seen at least, across the screen and up it.
width: f32 = 0,
depth: f32 = 0,
/// How steeply it looks down, in degrees.
tilt: f32 = 0,
/// How fast it comes after the ship, 1/s.
follows: f32 = 0,
/// How far past the walls it shows, in meters.
margin: f32 = 0,

target: Vec = vec.zero,
place: Vec = vec.zero,
shaken: f32 = 0, // from 0 to 1
time: f32 = 0,

pub const fields = .{
    .width = panda.float,
    .depth = panda.float,
    .tilt = panda.float,
    .follows = panda.float,
    .margin = panda.float,
};

/// The camera of the running world.
var current: ?*FollowCamera = null;

pub fn follow(target: Vec) void {
    if (current) |self| self.target = target;
}

/// `strength` is 1 for the worst that happens.
pub fn shake(strength: f32) void {
    if (current) |self| self.shaken = @min(1, self.shaken + strength);
}

/// The place of the floor under a point of the screen.
pub fn floorUnder(x: f32, y: f32) ?Vec {
    const self = current orelse return null;
    return self.view().floorUnder(self.place, .{ x, y });
}

fn view(self: *const FollowCamera) View {
    const angle = c.bamboo_camera_component_api_get_field_of_view(self.entity);
    return .of(angle, self.tilt, .{ self.width, self.depth });
}

pub fn start(self: *FollowCamera) void {
    current = self;
}

pub fn shutdown(self: *FollowCamera) void {
    if (current == self) current = null;
}

/// After every script has moved what it moves.
pub fn lateUpdate(self: *FollowCamera, delta_time: f32) void {
    self.time += delta_time;
    self.shaken = @max(0, self.shaken - 1.5 * delta_time);
    const window = self.view();
    self.place = ease.vecToward(self.place, window.kept(self.target, self.margin), self.follows, delta_time);

    // The square: a small shake is hardly seen, a big one is felt.
    const swing = self.shaken * self.shaken;
    const seen = self.place + Vec{ wave(self.time * 31), wave(self.time * 37 + 5) } * @as(Vec, @splat(0.9 * swing));
    c.bamboo_transform_component_api_set_position(self.entity, window.eye(seen));
    c.bamboo_transform_component_api_set_rotation_euler(self.entity, .{
        .x = -self.tilt,
        .z = 1.6 * swing * wave(self.time * 29 + 9),
    });
}

fn wave(turn: f32) f32 {
    return 0.6 * @sin(turn) + 0.4 * @sin(2.3 * turn);
}
