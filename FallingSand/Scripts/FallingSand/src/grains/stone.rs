use super::Nature;
use crate::field::Field;

/// Too hard for the spade. Acid eats it, powder breaks it.
pub const NATURE: Nature = Nature {
    name: "Stone",
    ink: [122, 128, 144],
    dissolves: 50,
    colors: ([92, 98, 116], [142, 148, 164]),
    ..Nature::PLAIN
};

pub fn step(_: &mut Field, _: usize) {}
