use super::Field;
use super::field::{HEIGHT, WIDTH};

/// The steps of the world in a second.
pub const STEPS_PER_SECOND: f32 = 120.0;

impl Field {
    /// Every grain does what its matter does, once. The rows go from the bottom up, so that what
    /// is under a falling grain has already made room for it; a row goes to the right in one step
    /// and to the left in the next, so that nothing leans to one side.
    pub fn step(&mut self) {
        self.now = self.now.wrapping_add(1);
        let to_the_right = self.now & 1 == 0;
        for y in (0..HEIGHT).rev() {
            for i in 0..WIDTH {
                let x = if to_the_right { i } else { WIDTH - 1 - i };
                self.step_grain(Field::at(x, y));
            }
        }
        self.go_off();
    }

    #[inline]
    fn step_grain(&mut self, at: usize) {
        let grain = self.grain(at);
        if grain.stamp != self.now {
            grain.matter.step(self, at);
        }
    }
}
