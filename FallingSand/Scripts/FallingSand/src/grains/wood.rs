use super::Nature;
use crate::field::Field;

/// Holds what stands on it until it burns.
pub const NATURE: Nature = Nature {
    name: "Wood",
    ink: [200, 140, 70],
    burns: 5,
    dissolves: 90,
    colors: ([130, 84, 44], [182, 124, 68]),
    ..Nature::PLAIN
};

pub fn step(_: &mut Field, _: usize) {}
