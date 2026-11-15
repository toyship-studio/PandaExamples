use crate::field::Brush;

/// What has to be done in a frame.
#[derive(Clone, Default)]
pub struct Order {
    /// How many steps the world goes on.
    pub steps: u32,
    /// The time they take, in seconds.
    pub seconds: f32,
    /// What the brush did since the last frame.
    pub strokes: Vec<Brush>,
}
