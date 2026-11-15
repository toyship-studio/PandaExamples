use super::{Matter, Nature};
use crate::field::{AROUND, Field};

/// Drinks water and grows by it. The spade does not cut it, fire does away with it.
pub const NATURE: Nature = Nature {
    name: "Vine",
    ink: [40, 150, 80],
    burns: 30,
    dissolves: 160,
    colors: ([28, 112, 62], [66, 176, 92]),
    ..Nature::PLAIN
};

/// The chance to grow into a drop beside it in a step, out of 255.
const GROWS: u8 = 60;

pub fn step(field: &mut Field, at: usize) {
    let side = AROUND[field.random.below(AROUND.len() as u32) as usize];
    let next = at.wrapping_add_signed(side);
    // Only where it is not crowded: it grows as twigs, not as a wall.
    if field.matter(next) == Matter::Water
        && field.random.chance(GROWS)
        && field.around(next, Matter::Vine) <= 2
    {
        field.put(next, Matter::Vine);
    }
}
