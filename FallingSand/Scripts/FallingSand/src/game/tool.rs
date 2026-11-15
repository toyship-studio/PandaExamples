use crate::field::Paint;

/// What is in the hand of the player.
#[derive(Clone, Copy)]
pub struct Tool {
    pub paint: Paint,
    /// In grains.
    pub radius: f32,
}

impl Tool {
    pub const SMALLEST: f32 = 2.0;
    pub const LARGEST: f32 = 24.0;

    pub fn new(paint: Paint) -> Tool {
        Tool { paint, radius: 7.0 }
    }

    pub fn resize(&mut self, radius: f32) {
        self.radius = radius.clamp(Tool::SMALLEST, Tool::LARGEST);
    }
}
