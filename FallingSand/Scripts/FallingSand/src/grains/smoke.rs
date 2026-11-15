use super::{Form, Matter, Nature};
use crate::field::Field;

/// What a fire leaves: it rises and thins out.
pub const NATURE: Nature = Nature {
    name: "Smoke",
    ink: [180, 180, 180],
    form: Form::Gas,
    weight: 4,
    lives: (60, 200),
    colors: ([70, 68, 78], [112, 110, 122]),
    opacity: 0.4,
    ..Nature::PLAIN
};

pub fn step(field: &mut Field, at: usize) {
    if field.age(at) == 0 {
        field.put(at, Matter::Air);
    } else {
        field.drift(at);
    }
}
