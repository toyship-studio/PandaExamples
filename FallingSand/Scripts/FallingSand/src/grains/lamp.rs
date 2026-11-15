use super::Nature;
use crate::field::Field;

/// Hangs in a cave and gives light. That is all it does.
pub const NATURE: Nature = Nature {
    name: "Lamp",
    ink: [255, 236, 170],
    colors: ([255, 206, 120], [255, 226, 158]),
    glow: 0.9,
    ..Nature::PLAIN
};

pub fn step(_: &mut Field, _: usize) {}
