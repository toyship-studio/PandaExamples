use super::Nature;
use crate::field::Field;

/// The bowl. Nothing that happens to stone happens to it.
pub const NATURE: Nature = Nature {
    name: "Glass",
    ink: [230, 255, 240],
    colors: ([196, 236, 244], [236, 255, 255]),
    opacity: 0.5,
    ..Nature::PLAIN
};

pub fn step(_: &mut Field, _: usize) {}
