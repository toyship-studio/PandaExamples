//! The face and the colors of the interface.

const std = @import("std");
const panda = @import("panda");
const c = panda.c;

pub const white: c.PUColor = .{ .r = 0.94, .g = 0.97, .b = 1, .a = 1 };
pub const pale: c.PUColor = .{ .r = 0.62, .g = 0.7, .b = 0.95, .a = 1 };
pub const cyan: c.PUColor = .{ .r = 0.35, .g = 0.93, .b = 1, .a = 1 };
pub const pink: c.PUColor = .{ .r = 1, .g = 0.32, .b = 0.68, .a = 1 };
pub const lime: c.PUColor = .{ .r = 0.78, .g = 1, .b = 0.3, .a = 1 };

/// The font of the game: a field of the script Game.
pub var face: c.BBFontHandle = 0;

pub fn label(text: []const u8, size: f32, color: c.PUColor) ?*c.PULabel {
    const made = panda.call(c.pandaui_label_create_with_text, .{text});
    c.pandaui_label_set_font(made, c.bamboo_ui_font(face, size, c.PU_FONT_WEIGHT_REGULAR));
    c.pandaui_label_set_letter_spacing(made, size * 0.04);
    paint(made, color);
    return made;
}

pub fn paint(target: ?*c.PULabel, color: c.PUColor) void {
    const painted = c.pandaui_theme_color_create_with_color(color);
    defer c.pandaui_theme_color_release(painted);
    c.pandaui_label_set_text_color(target, painted);
}

/// A number with its thousands apart: 1 250 000.
pub fn number(room: *[32]u8, value: u64) []const u8 {
    var digits_room: [24]u8 = undefined;
    const digits = std.fmt.bufPrint(&digits_room, "{d}", .{value}) catch return "";
    var count: usize = 0;
    for (digits, 0..) |digit, index| {
        if (index > 0 and (digits.len - index) % 3 == 0) {
            room[count] = ' ';
            count += 1;
        }
        room[count] = digit;
        count += 1;
    }
    return room[0..count];
}
