use super::{Form, Matter, Nature};
use crate::field::{AROUND, Field, UP};

/// A grain that burns stays where it was and sets fire to what is around it. When it is nearly
/// over it is a flame: it flies up and goes out.
pub const NATURE: Nature = Nature {
    name: "Fire",
    ink: [255, 220, 60],
    form: Form::Gas,
    weight: 2,
    lives: (70, 120),
    colors: ([244, 84, 20], [255, 214, 92]),
    opacity: 0.95,
    glow: 1.0,
    ..Nature::PLAIN
};

/// It is a flame for the last steps of its life.
const FLAME: u8 = 34;

pub fn step(field: &mut Field, at: usize) {
    for side in AROUND {
        let next = at.wrapping_add_signed(side);
        if field.matter(next) == Matter::Water {
            field.put(at, Matter::Steam);
            field.events.hissed += 1;
            return;
        }
        ignite(field, next);
    }
    let life = field.age(at);
    if life == 0 {
        let left = if field.random.one_in(3) {
            Matter::Smoke
        } else {
            Matter::Air
        };
        field.put(at, left);
    } else if life < FLAME {
        field.rise(at);
    } else if field.random.one_in(16) {
        throw_flame(field, at.wrapping_add_signed(UP));
    }
}

/// Sets fire to a grain, if it burns and takes the flame this time.
pub fn ignite(field: &mut Field, at: usize) {
    let matter = field.matter(at);
    if !field.random.chance(matter.nature().burns) {
        return;
    }
    field.put(at, Matter::Fire);
    if matter == Matter::Powder {
        field.explode(at);
    }
}

/// A flame by itself, where there is room for it.
pub fn throw_flame(field: &mut Field, at: usize) {
    if field.matter(at) == Matter::Air {
        field.put(at, Matter::Fire);
        field.set_life(at, FLAME - 1);
    }
}
