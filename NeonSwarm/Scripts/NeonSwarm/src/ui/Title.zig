//! What is written under the sign: how to begin, and what the keys or the thumbs do.

const builtin = @import("builtin");
const c = @import("panda").c;
const style = @import("style.zig");
const ui = @import("ui.zig");
const Title = @This();

const on_phone = builtin.os.tag == .ios;
const call_to_play = if (on_phone) "TAP TO PLAY" else "PRESS ENTER OR CLICK";
const controls = if (on_phone)
    "LEFT THUMB  FLY     RIGHT THUMB  SHOOT     THE RING  BOMB"
else
    "W A S D  FLY     MOUSE OR ARROWS  SHOOT     SPACE  BOMB";

view: ?*c.PUView = null,
call: ?*c.PULabel = null,
record: ?*c.PULabel = null,
time: f32 = 0,

pub fn create(self: *Title) void {
    self.view = ui.layer();
    c.pandaui_layout_set_align_items(self.view, c.PU_ALIGN_CENTER);
    c.pandaui_layout_set_justify_content(self.view, c.PU_JUSTIFY_END);
    c.pandaui_layout_set_padding(self.view, 34);
    c.pandaui_layout_set_gap(self.view, 14);

    self.call = style.label(call_to_play, 26, style.white);
    self.record = style.label("", 16, style.lime);
    ui.add(self.view, self.call);
    ui.add(self.view, self.record);
    ui.give(self.view, style.label(controls, 12, style.pale));
}

pub fn show(self: *Title, visible: bool, record: u64) void {
    c.pandaui_view_set_hidden(self.view, !visible);
    var room: [32]u8 = undefined;
    if (record > 0) ui.print(self.record, "BEST  {s}", .{style.number(&room, record)});
}

pub fn update(self: *Title, delta: f32) void {
    self.time += delta;
    c.pandaui_view_set_alpha(ui.view(self.call), 0.75 + 0.25 * @sin(3.5 * self.time));
}

pub fn release(self: *Title) void {
    ui.release(self.call);
    ui.release(self.record);
    ui.release(self.view);
}
