//! The mouse: the ship shoots at the point of the floor under the pointer while the left button
//! is down. The right one is the bomb.

const c = @import("panda").c;
const FollowCamera = @import("../camera/FollowCamera.zig");
const Order = @import("Order.zig");
const Vec = @import("../math/vec.zig").Vec;

pub fn read(order: *Order, ship: Vec) void {
    if (c.bamboo_input_is_mouse_button_just_pressed(c.BB_MOUSE_BUTTON_RIGHT)) order.bomb = true;
    if (!c.bamboo_input_is_mouse_button_pressed(c.BB_MOUSE_BUTTON_LEFT)) return;
    const x: f32 = @floatCast(c.bamboo_input_get_mouse_position_x());
    const y: f32 = @floatCast(c.bamboo_input_get_mouse_position_y());
    if (FollowCamera.floorUnder(x, y)) |target| order.fire += target - ship;
}
