use super::{Form, Matter, Nature};
use crate::field::Field;

/// Water that was boiled away. It rises, cools and falls as water again.
pub const NATURE: Nature = Nature {
    name: "Steam",
    ink: [214, 234, 240],
    form: Form::Gas,
    weight: 3,
    lives: (120, 255),
    colors: ([186, 208, 222], [226, 240, 248]),
    opacity: 0.42,
    ..Nature::PLAIN
};

/// It grows a step older in one of so many.
const COOLING: u32 = 3;

pub fn step(field: &mut Field, at: usize) {
    if field.random.one_in(COOLING) && field.age(at) == 0 {
        field.put(at, Matter::Water);
    } else {
        field.drift(at);
    }
}
