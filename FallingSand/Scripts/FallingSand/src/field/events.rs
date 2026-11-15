/// What happened in the world since it was last asked: this is what is heard of it.
#[derive(Clone, Copy, Default)]
pub struct Events {
    /// Grains the spade took.
    pub dug: u32,
    /// Grains the brush put into the world.
    pub poured: u32,
    /// Drops that fell.
    pub flowed: u32,
    /// Lava met water, acid ate something.
    pub hissed: u32,
    /// Powder that went off.
    pub blasts: u32,
}
