use super::{Form, Nature};
use crate::field::Field;

/// Nothing: what everything falls through.
pub const NATURE: Nature = Nature {
    name: "Air",
    form: Form::Gas,
    weight: 10,
    opacity: 0.0,
    ..Nature::PLAIN
};

pub fn step(_: &mut Field, _: usize) {}
