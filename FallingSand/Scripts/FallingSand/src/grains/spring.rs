use super::{Matter, Nature};
use crate::field::{Field, SIDES};

/// Water comes out of it and does not end.
pub const NATURE: Nature = Nature {
    name: "Spring",
    ink: [20, 60, 200],
    colors: ([30, 74, 168], [60, 116, 214]),
    ..Nature::PLAIN
};

/// A drop in one step of so many.
const PAUSE: u32 = 24;

pub fn step(field: &mut Field, at: usize) {
    if !field.random.one_in(PAUSE) {
        return;
    }
    let side = SIDES[field.random.below(SIDES.len() as u32) as usize];
    let next = at.wrapping_add_signed(side);
    if field.matter(next) == Matter::Air {
        field.put(next, Matter::Water);
    }
}
