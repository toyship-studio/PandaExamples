use super::Nature;
use crate::field::Field;

/// Grows on the earth and burns in a moment.
pub const NATURE: Nature = Nature {
    name: "Grass",
    ink: [124, 200, 74],
    soft: true,
    burns: 24,
    dissolves: 200,
    colors: ([78, 150, 52], [148, 214, 84]),
    ..Nature::PLAIN
};

pub fn step(_: &mut Field, _: usize) {}
