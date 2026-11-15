//! Keys, a mouse and fingers at once: whoever says something is heard.

const vec = @import("../math/vec.zig");
const keyboard = @import("keyboard.zig");
const pointer = @import("pointer.zig");
const Order = @import("Order.zig");
const Thumbs = @import("Thumbs.zig");
const Controls = @This();

thumbs: Thumbs = .{},

/// Once a frame. `ship`: where it is, for the mouse to aim from.
pub fn read(self: *Controls, ship: vec.Vec) Order {
    var order: Order = .{};
    keyboard.read(&order);
    if (!self.thumbs.read(&order)) pointer.read(&order, ship);
    order.move = vec.limited(order.move, 1);
    order.fire = vec.unit(order.fire);
    return order;
}
