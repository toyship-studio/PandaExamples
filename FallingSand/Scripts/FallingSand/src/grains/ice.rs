use super::{Matter, Nature};
use crate::field::Field;

/// Melts near fire and lava: the warmth reaches it through a wall as well. A block that has
/// melted from below sinks.
pub const NATURE: Nature = Nature {
    name: "Ice",
    ink: [190, 232, 255],
    dissolves: 60,
    colors: ([158, 212, 244], [214, 242, 255]),
    opacity: 0.9,
    ..Nature::PLAIN
};

/// How far the warmth reaches, in grains.
const WARMTH: u32 = 14;

pub fn step(field: &mut Field, at: usize) {
    // It feels one place around it at a time: the more of them are warm, the sooner it melts.
    let near = field.somewhere_near(at, WARMTH);
    if field.random.chance(melts_by(field.matter(near))) {
        field.put(at, Matter::Water);
    } else {
        field.sink(at);
    }
}

/// The chance to melt in a step when everything around is of this matter, out of 255.
fn melts_by(matter: Matter) -> u8 {
    match matter {
        Matter::Fire | Matter::Lava => 60,
        Matter::Water => 2,
        _ => 0,
    }
}
