/// What is the same for every grain of a matter.
pub struct Nature {
    pub name: &'static str,
    /// The color it has in the picture of a level.
    pub ink: Rgb,
    pub form: Form,
    /// What is heavier sinks in what is lighter.
    pub weight: u8,
    /// Whether the spade takes it.
    pub soft: bool,
    /// How readily it catches fire from a flame beside it: a chance out of 255 in a step.
    pub burns: u8,
    /// How readily acid eats it: a chance out of 255 in a step.
    pub dissolves: u8,
    /// How many steps a grain of it has to live, from and to. Zeros: it is there for good.
    pub lives: (u8, u8),
    /// The darkest of its grains and the lightest.
    pub colors: (Rgb, Rgb),
    /// How much of what is behind it is hidden, from 0 to 1.
    pub opacity: f32,
    /// How much light it gives, from 0 to 1.
    pub glow: f32,
}

#[derive(Clone, Copy, PartialEq)]
pub enum Form {
    /// Stays where it is.
    Solid,
    /// Falls and makes a heap.
    Powder,
    /// Falls and spreads.
    Liquid,
    /// Rises; anything goes through it.
    Gas,
}

pub type Rgb = [u8; 3];

impl Nature {
    /// A stone that nothing happens to. A matter says what is different about it.
    pub const PLAIN: Nature = Nature {
        name: "",
        ink: [0, 0, 0],
        form: Form::Solid,
        weight: 255,
        soft: false,
        burns: 0,
        dissolves: 0,
        lives: (0, 0),
        colors: ([0, 0, 0], [255, 255, 255]),
        opacity: 1.0,
        glow: 0.0,
    };
}
