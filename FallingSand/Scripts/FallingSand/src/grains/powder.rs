use super::{Form, Nature};
use crate::field::Field;

/// Black powder: a heap of it breaks stone when a flame gets to it (`field::blast`).
pub const NATURE: Nature = Nature {
    name: "Powder",
    ink: [70, 60, 74],
    form: Form::Powder,
    weight: 180,
    burns: 160,
    dissolves: 90,
    colors: ([44, 40, 52], [86, 78, 96]),
    ..Nature::PLAIN
};

pub fn step(field: &mut Field, at: usize) {
    field.fall(at);
}
