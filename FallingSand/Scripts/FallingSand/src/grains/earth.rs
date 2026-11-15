use super::Nature;
use crate::field::Field;

/// What the levels are dug in.
pub const NATURE: Nature = Nature {
    name: "Earth",
    ink: [138, 90, 54],
    soft: true,
    dissolves: 5,
    colors: ([104, 62, 38], [158, 104, 64]),
    ..Nature::PLAIN
};

pub fn step(_: &mut Field, _: usize) {}
