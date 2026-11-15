use super::{Form, Nature};
use crate::field::Field;

/// Falls, slides down its own heap and sinks in water. Acid leaves it alone, as it does glass.
pub const NATURE: Nature = Nature {
    name: "Sand",
    ink: [230, 196, 106],
    form: Form::Powder,
    weight: 200,
    soft: true,
    colors: ([206, 164, 82], [246, 216, 136]),
    ..Nature::PLAIN
};

pub fn step(field: &mut Field, at: usize) {
    field.fall(at);
}
