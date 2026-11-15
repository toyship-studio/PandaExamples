//! What is seen of the field: the colors of the grains and the light that falls on them.

mod colors;
mod light;
#[allow(clippy::module_inception)]
mod picture;
mod sprite;

pub use light::{COLUMNS, Light, ROWS};
pub use picture::Picture;
pub use sprite::Sprite;
