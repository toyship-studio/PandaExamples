use super::Nature;
use crate::field::Field;

/// The end of the world: neither the spade, nor acid, nor powder does anything to it.
pub const NATURE: Nature = Nature {
    name: "Wall",
    ink: [40, 42, 54],
    colors: ([38, 38, 52], [58, 58, 76]),
    ..Nature::PLAIN
};

pub fn step(_: &mut Field, _: usize) {}
