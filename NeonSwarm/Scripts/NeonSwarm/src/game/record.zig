//! The best score of all games: a number in a file of the folder the engine gives a game to keep
//! things in.

const std = @import("std");
const c = @import("panda").c;
const Dir = std.Io.Dir;

pub fn load() u64 {
    var room: [32]u8 = undefined;
    var path_room: [1024]u8 = undefined;
    const path = filePath(&path_room) orelse return 0;
    const text = Dir.cwd().readFile(io(), path, &room) catch return 0; // no game was played yet
    return std.fmt.parseInt(u64, std.mem.trim(u8, text, " \r\n"), 10) catch 0;
}

pub fn save(points: u64) void {
    var room: [32]u8 = undefined;
    var path_room: [1024]u8 = undefined;
    const path = filePath(&path_room) orelse return;
    const text = std.fmt.bufPrint(&room, "{d}\n", .{points}) catch return;
    Dir.cwd().writeFile(io(), .{ .sub_path = path, .data = text }) catch |failure| {
        std.log.warn("The record is not saved: {t}", .{failure});
    };
}

fn filePath(room: []u8) ?[]const u8 {
    const folder = c.bamboo_application_api_get_persistent_data_path();
    defer c.bamboo_string_release(folder);
    if (folder.length == 0) return null;
    return std.fmt.bufPrint(room, "{s}/record.txt", .{folder.bytes[0..folder.length]}) catch null;
}

fn io() std.Io {
    return std.Io.Threaded.global_single_threaded.io();
}
