//! The sign over the arena. It is switched on with the flicker of an old tube, and flies away when
//! the game begins.

const panda = @import("panda");
const c = panda.c;
const chance = @import("../math/chance.zig");
const ease = @import("../math/ease.zig");
const NeonSign = @This();

entity: panda.Entity = 0,
/// The materials of its two words.
upper: c.BBMaterialHandle = 0,
lower: c.BBMaterialHandle = 0,
/// How bright a word is when it burns.
glow: f32 = 0,

place: c.BBVec3 = .{},
tubes: [2]Tube = .{ .{ .wait = 0.35 }, .{ .wait = 0.8 } },
/// 0 — in its place, 1 — gone.
gone: f32 = 0,

pub const fields = .{ .upper = panda.material, .lower = panda.material, .glow = panda.float };

var shown = true;

/// The sign comes, or goes.
pub fn show(visible: bool) void {
    shown = visible;
}

const Tube = struct {
    wait: f32, // seconds until it changes
    tries: u8 = 7, // how many times it still goes out before it burns
    burns: bool = false,

    fn update(self: *Tube, delta: f32) f32 {
        self.wait -= delta;
        if (self.wait <= 0) {
            self.burns = !self.burns;
            self.tries -|= 1;
            // Once it burns it goes out for a moment now and then.
            const steady = self.tries == 0 and self.burns;
            self.wait = if (steady) chance.between(2.5, 9) else chance.between(0.03, 0.14);
        }
        return if (self.burns) 1 else 0.06;
    }
};

pub fn start(self: *NeonSign) void {
    shown = true;
    self.place = c.bamboo_transform_component_api_get_position(self.entity);
}

pub fn update(self: *NeonSign, delta_time: f32) void {
    const materials = [_]c.BBMaterialHandle{ self.upper, self.lower };
    for (&self.tubes, materials) |*tube, material| {
        const light = self.glow * tube.update(delta_time) * (1 - self.gone);
        panda.call(c.bamboo_material_api_set_float, .{ material, "emissiveIntensity", light });
    }
    self.gone = ease.toward(self.gone, if (shown) 0 else 1, if (shown) 5 else 3, delta_time);
    var place = self.place;
    place.y += 30 * self.gone * self.gone;
    c.bamboo_transform_component_api_set_position(self.entity, place);
}
