use super::{Form, Matter, Nature};
use crate::field::{Field, SIDES};

/// Eats stone, and is used up by it. Sand and glass hold it, water thins it until it is gone.
pub const NATURE: Nature = Nature {
    name: "Acid",
    ink: [150, 255, 60],
    form: Form::Liquid,
    weight: 110,
    colors: ([112, 224, 40], [176, 255, 84]),
    glow: 0.3,
    ..Nature::PLAIN
};

const REACH: usize = 4;

/// A grain of acid is gone after so many grains it has eaten, one time with another.
const MEALS: u32 = 2;

/// The chance to become water in a step beside water, out of 255.
const THINS: u8 = 5;

pub fn step(field: &mut Field, at: usize) {
    let side = SIDES[field.random.below(SIDES.len() as u32) as usize];
    let next = at.wrapping_add_signed(side);
    let other = field.matter(next);
    if other == Matter::Water && field.random.chance(THINS) {
        field.put(at, Matter::Water);
        return;
    }
    if field.random.chance(other.nature().dissolves) {
        field.put(next, Matter::Air);
        field.events.hissed += 1;
        if field.random.one_in(MEALS) {
            field.put(at, Matter::Smoke);
            return;
        }
    }
    if field.fall(at).is_none() {
        field.flow(at, REACH);
    }
}
