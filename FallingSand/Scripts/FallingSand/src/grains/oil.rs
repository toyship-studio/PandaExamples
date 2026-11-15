use super::{Form, Nature};
use crate::field::Field;

/// Floats on water and carries a flame along.
pub const NATURE: Nature = Nature {
    name: "Oil",
    ink: [96, 44, 110],
    form: Form::Liquid,
    weight: 80,
    burns: 40,
    colors: ([62, 34, 74], [96, 56, 104]),
    opacity: 0.94,
    ..Nature::PLAIN
};

const REACH: usize = 4;

pub fn step(field: &mut Field, at: usize) {
    if field.fall(at).is_none() {
        field.flow(at, REACH);
    }
}
