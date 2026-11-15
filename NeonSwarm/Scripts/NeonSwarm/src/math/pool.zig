//! A list with room for so many things and no more: nothing is allocated while the game runs. The
//! order means nothing — the last thing takes the place of one that is removed.

pub fn Pool(comptime Thing: type, comptime room: usize) type {
    return struct {
        const Self = @This();

        things: [room]Thing = undefined,
        count: usize = 0,

        pub fn items(self: *Self) []Thing {
            return self.things[0..self.count];
        }

        pub fn isFull(self: *const Self) bool {
            return self.count == room;
        }

        /// The place of the new thing; null when there is no room.
        pub fn add(self: *Self, thing: Thing) ?*Thing {
            if (self.isFull()) return null;
            self.things[self.count] = thing;
            self.count += 1;
            return &self.things[self.count - 1];
        }

        /// Whoever goes through the list and removes from it goes from the end.
        pub fn remove(self: *Self, index: usize) void {
            self.count -= 1;
            self.things[index] = self.things[self.count];
        }
    };
}
