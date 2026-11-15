use super::Matter;

/// A pixel of the world. Four bytes: a level is 130 560 of them, half a megabyte.
#[derive(Clone, Copy)]
pub struct Grain {
    pub matter: Matter,
    /// How light it is among the grains of its matter. It keeps the tone wherever it goes.
    pub tone: u8,
    /// What its matter makes of it: the steps a flame has left, the way a drop runs.
    pub life: u8,
    /// The step it moved in. A grain moves once a step.
    pub stamp: u8,
}

impl Grain {
    pub const AIR: Grain = Grain::of(Matter::Air);
    pub const WALL: Grain = Grain::of(Matter::Wall);

    const fn of(matter: Matter) -> Grain {
        Grain {
            matter,
            tone: 0,
            life: 0,
            stamp: 0,
        }
    }
}
