use bamboo::ApplicationAPI;

use crate::field::{HEIGHT, WIDTH};

/// How the field lies in the window: in the middle, as large as it goes in whole.
#[derive(Clone, Copy, PartialEq)]
pub struct Fit {
    /// The window, in points.
    width: f32,
    height: f32,
    /// How many grains there are in half of its height.
    pub half: f32,
}

/// The grain in the middle.
pub const MIDDLE: (f32, f32) = (WIDTH as f32 / 2.0, HEIGHT as f32 / 2.0);

impl Fit {
    pub fn now() -> Fit {
        let width = ApplicationAPI::get_width().max(1) as f32;
        let height = ApplicationAPI::get_height().max(1) as f32;
        Fit {
            width,
            height,
            half: MIDDLE.1.max(MIDDLE.0 * height / width),
        }
    }

    /// The grain under a point of the window.
    pub fn grain_at(&self, x: f32, y: f32) -> (f32, f32) {
        (
            MIDDLE.0 + self.grains(x - self.width / 2.0),
            MIDDLE.1 + self.grains(y - self.height / 2.0),
        )
    }

    /// The point of the window a grain is at.
    pub fn point_at(&self, x: f32, y: f32) -> (f32, f32) {
        (
            self.width / 2.0 + self.points(x - MIDDLE.0),
            self.height / 2.0 + self.points(y - MIDDLE.1),
        )
    }

    /// How many grains are as long as so many points.
    pub fn grains(&self, points: f32) -> f32 {
        points * 2.0 * self.half / self.height
    }

    pub fn points(&self, grains: f32) -> f32 {
        grains * self.height / (2.0 * self.half)
    }
}
