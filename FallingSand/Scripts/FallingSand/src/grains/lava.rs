use super::{Form, Matter, Nature, ignite, throw_flame};
use crate::field::{Field, SIDES, UP};

/// Creeps, sets fire to what burns and becomes stone where it meets water.
pub const NATURE: Nature = Nature {
    name: "Lava",
    ink: [255, 106, 31],
    form: Form::Liquid,
    weight: 220,
    colors: ([236, 66, 16], [255, 168, 44]),
    glow: 0.8,
    ..Nature::PLAIN
};

/// It moves in one step of so many.
const SLOWNESS: u32 = 2;
const REACH: usize = 2;

/// A spark flies off a grain of its surface once in so many steps.
const SPARKS: u32 = 900;

pub fn step(field: &mut Field, at: usize) {
    for side in SIDES {
        let next = at.wrapping_add_signed(side);
        if field.matter(next) == Matter::Water {
            field.put(next, Matter::Steam);
            field.put(at, Matter::Stone);
            field.events.hissed += 1;
            return;
        }
        ignite(field, next);
    }
    if field.random.one_in(SPARKS) {
        throw_flame(field, at.wrapping_add_signed(UP));
    }
    if field.random.one_in(SLOWNESS) && field.fall(at).is_none() {
        field.flow(at, REACH);
    }
}
