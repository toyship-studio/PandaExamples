use super::{Form, Nature};
use crate::field::Field;

/// What the fish needs.
pub const NATURE: Nature = Nature {
    name: "Water",
    ink: [58, 141, 222],
    form: Form::Liquid,
    weight: 100,
    colors: ([40, 122, 214], [70, 156, 236]),
    opacity: 0.72,
    ..Nature::PLAIN
};

/// How far it runs along the ground in a step.
const REACH: usize = 6;

pub fn step(field: &mut Field, at: usize) {
    if field.fall(at).is_none() {
        field.flow(at, REACH);
    }
}
