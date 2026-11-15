//! W A S D fly the ship, the arrows shoot: two sticks of a keyboard. Space is the bomb.

const c = @import("panda").c;
const vec = @import("../math/vec.zig");
const Order = @import("Order.zig");

pub fn read(order: *Order) void {
    order.move += stick(c.BB_KEY_A, c.BB_KEY_D, c.BB_KEY_W, c.BB_KEY_S);
    order.fire += stick(c.BB_KEY_LEFT, c.BB_KEY_RIGHT, c.BB_KEY_UP, c.BB_KEY_DOWN);
    order.bomb = order.bomb or c.bamboo_input_is_key_just_pressed(c.BB_KEY_SPACE);
}

fn stick(left: c.BBKey, right: c.BBKey, up: c.BBKey, down: c.BBKey) vec.Vec {
    return .{ held(right) - held(left), held(down) - held(up) };
}

fn held(key: c.BBKey) f32 {
    return if (c.bamboo_input_is_key_pressed(key)) 1 else 0;
}
